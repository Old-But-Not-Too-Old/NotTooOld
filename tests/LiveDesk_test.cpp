// LiveDesk tests, prototype (controller driver and gestures, simulated MIDI):
//   g++ -std=c++11 -O2 -I src tests/LiveDesk_test.cpp -o livedesk_test && ./livedesk_test  (-v: text of every setting)
#include "LiveDeskControl.hpp"
#include <vector>
#include <cstdio>
#include <cstring>

using namespace ldk;

static int checks = 0, fails = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Rig {
    Control c;
    uint8_t shown[xl::kLeds];
    int messages = 0, templates = 0, maxLen = 0;
    Rig() { CHECK(c.mode == MD_FX); c.mode = MD_MUTE; std::memset(shown, 0xFF, sizeof(shown)); wait(0.1f); }
    void in(int s, int d1, int d2) { const uint8_t b[3] = {(uint8_t)s, (uint8_t)d1, (uint8_t)d2}; c.midiIn(b, 3); }
    void wait(float s) {
        const float dt = 32.f / 48000.f;
        for (float t = 0.f; t < s; t += dt) {
            c.tick(dt);
            xl::Out o;
            while (c.nextOut(o)) {
                messages++;
                if (o.n > maxLen) maxLen = o.n;
                CHECK(o.b[0] == 0xF0 && o.b[o.n - 1] == 0xF7);
                for (int i = 1; i < o.n - 1; i++) CHECK(o.b[i] < 0x80);
                if (o.b[6] == 0x77) { templates++; CHECK(o.b[7] == 8); }
                else for (int i = 8; i < o.n - 1; i += 2) { CHECK(o.b[i] < xl::kLeds); shown[o.b[i]] = o.b[i + 1]; }
            }
        }
    }
    static int note(int row, int i) { return (row ? 73 : 41) + (i < 4 ? i : 12 + i); }
    void top(int i, bool on) { in(on ? 0x98 : 0x88, note(0, i), on ? 127 : 0); }
    void bottom(int i, bool on) { in(on ? 0x98 : 0x88, note(1, i), on ? 127 : 0); }
    void tapTop(int i) { top(i, true); wait(0.05f); top(i, false); }
    void tapBottom(int i) { bottom(i, true); wait(0.05f); bottom(i, false); }
    void mode(int m, bool on) { in(on ? 0x98 : 0x88, 105 + m, on ? 127 : 0); }
    void tapMode(int m) { mode(m, true); wait(0.05f); mode(m, false); }
    void arrow(int a, bool on) { in(0xB8, 104 + a, on ? 127 : 0); }
    void tapArrow(int a) { arrow(a, true); arrow(a, false); }
    void knob(int k, int v) { static const int b[3] = {13, 29, 49}; in(0xB8, b[k / 8] + k % 8, v); }
    void fader(int i, int v) { in(0xB8, 77 + i, v); }
};

static void testDecode() {
    int knobs = 0, faders = 0, tops = 0, bottoms = 0, modes = 0, arrows = 0;
    for (int d = 0; d < 128; d++) {
        const xl::Event a = xl::decode(0xB8, (uint8_t)d, 1), b = xl::decode(0x98, (uint8_t)d, 127);
        knobs += a.type == xl::Event::KNOB; faders += a.type == xl::Event::FADER; arrows += a.type == xl::Event::ARROW;
        tops += b.type == xl::Event::TOP; bottoms += b.type == xl::Event::BOTTOM; modes += b.type == xl::Event::MODE;
        CHECK(xl::decode(0xB0, (uint8_t)d, 1).type == xl::Event::NONE);     // another channel
    }
    CHECK(knobs == 24 && faders == 8 && arrows == 4 && tops == 8 && bottoms == 8 && modes == 4);
    CHECK(xl::decode(0x98, 60, 0).value == 0 && xl::decode(0x98, 60, 0).index == 7);   // note on, velocity 0 = released
}

static void testKnobs() {
    Rig r;
    float& v = r.c.val.v[G_AUX1][0];
    CHECK(v == 0.f);
    r.knob(0, 64);
    CHECK(v == 0.f);                                   // first message: position only
    r.knob(0, 65);
    CHECK(v > 0.f && v < 0.03f);                       // moves at once, no jump
    r.knob(0, 127);
    CHECK(std::fabs(v - 1.f) < 1e-5f);                 // both reach the end together
    r.knob(0, 90);
    CHECK(std::fabs(v - 90.f / 127.f) < 1e-4f);        // aligned from there
    // another page: its value does not jump when the same knob moves
    r.tapArrow(xl::AR_DOWN);
    CHECK(r.c.page == PG_LOOP);
    const float before = r.c.val.v[G_FDBK][0];
    r.knob(8, 60); r.knob(8, 59);
    CHECK(std::fabs(r.c.val.v[G_FDBK][0] - before) < 0.02f && r.c.val.v[G_FDBK][0] != before);
    // SPEED: nothing until the knob reaches the value, from either side, also when it jumps over it
    float& s = r.c.val.v[G_SPEED][0];
    r.knob(0, 91); r.knob(0, 93); r.knob(0, 40);
    CHECK(s == 0.75f && std::fabs(r.c.speedKnob(0) - 40.f / 127.f) < 1e-5f);
    r.knob(0, 100);
    CHECK(std::fabs(s - 100.f / 127.f) < 1e-5f && r.c.speedKnob(0) < 0.f);
    r.knob(0, 30); r.knob(0, 0); r.knob(0, 1);
    CHECK(std::fabs(s - 1.f / 127.f) < 1e-5f);          // aligned from there, whatever the steps
    r.knob(0, 120); r.c.speedsToOne();
    for (int x = 119; x >= 97; x--) { r.knob(0, x); CHECK(s == 0.75f); }
    for (int x = 96; x >= 70; x--) r.knob(0, x);
    CHECK(std::fabs(s - 70.f / 127.f) < 1e-5f);
    r.c.speedsToOne();
    for (int x = 71; x <= 94; x++) { r.knob(0, x); CHECK(loopSpeed(s) == 1.f); }
    r.knob(0, 91);
    CHECK(std::fabs(v - 90.f / 127.f) < 1e-4f);
    // SHIFT + knob: default
    r.arrow(xl::AR_LEFT, true);
    r.knob(0, 95);
    r.arrow(xl::AR_LEFT, false);
    CHECK(r.c.val.v[G_SPEED][0] == defaultValue(G_SPEED, 0));
    // faders do not depend on the page; every step of the travel is safe
    for (int p = 0; p < kPages; p++) {
        r.c.page = p;
        for (int x = 0; x <= 127; x++) r.fader(2, x);
        CHECK(std::fabs(r.c.val.v[G_VOL][2] - 1.f) < 1e-4f);
        for (int x = 127; x >= 0; x--) r.fader(2, x);
        CHECK(r.c.val.v[G_VOL][2] < 1e-4f);
    }
    CHECK(r.c.moved[26] && !r.c.moved[25]);
}

