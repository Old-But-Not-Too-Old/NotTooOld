// GridTrig engine + controller tests (no Rack), simulated MIDI:
//   g++ -std=c++11 -O2 -I src tests/GridTrig_test.cpp -o gridtrig_test && ./gridtrig_test [-v]
// -v prints the grid of the selected track as the controller would show it.
#include "GridTrigEngine.hpp"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace gridtrig;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Rig {
    Engine e;
    Controller c;
    Rig() { c.eng = &e; }
    // controller gestures, as raw MIDI
    void pad(int s)       { c.midiIn(0x90, (uint8_t)(16 * (s / 8) + s % 8), 127); c.midiIn(0x90, (uint8_t)(16 * (s / 8) + s % 8), 0); }
    void padDown(int s)   { c.midiIn(0x90, (uint8_t)(16 * (s / 8) + s % 8), 127); }
    void padUp(int s)     { c.midiIn(0x90, (uint8_t)(16 * (s / 8) + s % 8), 0); }
    void trackDown(int t) { c.midiIn(0x90, (uint8_t)(16 * t + 8), 127); }
    void trackUp(int t)   { c.midiIn(0x80, (uint8_t)(16 * t + 8), 0); }
    void trackTap(int t)  { trackDown(t); trackUp(t); }
    void topDown(int b)   { c.midiIn(0xB0, (uint8_t)(104 + b - 1), 127); }   // b = 1..8 as printed
    void topUp(int b)     { c.midiIn(0xB0, (uint8_t)(104 + b - 1), 0); }
    void withTop(int b, int t) { topDown(b); trackTap(t); topUp(b); }
    void tap(int b)       { topDown(b); topUp(b); }                          // short press
    void hold(float s)    { c.tick(s); }                                    // time passes
    void holdTop(int b)   { topDown(b); hold(0.5f); }                       // long hold, no short press
    void on(int t, int s) { e.track[t].p().state[s] = ST_STEP; }
    bool active(int t, int s) const { return e.track[t].p().active(s); }
    // run `n` clocks at `period` seconds, 1 ms resolution; returns high time per track (s)
    void run(int n, float period, float* high = nullptr, int* rises = nullptr) {
        const float dt = 0.0001f;
        bool prev[kTracks] = {};
        for (int k = 0; k < n; k++) {
            e.clock();
            for (float t = 0.f; t < period - dt / 2; t += dt) {
                for (int i = 0; i < kTracks; i++) {
                    const bool g = e.gate(i);
                    if (high && g) high[i] += dt;
                    if (rises && g && !prev[i]) rises[i]++;
                    prev[i] = g;
                }
                e.process(dt);
            }
        }
    }
};

static void printGrid(const Rig& r) {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            const uint8_t v = r.c.led(8 * row + col);
            std::printf("%c", v == OFF ? '.' : v == GREEN ? 'g' : v == RED ? 'R' : v == AMBER ? 'A' : '?');
        }
        const uint8_t v = r.c.led(kLedTrack + row);
        std::printf("  %c\n", "ABCDEFGH"[row] + (v == OFF ? 32 : 0));
    }
}

static void testColours() {
    CHECK(OFF == 12 && RED == 15 && RED_LOW == 13 && GREEN == 60 && GREEN_LOW == 28 && AMBER == 63 && AMBER_LOW == 29,
          "colour codes");
    MidiOut m = ledMessage(9, GREEN);           // step 10 = row 1, col 1
    CHECK(m.b[0] == 0x90 && m.b[1] == 17 && m.b[2] == 60, "grid msg %x %d %d", m.b[0], m.b[1], m.b[2]);
    m = ledMessage(kLedTrack + 7, RED);          // H
    CHECK(m.b[0] == 0x90 && m.b[1] == 120, "track msg %d", m.b[1]);
    m = ledMessage(kLedTop + 4, AMBER);          // button 5
    CHECK(m.b[0] == 0xB0 && m.b[1] == 108 && m.b[2] == 63, "top msg %d", m.b[1]);
}

static void testSequencing() {
    Rig r;
    CHECK(r.e.track[0].p().first == 0 && r.e.track[0].p().last == 63, "default range 1..64");
    for (int t = 0; t < kTracks; t++) r.e.track[t].p().last = 15;
    r.pad(0); r.pad(2);                    // track A: steps 1 and 3
    float high[kTracks] = {}; int rises[kTracks] = {};
    r.run(16, 0.1f, high, rises);          // range 1..16: one loop
    CHECK(rises[0] == 2, "A rises %d", rises[0]);
    // first gate: period not measured yet (default 0.125 s); then the measured 0.1 s
    CHECK(std::fabs(high[0] - (0.5f * kDefaultPeriod + 0.5f * 0.1f)) < 0.002f, "A high %g", high[0]);
    CHECK(rises[1] == 0, "B silent");
    // second loop and position
    r.run(1, 0.1f);
    CHECK(r.e.track[0].pos == 0, "loop back to first, pos %d", r.e.track[0].pos);
    // toggling off
    r.pad(2);
    CHECK(!r.active(0, 2), "toggle off");
}

static void testResetAndRange() {
    Rig r;
    r.run(5, 0.1f);
    CHECK(r.e.track[0].pos == 4, "pos %d", r.e.track[0].pos);
    r.e.reset();
    CHECK(r.c.led(4) == OFF, "no playhead while armed");
    r.run(1, 0.1f);
    CHECK(r.e.track[0].pos == 0, "after reset pos %d", r.e.track[0].pos);

    // 1 held: first pad = first step, second pad = last step
    r.topDown(1); r.pad(8); r.topUp(1);      // one pad: first only, last kept
    CHECK(r.e.track[0].p().first == 8 && r.e.track[0].p().last == 63, "first only: %d..%d", r.e.track[0].p().first, r.e.track[0].p().last);
    r.topDown(1); r.pad(20); r.pad(5); r.topUp(1);   // reversed order: swapped
    CHECK(r.e.track[0].p().first == 5 && r.e.track[0].p().last == 20, "swapped: %d..%d", r.e.track[0].p().first, r.e.track[0].p().last);
    r.topDown(1); r.pad(30); r.topUp(1);     // first after last: last follows
    CHECK(r.e.track[0].p().first == 30 && r.e.track[0].p().last == 30, "last follows: %d..%d", r.e.track[0].p().first, r.e.track[0].p().last);
    r.topDown(1); r.pad(8); r.pad(11); r.topUp(1);
    CHECK(r.e.track[0].p().first == 8 && r.e.track[0].p().last == 11, "range %d..%d", r.e.track[0].p().first, r.e.track[0].p().last);
    r.topDown(1); r.pad(8); r.pad(14); r.pad(11); r.topUp(1);   // third pad: new last from the anchor
    CHECK(r.e.track[0].p().first == 8 && r.e.track[0].p().last == 11, "third pad: %d..%d", r.e.track[0].p().first, r.e.track[0].p().last);
    // pos (0) outside the new range -> next clock plays first
    r.run(1, 0.1f);
    CHECK(r.e.track[0].pos == 8, "jump into range, pos %d", r.e.track[0].pos);
    r.run(4, 0.1f);
    CHECK(r.e.track[0].pos == 8, "4-step loop, pos %d", r.e.track[0].pos);
    // polymetry: B still runs 1..16
    CHECK(r.e.track[1].pos == 5, "B pos %d", r.e.track[1].pos);
    // pads did not toggle steps while 1 was held
    CHECK(!r.active(0, 8) && !r.active(0, 11) && !r.active(0, 20), "no toggle while setting range");
}

