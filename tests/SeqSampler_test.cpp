// SeqSampler tests (V1): parameters, sequencer timing (swing, micro timing, retrigs, speeds,
// conditions, patterns), parameter locks, controller layer (MIDI simulated), LEDs, sample pool
// (WAV files written by the test), voices, CPU time of eight voices. No Rack dependency.
//   g++ -std=c++11 -O2 -I src tests/SeqSampler_test.cpp -o seqsampler_test && ./seqsampler_test [-v]
#include "SeqSamplerControl.hpp"
#include "SeqSamplerVoice.hpp"
#include "SeqSamplerLfo.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

using namespace ss;

static int failures = 0, checks = 0;
static bool verbose = false;
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static const float SR = 48000.f;
static const int kCtrlDivTest = 32;   // control block of the module

// runs the sequencer for n samples, returns the sample index of each trigger of track tr
static std::vector<long> run(Seq& s, long n, int tr = 0, std::vector<Trig>* all = nullptr) {
    std::vector<long> at;
    const double dt = s.stepsPerSample(SR);
    for (long i = 0; i < n; i++) {
        s.process(dt);
        for (int k = 0; k < s.ntrigs; k++) {
            if (s.trigs[k].track == tr) at.push_back(i);
            if (all) all->push_back(s.trigs[k]);
        }
    }
    return at;
}

static void testParams() {
    char b[16];
    formatValue(P_NOTE, 24, b, sizeof(b)); CHECK(!std::strcmp(b, "0"));
    formatValue(P_NOTE, 36, b, sizeof(b)); CHECK(!std::strcmp(b, "+12"));
    formatValue(P_LEN, 4, b, sizeof(b)); CHECK(!std::strcmp(b, "1"));
    formatValue(P_LEN, 15, b, sizeof(b)); CHECK(!std::strcmp(b, "INF"));
    formatValue(P_COND, 2, b, sizeof(b)); CHECK(!std::strcmp(b, "2:2"));
    formatValue(P_SPD, kRateX1, b, sizeof(b)); CHECK(!std::strcmp(b, "x1"));
    formatValue(P_PAN, 64, b, sizeof(b)); CHECK(!std::strcmp(b, "C"));
    formatValue(P_PAN, 40, b, sizeof(b)); CHECK(!std::strcmp(b, "L24"));
    formatValue(P_HOLD, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "NOTE"));
    formatValue(P_DEC, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "INF"));
    formatValue(P_BPM, 90, b, sizeof(b)); CHECK(!std::strcmp(b, "120"));
    formatValue(P_SMPL, 7, b, sizeof(b)); CHECK(!std::strcmp(b, "007"));
    formatValue(P_BITS, 4, b, sizeof(b)); CHECK(!std::strcmp(b, "12b"));
    CHECK(std::fabs(envTime(1) - 0.002f) < 1e-6f);
    CHECK(std::fabs(envTime(127) - 10.f) < 0.01f);
    CHECK(knobParam(PG_TRIG, 0) == P_NOTE && knobParam(PG_SRC, 8) == P_SMPL && knobParam(PG_AMP, 5) == P_VOL);
    CHECK(knobParam(PG_MIX, 3) == P_MIX && knobTrack(PG_MIX, 11, 0) == 3);
    CHECK(kLockables == 39 && isLockable(P_TUNE) && isLockable(P_VOL) && !isLockable(P_MIX) && !isLockable(P_NOTE));
    for (int p = 0; p < P_COUNT; p++) CHECK(def(p).def < def(p).count);
}

static void testSeq() {
    // 120 BPM: a step = 0.125 s = 6000 samples
    {
        Seq s;
        s.stepOn(0, 0); s.stepOn(0, 4);
        s.start();
        std::vector<long> at = run(s, 6000 * 16 + 10);
        CHECK(at.size() == 3);
        CHECK(at.size() >= 3 && at[0] == 0 && at[1] == 24000 && at[2] == 96000);   // loop of 16 steps
        if (verbose) for (long a : at) std::printf("  trig at %ld\n", a);
    }
    // swing 75 %: odd steps half a step late; micro timing +12/48 step
    {
        Seq s;
        s.track[0].swng = 25;
        s.stepOn(0, 0); s.stepOn(0, 1); s.stepOn(0, 2);
        s.set(P_MICR, 0, 23 + 12, 2);
        s.start();
        std::vector<long> at = run(s, 6000 * 4);
        CHECK(at.size() == 3 && at[1] == 9000 && at[2] == 13500);
    }
    // negative micro timing: earlier than the step
    {
        Seq s;
        s.stepOn(0, 1);
        s.set(P_MICR, 0, 23 - 12, 1);
        s.start();
        std::vector<long> at = run(s, 6000 * 2);
        CHECK(at.size() == 1 && at[0] == 4500);
    }
    // retrigs: 3 in the step, length divided
    {
        Seq s;
        s.stepOn(0, 0);
        s.set(P_RTRG, 0, 2, 0);
        s.start();
        std::vector<Trig> all;
        std::vector<long> at = run(s, 6000, 0, &all);
        CHECK(at.size() == 3 && at[1] == 2000 && at[2] == 4000);
        CHECK(!all.empty() && std::fabs(all[0].len - 0.125f / 3.f) < 1e-4f);
    }
    // speed x2 and /2
    {
        Seq s;
        for (int i = 0; i < 16; i++) { s.stepOn(0, i); s.stepOn(1, i); }
        s.track[0].spd = 9;   // x2
        s.track[1].spd = 3;   // /2
        s.start();
        std::vector<long> a = run(s, 12000, 0);
        CHECK(a.size() == 4 && a[1] == 3000);
        Seq s2 = s;
        s2.start();
        std::vector<long> b = run(s2, 24000, 1);
        CHECK(b.size() == 2 && b[1] == 12000);
    }
    // conditions: 1:2 plays on loops 1, 3...; range of 2 steps
    {
        Seq s;
        s.track[0].p().last = 1;
        s.stepOn(0, 0);
        s.set(P_COND, 0, 1, 0);   // 1:2
        s.start();
        std::vector<long> at = run(s, 6000 * 8);
        CHECK(at.size() == 2 && at[0] == 0 && at[1] == 24000);
    }
    // Fill states: a Fill step plays only in Fill, a "not in Fill" step only outside
    {
        Seq s;
        s.track[0].p().last = 0;
        s.setState(0, 0, ST_F);
        s.track[1].p().last = 0;
        s.setState(1, 0, ST_N);
        s.start();
        CHECK(run(s, 6000 * 2, 0).empty());
        s.fillMask = 1;                       // track A in Fill
        CHECK(run(s, 6000 * 2, 0).size() == 2);
        s.fillMask = 0;
        s.fillAll = true;
        CHECK(run(s, 6000 * 2, 1).empty());
        s.fillAll = false;
        CHECK(run(s, 6000 * 2, 1).size() == 2);
    }
    // Euclidean fill and rotation over the range
    {
        Seq s;
        Pattern& P = s.track[0].p();
        P.first = 4; P.last = 11;
        s.stepOn(0, 5);
        s.setState(0, 6, ST_F);
        s.euclid(0, 3, false);
        CHECK(s.active(0, 4) && s.active(0, 7) && s.active(0, 10) && !s.active(0, 5) && s.state(0, 6) == ST_F);
        s.set(P_TUNE, 0, 30, 4);
        P.rotate(true);                       // first step to the end, with its lock
        CHECK(s.active(0, 6) && s.active(0, 9) && s.active(0, 11) && s.state(0, 5) == ST_F && s.locked(P_TUNE, 0, 11));
        P.rotate(false);
        CHECK(s.active(0, 4) && s.locked(P_TUNE, 0, 4));
        s.euclid(0, 2, true);                 // Fill layer: hits 4 and 8; 4 is active, kept
        CHECK(s.state(0, 4) == ST_STEP && s.state(0, 8) == ST_F && s.state(0, 6) == 0);
    }
    // probability 0 never plays; mute; solo
    {
        Seq s;
        s.stepOn(0, 0); s.stepOn(1, 0); s.stepOn(2, 0);
        s.set(P_PROB, 0, 0, 0);
        s.toggleMute(1);
        s.start();
        std::vector<Trig> all;
        run(s, 100, 0, &all);
        CHECK(all.size() == 1 && all[0].track == 2);
        s.toggleSolo(1);    // un-mutes and solos track B
        CHECK(!s.track[1].mute && s.audible(1) && !s.audible(2));
    }
    // pattern change at the end of the loop
    {
        Seq s;
        s.track[0].p().last = 3;
        s.stepOn(0, 0);
        s.track[0].pat[1] = s.track[0].pat[0];
        s.track[0].pat[1].step[0].on = 0;
        s.track[0].pat[1].step[2].on = ST_STEP;
        s.start();
        run(s, 6000);
        s.setTarget(0, 1);
        CHECK(s.track[0].cur == 0);
        std::vector<long> at = run(s, 6000 * 6);
        CHECK(s.track[0].cur == 1);
        CHECK(at.size() == 1 && at[0] == 6000 * 5);   // step 3 of pattern B: base step 6, 5 steps after this run began
    }
    // locks: value of a step, track value elsewhere
    {
        Seq s;
        s.stepOn(0, 3);
        s.set(P_TUNE, 0, 30);
        s.set(P_TUNE, 0, 40, 3);
        CHECK(s.get(P_TUNE, 0) == 30 && s.get(P_TUNE, 0, 3) == 40 && s.get(P_TUNE, 0, 2) == 30);
        CHECK(s.locked(P_TUNE, 0, 3) && !s.locked(P_TUNE, 0, 2));
        s.clearLocks(0, 3, PG_AMP);
        CHECK(s.locked(P_TUNE, 0, 3));
        s.clearLocks(0, 3, PG_SRC);
        CHECK(!s.locked(P_TUNE, 0, 3));
        // first / last stay ordered
        s.set(P_FIRST, 0, 20);
        CHECK(s.track[0].p().last == 20);
        s.set(P_LAST, 0, 5);
        CHECK(s.track[0].p().first == 5);
    }
    // tempo change keeps running
    {
        Seq s;
        s.stepOn(0, 0); s.stepOn(0, 1);
        s.bpm = 60;
        s.start();
        std::vector<long> at = run(s, 12001);
        CHECK(at.size() == 2 && at[1] == 12000);
    }
}

// MIDI helpers
static void gridPad(Control& c, int i, bool on) { c.midiIn(0x90, (uint8_t)(16 * (i / 8) + i % 8), on ? 127 : 0); }
static void top(Control& c, int b, bool on) { c.midiIn(0xB0, (uint8_t)(104 + b), on ? 127 : 0); }
static void letter(Control& c, int t) { c.midiIn(0x90, (uint8_t)(16 * t + 8), 127); c.midiIn(0x90, (uint8_t)(16 * t + 8), 0); }
static void knob(Control& c, int k, int v) { c.midiIn(0xB8, (uint8_t)(k < 8 ? 21 + k : 41 + k - 8), (uint8_t)v); }
static void kpad(Control& c, int p) { c.midiIn(0x98, (uint8_t)Control::padNote(p), 127); c.midiIn(0x88, (uint8_t)Control::padNote(p), 0); }
static void arrowK(Control& c, int a, bool on) { c.midiIn(0xB8, (uint8_t)(114 + a), on ? 127 : 0); }

