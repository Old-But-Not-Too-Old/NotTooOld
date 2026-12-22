// GridTrig engine: 8-track x 64-step trigger sequencer driven by an 8x8 MIDI grid controller
// with bicolour LEDs (Launchpad Mini MK1 protocol). No Rack dependency (tests/GridTrig_test.cpp).
// Spec: docs/Specs/GridTrig_Specs.md
//
//   Engine      sequencer state (two patterns per track, Fill, swing, ratchets), clock / reset,
//               gate timing
//   Controller  raw MIDI in -> actions (pads, A-H, 1-8: short press = mode, one at a time;
//               held = modifier) and LED colours
//   LedSender   sends only the LEDs that differ, rate limited, with a slow background refresh
#pragma once
#include <cstdint>

namespace gridtrig {

constexpr int kTracks = 8;
constexpr int kSteps  = 64;

constexpr float kGateMin     = 0.1f;
constexpr float kGateMax     = 1.0f;
constexpr float kGateDefault = 0.5f;
constexpr float kDensity     = 0.3f;     // random steps
constexpr float kDefaultPeriod = 0.125f; // until two clocks have been seen
constexpr float kMaxPeriod   = 2.f;
constexpr float kRetrigGap   = 0.001f;
constexpr int   kDefaultLast = kSteps - 1;
constexpr int   kRatchetMax  = 4;
constexpr float kTapTime     = 0.4f;     // short press of a top button (s)
constexpr float kBlinkPeriod = 0.25f;    // 4 Hz
constexpr float kEditDelay   = 0.3f;     // pad held this long: 1-8 and A-H show the step settings
constexpr int   kProbMax     = 5;        // probability 1..5 = 20..100 %
constexpr int   kGateLevels  = 5;        // gate view: 20, 40, 60, 80, 100 %

// Track speed: p steps every q clocks, spread evenly. Grid pads 1..12 while 4 is held.
struct Rate { uint8_t p, q; };
constexpr int kRates = 12;
constexpr Rate kRate[kRates] = {
    {1, 8}, {1, 4}, {1, 3}, {1, 2}, {1, 1}, {2, 1}, {3, 1}, {4, 1},   // row 1: /8 .. x4
    {2, 3}, {3, 4}, {3, 2}, {4, 3}                                    // row 2: ratios
};
constexpr int kRateDefault = 4;   // x1

// Track swing: every second step is delayed by (2 * swing - 1) step intervals. Row 4 / 5 of
// the speed menu.
constexpr int kSwings = 8;
constexpr float kSwing[kSwings] = {0.50f, 0.54f, 0.57f, 0.60f, 0.63f, 0.66f, 0.70f, 0.75f};

// Step state: two bits, "plays outside Fill" and "plays in Fill"
constexpr uint8_t ST_NORMAL = 1, ST_FILL = 2;
constexpr uint8_t ST_OFF = 0, ST_NO_FILL = ST_NORMAL, ST_FILL_ONLY = ST_FILL, ST_STEP = ST_NORMAL | ST_FILL;

// --------------------------------------------------------------------------- colours
// velocity = 16 * green + red + 12 (copy + clear flags), green / red in 0..3
constexpr uint8_t colour(int green, int red) { return (uint8_t)(16 * green + red + 12); }
constexpr uint8_t OFF       = colour(0, 0);   // 12
constexpr uint8_t RED_LOW   = colour(0, 1);   // 13
constexpr uint8_t RED       = colour(0, 3);   // 15
constexpr uint8_t GREEN_LOW = colour(1, 0);   // 28
constexpr uint8_t GREEN     = colour(3, 0);   // 60
constexpr uint8_t AMBER_LOW = colour(1, 1);   // 29
constexpr uint8_t AMBER     = colour(3, 3);   // 63

// --------------------------------------------------------------------------- random
struct Rng {
    uint32_t s = 0x9E3779B9u;
    void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uniform() { return (next() >> 8) * (1.f / 16777216.f); }   // [0, 1)
};

// --------------------------------------------------------------------------- sequencer
struct Pattern {
    uint8_t state[kSteps];       // ST_OFF, ST_STEP, ST_FILL_ONLY, ST_NO_FILL
    float   gate[kSteps];
    uint8_t cond[kSteps];        // plays one loop in cond (1 = every loop, 2..4)
    uint8_t ratchet[kSteps];     // 1..4 triggers in the step
    uint8_t prob[kSteps];        // 1..5: plays with a probability of 20..100 %
    int first = 0, last = kDefaultLast;

    Pattern() { clear(); }
    void clear() {
        for (int i = 0; i < kSteps; i++) {
            state[i] = ST_OFF; gate[i] = kGateDefault; cond[i] = 1; ratchet[i] = 1; prob[i] = kProbMax;
        }
        first = 0; last = kDefaultLast;
    }
    bool active(int s) const { return (state[s] & ST_NORMAL) != 0; }   // plays outside Fill
    bool plays(int s) const { return state[s] != ST_OFF; }              // outside Fill or in Fill
    bool chance(int s) const { return cond[s] > 1 || prob[s] < kProbMax; } // condition or probability
};

struct Track {
    Pattern pat[2];              // A, B
    int   cur = 0;               // pattern playing
    int   target = 0;            // pattern wanted: changes at the end of the loop
    bool  mute = false, solo = false;
    int   rate = kRateDefault;   // index in kRate
    int   swing = 0;             // index in kSwing
    bool  fillHeld = false;      // temporary Fill (2 held + track), set by the controller
    bool  fillKey = false;       // mode Fill: track button held, set by the controller

