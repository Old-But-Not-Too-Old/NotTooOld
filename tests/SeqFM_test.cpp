// SeqFM tests: parameters and texts, factory sounds, sequencer (timing, slide flag), values of a
// trigger (lock > sound lock > track), controller layer (MIDI simulated: SOUNDS mode, SND knob,
// pages, locks), mouse and keyboard (SeqMouse.inc), FM voices (note, gate, retrigger without click, slide / legato, idle voices,
// LFO), CPU time of eight voices. Sequencer, controllers and LFOs come from SeqSampler (tested by
// tests/SeqSampler_test.cpp). No Rack dependency.
//   g++ -std=c++11 -O2 -I src tests/SeqFM_test.cpp -o seqfm_test && ./seqfm_test [-v]
//   ./seqfm_test render <folder>     one WAV per factory sound (a phrase), and a demo pattern
#include "SeqFMControl.hpp"
#include "SeqFMVoice.hpp"
#include "SeqFMLfo.hpp"
#include "SeqFMFactory.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace sfm;

static int failures = 0, checks = 0;
static bool verbose = false;
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static const float SR = 48000.f;
static const int kCtrlDiv = 32;     // control block of the module
static const long STEP = 6000;      // samples per step at 120 BPM

// ------------------------------------------------------------------ a small copy of the module loop
struct Rig {
    Seq seq;
    SoundPool pool;
    Control ctrl;
    Voice voice[kTracks];
    TrackLfos lfos[kTracks];
    int counter = 0;
    std::vector<int> fired;   // tracks triggered
    int maxVoices = kTracks;  // polyphony limit (module: 6 on the MetaModule, 8 on Rack)
    Rig() {
        ctrl.seq = &seq;
        ctrl.pool = &pool;
        loadFactoryPool(pool);
        for (int t = 0; t < kTracks; t++) voice[t].setRate(SR);
    }
    void trigger(int t, int pat, int step, int note, int vel, float len, bool slide, int key = 0) {
        const int pt = pat < 0 ? seq.track[t].cur : pat;
        const uint8_t* snd = nullptr;
        if (step >= 0 && seq.locked(P_SND, t, step, pt)) snd = pool.values(seq.value(P_SND, t, step, pt, nullptr));
        limitVoices(voice, kTracks, t, maxVoices, SR);
        lfos[t].trigger(seq, t, pt, step, snd);
        voice[t].trigger(seq, t, pt, step, snd, note, vel, len, slide, key, lfos[t].continuous ? lfos[t].mod : nullptr);
        fired.push_back(t);
    }
    // one sample: returns the mono mix (pan ignored)
    float tick() {
        if (++counter >= kCtrlDiv) {
            counter = 0;
            if (ctrl.togglePlay) { ctrl.togglePlay = false; if (seq.running) seq.stop(); else { seq.start(); for (int t = 0; t < kTracks; t++) lfos[t].reset(seq, t); } }
            for (int i = 0; i < ctrl.nPreview; i++) {
                const Preview& p = ctrl.preview[i];
                if (p.off) voice[p.track].release(p.key);
                else trigger(p.track, -1, -1, p.note, seq.get(P_VEL, p.track), p.len, false, p.key);
            }
            ctrl.nPreview = 0;
            const float dt = kCtrlDiv / SR;
            ctrl.tick(dt);
            for (int t = 0; t < kTracks; t++) {
                lfos[t].tick(seq, t, dt);
                voice[t].control(seq, t, lfos[t].continuous ? lfos[t].mod : nullptr, dt);
            }
            Out o;
            while (ctrl.out.pop(o)) {}
        }
        seq.process(seq.stepsPerSample(SR));
        for (int i = 0; i < seq.ntrigs; i++) {
            const Trig& g = seq.trigs[i];
            trigger(g.track, g.pat, g.step, g.note, g.vel, g.len, g.slide);
        }
        float x = 0.f;
        for (int t = 0; t < kTracks; t++) x += voice[t].render() * seq.track[t].mix / 100.f;
        return x;
    }
    std::vector<float> run(long n) {
        std::vector<float> v((size_t)n);
        for (long i = 0; i < n; i++) v[(size_t)i] = tick();
        return v;
    }
};

