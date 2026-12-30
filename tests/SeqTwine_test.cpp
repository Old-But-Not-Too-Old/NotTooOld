// SeqTwine tests: parameters and texts, factory sounds, sequencer values (lock > sound lock >
// track), controller layer (MIDI simulated: SOUNDS mode, POOL knob, pages, locks), Twine voices
// (note, velocity, retrigger without click, slide / legato, sound lock, drums struck, filter, idle
// voices, LFO), polyphony limit, CPU time (per engine and eight voices). Sequencer, controllers
// and LFOs come from SeqFM / SeqSampler (tests/SeqSampler_test.cpp). No Rack dependency.
//   ./tests/SeqTwine_test.sh [-v]            (compiles the Twine DSP once, then this file)
//   ./tests/SeqTwine_test.sh cpu             CPU time of every engine (one voice)
//   ./tests/SeqTwine_test.sh render <folder> one WAV per factory sound (a phrase), and a demo pattern
#include "SeqTwineControl.hpp"
#include "SeqTwineVoice.hpp"
#include "SeqTwineLfo.hpp"
#include "SeqTwineFactory.hpp"
#include "../twine/src/generated_syx_banks.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace stw;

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
    int maxVoices = kTracks;  // polyphony limit (module: POLY of the SETUP page)
    float blk[kBlock] = {};
    int bi = kBlock;
    Rig() {
        ctrl.seq = &seq;
        ctrl.pool = &pool;
        loadFactoryPool(pool);
    }
    void trigger(int t, int pat, int step, int note, int vel, float len, bool slide, int key = 0) {
        const int pt = pat < 0 ? seq.track[t].cur : pat;
        const uint8_t* snd = nullptr;
        if (step >= 0 && seq.locked(P_SND, t, step, pt)) snd = pool.values(seq.value(P_SND, t, step, pt, nullptr));
        limitVoices(voice, kTracks, t, maxVoices);
        lfos[t].trigger(seq, t, pt, step, snd);
        voice[t].trigger(seq, t, pt, step, snd, note, vel, len, slide, key, lfos[t].continuous ? lfos[t].mod : nullptr);
    }
    void renderBlock() {
        for (int i = 0; i < kBlock; i++) blk[i] = 0.f;
        float o[kBlock];
        for (int t = 0; t < kTracks; t++)
            if (voice[t].render(o))
                for (int i = 0; i < kBlock; i++) blk[i] += o[i] * seq.track[t].mix / 100.f;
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
        if (bi >= kBlock) { renderBlock(); bi = 0; }
        return blk[bi++];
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

// a pure sine: the two-operator FM engine (classic bank 1, engine 5) without modulation
static void sineSound(Track& T) {
    T.tp[li(P_MODE)] = MODE_CLASSIC;
    T.tp[li(P_BANK)] = 0;
    T.tp[li(P_TSND)] = (uint8_t)twineSoundValue(MODE_CLASSIC, 8, 4);
    T.tp[li(P_TIMB)] = 0;
    T.tp[li(P_SUS)] = 127;
}

// ------------------------------------------------------------------ parameters
static void testParams() {
    char b[16];
    CHECK(kLockables == 58 && kStepParams == 10 && kLfos == 4);
    CHECK(isLockable(P_MODE) && isLockable(P_SND) && isLockable(P_GLID) && isLockable(P_L4SYNC) && !isLockable(P_MIX) && !isLockable(P_SLID));
    CHECK(lfoParam(3, LK_SYNC) == P_L4SYNC && lfoParam(2, LK_SPD) == P_L3SPD);
    CHECK(kBanks == twine::kClassicBankCount && kBanks == twine::kFmBankCount && kTwineSounds == twine::kFmPatchesPerBank);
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
    // every lockable parameter is on a page
    for (int p = kFirstLockable; p < kFirstLockable + kLockables; p++) {
        bool found = false;
        for (int pg = 0; pg < kPages; pg++) for (int k = 0; k < kKnobs; k++) found = found || knobParam(pg, k) == p;
        CHECK(found);
    }
    CHECK(knobParam(PG_TWIN, 12) == P_SND);    // POOL where SND is on the SYN1 page of SeqFM
    formatValue(P_MODE, 1, b, sizeof(b)); CHECK(!std::strcmp(b, "FM"));
    formatValue(P_OCT, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "-2"));
    formatValue(P_FREQ, 24, b, sizeof(b)); CHECK(!std::strcmp(b, "+12"));
    formatValue(P_BANK, 11, b, sizeof(b)); CHECK(!std::strcmp(b, "12"));
    formatValue(P_CUT, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "20k"));
    formatValue(P_REL, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "INF"));
    formatValue(P_SND, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "---"));
    formatValue(P_POLY, 7, b, sizeof(b)); CHECK(!std::strcmp(b, "8"));
    formatValue(P_L4DEST, 7, b, sizeof(b)); CHECK(!std::strcmp(b, "SND"));
    // SND: in classic mode the 32 values cover the engines of the bank, every engine reachable
    for (int size = 7; size <= 8; size++) {
        int last = -1;
        for (int v = 0; v < kTwineSounds; v++) {
            const int s = twineSound(MODE_CLASSIC, size, v);
            CHECK(s == last || s == last + 1);
            last = s;
        }
        CHECK(last == size - 1);
        for (int s = 0; s < size; s++) CHECK(twineSound(MODE_CLASSIC, size, twineSoundValue(MODE_CLASSIC, size, s)) == s);
    }
    CHECK(twineSound(MODE_FM, 32, 17) == 17);
    for (int i = 0; i < kLfoDests; i++) CHECK(lfoDestParam(0, i) < 0 || isLockable(lfoDestParam(0, i)));
}