    int   pos = -1;              // -1: armed, next step plays `first`
    float gateLeft = 0.f;        // remaining high time (s)
    float gapLeft = 0.f;         // forced low time before a retrigger (s)
    int   pending = 0;           // steps still to play in the current group of q clocks
    float timer = 0.f;           // time until the next pending step (s)
    float interval = 0.f;        // time between two steps of the group (s)
    int   loop = 0;              // loops since reset or pattern change (for the step conditions)
    long  count = 0;             // steps since reset (swing parity)
    bool  odd = false;           // the step being played is a swung (odd) one
    bool  delayed = false;       // a swung step is waiting
    float delayLeft = 0.f;
    int   subLeft = 0;           // ratchet: triggers still to come in the step
    float subTimer = 0.f, subInterval = 0.f, subLen = 0.f;

    Pattern& p() { return pat[cur]; }
    const Pattern& p() const { return pat[cur]; }
    // 1 + track: everything back to default, both patterns; the playing position is kept
    void init() {
        pat[0].clear(); pat[1].clear();
        cur = target = 0;
        mute = solo = false;
        rate = kRateDefault;
        swing = 0;
    }
    bool gateHigh() const { return gateLeft > 0.f && gapLeft <= 0.f; }
};

struct Engine {
    Track track[kTracks];
    float period = kDefaultPeriod;
    float sinceClock = -1.f;     // < 0: no clock seen yet
    long  clockIndex = -1;       // clocks since reset, -1: next clock is the first
    bool  fillAll = false;       // continuous Fill (1 + 2)
    Rng rng;

    bool anySolo() const {
        for (int t = 0; t < kTracks; t++) if (track[t].solo) return true;
        return false;
    }
    bool audible(int t) const {
        if (track[t].mute) return false;
        return !anySolo() || track[t].solo;
    }
    bool inFill(int t) const { return fillAll || track[t].fillHeld || track[t].fillKey; }
    bool anyFill() const {
        for (int t = 0; t < kTracks; t++) if (inFill(t)) return true;
        return false;
    }
    static float swingDelay(int sw) { return 2.f * kSwing[sw] - 1.f; }

    void reset() {
        clockIndex = -1;
        for (int t = 0; t < kTracks; t++) {
            Track& tr = track[t];
            tr.pos = -1; tr.pending = 0; tr.count = 0;
            tr.delayed = false; tr.subLeft = 0;
            tr.cur = tr.target;               // a pending pattern change applies now
        }
    }

    // master clock: each track starts a group of p steps every q clocks
    void clock() {
        if (sinceClock > 0.f)
            period = sinceClock < kMaxPeriod ? sinceClock : kMaxPeriod;
        sinceClock = 0.f;
        clockIndex++;
        for (int t = 0; t < kTracks; t++) {
            Track& tr = track[t];
            const Rate r = kRate[tr.rate];
            if (clockIndex % r.q != 0)
                continue;
            if (tr.pending > 0)          // late (tempo slowed down): play the missing step now
                due(t);
            tr.pending = r.p;
            tr.interval = period * r.q / r.p;
            tr.timer = 0.f;
        }
    }

    // the time of a step has come: odd steps wait for the swing delay
    void due(int t) {
        Track& tr = track[t];
        if (tr.delayed) { tr.delayed = false; play(t); }   // swung step still waiting: now
        tr.odd = (tr.count & 1) != 0;
        tr.count++;
        const float d = swingDelay(tr.swing);
        if (tr.odd && d > 0.f) { tr.delayed = true; tr.delayLeft = d * tr.interval; }
        else play(t);
    }

    // next position; a pattern change happens at the end of the loop
    void advance(int t) {
        Track& tr = track[t];
        if (tr.pos < 0) {                       // first step after reset
            tr.cur = tr.target;
            tr.pos = tr.p().first;
            tr.loop = 0;
        } else if (tr.pos < tr.p().first || tr.pos >= tr.p().last) {
            if (tr.cur != tr.target) { tr.cur = tr.target; tr.loop = 0; }
            else tr.loop++;
            tr.pos = tr.p().first;
        } else {
            tr.pos++;
        }
    }

    static void trigger(Track& tr, float len) {
        if (tr.gateLeft > 0.f) {         // still high: short gap, then high again
            tr.gapLeft = kRetrigGap;
            tr.gateLeft = len + kRetrigGap;
        } else {
            tr.gapLeft = 0.f;
            tr.gateLeft = len;
        }
    }