static void testControl() {
    Seq s;
    Pool pool;
    Control c;
    c.seq = &s;
    c.pool = &pool;
    // sorting
    CHECK(sourceOf(0x90) == SRC_GRID && sourceOf(0xB8) == SRC_KNOBS && sourceOf(0x93) == SRC_OTHER);
    // short press: on, then off
    gridPad(c, 5, true); gridPad(c, 5, false);
    CHECK(s.track[0].p().step[5].on == ST_STEP);
    gridPad(c, 5, true); gridPad(c, 5, false);
    CHECK(!s.track[0].p().step[5].on);
    // knob without pad held: track value; first CC is a reference (SRC knob 4 = STRT, 128 values)
    kpad(c, PG_SRC);
    CHECK(c.page == PG_SRC);
    knob(c, 3, 64);
    CHECK(s.get(P_STRT, 0) == 0);
    // value scaling: value 0, knob at 64: the 127 values left are spread over the 63 CC left
    knob(c, 3, 70);
    CHECK(s.get(P_STRT, 0) == 12);
    knob(c, 3, 127);
    CHECK(s.get(P_STRT, 0) == 127);           // both at the end: no offset any more
    knob(c, 3, 100);
    CHECK(s.get(P_STRT, 0) == 100);
    knob(c, 3, 101);
    CHECK(s.get(P_STRT, 0) == 101);           // aligned: one value per CC
    // pad held + knob: lock; the step stays on after release
    gridPad(c, 9, true);
    CHECK(c.nHeld == 1 && c.firstHeld() == 9);
    knob(c, 3, 102);
    CHECK(s.get(P_STRT, 0, 9) == 102 && s.locked(P_STRT, 0, 9) && s.get(P_STRT, 0) == 101);
    gridPad(c, 9, false);
    CHECK(s.track[0].p().step[9].on && c.nHeld == 0);
    // held on an existing step + knob: not switched off at release
    gridPad(c, 9, true);
    knob(c, 3, 103);
    gridPad(c, 9, false);
    CHECK(s.track[0].p().step[9].on && s.get(P_STRT, 0, 9) == 103);
    // two pads held: same change on each
    gridPad(c, 12, true); gridPad(c, 13, true);
    knob(c, 9, 10); knob(c, 9, 20);          // LEV 100: + 27 * 10 / 117
    CHECK(s.get(P_LEV, 0, 12) == 102 && s.get(P_LEV, 0, 13) == 102);
    // clear page locks (left arrow) while held
    arrowK(c, AR_LEFT, true); arrowK(c, AR_LEFT, false);
    CHECK(!s.locked(P_LEV, 0, 12) && !s.locked(P_LEV, 0, 13));
    gridPad(c, 12, false); gridPad(c, 13, false);
    // DOWN held + knob of a sound parameter: the track value, its locks removed from all the steps
    CHECK(s.locked(P_STRT, 0, 9));
    arrowK(c, AR_DOWN, true);
    knob(c, 3, 1);
    CHECK(s.get(P_STRT, 0) < 101 && !s.locked(P_STRT, 0, 9));
    arrowK(c, AR_DOWN, false);
    knob(c, 3, 0);
    CHECK(s.get(P_STRT, 0) == 0);             // knob at its end: so is the value
    // TUNE (49 values) over the whole travel
    knob(c, 0, 0);
    knob(c, 0, 127);
    CHECK(s.get(P_TUNE, 0) == 48);
    knob(c, 0, 64);
    CHECK(s.get(P_TUNE, 0) == 24);
    // PLAY (4 values)
    knob(c, 2, 0);
    knob(c, 2, 60);
    CHECK(s.get(P_PLAY, 0) == 1);
    knob(c, 2, 127);
    CHECK(s.get(P_PLAY, 0) == 3);
    // TRIG page without pad: defaults of new steps
    kpad(c, PG_TRIG);
    knob(c, 1, 50); knob(c, 1, 40);          // VEL 100 -> 100 - 100 * 10 / 50
    CHECK(s.track[0].trigDef[P_VEL] == 80);
    gridPad(c, 20, true); gridPad(c, 20, false);
    CHECK(s.track[0].p().step[20].v[P_VEL] == 80);
    gridPad(c, 20, true); gridPad(c, 20, false);
    // V2 page: refused, message
    kpad(c, PG_FX);
    CHECK(c.page == PG_TRIG && c.msgAge == 0.f);
    kpad(c, PG_FLTR);
    CHECK(c.page == PG_FLTR);
    kpad(c, PG_TRIG);
    // MIX page: knob k = track k
    kpad(c, PG_MIX);
    knob(c, 3, 10);                          // the physical knob 4 was left at 0: 100 + 27 * 10 / 127
    CHECK(s.track[3].mix == 102);
    knob(c, 11, 64); knob(c, 11, 60);
    CHECK(s.get(P_PAN, 3) == 60);
    kpad(c, PG_TRIG);

    // 1 held + pads: range; 1 held + one pad: first step, last kept
    s.track[0].p().clear();
    top(c, 0, true);
    gridPad(c, 11, true); gridPad(c, 11, false);
    gridPad(c, 4, true); gridPad(c, 4, false);
    top(c, 0, false);
    CHECK(s.track[0].p().first == 4 && s.track[0].p().last == 11 && c.mode == GM_STEPS);
    CHECK(!s.track[0].p().step[4].on && !s.track[0].p().step[11].on);   // not edited
    // 2 held + pad 3: Euclidean 3 over the range; 2 held + 1: rotation to the left
    top(c, 1, true);
    gridPad(c, 2, true); gridPad(c, 2, false);
    CHECK(s.active(0, 4) && s.active(0, 7) && s.active(0, 10));
    top(c, 0, true); top(c, 0, false);
    top(c, 1, false);
    CHECK(s.active(0, 6) && s.active(0, 9) && s.active(0, 11) && !s.active(0, 4));
    CHECK(c.mode == GM_STEPS);              // 2 and 1 used as modifiers: no mode change
    // 1 held + 2: continuous Fill
    top(c, 0, true); top(c, 1, true); top(c, 1, false); top(c, 0, false);
    CHECK(s.fillAll && c.mode == GM_STEPS);
    top(c, 0, true); top(c, 1, true); top(c, 1, false); top(c, 0, false);
    CHECK(!s.fillAll);
    // 2 held + A-H: Fill on that track until 2 is released
    top(c, 1, true);
    c.midiIn(0x90, 16 * 3 + 8, 127);
    CHECK(s.inFill(3) && !s.inFill(0));
    c.midiIn(0x90, 16 * 3 + 8, 0);
    CHECK(s.inFill(3));
    top(c, 1, false);
    CHECK(!s.inFill(3) && c.selected == 0);
    // FILL mode: pads edit the Fill layer; A-H held = Fill, short press also selects
    top(c, 1, true); top(c, 1, false);
    CHECK(c.mode == GM_FILL);
    gridPad(c, 8, true); gridPad(c, 8, false);
    CHECK(s.state(0, 8) == ST_F);
    gridPad(c, 6, true); gridPad(c, 6, false);
    CHECK(s.state(0, 6) == ST_N);           // step -> not in Fill
    c.midiIn(0x90, 16 * 0 + 8, 127);
    CHECK(s.inFill(0));
    c.tick(0.6f);
    c.midiIn(0x90, 16 * 0 + 8, 0);
    CHECK(!s.inFill(0));
    c.midiIn(0x90, 16 * 2 + 8, 127); c.midiIn(0x90, 16 * 2 + 8, 0);
    CHECK(c.selected == 2);
    // short press on the current mode: back to STEPS
    top(c, 1, true); top(c, 1, false);
    CHECK(c.mode == GM_STEPS);
    // 1 held + A-H: clears the track
    letter(c, 0);
    CHECK(c.selected == 0);
    top(c, 0, true); letter(c, 0); top(c, 0, false);
    CHECK(s.track[0].p().empty() && s.track[0].p().first == 0 && c.mode == GM_STEPS);
    // track selection, arrows
    letter(c, 2);
    CHECK(c.selected == 2);
    arrowK(c, AR_RIGHT, true); arrowK(c, AR_RIGHT, false);
    CHECK(c.selected == 3);
    // modes: SOLO (7) / MUTE (8) on A-H, toggled when released; tracks pressed together
    top(c, 7, true); top(c, 7, false);
    CHECK(c.mode == GM_MUTE);
    letter(c, 4);
    CHECK(s.track[4].mute && c.selected == 3);
    c.midiIn(0x90, 16 * 5 + 8, 127); c.midiIn(0x90, 16 * 6 + 8, 127);
    CHECK(!s.track[5].mute && !s.track[6].mute);          // not before the release
    c.midiIn(0x90, 16 * 5 + 8, 0);
    CHECK(!s.track[5].mute);                               // 6 still held
    c.midiIn(0x90, 16 * 6 + 8, 0);
    CHECK(s.track[5].mute && s.track[6].mute);
    letter(c, 5); letter(c, 6);
    CHECK(!s.track[5].mute && !s.track[6].mute);
    // A-H in another mode: muted track red (faint when not selected)
    top(c, 6, true); top(c, 6, false);
    CHECK(c.mode == GM_SOLO);
    letter(c, 4);
    CHECK(s.track[4].solo && !s.track[4].mute);
    letter(c, 4);
    CHECK(!s.track[4].solo);
    top(c, 6, true); top(c, 6, false);
    CHECK(c.mode == GM_STEPS);
    // 8 held + A-H in STEPS mode: marked, toggled when 8 is released, mode kept
    top(c, 7, true);
    letter(c, 1); letter(c, 2); letter(c, 2); letter(c, 0);
    CHECK(!s.track[1].mute && !s.track[0].mute);
    c.computeLeds();
    CHECK(c.wantGrid[64 + 1] == L_AMBER && c.wantGrid[64 + 2] == L_OFF);   // marked: amber
    top(c, 7, false);
    CHECK(s.track[1].mute && s.track[0].mute && !s.track[2].mute && c.mode == GM_STEPS && c.selected == 3);
    c.computeLeds();
    CHECK(c.wantGrid[64 + 1] == L_RED_LOW && c.wantGrid[64 + 0] == L_RED_LOW);
    c.select(1);
    c.computeLeds();
    CHECK(c.wantGrid[64 + 1] == L_RED);
    c.select(3);
    top(c, 7, true); letter(c, 1); letter(c, 0); top(c, 7, false);
    CHECK(!s.track[1].mute && !s.track[0].mute);
    // 7 held + A-H: solo
    top(c, 6, true); letter(c, 4); top(c, 6, false);
    CHECK(s.track[4].solo && c.mode == GM_STEPS);
    top(c, 6, true); top(c, 6, false);                     // SOLO mode, kept for the next check
    // a long press does not change the mode
    top(c, 3, true); c.tick(0.6f); top(c, 3, false);
    CHECK(c.mode == GM_SOLO);
    // KEYS: preview with the pad's note
    top(c, 3, true); top(c, 3, false);
    c.nPreview = 0;
    gridPad(c, 56 + 2, true);    // bottom row, column 2: note 2 - 12 = -10
    CHECK(c.nPreview == 1 && c.preview[0].track == 3 && c.preview[0].note == -10);
    gridPad(c, 56 + 2, false);
    // KEYS in a scale (minor): degrees, a row = 3 degrees; transposed by TRSP
    s.scale = 2;
    c.nPreview = 0;
    gridPad(c, 56 + 2, true); gridPad(c, 56 + 2, false);    // degree 2 - 7 = -5: -12 + 3
    gridPad(c, 48 + 0, true); gridPad(c, 48 + 0, false);    // degree 3 - 7 = -4: -12 + 5
    CHECK(c.nPreview == 4 && c.preview[0].note == -9 && c.preview[1].off && c.preview[2].note == -7);
    // the release of a keyboard pad is sent for the track and pad that played it
    c.nPreview = 0;
    gridPad(c, 56 + 2, true);
    c.select(4);
    gridPad(c, 56 + 2, false);
    c.select(3);
    CHECK(c.nPreview == 2 && !c.preview[0].off && c.preview[0].key == 59 && c.preview[1].off && c.preview[1].track == 3 && c.preview[1].key == 59);
    s.track[3].trsp = 24 + 2;
    c.nPreview = 0;
    gridPad(c, 56 + 7, true); gridPad(c, 56 + 7, false);    // degree 0 + 2: +3 semitones
    CHECK(c.nPreview == 2 && c.preview[0].note == 3);
    c.computeLeds();
    CHECK(c.wantGrid[56 + 7] == L_AMBER_LOW && c.wantGrid[56 + 6] == L_GREEN_LOW);   // root
    CHECK(c.wantGrid[56 + 5] == L_AMBER && c.wantGrid[48 + 2] == L_AMBER);          // degree -2 + 2: sample pitch
    s.track[3].trsp = 24;
    s.scale = 0;
    // PATTERN: pad (track, pattern 5); copy with 2 held
    top(c, 2, true); top(c, 2, false);
    CHECK(c.mode == GM_PATTERN);
    gridPad(c, 8 * 5 + 4, true); gridPad(c, 8 * 5 + 4, false);
    CHECK(s.track[5].target == 4 && s.track[5].cur == 4);   // stopped: immediate
    for (int i = 0; i < 20; i++) c.computeLeds();             // PATTERN view: non-empty patterns faint amber
    CHECK(c.wantGrid[8 * 0 + 0] == L_GREEN && c.wantGrid[8 * 2 + 5] == L_OFF);
    s.track[2].pat[5].step[0].on = ST_STEP;
    for (int i = 0; i < 20; i++) c.computeLeds();
    CHECK(c.wantGrid[8 * 2 + 5] == L_AMBER_LOW);
    s.track[2].pat[5].clear();
    s.track[1].pat[0].clear();
    s.track[1].pat[0].step[7].on = ST_STEP;
    s.track[1].pat[0].last = 30;
    top(c, 1, true);
    gridPad(c, 8 * 1 + 0, true); gridPad(c, 8 * 1 + 0, false);     // source B1
    gridPad(c, 8 * 6 + 2, true); gridPad(c, 8 * 6 + 2, false);     // destination G3
    top(c, 1, false);
    CHECK(c.mode == GM_PATTERN);
    CHECK(s.track[6].pat[2].step[7].on == ST_STEP && s.track[6].pat[2].last == 30 && s.track[6].cur == 0);
    // 3 held + pad of column 4 (any row): all tracks to pattern 4; 3 held shows the patterns
    top(c, 0, true); top(c, 0, false);
    CHECK(c.mode == GM_STEPS);
    top(c, 2, true);
    c.computeLeds();
    CHECK(c.gridView() == GM_PATTERN);
    gridPad(c, 8 * 6 + 3, true); gridPad(c, 8 * 6 + 3, false);
    top(c, 2, false);
    CHECK(c.mode == GM_STEPS && !s.state(3, 8 * 6 + 3));
    for (int t = 0; t < kTracks; t++) CHECK(s.track[t].target == 3 && s.track[t].cur == 3);
    for (int t = 0; t < kTracks; t++) s.setTarget(t, 0);
    // 3 + 1: temporary save of all tracks; edits; 3 + 2: recall
    s.track[2].p().clear();
    s.stepOn(2, 5);
    s.track[2].tp[P_VOL - kFirstLockable] = 90;
    top(c, 2, true); top(c, 0, true); top(c, 0, false); top(c, 2, false);
    CHECK(s.snapValid && c.mode == GM_STEPS);
    s.stepOn(2, 9);
    s.stepOff(2, 5);
    s.track[2].tp[P_VOL - kFirstLockable] = 20;
    s.setTarget(2, 4);
    top(c, 2, true); top(c, 1, true); top(c, 1, false); top(c, 2, false);
    CHECK(s.active(2, 5) && !s.active(2, 9) && s.track[2].tp[P_VOL - kFirstLockable] == 90 && s.track[2].cur == 0);
    CHECK(c.mode == GM_STEPS && !s.fillAll);
    // 6 held + A-H: random notes in the scale, one octave around, on the steps that are on
    s.scale = 10;                 // major pentatonic
    s.track[2].p().clear();
    for (int i = 0; i < 16; i++) s.stepOn(2, i);
    top(c, 5, true); letter(c, 2); top(c, 5, false);
    {
        bool varied = false, inRange = true;
        for (int i = 0; i < 64; i++) {
            const int d = s.track[2].p().step[i].v[P_NOTE] + def(P_NOTE).offset;
            if (i >= 16) { if (d != 0) inRange = false; continue; }
            if (d < -5 || d > 5) inRange = false;
            if (d != 0) varied = true;
        }
        CHECK(varied && inRange && c.mode == GM_STEPS && c.selected == 3);
    }
    s.scale = 0;
    // play from the up arrow
    arrowK(c, AR_UP, true);
    CHECK(c.togglePlay);
    // LEDs: a step on shows green on the grid, page pad amber on the knob controller
    {
        Seq s2;
        Control c2;
        c2.seq = &s2;
        Out o;
        while (c2.out.pop(o)) {}
        s2.stepOn(0, 3);
        for (int i = 0; i < 40; i++) {
            c2.tick(0.001f);
        }
        bool gridGreen = false, pageAmber = false;
        int n = 0;
        while (c2.out.pop(o)) {
            n++;
            if (o.port == SRC_GRID && o.b[0] == 0x90 && o.b[1] == 3 && o.b[2] == L_GREEN) gridGreen = true;
            if (o.port == SRC_KNOBS && o.b[0] == 0x98 && o.b[1] == 9 && o.b[2] == L_AMBER) pageAmber = true;
        }
        CHECK(gridGreen && pageAmber);
        // nothing changed: only the slow refresh is sent
        int again = 0;
        for (int i = 0; i < 10; i++) c2.tick(0.001f);
        while (c2.out.pop(o)) again++;
        CHECK(again == 0);
        if (verbose) std::printf("  LED messages for a full controller update: %d\n", n);
    }
}