static float peak(const std::vector<float>& v, size_t a = 0, size_t b = (size_t)-1) {
    float p = 0.f;
    for (size_t i = a; i < v.size() && i < b; i++) p = std::max(p, std::fabs(v[i]));
    return p;
}
static float maxJump(const std::vector<float>& v, size_t a, size_t b) {
    float j = 0.f;
    for (size_t i = a + 1; i < v.size() && i < b; i++) j = std::max(j, std::fabs(v[i] - v[i - 1]));
    return j;
}
// frequency from the zero crossings (upwards) of v[a..b)
static float freq(const std::vector<float>& v, size_t a, size_t b) {
    long first = -1, last = -1, n = 0;
    for (size_t i = a + 1; i < b && i < v.size(); i++)
        if (v[i - 1] <= 0.f && v[i] > 0.f) { if (first < 0) first = (long)i; last = (long)i; n++; }
    return n > 1 ? (float)(n - 1) * SR / (float)(last - first) : 0.f;
}

// MIDI helpers (grid channel 1, knobs channel 9)
static void gridPad(Control& c, int i, bool on) { c.midiIn(0x90, (uint8_t)(16 * (i / 8) + i % 8), on ? 127 : 0); }
static void tap(Control& c, int i) { gridPad(c, i, true); gridPad(c, i, false); }
static void top(Control& c, int b, bool on) { c.midiIn(0xB0, (uint8_t)(104 + b), on ? 127 : 0); }
static void topTap(Control& c, int b) { top(c, b, true); top(c, b, false); }
static void knob(Control& c, int k, int v) { c.midiIn(0xB8, (uint8_t)(k < 8 ? 21 + k : 41 + k - 8), (uint8_t)v); }
static void kpad(Control& c, int p) { c.midiIn(0x98, (uint8_t)Control::padNote(p), 127); c.midiIn(0x88, (uint8_t)Control::padNote(p), 0); }

// ------------------------------------------------------------------ parameters
static void testParams() {
    char b[16];
    CHECK(kLockables == 52 && kStepParams == 10);
    CHECK(isLockable(P_ALGO) && isLockable(P_SND) && isLockable(P_GLID) && isLockable(P_L2SYNC) && !isLockable(P_MIX) && !isLockable(P_SLID));
    for (int p = 0; p < P_COUNT; p++) {
        CHECK(def(p).def < def(p).count);
        CHECK(std::strlen(def(p).name) <= 4);
        for (int v = 0; v < def(p).count; v++) {      // every text fits a cell (5 characters)
            formatValue(p, v, b, sizeof(b), 0, 0);
            if (std::strlen(b) > 5) { std::printf("  long text: %s %d -> %s\n", def(p).longName, v, b); CHECK(false); }
            if (def(p).fmt == F_LSPD) { formatValue(p, v, b, sizeof(b), 0, 1); CHECK(std::strlen(b) <= 5); }
        }
    }
    for (int pg = 0; pg < kPages; pg++)
        for (int k = 0; k < kKnobs; k++) CHECK(knobParam(pg, k) >= -1 && knobParam(pg, k) < P_COUNT);
    formatValue(P_RATC, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "0.25"));
    formatValue(P_RATC, 3, b, sizeof(b)); CHECK(!std::strcmp(b, "1"));
    formatValue(P_RATA, 20, b, sizeof(b)); CHECK(!std::strcmp(b, "5.5"));
    formatValue(P_RATA, 35, b, sizeof(b)); CHECK(!std::strcmp(b, "16"));
    formatValue(P_ALGO, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "1"));
    formatValue(P_CUT, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "20k"));
    formatValue(P_CUT, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "20"));
    formatValue(P_REL, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "INF"));
    formatValue(P_TYPE, 2, b, sizeof(b)); CHECK(!std::strcmp(b, "HP12"));
    formatValue(P_TUNE, 12, b, sizeof(b)); CHECK(!std::strcmp(b, "-24"));
    formatValue(P_SND, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "---"));
    CHECK(std::fabs(fmTime(1) - 0.002f) < 1e-6f && std::fabs(fmTime(127) - 30.f) < 0.05f);
    for (int v = 1; v < 128; v++) CHECK(fmTimeIndex(fmTime(v)) == v);
    // algorithm diagrams: every node and edge is valid, one X carrier at least
    for (int a = 0; a < kAlgos; a++) {
        const AlgoDef& d = algoDef(a);
        int x = 0;
        for (int o = 0; o < 4; o++) x += d.node[o].role == 1;
        CHECK(x >= 1 && d.edges >= 1 && d.edges <= 4 && d.fb >= 0 && d.fb < 4);
    }
}