static void testMuteSoloSelect() {
    Rig r;
    for (int t = 0; t < kTracks; t++) r.e.track[t].p().state[0] = ST_STEP;
    r.withTop(8, 1);                        // mute B
    CHECK(r.e.track[1].mute && r.c.selected == 0, "mute B without selecting it");
    r.withTop(7, 2); r.withTop(7, 3);       // solo C and D
    CHECK(r.e.track[2].solo && r.e.track[3].solo, "two solos");
    int rises[kTracks] = {};
    r.run(1, 0.1f, nullptr, rises);
    CHECK(rises[2] == 1 && rises[3] == 1 && rises[0] == 0 && rises[1] == 0 && rises[4] == 0,
          "solo C D only: %d %d %d %d %d", rises[0], rises[1], rises[2], rises[3], rises[4]);
    r.withTop(8, 2);                        // mute removes the solo
    CHECK(!r.e.audible(2) && !r.e.track[2].solo, "muted: solo removed");
    // LEDs A-H
    CHECK(r.c.led(kLedTrack + 0) == AMBER, "A selected amber");
    CHECK(r.c.led(kLedTrack + 1) == RED_LOW, "B muted red low");
    CHECK(r.c.led(kLedTrack + 3) == GREEN_LOW, "D solo green low");
    CHECK(r.c.led(kLedTrack + 2) == RED_LOW, "C muted red low");
    r.trackTap(3);
    CHECK(r.c.selected == 3 && r.c.led(kLedTrack + 3) == GREEN, "D selected solo green");
    // top buttons: 1 lit (view steps), the others off
    CHECK(r.c.led(kLedTop + 0) == GREEN && r.c.led(kLedTop + 3) == OFF && r.c.led(kLedTop + 7) == OFF, "top idle");
    r.holdTop(8);
    CHECK(r.c.led(kLedTop + 7) == RED, "8 held red");
    r.topUp(8);
    CHECK(r.c.mode == MODE_STEPS, "long hold of 8: no mode");
}

static void testRandomClearGates() {
    Rig r;
    r.e.rng.seed(1234);
    int total = 0;
    for (int k = 0; k < 50; k++) {
        r.withTop(6, 4);
        for (int s = 0; s < kSteps; s++) total += r.e.track[4].p().active(s);
    }
    const float density = total / (50.f * kSteps);
    CHECK(std::fabs(density - 0.3f) < 0.03f, "density %g", density);
    CHECK(r.c.selected == 0, "random does not select");

    r.withTop(5, 4);
    float lo = 1.f, hi = 0.f;
    for (int s = 0; s < kSteps; s++) {
        const float g = r.e.track[4].p().gate[s];
        lo = g < lo ? g : lo; hi = g > hi ? g : hi;
    }
    CHECK(lo >= 0.1f && hi <= 1.f && hi - lo > 0.5f, "random gates %g..%g", lo, hi);

    // track held + 5: fixed gates
    r.trackDown(4); r.topDown(5); r.topUp(5); r.trackUp(4);
    bool fixed = true;
    for (int s = 0; s < kSteps; s++) fixed &= r.e.track[4].p().gate[s] == kGateDefault;
    CHECK(fixed, "fixed gates");
    CHECK(r.c.selected == 4, "pressing E alone selects it");

    // 1 + track: whole track back to default (both patterns), position kept
    r.withTop(5, 4);
    Track& e4 = r.e.track[4];
    e4.p().first = 2; e4.p().last = 9; e4.mute = true; e4.solo = true; e4.rate = 0; e4.pos = 5; e4.swing = 3;
    e4.pat[1].state[7] = ST_STEP; e4.pat[1].ratchet[7] = 3; e4.cur = e4.target = 1;
    r.withTop(3, 4);                          // 3 + track: no longer an init
    CHECK(e4.mute && e4.pat[1].state[7] == ST_STEP, "3 + track does not init");
    r.withTop(1, 4);
    int on = 0; bool gates50 = true;
    for (int k = 0; k < 2; k++)
        for (int s = 0; s < kSteps; s++) {
            on += e4.pat[k].plays(s) + (e4.pat[k].ratchet[s] != 1);
            gates50 &= e4.pat[k].gate[s] == kGateDefault;
        }
    CHECK(on == 0 && gates50, "init: steps and ratchets of A and B cleared, gates 50%%");
    CHECK(e4.cur == 0 && e4.target == 0, "init: back to pattern A");
    CHECK(e4.pat[0].first == 0 && e4.pat[0].last == 63 && !e4.mute && !e4.solo && e4.rate == kRateDefault && e4.swing == 0,
          "init: range %d..%d mute %d solo %d rate %d swing %d", e4.pat[0].first, e4.pat[0].last, e4.mute, e4.solo,
          e4.rate, e4.swing);
    CHECK(e4.pos == 5, "init keeps the position");
    CHECK(r.c.mode == MODE_STEPS, "1 used as a modifier: no short press");
}

static void testRetrigger() {
    Rig r;
    for (int s = 0; s < 16; s++) { r.e.track[0].p().state[s] = ST_STEP; r.e.track[0].p().gate[s] = 1.f; }
    int rises[kTracks] = {};
    r.run(8, 0.1f, nullptr, rises);
    CHECK(rises[0] == 8, "100%% gates retrigger, rises %d", rises[0]);
}