// ---- WAV files written by the test
static void putLE(std::vector<uint8_t>& v, uint32_t x, int n) { for (int i = 0; i < n; i++) v.push_back((uint8_t)(x >> (8 * i))); }
static bool writeWav(const std::string& path, int channels, int bits, int frames, float rate, float (*f)(int, int)) {
    std::vector<uint8_t> d;
    const int bytes = bits / 8;
    const uint32_t dataBytes = (uint32_t)(frames * channels * bytes);
    d.insert(d.end(), {'R', 'I', 'F', 'F'}); putLE(d, 36 + dataBytes, 4);
    d.insert(d.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}); putLE(d, 16, 4);
    putLE(d, 1, 2); putLE(d, channels, 2); putLE(d, (uint32_t)rate, 4);
    putLE(d, (uint32_t)rate * channels * bytes, 4); putLE(d, channels * bytes, 2); putLE(d, bits, 2);
    d.insert(d.end(), {'d', 'a', 't', 'a'}); putLE(d, dataBytes, 4);
    for (int i = 0; i < frames; i++)
        for (int c = 0; c < channels; c++) {
            const double x = f(i, c);
            const int32_t v = (int32_t)std::lround(x * (bits == 16 ? 32767.0 : 8388607.0));
            putLE(d, (uint32_t)v, bytes);
        }
    FILE* fp = std::fopen(path.c_str(), "wb");
    if (!fp) return false;
    std::fwrite(d.data(), 1, d.size(), fp);
    std::fclose(fp);
    return true;
}
static float ramp(int i, int c) { return (i % 1000) / 1000.f - (c == 0 ? 0.f : 0.2f); }   // mono: ramp - 0.1
static float half(int, int) { return 0.5f; }

static void testPoolVoice() {
    const std::string dir = "seqsampler_test_wavs";
    MKDIR(dir.c_str());
    CHECK(writeWav(dir + "/b_ramp.wav", 2, 16, 1000, 48000.f, ramp));
    CHECK(writeWav(dir + "/a_half.wav", 1, 24, 48000, 24000.f, half));
    FILE* bad = std::fopen((dir + "/c_bad.wav").c_str(), "wb");
    if (bad) { std::fputs("not a wav", bad); std::fclose(bad); }

    Pool pool;
    pool.requestFolder(dir);
    pool.runAll();
    const Sample* a = pool.get(1);
    const Sample* b = pool.get(2);
    CHECK(a && b && !pool.get(3));                 // sorted by name; the bad file is refused
    CHECK(pool.lastError.load() == 2);
    if (a && b) {
        CHECK(a->name == "a_half" && a->frames == 48000 && a->rate == 24000.f);
        CHECK(b->frames == 1000 && b->data.size() == 1000);   // stereo file: mono in the pool
        CHECK(std::fabs(b->at(500) - 0.4f) < 1e-3f);       // (L + R) / 2 = (0.5 + 0.3) / 2
        CHECK(std::fabs(a->at(100) - 0.5f) < 1e-3f);
        CHECK(std::fabs(a->peakMax[10] - 0.5f) < 1e-3f);
        CHECK(pool.used.load() == a->bytes() + b->bytes());
    }

    // voice: forward playback of the ramp, original speed
    VoiceSetup vs;
    for (int i = 0; i < kLockables; i++) vs.v[i] = (uint8_t)def(kFirstLockable + i).def;
    vs.smpl = 2;
    vs.v[P_ATK - kFirstLockable] = 0;
    Voice v;
    v.start(pool.get(2), vs, SR);
    CHECK(v.active);
    float mL = 0, mR = 0, pL = 0, pR = 0;
    for (int i = 0; i < 600; i++) { mL = mR = pL = pR = 0; v.render(pool, SR, mL, mR, pL, pR); }
    CHECK(std::fabs(mL - 0.499f) < 0.01f && mR == mL);   // after the 32-sample attack; mono
    for (int i = 0; i < 500; i++) v.render(pool, SR, mL, mR, pL, pR);
    CHECK(!v.active);                                 // end of sample
    // reverse
    vs.v[P_PLAY - kFirstLockable] = PLAY_REV;
    v.start(pool.get(2), vs, SR);
    for (int i = 0; i < 100; i++) { mL = mR = pL = pR = 0; v.render(pool, SR, mL, mR, pL, pR); }
    CHECK(mL > 0.75f && mL < 0.82f);
    // loop: still playing long after the end
    vs.v[P_PLAY - kFirstLockable] = PLAY_LOOP;
    v.start(pool.get(2), vs, SR);
    for (int i = 0; i < 5000; i++) v.render(pool, SR, mL, mR, pL, pR);
    CHECK(v.active);
    // ping-pong
    vs.v[P_PLAY - kFirstLockable] = PLAY_PING;
    v.start(pool.get(2), vs, SR);
    for (int i = 0; i < 5000; i++) v.render(pool, SR, mL, mR, pL, pR);
    CHECK(v.active && v.pos >= 0 && v.pos < 1000);
    // tune +12: twice as fast; sample rate of the file taken into account
    vs.v[P_PLAY - kFirstLockable] = PLAY_FWD;
    vs.v[P_TUNE - kFirstLockable] = 36;
    vs.smpl = 1;
    v.start(pool.get(1), vs, SR);
    CHECK(std::fabs(v.inc - 1.0) < 1e-9);             // 24 kHz file, one octave up
    vs.v[P_TUNE - kFirstLockable] = 24;
    // decay: stops
    vs.v[P_DEC - kFirstLockable] = 20;
    vs.v[P_PLAY - kFirstLockable] = PLAY_LOOP;
    vs.len = 0.01f;
    vs.smpl = 2;
    v.start(pool.get(2), vs, SR);
    for (int i = 0; i < 48000; i++) v.render(pool, SR, mL, mR, pL, pR);
    CHECK(!v.active);
    // pad released (KEYS / REC), HOLD = NOTE, DEC 20: the voice decays and stops; other pad: no effect
    vs.len = -1.f;
    TrackVoice kv;
    kv.trigger(pool.get(2), vs, SR, 5);
    for (int i = 0; i < 4800; i++) kv.render(pool, SR, mL, mR, pL, pR);
    CHECK(kv.v[kv.cur].active && kv.v[kv.cur].holdInfinite);
    kv.release(6);
    CHECK(kv.v[kv.cur].holdInfinite);
    kv.release(5);
    for (int i = 0; i < 48000; i++) kv.render(pool, SR, mL, mR, pL, pR);
    CHECK(!kv.v[kv.cur].active);
    // HOLD with a time: the release changes nothing
    vs.v[P_HOLD - kFirstLockable] = 100;
    kv.trigger(pool.get(2), vs, SR, 5);
    kv.release(5);
    CHECK(!kv.v[kv.cur].holdInfinite && kv.v[kv.cur].holdLeft > 0.5f);
    vs.v[P_HOLD - kFirstLockable] = 0;
    vs.v[P_DEC - kFirstLockable] = 127;
    // pan hard left
    vs.v[P_PLAY - kFirstLockable] = PLAY_FWD;
    vs.v[P_PAN - kFirstLockable] = 0;
    vs.smpl = 1;
    v.start(pool.get(1), vs, SR);
    for (int i = 0; i < 100; i++) { mL = mR = pL = pR = 0; v.render(pool, SR, mL, mR, pL, pR); }
    CHECK(pR == 0.f && pL > 0.4f && mR > 0.4f);
    vs.v[P_PAN - kFirstLockable] = 64;
    // track: a new trigger fades the previous voice out
    TrackVoice tv;
    tv.trigger(pool.get(1), vs, SR);
    for (int i = 0; i < 100; i++) tv.render(pool, SR, mL, mR, pL, pR);
    tv.trigger(pool.get(1), vs, SR);
    const int old = 1 - tv.cur;
    CHECK(tv.v[old].active && tv.v[old].fade == kFadeSamples && tv.v[tv.cur].active);
    for (int i = 0; i < kFadeSamples + 1; i++) tv.render(pool, SR, mL, mR, pL, pR);
    CHECK(!tv.v[old].active && tv.v[tv.cur].active);
    // replacing the sample stops the voice
    pool.requestFile(0, dir + "/b_ramp.wav");
    pool.runAll();
    tv.render(pool, SR, mL, mR, pL, pR);
    CHECK(!tv.v[tv.cur].active);
    CHECK(pool.get(1) && pool.get(1)->frames == 1000);
    // clear
    pool.requestClear();
    pool.runAll();
    CHECK(!pool.get(1) && !pool.get(2) && pool.used.load() == 0);

    // CPU: eight stereo voices, looping, with drive and bit reduction
    CHECK(writeWav(dir + "/d_long.wav", 2, 16, 96000, 48000.f, ramp));
    pool.requestFile(0, dir + "/d_long.wav");
    pool.runAll();
    vs.smpl = 1;
    vs.v[P_PLAY - kFirstLockable] = PLAY_LOOP;
    vs.v[P_OVER - kFirstLockable] = 40;
    vs.v[P_BITS - kFirstLockable] = 4;
    TrackVoice tracks[8];
    for (int t = 0; t < 8; t++) tracks[t].trigger(pool.get(1), vs, SR);
    const auto t0 = std::chrono::steady_clock::now();
    float sum = 0.f;
    for (int i = 0; i < 48000; i++)
        for (int t = 0; t < 8; t++) { tracks[t].render(pool, SR, mL, mR, pL, pR); sum += pL; }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("CPU: 8 voices, 1 s of audio in %.1f ms (%.2f %% of real time on this PC)%s\n", ms, ms / 10.0, sum == 12345.f ? " " : "");
    std::remove((dir + "/a_half.wav").c_str());
    std::remove((dir + "/b_ramp.wav").c_str());
    std::remove((dir + "/c_bad.wav").c_str());
    std::remove((dir + "/d_long.wav").c_str());
}