    // next step of track t, with its gate (and ratchet triggers)
    void play(int t) {
        advance(t);
        Track& tr = track[t];
        tr.subLeft = 0;
        const Pattern& p = tr.p();
        const int s = tr.pos;
        const uint8_t bit = inFill(t) ? ST_FILL : ST_NORMAL;
        if (!(p.state[s] & bit) || !audible(t) || tr.loop % p.cond[s] != 0)
            return;
        if (p.prob[s] < kProbMax && rng.uniform() >= p.prob[s] * (1.f / kProbMax))
            return;
        const float d = swingDelay(tr.swing);
        const float dur = tr.interval * (tr.odd ? 1.f - d : 1.f + d);   // actual step length
        const int n = p.ratchet[s];
        const float sub = dur / n;
        const float len = p.gate[s] * sub;
        trigger(tr, len);
        if (n > 1) { tr.subLeft = n - 1; tr.subInterval = sub; tr.subTimer = sub; tr.subLen = len; }
    }

    // plays the steps that are due, then advances timers by dt seconds
    void process(float dt) {
        if (sinceClock >= 0.f && sinceClock < 1e6f) sinceClock += dt;
        for (int t = 0; t < kTracks; t++) {
            Track& tr = track[t];
            while (tr.pending > 0 && tr.timer <= 0.f) {
                due(t);
                tr.pending--;
                tr.timer += tr.interval;
            }
            if (tr.pending > 0) tr.timer -= dt;
            if (tr.delayed) {
                if (tr.delayLeft <= 0.f) { tr.delayed = false; play(t); }
                else tr.delayLeft -= dt;
            }
            if (tr.subLeft > 0) {
                if (tr.subTimer <= 0.f) { trigger(tr, tr.subLen); tr.subLeft--; tr.subTimer += tr.subInterval; }
                if (tr.subLeft > 0) tr.subTimer -= dt;
            }
            if (tr.gapLeft > 0.f) tr.gapLeft -= dt;
            if (tr.gateLeft > 0.f) tr.gateLeft -= dt;
        }
    }
    bool gate(int t) const { return track[t].gateHigh(); }

    // ------------------------------------------------------------ edits (playing pattern)
    Pattern& pat(int t) { return track[t].p(); }
    // view PAS: active -> off, otherwise -> step (a Fill-only step becomes a step)
    void tapStep(int t, int s) { Pattern& p = pat(t); p.state[s] = p.active(s) ? ST_OFF : ST_STEP; }
    // view FILL: toggles the "plays in Fill" bit (off <-> Fill only, step <-> no Fill)
    void tapFill(int t, int s) { pat(t).state[s] ^= ST_FILL; }
    // view RATCHET: x1 -> x2 -> x3 -> x4 -> x1, on a step that plays
    void cycleRatchet(int t, int s) {
        Pattern& p = pat(t);
        if (p.plays(s)) p.ratchet[s] = (uint8_t)(p.ratchet[s] % kRatchetMax + 1);
    }
    // writes `on` into the layer of the view: main layer (fill = false) or Fill layer
    void writeLayer(Pattern& p, int s, bool on, bool fill) {
        if (!fill) {
            if (on) p.state[s] = ST_STEP;
            else if (p.active(s)) p.state[s] = ST_OFF;      // Fill-only steps kept
        } else if (!p.active(s)) {
            p.state[s] = on ? ST_FILL_ONLY : ST_OFF;         // active steps kept
        }
    }
    // new first step; the last step follows if it would be before it
    void setFirst(int t, int s) {
        Pattern& p = pat(t);
        p.first = s;
        if (p.last < s) p.last = s;
    }
    // range from two steps, in any order
    void setRange(int t, int a, int b) {
        Pattern& p = pat(t);
        p.first = a < b ? a : b;
        p.last = a < b ? b : a;
    }
    // k trigs spread as evenly as possible over the range, the first one on the first step
    // (Euclidean rhythm, no rotation); steps outside the range, gates, conditions kept
    void euclid(int t, int k, bool fill = false) {
        Pattern& p = pat(t);
        const int n = p.last - p.first + 1;
        if (k > n) k = n;
        for (int i = 0; i < n; i++) writeLayer(p, p.first + i, (i * k) % n < k, fill);
    }
    // probability and condition are exclusive: a probability makes the step play every loop
    void setProb(int t, int s, int pr) { pat(t).prob[s] = (uint8_t)pr; pat(t).cond[s] = 1; }
    // condition c (2..4): one loop in c (always, if it plays); the same condition again: every loop
    void toggleCond(int t, int s, int c) {
        pat(t).cond[s] = pat(t).cond[s] == c ? 1 : (uint8_t)c;
        pat(t).prob[s] = kProbMax;
    }
    // gate view: nearest 20 % level of a step, 0..4
    static int gateLevel(float g) {
        const int l = (int)(g * kGateLevels + 0.5f) - 1;
        return l < 0 ? 0 : l >= kGateLevels ? kGateLevels - 1 : l;
    }
    // gate view: 20 -> 40 -> 60 -> 80 -> 100 -> 20 %, on a step that plays
    void cycleGate(int t, int s) {
        Pattern& p = pat(t);
        if (p.plays(s)) p.gate[s] = (float)((gateLevel(p.gate[s]) + 1) % kGateLevels + 1) / kGateLevels;
    }
    // solo and mute are exclusive
    void toggleSolo(int t) { Track& tr = track[t]; tr.solo = !tr.solo; if (tr.solo) tr.mute = false; }
    void toggleMute(int t) { Track& tr = track[t]; tr.mute = !tr.mute; if (tr.mute) tr.solo = false; }
    void setRate(int t, int r) {
        if (r >= 0 && r < kRates) track[t].rate = r;   // applies from the next group
    }
    void setSwing(int t, int sw) { if (sw >= 0 && sw < kSwings) track[t].swing = sw; }
    void setSwingAll(int sw) { for (int t = 0; t < kTracks; t++) setSwing(t, sw); }
    // rotates the steps of the range (with all their settings): dir -1 left, +1 right
    void rotate(int t, int dir) {
        Pattern& p = pat(t);
        const int a = p.first, b = p.last;
        if (a == b) return;
        const int from = dir < 0 ? a : b, to = dir < 0 ? b : a;
        const uint8_t st = p.state[from], c = p.cond[from], r = p.ratchet[from], pr = p.prob[from];
        const float g = p.gate[from];
        for (int i = from; i != to; i -= dir) {
            p.state[i] = p.state[i - dir]; p.gate[i] = p.gate[i - dir];
            p.cond[i] = p.cond[i - dir]; p.ratchet[i] = p.ratchet[i - dir]; p.prob[i] = p.prob[i - dir];
        }
        p.state[to] = st; p.gate[to] = g; p.cond[to] = c; p.ratchet[to] = r; p.prob[to] = pr;
    }
    void randomSteps(int t, bool fill = false) {
        Pattern& p = pat(t);
        for (int i = 0; i < kSteps; i++) writeLayer(p, i, rng.uniform() < kDensity, fill);
    }
    void randomGates(int t) {
        for (int i = 0; i < kSteps; i++)
            pat(t).gate[i] = kGateMin + (kGateMax - kGateMin) * rng.uniform();
    }
    void fixedGates(int t) {
        for (int i = 0; i < kSteps; i++) pat(t).gate[i] = kGateDefault;
    }
    void initTrack(int t) { track[t].init(); }