// steps played by track t over n clocks: count of advances, and their times
static void testRates(bool verbose) {
    struct Case { int rate; int clocks; int steps; };
    const Case cases[] = {{0, 16, 2}, {3, 8, 4}, {kRateDefault, 8, 8}, {5, 8, 16}, {7, 4, 16},
                          {8, 6, 4}, {9, 8, 6}, {10, 4, 6}, {11, 6, 8}};
    for (const Case& c : cases) {
        Rig r;
        r.e.track[0].rate = c.rate;
        for (int s = 0; s < kSteps; s++) r.e.track[0].p().state[s] = ST_STEP;
        int rises[kTracks] = {};
        r.run(c.clocks, 0.1f, nullptr, rises);
        CHECK(rises[0] == c.steps, "rate %d/%d: %d steps over %d clocks, expected %d",
              kRate[c.rate].p, kRate[c.rate].q, rises[0], c.clocks, c.steps);
        if (verbose)
            std::printf("rate %d/%d: %2d steps over %d clocks\n", kRate[c.rate].p, kRate[c.rate].q, rises[0], c.clocks);
    }
    // evenly spread: x3/2 = one step every 2/3 clock
    {
        Rig r;
        r.e.track[0].rate = 10;
        r.on(0, 0); r.on(0, 1); r.on(0, 2);
        r.e.period = 0.1f;                           // as if already measured
        float times[4]; int n = 0; bool prev = false;
        for (int k = 0; k < 2; k++) {
            r.e.clock();
            for (int i = 0; i < 1000; i++) {
                const bool g = r.e.gate(0);
                if (g && !prev && n < 4) times[n++] = k * 0.1f + i * 0.0001f;
                prev = g;
                r.e.process(0.0001f);
            }
        }
        CHECK(n == 3, "x3/2: %d rises", n);
        if (n == 3)
            CHECK(std::fabs(times[1] - times[0] - 0.0667f) < 0.0015f && std::fabs(times[2] - times[1] - 0.0667f) < 0.0015f,
                  "x3/2 spacing %g %g", times[1] - times[0], times[2] - times[1]);
    }
    // divided tracks stay aligned on reset: /4 plays on clocks 1, 5, 9
    {
        Rig r;
        r.e.track[0].rate = 1;
        r.run(3, 0.1f);
        CHECK(r.e.track[0].pos == 0, "/4 after 3 clocks still on step 1, pos %d", r.e.track[0].pos);
        r.run(1, 0.1f);
        CHECK(r.e.track[0].pos == 0, "/4 after 4 clocks still on step 1, pos %d", r.e.track[0].pos);
        r.run(1, 0.1f);
        CHECK(r.e.track[0].pos == 1, "/4: 5th clock plays step 2, pos %d", r.e.track[0].pos);
    }
    // controller: 4 held + A-H selects, 4 held + pad sets the speed, track held + 4 -> x1
    {
        Rig r;
        r.topDown(4);
        r.trackTap(2);
        CHECK(r.c.selected == 2, "4 + C selects C");
        r.pad(10);
        CHECK(r.e.track[2].rate == 10 && !r.e.track[2].p().active(10), "4 + pad 11: x3/2, no toggle");
        CHECK(r.c.led(10) == RED && r.c.led(4) == AMBER && r.c.led(12) == OFF, "speed menu view");
        r.topUp(4);
        r.trackDown(2); r.topDown(4); r.topUp(4); r.trackUp(2);
        CHECK(r.e.track[2].rate == kRateDefault, "C + 4: back to x1");
    }
}

static void testEuclid(bool verbose) {
    Rig r;
    r.topDown(1); r.pad(0); r.pad(7); r.topUp(1);        // range 1..8
    r.e.track[0].p().state[20] = ST_STEP;                        // outside the range: kept
    r.e.track[0].p().gate[2] = 0.8f;
    r.topDown(2); r.pad(2); r.topUp(2);                  // 3 trigs
    char pat[9];
    for (int i = 0; i < 8; i++) pat[i] = r.e.track[0].p().active(i) ? 'x' : '.';
    pat[8] = 0;
    CHECK(!std::strcmp(pat, "x..x..x."), "E(3,8) = %s", pat);
    CHECK(r.e.track[0].p().active(20) && r.e.track[0].p().gate[2] == 0.8f, "outside steps and gates kept");
    // counts on several lengths: exactly k trigs, first step always on, k > n fills the range
    const int lens[] = {5, 7, 12, 16, 64};
    for (int n : lens) {
        r.e.setRange(0, 0, n - 1);
        for (int k = 1; k <= n + 3; k++) {
            r.e.euclid(0, k);
            int on = 0, maxGap = 0, minGap = 99, last = -1;
            for (int i = 0; i < n; i++)
                if (r.e.track[0].p().active(i)) {
                    on++;
                    if (last >= 0) { const int g = i - last; maxGap = g > maxGap ? g : maxGap; minGap = g < minGap ? g : minGap; }
                    last = i;
                }
            const int kk = k > n ? n : k;
            CHECK(on == kk && r.e.track[0].p().active(0), "E(%d,%d): %d trigs", k, n, on);
            CHECK(kk < 2 || maxGap - minGap <= 1, "E(%d,%d) uneven: gaps %d..%d", k, n, minGap, maxGap);
        }
    }
    if (verbose) {
        std::printf("Euclidean, 16 steps:\n");
        r.e.setRange(0, 0, 15);
        for (int k = 1; k <= 16; k++) {
            r.e.euclid(0, k);
            std::printf("  %2d  ", k);
            for (int i = 0; i < 16; i++) std::printf("%c", r.e.track[0].p().active(i) ? 'x' : '.');
            std::printf("\n");
        }
    }
}