static void testPages() {
    Rig r;
    CHECK(pageGroup(PG_LOOP, 2) == G_MIX && pageGroup(PG_CHAN, 2) == G_SEAM);
    CHECK(PG_LOOP == 1 && PG_EQ == 2 && PG_CHAN == 3);
    int seen[kGroups] = {};
    for (int p = 0; p < kPages; p++) for (int k = 0; k < kRows; k++) seen[pageGroup(p, k)]++;
    CHECK(seen[G_VOL] == 0);
    for (int g = 1; g < kGroups; g++) CHECK(seen[g] == 1);
    for (int i = 0; i < kArrowPages; i++) { CHECK(r.c.page == i); r.tapArrow(xl::AR_DOWN); }
    CHECK(r.c.page == PG_SEND);
    r.tapArrow(xl::AR_UP);
    CHECK(r.c.page == PG_FILT);
    r.arrow(xl::AR_LEFT, true);
    r.wait(0.05f);
    CHECK(r.shown[xl::LED_BOTTOM + PG_FILT] == xl::L_AMBER && r.shown[xl::LED_BOTTOM] == xl::L_AMBER_LOW && r.shown[xl::LED_BOTTOM + 7] == xl::L_AMBER_LOW);
    r.tapBottom(7); CHECK(r.c.page == PG_MAST && r.c.loop[7] == LS_EMPTY);       // only this way
    r.arrow(xl::AR_LEFT, false); r.tapArrow(xl::AR_UP); CHECK(r.c.page == PG_FILT);
    r.c.page = PG_MAST; r.tapArrow(xl::AR_DOWN); CHECK(r.c.page == PG_SEND);
    r.arrow(xl::AR_LEFT, true);
    r.tapBottom(6);
    CHECK(r.c.page == PG_FILT);
    r.tapBottom(2);
    r.arrow(xl::AR_LEFT, false);
    CHECK(r.c.page == PG_EQ && r.c.loop[2] == LS_EMPTY && r.c.loop[6] == LS_EMPTY);
    // RECORD ARM held + last bottom button: every speed at 1x, nothing else; SHIFT + it: nothing
    for (int i = 0; i < kCh; i++) { r.c.val.v[G_SPEED][i] = 0.1f * i; r.c.val.v[G_FDBK][i] = 0.3f; }
    r.arrow(xl::AR_LEFT, true); r.tapBottom(7); r.arrow(xl::AR_LEFT, false);
    CHECK(loopSpeed(r.c.val.v[G_SPEED][0]) == -2.f && r.c.loop[7] == LS_EMPTY && r.c.page == PG_MAST);
    r.c.page = PG_EQ;
    const int modeWas = r.c.mode;
    r.mode(MD_LOOP, true); r.wait(0.25f);
    CHECK(r.c.page == PG_EQ && r.shown[xl::LED_BOTTOM + 7] == xl::L_AMBER);      // some speed is not 1x
    r.tapBottom(7); r.wait(0.05f);
    CHECK(r.shown[xl::LED_BOTTOM + 7] == xl::L_OFF && r.c.page == PG_LOOP);
    r.tapBottom(1);                                    // the other buttons are still the loops
    CHECK(r.c.loop[1] == LS_REC && r.c.loop[7] == LS_EMPTY);
    r.c.setLoop(1, LS_EMPTY);
    r.mode(MD_LOOP, false);
    CHECK(r.c.mode == modeWas && r.c.page == PG_EQ);
    for (int i = 0; i < kCh; i++) CHECK(loopSpeed(r.c.val.v[G_SPEED][i]) == 1.f && r.c.val.v[G_FDBK][i] == 0.3f);
    CHECK(r.c.loop[7] == LS_EMPTY && r.c.page == PG_EQ);
}