    // ------------------------------------------------------------ patterns
    // pattern wanted; immediate if the track is armed (after reset or before the first clock)
    void setTarget(int t, int k) {
        track[t].target = k;
        if (track[t].pos < 0) track[t].cur = k;
    }
    void toggleTarget(int t) { setTarget(t, 1 - track[t].target); }
    void copyToOther(int t) { Track& tr = track[t]; tr.pat[1 - tr.cur] = tr.pat[tr.cur]; }
    void clearOther(int t) { Track& tr = track[t]; tr.pat[1 - tr.cur].clear(); }
};

// --------------------------------------------------------------------------- LEDs
// LED index: 0..63 grid (step order), 64..71 A-H, 72..79 top buttons 1-8
constexpr int kLedGrid = 0, kLedTrack = 64, kLedTop = 72, kLeds = 80;

struct MidiOut { uint8_t b[3]; };

inline MidiOut ledMessage(int led, uint8_t vel) {
    MidiOut m;
    if (led < kLedTrack) {
        m.b[0] = 0x90; m.b[1] = (uint8_t)(16 * (led / 8) + led % 8);
    } else if (led < kLedTop) {
        m.b[0] = 0x90; m.b[1] = (uint8_t)(16 * (led - kLedTrack) + 8);
    } else {
        m.b[0] = 0xB0; m.b[1] = (uint8_t)(104 + led - kLedTop);
    }
    m.b[2] = vel;
    return m;
}

inline MidiOut resetMessage() { MidiOut m; m.b[0] = 0xB0; m.b[1] = 0; m.b[2] = 0; return m; }

// --------------------------------------------------------------------------- controller
// Top buttons, 0-based: 0 = "1" (mode steps; range; init track), 1 = "2" (mode Fill; Euclidean,
// rotation, temporary Fill), 2 = "3" (mode pattern; pattern menu), 3 = "4" (mode / menu speed
// and swing), 4 = "5" (mode ratchet; random gates), 5 = "6" (mode gate; random steps),
// 6 = "7" (mode solo), 7 = "8" (mode mute)
enum Top { TOP_RANGE = 0, TOP_FILL = 1, TOP_PATTERN = 2, TOP_RATE = 3,
           TOP_GATES = 4, TOP_RANDOM = 5, TOP_SOLO = 6, TOP_MUTE = 7 };
// One mode at a time, chosen by a short press on 1-8 (mode i+1 = button i+1)
enum Mode { MODE_STEPS, MODE_FILL, MODE_PATTERN, MODE_RATE, MODE_RATCHET, MODE_GATE, MODE_SOLO, MODE_MUTE };
// what the pads show and edit
enum View { VIEW_STEPS, VIEW_FILL, VIEW_RATCHET, VIEW_GATE };

// menus (pad index, 0-based)
constexpr int kPadAllA = 0, kPadAllB = 1, kPadCopy = 56, kPadCopyAll = 57, kPadClearOther = 63;
constexpr int kPadSwing = 24, kPadSwingAll = 32;

inline uint8_t ratchetColour(int r) {
    return r <= 1 ? GREEN_LOW : r == 2 ? GREEN : r == 3 ? AMBER : RED;
}
inline uint8_t gateColour(float g) {
    static const uint8_t c[kGateLevels] = {GREEN_LOW, GREEN, AMBER_LOW, AMBER, RED};
    return c[Engine::gateLevel(g)];
}

struct Controller {
    Engine* eng = nullptr;
    int  selected = 0;
    int  mode = MODE_STEPS;
    double now = 0.0;            // seconds, advanced by tick()
    float blinkPhase = 0.f;
    bool topHeld[8] = {};
    bool topUsed[8] = {};        // something else was pressed during the hold: not a short press
    double topTime[8] = {};
    bool trackHeld[kTracks] = {};
    bool trackFill[kTracks] = {};   // mode Fill: track pressed (Fill while held, short press selects)
    double trackTime[kTracks] = {};
    bool marked[kTracks] = {};   // 3 / 7 / 8 held + A-H: applied when the button is released
    int  markOwner = -1;         // button whose marks they are
    bool group[kTracks] = {};    // modes pattern / solo / mute: tracks pressed together
    int  rangePresses = 0;       // pads pressed during the current hold of 1
    int  rangeAnchor = 0;        // first of them
    bool padHeld[kSteps] = {};
    bool padUsed[kSteps] = {};   // a button was pressed while the pad was held: no toggle
    double padTime[kSteps] = {};
    int  heldPad = -1;           // pad held for a step edit (pad held + button), -1: none