static void testFactory() {
    SoundPool p;
    loadFactoryPool(p);
    CHECK(p.count() == kFactorySounds && kFactorySounds >= 20);
    CHECK(p.get(1) && !std::strcmp(p.get(1)->name, "VA BASS"));
    CHECK(!p.get(kFactorySounds + 1) && p.firstFree() == kFactorySounds);
    for (int i = 1; i <= kFactorySounds; i++) {
        const Sound* s = p.get(i);
        CHECK(s && std::strlen(s->name) > 0 && s->v[li(P_SND)] == 0);
        for (int k = 0; k < kLockables; k++) CHECK(s->v[k] < def(kFirstLockable + k).count);
        if (verbose) {
            const int mode = s->v[li(P_MODE)], bank = s->v[li(P_BANK)];
            const int snd = twineSound(mode, bankSize(mode, bank), s->v[li(P_TSND)]);
            std::printf("  %03d %-16s %s %2d  %s\n", i, s->name, mode ? "FM  " : "CLAS", bank + 1,
                        mode ? fm6banks::kPatchNames[bank][snd] : twine::kClassicEngineNames[bank * 8 + snd]);
        }
    }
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
    uint8_t snd[kLockables];
    Sound::defaults(snd);
    snd[li(P_CUT)] = 40;
    s.track[1].tp[li(P_CUT)] = 90;
    CHECK(s.value(P_CUT, 1, -1, 0, nullptr) == 90);
    CHECK(s.value(P_CUT, 1, 3, 0, snd) == 40);
    s.set(P_CUT, 1, 12, 3);
    CHECK(s.value(P_CUT, 1, 3, 0, snd) == 12 && s.value(P_CUT, 1, 4, 0, snd) == 40);
    // POLY: global, set and read back
    s.set(P_POLY, 0, 3);
    CHECK(s.get(P_POLY, 5) == 3 && s.poly == 3);
}