// ------------------------------------------------------------------ filter (FLTR page)
static float sine200(int i, int) { return 0.5f * std::sin(6.2831853f * 200.f * i / 48000.f); }
static float sine750(int i, int) { return 0.5f * std::sin(6.2831853f * 750.f * i / 48000.f); }
static float sine1k(int i, int) { return 0.5f * std::sin(6.2831853f * 1000.f * i / 48000.f); }
static float sine8k(int i, int) { return 0.5f * std::sin(6.2831853f * 8000.f * i / 48000.f); }
// cutoff knob value nearest to hz
static int cutFor(float hz) { return (int)std::lround((std::log2(hz) - kCutMin) / (kCutMax - kCutMin) * 127.f); }
static void fset(VoiceSetup& vs, int p, int v) { vs.v[p - kFirstLockable] = (uint8_t)v; }
// rms of the voice output over [from, to) samples (looping sample)
static float vrms(const Pool& pool, Voice& v, int from, int to, const float* mod = nullptr, float* jump = nullptr) {
    double acc = 0.0;
    float prev = 0.f, j = 0.f;
    for (int i = 0; i < to; i++) {
        if (mod && i % 32 == 0) v.modulate(mod);
        float mL = 0, mR = 0, pL = 0, pR = 0;
        v.render(pool, SR, mL, mR, pL, pR);
        if (i >= from) { acc += (double)mL * mL; if (i > from) j = std::max(j, std::fabs(mL - prev)); }
        prev = mL;
    }
    if (jump) *jump = j;
    return (float)std::sqrt(acc / (to - from));
}

static void testFilter() {
    CHECK(isLockable(P_CUT) && isLockable(P_KTRK) && knobParam(PG_FLTR, 0) == P_CUT && knobParam(PG_FLTR, 6) == P_KTRK && knobParam(PG_FLTR, 7) < 0);
    CHECK(pageAvailable(PG_FLTR) && !pageAvailable(PG_FX));
    // same pad order as SeqFM / SeqTwine: TRIG SRC (FX) FLTR AMP LFO MIX SETUP
    CHECK(PG_SRC == 1 && PG_FX == 2 && PG_FLTR == 3 && PG_AMP == 4 && PG_LFO == 5 && PG_MIX == 6 && PG_SETUP == 7);
    CHECK(lfoDestParam(0, kLfoDests - 2) == P_CUT && lfoDestParam(1, kLfoDests - 1) == P_RES && !lfoAtTrigger(P_CUT));
    char b[16];
    formatValue(P_L1DEST, kLfoDests - 2, b, sizeof(b));
    CHECK(!std::strcmp(b, "CUT"));
    formatValue(P_CUT, 127, b, sizeof(b));
    CHECK(!std::strcmp(b, "20k"));
    formatValue(P_FTYPE, FT_HP12, b, sizeof(b));
    CHECK(!std::strcmp(b, "HP12"));
    CHECK(std::fabs(std::exp2(cutLog2((float)cutFor(1000.f))) - 1000.f) < 40.f);

    const std::string dir = "seqsampler_test_wavs";
    MKDIR(dir.c_str());
    float (*fn[5])(int, int) = {sine200, sine750, sine1k, sine8k, half};
    for (int k = 0; k < 5; k++) CHECK(writeWav(dir + "/f" + std::to_string(k) + ".wav", 1, 16, 48000, 48000.f, fn[k]));
    Pool pool;
    pool.requestFolder(dir);
    pool.runAll();
    CHECK(pool.get(4) && pool.get(5));
    VoiceSetup d;
    for (int i = 0; i < kLockables; i++) d.v[i] = (uint8_t)def(kFirstLockable + i).def;
    fset(d, P_PLAY, PLAY_LOOP);
    Voice v;
    // level of a voice: sample n (1..4), from 0.1 s to 0.3 s
    auto level = [&](VoiceSetup vs, int n, const float* mod = nullptr, float* jump = nullptr) {
        vs.smpl = n;
        v.start(pool.get(n), vs, SR);
        return vrms(pool, v, 4800, 14400, mod, jump);
    };
    const float ref = 0.5f / std::sqrt(2.f);
    // default: open, not computed, the sound unchanged
    CHECK(std::fabs(level(d, 4) - ref) < 0.01f && !v.fUsed && !v.fOn);
    // LP24 at 1 kHz: 200 Hz passes, 8 kHz is gone (-72 dB in theory)
    VoiceSetup lp = d;
    fset(lp, P_CUT, cutFor(1000.f));
    const float lp200 = level(lp, 1), lp8k = level(lp, 4);
    CHECK(v.fUsed && v.fOn);
    CHECK(lp200 > 0.97f * ref && lp200 < 1.03f * ref && lp8k < 0.002f * ref);
    // LP12: less steep
    fset(lp, P_FTYPE, FT_LP12);
    const float lp12 = level(lp, 4);
    CHECK(lp12 > lp8k && lp12 < 0.03f * ref);
    // HP12 at 1 kHz: the reverse
    fset(lp, P_FTYPE, FT_HP12);
    CHECK(level(lp, 1) < 0.06f * ref && level(lp, 4) > 0.97f * ref);
    // HP fully closed (CUT 0), no envelope: not computed
    VoiceSetup hp = d;
    fset(hp, P_FTYPE, FT_HP12);
    fset(hp, P_CUT, 0);
    CHECK(std::fabs(level(hp, 1) - ref) < 0.01f && !v.fUsed);
    // resonance: a boost at the cutoff
    fset(lp, P_FTYPE, FT_LP24);
    const float r0 = level(lp, 3);
    fset(lp, P_RES, 120);
    const float r1 = level(lp, 3);
    CHECK(r0 < 0.8f * ref && r1 > 2.f * r0);
    std::printf("  filter: LP24 1k -> 200 Hz %.3f, 8 kHz %.5f; LP12 8 kHz %.4f; at the cutoff RES 0 %.3f, RES 120 %.3f (x ref)\n",
                lp200 / ref, lp8k / ref, lp12 / ref, r0 / ref, r1 / ref);
    // envelope: CUT 20 Hz, ENV +64 (8 octaves), short decay: 1 kHz heard at the start, not after
    VoiceSetup e = d;
    fset(e, P_CUT, 0);
    fset(e, P_FENV, 128);
    fset(e, P_FDEC, 60);                                  // 0.11 s
    e.smpl = 3;
    v.start(pool.get(3), e, SR);
    CHECK(v.fUsed);
    const float early = vrms(pool, v, 40, 200), late = vrms(pool, v, 9600, 19200);   // late: 0.2..0.4 s
    CHECK(early > 0.5f * ref && late < 0.01f * ref);
    // negative envelope from an open cutoff: used (it closes)
    fset(e, P_CUT, 127);
    fset(e, P_FENV, 0);                                   // -64
    fset(e, P_FDEC, 127);
    v.start(pool.get(3), e, SR);
    CHECK(v.fUsed && vrms(pool, v, 2000, 4000) < 0.05f * ref);
    // attack: the filter opens slowly
    fset(e, P_CUT, 0);
    fset(e, P_FENV, 128);
    fset(e, P_FATK, 80);                                  // 0.42 s
    v.start(pool.get(3), e, SR);
    const float a0 = vrms(pool, v, 100, 960), a1 = vrms(pool, v, 24000, 28800);
    CHECK(a0 < 0.05f * ref && a1 > 0.5f * ref);
    // key tracking: 750 Hz one octave up (1.5 kHz) through LP24 at 1 kHz; KTRK 127 moves the cutoff too
    VoiceSetup kt = lp;
    fset(kt, P_RES, 0);
    kt.note = 12;
    const float k0 = level(kt, 2);
    fset(kt, P_KTRK, 127);
    const float k1 = level(kt, 2);
    CHECK(k1 > 2.5f * k0 && k1 > 0.8f * ref);
    // LFO on CUT: an open filter closed during the sound
    float mod[kLockables] = {};
    mod[P_CUT - kFirstLockable] = -80.f;
    CHECK(level(d, 4, mod) < 0.01f * ref && v.fUsed);
    // sweep through the open zone: no jump (200 Hz sine; largest step 0.013)
    float jump = 0.f;
    {
        VoiceSetup sw = d;
        sw.smpl = 1;
        v.start(pool.get(1), sw, SR);
        float m2[kLockables] = {};
        float last = 0.f;
        for (int i = 0; i < 40000; i++) {             // before the loop point of the sample
            if (i % 32 == 0) { m2[P_CUT - kFirstLockable] = -40.f * (0.5f - 0.5f * std::cos(6.2831853f * i / 12000.f)); v.modulate(m2); }
            float mL = 0, mR = 0, pL = 0, pR = 0;
            v.render(pool, SR, mL, mR, pL, pR);
            if (i > 100) jump = std::max(jump, std::fabs(mL - last));
            last = mL;
        }
    }
    std::printf("  filter: largest step of a 200 Hz sine while an LFO sweeps the cutoff in and out of the open zone: %.4f\n", jump);
    CHECK(jump < 0.015f);
    // a lock on a step: the voice of the trigger takes it
    {
        Seq s;
        s.set(P_CUT, 0, 30, 4);
        CHECK(s.locked(P_CUT, 0, 4) && s.get(P_CUT, 0, 4) == 30 && s.get(P_CUT, 0) == 127);
    }
    // CPU: eight voices, LP24 with resonance and envelope, against eight open filters
    VoiceSetup c = d;
    fset(c, P_CUT, 60);
    fset(c, P_RES, 80);
    fset(c, P_FENV, 100);
    fset(c, P_FDEC, 90);
    c.smpl = 5;
    d.smpl = 5;
    double ms[2];
    float sum = 0.f;
    for (int k = 0; k < 2; k++) {
        TrackVoice tr[8];
        for (int t = 0; t < 8; t++) tr[t].trigger(pool.get(5), k ? c : d, SR);
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 48000; i++) {
            float mL = 0, mR = 0, pL = 0, pR = 0;
            for (int t = 0; t < 8; t++) tr[t].render(pool, SR, mL, mR, pL, pR);
            sum += pL;
        }
        ms[k] = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
    std::printf("CPU: 8 voices, 1 s: filters open %.1f ms (%.2f %%), LP24 + RES + ENV %.1f ms (%.2f %%)%s\n",
                ms[0], ms[0] / 10.0, ms[1], ms[1] / 10.0, sum == 12345.f ? " " : "");
    for (int k = 0; k < 5; k++) std::remove((dir + "/f" + std::to_string(k) + ".wav").c_str());
}