static void testFactory() {
    SoundPool p;
    loadFactoryPool(p);
    CHECK(p.count() == kFactorySounds && kFactorySounds >= 20);
    CHECK(p.get(1) && !std::strcmp(p.get(1)->name, "FM BASS"));
    CHECK(!p.get(kFactorySounds + 1) && p.firstFree() == kFactorySounds);
    for (int i = 1; i <= kFactorySounds; i++) {
        const Sound* s = p.get(i);
        CHECK(s && std::strlen(s->name) > 0 && s->v[li(P_SND)] == 0);
        for (int k = 0; k < kLockables; k++) CHECK(s->v[k] < def(kFirstLockable + k).count);
        if (verbose) std::printf("  %03d %s\n", i, s->name);
    }
    // same(): the pool sound equals the track values (SND apart)
    Seq seq;
    std::memcpy(seq.track[0].tp, p.get(2)->v, kLockables);
    seq.track[0].tp[li(P_SND)] = 2;
    CHECK(p.same(2, seq.track[0].tp));
    seq.track[0].tp[li(P_CUT)]++;
    CHECK(!p.same(2, seq.track[0].tp));
}

// ------------------------------------------------------------------ sequencer, values
static void testSeqValues() {
    Seq s;
    s.stepOn(0, 0); s.stepOn(0, 4);
    s.set(P_SLID, 0, 1, 4);
    s.start();
    std::vector<long> at;
    std::vector<bool> slide;
    for (long i = 0; i < STEP * 16 + 10; i++) {
        s.process(s.stepsPerSample(SR));
        for (int k = 0; k < s.ntrigs; k++) if (s.trigs[k].track == 0) { at.push_back(i); slide.push_back(s.trigs[k].slide); }
    }
    CHECK(at.size() == 3 && at[0] == 0 && at[1] == 4 * STEP && at[2] == 16 * STEP);
    CHECK(slide.size() == 3 && !slide[0] && slide[1] && !slide[2]);
    // value(): lock > sound > track
    uint8_t snd[kLockables];
    Sound::defaults(snd);
    snd[li(P_CUT)] = 40;
    s.track[1].tp[li(P_CUT)] = 90;
    CHECK(s.value(P_CUT, 1, -1, 0, nullptr) == 90);
    CHECK(s.value(P_CUT, 1, 3, 0, nullptr) == 90);
    CHECK(s.value(P_CUT, 1, 3, 0, snd) == 40);
    s.set(P_CUT, 1, 12, 3);
    CHECK(s.value(P_CUT, 1, 3, 0, snd) == 12 && s.value(P_CUT, 1, 4, 0, snd) == 40);
}