static void testPadHeld() {
    Rig r;
    // toggle happens on release
    r.padDown(4);
    CHECK(!r.e.track[0].p().active(4), "no toggle on press");
    CHECK(r.c.led(kLedTop + 0) == GREEN && r.c.led(kLedTop + 1) == OFF && r.c.led(kLedTrack + 1) == OFF,
          "short pad press: 1-8 and A-H unchanged");
    r.padUp(4);
    CHECK(r.e.track[0].p().active(4), "toggle on release");

    // pad held + A-H: stack the step on other tracks, view and selection unchanged
    r.padDown(4);
    r.hold(kEditDelay);
    CHECK(r.c.led(kLedTrack + 0) == GREEN && r.c.led(kLedTrack + 2) == OFF, "stacking view after the delay");
    r.trackTap(2); r.trackTap(5);
    CHECK(r.c.led(kLedTrack + 2) == GREEN, "C now has the step");
    r.padUp(4);
    CHECK(r.e.track[2].p().active(4) && r.e.track[5].p().active(4), "stacked on C and F");
    CHECK(r.e.track[0].p().active(4), "A's step not toggled by the release");
    CHECK(r.c.selected == 0, "selection unchanged");
    r.padDown(4); r.trackTap(2); r.padUp(4);
    CHECK(!r.e.track[2].p().active(4), "pad + C again removes it");

    // pad held + 1-5: probability, one button lit
    r.padDown(4);
    r.hold(kEditDelay);
    CHECK(r.c.led(kLedTop + 4) == AMBER && r.c.led(kLedTop + 1) == GREEN_LOW, "100%%: only button 5 lit");
    r.topDown(2); r.topUp(2);
    CHECK(r.e.track[0].p().prob[4] == 2 && r.e.track[0].p().gate[4] == kGateDefault, "probability 40%%, gate kept");
    CHECK(r.c.led(kLedTop + 1) == AMBER && r.c.led(kLedTop + 0) == GREEN_LOW && r.c.led(kLedTop + 4) == GREEN_LOW,
          "40%%: only button 2 lit");
    CHECK(!r.c.topHeld[1], "2 was not taken as a modifier");
    r.padUp(4);
    CHECK(r.e.track[0].p().active(4), "no toggle after an edit");
    CHECK(r.c.led(4) == GREEN_LOW, "step with a probability shown dimmer");

    // a button at once: the step view shows without waiting for the delay
    r.padDown(30); r.topDown(3); r.topUp(3);
    CHECK(r.c.led(kLedTop + 2) == AMBER, "edit view at once after a button");
    r.padUp(30);
    // pad held + 6-8: condition, exclusive with the probability
    r.padDown(4); r.topDown(7); r.topUp(7);
    CHECK(r.e.track[0].p().cond[4] == 3 && r.e.track[0].p().prob[4] == kProbMax, "1 loop in 3, probability 100%%");
    CHECK(r.c.led(kLedTop + 6) == RED && r.c.led(kLedTop + 5) == GREEN_LOW && r.c.led(kLedTop + 4) == GREEN_LOW,
          "condition view: only 7 lit");
    r.topDown(3); r.topUp(3);                 // a probability: every loop again
    CHECK(r.e.track[0].p().cond[4] == 1 && r.e.track[0].p().prob[4] == 3, "exclusive: 3 after 7 -> every loop, 60%%");
    r.topDown(5); r.topUp(5);
    CHECK(r.e.track[0].p().prob[4] == kProbMax, "back to 100%%");
    r.topDown(7); r.topUp(7);
    r.topDown(7); r.topUp(7);
    CHECK(r.e.track[0].p().cond[4] == 1, "back to every loop");
    r.topDown(6); r.topUp(6); r.padUp(4);
    CHECK(r.e.track[0].p().cond[4] == 2, "1 loop in 2");
    CHECK(r.c.led(4) == GREEN_LOW, "conditional step shown dimmer");

    // modifiers still act on press (1 + pads: range), no toggle on release
    r.topDown(1); r.padDown(8); r.padUp(8); r.padDown(9); r.padUp(9); r.topUp(1);
    CHECK(r.e.track[0].p().first == 8 && r.e.track[0].p().last == 9 && !r.e.track[0].p().active(8), "range with 1, no toggle");
}

static void testRotate() {
    Rig r;
    Pattern& a = r.e.track[0].p();
    r.topDown(1); r.pad(2); r.pad(9); r.topUp(1);          // range 3..10
    a.state[2] = ST_STEP; a.gate[2] = 0.2f; a.cond[2] = 3;     // first step of the range
    a.state[5] = ST_STEP;
    a.state[0] = ST_STEP; a.state[12] = ST_STEP;                    // outside: must not move
    r.topDown(2); r.topDown(1); r.topUp(1); r.topUp(2);     // 2 + 1: left
    CHECK(a.active(9) && a.gate[9] == 0.2f && a.cond[9] == 3 && !a.active(2), "left: first wraps to last with its settings");
    CHECK(a.active(4) && !a.active(5), "left: step 6 -> 5");
    CHECK(a.active(0) && a.active(12), "outside the range unchanged");
    CHECK(!r.c.topHeld[0], "1 not taken as a modifier");
    r.topDown(2); r.topDown(3); r.topUp(3); r.topDown(3); r.topUp(3); r.topUp(2);   // 2 + 3 twice: right
    CHECK(a.active(3) && a.cond[3] == 3 && a.active(6) && !a.active(9), "right x2");
    CHECK(!r.c.topHeld[2], "3 not taken as a modifier");
    int on = 0;
    for (int s = 0; s < kSteps; s++) on += a.active(s);
    CHECK(on == 4, "no step lost: %d", on);
}

static void testConditions() {
    Rig r;
    Pattern& a = r.e.track[0].p();
    a.last = 3;                                   // 4-step loop
    a.state[0] = ST_STEP; a.cond[0] = 1;
    a.state[1] = ST_STEP; a.cond[1] = 2;
    a.state[2] = ST_STEP; a.cond[2] = 3;
    a.state[3] = ST_STEP; a.cond[3] = 4;
    int counts[4] = {};
    const float dt = 0.0001f;
    for (int loop = 0; loop < 12; loop++)
        for (int k = 0; k < 4; k++) {
            r.e.clock();
            r.e.process(dt);
            if (r.e.gate(0)) counts[k]++;
            for (int i = 0; i < 999; i++) r.e.process(dt);
        }
    CHECK(counts[0] == 12 && counts[1] == 6 && counts[2] == 4 && counts[3] == 3,
          "plays per 12 loops: %d %d %d %d", counts[0], counts[1], counts[2], counts[3]);
    // the first loop after a reset always plays
    r.e.reset();
    for (int k = 0; k < 4; k++) {
        r.e.clock(); r.e.process(dt);
        CHECK(r.e.gate(0), "loop 1 after reset plays step %d", k + 1);
        for (int i = 0; i < 999; i++) r.e.process(dt);
    }
}

static void testRangeDisplay(bool verbose) {
    Rig r;
    r.e.track[0].p().last = 15;
    r.pad(0); r.pad(5); r.pad(20);
    r.run(3, 0.1f);                           // playhead on step 3
    CHECK(r.c.led(0) == RED, "first step, active: red");
    CHECK(r.c.led(15) == AMBER, "last step, inactive: amber");
    CHECK(r.c.led(2) == RED && r.c.led(5) == GREEN && r.c.led(1) == OFF, "normal view");
    CHECK(r.c.led(20) == OFF, "active step outside range is off");
    if (verbose) { std::printf("normal view (playhead on 3):\n"); printGrid(r); }
    // holding 1 or 2 does not change the grid (only the top button LED)
    uint8_t before[kLeds], after[kLeds];
    for (int i = 0; i < kLedTop; i++) before[i] = r.c.led(i);
    for (int b = 1; b <= 2; b++) {
        r.holdTop(b);
        for (int i = 0; i < kLedTop; i++) after[i] = r.c.led(i);
        CHECK(!std::memcmp(before, after, kLedTop), "grid unchanged while %d is held", b);
        r.topUp(b);
    }
}