static void testModes() {
    Rig r;
    CHECK(r.c.mode == MD_MUTE);
    r.tapTop(3);
    CHECK(r.c.mute[3] && !r.c.audible(3) && r.c.audible(2));
    r.wait(0.05f);
    CHECK(r.shown[xl::LED_TOP + 3] == xl::L_RED && r.shown[xl::LED_TOP] == xl::L_GREEN_LOW);
    r.tapMode(MD_SOLO);                                // short press: stays
    CHECK(r.c.mode == MD_SOLO);
    r.tapTop(1);
    CHECK(r.c.audible(1) && !r.c.audible(2));
    // DEVICE held + effect, everything released in any order: back to SOLO, the effect stops
    r.mode(MD_FX, true);
    r.top(0, true);
    CHECK(r.c.fxOn(0));
    r.mode(MD_FX, false);
    CHECK(r.c.mode == MD_SOLO && r.c.fxOn(0));
    r.top(0, false);
    CHECK(!r.c.fxOn(0) && !r.c.solo[0]);
    // held long without use: back too
    r.mode(MD_LOOP, true); r.wait(0.5f); r.mode(MD_LOOP, false);
    CHECK(r.c.mode == MD_SOLO);
    // a second mode button while the first is held
    r.mode(MD_FX, true); r.mode(MD_MUTE, true); r.wait(0.5f); r.mode(MD_FX, false); r.mode(MD_MUTE, false);
    CHECK(r.c.mode == MD_SOLO);
    // SHIFT
    r.arrow(xl::AR_LEFT, true);
    r.tapMode(MD_MUTE); r.tapMode(MD_SOLO);
    CHECK(!r.c.mute[3] && !r.c.solo[1] && r.c.mode == MD_SOLO);
    r.tapMode(MD_FX); r.tapMode(MD_LOOP);
    CHECK(r.c.latch && r.c.quant);
    r.tapArrow(xl::AR_RIGHT);
    CHECK(r.c.taps == 1 && !r.c.freeze);
    r.arrow(xl::AR_LEFT, false);
    r.tapMode(MD_FX);
    r.tapTop(4);
    CHECK(r.c.fxOn(4));
    r.arrow(xl::AR_LEFT, true); r.tapMode(MD_FX); r.arrow(xl::AR_LEFT, false);
    CHECK(!r.c.latch && !r.c.fxOn(4));
    r.arrow(xl::AR_RIGHT, true);
    CHECK(r.c.freeze);
    // SHIFT pressed during FREEZE, then both released
    r.arrow(xl::AR_LEFT, true); r.arrow(xl::AR_RIGHT, false); r.arrow(xl::AR_LEFT, false);
    CHECK(!r.c.freeze && !r.c.shift);
}

static void testLoops() {
    Rig r;
    static const int seq[5] = {LS_REC, LS_PLAY, LS_DUB, LS_PLAY, LS_DUB};
    static const uint8_t col[5] = {xl::L_RED, xl::L_GREEN, xl::L_AMBER, xl::L_GREEN, xl::L_AMBER};
    for (int i = 0; i < 5; i++) {
        r.tapBottom(5);
        r.wait(0.15f);
        CHECK(r.c.loop[5] == seq[i] && r.shown[xl::LED_BOTTOM + 5] == col[i]);
    }
    r.tapMode(MD_LOOP);
    r.top(5, true);
    CHECK(r.c.loop[5] == LS_STOP);                     // stops on the press
    r.wait(0.2f); r.top(5, false);
    CHECK(r.c.loop[5] == LS_STOP);
    r.tapTop(5);
    CHECK(r.c.loop[5] == LS_PLAY);
    r.tapTop(5);
    r.tapBottom(5);                                    // stopped: the loop button plays again
    CHECK(r.c.loop[5] == LS_PLAY);
    r.top(5, true); r.wait(0.9f);
    CHECK(r.c.loop[5] == LS_STOP);
    r.wait(0.2f);
    CHECK(r.c.loop[5] == LS_EMPTY);
    r.top(5, false);
    CHECK(r.c.loop[5] == LS_EMPTY);
    r.top(6, true); r.wait(1.2f); r.top(6, false);     // empty loop: nothing
    CHECK(r.c.loop[6] == LS_EMPTY);
}

// clear with the loop button alone, whatever the mode
static void testClear() {
    for (int m = 0; m < kModes; m++) {
        Rig r;
        r.tapMode(m);
        r.bottom(2, true); r.wait(1.5f); r.bottom(2, false);
        CHECK(r.c.loop[2] == LS_REC);                  // held on an empty loop: records, not cleared
        r.bottom(2, true); r.wait(0.9f);
        CHECK(r.c.loop[2] == LS_PLAY);
        r.wait(0.2f);
        CHECK(r.c.loop[2] == LS_EMPTY);
        r.bottom(2, false); r.wait(1.5f);
        CHECK(r.c.loop[2] == LS_EMPTY);
        r.tapBottom(2); r.tapBottom(2); r.tapBottom(2); r.wait(2.f);
        CHECK(r.c.loop[2] == LS_DUB);                  // released: never cleared
        CHECK(r.c.loop[1] == LS_EMPTY && r.c.loop[3] == LS_EMPTY);
    }
}

static void testTransport() {
    Rig r;
    r.tapBottom(0); r.wait(1.95f); r.tapBottom(0);     // two seconds recorded
    CHECK(std::fabs(r.c.loopLen[0] - 2.f) < 0.01f);
    r.wait(0.95f);
    CHECK(std::fabs(r.c.loopProgress(0) - 0.5f) < 0.01f);
    r.c.val.v[G_SPEED][0] = 0.25f;                     // -1x: backwards, through the start
    r.wait(1.5f);
    CHECK(std::fabs(r.c.loopProgress(0) - 0.75f) < 0.01f);
    r.c.val.v[G_SPEED][0] = 0.5f;                      // stopped by SPEED
    r.wait(0.5f);
    CHECK(std::fabs(r.c.loopProgress(0) - 0.75f) < 0.01f);
    r.c.speedsToOne();
    r.tapMode(MD_LOOP); r.tapTop(0); r.wait(0.3f);
    CHECK(r.c.loopProgress(0) == 0.f && r.c.loopLen[0] > 1.9f);
    // the button goes dark at each start of the loop: one flash per turn, few messages
    r.tapTop(0); r.wait(1.f);
    int flashes = 0; bool dark = false;
    r.messages = 0;
    for (int i = 0; i < 1000; i++) {
        r.wait(0.01f);
        const bool d = r.shown[xl::LED_BOTTOM] == xl::L_OFF;
        flashes += d && !dark;
        dark = d;
    }
    CHECK(flashes == 5 && r.messages <= 10 + 11);
    // longest loop: recording ends by itself
    Rig q;
    q.tapBottom(3);
    q.wait(kLoopMax - 1.f);
    CHECK(q.c.loop[3] == LS_REC && q.c.loopProgress(3) > 0.98f);
    q.wait(1.5f);
    CHECK(q.c.loop[3] == LS_PLAY && q.c.loopLen[3] == kLoopMax);
}