// ------------------------------------------------------------------ controllers
static void testControl() {
    Rig r;
    Control& c = r.ctrl;
    // the factory sounds fill page 1 of the pool: keep the first 25, the gestures on empty slots
    // are tested on page 1
    for (int i = 25; i < kSlots; i++) r.pool.remove(i);
    // mode 5 = SOUNDS; a pad with a sound loads it into the selected track
    topTap(c, TB_SOUNDS);
    CHECK(c.mode == GM_SOUNDS);
    tap(c, 1);                                              // slot 2: ACID FM
    CHECK(r.seq.get(P_SND, 0) == 2 && r.pool.same(2, r.seq.track[0].tp));
    CHECK(r.seq.track[0].tp[li(P_RES)] == r.pool.get(2)->v[li(P_RES)]);
    CHECK(c.nPreview == 1 && c.preview[0].len > 0.f);      // heard
    r.run(2 * kCtrlDiv);
    CHECK(r.voice[0].sounding());
    // LED: the track's slot amber, other sounds faint green, empty slots off
    c.computeLeds();
    CHECK(c.wantGrid[1] == L_AMBER && c.wantGrid[0] == L_GREEN_LOW && c.wantGrid[63] == L_OFF);
    // an empty pad saves the track's sound there (name of the sound it came from)
    r.seq.track[0].tp[li(P_CUT)] = 33;
    tap(c, 40);
    CHECK(r.pool.get(41) && r.pool.get(41)->v[li(P_CUT)] == 33 && !std::strcmp(r.pool.get(41)->name, "ACID FM"));
    CHECK(r.seq.get(P_SND, 0) == 41);
    // 6 held + pad: saves over a sound; 6 is a modifier, not REC
    r.seq.track[0].tp[li(P_CUT)] = 34;
    top(c, TB_RANDOM, true); tap(c, 40); top(c, TB_RANDOM, false);
    CHECK(r.pool.get(41)->v[li(P_CUT)] == 34 && c.mode == GM_SOUNDS);
    // 1 held + pad: clears the slot
    top(c, TB_RANGE, true); tap(c, 40); top(c, TB_RANGE, false);
    CHECK(!r.pool.get(41) && c.mode == GM_SOUNDS);
    // a track without a slot saves as USER nnn
    c.select(3);
    tap(c, 50);
    CHECK(r.pool.get(51) && !std::strcmp(r.pool.get(51)->name, "USER 051"));
    // 5 again: slots 65-128
    topTap(c, TB_SOUNDS);
    CHECK(c.mode == GM_SOUNDS && c.soundsPage == 1);
    // SND knob without a held step: browses the pool (loads the sound)
    c.select(2);
    kpad(c, PG_SYN1);
    CHECK(c.page == PG_SYN1);
    knob(c, 12, 0); knob(c, 12, 6);                         // SND from 0 upwards
    const int sl = r.seq.get(P_SND, 2);
    CHECK(sl > 0 && r.pool.same(sl, r.seq.track[2].tp));
    // a held step + SND: a sound lock on the step, the track sound unchanged
    topTap(c, 0);                                           // STEPS
    CHECK(c.mode == GM_STEPS);
    const uint8_t cutBefore = r.seq.track[2].tp[li(P_CUT)];
    gridPad(c, 5, true);
    knob(c, 12, 0); knob(c, 12, 30);
    gridPad(c, 5, false);
    CHECK(r.seq.locked(P_SND, 2, 5) && r.seq.get(P_SND, 2, 5) > 0 && r.seq.active(2, 5));
    CHECK(r.seq.track[2].tp[li(P_CUT)] == cutBefore);
    // pages: all eight available, knob of the FLTR page sets the cutoff of the track
    for (int p = kPads - 1; p >= 0; p--) { kpad(c, p); CHECK(c.page == p); }   // TRIG last (a second press: ARP)
    kpad(c, PG_FLTR);
    const int cut0 = r.seq.get(P_CUT, 2);
    knob(c, 0, 64); knob(c, 0, 20);
    CHECK(r.seq.get(P_CUT, 2) < cut0);
    // page pad held + knob: all tracks (SND excluded)
    c.midiIn(0x98, (uint8_t)Control::padNote(PG_AMP), 127);
    kpad(c, PG_AMP);
    c.midiIn(0x98, (uint8_t)Control::padNote(PG_AMP), 127);
    int vol[kTracks];
    for (int t = 0; t < kTracks; t++) vol[t] = r.seq.get(P_VOL, t);
    knob(c, 5, 64); knob(c, 5, 40);
    c.midiIn(0x88, (uint8_t)Control::padNote(PG_AMP), 0);
    for (int t = 0; t < kTracks; t++) CHECK(r.seq.get(P_VOL, t) < vol[t]);
}

#include "SeqGroove_additions.inc"