static void testSender() {
    Rig r;
    LedSender s;
    MidiOut m;
    const float dt = 1.f / 48000.f;
    int count = 0; bool sawReset = false;
    float t = 0.f;
    // initial: reset, then the LEDs that are not OFF
    for (; t < 1.f; t += dt)
        if (s.next(r.c, dt, m)) {
            if (t > 0.04f) break;          // later messages are background refresh
            if (m.b[0] == 0xB0 && m.b[1] == 0) sawReset = true; else count++;
        }
    CHECK(sawReset, "reset first");
    // button 1 (view steps), A selected, first and last steps of A
    CHECK(count == 4, "initial diff count %d", count);
    // switching to B, 10 steps 1, 4, .., 28: step 1 (first) turns red, 9 turn green, + A, B LEDs
    for (int i = 0; i < 10; i++) r.e.track[1].p().state[i * 3] = ST_STEP;
    r.trackTap(1);
    count = 0;
    float first = -1.f, lastT = 0.f;
    for (float u = 0.f; u < 0.04f; u += dt)
        if (s.next(r.c, dt, m)) { count++; if (first < 0) first = u; lastT = u; }
    CHECK(count == 12, "track switch sends %d", count);
    CHECK(lastT - first >= 11 * LedSender::kInterval * 0.99f, "rate limit: %g s for %d messages", lastT - first, count);
    // idle: background refresh, about 20 messages per second
    count = 0;
    for (float u = 0.f; u < 1.f; u += dt) if (s.next(r.c, dt, m)) count++;
    CHECK(count >= 18 && count <= 21, "background refresh %d / s", count);
}


// rise times (s, from the start) and high time of track t over n clocks at `period`
static int riseTimes(Rig& r, int t, int n, float period, float* times, int maxTimes, float* high = nullptr) {
    const float dt = 0.0001f;
    const int per = (int)(period / dt + 0.5f);
    int count = 0; bool prev = false;
    for (int k = 0; k < n; k++) {
        r.e.clock();
        for (int i = 0; i < per; i++) {
            r.e.process(dt);
            const bool g = r.e.gate(t);
            if (g && !prev) { if (count < maxTimes) times[count] = (k * per + i) * dt; count++; }
            if (g && high) *high += dt;
            prev = g;
        }
    }
    return count;
}
static bool near(float a, float b, float tol = 0.0015f) { return std::fabs(a - b) < tol; }

static void testShortPress() {
    Rig r;
    CHECK(r.c.mode == MODE_STEPS && r.c.view() == VIEW_STEPS, "defaults");
    const int modes[8] = {MODE_STEPS, MODE_FILL, MODE_PATTERN, MODE_RATE, MODE_RATCHET, MODE_GATE, MODE_SOLO, MODE_MUTE};
    const uint8_t colours[8] = {GREEN, AMBER, AMBER, AMBER, RED, GREEN, GREEN, RED};
    for (int b = 2; b <= 8; b++) {
        r.tap(b);
        CHECK(r.c.mode == modes[b - 1], "button %d: mode %d", b, r.c.mode);
        int lit = 0;
        for (int k = 0; k < 8; k++) lit += r.c.led(kLedTop + k) != OFF;
        CHECK(lit == 1 && r.c.led(kLedTop + b - 1) == colours[b - 1], "button %d: only its LED lit (%d)", b, lit);
    }
    r.tap(8);
    CHECK(r.c.mode == MODE_STEPS && r.c.led(kLedTop + 0) == GREEN, "8 again: back to steps");
    r.tap(7); r.tap(2);
    CHECK(r.c.mode == MODE_FILL, "another mode replaces solo");
    r.tap(1);
    CHECK(r.c.mode == MODE_STEPS, "1: steps");
    r.tap(1);
    CHECK(r.c.mode == MODE_STEPS, "1 again: still steps");
    r.holdTop(2); r.topUp(2);
    CHECK(r.c.mode == MODE_STEPS, "long hold: no change");
    r.tap(2); r.topDown(1); r.pad(5); r.topUp(1);
    CHECK(r.c.mode == MODE_FILL, "1 used for the range: no short press");
    // a track held when the button is pressed: not a short press
    r.c.resetModes();
    r.trackDown(2); r.topDown(5); r.topUp(5); r.trackUp(2);
    CHECK(r.c.mode == MODE_STEPS, "track + 5: no mode change");
    // mode speed: the menu stays, pads set the speed and swing, A-H select
    r.tap(4);
    r.trackTap(3);
    r.pad(6); r.pad(kPadSwing + 2);
    CHECK(r.c.selected == 3 && r.e.track[3].rate == 6 && r.e.track[3].swing == 2 && !r.e.track[3].p().active(6),
          "mode speed");
    CHECK(r.c.led(6) == RED && r.c.led(kPadSwing + 2) == RED, "speed menu shown");
    r.tap(4);
    CHECK(r.c.mode == MODE_STEPS && r.c.led(6) == OFF, "4 again: grid back");
    // mode gate: tap cycles 20..100 %, colours
    r.on(3, 9);
    r.tap(6);
    CHECK(r.c.led(9) == AMBER_LOW, "50%% shown as 60%% (nearest level, rounded up): %d", r.c.led(9));
    r.e.track[3].p().gate[9] = 0.2f;
    CHECK(r.c.led(9) == GREEN_LOW, "20%% green low");
    r.pad(9);
    CHECK(near(r.e.track[3].p().gate[9], 0.4f, 1e-4f) && r.c.led(9) == GREEN, "40%%");
    r.pad(9); CHECK(r.c.led(9) == AMBER_LOW, "60%%");
    r.pad(9); CHECK(r.c.led(9) == AMBER, "80%%");
    r.pad(9); CHECK(r.c.led(9) == RED && r.e.track[3].p().gate[9] == 1.f, "100%%");
    r.pad(9); CHECK(near(r.e.track[3].p().gate[9], 0.2f, 1e-4f), "back to 20%%");
    r.pad(10);
    CHECK(!r.e.track[3].p().plays(10) && r.e.track[3].p().gate[10] == kGateDefault, "off step: nothing");
    r.tap(6);
}