static void testSends() {
    Rig r;
    for (int g = G_AUX1; g <= G_AUX3; g++) for (int c = 0; c < kCh; c++) r.c.val.v[g][c] = 0.5f;
    r.tapMode(MD_SOLO);
    r.mode(MD_MUTE, true); r.wait(0.2f);
    CHECK(r.shown[xl::LED_BOTTOM] == xl::L_AMBER && r.shown[xl::LED_BOTTOM + 3] == xl::L_OFF);
    r.tapBottom(1); r.tapBottom(5); r.wait(0.05f);
    CHECK(r.shown[xl::LED_BOTTOM] == xl::L_AMBER && r.shown[xl::LED_BOTTOM + 1] == xl::L_OFF);
    r.mode(MD_MUTE, false);
    CHECK(r.c.mode == MD_SOLO && r.c.loop[1] == LS_EMPTY && r.c.loop[5] == LS_EMPTY);
    for (int c = 0; c < kCh; c++) CHECK(r.c.val.v[G_AUX2][c] == 0.f && r.c.val.v[G_AUX1][c] == 0.5f && r.c.val.v[G_AUX3][c] == 0.5f);
    r.tapBottom(1);                                    // MUTE released: loops again
    CHECK(r.c.loop[1] == LS_REC);
}

static void testModulation() {
    Rig r;
    // four fast LFOs on settings of the page shown: they move on the screen, nothing is sent
    r.c.page = PG_EQ;
    const int dest[4] = {1, 9, 17, 33};                // VOL1 PAN1 LOW1 HIGH1
    for (int l = 0; l < 4; l++) {
        r.c.val.v[G_LFO1][2 * l] = 1.f;                // 10 Hz
        r.c.val.v[G_LFO2][2 * l] = dest[l] / (float)(kDests - 1);
        r.c.val.v[G_LFO2][2 * l + 1] = 1.f;
    }
    const Values set = r.c.val;
    r.wait(0.1f);
    r.messages = 0;
    float lo = 1.f, hi = 0.f;
    for (int i = 0; i < 500; i++) {
        r.wait(0.01f);
        const float v = r.c.liveValue(G_LOW, 0);
        lo = std::min(lo, v); hi = std::max(hi, v);
    }
    CHECK(lo < 0.05f && hi > 0.95f);
    CHECK(r.messages <= 6);                            // only the background refresh (one per second)
    CHECK(!std::memcmp(&set, &r.c.val, sizeof(set)));  // the settings do not move
    CHECK(r.c.isModulated(G_VOL, 0) && r.c.isModulated(G_HIGH, 0) && !r.c.isModulated(G_MID, 0) && !r.c.isModulated(G_LOW, 1) && !r.c.isModulated(G_AUX1, 0));
    r.c.val.v[G_VOL][0] = 0.f;
    for (int i = 0; i < 50; i++) { r.wait(0.01f); CHECK(r.c.liveValue(G_VOL, 0) == 0.f); }   // closed fader stays closed
    {   // RND: one value per cycle, all over the range; SRND: glides through the same values
        Lfo a; a.seed(7);
        float lo = 9.f, hi = -9.f, sum = 0.f, last = a.value(LW_SRND), step = 0.f; int changes = 0, moved = 0;
        for (int k = 0; k < 200000; k++) {
            const float before = a.value(LW_RND); const double ph = a.phase;
            a.advance(0.01);
            if (a.value(LW_RND) != before) { changes++; moved += a.phase < ph; }
            const float s = a.value(LW_SRND); step = std::max(step, std::fabs(s - last)); last = s;
            lo = std::min(lo, a.value(LW_RND)); hi = std::max(hi, a.value(LW_RND)); sum += a.value(LW_RND);
        }
        CHECK(changes == moved && std::abs(changes - 2000) <= 1);
        CHECK(lo < -0.98f && hi > 0.98f && std::fabs(sum / 200000) < 0.05f);
        CHECK(step < 0.04f);
        for (int w = LW_RND; w <= LW_SRND; w++) CHECK(std::fabs(a.past(w, 0.f) - a.value(w)) < 1e-5f);
        // the screen shows what was played
        std::vector<float> rn, sr;
        for (int k = 0; k < 1000; k++) { a.advance(0.01); rn.push_back(a.value(LW_RND)); sr.push_back(a.value(LW_SRND)); }
        int bad = 0;
        for (int k = 0; k <= 400; k++) { bad += std::fabs(a.past(LW_SRND, k * 0.01f) - sr[999 - k]) > 0.01f; bad += k % 100 && std::fabs(a.past(LW_RND, k * 0.01f) - rn[999 - k]) > 0.01f; }
        CHECK(bad <= 5);
        Control x, y; y.seed(99);
        bool same = true, twins = true;
        for (int l = 0; l < 4; l++) { same = same && x.lfo[l].hist[0] == y.lfo[l].hist[0]; if (l) twins = twins && x.lfo[l].hist[0] == x.lfo[0].hist[0]; }
        CHECK(!same && !twins);
    }
    {   // DEST turned: the old destination stays until the knob rests, those on the way are never moved
        Control k; k.page = PG_LFO;
        const float dt = 32.f / 48000.f;
        auto turn = [&](int cc) { k.knobIn(8, cc); };
        k.val.v[G_LFO2][0] = 1.f / (kDests - 1); k.val.v[G_LFO2][1] = 1.f; k.tick(dt);
        CHECK(k.isModulated(G_VOL, 0));
        turn(2); bool other = false;
        for (int cc = 3; cc <= 60; cc++) {
            turn(cc);
            for (int t = 0; t < 40; t++) { k.tick(dt); for (int g = 0; g < kDestKinds; g++) for (int c = 0; c < kCh; c++) other = other || (k.modBy[g][c] >= 0 && (g || c)); }
        }
        CHECK(!other && k.isModulated(G_VOL, 0));
        for (int t = 0; t < 500; t++) k.tick(dt);
        const int d = pick(k.val.v[G_LFO2][0], kDests) - 1;
        CHECK(d > 8 && !k.isModulated(G_VOL, 0) && k.modBy[d / kCh][d % kCh] == 0);
        turn(90); k.save(0); k.val.v[G_LFO2][0] = 0.f; k.recall(0); k.tick(dt);      // preset: at once
        CHECK(k.dest[0][0] == pick(k.val.v[G_LFO2][0], kDests) && k.dest[0][0] > 0);
        turn(100); k.shift = true; turn(101); k.tick(dt);                           // SHIFT + knob: OFF at once
        CHECK(k.dest[0][0] == 0);
    }
    // colours: the LFO, or "several"; the two destinations of one LFO on the same setting are still one
    CHECK(r.c.modulatedBy(G_VOL, 0) == 0 && r.c.modulatedBy(G_PAN, 0) == 1 && r.c.modulatedBy(G_LOW, 0) == 2 && r.c.modulatedBy(G_MID, 0) == -1);
    r.c.val.v[G_LFO3][0] = 1.f / (kDests - 1); r.c.val.v[G_LFO3][1] = 1.f; r.wait(0.01f);
    CHECK(r.c.modulatedBy(G_VOL, 0) == 0);
    r.c.val.v[G_LFO3][2] = 1.f / (kDests - 1); r.c.val.v[G_LFO3][3] = 1.f; r.wait(0.01f);
    CHECK(r.c.modulatedBy(G_VOL, 0) == kMulti);
    // sends: moved, closed ones stay closed
    r.c.val.v[G_LFO3][2] = (1 + 6 * kCh + 3) / (float)(kDests - 1);   // AUX2 of channel 4
    r.wait(0.01f);
    CHECK(r.c.modulatedBy(G_AUX2, 3) == 1);
    for (int i = 0; i < 50; i++) { r.wait(0.01f); CHECK(r.c.liveValue(G_AUX2, 3) == 0.f); }
    r.c.val.v[G_AUX2][3] = 0.5f;
    lo = 1.f;
    for (int i = 0; i < 50; i++) { r.wait(0.01f); lo = std::min(lo, r.c.liveValue(G_AUX2, 3)); }
    CHECK(lo < 0.05f);
    // every destination: reachable with the 127 steps of a knob, in files too
    bool seen[kDests] = {};
    for (int i = 0; i <= 127; i++) seen[pick(i / 127.f, kDests)] = true;
    for (int d = 0; d < kDests; d++) CHECK(seen[d]);
    for (int count : {kDestsV1, kDestsV2}) for (int d = 0; d < count; d++) {
        Values o;
        o.v[G_LFO3][6] = d / (count - 1.f);
        o.convertDests(count);
        CHECK(pick(o.v[G_LFO3][6], kDests) == d && pick(o.v[G_LFO2][0], kDests) == 0);
    }
    r.c.val.v[G_LFO2][5] = 0.5f; r.wait(0.01f);        // depth 0: not modulated any more
    CHECK(!r.c.isModulated(G_LOW, 0) && r.c.liveValue(G_LOW, 0) == r.c.val.v[G_LOW][0]);
}