    void tick(float dt) {
        now += dt;
        blinkPhase += dt;
        if (blinkPhase >= kBlinkPeriod) blinkPhase -= kBlinkPeriod;
    }
    bool blinkOn() const { return blinkPhase < 0.5f * kBlinkPeriod; }

    int view() const {
        return mode == MODE_FILL ? VIEW_FILL : mode == MODE_RATCHET ? VIEW_RATCHET
             : mode == MODE_GATE ? VIEW_GATE : VIEW_STEPS;
    }
    // modes where A-H select a track on press
    bool selectMode() const {
        return mode == MODE_STEPS || mode == MODE_RATE || mode == MODE_RATCHET || mode == MODE_GATE;
    }

    void clearTransient() {
        markOwner = -1;
        for (int t = 0; t < kTracks; t++) {
            marked[t] = group[t] = trackFill[t] = false;
            eng->track[t].fillHeld = eng->track[t].fillKey = false;
        }
    }
    // back to mode steps, no Fill, nothing held
    void resetModes() {
        mode = MODE_STEPS;
        eng->fillAll = false;
        clearTransient();
    }

    bool anyHeld() const {
        for (int t = 0; t < kTracks; t++) if (trackHeld[t]) return true;
        for (int s = 0; s < kSteps; s++) if (padHeld[s]) return true;
        return false;
    }
    // any press: the top buttons held are no longer short presses
    void pressed() { for (int i = 0; i < 8; i++) if (topHeld[i]) topUsed[i] = true; }

    // a pad press or release in the current view, on track t
    void tapPad(int t, int s) {
        switch (view()) {
            case VIEW_FILL:    eng->tapFill(t, s); break;
            case VIEW_RATCHET: eng->cycleRatchet(t, s); break;
            case VIEW_GATE:    eng->cycleGate(t, s); break;
            default:           eng->tapStep(t, s); break;
        }
    }

    void patternMenu(int s) {
        if (s == kPadAllA || s == kPadAllB)
            for (int t = 0; t < kTracks; t++) eng->setTarget(t, s == kPadAllA ? 0 : 1);
        else if (s == kPadCopy) eng->copyToOther(selected);
        else if (s == kPadCopyAll) for (int t = 0; t < kTracks; t++) eng->copyToOther(t);
        else if (s == kPadClearOther) eng->clearOther(selected);
    }
    void rateMenu(int s) {
        if (s < kRates) eng->setRate(selected, s);
        else if (s >= kPadSwing && s < kPadSwing + kSwings) eng->setSwing(selected, s - kPadSwing);
        else if (s >= kPadSwingAll && s < kPadSwingAll + kSwings) eng->setSwingAll(s - kPadSwingAll);
    }