// ------------------------------------------------------------------ controllers
static void testControl() {
    Rig r;
    Control& c = r.ctrl;
    topTap(c, TB_SOUNDS);
    CHECK(c.mode == GM_SOUNDS);
    tap(c, 1);                                              // slot 2: ACID LINE
    CHECK(r.seq.get(P_SND, 0) == 2 && r.pool.same(2, r.seq.track[0].tp));
    CHECK(r.seq.track[0].tp[li(P_BANK)] == r.pool.get(2)->v[li(P_BANK)]);
    CHECK(c.nPreview == 1 && c.preview[0].len > 0.f);
    r.run(2 * kCtrlDiv);
    CHECK(r.voice[0].sounding());
    c.computeLeds();
    CHECK(c.wantGrid[1] == L_AMBER && c.wantGrid[0] == L_GREEN_LOW && c.wantGrid[63] == L_OFF);
    r.seq.track[0].tp[li(P_CUT)] = 33;
    tap(c, 40);
    CHECK(r.pool.get(41) && r.pool.get(41)->v[li(P_CUT)] == 33 && !std::strcmp(r.pool.get(41)->name, "ACID LINE"));
    top(c, TB_RANGE, true); tap(c, 40); top(c, TB_RANGE, false);
    CHECK(!r.pool.get(41) && c.mode == GM_SOUNDS);
    // POOL knob (TWIN page, knob 13) without a held step: browses the pool
    topTap(c, 0);
    c.select(2);
    kpad(c, PG_TWIN);
    CHECK(c.page == PG_TWIN);
    knob(c, 12, 0); knob(c, 12, 6);
    const int sl = r.seq.get(P_SND, 2);
    CHECK(sl > 0 && r.pool.same(sl, r.seq.track[2].tp));
    // a held step + POOL: a sound lock on the step, the track sound unchanged
    const uint8_t cutBefore = r.seq.track[2].tp[li(P_CUT)];
    gridPad(c, 5, true);
    knob(c, 12, 0); knob(c, 12, 30);
    gridPad(c, 5, false);
    CHECK(r.seq.locked(P_SND, 2, 5) && r.seq.get(P_SND, 2, 5) > 0 && r.seq.active(2, 5));
    CHECK(r.seq.track[2].tp[li(P_CUT)] == cutBefore);
    // a held step + MODE / TIMB knobs: locks of the Twine parameters
    gridPad(c, 6, true);
    knob(c, 0, 0); knob(c, 0, 127);
    knob(c, 6, 64); knob(c, 6, 0);
    gridPad(c, 6, false);
    CHECK(r.seq.get(P_MODE, 2, 6) == MODE_FM && r.seq.locked(P_TIMB, 2, 6) && r.seq.get(P_TIMB, 2, 6) == 0);
    // pages: same pad order as SeqFM / SeqSampler; pad 3 has no page; LFO 3-4 page sets LFO 3 and 4
    CHECK(PG_TWIN == 1 && PG_FLTR == 3 && PG_AMP == 4 && PG_LFO12 == 5 && PG_MIX == 6 && PG_SETUP == 7);
    for (int p = kPads - 1; p >= 0; p--) { kpad(c, p); CHECK(c.page == (p == PG_NONE ? PG_FLTR : p)); }   // TRIG last; pad 3: page kept
    CHECK(c.page == PG_TRIG && !pageAvailable(PG_NONE) && altPage(PG_TWIN) < 0);
    // LFO pad: a press shows LFO12, another LFO34 (red pad), another LFO12; not after a knob was turned
    kpad(c, PG_LFO12);
    CHECK(c.page == PG_LFO12);
    c.computeLeds();
    CHECK(c.wantKnob[PG_LFO12] == L_AMBER);
    kpad(c, PG_LFO12);
    CHECK(c.page == PG_LFO34 && pagePadOf(c.page) == PG_LFO12 && !c.allTracks());
    c.computeLeds();
    CHECK(c.wantKnob[PG_LFO12] == L_RED);
    kpad(c, PG_LFO12);
    CHECK(c.page == PG_LFO12);
    kpad(c, PG_LFO12);
    CHECK(c.page == PG_LFO34);
    c.midiIn(0x98, (uint8_t)Control::padNote(PG_LFO12), 127);   // held + knob: all tracks, no toggle
    CHECK(c.allTracks());
    knob(c, 0, 10); knob(c, 0, 12);
    c.midiIn(0x88, (uint8_t)Control::padNote(PG_LFO12), 0);
    CHECK(c.page == PG_LFO34);
    kpad(c, PG_TRIG); kpad(c, PG_LFO12);                           // from another page: LFO12 first
    CHECK(c.page == PG_LFO12);
    kpad(c, PG_LFO12);
    CHECK(c.page == PG_LFO34);
    knob(c, 2, 0); knob(c, 2, 127);
    knob(c, 10, 0); knob(c, 10, 127);
    CHECK(r.seq.get(P_L3DEST, 2) == kLfoDests - 1 && r.seq.get(P_L4DEST, 2) == kLfoDests - 1 && r.seq.get(P_L1DEST, 2) == 0);
    // SETUP: POLY
    kpad(c, PG_SETUP);
    knob(c, 6, 127); knob(c, 6, 0);
    CHECK(r.seq.poly == 0);
}