// ------------------------------------------------------------------ voices
static void testVoice() {
    // a default note: A4 (TUNE +9) for half a second, then silence and an idle voice
    {
        Rig r;
        r.seq.track[0].tp[li(P_TUNE)] = 36 + 9;
        r.seq.track[0].tp[li(P_ALEV)] = 0;                 // pure sine
        r.seq.track[0].tp[li(P_SUS)] = 127;
        r.seq.track[0].tp[li(P_REL)] = fmTimeIndex(0.05f);
        r.trigger(0, -1, -1, 0, 100, 0.5f, false);
        std::vector<float> v = r.run(48000);
        const float f = freq(v, 4800, 19200);
        if (verbose) std::printf("  sine note: %.2f Hz, peak %.3f\n", f, peak(v));
        CHECK(std::fabs(f - 440.f) < 1.f);
        CHECK(peak(v, 0, 24000) > 0.5f && peak(v, 0, 24000) < 1.2f);
        CHECK(peak(v, 30000) < 1e-4f);
        CHECK(!r.voice[0].sounding());
        // note +12 and velocity 50: an octave up, half the level
        r.trigger(0, -1, -1, 12, 50, 0.5f, false);
        v = r.run(24000);
        CHECK(std::fabs(freq(v, 4800, 19200) - 880.f) < 2.f);
        CHECK(peak(v, 2400, 20000) > 0.4f && peak(v, 2400, 20000) < 0.6f);
    }
    // retrigger while the gate is high: no click (sine, phase continues, envelope from its level)
    {
        Rig r;
        r.seq.track[0].tp[li(P_ALEV)] = 0;
        r.seq.track[0].tp[li(P_SUS)] = 127;
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        std::vector<float> a = r.run(10000);
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        std::vector<float> b = r.run(2000);
        a.insert(a.end(), b.begin(), b.end());
        const float j = maxJump(a, 9000, 11000), ref = maxJump(a, 8000, 9900);
        if (verbose) std::printf("  retrigger: max step %.4f (steady %.4f)\n", j, ref);
        CHECK(j < ref * 1.5f + 1e-3f);
    }
    // slide: legato (no retrigger) and glide to the new pitch over GLID
    {
        Rig r;
        r.seq.track[0].tp[li(P_ALEV)] = 0;
        r.seq.track[0].tp[li(P_SUS)] = 127;
        r.seq.track[0].tp[li(P_GLID)] = (uint8_t)fmTimeIndex(0.1f);
        r.trigger(0, -1, -1, 0, 100, 1.f, false);
        r.run(6000);
        r.trigger(0, -1, -1, 12, 100, 1.f, true);
        CHECK(!r.voice[0].retrig && r.voice[0].pitch < 1.f);
        std::vector<float> v = r.run(24000);
        const float mid = r.voice[0].pitch;
        CHECK(std::fabs(mid - 12.f) < 0.01f);
        CHECK(std::fabs(freq(v, 12000, 24000) - 523.25f) < 2.f);
        // the glide takes time: the first 20 ms are lower than the target
        CHECK(freq(v, 0, 960) < 450.f);
        // without slide: the pitch jumps
        r.trigger(0, -1, -1, 0, 100, 1.f, false);
        CHECK(r.voice[0].pitch == 0.f && r.voice[0].retrig);
    }
    // sound lock on a step: the step plays the pool sound (another algorithm), the next one the track
    {
        Rig r;
        r.seq.stepOn(0, 0); r.seq.stepOn(0, 1);
        r.seq.set(P_SND, 0, 4, 0);                         // step 1: slot 4 (BELL)
        r.seq.start();
        r.run(100);
        CHECK(r.voice[0].iv(P_RATA) == r.pool.get(4)->v[li(P_RATA)] && r.voice[0].snd == r.pool.values(4));
        r.run(STEP);
        CHECK(r.voice[0].snd == nullptr && r.voice[0].iv(P_RATA) == r.seq.track[0].tp[li(P_RATA)]);
    }
    // a knob turned during a note is heard at once (values read at the control rate)
    {
        Rig r;
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        r.run(1000);
        r.seq.track[0].tp[li(P_RATA)] = 10;
        r.run(64);
        CHECK(r.voice[0].prm.ratioA == 10);
    }
    // LFO on CUT: the voice value moves
    {
        Rig r;
        Track& T = r.seq.track[0];
        T.tp[li(P_CUT)] = 64;
        T.tp[li(P_L1DEST)] = 11;                           // CUT
        T.tp[li(P_L1DEPT)] = 64 + 32;
        T.tp[li(P_L1SPD)] = 127;                           // 10 Hz
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i < 20; i++) { r.run(480); lo = std::min(lo, r.voice[0].fv(P_CUT)); hi = std::max(hi, r.voice[0].fv(P_CUT)); }
        if (verbose) std::printf("  LFO on CUT: %.1f .. %.1f\n", lo, hi);
        CHECK(hi - lo > 40.f);
    }
    // every factory sound: a note of 0.4 s sounds, stays bounded, ends (infinite releases apart)
    {
        for (int i = 1; i <= kFactorySounds; i++) {
            Rig r;
            r.ctrl.loadSound(i - 1, 0, false);
            r.trigger(0, -1, -1, 0, 100, 0.4f, false);
            std::vector<float> v = r.run(48000 * 2);
            const float p = peak(v);
            bool finite = true;
            for (float x : v) if (!(std::fabs(x) < 10.f)) finite = false;
            if (verbose) std::printf("  %-14s peak %.2f\n", r.pool.get(i)->name, p);
            CHECK(finite && p > 0.05f && p < 3.f);
        }
    }
    // drum sounds: pitch drop made by the two LFOs (LFO 1 on TUNE, slowed down to a stop by LFO 2):
    // PUNCH KICK starts well above its TUNE and settles on it (zero crossings of a sine)
    {
        int kick = 0;
        for (int i = 0; i < kFactorySounds; i++) if (!std::strcmp(factorySound(i).name, "PUNCH KICK")) kick = i + 1;
        CHECK(kick > 0);
        if (kick > 0) {
            Rig r;
            r.ctrl.loadSound(kick - 1, 0, false);
            r.seq.track[0].tp[li(P_ALEV)] = 0;   // pure sine: one zero crossing per period
            r.trigger(0, -1, -1, 0, 100, 0.2f, false);
            std::vector<float> v = r.run(48000 / 4);
            auto hz = [&](int from, int to) {    // mean frequency between the first and last rising crossings
                int first = -1, last = -1, n = 0;
                for (int i = from + 1; i < to; i++) if (v[i - 1] < 0.f && v[i] >= 0.f) { if (first < 0) first = i; last = i; n++; }
                return n > 1 ? SR * (n - 1) / (last - first) : 0.f;
            };
            const float start = hz(0, 480), end = hz(7200, 12000);
            const float tune = 261.6256f * std::pow(2.f, (r.seq.track[0].tp[li(P_TUNE)] + def(P_TUNE).offset) / 12.f);
            if (verbose) std::printf("  PUNCH KICK pitch: %.0f Hz -> %.1f Hz (TUNE %.1f Hz)\n", start, end, tune);
            CHECK(start > 2.f * end && std::fabs(end / tune - 1.f) < 0.03f);
        }
    }
    // idle voices: nothing is computed (the engine is not called)
    {
        Rig r;
        r.trigger(0, -1, -1, 0, 100, 0.05f, false);
        r.run(48000 * 4);
        CHECK(!r.voice[0].sounding() && r.voice[0].render() == 0.f);
    }
}