static void testPresets() {
    Rig r;
    auto with = [&](int arrow, int i, float t) { r.arrow(arrow, true); r.top(i, true); r.wait(t); r.top(i, false); r.arrow(arrow, false); };
    r.fader(0, 100); r.fader(0, 40);
    r.tapTop(2);
    const Values a = r.c.val;
    with(xl::AR_UP, 5, 0.05f);                         // empty slot: saved at once
    CHECK(r.c.bank.p[5].used && r.c.preset == 5 && r.c.page == PG_SEND && !r.c.mute[5]);
    r.c.val.init(); r.c.mute[2] = false; r.c.mute[4] = true; r.c.solo[1] = true; r.c.loop[3] = LS_PLAY; r.c.page = PG_FX;
    with(xl::AR_UP, 5, 0.5f);                          // stored slot: a short press does not replace it
    CHECK(!std::memcmp(&a, &r.c.bank.p[5].val, sizeof(a)));
    with(xl::AR_DOWN, 4, 0.1f);                        // empty preset: nothing changes
    CHECK(r.c.mute[4] && r.c.preset == 5 && !r.c.bank.p[4].used);
    with(xl::AR_DOWN, 5, 0.1f);
    CHECK(!std::memcmp(&a, &r.c.val, sizeof(a)));
    CHECK(r.c.mute[2] && !r.c.mute[4] && !r.c.solo[1] && r.c.loop[3] == LS_PLAY && r.c.page == PG_FX);
    const float v = r.c.val.v[G_VOL][0];               // the fader catches up without a jump
    r.fader(0, 41);
    CHECK(std::fabs(r.c.val.v[G_VOL][0] - v) < 0.03f);
    r.c.val.v[G_PAN][1] = 0.9f;
    with(xl::AR_UP, 5, 1.2f);                          // held: replaced
    CHECK(r.c.bank.p[5].val.v[G_PAN][1] == 0.9f);
    r.c.val.v[G_PAN][1] = 0.2f;                        // UP released before the end: cancelled
    r.arrow(xl::AR_UP, true); r.top(5, true); r.wait(0.5f); r.arrow(xl::AR_UP, false); r.wait(1.f); r.top(5, false);
    CHECK(r.c.bank.p[5].val.v[G_PAN][1] == 0.9f && !r.c.mute[5]);
    // LEDs, and the bottom row does nothing
    r.arrow(xl::AR_DOWN, true); r.wait(0.5f);
    CHECK(!r.c.presetView() && r.shown[xl::LED_TOP + 5] != xl::L_AMBER);   // not shown on a slow click
    r.wait(0.2f);
    CHECK(r.shown[xl::LED_TOP + 5] == xl::L_AMBER && r.shown[xl::LED_TOP] == xl::L_OFF);
    r.tapBottom(0);
    CHECK(r.c.loop[0] == LS_EMPTY);
    r.arrow(xl::AR_DOWN, false);
    r.arrow(xl::AR_UP, true); r.wait(0.7f);
    CHECK(r.shown[xl::LED_TOP + 5] == xl::L_RED && r.shown[xl::LED_TOP] == xl::L_RED_LOW);
    r.wait(0.3f); r.arrow(xl::AR_UP, false);
    CHECK(r.c.page == PG_FX);                          // held without use: same page
    r.arrow(xl::AR_UP, true); r.wait(0.5f); r.arrow(xl::AR_UP, false);
    CHECK(r.c.page == PG_CHAN);                        // slow click: page change
    r.arrow(xl::AR_LEFT, true); r.top(1, true); r.wait(1.5f); r.top(1, false); r.arrow(xl::AR_LEFT, false);
    CHECK(!r.c.bank.p[1].used && !r.c.mute[1]);        // SHIFT + top row: effects on this channel, no preset
}