static void testSoloMuteGroups() {
    Rig r;
    // 8 held + several tracks: applied when 8 is released
    r.topDown(8); r.trackTap(1); r.trackTap(2);
    CHECK(!r.e.track[1].mute && !r.e.track[2].mute, "nothing before the release");
    CHECK(r.c.led(kLedTrack + 1) == AMBER && r.c.led(kLedTrack + 0) == OFF, "marked tracks amber");
    r.topUp(8);
    CHECK(r.e.track[1].mute && r.e.track[2].mute && r.c.selected == 0, "B, C muted, selection kept");
    CHECK(r.c.mode == MODE_STEPS, "8 used: no mode");
    // each track toggles
    r.topDown(8); r.trackTap(1); r.trackTap(3); r.topUp(8);
    CHECK(!r.e.track[1].mute && r.e.track[3].mute && r.e.track[2].mute, "toggle each: B off, D on, C kept");
    // pressing a track twice unmarks it
    r.topDown(7); r.trackTap(4); r.trackTap(4); r.trackTap(5); r.topUp(7);
    CHECK(!r.e.track[4].solo && r.e.track[5].solo, "E unmarked, F solo");
    // solo and mute are exclusive
    r.withTop(7, 2);
    CHECK(r.e.track[2].solo && !r.e.track[2].mute, "solo removes the mute");
    r.withTop(8, 2);
    CHECK(r.e.track[2].mute && !r.e.track[2].solo, "mute removes the solo");
    // mode mute: tracks pressed together toggle when the last one is released
    r.tap(8);
    r.trackDown(0); r.trackDown(6);
    CHECK(!r.e.track[0].mute && r.c.led(kLedTrack + 0) == AMBER, "group pending");
    r.trackUp(0);
    CHECK(!r.e.track[0].mute, "still one held");
    r.trackUp(6);
    CHECK(r.e.track[0].mute && r.e.track[6].mute && r.c.selected == 0, "A, G muted, no selection");
    CHECK(r.c.led(kLedTrack + 0) == RED && r.c.led(kLedTrack + 1) == OFF && r.c.led(kLedTrack + 5) == GREEN_LOW,
          "mute view");
    r.trackTap(0);
    CHECK(!r.e.track[0].mute, "single press: A unmuted");
    // track held + 5 / 4 disabled in the modes
    r.e.track[1].p().gate[0] = 0.9f; r.e.track[1].rate = 0;
    r.trackDown(1); r.topDown(5); r.topUp(5); r.topDown(4); r.topUp(4); r.trackUp(1);
    CHECK(r.e.track[1].p().gate[0] == 0.9f && r.e.track[1].rate == 0, "track + 5 / 4 ignored in mode mute");
    CHECK(r.e.track[1].mute && r.c.mode == MODE_MUTE, "B was pressed in mode mute: muted; 5 not a short press");
    // pads edit the steps in mode mute
    r.pad(12);
    CHECK(r.e.track[0].p().active(12), "pads edit steps in mode mute");
    // mode solo view
    r.tap(7);
    CHECK(r.c.mode == MODE_SOLO, "7 replaces mute");
    CHECK(r.c.led(kLedTrack + 5) == GREEN && r.c.led(kLedTrack + 2) == RED_LOW && r.c.led(kLedTrack + 4) == OFF,
          "solo view");
    r.tap(7);
    r.trackTap(2);
    CHECK(r.c.selected == 2, "mode steps: A-H select again");
}

// steps played by track t, one clock at a time: bit s set if the gate rose on step s
static uint64_t played(Rig& r, int t, int n) {
    uint64_t m = 0;
    for (int k = 0; k < n; k++) {
        r.e.clock();
        r.e.process(0.0001f);
        if (r.e.gate(t)) m |= 1ull << r.e.track[t].pos;
        for (int i = 0; i < 999; i++) r.e.process(0.0001f);
    }
    return m;
}

static void testFill() {
    Rig r;
    Pattern& a = r.e.track[0].p();
    a.last = 3;
    r.pad(0); r.pad(1);                               // mode steps: 1, 2
    r.tap(2);                                         // mode Fill
    r.pad(3);                                         // off -> Fill only
    r.pad(0);                                         // step -> no Fill
    CHECK(a.state[0] == ST_NO_FILL && a.state[1] == ST_STEP && a.state[3] == ST_FILL_ONLY, "states %d %d %d",
          a.state[0], a.state[1], a.state[3]);
    CHECK(r.c.led(0) == RED_LOW && r.c.led(1) == GREEN && r.c.led(3) == AMBER && r.c.led(2) == OFF, "Fill view");
    r.tap(1);
    CHECK(r.c.led(0) == RED && r.c.led(1) == GREEN && r.c.led(3) == AMBER, "steps view: Fill-only last step not active");
    CHECK(played(r, 0, 4) == 0x3, "outside Fill: steps 1, 2");
    // temporary Fill: 2 held + track, until 2 is released
    r.topDown(2); r.trackTap(0);
    CHECK(r.e.inFill(0) && !r.e.inFill(1), "temporary Fill on A");
    CHECK(played(r, 0, 4) == 0xA, "in Fill: steps 2, 4");
    r.topUp(2);
    CHECK(!r.e.inFill(0) && r.c.mode == MODE_STEPS, "2 released: Fill off, no mode change");
    // mode Fill: a track held plays its Fill at once; a short press selects
    r.tap(2);
    r.trackDown(0); r.trackDown(2);
    CHECK(r.e.inFill(0) && r.e.inFill(2) && !r.e.inFill(1), "A and C in Fill while held");
    CHECK(r.c.selected == 0, "no selection on press");
    CHECK(played(r, 0, 4) == 0xA, "held track plays its Fill");
    r.hold(0.5f);
    r.trackUp(0); r.trackUp(2);
    CHECK(!r.e.inFill(0) && !r.e.inFill(2) && r.c.selected == 0, "released: Fill off, long press does not select");
    r.trackTap(3);
    CHECK(r.c.selected == 3 && !r.e.inFill(3), "short press selects D");
    r.trackTap(0);
    r.tap(1);
    // continuous Fill: 1 + 2
    r.topDown(1); r.topDown(2); r.topUp(2); r.topUp(1);
    CHECK(r.e.fillAll && r.c.mode == MODE_STEPS && !r.c.topHeld[1], "1 + 2: continuous Fill");
    CHECK(played(r, 0, 4) == 0xA, "continuous Fill");
    bool sawOn = false, sawOff = false;
    for (int k = 0; k < 10; k++) { r.hold(0.05f); (r.c.led(kLedTop + 1) == AMBER ? sawOn : sawOff) = true; }
    CHECK(sawOn && sawOff, "2 blinks during Fill");
    r.topDown(1); r.topDown(2); r.topUp(2); r.topUp(1);
    CHECK(!r.e.fillAll, "1 + 2 again: off");
    // main tap on a Fill-only step makes it a step
    r.pad(3);
    CHECK(a.state[3] == ST_STEP, "Fill only -> step");
    // Euclidean in each layer
    Rig q;
    Pattern& b = q.e.track[0].p();
    b.last = 7;
    b.state[1] = ST_STEP; b.state[3] = ST_FILL_ONLY;
    q.tap(2);
    q.topDown(2); q.pad(3); q.topUp(2);               // Fill view: 4 trigs on the free steps
    CHECK(b.state[0] == ST_FILL_ONLY && b.state[1] == ST_STEP && b.state[2] == ST_FILL_ONLY && b.state[3] == ST_OFF &&
          b.state[4] == ST_FILL_ONLY && b.state[6] == ST_FILL_ONLY, "Euclidean in the Fill layer");
    CHECK(q.c.mode == MODE_FILL, "2 used: still mode Fill");
    q.tap(1);
    q.topDown(2); q.pad(1); q.topUp(2);               // steps view: 2 trigs (1, 5), Fill-only steps kept
    CHECK(b.state[0] == ST_STEP && b.state[1] == ST_OFF && b.state[2] == ST_FILL_ONLY && b.state[4] == ST_STEP,
          "Euclidean in the main layer: %d %d %d %d", b.state[0], b.state[1], b.state[2], b.state[4]);
    // stacking follows the view
    q.tap(2);
    q.padDown(10); q.trackTap(3); q.padUp(10);
    CHECK(q.e.track[3].p().state[10] == ST_FILL_ONLY, "stack in view Fill");
}