// ------------------------------------------------------------------ polyphony limit
static int countSounding(const Rig& r) {
    int n = 0;
    for (int t = 0; t < kTracks; t++) n += r.voice[t].sounding() && !r.voice[t].stealing();
    return n;
}
static void testPolyphony() {
    Rig r;
    r.maxVoices = 6;
    for (int t = 0; t < kTracks; t++) {
        r.ctrl.loadSound(5, t, false);                 // SOFT PAD: held notes
        r.seq.track[t].tp[li(P_ATK)] = 20;
    }
    r.seq.track[3].tp[li(P_VOL)] = 30;                 // the quietest voice
    for (int t = 0; t < 6; t++) r.trigger(t, -1, -1, 0, 100, -1.f, false);
    r.run(24000);
    CHECK(countSounding(r) == 6);
    r.trigger(0, -1, -1, 2, 100, -1.f, false);         // the track's own voice: nothing stolen
    r.run(480);
    CHECK(countSounding(r) == 6);
    for (int t = 0; t < kTracks; t++) CHECK(!r.voice[t].stealing());
    r.trigger(6, -1, -1, 0, 100, -1.f, false);         // a 7th voice: the quietest is stolen
    CHECK(r.voice[3].stealing() && r.voice[3].sounding());
    CHECK(countSounding(r) == 6);
    // the stolen voice fades out (no step larger than at the start of the fade), then stops
    float prev = std::fabs(r.voice[3].render()), worst = 0.f, first = -1.f;
    for (int i = 0; i < 200 && r.voice[3].sounding(); i++) {
        const float x = std::fabs(r.voice[3].render());
        if (first < 0.f) first = prev;
        worst = std::max(worst, x);
        prev = x;
    }
    CHECK(!r.voice[3].sounding() && worst <= first * 1.5f + 1e-3f);
    r.run(480);
    CHECK(countSounding(r) == 6 && r.voice[6].sounding() && !r.voice[3].sounding());
    // a released note is stolen before a held one of the same level
    r.voice[1].release(0);
    r.voice[1].gate = false;
    r.run(48);
    r.trigger(7, -1, -1, 0, 100, -1.f, false);
    CHECK(r.voice[1].stealing());
    // the stolen track plays again at once, cleanly
    r.run(480);
    r.trigger(3, -1, -1, 0, 100, -1.f, false);
    r.run(4800);
    CHECK(r.voice[3].sounding() && countSounding(r) == 6);
    if (verbose) std::printf("  polyphony: 6 voices, stealing checked\n");
}