static void testPagePresets() {
    Rig r;
    auto tapB = [&](int a, int i, float held) { r.arrow(a, true); r.bottom(i, true); r.wait(held); r.bottom(i, false); r.arrow(a, false); };
    r.c.page = PG_EQ;
    for (int c = 0; c < kCh; c++) { r.c.val.v[G_HIGH][c] = 0.1f * c; r.c.val.v[G_VOL][c] = 0.2f; r.c.val.v[G_PAN][c] = 0.3f; }
    tapB(xl::AR_UP, 2, 0.05f);                         // empty: at once; the page and the loops stay
    CHECK(r.c.bank.page[PG_EQ][2].used && r.c.pagePreset[PG_EQ] == 2 && r.c.page == PG_EQ && r.c.loop[2] == LS_EMPTY && !r.c.bank.p[2].used);
    for (int p = 0; p < kPages; p++) if (p != PG_EQ) CHECK(!r.c.bank.page[p][2].used && r.c.pagePreset[p] == -1);
    for (int c = 0; c < kCh; c++) r.c.val.v[G_HIGH][c] = r.c.val.v[G_VOL][c] = r.c.val.v[G_PAN][c] = 0.9f;
    r.c.mute[1] = true;
    tapB(xl::AR_DOWN, 2, 0.05f);                       // this page only
    for (int c = 0; c < kCh; c++) CHECK(r.c.val.v[G_HIGH][c] == 0.1f * c && r.c.val.v[G_VOL][c] == 0.9f && r.c.val.v[G_PAN][c] == 0.9f);
    CHECK(r.c.mute[1] && r.c.page == PG_EQ && r.c.preset == -1);
    const Values before = r.c.val;
    tapB(xl::AR_DOWN, 5, 0.05f);                       // empty: nothing
    CHECK(!std::memcmp(&before, &r.c.val, sizeof(before)) && r.c.pagePreset[PG_EQ] == 2);
    r.c.val.v[G_LOW][0] = 0.77f;
    tapB(xl::AR_UP, 2, 0.5f);                          // filled: held too short
    CHECK(r.c.bank.page[PG_EQ][2].v[2][0] == 0.5f);
    r.arrow(xl::AR_UP, true); r.bottom(2, true); r.wait(0.5f); r.arrow(xl::AR_UP, false); r.wait(1.f); r.bottom(2, false);
    CHECK(r.c.bank.page[PG_EQ][2].v[2][0] == 0.5f);    // UP released: cancelled
    tapB(xl::AR_UP, 2, 1.1f);
    CHECK(r.c.bank.page[PG_EQ][2].v[2][0] == 0.77f);
    r.arrow(xl::AR_DOWN, true); r.wait(0.8f);          // LEDs: bottom row = this page
    CHECK(r.shown[xl::LED_BOTTOM + 2] == xl::L_AMBER && r.shown[xl::LED_BOTTOM] == xl::L_OFF && r.shown[xl::LED_TOP + 2] == xl::L_OFF);
    r.arrow(xl::AR_DOWN, false);
    r.arrow(xl::AR_UP, true); r.wait(0.8f);
    CHECK(r.shown[xl::LED_BOTTOM + 2] == xl::L_RED && r.shown[xl::LED_BOTTOM] == xl::L_RED_LOW);
    r.arrow(xl::AR_UP, false);
    // MAST page: its presets hold the room, those of the desk hold DUCK and the LFO amount
    {
        Rig q;
        auto fill = [&](float x) { for (int g = G_MST1; g <= G_MST3; g++) for (int c = 0; c < kCh; c++) q.c.val.v[g][c] = x; };
        auto check = [&](float room, float music) {
            int n = 0;
            for (int g = G_MST1; g <= G_MST3; g++) for (int c = 0; c < kCh; c++) {
                if (!isUsed(g, c)) continue;
                CHECK(q.c.val.v[g][c] == (roomSetting(g, c) ? room : music));
                n += roomSetting(g, c);
            }
            CHECK(n == 15);
        };
        q.c.page = PG_MAST;
        fill(0.2f); q.c.savePage(PG_MAST, 0); q.c.save(0);
        fill(0.7f); q.c.recallPage(PG_MAST, 0); check(0.2f, 0.7f);
        fill(0.7f); q.c.recall(0); check(0.7f, 0.2f);
        q.c.savePage(PG_MAST, 3); q.c.savePage(PG_EQ, 3); q.c.recall(0);
        CHECK(q.c.pagePreset[PG_MAST] == 3 && q.c.pagePreset[PG_EQ] == -1);
    }
    // LFO page: destinations at once
    r.c.page = PG_LFO;
    r.c.val.v[G_LFO2][0] = 1.f / kDests + 0.01f; r.c.val.v[G_LFO2][1] = 1.f; r.wait(0.01f);
    const int d = r.c.dest[0][0];
    tapB(xl::AR_UP, 7, 0.05f); r.c.val.v[G_LFO2][0] = 0.f; r.wait(0.4f);
    CHECK(d > 0 && r.c.dest[0][0] == 0);
    tapB(xl::AR_DOWN, 7, 0.05f);
    CHECK(r.c.dest[0][0] == d);
    // a preset of the whole desk: page presets stay in memory, none is current any more
    r.c.save(0); r.c.recall(0);
    CHECK(r.c.pagePreset[PG_LFO] == -1 && r.c.bank.page[PG_LFO][7].used);
}