static void testPatterns() {
    Rig r;
    Track& a = r.e.track[0];
    a.p().last = 3;
    r.pad(0); r.pad(2);
    // copy A -> B, then edit B
    r.topDown(3);
    CHECK(r.c.led(kPadAllA) == GREEN && r.c.led(kPadAllB) == AMBER_LOW && r.c.led(kPadCopy) == AMBER_LOW &&
          r.c.led(kPadClearOther) == RED_LOW && r.c.led(5) == OFF, "pattern menu");
    r.pad(kPadCopy);
    r.topUp(3);
    CHECK(a.pat[1].state[0] == ST_STEP && a.pat[1].state[2] == ST_STEP && a.pat[1].last == 3, "copied into B");
    CHECK(r.c.mode == MODE_STEPS && !a.p().active(kPadCopy), "3 used: no mode, no toggle");
    // armed (before the first clock): immediate change
    r.withTop(3, 0);
    CHECK(a.cur == 1 && a.target == 1, "armed track changes at once");
    r.pad(1);                                 // edit B
    CHECK(a.pat[1].state[1] == ST_STEP && a.pat[0].state[1] == ST_OFF, "edits go to the playing pattern");
    r.withTop(3, 0);                          // back to A
    a.pat[1].last = 1;                        // B: 2 steps
    r.run(2, 0.1f);
    CHECK(a.cur == 0 && a.pos == 1, "A playing, pos %d", a.pos);
    // change at the end of the loop
    r.withTop(3, 0);
    CHECK(a.cur == 0 && a.target == 1, "pending");
    bool sawA = false, sawB = false;
    r.tap(3);                                 // mode pattern: pending track blinks green / amber
    for (int k = 0; k < 10; k++) {
        r.hold(0.05f);
        const uint8_t v = r.c.led(kLedTrack + 0);
        sawA |= v == GREEN; sawB |= v == AMBER;
    }
    CHECK(sawA && sawB, "pending change blinks green / amber");
    CHECK(r.c.led(kLedTrack + 1) == GREEN, "B on pattern A: green");
    r.tap(3);
    r.run(2, 0.1f);
    CHECK(a.cur == 0 && a.pos == 3, "still A until the end of the loop");
    a.loop = 5;
    r.run(1, 0.1f);
    CHECK(a.cur == 1 && a.pos == 0 && a.loop == 0, "B from its first step, loop 0 (cur %d pos %d loop %d)", a.cur, a.pos, a.loop);
    r.run(2, 0.1f);
    CHECK(a.pos == 0, "B: 2-step loop");
    // twice before the end of the loop: no change
    r.withTop(3, 0); r.withTop(3, 0);
    CHECK(a.target == a.cur, "cancelled");
    // several tracks together, applied on release of 3
    r.topDown(3); r.trackTap(1); r.trackTap(2);
    CHECK(r.c.led(kLedTrack + 1) == RED && r.e.track[1].target == 0, "marked, not yet applied");
    r.topUp(3);
    CHECK(r.e.track[1].target == 1 && r.e.track[2].target == 1, "B and C to pattern B");
    CHECK(r.c.selected == 0, "3 held + tracks: no selection");
    // all tracks
    r.topDown(3); r.pad(kPadAllA); r.topUp(3);
    bool allA = true;
    for (int t = 0; t < kTracks; t++) allA &= r.e.track[t].target == 0;
    CHECK(allA, "all tracks to A");
    // reset applies a pending change
    r.e.toggleTarget(0);
    r.e.reset();
    CHECK(a.cur == a.target, "reset applies the change");
    // clear the other pattern, copy for all tracks
    r.e.setTarget(0, 0); r.e.reset();
    r.topDown(3); r.pad(kPadClearOther); r.topUp(3);
    CHECK(!a.pat[1].plays(0) && a.pat[1].last == 63, "B cleared");
    r.e.track[5].p().state[9] = ST_STEP;
    r.topDown(3); r.pad(kPadCopyAll); r.topUp(3);
    CHECK(r.e.track[5].pat[1].state[9] == ST_STEP && a.pat[1].state[0] == ST_STEP, "copy for all tracks");
    // mode pattern: a group toggles on release; the last track pressed is shown on the grid
    r.e.reset();
    r.tap(3);
    r.trackDown(4); r.trackDown(5);
    CHECK(r.c.selected == 5, "pressed track selected");
    r.trackUp(4); r.trackUp(5);
    CHECK(r.e.track[4].target == 1 && r.e.track[5].target == 1, "group in mode pattern");
    CHECK(r.e.track[5].cur == 1, "armed: changed at once");
    bool on = false, off = false;
    for (int k = 0; k < 10; k++) { r.hold(0.05f); const uint8_t v = r.c.led(kLedTrack + 5); on |= v == AMBER; off |= v == OFF; }
    CHECK(on && off, "selected track blinks in its colour");
    CHECK(r.c.led(kLedTrack + 4) == AMBER, "other track on B: steady amber");
    r.pad(20);
    CHECK(r.e.track[5].p().active(20), "pads edit the selected track in mode pattern");
}