    // Pads: with a modifier (1, 2, 3, 4) held, or in mode speed, act on press. Otherwise the step
    // changes on release, unless a button was pressed while the pad was held (pad held + button).
    void padPress(int s) {
        pressed();
        padHeld[s] = true;
        padUsed[s] = true;
        padTime[s] = now;
        if (topHeld[TOP_RANGE]) {           // 1st pad: first step; next pads: last step
            if (rangePresses++ == 0) { rangeAnchor = s; eng->setFirst(selected, s); }
            else eng->setRange(selected, rangeAnchor, s);
        }
        else if (topHeld[TOP_FILL])    eng->euclid(selected, s + 1, view() == VIEW_FILL);
        else if (topHeld[TOP_PATTERN]) patternMenu(s);
        else if (topHeld[TOP_RATE] || mode == MODE_RATE) rateMenu(s);
        else { padUsed[s] = false; heldPad = s; }
    }
    void padRelease(int s) {
        if (padHeld[s] && !padUsed[s]) tapPad(selected, s);
        padHeld[s] = false;
        if (heldPad == s) {                 // another pad still held for an edit?
            heldPad = -1;
            for (int i = 0; i < kSteps; i++) if (padHeld[i] && !padUsed[i]) heldPad = i;
        }
    }
    // a button pressed while a pad is held edits that step
    bool padEdit() {
        if (heldPad < 0) return false;
        padUsed[heldPad] = true;
        return true;
    }
    // pad held long enough (or already used for an edit): 1-8 and A-H show the step settings
    bool editShown() const {
        return heldPad >= 0 && (padUsed[heldPad] || now - padTime[heldPad] >= kEditDelay);
    }

    void mark(int owner, int t) {
        if (markOwner != owner) {
            for (int i = 0; i < kTracks; i++) marked[i] = false;
            markOwner = owner;
        }
        marked[t] = !marked[t];
    }
    // pattern change, solo or mute toggle of track t
    void apply(int what, int t) {
        if (what == TOP_PATTERN) eng->toggleTarget(t);
        else if (what == TOP_SOLO) eng->toggleSolo(t);
        else if (what == TOP_MUTE) eng->toggleMute(t);
    }
    static int modeTop(int m) {
        return m == MODE_PATTERN ? TOP_PATTERN : m == MODE_SOLO ? TOP_SOLO : m == MODE_MUTE ? TOP_MUTE : -1;
    }

    void trackPress(int t) {
        pressed();
        trackHeld[t] = true;
        const int s = heldPad;
        if (padEdit())                     tapPad(t, s);            // pad held + A-H: stack on track t
        else if (topHeld[TOP_RANGE])       eng->initTrack(t);
        else if (topHeld[TOP_FILL])        eng->track[t].fillHeld = true;
        else if (topHeld[TOP_PATTERN])     mark(TOP_PATTERN, t);
        else if (topHeld[TOP_RATE])        selected = t;            // track whose speed is shown
        else if (topHeld[TOP_GATES])       eng->randomGates(t);
        else if (topHeld[TOP_RANDOM])      eng->randomSteps(t, view() == VIEW_FILL);
        else if (topHeld[TOP_SOLO])        mark(TOP_SOLO, t);
        else if (topHeld[TOP_MUTE])        mark(TOP_MUTE, t);
        else if (mode == MODE_FILL) {      // Fill at once while held; a short press selects
            trackFill[t] = true;
            trackTime[t] = now;
            eng->track[t].fillKey = true;
        }
        else if (selectMode())             selected = t;
        else {                             // modes pattern / solo / mute
            group[t] = true;
            if (mode == MODE_PATTERN) selected = t;   // the grid shows that track
        }
    }
    // modes pattern / solo / mute: the group applies when its last track is released
    void trackRelease(int t) {
        trackHeld[t] = false;
        if (trackFill[t]) {
            trackFill[t] = false;
            eng->track[t].fillKey = false;
            if (now - trackTime[t] < kTapTime) selected = t;
        }
        if (!group[t]) return;
        for (int i = 0; i < kTracks; i++) if (group[i] && trackHeld[i]) return;
        const int what = modeTop(mode);
        for (int i = 0; i < kTracks; i++)
            if (group[i]) { group[i] = false; if (what >= 0) apply(what, i); }
    }

    void topPress(int i) {
        const int s = heldPad;
        if (padEdit()) {                     // pad held + 1-5: probability; + 6-8: condition
            if (i <= 4) eng->setProb(selected, s, i + 1);
            else        eng->toggleCond(selected, s, i - 3);
            return;                          // not a modifier
        }
        const bool busy = anyHeld();         // a track or pad held: not a short press
        pressed();
        if (topHeld[TOP_FILL] && (i == TOP_RANGE || i == TOP_PATTERN)) {   // 2 held + 1 / 3: rotate
            eng->rotate(selected, i == TOP_RANGE ? -1 : 1);
            return;                          // not a modifier
        }
        if (topHeld[TOP_RANGE] && i == TOP_FILL) {                           // 1 held + 2: Fill on / off
            eng->fillAll = !eng->fillAll;
            return;                          // not a modifier
        }
        topHeld[i] = true;
        topUsed[i] = busy;
        topTime[i] = now;
        if (i == TOP_RANGE) rangePresses = 0;
        if (!selectMode()) return;           // track held + 4 / 5: only where A-H select
        for (int t = 0; t < kTracks; t++) {
            if (!trackHeld[t]) continue;
            if (i == TOP_GATES) eng->fixedGates(t);                // track held + 5: fixed gates
            if (i == TOP_RATE)  eng->setRate(t, kRateDefault);     // track held + 4: x1
        }
    }
    void topRelease(int i) {
        if (!topHeld[i]) return;             // used for a step edit, a rotation or the Fill
        topHeld[i] = false;
        if (i == TOP_FILL)
            for (int t = 0; t < kTracks; t++) eng->track[t].fillHeld = false;
        if (markOwner == i) {
            for (int t = 0; t < kTracks; t++)
                if (marked[t]) { marked[t] = false; apply(i, t); }
            markOwner = -1;
        }
        if (!topUsed[i] && now - topTime[i] < kTapTime) shortPress(i);
    }
    // short press on button i: mode i; on the current mode: back to mode steps
    void shortPress(int i) {
        mode = mode == i ? MODE_STEPS : i;
        for (int t = 0; t < kTracks; t++) {
            group[t] = false;
            if (trackFill[t]) { trackFill[t] = false; eng->track[t].fillKey = false; }
        }
    }