// scale, TRSP and MUTA on the triggers
static void testScale() {
    char b[16];
    formatValue(P_NOTE, 24 + 2, b, sizeof(b), 1); CHECK(!std::strcmp(b, "+4"));    // major: degree 2 = +4
    formatValue(P_NOTE, 24 - 1, b, sizeof(b), 1); CHECK(!std::strcmp(b, "-1"));
    formatValue(P_NOTE, 24 + 7, b, sizeof(b), 1); CHECK(!std::strcmp(b, "+12"));
    formatValue(P_SCALE, 21, b, sizeof(b)); CHECK(!std::strcmp(b, "HUMI"));
    CHECK(scaleDef(21).n == 7 && !std::strcmp(scaleDef(26).name, "Neapolitan minor"));
    CHECK(degreeToSemis(10, -1) == -3 && degreeToSemis(10, 5) == 12 && degreeToSemis(0, -13) == -13);
    CHECK(knobParam(PG_TRIG, 7) == P_MUTA && knobParam(PG_TRIG, 12) == P_TRSP && knobParam(PG_SETUP, 3) == P_SCALE);
    for (int i = 0; i < kScales; i++) CHECK(std::strlen(scaleDef(i).shortName) <= 4);

    Seq s;
    s.scale = 2;                               // minor
    s.track[0].p().step[0].on = ST_STEP;
    s.track[0].p().step[0].v[P_NOTE] = 24 + 2; // degree 2 = +3
    s.track[0].p().last = 0;
    s.track[0].trsp = 24 + 1;                  // + one degree: degree 3 = +5
    s.start();
    std::vector<Trig> all;
    run(s, 48000, 0, &all);
    CHECK(!all.empty());
    bool ok = true;
    for (const Trig& g : all) if (g.note != 5) ok = false;
    CHECK(ok);
    // MUTA 100 %: always a nearby degree (1..7 away), never the written one
    s.track[0].trsp = 24;
    s.track[0].p().step[0].v[P_MUTA] = 100;
    s.start();
    all.clear();
    run(s, 48000 * 4, 0, &all);
    int same = 0, far = 0, distinct = 0;
    bool seen[200] = {};
    for (const Trig& g : all) {
        if (g.note == 3) same++;
        if (g.note < 3 - 12 || g.note > 3 + 12) far++;
        if (!seen[g.note + 100]) { seen[g.note + 100] = true; distinct++; }
    }
    CHECK(all.size() > 20 && same == 0 && far == 0 && distinct >= 6);
    CHECK(s.track[0].p().step[0].v[P_NOTE] == 24 + 2);   // the written note is kept
    // MUTA 30 %: mostly the written note
    s.track[0].p().step[0].v[P_MUTA] = 30;
    s.start();
    all.clear();
    run(s, 48000 * 4, 0, &all);
    same = 0;
    for (const Trig& g : all) if (g.note == 3) same++;
    CHECK(same > (int)all.size() / 2 && same < (int)all.size());
    // retrigs of one pass keep the same note
    s.track[0].p().step[0].v[P_MUTA] = 100;
    s.track[0].p().step[0].v[P_RTRG] = 3;
    s.track[0].p().last = 3;                   // steps 1-3 off: one pass every 4 steps
    s.start();
    all.clear();
    run(s, 48000 * 4, 0, &all);
    bool groups = all.size() >= 8;
    for (size_t i = 0; i + 3 < all.size(); i += 4)
        if (all[i].note != all[i + 1].note || all[i].note != all[i + 3].note) groups = false;
    CHECK(groups);
    if (verbose) {
        std::printf("  MUTA 100 %% on degree 2 of minor (+3):");
        for (size_t i = 0; i < all.size() && i < 40; i += 4) std::printf(" %+d", all[i].note);
        std::printf("\n");
    }
}

// runs sequencer and controller together (a tick every 32 samples); steps fired on track tr
static void adv(Seq& s, Control& c, long n, int tr = -1, std::vector<int>* fired = nullptr) {
    const double dt = s.stepsPerSample(SR);
    for (long i = 0; i < n; i++) {
        s.process(dt);
        for (int k = 0; k < s.ntrigs; k++) if (fired && s.trigs[k].track == tr) fired->push_back(s.trigs[k].step);
        if (i % 32 == 0) c.tick(32.f / SR);
    }
}
static void letterOn(Control& c, int t, bool on) { c.midiIn(0x90, (uint8_t)(16 * t + 8), on ? 127 : 0); }
static const long STEP = 6000;   // samples per step at 120 BPM

// REC mode, page pad held + knob (all tracks), A-H + 1 (clear the trigs)
static void testRec() {
    Seq s;
    Control c;
    c.seq = &s;
    top(c, 5, true); top(c, 5, false);
    CHECK(c.mode == GM_REC);
    // stopped: heard, not written
    c.nPreview = 0;
    letter(c, 1);
    CHECK(c.nPreview == 2 && c.preview[0].track == 1 && c.preview[1].off && s.track[1].p().empty() && c.selected == 0);
    c.nPreview = 0;
    // QUANT on: a hit at step 4.2 goes on step 5 (index 4), MICR untouched
    s.start();
    adv(s, c, (long)(4.2 * STEP));
    letter(c, 1);
    CHECK(s.active(1, 4) && s.track[1].p().step[4].v[P_MICR] == 23);
    // QUANT off: a hit at 6.8 goes on step index 7 with MICR -10/48; not played again in this pass
    s.quant = 0;
    adv(s, c, (long)(2.6 * STEP));
    std::vector<int> fired;
    letter(c, 1);
    CHECK(s.active(1, 7) && s.track[1].p().step[7].v[P_MICR] + def(P_MICR).offset == -10);
    adv(s, c, 2 * STEP, 1, &fired);
    CHECK(fired.empty());
    // a step already there, hit just before it: not played twice
    s.track[1].p().step[11].on = ST_STEP;
    s.track[1].p().step[11].v[P_MICR] = 23;
    s.quant = 1;
    adv(s, c, (long)(1.8 * STEP), 1, &fired);       // now 10.6 (step 11 evaluated, queued)
    letter(c, 1);
    adv(s, c, 2 * STEP, 1, &fired);
    CHECK(fired.empty());
    // next loop: 4, 7, 11 each once
    fired.clear();
    adv(s, c, 16 * STEP, 1, &fired);
    CHECK(fired.size() == 3 && fired[0] == 4 && fired[1] == 7 && fired[2] == 11);
    // LEN = time held: two steps
    letterOn(c, 2, true);
    adv(s, c, 2 * STEP);
    letterOn(c, 2, false);
    {
        int on = -1;
        for (int i = 0; i < kSteps; i++) if (s.active(2, i)) on = i;
        CHECK(on >= 0 && s.track[2].p().step[on].v[P_LEN] == 6);   // lenSteps(6) = 2
    }
    // grid = keyboard of the selected track (degree of the pad, scale)
    s.scale = 1;
    c.select(3);
    gridPad(c, 56 + 2, true); gridPad(c, 56 + 2, false);           // degree 2 - 7 = -5
    {
        int on = -1;
        for (int i = 0; i < kSteps; i++) if (s.active(3, i)) on = i;
        CHECK(on >= 0 && s.track[3].p().step[on].v[P_NOTE] + def(P_NOTE).offset == -5);
    }
    s.scale = 0;
    // 1 + A-H held: erases the steps passed
    for (int i = 0; i < 16; i++) s.stepOn(4, i);
    top(c, 0, true); letterOn(c, 4, true);
    adv(s, c, 6 * STEP);
    letterOn(c, 4, false); top(c, 0, false);
    {
        int n = 0;
        for (int i = 0; i < 16; i++) if (s.active(4, i)) n++;
        CHECK(n >= 9 && n <= 11 && s.track[4].p().last == 15 && c.mode == GM_REC);
    }
    // knob automation: SRC page, STRT turned over several steps -> locks on the steps passed (on)
    for (int i = 0; i < 16; i++) s.stepOn(3, i);
    kpad(c, PG_SRC);
    knob(c, 3, 0);
    for (int j = 1; j <= 20; j++) { knob(c, 3, j * 5); adv(s, c, 2000); }
    {
        int locked = 0;
        for (int i = 0; i < 16; i++) if (s.locked(P_STRT, 3, i)) locked++;
        CHECK(locked >= 5 && locked <= 9);
        CHECK(s.get(P_STRT, 3) == 0);                          // the track value is untouched
        if (verbose) {
            std::printf("  REC automation, STRT locks:");
            for (int i = 0; i < 16; i++) if (s.locked(P_STRT, 3, i)) std::printf(" %d:%d", i + 1, s.get(P_STRT, 3, i));
            std::printf("\n");
        }
    }
    adv(s, c, 8000);                                           // knob stopped: no more locks
    {
        int locked = 0;
        for (int i = 0; i < 16; i++) if (s.locked(P_STRT, 3, i)) locked++;
        adv(s, c, 4 * STEP);
        int again = 0;
        for (int i = 0; i < 16; i++) if (s.locked(P_STRT, 3, i)) again++;
        CHECK(again == locked);
    }
    s.stop();
    // page pad held + knob: same change on all tracks (each from its own value)
    s.track[5].tp[P_LEV - kFirstLockable] = 50;
    c.midiIn(0x98, (uint8_t)Control::padNote(PG_SRC), 127);   // held
    CHECK(c.allTracks());
    knob(c, 9, 64); knob(c, 9, 74);                             // LEV: 100 + 27 * 10 / 63 = 104
    c.midiIn(0x88, (uint8_t)Control::padNote(PG_SRC), 0);
    CHECK(!c.allTracks() && c.lastKnobAll);
    CHECK(s.get(P_LEV, 0) == 104 && s.get(P_LEV, 7) == 104 && s.get(P_LEV, 5) == 54);
    knob(c, 9, 84);
    CHECK(s.get(P_LEV, 3) > 104 && s.get(P_LEV, 0) == 104);     // pad released: selected track only
    // A-H held + 2: trigs of the pattern cleared, range and settings kept; 1 + A-H still clears the track
    top(c, 0, true); top(c, 0, false);                         // STEPS
    s.track[6].p().clear();
    s.track[6].p().last = 31;
    s.stepOn(6, 3); s.stepOn(6, 20);
    s.track[6].p().lock[3][0] = 5;
    s.track[6].spd = 3;
    letterOn(c, 6, true); top(c, 1, true); top(c, 1, false); letterOn(c, 6, false);
    CHECK(s.track[6].p().empty() && s.track[6].p().last == 31 && s.track[6].spd == 3 && c.mode == GM_STEPS);
    s.stepOn(6, 3);
    top(c, 0, true); letter(c, 6); top(c, 0, false);
    CHECK(s.track[6].p().empty() && s.track[6].p().last == 15 && s.track[6].spd == kRateX1);
}