#include "SeqGroove_additions.inc"

// ------------------------------------------------------------------ voices
static void testVoice() {
    // a sine note: A4 (FREQ +9) for half a second, then silence and an idle voice
    {
        Rig r;
        sineSound(r.seq.track[0]);
        r.seq.track[0].tp[li(P_FREQ)] = 12 + 9;
        r.seq.track[0].tp[li(P_REL)] = (uint8_t)fmTimeIndex(0.05f);
        r.trigger(0, -1, -1, 0, 100, 0.5f, false);
        std::vector<float> v = r.run(48000);
        const float f = freq(v, 4800, 19200);
        if (verbose) std::printf("  sine note: %.2f Hz, peak %.3f\n", f, peak(v));
        CHECK(std::fabs(f - 440.f) < 1.f);
        CHECK(peak(v, 0, 24000) > 0.2f && peak(v, 0, 24000) < 1.5f);
        CHECK(peak(v, 33000) < 1e-4f);
        CHECK(!r.voice[0].sounding());
        // note +12 and velocity 50: an octave up, half the level
        const float p100 = peak(v, 4800, 20000);
        r.trigger(0, -1, -1, 12, 50, 0.5f, false);
        v = r.run(24000);
        CHECK(std::fabs(freq(v, 4800, 19200) - 880.f) < 2.f);
        const float p50 = peak(v, 4800, 20000);
        if (verbose) std::printf("  velocity 50: %.3f / %.3f\n", p50, p100);
        CHECK(std::fabs(p50 / p100 - 0.5f) < 0.1f);
        // OCT +1, FINE +50: a quarter tone above A5
        r.seq.track[0].tp[li(P_OCT)] = 3;
        r.seq.track[0].tp[li(P_FINE)] = 100;
        r.trigger(0, -1, -1, 0, 100, 0.5f, false);
        v = r.run(24000);
        CHECK(std::fabs(freq(v, 4800, 19200) - 880.f * std::pow(2.f, 0.5f / 12.f)) < 3.f);
    }
    // retrigger while the gate is high: no click (envelope from its level)
    {
        Rig r;
        sineSound(r.seq.track[0]);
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
        sineSound(r.seq.track[0]);
        r.seq.track[0].tp[li(P_GLID)] = (uint8_t)fmTimeIndex(0.1f);
        r.trigger(0, -1, -1, 0, 100, 1.f, false);
        r.run(6000);
        r.trigger(0, -1, -1, 12, 100, 1.f, true);
        CHECK(!r.voice[0].retrig && r.voice[0].pitch < 1.f);
        std::vector<float> v = r.run(24000);
        CHECK(std::fabs(r.voice[0].pitch - 12.f) < 0.01f);
        CHECK(std::fabs(freq(v, 12000, 24000) - 523.25f) < 2.f);
        CHECK(freq(v, 0, 960) < 450.f);
        r.trigger(0, -1, -1, 0, 100, 1.f, false);
        CHECK(r.voice[0].pitch == 0.f && r.voice[0].retrig);
    }
    // sound lock on a step: the step plays the pool sound (another bank), the next one the track
    {
        Rig r;
        r.seq.stepOn(0, 0); r.seq.stepOn(0, 1);
        r.seq.set(P_SND, 0, 14, 0);                        // step 1: slot 14 (ANALOG KICK)
        r.seq.start();
        r.run(100);
        CHECK(r.voice[0].iv(P_BANK) == 2 && r.voice[0].snd == r.pool.values(14));
        r.run(STEP);
        CHECK(r.voice[0].snd == nullptr && r.voice[0].iv(P_BANK) == r.seq.track[0].tp[li(P_BANK)]);
    }
    // a knob turned during a note is heard at once (values read at the control rate)
    {
        Rig r;
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        r.run(1000);
        r.seq.track[0].tp[li(P_TIMB)] = 10;
        r.seq.track[0].tp[li(P_BANK)] = 3;
        r.run(64);
        CHECK(std::fabs(r.voice[0].tc.timbre - 10.f / 127.f) < 1e-6f && r.voice[0].tc.bank == 3);
    }
    // drums: the kick is struck by the note (Twine's trigger), loud at the start, then decays
    {
        Rig r;
        r.ctrl.loadSound(13, 0, false);                    // ANALOG KICK
        r.trigger(0, -1, -1, 0, 100, 0.1f, false);
        std::vector<float> v = r.run(48000);
        const float a = peak(v, 0, 4800), b = peak(v, 30000, 48000);
        if (verbose) std::printf("  kick: peak %.3f, after 0.6 s %.4f\n", a, b);
        CHECK(a > 0.3f && b < a * 0.05f);
        // struck again: loud again
        r.trigger(0, -1, -1, 0, 100, 0.1f, false);
        v = r.run(4800);
        CHECK(peak(v) > 0.3f);
    }
    // filter: LP24 at 200 Hz takes most of a bright sound away
    {
        Rig r1, r2;
        for (Rig* r : {&r1, &r2}) {
            Track& T = r->seq.track[0];
            T.tp[li(P_SUS)] = 127;
            T.tp[li(P_MORP)] = 127;                        // VA: saw
            T.tp[li(P_HARM)] = 0;
            T.tp[li(P_OCT)] = 3;
        }
        r2.seq.track[0].tp[li(P_CUT)] = 42;
        r1.trigger(0, -1, -1, 0, 100, -1.f, false);
        r2.trigger(0, -1, -1, 0, 100, -1.f, false);
        std::vector<float> a = r1.run(9600), b = r2.run(9600);
        double ea = 0.0, eb = 0.0;
        for (size_t i = 4800; i < a.size(); i++) { ea += a[i] * a[i]; eb += b[i] * b[i]; }
        if (verbose) std::printf("  filter 200 Hz: energy ratio %.4f\n", eb / ea);
        CHECK(eb < ea * 0.05);
    }
    // LFO on CUT: the voice value moves; LFO 4 on TIMB too
    {
        Rig r;
        Track& T = r.seq.track[0];
        T.tp[li(P_CUT)] = 64;
        T.tp[li(P_L1DEST)] = 8;                            // CUT
        T.tp[li(P_L1DEPT)] = 64 + 32;
        T.tp[li(P_L1SPD)] = 127;                           // 10 Hz
        T.tp[li(P_L4DEST)] = 4;                            // TIMB
        T.tp[li(P_L4DEPT)] = 64 + 32;
        T.tp[li(P_L4SPD)] = 120;
        r.trigger(0, -1, -1, 0, 100, -1.f, false);
        float lo = 1e9f, hi = -1e9f, tlo = 1e9f, thi = -1e9f;
        for (int i = 0; i < 20; i++) {
            r.run(480);
            lo = std::min(lo, r.voice[0].fv(P_CUT)); hi = std::max(hi, r.voice[0].fv(P_CUT));
            tlo = std::min(tlo, r.voice[0].fv(P_TIMB)); thi = std::max(thi, r.voice[0].fv(P_TIMB));
        }
        if (verbose) std::printf("  LFO 1 on CUT: %.1f .. %.1f, LFO 4 on TIMB: %.1f .. %.1f\n", lo, hi, tlo, thi);
        CHECK(hi - lo > 40.f && thi - tlo > 40.f);
    }
    // every factory sound: a note of 0.4 s sounds, stays bounded
    for (int i = 1; i <= kFactorySounds; i++) {
        Rig r;
        r.ctrl.loadSound(i - 1, 0, false);
        r.trigger(0, -1, -1, 0, 100, 0.4f, false);
        std::vector<float> v = r.run(48000 * 2);
        const float p = peak(v);
        bool finite = true;
        for (float x : v) if (!(std::fabs(x) < 10.f)) finite = false;
        if (verbose) std::printf("  %-16s peak %.2f\n", r.pool.get(i)->name, p);
        CHECK(finite && p > 0.05f && p < 3.f);
    }
    // every engine of both modes: a note sounds and stays finite (no engine left silent or wild)
    {
        int silentEngines = 0;
        for (int mode = 0; mode < kModes; mode++)
            for (int bank = 0; bank < kBanks; bank++) {
                const int n = bankSize(mode, bank);
                for (int s = 0; s < n; s += mode == MODE_FM ? 8 : 1) {
                    Rig r;
                    Track& T = r.seq.track[0];
                    T.tp[li(P_MODE)] = (uint8_t)mode;
                    T.tp[li(P_BANK)] = (uint8_t)bank;
                    T.tp[li(P_TSND)] = (uint8_t)twineSoundValue(mode, n, s);
                    T.tp[li(P_SUS)] = 127;
                    r.trigger(0, -1, -1, 0, 100, 0.5f, false);
                    std::vector<float> v = r.run(24000);
                    bool finite = true;
                    for (float x : v) if (!(std::fabs(x) < 10.f)) finite = false;
                    CHECK(finite);
                    if (peak(v) < 0.01f) {
                        silentEngines++;
                        std::printf("  quiet: %s bank %d sound %d (%s) peak %.4f\n", mode ? "FM" : "classic", bank + 1, s + 1,
                                    mode ? fm6banks::kPatchNames[bank][s] : twine::kClassicEngineNames[bank * 8 + s], peak(v));
                    }
                }
            }
        CHECK(silentEngines <= 2);
    }
    // idle voices: nothing is computed (the engine is not called)
    {
        Rig r;
        r.trigger(0, -1, -1, 0, 100, 0.05f, false);
        r.run(48000 * 4);
        float o[kBlock];
        CHECK(!r.voice[0].sounding() && !r.voice[0].render(o));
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
        r.ctrl.loadSound(6, t, false);                 // STRING MACHINE: held notes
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
    float o[kBlock], first = -1.f, worst = 0.f;
    for (int i = 0; i < 40 && r.voice[3].sounding(); i++) {
        if (!r.voice[3].render(o)) break;
        for (int k = 0; k < kBlock; k++) {
            if (first < 0.f) first = std::fabs(o[k]);
            worst = std::max(worst, std::fabs(o[k]));
        }
    }
    CHECK(!r.voice[3].sounding() && worst <= first * 1.5f + 0.05f);
    r.run(480);
    CHECK(countSounding(r) == 6 && r.voice[6].sounding() && !r.voice[3].sounding());
    // a released note is stolen before a held one of the same level
    r.voice[1].gate = false;
    r.run(48);
    r.trigger(7, -1, -1, 0, 100, -1.f, false);
    CHECK(r.voice[1].stealing());
    r.run(480);
    r.trigger(3, -1, -1, 0, 100, -1.f, false);
    r.run(4800);
    CHECK(r.voice[3].sounding() && countSounding(r) == 6);
}

// ------------------------------------------------------------------ CPU
static double seconds(const std::chrono::steady_clock::time_point& t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
// one second of audio, tracks 0..n-1 playing held notes (sounds from slots), filter and drive on
static double cpuRun(int n, const int* slots, bool idle = false) {
    Rig r;
    for (int t = 0; t < kTracks; t++) {
        r.ctrl.loadSound(slots[t % 8], t, false);
        Track& T = r.seq.track[t];
        T.tp[li(P_DRIV)] = 60;
        T.tp[li(P_CUT)] = 90;
        T.tp[li(P_SUS)] = 127;
        T.tp[li(P_REL)] = 127;
        T.tp[li(P_L1DEST)] = 8; T.tp[li(P_L1DEPT)] = 80;
        T.tp[li(P_L2DEST)] = 4; T.tp[li(P_L2DEPT)] = 70;
        if (!idle && t < n) r.trigger(t, -1, -1, 0, 100, -1.f, false);
    }
    volatile float sink = 0.f;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 48000; i++) sink = sink + r.tick();
    (void)sink;
    return seconds(t0);
}
static void testCpu() {
    const int mixed[8] = {0, 3, 5, 13, 14, 21, 22, 18};   // VA BASS, WAVE PAD, SUPERSAW, KICK, SNARE, FM E-PIANO, FM BASS, GRAIN CLOUD
    const double all = cpuRun(8, mixed), six = cpuRun(6, mixed), four = cpuRun(4, mixed), idle = cpuRun(0, mixed, true);
    std::printf("CPU (1 s of audio, held notes, drive + filter + 2 LFOs): 8 voices %.1f ms (%.2f %%), 6 voices %.2f %%, 4 voices %.2f %%; 8 idle %.3f %%\n",
                all * 1000, all * 100, six * 100, four * 100, idle * 100);
    CHECK(idle < 0.01);
}
// every engine alone (one voice, held note, post chain off): the costly ones first
static void cpuEngines() {
    struct E { double t; int mode, bank, s; };
    std::vector<E> e;
    for (int mode = 0; mode < kModes; mode++)
        for (int bank = 0; bank < kBanks; bank++) {
            const int n = bankSize(mode, bank);
            for (int s = 0; s < n; s += mode == MODE_FM ? 4 : 1) {
                Rig r;
                Track& T = r.seq.track[0];
                T.tp[li(P_MODE)] = (uint8_t)mode;
                T.tp[li(P_BANK)] = (uint8_t)bank;
                T.tp[li(P_TSND)] = (uint8_t)twineSoundValue(mode, n, s);
                T.tp[li(P_SUS)] = 127;
                T.tp[li(P_REL)] = 127;
                r.trigger(0, -1, -1, 0, 100, -1.f, false);
                r.run(4800);
                volatile float sink = 0.f;
                const auto t0 = std::chrono::steady_clock::now();
                for (int i = 0; i < 48000; i++) sink = sink + r.tick();
                (void)sink;
                e.push_back(E{seconds(t0), mode, bank, s});
            }
        }
    std::sort(e.begin(), e.end(), [](const E& a, const E& b) { return a.t > b.t; });
    double sum = 0.0;
    for (const E& x : e) sum += x.t;
    std::printf("CPU per engine (one voice, %% of one core): mean %.3f %%\n", sum / e.size() * 100);
    for (const E& x : e)
        std::printf("  %.3f %%  %s %2d/%2d  %s\n", x.t * 100, x.mode ? "FM  " : "CLAS", x.bank + 1, x.s + 1,
                    x.mode ? fm6banks::kPatchNames[x.bank][x.s] : twine::kClassicEngineNames[x.bank * 8 + x.s]);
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
    for (int i = 1; i <= kFactorySounds; i++) {
        Rig r;
        r.ctrl.loadSound(i - 1, 0, false);
        Track& T = r.seq.track[0];
        const int notes[4] = {0, 4, 7, 0};
        const int at[4] = {0, 4, 8, 12};
        for (int k = 0; k < 4; k++) {
            r.seq.stepOn(0, at[k]);
            r.seq.set(P_NOTE, 0, 24 + notes[k], at[k]);
            r.seq.set(P_LEN, 0, k == 3 ? 10 : 6, at[k]);
        }
        T.pat[0].last = 31;
        r.seq.start();
        std::vector<float> v = r.run(STEP * 32);
        char base[40];
        std::snprintf(base, sizeof(base), "%02d_%s.wav", i, r.pool.get(i)->name);
        for (char* c = base; *c; c++) if (*c == ' ') *c = '_';
        const std::string name = dir + "/" + base;
        writeWav(name, v);
        std::printf("wrote %s\n", name.c_str());
    }
    // a demo: kick, snare, hat, acid line with slides, chords, wave pad
    Rig r;
    const int snd[6] = {14, 15, 16, 2, 5, 4};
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
    s.stepOn(4, 8); s.set(P_NOTE, 4, 24 + 5, 8); s.set(P_LEN, 4, 9, 8);
    s.stepOn(5, 0); s.set(P_NOTE, 5, 24 + 7, 0); s.set(P_LEN, 5, 13, 0);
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
    if (argc >= 2 && !std::strcmp(argv[1], "cpu")) { cpuEngines(); testCpu(); return 0; }
    verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    std::printf("sizeof(Voice) %d bytes (+ Twine engine on the heap)\n", (int)sizeof(Voice));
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