static void testFxTracks() {
    Rig r;
    for (int i = 0; i < kCh; i++) CHECK(r.c.fxTrack[i]);
    r.arrow(xl::AR_LEFT, true); r.wait(0.05f);
    CHECK(r.shown[xl::LED_TOP + 3] == xl::L_GREEN && !r.c.trackView());
    r.tapTop(3); r.wait(0.05f);
    CHECK(!r.c.fxTrack[3] && r.c.fxTrack[2] && !r.c.mute[3] && r.shown[xl::LED_TOP + 3] == xl::L_OFF && r.c.trackView());
    r.arrow(xl::AR_LEFT, false);
    CHECK(!r.c.trackView());
    r.c.save(1);
    r.arrow(xl::AR_LEFT, true); r.tapTop(3); r.tapTop(0); r.arrow(xl::AR_LEFT, false);
    CHECK(r.c.fxTrack[3] && !r.c.fxTrack[0]);
    r.c.recall(1);
    CHECK(!r.c.fxTrack[3] && r.c.fxTrack[0]);
    r.c.init();
    CHECK(r.c.fxTrack[3]);
}

static void testLfoAmount() {
    Rig r;
    r.c.val.v[G_LFO2][0] = 1.f / (kDests - 1); r.c.val.v[G_LFO2][1] = 1.f;      // LFO 1 on the volume of channel 1
    r.wait(0.4f);
    float full = 0.f, half = 0.f, none = 0.f;
    for (float* m : {&full, &half, &none}) {
        r.c.val.v[G_MST1][MC_LFO] = m == &full ? 1.f : m == &half ? 0.5f : 0.f;
        for (int k = 0; k < 800; k++) { r.wait(0.01f); *m = std::max(*m, std::fabs(r.c.mod[0][0])); }
    }
    CHECK(full > 0.99f && std::fabs(half - 0.5f * full) < 0.01f && none == 0.f);
}

static void testRecordArm() {
    Rig r;
    r.tapMode(MD_LOOP);
    CHECK(r.c.mode == MD_LOOP && r.c.page == PG_SEND); // short press: the mode only
    r.c.page = PG_EQ; r.tapMode(MD_MUTE);
    CHECK(r.c.page == PG_EQ);
    r.mode(MD_LOOP, true); r.wait(0.5f);
    CHECK(r.c.page == PG_LOOP);
    r.mode(MD_LOOP, false);
    CHECK(r.c.mode == MD_MUTE && r.c.page == PG_EQ);   // held: both come back
    r.mode(MD_LOOP, true); r.top(0, true); r.top(0, false); r.wait(0.01f);
    CHECK(r.c.page == PG_LOOP);                        // used: at once
    r.mode(MD_LOOP, false);
    CHECK(r.c.mode == MD_MUTE && r.c.page == PG_EQ);
    r.mode(MD_LOOP, true); r.wait(0.5f); r.tapArrow(xl::AR_DOWN); r.tapArrow(xl::AR_DOWN); r.wait(0.1f); r.mode(MD_LOOP, false);
    CHECK(r.c.page == PG_CHAN);                        // page changed by hand meanwhile: kept
    r.arrow(xl::AR_LEFT, true); r.tapMode(MD_LOOP); r.arrow(xl::AR_LEFT, false);
    CHECK(r.c.quant && r.c.page == PG_CHAN);           // SHIFT + RECORD ARM: QUANT only
}

