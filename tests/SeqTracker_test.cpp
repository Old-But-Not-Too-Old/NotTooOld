// SeqTracker tests: timing of the lines, outputs of the three track types, commands, external
// clock, controller layer (MIDI simulated: views, pads, knobs, LEDs), CPU. No Rack dependency.
//   g++ -std=c++11 -O2 -I src tests/SeqTracker_test.cpp -o seqtracker_test && ./seqtracker_test
#include "SeqTrackerControl.hpp"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
using namespace trk;

static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::printf("FAIL line %d  %s\n", __LINE__, #c); } } while (0)
#define NEAR(a, b, e) do { checks++; const double x_ = (a), y_ = (b); if (std::fabs(x_ - y_) > (e)) { failures++; std::printf("FAIL line %d  %s = %g, expected %g\n", __LINE__, #a, x_, y_); } } while (0)

static const double SR = 48000.0;
static const int STEP = 6000;       // samples per line at 120 BPM

struct Rig {
    Seq seq;
    Control c;
    long n = 0;
    std::vector<long> up[kTracks], down[kTracks];   // edges of the gate (NOTE) or trig (DRUM)
    std::vector<float> x[kTracks], y[kTracks];      // X and Y 10 samples after each rising edge
    bool hi[kTracks] = {};
    int look[kTracks] = {};
    Rig() { c.seq = &seq; }
    void run(long samples) {
        for (long i = 0; i < samples; i++, n++) {
            seq.process(1.0 / SR);
            if (n % 32 == 0) c.tick(32.f / (float)SR);
            Out o;
            while (c.out.pop(o)) {}
            for (int t = 0; t < kTracks; t++) {
                const float g = seq.track[t].type() == TT_DRUM ? seq.outX[t] : seq.outY[t];
                const bool h = seq.track[t].type() != TT_MOD && g > 1.f;
                if (h && !hi[t]) { up[t].push_back(n); look[t] = 10; }
                if (!h && hi[t]) down[t].push_back(n);
                hi[t] = h;
                if (look[t] > 0 && --look[t] == 0) { x[t].push_back(seq.outX[t]); y[t].push_back(seq.outY[t]); }
            }
        }
    }
    Line& line(int t, int s) { return seq.track[t].p().line[s]; }
    Line& note(int t, int s, int deg) { seq.put(t, s); line(t, s).note = noteOfDegree(deg); return line(t, s); }
    void cmd(int t, int s, int i, int cm, int shown) { line(t, s).cmd[i] = (uint8_t)cm; line(t, s).val[i] = (uint8_t)(shown - cmdDef(cm).offset); }
    void start() { seq.start(); n = 0; }
    void pad(int row, int col, bool on) { c.midiIn(0x90, (uint8_t)(16 * row + col), on ? 127 : 0); }
    void right(int r, bool on) { pad(r, 8, on); }
    void top(int t) { c.midiIn(0xB0, (uint8_t)(104 + t), 127); c.midiIn(0xB0, (uint8_t)(104 + t), 0); }
    void tap(int row, int col) { pad(row, col, true); run(480); pad(row, col, false); }
    void tapRight(int r) { right(r, true); run(480); right(r, false); }
    void cc(int k, int v) { c.midiIn(0xB8, (uint8_t)(k < 8 ? 21 + k : 33 + k), (uint8_t)v); }
    void knobPage(int p) { c.midiIn(0x98, (uint8_t)(9 + p), 127); }
    int led(int i) const { return c.wantGrid[i]; }
};
typedef std::unique_ptr<Rig> R;
static R rig() { return R(new Rig); }

static void testNotes() {
    R r = rig();
    r->note(0, 0, 0);
    r->note(0, 4, 12);
    r->note(0, 8, 7).len = 4;               // one line
    r->line(0, 10).note = N_OFF;
    r->note(0, 9, 0).len = kLens - 1;       // INF, closed by OFF
    r->start();
    r->run(16 * STEP + 100);
    CHECK(r->up[0].size() == 5);            // 4 notes, then the loop
    if (r->up[0].size() < 5) return;
    NEAR(r->up[0][0], 0, 2);
    NEAR(r->up[0][1], 4 * STEP, 2);
    NEAR(r->down[0][0], STEP / 2, 2);       // LEN 1/2
    NEAR(r->x[0][0], 0.0, 1e-5);
    NEAR(r->x[0][1], 1.0, 1e-5);
    NEAR(r->x[0][2], 7 / 12.0, 1e-5);
    NEAR(r->up[0][3], 9 * STEP, 60);        // touches the note before: at most a 1 ms gap
    NEAR(r->down[0][3], 10 * STEP, 2);
    NEAR(r->up[0][4], 16 * STEP, 2);
}

static void testTypes() {
    R r = rig();
    r->seq.set(P_TYPE, 1, TT_DRUM);
    r->seq.put(1, 0);
    r->line(1, 0).vel = 127;
    r->seq.put(1, 2);
    r->line(1, 2).vel = 64;
    r->seq.set(P_TYPE, 2, TT_MOD);
    r->seq.put(2, 0);
    r->line(2, 0).note = N_FIRST + 127;     // +5 V
    r->line(2, 0).vel = 0;
    r->seq.put(2, 4);
    r->line(2, 4).note = N_FIRST + 1;       // -5 V, glide over a line
    r->line(2, 4).vel = 127;
    r->cmd(2, 4, 0, C_GLD, 16);
    r->start();
    r->run(100);
    NEAR(r->seq.outX[1], 10.0, 1e-4);
    NEAR(r->seq.outY[1], 10.0, 1e-4);
    NEAR(r->seq.outX[2], 5.0, 1e-4);
    NEAR(r->seq.outY[2], 0.0, 1e-4);
    r->run(3 * STEP);
    NEAR(r->down[1][0] - r->up[1][0], 240, 2);      // 5 ms
    NEAR(r->seq.outY[1], 640 / 127.0, 1e-3);        // held
    NEAR(r->seq.outX[2], 5.0, 1e-4);                // an empty line keeps the value
    r->run(STEP + STEP / 2 - 100);
    NEAR(r->seq.outX[2], 0.0, 0.05);
    NEAR(r->seq.outY[2], 5.0, 0.05);
    r->run(STEP);
    NEAR(r->seq.outX[2], -5.0, 1e-4);
    NEAR(r->seq.outY[2], 10.0, 1e-4);
    r->seq.set(P_SRCY, 2, SRC_VEL1 + 1);            // velocity of track 2
    r->seq.set(P_SRCX, 2, SRC_RUN);
    r->run(1);
    NEAR(r->seq.outY[2], 640 / 127.0, 1e-3);
    NEAR(r->seq.outX[2], 10.0, 1e-4);
}

static void testCommands() {
    {   // repeats, rising
        R r = rig();
        r->seq.set(P_TYPE, 0, TT_DRUM);
        r->seq.put(0, 0);
        r->cmd(0, 0, 0, C_RUP, 4);
        r->start();
        r->run(STEP);
        CHECK(r->up[0].size() == 4);
        for (size_t i = 0; i < r->up[0].size(); i++) NEAR(r->up[0][i], i * STEP / 4.0, 2);
        CHECK(r->y[0].size() == 4 && r->y[0][0] < r->y[0][1] && r->y[0][2] < r->y[0][3]);
    }
    {   // 16 repeats on every line at once: nothing lost
        R r = rig();
        for (int s = 0; s < 16; s++) { r->note(0, s, 0); r->cmd(0, s, 0, C_RTR, 16); }
        r->start();
        r->run(16 * STEP - 100);
        CHECK(r->up[0].size() == 256);
    }
    {   // delay
        R r = rig();
        r->note(0, 1, 0);
        r->cmd(0, 1, 0, C_DLY, 50);
        r->start();
        r->run(3 * STEP);
        NEAR(r->up[0][0], 1.5 * STEP, 2);
    }
    {   // glide: legato, linear
        R r = rig();
        r->note(0, 0, 0).len = 4;
        r->note(0, 1, 12);
        r->cmd(0, 1, 0, C_GLD, 16);
        r->start();
        r->run(STEP + STEP / 2);
        CHECK(r->up[0].size() == 1);
        NEAR(r->seq.outX[0], 0.5, 0.01);
        r->run(STEP);
        NEAR(r->seq.outX[0], 1.0, 1e-4);
    }
    {   // conditions 2:2 and 1ST over 4 loops of 4 lines
        R r = rig();
        r->seq.set(P_LAST, 0, 3);
        r->note(0, 0, 0); r->line(0, 0).cmd[0] = C_CND; r->line(0, 0).val[0] = 1;
        r->note(0, 2, 0); r->line(0, 2).cmd[0] = C_CND; r->line(0, 2).val[0] = CND_FIRST;
        r->start();
        r->run(16 * STEP - 10);
        CHECK(r->up[0].size() == 3);
        if (r->up[0].size() == 3) { NEAR(r->up[0][0], 2 * STEP, 2); NEAR(r->up[0][1], 4 * STEP, 2); NEAR(r->up[0][2], 12 * STEP, 2); }
    }
    {   // Fill
        R r = rig();
        r->note(0, 0, 0); r->line(0, 0).cmd[0] = C_CND; r->line(0, 0).val[0] = CND_FILL;
        r->note(0, 1, 0); r->line(0, 1).cmd[0] = C_CND; r->line(0, 1).val[0] = CND_NOFILL;
        r->start();
        r->run(4 * STEP);
        CHECK(r->up[0].size() == 1 && r->up[0][0] > STEP / 2);
        r->seq.fill = true;
        r->run(16 * STEP);
        CHECK(r->up[0].size() == 2);
        NEAR(r->up[0].back(), 16 * STEP, 2);
    }
    {   // JMP with a condition: lines 1-4 twice, then 5-8 (no endless loop)
        R r = rig();
        r->seq.set(P_LAST, 0, 7);
        for (int s = 0; s < 8; s++) r->note(0, s, s);
        r->cmd(0, 3, 0, C_JMP, 1);
        r->line(0, 3).cmd[1] = C_CND; r->line(0, 3).val[1] = 0;   // 1:2
        r->note(0, 3, 3); r->cmd(0, 3, 0, C_JMP, 1); r->line(0, 3).cmd[1] = C_CND; r->line(0, 3).val[1] = 0;
        r->start();
        r->run(12 * STEP - 10);
        const int want[] = {0, 1, 2, 3, 0, 1, 2, 4, 5, 6, 7};     // line 4 is silent when its condition fails
        CHECK(r->x[0].size() == 11);
        for (size_t i = 0; i < r->x[0].size() && i < 11; i++) NEAR(r->x[0][i] * 12, want[i], 0.01);
    }
    {   // ACC +2, TRS until the end of the pattern, NXT
        R r = rig();
        r->seq.set(P_LAST, 0, 3);
        r->note(0, 0, 0); r->cmd(0, 0, 0, C_ACC, 2);
        r->line(0, 1).cmd[0] = C_TRS; r->line(0, 1).val[0] = 24 + 5;   // no note on this line
        r->note(0, 2, 0);
        r->start();
        r->run(16 * STEP - 10);
        const int want[] = {0, 5, 1, 5, 2, 5, 0, 5};
        CHECK(r->x[0].size() == 8);
        for (size_t i = 0; i < r->x[0].size() && i < 8; i++) NEAR(r->x[0][i] * 12, want[i], 0.01);
        r->line(0, 3).cmd[0] = C_NXT; r->line(0, 3).val[0] = 2;
        r->run(4 * STEP);
        CHECK(r->seq.track[0].cur == 2);
    }
    {   // CV command, in degrees; random note stays in range
        R r = rig();
        r->seq.scale = 1;
        r->note(0, 0, 0); r->line(0, 0).cmd[0] = C_CV1 + 2; r->line(0, 0).val[0] = 200;
        r->seq.cv[2] = 1.f;
        for (int s = 1; s < 16; s++) { r->note(0, s, 0); r->cmd(0, s, 0, C_RND, 2); }
        r->start();
        r->run(64 * STEP);
        NEAR(r->x[0][0], 1.0, 1e-4);
        for (size_t i = 1; i < 16; i++) CHECK(r->x[0][i] > -4 / 12.f && r->x[0][i] < 5 / 12.f);
    }
}

static void testTime() {
    {   // swing, speed
        R r = rig();
        r->seq.set(P_SWNG, 0, 10);              // 60 %: odd lines 0.2 late
        for (int s = 0; s < 4; s++) { r->note(0, s, 0); r->note(1, s, 0); }
        r->seq.set(P_RATE, 1, 9);               // x2
        r->start();
        r->run(4 * STEP - 10);
        NEAR(r->up[0][1], 1.2 * STEP, 2);
        NEAR(r->up[0][2], 2 * STEP, 2);
        NEAR(r->up[1][1], 0.5 * STEP, 2);
    }
    {   // independent lengths
        R r = rig();
        r->seq.set(P_LAST, 0, 2);
        r->note(0, 0, 0);
        r->note(1, 0, 0);
        r->start();
        r->run(18 * STEP - 10);
        CHECK(r->up[0].size() == 6 && r->up[1].size() == 2);
    }
    for (int res = 0; res < 2; res++) {         // external clock, one pulse per line / 24 PPQN
        R r = rig();
        r->seq.ck.res = res;
        r->seq.setExternal(true);
        for (int s = 0; s < 16; s++) r->note(0, s, 0);
        r->cmd(0, 5, 0, C_DLY, 50);
        const int per = res ? 1500 : 9000;      // 80 BPM: 9000 samples per line
        r->run(5000);
        r->start();
        r->run(3000);
        CHECK(r->up[0].empty());                // waits for the clock
        const long t0 = r->n;
        for (int i = 0; i < 9 * 9000 / per; i++) { r->seq.clockIn(); r->run(per); }
        CHECK(r->up[0].size() == 9);
        for (size_t i = 0; i < r->up[0].size(); i++) NEAR(r->up[0][i] - t0, (i + (i == 5 ? 0.5 : 0.0)) * 9000, 60);   // 1 ms gap after line 6, which touches line 7
        r->run(48000);                          // clock stopped: no new line
        CHECK(r->up[0].size() == 9);
        r->seq.reset();                         // reset, then the clock: line 1
        r->x[0].clear();
        r->seq.clockIn();
        r->run(100);
        CHECK(r->seq.track[0].played == 0);
    }
}

static void testControl() {
    R r = rig();
    r->run(100);
    r->tap(2, 3);                               // track 4, line 3
    CHECK(r->line(3, 2).note == kNoteZero && r->c.selected == 3);
    r->run(100);
    CHECK(r->led(2 * 8 + 3) == L_GREEN);
    r->tap(2, 3);
    CHECK(r->line(3, 2).empty());
    // pad held + knob: note, command, value; the line is not removed on release
    r->cc(0, 64); r->cc(4, 0); r->cc(5, 64);
    r->tap(0, 0);
    r->pad(0, 0, true);
    r->cc(0, 80);
    r->cc(4, 10);
    r->cc(5, 127);
    r->pad(0, 0, false);
    CHECK(r->line(0, 0).note > kNoteZero && r->line(0, 0).cmd[0] != C_NONE);
    CHECK(r->line(0, 0).val[0] == cmdDef(r->line(0, 0).cmd[0]).count - 1);
    CHECK(r->seq.track[0].fresh.note == r->line(0, 0).note);
    r->run(100);
    CHECK(r->led(0) == L_AMBER);
    // plan: page 3 of track 2, then LINE shows lines 17-24
    r->right(B_LINE, true);
    r->tap(2, 1);
    r->right(B_LINE, false);
    CHECK(r->c.linePage == 2 && r->c.selected == 1 && r->c.view == V_LINE);
    r->tap(0, 1);
    CHECK(!r->line(1, 16).empty());
    // TRCK: 64 lines of the track, B held + pad = last line
    r->tapRight(B_TRCK);
    CHECK(r->c.view == V_TRCK);
    r->tap(7, 7);
    CHECK(!r->line(1, 63).empty());
    r->tap(1, 0);
    CHECK(!r->line(1, 1).empty());              // downwards: second pad of the first column
    r->right(B_TRCK, true);
    r->tap(7, 3);                               // vertical: 4th column, bottom = line 32
    r->right(B_TRCK, false);
    CHECK(r->seq.track[1].p().last == 31 && r->c.view == V_TRCK);
    // patterns: one track, all tracks, chain, copy
    r->tapRight(B_PATT);
    r->tap(4, 2);
    CHECK(r->seq.track[2].cur == 4 && r->seq.track[1].cur == 0);
    r->right(B_COPY, true);
    r->tap(0, 0); r->tap(1, 0);
    r->right(B_COPY, false);
    CHECK(r->seq.track[0].pat[1].line[0].cmd[0] == r->seq.track[0].pat[0].line[0].cmd[0] && !r->seq.track[0].pat[1].empty());
    r->pad(0, 0, true); r->tap(3, 0); r->pad(0, 0, false);
    CHECK(r->seq.track[0].chained() && r->seq.track[0].chainHi == 3);
    r->tapRight(B_LINE);
    r->right(B_PATT, true);
    r->tap(5, 6);
    r->right(B_PATT, false);
    for (int t = 0; t < kTracks; t++) CHECK(r->seq.track[t].cur == 5);
    CHECK(r->c.view == V_LINE && !r->seq.track[0].chained());
    // mute, clear
    r->right(B_PERF, true); r->top(4); r->right(B_PERF, false);
    CHECK(r->seq.track[4].mute);
    r->c.linePage = 0;
    r->tap(1, 5);
    r->right(B_CLEAR, true); r->tap(1, 5); r->right(B_CLEAR, false);
    CHECK(r->line(5, 1).empty());
    // ROW page: note of track 8 on the row held on track 1
    r->knobPage(PG_ROW);
    r->pad(3, 0, true);
    r->cc(7, 10); r->cc(7, 60);
    r->pad(3, 0, false);
    CHECK(!r->line(7, 3).empty());
    // the page shown does not move by itself; with FOLW it does, a page at a time
    r->seq.launchRow(0);
    r->start();
    r->c.selected = 1;
    r->run(12 * STEP);
    CHECK(r->c.linePage == 0);
    r->seq.follow = 1;
    r->run(STEP);
    CHECK(r->c.linePage == 1);
    // every pad, button and knob, in disorder: nothing breaks
    Rng g;
    g.seed(7);
    for (int i = 0; i < 200000; i++) {
        const int k = g.range(5);
        if (k == 0) r->c.midiIn(0x90, (uint8_t)g.range(128), (uint8_t)(g.range(2) * 127));
        else if (k == 1) r->c.midiIn(0xB0, (uint8_t)(104 + g.range(8)), (uint8_t)(g.range(2) * 127));
        else if (k == 2) r->c.midiIn(0x98, (uint8_t)g.range(30), 127);
        else if (k == 3) r->c.midiIn(0xB8, (uint8_t)(110 + g.range(8)), (uint8_t)(g.range(2) * 127));
        else r->cc(g.range(16), g.range(128));
        r->run(3);
        if (i % 1000 == 0) { if (r->seq.running) r->seq.stop(); else r->seq.start(); }
        CHECK(r->c.nHeld >= 0 && r->c.nHeld <= 64 && r->c.cursor >= 0 && r->c.cursor < kLines);
        CHECK(r->c.hist.done >= 0 && r->c.hist.done <= r->c.hist.total && r->c.hist.total <= History::N);
        for (int t = 0; t < kTracks; t++) if (!(std::fabs(r->seq.outX[t]) <= 10.01f && std::fabs(r->seq.outY[t]) <= 10.01f)) CHECK(false);
    }
}

static bool samePattern(const Pattern& a, const Pattern& b) {
    if (a.last != b.last) return false;
    for (int s = 0; s < kLines; s++) if (std::memcmp(&a.line[s], &b.line[s], sizeof(Line))) return false;
    return true;
}
static int filled(const Pattern& p) { int n = 0; for (int s = 0; s < kLines; s++) n += p.line[s].note >= N_FIRST; return n; }

static void testUndo() {
    R r = rig();
    r->run(100);
    const Pattern empty = r->seq.track[0].p();
    r->tap(0, 0);
    r->tap(1, 0);
    const Pattern two = r->seq.track[0].p();
    r->right(B_CLEAR, true); r->top(0); r->right(B_CLEAR, false);
    CHECK(filled(r->seq.track[0].p()) == 0);
    r->tapRight(B_CLEAR);
    CHECK(samePattern(r->seq.track[0].p(), two));
    r->tapRight(B_CLEAR); r->tapRight(B_CLEAR);
    CHECK(samePattern(r->seq.track[0].p(), empty));
    r->tapRight(B_CLEAR);                       // nothing left
    CHECK(samePattern(r->seq.track[0].p(), empty));
    r->tapRight(B_COPY); r->tapRight(B_COPY);
    CHECK(samePattern(r->seq.track[0].p(), two));
    r->tapRight(B_COPY); r->tapRight(B_COPY);
    CHECK(filled(r->seq.track[0].p()) == 0);
    // a pad held with several knob moves = one action
    r->tapRight(B_CLEAR);
    r->pad(0, 0, true);
    r->cc(1, 10); r->cc(1, 60); r->cc(3, 100); r->cc(3, 20);
    r->pad(0, 0, false);
    CHECK(!samePattern(r->seq.track[0].p(), two));
    r->tapRight(B_CLEAR);
    CHECK(samePattern(r->seq.track[0].p(), two));
    // the ring stays right after many actions, whole actions only
    std::unique_ptr<History> h(new History);
    std::unique_ptr<Seq> q(new Seq);
    for (int a = 0; a < 100; a++) {
        h->begin();
        for (int t = 0; t < 1 + a % 8; t++) { h->touch(*q, t, 0); q->track[t].pat[0].line[t].vel = (uint8_t)a; }
        CHECK(h->done <= History::N && h->total == h->done);
    }
    int n = 0;
    for (int a = 99; h->undo(*q) >= 0; a--) { n++; CHECK(q->track[0].pat[0].line[0].vel == a - 1); }
    CHECK(n >= 5 && n <= History::kActions);
    while (h->redo(*q) >= 0) {}
    CHECK(q->track[0].pat[0].line[0].vel == 99);
}

static void testGen() {
    R r = rig();
    r->run(100);
    r->note(0, 3, 5);
    const Pattern base = r->seq.track[0].p();
    r->tapRight(B_GEN);
    CHECK(r->c.view == V_GEN && r->c.knobPage() == PG_GEN);
    // DENS adds and removes lines without moving the others
    r->cc(1, 64);
    uint64_t before = 0;
    for (int v = 65; v < 128; v++) {
        r->cc(1, v);
        const uint64_t h = r->c.genHits[0];
        CHECK((before & ~h) == 0 || !before);
        before = h;
    }
    CHECK(filled(r->seq.track[0].p()) == 16);   // 100 %
    for (int v = 126; v >= 0; v--) {
        r->cc(1, v);
        const uint64_t h = r->c.genHits[0];
        CHECK((h & ~before) == 0);
        before = h;
    }
    CHECK(filled(r->seq.track[0].p()) == 0);
    r->tapRight(B_CLEAR);                       // the whole pass at once
    CHECK(samePattern(r->seq.track[0].p(), base));
    // another draw differs, two tracks at once
    r->c.midiIn(0xB0, 104, 127); r->c.midiIn(0xB0, 106, 127); r->c.midiIn(0xB0, 104, 0); r->c.midiIn(0xB0, 106, 0);
    CHECK(r->c.genMask == 5);
    r->c.gen.dens[GW_RAND] = 50;
    r->tapRight(B_GEN);
    const Pattern a = r->seq.track[0].p();
    CHECK(filled(a) == 8 && filled(r->seq.track[2].p()) == 8 && filled(r->seq.track[1].p()) == 0);
    r->tapRight(B_GEN);
    CHECK(!samePattern(a, r->seq.track[0].p()) && filled(r->seq.track[0].p()) == 8);
    r->tapRight(B_CLEAR);
    CHECK(samePattern(r->seq.track[0].p(), base) && filled(r->seq.track[2].p()) == 0);
    // engine: EUCL, EVRY, EMPT, REPL 0, FX
    const Track& T = r->seq.track[0];
    Gen g;
    Pattern p;
    g.where = GW_EUCL; g.dens[GW_EUCL] = 4;
    CHECK(g.apply(p, T, 0, 0, 15) == 0x1111);
    g.rot = 1; p = Pattern();
    CHECK(g.apply(p, T, 0, 0, 15) == 0x2222);
    g.rot = 0; g.where = GW_EVRY; g.dens[GW_EVRY] = 3; p = Pattern();
    CHECK(g.apply(p, T, 0, 0, 15) == 0x9249);
    g.where = GW_EMPT; g.dens[GW_EMPT] = 100;   // completes, touches nothing else
    const Pattern q = p;
    CHECK(g.apply(p, T, 0, 0, 15) == (0xFFFF & ~0x9249));
    for (int s = 0; s < 16; s += 3) CHECK(!std::memcmp(&p.line[s], &q.line[s], sizeof(Line)));
    g.where = GW_RAND; g.repl = 0; p = base; g.dens[GW_RAND] = 0;
    g.apply(p, T, 0, 0, 15);
    CHECK(samePattern(p, base));                // REPL 0: what exists is kept
    g.repl = 100; g.dens[GW_RAND] = 100;
    // every setting: the values stay legal, the lines outside the span are untouched
    Rng k;
    k.seed(3);
    for (int i = 0; i < 20000; i++) {
        g.where = k.range(kGenWhere); g.dens[g.where] = k.range(Gen::densCount(g.where));
        g.rot = k.range(64); g.what = k.range(kGenWhat); g.how = k.range(kGenHow); g.cmd = k.range(kCmds); g.repl = k.range(101);
        for (int s = 0; s < kGenSlots; s++) { g.low[s] = k.range(genCount(s)); g.high[s] = k.range(genCount(s)); }
        g.seed = k.next();
        r->seq.track[0].set[P_TYPE] = (uint8_t)k.range(kTypes);
        const Pattern was = p;
        const int from = k.range(8) * 8;
        g.apply(p, T, 0, from, from + 7);
        for (int s = 0; s < kLines; s++) {
            const Line& l = p.line[s];
            if (s < from || s > from + 7) CHECK(!std::memcmp(&l, &was.line[s], sizeof(Line)));
            CHECK(l.note <= N_FIRST + 127 && l.vel <= 127 && l.len < kLens && l.prob <= 100);
            for (int f = 0; f < kFx; f++) CHECK(l.cmd[f] < kCmds && l.val[f] < cmdDef(l.cmd[f]).count);
        }
    }
    // MAGIC on a track button, undone at once
    r->seq.track[0].set[P_TYPE] = TT_NOTE;
    for (int i = 0; i < 20; i++) {
        r->right(B_GEN, true); r->top(3); r->right(B_GEN, false);
        CHECK(filled(r->seq.track[3].p()) >= 2 && r->c.selected == 3 && r->c.view == V_GEN);
    }
}

static void testKeys() {
    R r = rig();
    r->run(100);
    r->tapRight(B_KEYS);
    CHECK(r->c.view == V_KEYS);
    // played while held, nothing written
    r->pad(7, 2, true); r->run(48000);
    CHECK(r->seq.outY[0] > 1.f);
    r->pad(7, 2, false); r->run(100);
    CHECK(r->seq.outY[0] < 1.f && filled(r->seq.track[0].p()) == 0);
    // step recording: notes, rest, STEP 2
    r->tapRight(B_KEYS);
    CHECK(r->c.rec);
    r->tap(7, 0); r->tap(7, 1);
    r->right(B_CLEAR, true); r->tap(0, 0); r->right(B_CLEAR, false);
    r->c.step = 2;
    r->tap(7, 2);
    CHECK(filled(r->seq.track[0].p()) == 3 && r->line(0, 0).note && r->line(0, 1).note && r->line(0, 3).note && r->c.cursor == 5);
    CHECK(r->line(0, 1).note == r->line(0, 0).note + 1);
    r->tapRight(B_CLEAR);
    CHECK(filled(r->seq.track[0].p()) == 2);
    r->tapRight(B_LINE);
    CHECK(!r->c.rec);
    // live: quantized, then with a delay; LEN = time held; heard once
    for (int quan = 1; quan >= 0; quan--) {
        R q = rig();
        q->tapRight(B_KEYS); q->tapRight(B_KEYS);
        q->c.quan = quan;
        q->start();
        q->run(4 * STEP + STEP * 3 / 10);       // 0.3 line after line 5
        q->pad(7, 0, true); q->run(2 * STEP); q->pad(7, 0, false);
        const Line& l = q->line(0, 4);
        CHECK(l.note >= N_FIRST && filled(q->seq.track[0].p()) == 1);
        NEAR(lenLines(l.len), 2.0, 0.01);
        CHECK(quan ? l.cmd[0] == C_NONE : l.cmd[0] == C_DLY);
        if (!quan) NEAR(l.val[0] + cmdDef(C_DLY).offset, 30, 2);
        CHECK(q->up[0].size() == 1);
        q->run(16 * STEP);
        CHECK(q->up[0].size() == 2);
        if (q->up[0].size() == 2) NEAR(q->up[0][1], (20 + (quan ? 0.0 : 0.3)) * STEP, 150);
        q->run(STEP / 2);
        q->pad(7, 0, true); q->run(100); q->pad(7, 0, false);
        CHECK(q->line(0, 6).note || q->line(0, 7).note || filled(q->seq.track[0].p()) >= 1);
    }
    {   // just before a line, quantized: written on it and not played twice
        R q = rig();
        q->tapRight(B_KEYS); q->tapRight(B_KEYS);
        q->note(0, 4, 0);
        q->start();
        q->run(4 * STEP - STEP * 2 / 10);
        q->pad(7, 0, true); q->run(STEP / 2); q->pad(7, 0, false);
        q->run(STEP);
        CHECK(q->up[0].size() == 1 && filled(q->seq.track[0].p()) == 1);
    }
}

// lines heard by track 0, whose line s plays degree s
static std::vector<int> lines(const Rig& r) {
    std::vector<int> v;
    for (size_t i = 0; i < r.x[0].size(); i++) v.push_back((int)std::lround(r.x[0][i] * 12));
    return v;
}
#define SAME(a, ...) do { checks++; const std::vector<int> a_ = (a), b_ = {__VA_ARGS__}; if (a_ != b_) { failures++; std::printf("FAIL line %d :", __LINE__); for (int q_ : a_) std::printf(" %d", q_); std::printf("\n"); } } while (0)
static R perfRig(int last = 15) {
    R r = rig();
    r->seq.set(P_LAST, 0, last);
    for (int s = 0; s <= last; s++) r->note(0, s, s).len = 1;
    r->start();
    return r;
}

static void testPerf() {
    // the effect is asked during line 5 (first half): it starts on line 6, ends the same way
    struct { int f, row; std::vector<int> want; } t[] = {
        {PF_RPT, 3, {1, 2, 3, 4, 1, 2}}, {PF_RPT, 6, {4, 4, 4, 4, 4, 4}},
        {PF_ORD, ORD_REV, {3, 2, 1, 0, 15, 14}}, {PF_ORD, ORD_PEND, {5, 6, 7, 8, 9, 10}},
        {PF_ORD, ORD_EVOD, {11, 13, 15, 0, 2, 4}}, {PF_ORD, ORD_ENDS, {13, 3, 12, 4, 11, 5}},
        {PF_ORD, ORD_SWAP, {4, 7, 6, 9, 8, 11}}, {PF_ORD, ORD_TWCE, {5, 5, 6, 6, 7, 7}}};
    for (auto& c : t) {
        R r = perfRig();
        r->run(4 * STEP + 600);
        r->seq.perf.fx[c.f] = (int8_t)c.row;
        r->run(6 * STEP);
        r->seq.perf.off();
        r->run(3 * STEP);
        std::vector<int> want = {0, 1, 2, 3, 4};
        want.insert(want.end(), c.want.begin(), c.want.end());
        for (int s = 11; s < 14; s++) want.push_back(s);        // back in place
        checks++;
        if (lines(*r) != want) { failures++; std::printf("FAIL effect %d row %d:", c.f, c.row); for (int q : lines(*r)) std::printf(" %d", q); std::printf("\n"); }
        for (size_t i = 0; i < r->up[0].size(); i++) NEAR(r->up[0][i], i * STEP, 60);
        CHECK(r->seq.track[0].p().line[5].note == noteOfDegree(5));
    }
    {   // half a line, x2, /2: timing, then back in place
        const int row[3] = {7, 6, 1}, fx[3] = {PF_RPT, PF_SPD, PF_SPD};
        const double each[3] = {0.5, 0.5, 2.0};
        for (int i = 0; i < 3; i++) {
            R r = perfRig();
            r->run(4 * STEP + 600);
            r->seq.perf.fx[fx[i]] = (int8_t)row[i];
            r->run(4 * STEP);
            r->seq.perf.off();
            r->run(2 * STEP);
            const int n = (int)(4 / each[i]);
            CHECK((int)r->up[0].size() == 5 + n + 2);
            for (int j = 0; j < n && 5 + j < (int)r->up[0].size(); j++) NEAR(r->up[0][5 + j], (5 + j * each[i]) * STEP, 60);
            const std::vector<int> v = lines(*r);
            CHECK(v.size() >= 2 && v[v.size() - 2] == 9 && v.back() == 10);
            if (i == 1) SAME(v, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 9, 10);
            if (i == 2) SAME(v, 0, 1, 2, 3, 4, 5, 6, 9, 10);
        }
    }
    {   // a shorter REPEAT keeps the same end; swing kept
        R r = perfRig();
        r->run(5 * STEP + 600);
        r->seq.perf.fx[PF_RPT] = 3;
        r->run(4 * STEP);
        r->seq.perf.fx[PF_RPT] = 5;
        r->run(4 * STEP);
        SAME(lines(*r), 0, 1, 2, 3, 4, 5, 2, 3, 4, 5, 4, 5, 4, 5);
        r = perfRig();
        r->seq.set(P_SWNG, 0, 10);
        r->seq.perf.fx[PF_ORD] = ORD_SWAP;
        r->run(4 * STEP - 10);
        SAME(lines(*r), 1, 0, 3, 2);
        NEAR(r->up[0][1], 1.2 * STEP, 60);
    }
    {   // the pattern changes while an effect plays, as without it
        R r = perfRig(3);
        r->seq.track[0].pat[1] = r->seq.track[0].pat[0];
        r->line(0, 3).cmd[0] = C_NXT; r->line(0, 3).val[0] = 1;
        r->run(600);
        r->seq.perf.fx[PF_RPT] = 6;
        r->run(6 * STEP);
        CHECK(r->seq.track[0].cur == 1);
        SAME(lines(*r), 0, 0, 0, 0, 0, 0, 0);
    }
    {   // tracks touched, transposition, roll, gate, thin
        R r = perfRig();
        for (int s = 0; s < 16; s++) r->note(1, s, 0);
        r->seq.perf.mask = 1;
        r->seq.perf.fx[PF_TRSP] = 1; r->seq.perf.fx[PF_ROLL] = 2; r->seq.perf.fx[PF_GATE] = 3;
        r->seq.perf.trsp[1] = -3;
        r->run(100);                                            // line 1 is evaluated at the start
        r->run(4 * STEP - 200);
        CHECK(r->up[0].size() == 16 && r->up[1].size() == 4);
        NEAR(r->x[0].back(), 15 / 12.0, 1e-4);
        NEAR(r->x[1].back(), -3 / 12.0, 1e-4);
        NEAR(r->down[0][8] - r->up[0][8], STEP / 8.0, 60);
        r->seq.perf.off();
        r->seq.perf.thin[1] = 0;
        r->run(STEP);
        r->up[1].clear();
        r->run(20 * STEP);
        CHECK(r->up[1].empty());
        r->seq.perf.thin[1] = 100;
        r->seq.perf.mask = 2;
        r->seq.perf.fx[PF_THIN] = 4;
        r->run(1000 * STEP);
        CHECK(r->up[1].size() > 430 && r->up[1].size() < 570);
    }
    {   // controllers: held, locked, temporary, everything off when leaving
        R r = rig();
        r->run(100);
        r->tap(0, 0);
        const Pattern was = r->seq.track[0].p();
        r->tapRight(B_PERF);
        CHECK(r->c.view == V_PERF && r->c.knobPage() == PG_PERF);
        Perf& p = r->seq.perf;
        r->pad(3, 0, true); CHECK(p.fx[PF_RPT] == 3);
        r->pad(5, 0, true); CHECK(p.fx[PF_RPT] == 5);           // the last one pressed
        r->pad(5, 0, false); CHECK(p.fx[PF_RPT] == 3);
        r->pad(3, 0, false); CHECK(p.fx[PF_RPT] == -1);
        r->right(B_PERF, true); r->tap(2, 4); r->right(B_PERF, false);
        CHECK(p.fx[PF_ROLL] == 2 && r->c.view == V_PERF);
        r->tap(4, 4); CHECK(p.fx[PF_ROLL] == 2);                // back to the lock
        r->tap(2, 4); CHECK(p.fx[PF_ROLL] == -1);               // free
        r->right(B_PERF, true); r->tap(2, 4); r->right(B_PERF, false);
        r->top(1); CHECK(p.mask == 0xFD);
        r->right(B_PATT, true); r->tap(2, 6); r->right(B_PATT, false);
        CHECK(r->seq.track[0].cur == 2 && p.fx[PF_ROLL] == 2);  // patterns from PERF
        r->seq.launchRow(0);
        r->cc(2, 100); r->cc(2, 50); r->cc(10, 60); r->cc(10, 100);
        CHECK(p.thin[2] < 100 && p.trsp[2] > 0);
        r->tapRight(B_PERF);
        CHECK(p.fx[PF_ROLL] == -1 && p.thin[2] == 100 && p.trsp[2] == 0 && r->c.view == V_PERF);
        r->right(B_PERF, true); r->tap(1, 7); r->right(B_PERF, false);
        r->tapRight(B_LINE);
        CHECK(p.fx[PF_RND] == -1 && p.mask == 0xFD);
        r->right(B_PERF, true); r->pad(1, 7, true);
        CHECK(p.fx[PF_RND] == 1);
        r->right(B_PERF, false); r->pad(1, 7, false);
        CHECK(p.fx[PF_RND] == -1 && r->c.view == V_LINE);
        CHECK(samePattern(r->seq.track[0].p(), was));           // never writes
    }
    {   // LEDs: the playhead is discreet on the empty lines
        R r = rig();
        r->tap(0, 0);
        r->start();
        r->run(STEP / 4);
        CHECK(r->led(0) == L_RED_MID && r->led(1) == L_RED_LOW);
    }
    {   // every combination in disorder, on every type, rate and direction: levels legal, always back in place
        R a = rig(), b = rig();
        Rng g;
        g.seed(11);
        for (int t = 0; t < kTracks; t++)
            for (Rig* r : {a.get(), b.get()}) {
                r->seq.set(P_TYPE, t, t % 3);
                r->seq.set(P_RATE, t, 4 + t);
                r->seq.set(P_DIR, t, t % 3);                    // not the random ones
                r->seq.set(P_LAST, t, 3 + 7 * t);
                r->seq.set(P_SWNG, t, 3 * t);
                for (int s = 0; s < 60; s += 2) { r->note(t, s, s % 20); if (s % 6 == 0) r->cmd(t, s, 0, C_RTR, 16); }
            }
        a->start(); b->start();
        for (int i = 0; i < 1500; i++) {
            for (int f = 0; f < kPerf; f++) a->seq.perf.fx[f] = (int8_t)(g.range(3) ? -1 : g.range(8));
            a->seq.perf.mask = (uint8_t)g.next();
            const int n = 300 + g.range(9000);
            a->run(n); b->run(n);
            for (int t = 0; t < kTracks; t++) {
                CHECK(a->seq.track[t].pos == b->seq.track[t].pos && a->seq.track[t].k == b->seq.track[t].k);
                CHECK(a->seq.track[t].qn < kQueue && std::fabs(a->seq.outX[t]) <= 10.01f);
            }
        }
        a->seq.perf.off();
        a->run(20 * STEP); b->run(20 * STEP);
        for (int t = 0; t < kTracks; t++) CHECK(a->seq.track[t].played == b->seq.track[t].played && a->seq.track[t].qn == b->seq.track[t].qn);
    }
}

static void testPatterns() {
    {   // a chain with repeats: 2 x pattern 1, 3 x pattern 2
        R r = rig();
        for (int k = 0; k < 2; k++) {
            Pattern& p = r->seq.track[0].pat[k];
            p.last = 3;
            p.rep = k + 1;
            p.line[0].note = noteOfDegree(k);
        }
        r->seq.setChain(0, 0, 1);
        r->start();
        r->run(40 * STEP - 100);
        SAME(lines(*r), 0, 0, 1, 1, 1, 0, 0, 1, 1, 1);
    }
    R r = rig();
    r->run(100);
    r->tap(0, 0); r->tap(1, 3);
    // a row copied to another, undone at once
    r->right(B_PATT, true); r->right(B_COPY, true);
    r->tap(0, 5); r->tap(6, 2);
    r->right(B_COPY, false); r->right(B_PATT, false);
    for (int t = 0; t < kTracks; t++) CHECK(samePattern(r->seq.track[t].pat[6], r->seq.track[t].pat[0]) && r->seq.track[t].cur == 0);
    CHECK(filled(r->seq.track[3].pat[6]) == 1);
    r->tapRight(B_CLEAR);
    CHECK(filled(r->seq.track[3].pat[6]) == 0 && filled(r->seq.track[0].pat[6]) == 0);
    // PATT: the knobs set the pattern held without asking for it, the chain stays
    r->tapRight(B_PATT);
    CHECK(r->c.knobPage() == PG_PATT);
    r->pad(0, 2, true); r->tap(2, 2); r->pad(0, 2, false);
    CHECK(r->seq.track[2].chained());
    r->cc(2, 0); r->cc(10, 64);
    r->pad(1, 2, true); r->cc(2, 40); r->cc(10, 100); r->pad(1, 2, false);
    CHECK(r->seq.track[2].pat[1].rep > 0 && r->seq.track[2].pat[1].last > 15 && r->seq.track[2].chained() && r->seq.track[2].cur == 0);
    CHECK(r->seq.track[2].pat[0].rep == 0);
    r->tap(3, 2);
    CHECK(r->seq.track[2].cur == 3 && !r->seq.track[2].chained());
    // FOLW: both arrows, the page does not move
    r->tapRight(B_LINE);
    r->c.linePage = 2;
    for (int f = 1; f >= 0; f--) {
        r->c.midiIn(0xB8, 116, 127); r->c.midiIn(0xB8, 117, 127); r->c.midiIn(0xB8, 116, 0); r->c.midiIn(0xB8, 117, 0);
        CHECK(r->seq.follow == f && r->c.linePage == 2);
    }
    r->c.midiIn(0xB8, 117, 127); r->c.midiIn(0xB8, 117, 0);
    CHECK(r->c.linePage == 3 && r->seq.follow == 0);
}

static void testSong() {
    auto fillRows = [](Rig& r) {                    // row k: track 1 plays degree k on line 1 of 4, track 2 loops on 3 lines
        for (int k = 0; k < 4; k++) {
            r.seq.track[0].pat[k].last = 3;
            r.seq.track[0].pat[k].line[0].note = noteOfDegree(k);
            r.seq.track[1].pat[k].last = 2;
            r.seq.track[1].pat[k].line[0].note = noteOfDegree(10 + k);
        }
    };
    {
        R r = rig();
        fillRows(*r);
        r->seq.song[0].row = 1; r->seq.song[0].rep = 1;         // row 1 twice
        r->seq.song[5].row = 2; r->seq.song[5].rep = 2;         // row 2 three times (the empty steps are skipped)
        r->seq.setSong(true);
        r->start();
        r->run(40 * STEP - 100);
        SAME(lines(*r), 0, 0, 1, 1, 1, 0, 0, 1, 1, 1);
        for (size_t i = 0; i < r->up[0].size(); i++) NEAR(r->up[0][i], i * 4 * STEP, 60);
        // all the tracks restart with the step: track 2 at 0 3 6 | 8 11 14 17 | 20 ..
        const int want[] = {0, 3, 6, 8, 11, 14, 17, 20, 23, 26, 28, 31, 34, 37};
        CHECK(r->up[1].size() == 14);
        for (size_t i = 0; i < r->up[1].size() && i < 14; i++) NEAR(r->up[1][i], want[i] * STEP, 60);
        r->seq.stop();
        CHECK(r->seq.songStep == -1 && r->seq.songOn);
        r->x[0].clear(); r->start(); r->run(100);
        SAME(lines(*r), 0);
    }
    {   // switched on while playing: at the next bar; controllers
        R r = rig();
        fillRows(*r);
        r->run(100);
        const int pad = 25 + 1;                     // pad 6
        auto lc = [&](int n) { r->c.midiIn(0x98, (uint8_t)n, 127); };
        lc(pad);
        CHECK(r->c.view == V_SONG && r->c.knobPage() == PG_SONG);
        lc(pad); CHECK(!r->seq.songOn);             // no step yet
        r->tap(0, 0); r->tap(1, 0); r->tap(0, 1);
        CHECK(r->seq.song[0].row == 1 && r->seq.song[1].row == 1 && r->seq.song[8].row == 1);
        r->cc(0, 0); r->cc(1, 0);
        r->pad(1, 0, true); r->cc(0, 60); r->cc(1, 30); r->pad(1, 0, false);
        CHECK(r->seq.song[1].row > 1 && r->seq.song[1].rep > 0 && r->seq.song[0].row == 1);
        r->seq.song[1].row = 3; r->seq.song[1].rep = 0;
        r->tap(0, 1); CHECK(!r->seq.song[8].row);   // filled: removed
        r->right(B_COPY, true); r->tap(1, 0); r->tap(4, 4); r->right(B_COPY, false);
        CHECK(r->seq.song[36].row == 3);
        r->right(B_CLEAR, true); r->tap(4, 4); r->right(B_CLEAR, false);
        CHECK(!r->seq.song[36].row);
        r->start();
        r->run(5 * STEP);
        lc(pad); CHECK(r->seq.songOn && r->seq.songStep == -1);
        r->run(10 * STEP);
        CHECK(r->seq.songStep == -1);
        r->run(2 * STEP);
        CHECK(r->seq.songStep == 0);
        r->run(4 * STEP);
        CHECK(r->seq.songStep == 1 && r->seq.track[5].cur == 2);
        r->seq.stop();
        r->pad(1, 0, true); r->c.midiIn(0xB8, 114, 127); r->pad(1, 0, false);
        CHECK(r->c.togglePlay && r->seq.song[1].row == 3);
        r->tapRight(B_LINE);                        // on: the pad blinks in the other views too
        int seen = 0;
        for (int i = 0; i < 20; i++) { r->run(1200); seen |= r->c.wantKnob[kSongPad] == L_GREEN ? 1 : r->c.wantKnob[kSongPad] == L_OFF ? 2 : 4; }
        CHECK(seen == 3);
        r->start(); r->run(100);
        CHECK(r->seq.songStep == 1);
    }
}

static void testPresets() {
    R r = rig();
    r->run(100);
    r->note(0, 0, 3); r->seq.track[0].p().rep = 2;
    r->seq.set(P_TYPE, 1, TT_DRUM); r->seq.set(P_RATE, 0, 9);
    r->seq.bpm = 90; r->seq.scale = 4; r->seq.song[7].row = 2; r->seq.setChain(3, 1, 4); r->seq.track[6].mute = true;
    r->c.midiIn(0x98, 28, 127);
    CHECK(r->c.view == V_PRES);
    r->tap(0, 5); CHECK(r->c.presetNow == -1);                  // empty
    auto save = [&](int row, int col) { r->right(B_COPY, true); r->tap(row, col); r->right(B_COPY, false); };
    save(0, 5);
    CHECK(r->c.presetFull[5] && r->c.presetNow == 5);
    const Pattern one = r->seq.track[0].p();
    // another content in preset 6 + 8
    r->seq.track[0].p().clearLines(); r->note(0, 0, 9);
    r->seq.set(P_TYPE, 1, TT_NOTE); r->seq.set(P_RATE, 0, kRateX1); r->seq.bpm = 120; r->seq.scale = 0; r->seq.song[7].row = 0;
    save(1, 5);
    const Pattern two = r->seq.track[0].p();
    save(0, 5);                                                 // full: asks first
    r->tap(0, 5); r->run(100);
    CHECK(samePattern(r->seq.track[0].p(), one) && r->seq.bpm == 90 && r->seq.scale == 4 && r->seq.song[7].row == 2 &&
          r->seq.track[1].type() == TT_DRUM && r->seq.track[0].set[P_RATE] == 9 && r->seq.track[3].chained() &&
          r->seq.track[6].mute && r->seq.track[0].p().rep == 2 && r->c.presetNow == 5);
    r->tapRight(B_CLEAR); r->run(100);                          // back before the recall, and again
    CHECK(samePattern(r->seq.track[0].p(), two) && r->seq.bpm == 120);
    r->tapRight(B_COPY); r->run(100);
    CHECK(samePattern(r->seq.track[0].p(), one));
    r->tapRight(B_CLEAR); r->run(100);
    CHECK(samePattern(r->seq.track[0].p(), two));
    // playing: at the next bar, to the sample, from line 1
    r->seq.track[0].p().line[3].note = noteOfDegree(1);
    r->start();
    r->run(5 * STEP);
    r->tap(0, 5);
    CHECK(r->seq.pend && samePattern(r->c.preset[5].tr[0].pat[0], one));
    r->up[0].clear();
    r->run(16 * STEP - r->n + 200);
    CHECK(!r->seq.pend && samePattern(r->seq.track[0].p(), one) && r->up[0].size() == 1);
    if (r->up[0].size() == 1) NEAR(r->up[0][0], 16 * STEP, 2);
    // again before the bar: at once; UNDO before the bar: cancelled
    r->tap(1, 5); CHECK(r->seq.pend);
    r->tap(1, 5); CHECK(!r->seq.pend && r->seq.bpm == 120);
    r->tap(0, 5); r->tapRight(B_CLEAR);
    CHECK(!r->seq.pend && r->c.presetNext == -1);
    r->run(40 * STEP);
    CHECK(r->seq.bpm == 120 && r->c.presetNow == 13);
    // stopped while waiting: loaded at once
    r->tap(0, 5); r->seq.stop(); r->run(100);
    CHECK(r->seq.bpm == 90 && r->c.presetNow == 5);
    // new: twice, the presets stay, UNDO goes back; at the next bar while playing
    for (int play = 0; play < 2; play++) {
        if (play) { r->start(); r->run(3 * STEP); }
        r->right(B_CLEAR, true);
        r->c.midiIn(0x98, 28, 127); r->run(100);
        CHECK(r->seq.bpm == 90 && !r->seq.pend);
        r->c.midiIn(0x98, 28, 127); r->run(100);
        r->right(B_CLEAR, false);
        CHECK((r->seq.pend != nullptr) == (play == 1));
        if (play) r->run(20 * STEP);                // 90 BPM: 8000 samples per line
        CHECK(r->seq.bpm == 120 && r->seq.track[0].p().empty() && !r->seq.track[6].mute && !r->seq.track[3].chained() && r->seq.track[1].type() == TT_NOTE);
        CHECK(r->c.presetFull[5] && r->c.presetFull[13] && r->c.presetNow == -1);
        r->tapRight(B_CLEAR); r->run(100);
        CHECK(r->seq.bpm == 90 && samePattern(r->seq.track[0].p(), one));
    }
    r->seq.stop();
    r->tap(0, 5); r->run(100);
    // delete: twice
    r->right(B_CLEAR, true); r->tap(0, 5); CHECK(r->c.presetFull[5]); r->tap(0, 5); r->right(B_CLEAR, false);
    CHECK(!r->c.presetFull[5] && r->c.presetFull[13]);
    // replace: twice
    r->right(B_COPY, true); r->tap(1, 5); CHECK(r->c.preset[13].bpm == 120); r->tap(1, 5); r->right(B_COPY, false);
    CHECK(r->c.preset[13].bpm == 90);
}

static void testMetro() {
    R r = rig();
    std::vector<long> at;
    std::vector<float> peak;
    auto listen = [&](long n) {                                  // start and level of each click
        at.clear(); peak.clear();
        long quiet = 1000;
        for (long i = 0; i < n; i++) {
            const long s = r->n;
            r->run(1);
            const float a = std::fabs(r->seq.outClick);
            if (a > 1e-3f) { if (quiet >= 500) { at.push_back(s); peak.push_back(0.f); } quiet = 0; if (a > peak.back()) peak.back() = a; }
            else quiet++;
        }
    };
    r->start();
    listen(20 * STEP); CHECK(at.empty());                        // REC by default: silent while only playing
    r->tapRight(B_KEYS); r->tapRight(B_KEYS); r->run(100); CHECK(r->c.rec);
    r->start();
    listen(20 * STEP - 100);
    CHECK(at.size() == 5);
    for (size_t i = 0; i < at.size(); i++) { NEAR(at[i], (long)i * 4 * STEP, 5); CHECK(peak[i] > 2.f && peak[i] <= 3.f); }   // 60 %
    r->seq.metro = MT_PLAY; listen(8 * STEP); CHECK(at.empty());
    r->seq.metro = MT_BOTH; listen(8 * STEP); CHECK(at.size() == 2);
    r->tapRight(B_KEYS); r->run(STEP); CHECK(!r->c.rec);         // past the end of the last click
    listen(8 * STEP); CHECK(at.size() == 2);
    r->seq.metro = MT_PLAY; listen(8 * STEP); CHECK(at.size() == 2);
    r->seq.metroVol = 0; listen(8 * STEP); CHECK(at.empty());
    r->seq.metroVol = 100; r->seq.metro = MT_OFF; listen(8 * STEP); CHECK(at.empty());
    r->seq.stop(); r->seq.metro = MT_BOTH; listen(8 * STEP); CHECK(at.empty());
    // knobs of the SETUP page; FILL held on pad 7
    r->knobPage(PG_SETUP);
    r->cc(9, 100); r->cc(9, 20); CHECK(r->seq.metroVol < 60);
    r->cc(8, 100); r->cc(8, 0); CHECK(r->seq.metro == MT_OFF);
    r->c.midiIn(0x98, 27, 127); CHECK(r->c.fillHeld);
    r->c.midiIn(0x88, 27, 0); CHECK(!r->c.fillHeld);
    r->c.midiIn(0x98, 27, 127); r->c.midiIn(0x98, 27, 0); CHECK(!r->c.fillHeld);
    const int page = r->c.page, view = r->c.view;
    r->c.midiIn(0x88, 9, 0); r->c.midiIn(0x88, 26, 0);           // a release never changes the page or the view
    CHECK(r->c.page == page && r->c.view == view);
}

static void testNames() {
    R r = rig();
    char b[12];
    auto text = [&](int p, int t, int s) { r->c.format(p, t, s, b, sizeof(b)); return std::string(b); };
    r->seq.set(P_TYPE, 1, TT_DRUM); r->seq.set(P_TYPE, 2, TT_MOD);
    r->seq.put(1, 0); r->line(1, 0).vel = 77;
    CHECK(text(P_NOTE, 1, 0) == "ON" && text(P_NOTE, 1, 1) == "OFF" && text(P_NOTE, 1, -1) == "ON" && text(P_VEL, 1, 0) == "77");
    CHECK(text(P_NOTE, 0, -1) == "C-4");
    CHECK(std::string(paramName(P_NOTE, TT_DRUM)) == "TRG" && std::string(paramName(P_VEL, TT_MOD)) == "Y" && std::string(paramName(P_LEN, TT_MOD)) == "---" && std::string(paramName(P_LEN, TT_NOTE)) == "LEN");
    CHECK(text(P_LEN, 1, 0) == "---" && text(P_LEN, 0, -1) == "1/2");
    // LEN: no effect on DRUM, the pad held is not removed for all that
    r->c.selected = 1;
    r->cc(2, 20); r->pad(0, 1, true); r->cc(2, 90); r->pad(0, 1, false);
    CHECK(r->line(1, 0).len == 2 && !r->line(1, 0).empty());
    r->c.selected = 2; r->c.gen.what = GT_NOTE;
    CHECK(text(P_GWHAT, 2, -1) == "X");
}

static void cpu() {
    R r = rig();
    for (int t = 0; t < kTracks; t++)
        for (int s = 0; s < 16; s++) { r->note(t, s, s); r->cmd(t, s, 0, C_RTR, 8); r->cmd(t, s, 1, C_GLD, 32); }
    r->start();
    const auto a = std::chrono::steady_clock::now();
    const long n = 48000 * 20;
    for (long i = 0; i < n; i++) { r->seq.process(1.0 / SR); if (i % 32 == 0) { r->c.tick(32.f / 48000.f); Out o; while (r->c.out.pop(o)) {} } }
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
    std::printf("CPU, all tracks busy: %.2f %% of real time; patterns: %d KB\n", 100.0 * s / 20.0, (int)(sizeof(Seq) / 1024));
    std::unique_ptr<State> x(new State);
    const auto c = std::chrono::steady_clock::now();
    for (int i = 0; i < 2000; i++) r->seq.swapWith(*x);
    std::printf("preset recall: %.1f us, 64 presets: %d KB\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - c).count() * 1e6 / 2000, (int)(64 * sizeof(State) / 1024));
}

// controllers shared by two modules (CtrlSlot.hpp): slots, template SysEx, releases, LEDs, knobs
static int drain(Control& c, int* grid = nullptr) {
    Out o;
    int n = 0;
    while (c.out.pop(o)) { n++; if (grid && o.port == IN_GRID) (*grid)++; }
    return n;
}
static void templateTo(Control& c, int number) {     // as the MetaModule gets it: bytes, a clock in between
    const uint8_t b[10] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0xF8, 0x0A, 0x77, (uint8_t)number, 0xF7};
    for (int i = 0; i < 10; i++) c.sysexIn(b[i]);
}
static void testSlots() {
    std::unique_ptr<Seq> sa(new Seq), sb(new Seq);
    std::unique_ptr<Control> pa(new Control), pb(new Control);
    Control &a = *pa, &b = *pb;
    a.seq = sa.get(); b.seq = sb.get();
    const float dt = 32.f / 48000.f;
    auto both = [&](uint8_t s, uint8_t d1, uint8_t d2) { a.midiIn(s, d1, d2); b.midiIn(s, d1, d2); };
    auto run = [&](int n, int& ga, int& gb) { ga = gb = 0; for (int i = 0; i < n; i++) { a.tick(dt); b.tick(dt); drain(a, &ga); drain(b, &gb); } };
    int ga, gb;
    CHECK(a.focus.here() && !a.focus.shown());
    b.setSlot(1);
    CHECK(!b.focus.here() && b.focus.shown() && b.out.head == b.out.tail);
    run(200, ga, gb);
    CHECK(ga > 0 && gb == 0);                        // one module lights the grid
    // user template: nothing changes; another SysEx either
    templateTo(a, 2); templateTo(b, 2);
    CHECK(a.focus.here() && !b.focus.here());
    a.sysexIn(0xF0); a.sysexIn(0x00); a.sysexIn(0x21); a.sysexIn(0x09); a.sysexIn(0xF7);
    CHECK(a.focus.here());
    // factory template 2
    templateTo(a, 9); templateTo(b, 9);
    CHECK(!a.focus.here() && b.focus.here() && a.out.head == a.out.tail);
    a.tick(dt); b.tick(dt);
    CHECK(drain(a) == 0 && drain(b) == 0);           // short delay before the LEDs
    run(200, ga, gb);
    CHECK(ga == 0 && gb >= 16);
    a.resync();
    CHECK(a.out.head == a.out.tail);
    // knobs of slot 2: position followed by slot 1, value unchanged; no jump on return
    both(0xB9, 21, 10); both(0xB9, 21, 90);
    CHECK(a.raw[0] == 90 && b.raw[0] == 90 && a.lastKnob < 0 && b.lastKnob == 0);
    // LEDs of the knob controller on the channel of the slot
    CHECK(b.ledMessage(true, 0, L_RED).b[0] == 0x99 && a.ledMessage(true, 0, L_RED).b[0] == 0x98);
    CHECK(templateSysex(b.focus.slot).b[7] == 9);
    // without SysEx: the first control used on the template, not a release
    both(0x88, 9, 0); both(0xB8, 114, 0);
    CHECK(!a.focus.here());
    both(0x98, 60, 127);                             // not a control of this controller
    CHECK(!a.focus.here());
    both(0xB8, 22, 64);
    CHECK(a.focus.here() && !b.focus.here());
    // taken from the menu of slot 2: slot 1 sees it at its next tick
    b.takeControllers();
    bool sx = false;
    Out o;
    while (b.out.pop(o)) if (o.n == 9 && o.b[7] == 9) sx = true;
    CHECK(sx && b.focus.here() && a.focus.here());
    a.tick(dt);
    CHECK(!a.focus.here());
    b.tick(dt);
    CHECK(b.focus.here());
    // a key held when the controllers leave: gate closed, the module goes on without its grid
    both(0xB8, 22, 65);
    a.setView(V_KEYS);
    both(0x90, 0x34, 127);
    CHECK(a.keyTrack[3 * 8 + 4] == 0 && b.keyTrack[3 * 8 + 4] < 0);
    both(0x98, (uint8_t)(kFillPad < 4 ? 9 + kFillPad : 21 + kFillPad), 127);
    CHECK(a.fillHeld);
    sa->start();
    templateTo(a, 9); templateTo(b, 9);
    CHECK(a.keyTrack[3 * 8 + 4] < 0 && !a.fillHeld && sa->running);
    both(0x90, 0x34, 0);
    b.setView(V_LINE);
    both(0x90, 0x05, 127);
    CHECK(b.nHeld == 1 && a.nHeld == 0);
    both(0x90, 0x05, 0);
}

static void clkPrepare(Seq& s) { for (int i = 0; i < 16; i++) { s.put(0, i); s.track[0].p().line[i].note = noteOfDegree(0); } s.track[0].p().last = 15; }
static int clkRun(Seq& s) {
    s.process(1.0 / 48000.0);
    const bool f = s.fired & 1;
    s.fired = 0;
    return f ? s.track[0].played : -1;
}
#include "SeqClock.inc"

// ---------------------------------------------------------------- mouse and keyboard (SeqTrackerMouse.inc)
struct MouseRig : Rig {
    typedef Control C;
    void ev(int what, int act, int i, float v = 0.f) {
        C::MouseEvent e;
        e.what = (uint8_t)what; e.act = (uint8_t)act; e.i = (int16_t)i; e.v = v;
        c.mouse(e);
        run(64);
    }
    void click(int what, int i) { ev(what, C::MA_DOWN, i); run(30000); ev(0, C::MA_UP, 0); }   // slow: still a click
    void hold(int what, int i) { ev(what, C::MA_HOLD, i); }
    void drag(int k, float v) { ev(C::MW_CELL, C::MA_START, k); for (int i = 0; i < 10; i++) ev(C::MW_CELL, C::MA_MOVE, k, v / 10.f); }
    void twice(int k) { ev(C::MW_CELL, C::MA_DEFAULT, k); }
    void esc() { ev(0, C::MA_RELEASE_ALL, 0); }
};
static void testMouse() {
    typedef Control C;
    std::unique_ptr<MouseRig> r(new MouseRig);
    Control& c = r->c;
    // lines: click = on / off, right click = held (knobs), let go without erasing
    r->click(C::MW_PAD, 8 * 2 + 1);
    CHECK(!r->line(1, 2).empty() && c.nHeld == 0 && !c.ms.any() && c.selected == 1);
    r->hold(C::MW_PAD, 8 * 2 + 1);
    CHECK(c.nHeld == 1 && c.ms.pad[17] && r->led(17) == L_RED);
    r->drag(1, -0.5f);
    NEAR(r->line(1, 2).vel, 100 - 63.5, 1.0);
    r->twice(1);
    CHECK(r->line(1, 2).vel == 100);
    r->drag(4, 1.f);
    CHECK(r->line(1, 2).cmd[0] == kCmds - 1);
    r->drag(5, -1.f);
    CHECK(r->line(1, 2).val[0] == 0);
    r->twice(5);
    CHECK(r->line(1, 2).val[0] == cmdDef(kCmds - 1).def);
    r->twice(4);
    CHECK(r->line(1, 2).cmd[0] == 0);
    r->hold(C::MW_PAD, 8 * 2 + 1);
    CHECK(c.nHeld == 0 && !r->line(1, 2).empty() && !c.ms.any());
    r->hold(C::MW_PAD, 17);
    r->esc();
    CHECK(!r->line(1, 2).empty() && !c.ms.any());
    // a slow drag is not lost
    r->ev(C::MW_CELL, C::MA_START, 1);
    const int fresh = r->seq.track[1].fresh.vel;
    for (int i = 0; i < 100; i++) r->ev(C::MW_CELL, C::MA_MOVE, 1, -0.001f);
    NEAR(r->seq.track[1].fresh.vel, fresh - 12.7, 1.0);
    // two lines held, the second one follows
    r->click(C::MW_PAD, 8 * 4 + 3);
    r->hold(C::MW_PAD, 17);
    r->hold(C::MW_PAD, 35);
    const int v0 = r->line(1, 2).vel, v1 = r->line(3, 4).vel;
    r->drag(1, -0.2f);
    CHECK(r->line(1, 2).vel < v0 && r->line(1, 2).vel - v0 == r->line(3, 4).vel - v1);
    // UNDO with lines held: they are let go, then the undo
    r->click(C::MW_LETTER, B_CLEAR);
    CHECK(c.nHeld == 0 && r->line(1, 2).vel == v0);
    r->click(C::MW_LETTER, B_COPY);
    CHECK(r->line(1, 2).vel < v0);
    // COPY held by the mouse
    r->hold(C::MW_LETTER, B_COPY);
    r->click(C::MW_PAD, 17);
    r->click(C::MW_PAD, 8 * 6 + 5);
    CHECK(r->line(5, 6).vel == r->line(1, 2).vel && !r->line(5, 6).empty());
    r->hold(C::MW_LETTER, B_COPY);
    CHECK(!c.right[B_COPY] && c.copyFrom < 0 && !r->line(5, 6).empty());     // no redo, no undo
    // CLEAR held: line, then the pattern of a track
    r->hold(C::MW_LETTER, B_CLEAR);
    r->click(C::MW_PAD, 8 * 6 + 5);
    CHECK(r->line(5, 6).empty());
    r->click(C::MW_TOP, 3);
    CHECK(r->line(3, 4).empty());
    r->esc();
    CHECK(!c.right[B_CLEAR] && r->line(3, 4).empty() && r->line(5, 6).empty());
    // mute: beside the screen, or F held + track
    r->ev(C::MW_MUTE, C::MA_DOWN, 6);
    CHECK(r->seq.track[6].mute && c.selected != 6);
    r->hold(C::MW_LETTER, B_PERF);
    r->click(C::MW_TOP, 6);
    CHECK(!r->seq.track[6].mute);
    // views: a click changes the view and lets go of the one held
    r->click(C::MW_LETTER, B_TRCK);
    CHECK(c.view == V_TRCK && !c.right[B_PERF] && c.gridView() == V_TRCK);
    r->ev(C::MW_TRACK, C::MA_DOWN, 1);
    r->hold(C::MW_PAD, 8 * 2);
    CHECK(c.nHeld == 1 && c.heldTrack() == 1 && c.heldLine() == 2);
    r->ev(C::MW_TRACK, C::MA_DOWN, 2);
    CHECK(c.nHeld == 0 && !c.ms.any() && c.selected == 2 && !r->line(1, 2).empty());
    r->hold(C::MW_LETTER, B_TRCK);                 // last line
    r->click(C::MW_PAD, 8 * 7 + 2);
    CHECK(r->seq.track[2].p().last == 23);
    r->esc();
    r->hold(C::MW_LETTER, B_LINE);                  // plan
    r->click(C::MW_PAD, 8 * 1 + 4);
    CHECK(c.linePage == 1 && c.selected == 4 && c.gridView() == V_PLAN);
    r->hold(C::MW_LETTER, B_LINE);
    CHECK(c.view == V_TRCK && c.gridView() == V_TRCK);
    // arrows: pages, both = follow, DOWN = all the lines
    r->click(C::MW_ARROW, AR_LEFT);
    CHECK(c.linePage == 0);
    r->hold(C::MW_ARROW, AR_RIGHT);
    r->click(C::MW_ARROW, AR_LEFT);
    CHECK(r->seq.follow && c.linePage == 0 && !c.arrow[AR_LEFT] && !c.arrow[AR_RIGHT] && !c.ms.any());
    r->hold(C::MW_ARROW, AR_LEFT);
    r->click(C::MW_ARROW, AR_RIGHT);
    CHECK(!r->seq.follow);
    r->click(C::MW_LETTER, B_LINE);
    r->click(C::MW_PAD, 0);
    r->click(C::MW_PAD, 8);
    r->ev(C::MW_TRACK, C::MA_DOWN, 0);
    r->hold(C::MW_ARROW, AR_DOWN);
    r->drag(1, -1.f);
    CHECK(r->line(0, 0).vel == 0 && r->line(0, 1).vel == 0);
    r->esc();
    r->hold(C::MW_ARROW, AR_UP);                    // never held
    CHECK(c.togglePlay && !c.ms.any());
    c.togglePlay = false;
    // KEYS: a note while pressed, held with the right button
    r->click(C::MW_LETTER, B_KEYS);
    CHECK(c.view == V_KEYS);
    r->ev(C::MW_PAD, C::MA_DOWN, 60);
    CHECK(c.keyTrack[60] == 0 && r->seq.outY[0] > 1.f);
    r->ev(0, C::MA_UP, 0);
    r->run(STEP);
    CHECK(c.keyTrack[60] < 0 && r->seq.outY[0] < 1.f);
    r->hold(C::MW_PAD, 60);
    r->run(3 * STEP);
    CHECK(r->seq.outY[0] > 1.f);
    r->click(C::MW_LETTER, B_KEYS);                 // REC: the note is let go
    r->run(STEP);
    CHECK(c.rec && r->seq.outY[0] < 1.f);
    r->hold(C::MW_LETTER, B_LINE);
    r->esc();
    c.cursor = 5;
    r->click(C::MW_PAD, 58);
    CHECK(!r->line(0, 5).empty() && c.cursor == 6);
    // PERF: while pressed, or held
    r->click(C::MW_LETTER, B_PERF);
    CHECK(c.view == V_PERF && !c.rec);
    r->ev(C::MW_PAD, C::MA_DOWN, 8 * 3);
    CHECK(r->seq.perf.fx[0] == 3);
    r->ev(0, C::MA_UP, 0);
    CHECK(r->seq.perf.fx[0] < 0);
    r->hold(C::MW_PAD, 8 * 3);
    r->hold(C::MW_PAD, 8 * 2 + 4);
    CHECK(r->seq.perf.fx[0] == 3 && r->seq.perf.fx[4] == 2);
    r->click(C::MW_TOP, 2);
    CHECK(!((r->seq.perf.mask >> 2) & 1));
    r->hold(C::MW_PAD, 8 * 3);
    CHECK(r->seq.perf.fx[0] < 0 && r->seq.perf.fx[4] == 2);
    r->click(C::MW_LETTER, B_PERF);
    CHECK(r->seq.perf.fx[4] < 0 && !c.ms.any());
    // PATT: ask, chain, settings of the pattern held
    r->click(C::MW_LETTER, B_PATT);
    r->click(C::MW_PAD, 8 * 2);
    CHECK(r->seq.track[0].target == 2);
    r->hold(C::MW_PAD, 8 * 4);
    r->drag(0, 1.f);
    CHECK(r->seq.track[0].pat[4].rep == kReps - 1);
    r->hold(C::MW_PAD, 8 * 4);
    CHECK(r->seq.track[0].target == 2 && c.patHeld[0] < 0);     // let go: not asked
    r->hold(C::MW_PAD, 8 * 1);
    r->click(C::MW_PAD, 8 * 3);
    CHECK(r->seq.track[0].chained() && r->seq.track[0].chainLo == 1 && r->seq.track[0].chainHi == 3);
    r->esc();
    CHECK(r->seq.track[0].chained());
    r->hold(C::MW_LETTER, B_PATT);                  // all the tracks
    r->click(C::MW_PAD, 8 * 5 + 6);
    CHECK(r->seq.track[0].target == 5 && r->seq.track[7].target == 5);
    r->hold(C::MW_LETTER, B_COPY);                  // C + H: a row to another
    r->click(C::MW_PAD, 0);
    r->click(C::MW_PAD, 8 * 7);
    r->esc();
    CHECK(!r->seq.track[1].pat[7].line[2].empty() && !c.right[B_PATT] && !c.right[B_COPY]);
    // pads of the knob controller: pages, FILL, SONG, PRESETS
    r->click(C::MW_PAGE, PG_SETUP);
    CHECK(c.view == V_LINE && c.knobPage() == PG_SETUP);
    r->ev(C::MW_PAGE, C::MA_DOWN, kFillPad);
    CHECK(c.fillHeld);
    r->ev(0, C::MA_UP, 0);
    CHECK(!c.fillHeld);
    r->hold(C::MW_PAGE, kFillPad);
    CHECK(c.fillHeld);
    r->hold(C::MW_PAGE, kFillPad);
    CHECK(!c.fillHeld);
    r->hold(C::MW_PAGE, kSongPad);
    CHECK(c.view == V_SONG && !c.ms.any());
    r->click(C::MW_PAD, 0);
    CHECK(r->seq.song[0].row == 1);
    r->hold(C::MW_PAD, 0);
    r->drag(1, 1.f);
    CHECK(r->seq.song[0].rep == kReps - 1);
    r->click(C::MW_ARROW, AR_UP);
    CHECK(c.togglePlay && r->seq.songOn);
    c.togglePlay = false;
    r->hold(C::MW_PAD, 0);
    CHECK(r->seq.song[0].row == 1 && c.stepFirst < 0);
    r->click(C::MW_PAGE, kSongPad);
    CHECK(!r->seq.songOn);
    r->click(C::MW_PAGE, kPresetPad);
    CHECK(c.view == V_PRES);
    r->hold(C::MW_LETTER, B_COPY);
    r->click(C::MW_PAD, 9);
    r->esc();
    CHECK(c.presetFull[9]);
    r->click(C::MW_LETTER, B_LINE);
    r->hold(C::MW_PAD, 8 * 3 + 3);
    CHECK(c.nHeld == 1);
    r->click(C::MW_PAGE, kPresetPad);
    CHECK(!c.ms.any() && c.nHeld == 0);
    r->click(C::MW_PAD, 9);
    CHECK(c.presetNow == 9);
    // GEN: tracks beside the screen, MAGIC
    r->click(C::MW_LETTER, B_GEN);
    r->ev(C::MW_TRACK, C::MA_DOWN, 5);
    CHECK(c.view == V_GEN && c.genMask == 32 && c.selected == 5);
    r->drag(1, 0.3f);
    CHECK(!r->seq.track[5].p().empty());
    r->hold(C::MW_LETTER, B_GEN);
    r->click(C::MW_TOP, 7);
    CHECK(!r->seq.track[7].p().empty() && c.genMask == 128);
    r->esc();
    // keyboard: real press times
    r->ev(C::MW_LETTER, C::MA_KEY_DOWN, B_PATT);
    r->run(30000);
    CHECK(c.gridView() == V_PATT);
    r->ev(C::MW_LETTER, C::MA_KEY_UP, B_PATT);
    CHECK(c.view == V_GEN);
    r->ev(C::MW_LETTER, C::MA_KEY_DOWN, B_LINE);
    r->ev(C::MW_LETTER, C::MA_KEY_UP, B_LINE);
    CHECK(c.view == V_LINE);
    // out of range: nothing
    for (int w = 0; w < 12; w++) for (int a = 0; a < 9; a++) { r->ev(w, a, -1); r->ev(w, a, 200); }
    r->esc();
    CHECK(!c.ms.any());
}
// the controllers leave for another module: what the mouse holds stays, what they held goes
static void testMouseSlots() {
    typedef Control C;
    std::unique_ptr<MouseRig> r(new MouseRig);
    Control& c = r->c;
    r->click(C::MW_PAD, 0);
    r->click(C::MW_PAD, 9);
    r->hold(C::MW_PAD, 9);
    r->pad(0, 0, true);
    CHECK(c.nHeld == 2);
    c.midiIn(0xB9, 21, 64);                         // a message on channel 10: slot 2
    if (c.focus.here()) { c.setSlot(3); c.setSlot(0); }
    c.releaseControls();
    r->run(64);
    CHECK(c.nHeld == 1 && c.order[0] == 9 && c.ms.pad[9] && c.cell[0] < 0 && !r->line(0, 0).empty());
    const int v = r->line(1, 1).vel;
    r->drag(1, -0.3f);
    CHECK(r->line(1, 1).vel < v);
    r->hold(C::MW_PAD, 9);
    CHECK(c.nHeld == 0 && !r->line(1, 1).empty());
    // a view shown by the controllers goes, FILL held by the mouse stays
    r->hold(C::MW_PAGE, kFillPad);
    c.right[B_PATT] = true;
    c.topHeld[3] = true;
    c.releaseControls();
    CHECK(c.fillHeld && !c.right[B_PATT] && !c.topHeld[3]);
    r->esc();
    CHECK(!c.fillHeld);
    // temporary effects: held by the mouse, both the view and the pad stay
    r->hold(C::MW_LETTER, B_PERF);
    r->hold(C::MW_PAD, 8 * 4 + 2);
    c.releaseControls();
    r->run(64);
    CHECK(r->seq.perf.fx[2] == 4 && c.gridView() == V_PERF);
    r->esc();
    CHECK(r->seq.perf.fx[2] < 0 && c.gridView() == V_LINE);
}
// anything in any order: nothing stays held, no pad held twice
static void testMouseRandom() {
    typedef Control C;
    uint32_t x = 12345;
    auto rnd = [&](int n) { x = x * 1664525u + 1013904223u; return (int)((x >> 16) % (uint32_t)n); };
    for (int pass = 0; pass < 6; pass++) {
        std::unique_ptr<MouseRig> r(new MouseRig);
        Control& c = r->c;
        if (pass & 1) r->start();
        for (int k = 0; k < 4000; k++) {
            r->n = 0;
            const int what = rnd(9), i = rnd(what == C::MW_PAD ? 64 : what == C::MW_CELL ? 16 : what == C::MW_ARROW ? 4 : 8);
            if (rnd(8) == 0) {                      // the controllers meanwhile
                if (rnd(2)) r->pad(rnd(8), rnd(9), rnd(2)); else r->cc(rnd(16), rnd(128));
            } else if (rnd(60) == 0) c.releaseControls();
            else r->ev(what, rnd(40) ? rnd(8) : (int)C::MA_RELEASE_ALL, i, rnd(200) / 100.f - 1.f);
            r->run(32);                             // a tick: the mouse forgets what the controllers released
            bool ok = c.nHeld >= 0 && c.nHeld <= 64;
            int n = 0;
            for (int p = 0; p < 64; p++) { n += c.cell[p] >= 0; if (c.ms.pad[p] && !c.padHeld(p)) ok = false; }
            if (n != c.nHeld) ok = false;
            for (int b = 0; b < 8; b++) if (c.ms.letter[b] && !c.right[b]) ok = false;
            CHECK(ok);
            if (!ok) return;
        }
        r->esc();
        c.releaseControls();
        r->run(64);
        CHECK(!c.ms.any() && c.nHeld == 0 && !c.fillHeld && c.stepFirst < 0);
        for (int b = 0; b < 8; b++) CHECK(!c.right[b]);
    }
}

int main() {
    testNotes();
    testTypes();
    testCommands();
    testTime();
    testControl();
    testSlots();
    testClock();
    testUndo();
    testGen();
    testKeys();
    testPerf();
    testPatterns();
    testSong();
    testPresets();
    testMetro();
    testNames();
    testMouse();
    testMouseSlots();
    testMouseRandom();
    cpu();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