// LFOs: texts, shapes, speeds (Hz, tempo), modes, fade, modulation, locks, voice, CPU
static LfoSettings lfoSet(int spd, int wave, int mode, int sync = 0, int phas = 0, int fade = 0, int dest = 0, int dept = 64) {
    LfoSettings s;
    s.v[LK_SPD] = spd; s.v[LK_WAVE] = wave; s.v[LK_DEST] = dest; s.v[LK_DEPT] = dept;
    s.v[LK_MODE] = mode; s.v[LK_FADE] = fade; s.v[LK_PHAS] = phas; s.v[LK_SYNC] = sync;
    return s;
}
static void testLfo() {
    char b[16];
    formatValue(P_L1SPD, 72, b, sizeof(b)); CHECK(!std::strcmp(b, "0.50"));
    formatValue(P_L1SPD, 127, b, sizeof(b)); CHECK(!std::strcmp(b, "10"));
    formatValue(P_L1SPD, 0, b, sizeof(b), 0, 1); CHECK(!std::strcmp(b, "1"));
    formatValue(P_L2SPD, 56, b, sizeof(b), 0, 1); CHECK(!std::strcmp(b, "1B"));
    formatValue(P_L2SPD, 64, b, sizeof(b), 0, 1); CHECK(!std::strcmp(b, "1.5B"));
    formatValue(P_L1DEPT, 32, b, sizeof(b)); CHECK(!std::strcmp(b, "-32"));
    formatValue(P_L1PHAS, 64, b, sizeof(b)); CHECK(!std::strcmp(b, "180"));
    formatValue(P_L2DEST, 1, b, sizeof(b)); CHECK(!std::strcmp(b, "TUNE"));
    formatValue(P_L2WAVE, 3, b, sizeof(b)); CHECK(!std::strcmp(b, "SRND"));
    CHECK(kLockables == 39 && isLockable(P_L2SYNC) && isLockable(P_KTRK) && !isLockable(P_MIX));
    CHECK(pageAvailable(PG_LFO) && knobParam(PG_LFO, 0) == P_L1SPD && knobParam(PG_LFO, 9) == P_L2WAVE && lfoParam(1, LK_SYNC) == P_L2SYNC);
    for (int i = 1; i < kLfoDests; i++) CHECK(isLockable(lfoDestParam(0, i)));

    const float dt = 32.f / SR;
    const double stepSec = 15.0 / 120;
    // sine at 0.5 Hz: back to its phase after 2 s, bounded
    {
        Lfo L;
        const LfoSettings st = lfoSet(72, LW_SIN, LM_FREE);
        L.reset(st);
        const double T = 1.0 / lfoHz(72);
        float lo = 1, hi = -1;
        const int n = (int)(T / dt + 0.5);
        for (int i = 0; i < n; i++) { L.advance(st, dt, stepSec); const float v = L.value(st); lo = std::min(lo, v); hi = std::max(hi, v); }
        CHECK((L.phase < 0.01 || L.phase > 0.99) && lo < -0.99f && hi > 0.99f && lo >= -1.f && hi <= 1.f);
    }
    // BPM: 16 steps at 120 BPM = 2 s: half a cycle after 1 s; triangle at 0.5 = 0
    {
        Lfo L;
        const LfoSettings st = lfoSet(56, LW_TRI, LM_FREE, 1);
        L.reset(st);
        for (int i = 0; i < 1500; i++) L.advance(st, dt, stepSec);
        CHECK(std::fabs(L.phase - 0.5) < 0.002 && std::fabs(L.value(st)) < 0.02f);
    }
    // TRIG: back to PHAS (90 deg: sine = 1) at each trigger
    {
        Lfo L;
        const LfoSettings st = lfoSet(100, LW_SIN, LM_TRIG, 0, 32);
        L.reset(st);
        for (int i = 0; i < 777; i++) L.advance(st, dt, stepSec);
        L.trigger(st);
        CHECK(std::fabs(L.value(st) - 1.f) < 1e-4f);
    }
    // ONE: a single cycle, then the value stays
    {
        Lfo L;
        const LfoSettings st = lfoSet(110, LW_TRI, LM_ONE, 0, 16);   // starts at 45 deg: 0.5
        L.trigger(st);
        CHECK(std::fabs(L.value(st) - 0.5f) < 1e-3f);
        for (int i = 0; i < 3000; i++) L.advance(st, dt, stepSec);   // ~3 Hz, 2 s: long done
        const float v = L.value(st);
        for (int i = 0; i < 500; i++) L.advance(st, dt, stepSec);
        CHECK(L.done && L.value(st) == v && std::fabs(v - 0.5f) < 0.01f);
    }
    // HOLD: value at the trigger, kept while the LFO runs
    {
        Lfo L;
        const LfoSettings st = lfoSet(100, LW_SIN, LM_HOLD);
        L.reset(st);
        for (int i = 0; i < 123; i++) L.advance(st, dt, stepSec);
        const float w = L.wave(LW_SIN);
        L.trigger(st);
        for (int i = 0; i < 400; i++) L.advance(st, dt, stepSec);
        CHECK(L.value(st) == w && L.wave(LW_SIN) != w);
    }
    // fade in: 0 at the trigger, full after the fade time
    {
        Lfo L;
        const LfoSettings st = lfoSet(0, LW_SIN, LM_TRIG, 0, 32, 70);   // fade = envTime(70)
        L.trigger(st);
        CHECK(std::fabs(L.value(st)) < 1e-4f);
        const int n = (int)(envTime(70) / dt) + 10;
        for (int i = 0; i < n / 2; i++) L.advance(st, dt, stepSec);
        const float half = L.value(st);
        for (int i = 0; i < n; i++) L.advance(st, dt, stepSec);
        CHECK(half > 0.4f && half < 0.6f && L.value(st) > 0.99f);
    }
    // RND: steps within -1..1, new at each cycle; SRND: smooth
    {
        Lfo L, M;
        L.rng.seed(7); M.rng.seed(7);
        const LfoSettings sr = lfoSet(110, LW_RND, LM_FREE), ss = lfoSet(110, LW_SRND, LM_FREE);
        L.reset(sr); M.reset(ss);
        int changes = 0;
        float prev = L.value(sr), prevS = M.value(ss), maxJump = 0.f;
        bool bounded = true;
        for (int i = 0; i < 15000; i++) {
            L.advance(sr, dt, stepSec); M.advance(ss, dt, stepSec);
            const float v = L.value(sr), w = M.value(ss);
            if (v != prev) changes++;
            if (v < -1.f || v > 1.f || w < -1.f || w > 1.f) bounded = false;
            maxJump = std::max(maxJump, std::fabs(w - prevS));
            prev = v; prevS = w;
        }
        const int cycles = (int)(lfoHz(110) * 15000 * dt);
        CHECK(bounded && changes >= cycles - 1 && changes <= cycles + 1 && maxJump < 0.05f);
    }
    // modulation of a track: LFO 1 on TUNE, depth +32: half the range (+-24 semitones at the peak)
    Seq s;
    s.set(P_L1DEST, 0, 1);
    s.set(P_L1DEPT, 0, 64 + 32);
    s.set(P_L1MODE, 0, LM_TRIG);
    s.set(P_L1PHAS, 0, 32);                       // starts at the top of the sine
    TrackLfos tl;
    tl.trigger(s, 0, 0, -1);
    CHECK(std::fabs(tl.mod[P_TUNE - kFirstLockable] - 24.f) < 0.01f && tl.continuous);
    // LFO 2 on STRT (taken at the trigger), depth -64 at the top: whole range down
    s.set(P_L2DEST, 0, 3);
    s.set(P_L2DEPT, 0, 0);
    s.set(P_L2MODE, 0, LM_TRIG);
    s.set(P_L2PHAS, 0, 32);
    s.set(P_L1DEST, 0, 0);
    tl.trigger(s, 0, 0, -1);
    CHECK(!tl.continuous && std::fabs(tl.mod[P_STRT - kFirstLockable] + 127.f) < 0.01f);
    VoiceSetup vs;
    for (int i = 0; i < kLockables; i++) vs.v[i] = (uint8_t)def(kFirstLockable + i).def;
    vs.v[P_STRT - kFirstLockable] = 100;
    tl.applyAtTrigger(vs);
    CHECK(vs.get(P_STRT) == 0);
    // locks of LFO parameters: the step that triggered decides
    s.track[0].p().step[3].on = ST_STEP;
    s.set(P_L2DEPT, 0, 64, 3);                    // depth 0 on step 4
    tl.trigger(s, 0, 0, 3);
    CHECK(tl.mod[P_STRT - kFirstLockable] == 0.f);
    tl.trigger(s, 0, 0, 2);
    CHECK(tl.mod[P_STRT - kFirstLockable] < -100.f);
    // voice: TUNE +12 doubles the speed, VOL -50 halves the gain, back without modulation
    {
        Sample* smp = new Sample();
        smp->frames = 48000; smp->rate = 48000.f;
        smp->data.assign(48000, 1000);
        Voice v;
        VoiceSetup w;
        for (int i = 0; i < kLockables; i++) w.v[i] = (uint8_t)def(kFirstLockable + i).def;
        v.start(smp, w, SR);
        const double inc0 = v.inc;
        const float g0 = v.gain;
        float mod[kLockables] = {};
        mod[P_TUNE - kFirstLockable] = 12.f;
        mod[P_VOL - kFirstLockable] = -50.f;
        v.modulate(mod);
        CHECK(std::fabs(v.inc / inc0 - 2.0) < 1e-6 && std::fabs(v.gain / g0 - 0.5f) < 1e-4f);
        mod[P_VOL - kFirstLockable] = -500.f;         // bounded
        v.modulate(mod);
        CHECK(v.gain == 0.f);
        v.modulate(nullptr);
        CHECK(v.inc == inc0 && v.gain == g0);
        delete smp;
    }
    // CPU: 8 tracks x 2 LFOs at the control rate, 1 s
    {
        TrackLfos all[kTracks];
        for (int t = 0; t < kTracks; t++) {
            s.set(P_L1DEST, t, 1); s.set(P_L1DEPT, t, 100); s.set(P_L1WAVE, t, LW_SRND);
            s.set(P_L2DEST, t, 10); s.set(P_L2DEPT, t, 20);
        }
        Voice v[kTracks];
        Sample smp;
        smp.frames = 1000; smp.rate = 48000.f; smp.data.assign(1000, 0);
        VoiceSetup w;
        for (int i = 0; i < kLockables; i++) w.v[i] = (uint8_t)def(kFirstLockable + i).def;
        for (int t = 0; t < kTracks; t++) v[t].start(&smp, w, SR);
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 1500; i++)
            for (int t = 0; t < kTracks; t++) { all[t].tick(s, t, dt); v[t].modulate(all[t].mod); }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("CPU: 16 LFOs + modulation of 8 voices, 1 s in %.2f ms (%.3f %% of real time on this PC)\n", ms, ms / 10.0);
    }
}