    // raw MIDI from the controller; returns true if the message was recognised
    bool midiIn(uint8_t status, uint8_t d1, uint8_t d2) {
        const uint8_t cmd = status & 0xF0;
        if (cmd == 0x90 || cmd == 0x80) {
            const bool press = cmd == 0x90 && d2 > 0;
            const int row = d1 >> 4, col = d1 & 15;
            if (row > 7) return false;
            if (col < 8) {
                if (press) padPress(8 * row + col); else padRelease(8 * row + col);
                return true;
            }
            if (col == 8) {
                if (press) trackPress(row); else trackRelease(row);
                return true;
            }
            return false;
        }
        if (cmd == 0xB0 && d1 >= 104 && d1 <= 111) {
            if (d2 > 0) topPress(d1 - 104); else topRelease(d1 - 104);
            return true;
        }
        return false;
    }

    // ------------------------------------------------------------ LED colours
    bool patternMenuShown() const { return topHeld[TOP_PATTERN] && !topHeld[TOP_RANGE] && !topHeld[TOP_FILL]; }
    bool rateMenuShown() const {
        return (topHeld[TOP_RATE] || mode == MODE_RATE)
            && !topHeld[TOP_RANGE] && !topHeld[TOP_FILL] && !topHeld[TOP_PATTERN];
    }
    // mode shown on A-H: 3, 7, 8 held show theirs
    int shownMode() const {
        if (topHeld[TOP_PATTERN]) return MODE_PATTERN;
        if (topHeld[TOP_SOLO]) return MODE_SOLO;
        if (topHeld[TOP_MUTE]) return MODE_MUTE;
        return mode;
    }
    bool anyPending() const {
        for (int t = 0; t < kTracks; t++) if (eng->track[t].target != eng->track[t].cur) return true;
        return false;
    }

    uint8_t gridLed(int i) const {
        const Track& tr = eng->track[selected];
        const Pattern& p = tr.p();
        if (patternMenuShown()) {
            bool allA = true, allB = true;
            for (int t = 0; t < kTracks; t++) {
                allA &= eng->track[t].target == 0;
                allB &= eng->track[t].target == 1;
            }
            if (i == kPadAllA) return allA ? GREEN : GREEN_LOW;
            if (i == kPadAllB) return allB ? AMBER : AMBER_LOW;
            if (i == kPadCopy || i == kPadCopyAll) return AMBER_LOW;
            if (i == kPadClearOther) return RED_LOW;
            return OFF;
        }
        if (rateMenuShown()) {
            if (i < kRates) return i == tr.rate ? RED : AMBER;
            if (i >= kPadSwing && i < kPadSwing + kSwings) return i - kPadSwing == tr.swing ? RED : AMBER_LOW;
            if (i >= kPadSwingAll && i < kPadSwingAll + kSwings) {
                bool same = true;
                for (int t = 0; t < kTracks; t++) same &= eng->track[t].swing == i - kPadSwingAll;
                return same ? RED : AMBER_LOW;
            }
            return OFF;
        }
        if (i < p.first || i > p.last) return OFF;
        switch (view()) {
            case VIEW_FILL:
                if (i == tr.pos) return RED;
                switch (p.state[i]) {
                    case ST_STEP:      return GREEN;
                    case ST_FILL_ONLY: return AMBER;
                    case ST_NO_FILL:   return RED_LOW;
                    default:           return i == p.first || i == p.last ? AMBER_LOW : OFF;
                }
            case VIEW_RATCHET:
                if (i == tr.pos) return AMBER_LOW;
                return p.plays(i) ? ratchetColour(p.ratchet[i]) : OFF;
            case VIEW_GATE:
                if (i == tr.pos) return RED_LOW;
                return p.plays(i) ? gateColour(p.gate[i]) : OFF;
            default: break;
        }
        const bool on = p.active(i);
        if (i == tr.pos) return on ? AMBER : RED;
        if (i == p.first || i == p.last) return on ? RED : AMBER;
        if (!on) return OFF;
        return p.chance(i) ? GREEN_LOW : GREEN;      // condition or probability: dimmer
    }