// ------------------------------------------------------------------ CPU
static double cpuRun(bool hq, bool idle, int maxVoices = kTracks) {
    Rig r;
    r.maxVoices = maxVoices;
    for (int t = 0; t < kTracks; t++) {
        r.voice[t].hq = hq;
        r.ctrl.loadSound(t % kFactorySounds, t, false);
        Track& T = r.seq.track[t];
        T.tp[li(P_HARM)] = 100;   // rich waves, drive, filter: the costly path
        T.tp[li(P_DRIV)] = 60;
        T.tp[li(P_CUT)] = 90;
        T.tp[li(P_TYPE)] = FT_LP24;
        T.tp[li(P_REL)] = 127;
        T.tp[li(P_L1DEST)] = 8; T.tp[li(P_L1DEPT)] = 80;
        T.tp[li(P_L2DEST)] = 11; T.tp[li(P_L2DEPT)] = 50;
        if (!idle) r.trigger(t, -1, -1, 0, 100, -1.f, false);
    }
    volatile float sink = 0.f;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 48000; i++) sink = sink + r.tick();
    (void)sink;
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
static void testCpu() {
    const double eco = cpuRun(false, false), hq = cpuRun(true, false), idle = cpuRun(false, true);
    const double eco6 = cpuRun(false, false, 6);
    std::printf("CPU: 8 voices sounding, 1 s of audio: Eco %.1f ms (%.2f %%), HQ %.1f ms (%.2f %%); 8 idle voices %.2f ms (%.3f %%)\n",
                eco * 1000, eco * 100, hq * 1000, hq * 100, idle * 1000, idle * 100);
    std::printf("CPU: 8 tracks, 6-voice limit (MetaModule), Eco %.1f ms (%.2f %%)\n", eco6 * 1000, eco6 * 100);
    CHECK(eco < 0.10 && idle < 0.01);
}