// ------------------------------------------------------------------ SAMPLING (V3)
static void testSampling() {
    // take recorder: manual start / stop
    Sampler S;
    S.setRate(SR);
    CHECK(S.capacity() == kTakeFrames && S.preLen == 480);
    S.recPress(0.f, 0);
    CHECK(S.state == Sampler::REC);
    for (int i = 0; i < 4800; i++) S.tick(0.5f);
    S.recPress(0.f, 0);
    CHECK(S.state == Sampler::READY && S.len == 4800 && S.hasTake());
    CHECK(std::abs(S.buf[100] - 16384) < 2 && std::fabs(S.peak(0, 4800) - 0.5f) < 0.01f);
    // threshold: armed, starts above it, with the 10 ms before
    S.recPress(0.1f, 0);
    CHECK(S.state == Sampler::ARMED && S.len == 0 && !S.hasTake());
    for (int i = 0; i < 2000; i++) S.tick(0.01f);
    CHECK(S.state == Sampler::ARMED && S.len == 0);
    S.tick(0.5f);
    CHECK(S.state == Sampler::REC && S.len == 481);
    CHECK(std::abs(S.buf[0] - 328) < 2 && std::abs(S.buf[480] - 16384) < 2);
    S.recPress(0.f, 0);
    CHECK(S.state == Sampler::READY);
    // armed, REC again: back to idle
    S.recPress(0.5f, 0); S.recPress(0.f, 0);
    CHECK(S.state == Sampler::IDLE && !S.hasTake());
    // length in frames (RLEN), buffer full
    S.recPress(0.f, 1000);
    for (int i = 0; i < 1500; i++) S.tick(0.2f);
    CHECK(S.state == Sampler::READY && S.len == 1000);
    S.recPress(0.f, 0);
    for (int i = 0; i < kTakeFrames + 10; i++) S.tick(0.2f);
    CHECK(S.state == Sampler::READY && S.len == kTakeFrames);
    // trim: 16384 positions, the end after the start
    S.clear();
    S.recPress(0.f, 0);
    for (int i = 0; i < 16384; i++) S.tick(i < 8192 ? 0.25f : -0.25f);
    S.recPress(0.f, 0);
    S.setRegion(0, kTrimSteps - 1);
    CHECK(S.regionA == 0 && S.regionB == 16384);
    S.setRegion(64 * 128, 64 * 128 + 1);
    CHECK(S.regionA == 8192 && S.regionB > S.regionA && S.regionB <= 8194);
    S.setRegion(100 * 128, 10 * 128);
    CHECK(S.regionB == S.regionA + 1);
    // audition: the region once, then silent; loop: still playing
    S.setRegion(64 * 128, kTrimSteps - 1);
    S.play(false);
    float o = S.tick(0.f);
    CHECK(S.playing && std::fabs(o + 0.25f) < 0.001f);
    for (int i = 0; i < 8300; i++) S.tick(0.f);
    CHECK(!S.playing && S.playHead() < 0.f);
    S.play(true);
    for (int i = 0; i < 30000; i++) S.tick(0.f);
    CHECK(S.playing);
    S.stop();
    // meter, clip hold 1 s
    S.tick(1.f);
    CHECK(S.clipHold > 0 && S.meter >= 0.999f);
    for (int i = 0; i < 48000; i++) S.tick(0.f);
    CHECK(S.clipHold == 0 && S.meter < 0.05f);   // 0.3 s decay

    // metronome: a click per new beat, accent (higher) on the first of 4, short
    {
        Metronome mt;
        mt.beat(0, SR);
        const float accInc = mt.inc;
        float pk = 0.f;
        for (int i = 0; i < 4800; i++) pk = std::max(pk, std::fabs(mt.tick()));
        CHECK(pk > 0.5f && std::fabs(mt.tick()) < 0.01f);       // gone after 100 ms
        mt.beat(0, SR);
        CHECK(std::fabs(mt.tick()) < 0.01f);                     // same beat: no new click
        mt.beat(1, SR);
        CHECK(mt.inc < accInc && mt.env == 1.f);
        CHECK(knobParam(PG_SAMPLING, 6) == P_SCLIK && knobParam(PG_SETUP, 5) == P_SCLIK && def(P_SCLIK).def == 0 && isSampParam(P_SCLIK));
        char b[8];
        formatValue(P_SCLIK, 0, b, sizeof(b)); CHECK(!std::strcmp(b, "OFF"));
    }

    // file names
    CHECK(parseTakeNumber("SS_007.wav") == 7 && parseTakeNumber("SS_12.WAV") == 12);
    CHECK(parseTakeNumber("SS_x.wav") == 0 && parseTakeNumber("REC_003.wav") == 0 && parseTakeNumber("SS_003.wav.bak") == 0);

    // control: 5 held + 6, pads, LEDs, save
    const std::string dir = "seqsampler_test_takes";
    MKDIR(dir.c_str());
    for (int n = 1; n <= 9; n++) { char b[64]; std::snprintf(b, sizeof(b), "%s/SS_%03d.wav", dir.c_str(), n); std::remove(b); }
    { FILE* f = std::fopen((dir + "/SS_004.wav").c_str(), "wb"); if (f) { std::fputs("x", f); std::fclose(f); } }
    CHECK(writeWav(dir + "/half.wav", 1, 16, 100, 48000.f, half));
    Seq seq;
    Pool pool;
    Sampler sm;
    sm.setRate(SR);
    Control c;
    c.seq = &seq; c.pool = &pool; c.sampler = &sm;
    pool.requestFile(4, dir + "/half.wav");            // slot 005
    pool.runAll();
    pool.setRecordDir(dir);
    const float dt = kCtrlDivTest / SR;
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    CHECK(c.mode == GM_SAMPLING && c.knobPage() == PG_SAMPLING);
    knob(c, 1, 64); knob(c, 1, 70);                    // GAIN
    CHECK(seq.get(P_SGAIN, 0) > 24);
    knob(c, 4, 64); knob(c, 4, 80);                    // RLEN
    CHECK(seq.get(P_SRLEN, 0) > 0);
    knob(c, 4, 0);
    CHECK(seq.get(P_SRLEN, 0) == 0);
    knob(c, 5, 64); knob(c, 5, 127);                   // NORM
    CHECK(seq.get(P_SNORM, 0) == 1);
    seq.set(P_SEND, 0, 30);
    c.tick(dt);
    CHECK(c.wantGrid[0] == L_RED_LOW && c.wantGrid[1] == L_OFF && c.wantGrid[2] == L_OFF);
    CHECK(c.wantKnob[0] == L_OFF && c.wantGrid[72 + TB_SAMPLES] == L_RED);
    gridPad(c, SP_REC, true); gridPad(c, SP_REC, false);
    CHECK(sm.state == Sampler::REC && seq.get(P_SEND, 0) == 127);   // new take: trim reset
    for (int i = 0; i < 9600; i++) sm.tick(0.4f * std::sin(i * 0.05f));
    for (int k = 0; k < 8; k++) c.tick(dt);
    CHECK(c.wantGrid[0] == L_RED);
    CHECK(c.wantGrid[56] == L_GREEN && c.wantGrid[63] == L_OFF);   // meter: -8 dB
    gridPad(c, SP_REC, true); gridPad(c, SP_REC, false);
    for (int k = 0; k < 8; k++) c.tick(dt);
    CHECK(sm.state == Sampler::READY && sm.len == 9600);
    CHECK(c.wantGrid[1] == L_GREEN_LOW && c.wantGrid[2] == L_OFF && c.wantGrid[5] == L_RED_LOW && c.wantGrid[7] == L_AMBER);
    gridPad(c, 2, true); gridPad(c, 2, false);         // pads 3-5, 7: nothing
    gridPad(c, 6, true); gridPad(c, 6, false);
    CHECK(sm.hasTake());
    CHECK(c.wantGrid[6 * 8] == L_GREEN && c.wantGrid[8] == L_OFF);   // waveform: bottom lit, top not (0.4)
    // PLAY: once; held: loop until released
    gridPad(c, SP_PLAY, true); gridPad(c, SP_PLAY, false);
    CHECK(sm.playing && !sm.loop);
    c.tick(dt);
    CHECK(c.wantGrid[1] == L_GREEN);
    gridPad(c, SP_PLAY, true);                         // second press: stop
    gridPad(c, SP_PLAY, false);
    CHECK(!sm.playing);
    gridPad(c, SP_PLAY, true);
    for (int k = 0; k < 1000; k++) c.tick(dt);
    CHECK(sm.playing && sm.loop);
    gridPad(c, SP_PLAY, false);
    CHECK(!sm.playing);
    // SAVE to track C: slot after the last one (006), SS_005 (SS_004 exists), normalized, fades
    letter(c, 2);
    seq.set(P_SSTRT, 0, 0); seq.set(P_SSFIN, 0, 0); seq.set(P_SEND, 0, 127); seq.set(P_SEFIN, 0, 127);
    c.tick(dt);
    gridPad(c, SP_SAVE, true); gridPad(c, SP_SAVE, false);
    CHECK(pool.saveState.load() == 1);
    gridPad(c, SP_REC, true); gridPad(c, SP_REC, false);   // blocked while saving
    CHECK(sm.state == Sampler::READY && !std::strcmp(c.msg, "SAVING..."));
    pool.runAll();
    CHECK(pool.saveState.load() == 2);
    c.tick(dt);
    CHECK(pool.saveState.load() == 0 && seq.get(P_SMPL, 2) == 6);
    CHECK(!std::strcmp(c.msg, "SAVED 006 SS_005"));
    const Sample* t = pool.get(6);
    CHECK(t && t->frames == 9600 && t->rate == SR && t->path == dir + "/SS_005.wav");
    if (t) {
        int pk = 0;
        for (int16_t v : t->data) pk = std::max(pk, std::abs((int)v));
        CHECK(std::abs(pk - 30935) < 3);              // -0.5 dBFS
        CHECK(t->data[0] == 0 && std::abs((int)t->data[9599]) < 200);   // fades
        // the file, read back
        pool.requestFile(9, t->path);
        pool.runAll();
        const Sample* r = pool.get(10);
        CHECK(r && r->frames == 9600 && r->rate == SR);
        if (r) CHECK(r->data == t->data);
    }
    // the same take and region again: refused, SAVE dark
    CHECK(c.wantGrid[7] == L_OFF);
    gridPad(c, SP_SAVE, true); gridPad(c, SP_SAVE, false);
    CHECK(pool.saveState.load() == 0 && !std::strcmp(c.msg, "ALREADY SAVED (006)"));
    // another region: 011 (after the copy just loaded in 010), SS_006
    seq.set(P_SEND, 0, 100);
    c.tick(dt);
    CHECK(c.wantGrid[7] == L_AMBER);
    gridPad(c, SP_SAVE, true); gridPad(c, SP_SAVE, false);
    pool.runAll();
    c.tick(dt);
    CHECK(!std::strcmp(c.msg, "SAVED 011 SS_006"));
    // write failure: the sample is kept, without a file
    seq.set(P_SEND, 0, 90);
    c.tick(dt);
    pool.setRecordDir(dir + "/missing/folder");
    gridPad(c, SP_SAVE, true); gridPad(c, SP_SAVE, false);
    pool.runAll();
    c.tick(dt);
    CHECK(!std::strcmp(c.msg, "WRITE FAILED (SLOT 012)") && pool.get(12) && pool.get(12)->path.empty());
    // slot choice: after the last one; at the end, the first free one; none: POOL FULL
    {
        Pool p;
        CHECK(p.saveSlotFor() == 0);
        p.replace(127, new Sample());
        CHECK(p.saveSlotFor() == 0);
        p.replace(0, new Sample());
        CHECK(p.saveSlotFor() == 1);
        for (int i = 0; i < kSlots; i++) if (!p.get(i + 1)) p.replace(i, new Sample());
        CHECK(p.saveSlotFor() == -1);
        Sample tk; tk.data.assign(100, 1000);
        p.saveReq = Pool::SaveReq{tk.data.data(), 100, SR, false};
        p.saveState = 1;
        p.runAll();
        CHECK(p.saveState.load() == 2 && p.saveResult == Pool::SAVE_POOL_FULL);
    }
    // SAMPLES: an empty pad = target slot (blinks), used by the next SAVE; 1 + pad = removed
    pool.setRecordDir(dir);
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    CHECK(c.mode == GM_SAMPLES);
    gridPad(c, 2, true); gridPad(c, 2, false);         // slot 003, empty
    CHECK(c.targetSlot.load() == 2 && !std::strcmp(c.msg, "TARGET SLOT 003"));
    c.blink = 0.f; c.tick(0.001f);
    CHECK(c.wantGrid[2] == L_AMBER);
    gridPad(c, 2, true); gridPad(c, 2, false);
    CHECK(c.targetSlot.load() == -1);
    gridPad(c, 2, true); gridPad(c, 2, false);
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    seq.set(P_SEND, 0, 80);
    c.tick(dt);
    gridPad(c, SP_SAVE, true); gridPad(c, SP_SAVE, false);
    pool.runAll();
    c.tick(dt);
    CHECK(!std::strcmp(c.msg, "SAVED 003 SS_007") && c.targetSlot.load() == -1 && seq.get(P_SMPL, 2) == 3);
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    top(c, TB_RANGE, true);
    gridPad(c, 2, true); gridPad(c, 2, false);         // 1 + pad: slot 003 removed
    top(c, TB_RANGE, false);
    CHECK(c.mode == GM_SAMPLES && !std::strcmp(c.msg, "SLOT 003 REMOVED"));
    pool.runAll();
    CHECK(!pool.get(3) && pool.get(6));
    {   // the file is still on the disk
        FILE* ff = std::fopen((dir + "/SS_007.wav").c_str(), "rb");
        CHECK(ff != nullptr);
        if (ff) std::fclose(ff);
    }
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    // CLEAR, then leave: 5 + 6 again
    gridPad(c, SP_CLEAR, true); gridPad(c, SP_CLEAR, false);
    CHECK(!sm.hasTake());
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    CHECK(c.mode == GM_SAMPLES && c.knobPage() == c.page);
    // a page pad leaves the view too
    top(c, TB_SAMPLES, true); top(c, TB_RANDOM, true); top(c, TB_RANDOM, false); top(c, TB_SAMPLES, false);
    CHECK(c.mode == GM_SAMPLING);
    kpad(c, PG_AMP);
    CHECK(c.mode == GM_SAMPLES && c.page == PG_AMP);
    // save in slices: stages in order, short slices, the take free again after COPY, the slot
    // re-chosen if taken meanwhile, the file complete
    {
        Seq q;
        Pool p;
        Sampler t2;
        t2.setRate(SR);
        Control k;
        k.seq = &q; k.pool = &p; k.sampler = &t2;
        p.setRecordDir(dir);
        top(k, TB_SAMPLES, true); top(k, TB_RANDOM, true); top(k, TB_RANDOM, false); top(k, TB_SAMPLES, false);
        gridPad(k, SP_REC, true); gridPad(k, SP_REC, false);
        for (int i = 0; i < 100000; i++) t2.tick(0.25f * std::sin(i * 0.01f));
        gridPad(k, SP_REC, true); gridPad(k, SP_REC, false);
        k.tick(1e-3f);
        q.set(P_SNORM, 0, 1);
        gridPad(k, SP_SAVE, true); gridPad(k, SP_SAVE, false);
        int steps = 0, lastStage = 0, maxSlice = 0;
        bool ordered = true, recFreed = false;
        while (p.saveState.load() == 1 && steps < 100000) {
            const auto t0 = std::chrono::steady_clock::now();
            p.step();
            const int us = (int)std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
            if (p.saveStage.load() == Pool::SS_PEAKS) maxSlice = std::max(maxSlice, us);
            steps++;
            const int sg = p.saveStage.load();
            if (sg != Pool::SS_IDLE && sg < lastStage) ordered = false;
            if (sg != Pool::SS_IDLE) lastStage = sg;
            if (sg == Pool::SS_PEAKS && !recFreed) recFreed = !p.takeInUse();   // after COPY: REC accepted
            if (steps == 3) p.replace(0, new Sample());    // slot 001 taken meanwhile (it was the choice)
        }
        CHECK(ordered && recFreed && steps > 25);          // 100000 frames: 7 copy, 7 norm, 15 peaks, 25 writes...
        CHECK(p.saveState.load() == 2 && p.saveResult == Pool::SAVE_OK && p.saveSlot == 1);
        k.tick(1e-3f);
        CHECK(!std::strcmp(k.msg, "SAVED 002 SS_008") && q.get(P_SMPL, 0) == 2);
        const Sample* sv = p.get(2);
        if (sv) {
            int pk = 0;
            for (int16_t v : sv->data) pk = std::max(pk, std::abs((int)v));
            CHECK(sv->frames == 100000 && std::abs(pk - 30935) < 3 && std::fabs(sv->peakMax[120]) > 0.5f);
            Pool r;
            r.requestFile(0, sv->path);
            r.runAll();
            CHECK(r.get(1) && r.get(1)->data == sv->data);
        }
        if (verbose) std::printf("  save of 100000 frames: %d slices, longest peak slice %d us\n", steps, maxSlice);
    }
    // paths relative to a sample root, pool files
    {
        std::vector<std::string> roots;
        roots.push_back("E:\\");
        roots.push_back("usb:/");
        CHECK(toStoredPath("E:\\Samples\\Kicks\\k.wav", roots) == "Samples/Kicks/k.wav");
        CHECK(toStoredPath("e:/Samples/k.wav", roots) == "Samples/k.wav");
        CHECK(toStoredPath("usb:/Drums/s.wav", roots) == "Drums/s.wav");
        CHECK(toStoredPath("C:/Other/x.wav", roots) == "C:/Other/x.wav");
        CHECK(toStoredPath("E:", roots) == "." && toStoredPath("Samples/a.wav", roots) == "Samples/a.wav");
        CHECK(isRelativePath("Samples/a.wav") && !isRelativePath("sdc:/a.wav") && !isRelativePath("/home/a.wav"));
        std::vector<std::string> mm;
        mm.push_back("sdc:/"); mm.push_back("usb:/");
        std::vector<std::string> cand = pathCandidates("Samples/k.wav", mm);
        CHECK(cand.size() == 3 && cand[0] == "sdc:/Samples/k.wav" && cand[1] == "usb:/Samples/k.wav" && cand[2] == "Samples/k.wav");
        CHECK(pathCandidates("C:/x.wav", mm).size() == 1 && pathCandidates("a.wav", std::vector<std::string>()).size() == 1);
        // a patch made on the PC, read where the root is another folder: same relative paths
        std::vector<std::pair<int, std::string>> e, r;
        e.push_back(std::make_pair(5, std::string("half.wav")));
        e.push_back(std::make_pair(12, std::string("SS_005.wav")));
        CHECK(writePoolFile(dir + "/kit.sspool", e));
        CHECK(readPoolFile(dir + "/kit.sspool", r) && r == e);
        CHECK(!readPoolFile(dir + "/half.wav", r));
        Pool p;
        std::vector<std::string> here;
        here.push_back("nowhere/");
        here.push_back(dir);
        p.setRoots(here);
        for (const auto& x : e) p.requestFile(x.first - 1, x.second);
        p.runAll();
        CHECK(p.get(5) && p.get(12) && p.get(5)->path == dir + "/half.wav" && p.get(12)->frames == 9600);
    }
    // CPU: the take recorder (record + meter + audition), 1 s
    {
        Sampler q;
        q.setRate(SR);
        q.recPress(0.f, 0);
        float acc = 0.f;
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 48000; i++) acc += q.tick(0.3f * std::sin(i * 0.01f));
        q.recPress(0.f, 0);
        q.play(true);
        for (int i = 0; i < 48000; i++) acc += q.tick(0.f);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("CPU: sampling, 2 s (record, then audition) in %.2f ms (%.3f %% of real time on this PC)%s\n",
                    ms, ms / 20.0, acc == 12345.f ? " " : "");
    }
}