    uint8_t trackLed(int t) const {
        const Track& x = eng->track[t];
        if (editShown()) {                   // stacking view: this step on every track
            const Pattern& p = x.p();
            switch (view()) {
                case VIEW_FILL:    return (p.state[heldPad] & ST_FILL) ? AMBER : OFF;
                case VIEW_RATCHET: return p.plays(heldPad) ? ratchetColour(p.ratchet[heldPad]) : OFF;
                case VIEW_GATE:    return p.plays(heldPad) ? gateColour(p.gate[heldPad]) : OFF;
                default:           return p.active(heldPad) ? GREEN : OFF;
            }
        }
        const int m = shownMode();
        const int top = modeTop(m);
        const bool picked = (markOwner >= 0 && markOwner == top && marked[t]) || (m == mode && group[t]);
        const bool sel = t == selected;
        switch (m) {
            case MODE_PATTERN: {
                if (picked) return RED;
                const uint8_t cur = x.cur == 0 ? GREEN : AMBER;
                if (x.target != x.cur) return blinkOn() ? (x.target == 0 ? GREEN : AMBER) : cur;
                if (sel && mode == MODE_PATTERN) return blinkOn() ? cur : OFF;   // track shown on the grid
                return cur;
            }
            case MODE_SOLO:
                if (picked) return AMBER;
                return x.solo ? GREEN : x.mute ? RED_LOW : OFF;
            case MODE_MUTE:
                if (picked) return AMBER;
                return x.mute ? RED : x.solo ? GREEN_LOW : OFF;
            default:
                if (m == MODE_FILL && eng->inFill(t)) return blinkOn() ? AMBER : OFF;
                if (x.mute) return sel ? RED : RED_LOW;
                if (x.solo) return sel ? GREEN : GREEN_LOW;
                if (sel) return AMBER;
                return x.gateHigh() ? AMBER_LOW : OFF;
        }
    }

    uint8_t topLed(int b) const {
        if (editShown()) {                   // step edit view: probability (1-5) or condition (6-8)
            const Pattern& p = eng->track[selected].p();
            const int c = p.cond[heldPad];
            if (b <= 4) {
                if (c > 1) return GREEN_LOW;
                return b == p.prob[heldPad] - 1 ? AMBER : GREEN_LOW;
            }
            return c == b - 3 ? RED : GREEN_LOW;
        }
        static const uint8_t colourOf[8] = {GREEN, AMBER, AMBER, AMBER, RED, GREEN, GREEN, RED};
        const bool lit = topHeld[b] || mode == b;
        if (b == TOP_FILL && eng->anyFill()) return blinkOn() ? AMBER : OFF;
        if (b == TOP_PATTERN && !lit && anyPending()) return blinkOn() ? AMBER : OFF;
        return lit ? colourOf[b] : OFF;
    }

    // wanted colour of every LED
    uint8_t led(int i) const {
        if (i < kLedTrack) return gridLed(i);
        if (i < kLedTop) return trackLed(i - kLedTrack);
        return topLed(i - kLedTop);
    }
};

// --------------------------------------------------------------------------- sender
struct LedSender {
    static constexpr float kInterval = 0.002f;   // min time between two messages (s)
    static constexpr float kRefresh  = 0.05f;    // background refresh: one LED every 50 ms
    static constexpr int   kUnknown  = -1;

    int16_t sent[kLeds];
    bool  needReset = true;
    float wait = 0.f, refreshWait = kRefresh;
    int   cursor = 0, refreshCursor = 0;

    LedSender() { resync(); }
    void resync() {
        needReset = true;
        for (int i = 0; i < kLeds; i++) sent[i] = kUnknown;
    }

    // Call every sample (or block) with the elapsed time; returns true and fills `out`
    // when a message must be sent now.
    template <class Ctrl>
    bool next(const Ctrl& c, float dt, MidiOut& out) {
        if (refreshWait > 0.f) refreshWait -= dt;
        if (wait > 0.f) { wait -= dt; return false; }
        if (needReset) {
            needReset = false;
            for (int i = 0; i < kLeds; i++) sent[i] = OFF;   // the reset message turns all off
            out = resetMessage();
            wait = kInterval;
            return true;
        }
        for (int k = 0; k < kLeds; k++) {
            const int i = (cursor + k) % kLeds;
            const uint8_t want = c.led(i);
            if (sent[i] != want) {
                sent[i] = want;
                out = ledMessage(i, want);
                cursor = (i + 1) % kLeds;
                wait = kInterval;
                return true;
            }
        }
        if (refreshWait <= 0.f) {                         // nothing changed: refresh one LED
            refreshWait = kRefresh;
            const int i = refreshCursor;
            refreshCursor = (refreshCursor + 1) % kLeds;
            out = ledMessage(i, (uint8_t)sent[i]);
            wait = kInterval;
            return true;
        }
        wait = kInterval;      // nothing to send: next scan in 2 ms, not on every sample
        return false;
    }
};

}  // namespace gridtrig