// ------------------------------------------------------------------ render (to listen)
static void putLE(FILE* f, uint32_t x, int n) { for (int i = 0; i < n; i++) std::fputc((int)((x >> (8 * i)) & 0xFF), f); }
static void writeWav(const std::string& path, const std::vector<float>& v) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::printf("cannot write %s\n", path.c_str()); return; }
    const uint32_t n = (uint32_t)v.size();
    std::fwrite("RIFF", 1, 4, f); putLE(f, 36 + 2 * n, 4); std::fwrite("WAVEfmt ", 1, 8, f);
    putLE(f, 16, 4); putLE(f, 1, 2); putLE(f, 1, 2); putLE(f, 48000, 4); putLE(f, 96000, 4); putLE(f, 2, 2); putLE(f, 16, 2);
    std::fwrite("data", 1, 4, f); putLE(f, 2 * n, 4);
    for (float x : v) { const float y = softClip(x * 0.5f); putLE(f, (uint32_t)(int16_t)(y * 32000.f), 2); }
    std::fclose(f);
}
static void render(const std::string& dir) {
    // each factory sound: a short phrase (root, fifth, octave, a long note)
    for (int i = 1; i <= kFactorySounds; i++) {
        Rig r;
        r.ctrl.loadSound(i - 1, 0, false);
        Track& T = r.seq.track[0];
        const int notes[4] = {0, 4, 7, 0};   // degrees in Chromatic: 0, +4, +7, 0
        const int at[4] = {0, 4, 8, 12};
        for (int k = 0; k < 4; k++) {
            r.seq.stepOn(0, at[k]);
            r.seq.set(P_NOTE, 0, 24 + notes[k], at[k]);
            r.seq.set(P_LEN, 0, k == 3 ? 10 : 6, at[k]);   // 8 steps, else 2
        }
        T.pat[0].last = 31;
        r.seq.start();
        std::vector<float> v = r.run(STEP * 32);
        char base[40];
        std::snprintf(base, sizeof(base), "%02d_%s.wav", i, r.pool.get(i)->name);
        for (char* c = base; *c; c++) if (*c == ' ') *c = '_';
        const std::string name = dir + "/" + base;
        writeWav(name.c_str(), v);
        std::printf("wrote %s\n", name.c_str());
    }
    // a demo: kick, snare, hat, bass with slides, e-piano chords on two tracks
    Rig r;
    const int snd[6] = {10, 11, 12, 2, 3, 3};   // FM KICK, FM SNARE, METAL HAT, ACID FM, E-PIANO x2
    for (int t = 0; t < 6; t++) r.ctrl.loadSound(snd[t] - 1, t, false);
    Seq& s = r.seq;
    for (int i = 0; i < 16; i += 4) s.stepOn(0, i);
    s.stepOn(1, 4); s.stepOn(1, 12);
    for (int i = 2; i < 16; i += 4) s.stepOn(2, i);
    const int bass[16] = {0, -1, 0, 12, -1, 0, 3, -1, 0, -1, 7, 5, -1, 3, 0, -1};
    for (int i = 0; i < 16; i++) if (bass[i] >= 0) {
        s.stepOn(3, i); s.set(P_NOTE, 3, 24 + bass[i], i);
        if (i == 3 || i == 11) s.set(P_SLID, 3, 1, i);
    }
    s.stepOn(4, 0); s.set(P_NOTE, 4, 24 + 3, 0); s.set(P_LEN, 4, 9, 0);
    s.stepOn(5, 0); s.set(P_NOTE, 5, 24 + 7, 0); s.set(P_LEN, 5, 9, 0);
    s.stepOn(4, 8); s.set(P_NOTE, 4, 24 + 5, 8); s.set(P_LEN, 4, 9, 8);
    s.stepOn(5, 8); s.set(P_NOTE, 5, 24 + 10, 8); s.set(P_LEN, 5, 9, 8);
    s.track[4].mix = s.track[5].mix = 70;
    s.start();
    std::vector<float> v = r.run(STEP * 64);
    writeWav(dir + "/demo_pattern.wav", v);
    std::printf("wrote %s/demo_pattern.wav\n", dir.c_str());
}

#include "SeqLfo_crossmod.inc"

#include "SeqSlots.inc"

#include "SeqMouse.inc"

static void clkPrepare(Seq& s) { for (int i = 0; i < 16; i++) s.setState(0, i, ST_STEP); s.track[0].p().first = 0; s.track[0].p().last = 15; }
static int clkRun(Seq& s) {
    s.process(s.stepsPerSample(48000.f));
    return s.ntrigs ? s.trigs[0].step : -1;
}
#include "SeqClock.inc"

int main(int argc, char** argv) {
    if (argc >= 3 && !std::strcmp(argv[1], "render")) { render(argv[2]); return 0; }
    verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    testParams();
    testFactory();
    testSeqValues();
    testControl();
    testSlots();
    testMouse();
    testClock();
    testSeqAdditions();
    testSeqAdditions2();
    testSeqAdditions3();
    testLfoCrossMod();
    testVoice();
    testPolyphony();
    testCpu();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