#include "SeqLfo_crossmod.inc"

// ------------------------------------------------------------------ sequencer additions (shared)
// what tests/SeqGroove_additions.inc needs: a sequencer and its controller, a few MIDI helpers
struct Rig {
    Seq seq;
    Control ctrl;
    Rig() { ctrl.seq = &seq; }
};
static void tap(Control& c, int i) { gridPad(c, i, true); gridPad(c, i, false); }
static void topTap(Control& c, int b) { top(c, b, true); top(c, b, false); }
#define SND_PAGE PG_SRC
#define SND_P1 P_TUNE
#define SND_P2 P_FINE
#define SLOT_P P_SMPL
#include "SeqGroove_additions.inc"

#include "SeqSlots.inc"

#include "SeqMouse.inc"

// what SeqSampler adds to the mouse: SAMPLING view, target slot (SAMPLES)
static void testMouseSampling() {
    typedef Control C;
    std::unique_ptr<Sampler> smp(new Sampler);
    std::unique_ptr<Pool> pool(new Pool);
    Rig r; C& c = r.ctrl; Seq& s = r.seq;
    smp->setRate(48000.f);
    c.sampler = smp.get();
    c.pool = pool.get();
    mhold(c, C::MW_TOP, TB_SAMPLES); mclick(c, C::MW_TOP, TB_RANDOM); mhold(c, C::MW_TOP, TB_SAMPLES);
    CHECK(c.mode == GM_SAMPLING && !c.ms.any() && c.knobPage() == PG_SAMPLING);
    mhold(c, C::MW_PAD, SP_REC); CHECK(smp->state != Sampler::IDLE && !c.ms.any());        // right click = click here
    if (smp->state == Sampler::ARMED) for (int i = 0; i < 10; i++) smp->tick(0.5f);
    for (int i = 0; i < 48000; i++) smp->tick(0.5f * std::sin(i * 0.05f));
    mclick(c, C::MW_PAD, SP_REC);
    for (int i = 0; i < 100; i++) smp->tick(0.f);
    c.tick(0.001f);
    CHECK(smp->hasTake());
    // the cells are those of the sampling
    mev(c, C::MW_CELL, C::MA_MOVE, 8, 0.25f); CHECK(knobParam(PG_SAMPLING, 8) != P_SSTRT || s.get(P_SSTRT, 0) > 20);
    mev(c, C::MW_CELL, C::MA_DEFAULT, 8); CHECK(s.get(P_SSTRT, 0) == def(P_SSTRT).def);
    // PLAY: click = once, held = loop, until it is released
    mclick(c, C::MW_PAD, SP_PLAY); CHECK(smp->playing && !smp->loop && !c.playHeld);
    mclick(c, C::MW_PAD, SP_PLAY); CHECK(!smp->playing);
    mhold(c, C::MW_PAD, SP_PLAY); c.tick(0.001f); CHECK(smp->playing && smp->loop && c.ms.pad[SP_PLAY]);
    c.midiIn(0xB9, 21, 10); CHECK(!c.focus.here() && smp->playing && c.playHeld);          // controllers gone: the loop goes on
    mhold(c, C::MW_PAD, SP_PLAY); CHECK(!smp->playing && !c.playHeld);
    mhold(c, C::MW_PAD, SP_PLAY); c.tick(0.001f);
    mclick(c, C::MW_PAGE, PG_FLTR);                                                       // the view is left: it stops
    CHECK(c.mode == GM_SAMPLES && c.page == PG_FLTR && !smp->playing && !c.ms.any());
    mhold(c, C::MW_PAD, 9); CHECK(c.targetSlot.load() == 9 && !c.ms.any());
    mclick(c, C::MW_PAD, 9); CHECK(c.targetSlot.load() == -1);
}

static void clkPrepare(Seq& s) { for (int i = 0; i < 16; i++) s.setState(0, i, ST_STEP); s.track[0].p().first = 0; s.track[0].p().last = 15; }
static int clkRun(Seq& s) {
    s.process(s.stepsPerSample(48000.f));
    return s.ntrigs ? s.trigs[0].step : -1;
}
#include "SeqClock.inc"

int main(int argc, char** argv) {
    verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    testParams();
    testSeq();
    testScale();
    testControl();
    testSlots();
    testMouse();
    testMouseSampling();
    testClock();
    testRec();
    testLfo();
    testLfoCrossMod();
    testPoolVoice();
    testSampling();
    testSeqAdditions();
    testSeqAdditions2();
    testSeqAdditions3();
    testFilter();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