static void testDoubleClick() {
    static const int want[kModes][2] = {{PG_FX, PG_LFO}, {PG_SEND, PG_CHAN}, {PG_FILT, PG_EQ}, {PG_LOOP, PG_LOOP}};
    auto twice = [](Rig& r, int m) { r.tapMode(m); r.wait(0.1f); r.tapMode(m); r.wait(0.6f); };
    for (int m = 0; m < kModes; m++) {
        Rig r;
        r.c.page = m == MD_FX ? PG_EQ : PG_LFO;
        const int from = r.c.page;
        r.tapMode(m); r.wait(0.6f); r.tapMode(m); r.wait(0.6f);
        CHECK(r.c.page == from && r.c.mode == m);      // two slow clicks: the mode only
        twice(r, m); CHECK(r.c.page == want[m][0] && r.c.mode == m);
        twice(r, m); CHECK(r.c.page == want[m][1] && r.c.mode == m);
        twice(r, m); CHECK(r.c.page == want[m][0]);
        r.c.page = from;                               // three clicks: as two
        for (int k = 0; k < 3; k++) { r.tapMode(m); r.wait(0.1f); }
        CHECK(r.c.page == want[m][0]);
    }
    Rig r;
    r.c.page = PG_LFO;
    r.tapMode(MD_FX); r.wait(0.05f); r.tapMode(MD_MUTE); r.wait(0.6f);
    CHECK(r.c.page == PG_LFO && r.c.mode == MD_MUTE);  // two different buttons
    r.mode(MD_FX, true); r.top(0, true); r.top(0, false); r.mode(MD_FX, false); r.wait(0.05f); r.tapMode(MD_FX);
    CHECK(r.c.page == PG_LFO && r.c.mode == MD_FX);    // a temporary mode is not a click
    r.arrow(xl::AR_LEFT, true); r.tapMode(MD_FX); r.wait(0.05f); r.tapMode(MD_FX); r.arrow(xl::AR_LEFT, false);
    CHECK(r.c.page == PG_LFO && !r.c.latch);           // SHIFT: LATCH, twice
}

static void testLeds() {
    Rig r;
    CHECK(r.templates == 1);
    for (int i = 0; i < xl::kLeds; i++) CHECK(r.shown[i] == r.c.leds.want[i]);
    CHECK(r.maxLen <= 41);
    // idle: only the background refresh (one message per second)
    r.messages = 0;
    r.wait(3.05f);
    CHECK(r.messages >= 3 && r.messages <= 4);
    // a controller plugged in again is lit within about three seconds
    std::memset(r.shown, 0xFF, sizeof(r.shown));
    r.wait(3.2f);
    for (int i = 0; i < xl::kLeds; i++) CHECK(r.shown[i] == r.c.leds.want[i]);
    // knob changing all the time: bounded traffic
    r.messages = 0;
    for (int i = 0; i < 1000; i++) { r.knob(i % 24, i % 128); r.wait(0.001f); }
    CHECK(r.messages <= 260);
}

static void testSysex() {
    Rig r;
    r.templates = 0;
    const uint8_t user1[9] = {0xF0, 0, 0x20, 0x29, 2, 0x11, 0x77, 0, 0xF7};
    r.c.midiIn(user1, 9);                              // Rack: one message
    r.wait(0.1f);
    CHECK(r.c.lastTemplate == 0 && r.templates == 1);
    const uint8_t back[9] = {0xF0, 0, 0x20, 0x29, 2, 0x11, 0x77, 8, 0xF7};
    for (int i = 0; i < 9; i += 3) r.c.midiIn(back + i, 3);   // MetaModule: packets
    r.wait(0.1f);
    CHECK(r.c.lastTemplate == 8 && r.templates == 1);  // no ping-pong
    // interrupted SysEx: ignored, the next message is read
    r.c.midiIn(back, 3);
    r.tapTop(0);
    CHECK(r.c.mute[0]);
    r.c.midiIn(back + 3, 3); r.c.midiIn(back + 6, 3);
    CHECK(r.c.unknown == 0);
    r.in(0x90, 9, 127);
    CHECK(r.c.unknown == 1 && !r.c.mon[0].known && r.c.mon[0].b[1] == 9);
}

static void testText(bool verbose) {
    char b[16];
    for (int g = 0; g < kGroups; g++)
        for (int c = 0; c < kCh; c++) {
            CHECK(std::strlen(paramName(g, c)) <= 5);
            for (int i = 0; i <= 1270; i++) {
                b[0] = 0;
                formatValue(g, c, i / 1270.f, b, sizeof(b));
                CHECK(std::strlen(b) <= 5);
                if (std::strlen(b) > 4 && verbose) std::printf("long: %s %d %s\n", paramName(g, c), c, b);
            }
            if (verbose) {
                std::printf("%-5s%d %-5s", groupName(g), c + 1, paramName(g, c));
                for (int i = 0; i <= 8; i++) { formatValue(g, c, i / 8.f, b, sizeof(b)); std::printf(" %5s", b); }
                formatValue(g, c, defaultValue(g, c), b, sizeof(b));
                std::printf("   default %s\n", b);
            }
        }
    formatValue(G_VOL, 0, defaultValue(G_VOL, 0), b, sizeof(b)); CHECK(!std::strcmp(b, "0"));
    formatValue(G_SPEED, 0, defaultValue(G_SPEED, 0), b, sizeof(b)); CHECK(!std::strcmp(b, "1.00"));
    CHECK(mixIn(0.5f) == 1.f && mixLoop(0.5f) == 1.f && mixIn(1.f) == 0.f && mixLoop(0.f) == 0.f);
    CHECK(std::fabs(eqDb(0.f) + 24.f) < 1e-3f && std::fabs(eqDb(1.f) - 9.f) < 1e-3f);
}

int main(int argc, char** argv) {
    const bool verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    testDecode(); testKnobs(); testPages(); testModes(); testLoops(); testClear(); testTransport(); testSends(); testModulation(); testPresets(); testPagePresets(); testFxTracks(); testLfoAmount(); testRecordArm(); testDoubleClick(); testLeds(); testSysex(); testText(verbose);
    std::printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