static void testSwing() {
    // 75 %: odd steps delayed by half a step, gate lengths follow the actual step lengths
    Rig r;
    for (int s = 0; s < kSteps; s++) r.on(0, s);
    r.e.period = 0.1f;
    r.topDown(4); r.pad(kPadSwing + 7); r.topUp(4);
    CHECK(r.e.track[0].swing == 7, "swing from the menu");
    float t[8]; float high = 0.f;
    int n = riseTimes(r, 0, 4, 0.1f, t, 8, &high);
    CHECK(n == 4 && near(t[0], 0.f) && near(t[1], 0.15f) && near(t[2], 0.2f) && near(t[3], 0.35f),
          "swung times %d: %g %g %g %g", n, t[0], t[1], t[2], t[3]);
    CHECK(near(high, 0.2f, 0.003f), "high %g", high);
    // odd range length: parity follows the clock, not the position
    Rig q;
    for (int s = 0; s < 3; s++) q.on(0, s);
    q.e.track[0].p().last = 2;
    q.e.period = 0.1f;
    q.e.setSwing(0, 7);
    n = riseTimes(q, 0, 6, 0.1f, t, 8);
    bool ok = n == 6;
    for (int k = 0; k < 6 && ok; k++) ok = near(t[k], 0.1f * k + (k & 1 ? 0.05f : 0.f));
    CHECK(ok, "3-step loop swings with the clock");
    // swing for all tracks, menu view
    q.topDown(4); q.pad(kPadSwingAll + 3);
    CHECK(q.e.track[0].swing == 3 && q.e.track[7].swing == 3, "swing all");
    CHECK(q.c.led(kPadSwing + 3) == RED && q.c.led(kPadSwing) == AMBER_LOW && q.c.led(kPadSwingAll + 3) == RED, "swing menu");
    q.topUp(4);
    q.e.setSwing(1, 0);
    q.topDown(4);
    CHECK(q.c.led(kPadSwingAll + 3) == AMBER_LOW, "row 5: values differ");
    q.topUp(4);
}

static void testRatchet() {
    Rig r;
    r.on(0, 0);
    r.e.track[0].p().ratchet[0] = 3;
    r.e.period = 0.1f;
    float t[8]; float high = 0.f;
    int n = riseTimes(r, 0, 1, 0.1f, t, 8, &high);
    CHECK(n == 3 && near(t[1], 0.0333f) && near(t[2], 0.0667f), "x3: %d rises %g %g", n, t[1], t[2]);
    CHECK(near(high, 0.05f, 0.002f), "x3 high %g", high);
    // 100 % gate x4: four separate triggers
    Rig q;
    q.on(0, 0); q.e.track[0].p().gate[0] = 1.f; q.e.track[0].p().ratchet[0] = 4;
    q.e.period = 0.1f;
    n = riseTimes(q, 0, 1, 0.1f, t, 8);
    CHECK(n == 4, "x4 at 100%%: %d rises", n);
    // with swing: spread over the actual (shorter) length of the odd step
    Rig w;
    w.on(0, 0); w.on(0, 1); w.e.track[0].p().ratchet[1] = 2;
    w.e.period = 0.1f; w.e.setSwing(0, 7);
    n = riseTimes(w, 0, 2, 0.1f, t, 8);
    CHECK(n == 3 && near(t[1], 0.15f) && near(t[2], 0.175f), "swung ratchet: %d %g %g", n, t[1], t[2]);
    // condition applies to the whole step
    Rig c;
    c.on(0, 0); c.e.track[0].p().ratchet[0] = 2; c.e.track[0].p().cond[0] = 2; c.e.track[0].p().last = 0;
    c.e.period = 0.1f;
    n = riseTimes(c, 0, 2, 0.1f, t, 8);
    CHECK(n == 2, "conditional ratchet: one step in two, %d rises", n);
    // ratchet view
    Rig v;
    v.on(0, 4); v.e.track[0].p().state[6] = ST_FILL_ONLY;
    v.tap(5);
    CHECK(v.c.led(4) == GREEN_LOW && v.c.led(6) == GREEN_LOW && v.c.led(5) == OFF, "x1 green low, off off");
    v.pad(4);
    CHECK(v.e.track[0].p().ratchet[4] == 2 && v.c.led(4) == GREEN, "x2 green");
    v.pad(4);
    CHECK(v.c.led(4) == AMBER, "x3 amber");
    v.pad(4);
    CHECK(v.c.led(4) == RED, "x4 red");
    v.pad(4);
    CHECK(v.e.track[0].p().ratchet[4] == 1, "back to x1");
    v.pad(5);
    CHECK(v.e.track[0].p().ratchet[5] == 1 && !v.e.track[0].p().plays(5), "off step: nothing");
    v.pad(6);
    CHECK(v.e.track[0].p().ratchet[6] == 2, "Fill-only step can have a ratchet");
    v.run(5, 0.1f);
    CHECK(v.c.led(4) == AMBER_LOW, "playhead amber low");
    // rotation keeps the ratchet
    v.topDown(1); v.pad(0); v.pad(7); v.topUp(1);
    v.topDown(2); v.topDown(1); v.topUp(1); v.topUp(2);
    CHECK(v.e.track[0].p().ratchet[5] == 2 && v.e.track[0].p().state[5] == ST_FILL_ONLY, "rotation moves the ratchet");
}

static void testProbability() {
    Rig r;
    r.e.rng.seed(99);
    Pattern& a = r.e.track[0].p();
    a.last = 0;                               // one-step loop
    r.on(0, 0); a.prob[0] = 2;                // 40 %
    r.e.period = 0.01f;
    a.ratchet[0] = 3;
    float t[1]; int n = 0;
    for (int k = 0; k < 1000; k++) n += riseTimes(r, 0, 1, 0.01f, t, 1);
    CHECK(n % 3 == 0 && std::fabs(n / 3000.f - 0.4f) < 0.04f, "40%%: %d of 1000 steps (x3)", n / 3);
}

int main(int argc, char** argv) {
    const bool verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    testColours();
    testSequencing();
    testResetAndRange();
    testMuteSoloSelect();
    testRandomClearGates();
    testRetrigger();
    testRates(verbose);
    testEuclid(verbose);
    testPadHeld();
    testConditions();
    testRotate();
    testRangeDisplay(verbose);
    testSender();
    testShortPress();
    testSoloMuteGroups();
    testFill();
    testPatterns();
    testSwing();
    testRatchet();
    testProbability();
    if (fails) std::printf("%d FAILED\n", fails);
    else std::printf("GridTrig: all tests passed\n");
    return fails ? 1 : 0;
}
