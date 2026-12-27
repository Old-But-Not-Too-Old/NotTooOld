// LiveDesk - what the controls of the Launch Control XL do: knob pages, modes of the top buttons,
// SHIFT gestures, loop buttons, value scaling of the knobs, LED colours. Audio thread.
// The loops are played by LiveDeskMix.hpp: commands go out by loopCmd, their state comes back.
// (simulated = true: no sound engine, for the module browser and the tests of the gestures.)
// Same for the effects of the master: fxHeld, fxLatched and freeze go out, fxPending and fxTail come back.
// No Rack dependency (tests/LiveDesk_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md sections 4-6.
#pragma once
#include "LiveDeskLfo.hpp"
#include "LiveDeskLoop.hpp"
#include "LiveDeskParams.hpp"
#include "LiveDeskXL.hpp"

#include <cstdio>

namespace ldk {

// modes of the top row, in the order of the four buttons
enum Mode { MD_FX, MD_MUTE, MD_SOLO, MD_LOOP, kModes };
inline const char* modeName(int m) {
    static const char* n[kModes] = {"FX", "MUTE", "SOLO", "LOOP"};
    return n[m];
}

// top button pressed with an arrow or SHIFT held
constexpr int TOP_SAVE = kModes, TOP_RECALL = kModes + 1, TOP_NONE = kModes + 2;
constexpr int kMulti = 4;              // setting moved by several LFOs

inline const char* loopName(int s) {
    static const char* n[5] = {"", "REC", "PLAY", "DUB", "STOP"};
    return n[s];
}

constexpr float kHoldMode = 0.35f;     // a mode button held longer comes back to the previous mode
constexpr float kDoubleClick = 0.35f;  // from the release of the first click to the second press: opens the page of the mode
constexpr float kHoldClear = 1.f;      // loop button, or top button in LOOP mode: hold to clear
constexpr float kHoldSave = 1.f;       // UP + top button: hold to replace a preset (at once if empty)
constexpr float kShowHeld = 0.15f;     // MUTE held: LEDs of the send buttons; RECORD ARM held: LED of the speed button
constexpr float kHoldArrow = 0.6f;     // UP / DOWN: shorter = page change, longer = presets shown
constexpr float kShowTracks = 0.35f;   // SHIFT held longer: the screen shows the tracks that go through the effects
constexpr int kPresets = 8;
constexpr float kDestWait = 0.3f;      // DEST knob still for this long: the LFO goes there, not to those passed on the way
constexpr int kFx = holdfx::NUM_SLOTS; // the eight effects, then FREEZE
enum Quant { Q_AUTO, Q_FREE, Q_BEAT, Q_BAR, kQuants };   // loops; AUTO: bars when CLOCK is patched, else free
constexpr int kSpeedButton = 7;        // RECORD ARM held + this bottom button: every loop at 1x
constexpr float kStartFlash = 0.09f;   // the loop button goes dark for a moment at each start of the loop
constexpr float kFlashMinLoop = 0.6f;  // ... for loops at least this long
constexpr int kAuxButtons = 3;         // MUTE held + bottom buttons 1-3: every send of AUX 1-3 closed
constexpr float kLedPeriod = 0.004f;   // at most one LED message per period
constexpr float kLedRefresh = 1.f;     // a third of the surface is sent again every second
constexpr float kMessageTime = 1.5f;

// Value scaling (same rule as the Seq modules): only the movement counts. What is left between the
// value (0..1) and its end is spread over what is left of the knob's travel: no jump, no dead zone,
// both reach the end together, then stay aligned.
inline float scaled(float v, int r0, int r1) {
    if (r1 > r0) return v + (1.f - v) * (float)(r1 - r0) / (float)(127 - r0);
    if (r1 < r0) return v - v * (float)(r0 - r1) / (float)r0;
    return v;
}

// SPEED only: the knob must reach the value before it acts (a loop put back to 1x stays there)
inline bool reached(float v, int r0, int r1) {
    const float t = 127.f * v;
    return std::fabs(r0 - t) <= 1.f || (r0 - t) * (r1 - t) <= 0.f;
}
// pages opened by a double click on a mode button: the first one, then the second
inline int modePage(int m, int k) {
    static const int p[kModes][2] = {{PG_FX, PG_LFO}, {PG_SEND, PG_CHAN}, {PG_FILT, PG_EQ}, {PG_LOOP, PG_LOOP}};
    return p[m][k];
}

// Everything the controller sets, except what is played live: solos, effects held, loops (audio)
struct Preset {
    bool used = false;
    Values val;
    bool mute[kCh] = {};
    bool latch = false, quant = false;
    bool auxPost[3] = {};
    int loopQuant = Q_AUTO;
    bool filterPre = false;
    bool fxTrack[kCh];
    Preset() { for (int c = 0; c < kCh; c++) fxTrack[c] = true; }
};
// The 24 knobs of one page; each page has its own eight
struct PagePreset { bool used = false; float v[kRows][kCh] = {}; };
struct Bank { Preset p[kPresets]; PagePreset page[kPages][kPresets]; };
// MAST page: only the settings of the room; DUCK and the LFO amount go with the music, in the presets of the desk
inline bool inPagePreset(int g, int c) { return isUsed(g, c) && (g < G_MST1 || g > G_MST3 || roomSetting(g, c)); }

struct Control {
    Values val;
    int page = PG_SEND;
    int mode = MD_FX;
    bool mute[kCh] = {}, solo[kCh] = {};
    int loop[kCh] = {};                    // LoopState
    bool simulated = true;
    int loopCmd[kCh];                      // LoopState asked to the sound engine, -1: nothing
    int loopPending[kCh] = {};             // Looper::Pending: waiting for the beat
    float loopMax[kCh];                    // longest loop, seconds
    float bpm = 120.f, level[kCh] = {}, mainLevel = 0.f;   // from the sound engine; volts
    float outLevel[4] = {}, limited[4] = {};      // AUX1-3, MAIN: volts before the limiter, how much it takes off (0-1)
    float duckGain = 1.f;                  // of the channels lowered by DUCK
    int beat = 0, beatsLeft = 0;           // of the bar, 0-3; until the next bar when the loops wait for it, else 0
    bool grid = false;                     // the loops follow the beats: they are shown
    // transport of the loops, seconds
    float loopLen[kCh] = {}, loopPos[kCh] = {}, sinceStart[kCh] = {};
    bool fxHeld[kCh] = {}, fxLatched[kCh] = {};
    bool fxPending[kFx] = {}, fxTail[kFx] = {};   // waits for its 1/16 (QUANT) or for enough sound; still heard after release
    bool freeze = false, latch = false, quant = false, shift = false;
    bool auxPost[3] = {};                  // sends after the fader (menu); default: before
    int loopQuant = Q_AUTO;                // menu
    bool filterPre = false;                // menu: filters before the loops (recorded with them); default: after
    bool fxTrack[kCh];                     // channels that go through the effects and FREEZE (SHIFT + top button)
    float shiftTime = 0.f;
    Bank bank;
    int pagePreset[kPages];                // last page preset recalled or saved on each page, -1: none
    int preset = -1;                       // last preset recalled or saved, -1: none
    int taps = 0;                          // TAP presses, read by the clock

    int raw[32];                           // last CC of the 24 knobs and 8 faders, -1: unknown
    bool moved[32];                        // moved since the start: the value follows the control

    // buttons held
    int topMode[kCh];                      // mode when the button was pressed, -1: not held
    float topTime[kCh] = {};
    bool topClear[kCh] = {}, topRestart[kCh] = {};
    bool bottomClear[kCh] = {};            // loop button held on a loop that was not empty
    bool bottomReplace[kCh] = {};          // page preset waiting to be replaced (UP held), page: replacePage
    int replacePage = 0;
    float bottomTime[kCh] = {};
    int modeHeld = -1, modeBefore = MD_FX;
    float modeTime = 0.f;
    bool modeUsed = false, modeDouble = false;
    int clicked = -1;                      // mode button just clicked (short press), waiting for a second click
    float clickTime = 0.f;
    int pageBefore = -1;                   // RECORD ARM held shows the LOOP page: page before, -1: no
    int arrowHeld = -1;                    // UP (save presets) or DOWN (recall), -1: none
    float arrowTime = 0.f;
    bool arrowUsed = false;

    // screen
    int lastGroup = -1, lastCol = 0;
    float lastAge = 1e9f;
    char msg[32] = {};
    float msgAge = 1e9f;

    xl::Leds leds;
    xl::SysexIn sysex;
    bool askTemplate = true;               // send the template message
    Lfo lfo[4];
    int dest[2][4] = {};                   // destinations at work (index of DEST, 0: OFF): the knobs, or
    float destWait[2][4] = {};             // still the previous ones while a knob turns
    float mod[kDestKinds][kCh] = {};       // sum of the LFOs on each destination, -1..1 (sound and screen:
    signed char modBy[kDestKinds][kCh];    // nothing of it is ever sent to the controller); LFO 0-3, kMulti, -1
    float ledTime = 0.f, refreshTime = 0.f, blink = 0.f;

    // MIDI monitor (prototype): last messages received, newest first
    static constexpr int kMon = 9;
    struct Mon { uint8_t n; uint8_t b[3]; bool known; };
    Mon mon[kMon] = {};
    unsigned received = 0, unknown = 0;
    int lastTemplate = -1;

    Control() { forget(); for (int i = 0; i < kCh; i++) { topMode[i] = loopCmd[i] = -1; loopMax[i] = kLoopMax; fxTrack[i] = true; } noPagePreset(); seed(1); computeMods(); }
    void seed(uint32_t s) { for (int l = 0; l < 4; l++) lfo[l].seed(s + 2654435761u * (uint32_t)(l + 1)); }
    void destsNow() { for (int d = 0; d < 2; d++) for (int l = 0; l < 4; l++) destWait[d][l] = 0.f; }

    void noPagePreset() { for (int p = 0; p < kPages; p++) pagePreset[p] = -1; }
    void forget() { for (int i = 0; i < 32; i++) { raw[i] = -1; moved[i] = false; } }
    void init() {
        val.init();
        destsNow();
        page = PG_SEND;
        mode = modeBefore = MD_FX;
        modeHeld = pageBefore = arrowHeld = clicked = -1;
        for (int i = 0; i < kCh; i++) {
            mute[i] = solo[i] = fxHeld[i] = fxLatched[i] = false;
            setLoop(i, LS_EMPTY);
            topMode[i] = -1;
            bottomClear[i] = bottomReplace[i] = false;
            fxTrack[i] = true;
        }
        preset = -1;
        noPagePreset();
        freeze = latch = quant = shift = false;
        for (int a = 0; a < 3; a++) auxPost[a] = false;
        loopQuant = Q_AUTO;
        filterPre = false;
    }
    void message(const char* s) { std::snprintf(msg, sizeof(msg), "%s", s); msgAge = 0.f; }
    bool fxOn(int i) const { return fxHeld[i] || fxLatched[i]; }
    bool anySolo() const {
        for (int i = 0; i < kCh; i++) if (solo[i]) return true;
        return false;
    }
    bool audible(int c) const { return !mute[c] && (!anySolo() || solo[c]); }

    // ------------------------------------------------------------ input
    // bytes of one MIDI message (a SysEx may come in several calls)
    void midiIn(const uint8_t* b, int n) {
        if (n < 1) return;
        bool known = false;
        const bool sx = b[0] < 0x80 || b[0] == 0xF0 || b[0] == 0xF7;
        const int t = sysex.feed(b, n);
        if (t >= 0) { templateIn(t); known = true; }
        else if (!sx && n >= 2 && b[0] < 0xF0) {
            const xl::Event e = xl::decode(b[0], b[1], n > 2 ? b[2] : 0);
            known = e.type != xl::Event::NONE;
            event(e);
        }
        if (b[0] >= 0xF8) return;                       // clock, active sensing: not shown
        for (int i = kMon - 1; i > 0; i--) mon[i] = mon[i - 1];
        mon[0].n = (uint8_t)(n > 3 ? 3 : n);
        for (int i = 0; i < 3; i++) mon[0].b[i] = i < n ? b[i] : 0;
        mon[0].known = known || sx;
        received++;
        if (!mon[0].known) unknown++;
    }

    void templateIn(int t) {
        lastTemplate = t;
        leds.invalidate();
        if (t != xl::kTemplate) {        // another template was selected by hand: come back
            askTemplate = true;
            message("TEMPLATE: BACK TO FACTORY 1");
        }
    }

    void event(const xl::Event& e) {
        switch (e.type) {
            case xl::Event::KNOB: knobIn(e.index, e.value); break;
            case xl::Event::FADER: knobIn(24 + e.index, e.value); break;
            case xl::Event::TOP: topIn(e.index, e.value != 0); break;
            case xl::Event::BOTTOM:
                if (e.value) bottomPress(e.index);
                else bottomClear[e.index] = bottomReplace[e.index] = false;
                break;
            case xl::Event::MODE: modeIn(e.index, e.value != 0); break;
            case xl::Event::ARROW: arrowIn(e.index, e.value != 0); break;
            default: break;
        }
    }

    // knobs 0-23, faders 24-31
    void knobIn(int k, int cc) {
        const int r0 = raw[k];
        raw[k] = cc;
        const bool fader = k >= 24;
        const int g = fader ? (int)G_VOL : pageGroup(page, k / 8), c = k % 8;
        if (!isUsed(g, c)) return;
        lastGroup = g; lastCol = c; lastAge = 0.f;
        if (shift && !fader) {                           // SHIFT + knob: default value
            val.reset(g, c);
            if (g == G_LFO2 || g == G_LFO3) destWait[g - G_LFO2][c / 2] = 0.f;
            return;
        }
        if (r0 < 0 || r0 == cc) return;                  // first message: starting point only
        moved[k] = true;
        if (g == G_SPEED) {
            if (reached(val.v[g][c], r0, cc)) val.v[g][c] = cc / 127.f;
            return;
        }
        val.v[g][c] = clamp01(scaled(val.v[g][c], r0, cc));
        if ((g == G_LFO2 || g == G_LFO3) && !(c & 1)) destWait[g - G_LFO2][c / 2] = kDestWait;
    }

    // SPEED: position of its knob while it has not reached the value, -1: it has, or unknown
    float speedKnob(int c) const {
        const int r = raw[c];                            // first row
        return r < 0 || reached(val.v[G_SPEED][c], r, r) ? -1.f : r / 127.f;
    }

    void topIn(int i, bool on) {
        if (!on) {                                       // released: what the press started, whatever the mode is now
            const int m = topMode[i];
            topMode[i] = -1;
            if (m == MD_FX) fxHeld[i] = false;
            else if (m == MD_LOOP && topRestart[i] && loop[i] == LS_STOP) setLoop(i, LS_PLAY);
            topRestart[i] = topClear[i] = false;
            return;
        }
        if (arrowHeld >= 0 || shift) {                   // presets: UP saves, DOWN recalls; SHIFT: effects on this track
            topMode[i] = arrowHeld < 0 ? TOP_NONE : arrowHeld == xl::AR_UP ? TOP_SAVE : TOP_RECALL;
            topTime[i] = 0.f;
            topClear[i] = topRestart[i] = false;         // topClear: preset waiting to be replaced
            if (arrowHeld >= 0) arrowUsed = true;
            else trackToFx(i);
            if (topMode[i] == TOP_RECALL) recall(i);
            else if (topMode[i] == TOP_SAVE) {
                if (!bank.p[i].used) save(i);
                else { topClear[i] = true; message("HOLD TO REPLACE"); }
            }
            return;
        }
        if (modeHeld >= 0) modeUsed = true;
        topMode[i] = mode;
        topTime[i] = 0.f;
        topClear[i] = topRestart[i] = false;
        switch (mode) {
            case MD_FX:
                if (latch) fxLatched[i] = !fxLatched[i];
                else fxHeld[i] = true;
                break;
            case MD_MUTE: mute[i] = !mute[i]; break;
            case MD_SOLO: solo[i] = !solo[i]; break;
            default:                                      // LOOP: stops at once, restarts on release, clears when held
                topClear[i] = loop[i] != LS_EMPTY;
                if (loop[i] == LS_STOP) topRestart[i] = true;
                else if (loop[i] != LS_EMPTY) setLoop(i, LS_STOP);
                break;
        }
    }

    void bottomPress(int i) {
        if (arrowHeld >= 0) {                            // presets of the page shown
            arrowUsed = true;
            if (arrowHeld == xl::AR_DOWN) recallPage(page, i);
            else if (!bank.page[page][i].used) savePage(page, i);
            else { bottomReplace[i] = true; replacePage = page; bottomTime[i] = 0.f; message("HOLD TO REPLACE"); }
            return;
        }
        if (shift) {
            if (i < kPages) page = i;
            return;
        }
        if (modeHeld == MD_MUTE) {                       // MUTE held: the bottom row closes the sends
            modeUsed = true;
            if (i < kAuxButtons) closeSends(i);
            return;
        }
        if (modeHeld == MD_LOOP && i == kSpeedButton) {  // RECORD ARM held: the other buttons stay the loops
            modeUsed = true;
            speedsToOne();
            return;
        }
        bottomClear[i] = loop[i] != LS_EMPTY;            // held: clears (also a take just finished)
        bottomTime[i] = 0.f;
        switch (loop[i]) {
            case LS_EMPTY: setLoop(i, LS_REC); break;
            case LS_REC: setLoop(i, LS_PLAY); break;
            case LS_PLAY: setLoop(i, LS_DUB); break;
            case LS_DUB: setLoop(i, LS_PLAY); break;
            default: setLoop(i, LS_PLAY); topRestart[i] = false; break;
        }
    }

    void setLoop(int i, int state) {
        if (!simulated) { loopCmd[i] = state; return; }
        const int from = loop[i];
        loop[i] = state;
        if (state == LS_REC || state == LS_EMPTY) loopLen[i] = loopPos[i] = 0.f;
        else if (from == LS_REC || from == LS_STOP || state == LS_STOP) loopPos[i] = 0.f;   // from the start
        if (state == LS_PLAY && from != LS_DUB) sinceStart[i] = 0.f;
    }
    void moveLoop(int i, float dt) {
        sinceStart[i] += dt;
        if (loop[i] == LS_REC) {
            loopLen[i] += dt;
            if (loopLen[i] >= kLoopMax) { loopLen[i] = kLoopMax; setLoop(i, LS_PLAY); }
        } else if ((loop[i] == LS_PLAY || loop[i] == LS_DUB) && loopLen[i] > 0.f) {
            loopPos[i] += dt * loopSpeed(val.v[G_SPEED][i]);
            if (loopPos[i] >= loopLen[i] || loopPos[i] < 0.f) {
                loopPos[i] -= loopLen[i] * std::floor(loopPos[i] / loopLen[i]);
                if (loopPos[i] >= loopLen[i]) loopPos[i] = 0.f;
                sinceStart[i] = 0.f;
            }
        }
    }
    // 0..1; recording: part of the longest loop used so far
    float loopProgress(int i) const {
        if (loop[i] == LS_REC) return loopMax[i] > 0.f ? loopLen[i] / loopMax[i] : 0.f;
        return loopLen[i] > 0.f ? loopPos[i] / loopLen[i] : 0.f;
    }
    void closeSends(int aux) {
        for (int c = 0; c < kCh; c++) val.v[G_AUX1 + aux][c] = 0.f;
        char b[32];
        std::snprintf(b, sizeof(b), "AUX%d: ALL SENDS OFF", aux + 1);
        message(b);
    }
    bool anySend(int aux) const {
        for (int c = 0; c < kCh; c++) if (val.v[G_AUX1 + aux][c] > 0.f) return true;
        return false;
    }
    bool sendButtons() const { return modeHeld == MD_MUTE && modeTime > kShowHeld; }
    bool speedButton() const { return modeHeld == MD_LOOP && modeTime > kShowHeld; }
    bool anySpeed() const {
        for (int i = 0; i < kCh; i++) if (loopSpeed(val.v[G_SPEED][i]) != 1.f) return true;
        return false;
    }

    // where a setting is now, LFOs included, and whether an LFO moves it
    int modulatedBy(int g, int c) const { const int k = destKind(g); return k >= 0 ? modBy[k][c] : -1; }   // LFO 0-3, kMulti, -1
    bool isModulated(int g, int c) const { return modulatedBy(g, c) >= 0; }
    float liveValue(int g, int c) const {
        const int k = destKind(g);
        return k >= 0 && modBy[k][c] >= 0 ? modulated(g, val.v[g][c], mod[k][c]) : val.v[g][c];
    }
    bool lfoActs(int l, int d) const { return dest[d][l] > 0 && bipolar(val.v[G_LFO2 + d][2 * l + 1]) != 0.f; }
    void computeMods() {
        for (int d = 0; d < 2; d++) for (int l = 0; l < 4; l++) if (destWait[d][l] <= 0.f) dest[d][l] = pick(val.v[G_LFO2 + d][2 * l], kDests);
        for (int k = 0; k < kDestKinds; k++) for (int c = 0; c < kCh; c++) { mod[k][c] = 0.f; modBy[k][c] = -1; }
        const float amount = val.v[G_MST1][MC_LFO];
        for (int l = 0; l < 4; l++) {
            if (!lfoActs(l, 0) && !lfoActs(l, 1)) continue;
            const float w = amount * lfo[l].value(pick(val.v[G_LFO1][2 * l + 1], kWaves));
            for (int d = 0; d < 2; d++) {
                if (!lfoActs(l, d)) continue;
                const int t = dest[d][l] - 1;
                mod[t / kCh][t % kCh] += w * bipolar(val.v[G_LFO2 + d][2 * l + 1]);
                signed char& by = modBy[t / kCh][t % kCh];
                by = (signed char)(by < 0 || by == l ? l : kMulti);
            }
        }
    }

    void speedsToOne() {
        for (int i = 0; i < kCh; i++) val.reset(G_SPEED, i);
        message("ALL SPEEDS 1X");
    }
    void trackToFx(int i) {
        fxTrack[i] = !fxTrack[i];
        shiftTime = kShowTracks + 1.f;                   // shown at once
        char b[32];
        std::snprintf(b, sizeof(b), "CH%d: EFFECTS %s", i + 1, fxTrack[i] ? "ON" : "OFF");
        message(b);
    }
    bool trackView() const { return shift && shiftTime > kShowTracks; }
    void clearLoop(int i) {
        setLoop(i, LS_EMPTY);
        char b[24];
        std::snprintf(b, sizeof(b), "LOOP %d CLEARED", i + 1);
        message(b);
    }

    // ------------------------------------------------------------ presets
    void save(int i) {
        Preset& p = bank.p[i];
        p.used = true;
        p.val = val;
        for (int c = 0; c < kCh; c++) p.mute[c] = mute[c];
        p.latch = latch;
        p.quant = quant;
        for (int a = 0; a < 3; a++) p.auxPost[a] = auxPost[a];
        p.loopQuant = loopQuant;
        p.filterPre = filterPre;
        for (int c = 0; c < kCh; c++) p.fxTrack[c] = fxTrack[c];
        preset = i;
        char b[24];
        std::snprintf(b, sizeof(b), "PRESET %d SAVED", i + 1);
        message(b);
    }
    // the page, the mode and the loops stay; knobs and faders catch up by value scaling
    void recall(int i) {
        const Preset& p = bank.p[i];
        char b[24];
        std::snprintf(b, sizeof(b), p.used ? "PRESET %d" : "PRESET %d IS EMPTY", i + 1);
        message(b);
        if (!p.used) return;
        for (int g = 0; g < kGroups; g++) for (int c = 0; c < kCh; c++) if (!roomSetting(g, c)) val.v[g][c] = p.val.v[g][c];
        destsNow();
        for (int c = 0; c < kCh; c++) { mute[c] = p.mute[c]; solo[c] = fxLatched[c] = false; }
        for (int k = 0; k < 32; k++) moved[k] = false;
        latch = p.latch;
        quant = p.quant;
        for (int a = 0; a < 3; a++) auxPost[a] = p.auxPost[a];
        loopQuant = p.loopQuant;
        filterPre = p.filterPre;
        for (int c = 0; c < kCh; c++) fxTrack[c] = p.fxTrack[c];
        preset = i;
        const int room = pagePreset[PG_MAST];            // its settings have not changed
        noPagePreset();
        pagePreset[PG_MAST] = room;
    }
    void savePage(int pg, int i) {
        PagePreset& p = bank.page[pg][i];
        p.used = true;
        for (int r = 0; r < kRows; r++) for (int c = 0; c < kCh; c++) p.v[r][c] = val.v[pageGroup(pg, r)][c];
        pagePreset[pg] = i;
        char b[32];
        std::snprintf(b, sizeof(b), "%s PRESET %d SAVED", pageName(pg), i + 1);
        message(b);
    }
    // only the knobs of this page; they catch up by value scaling
    void recallPage(int pg, int i) {
        const PagePreset& p = bank.page[pg][i];
        char b[32];
        std::snprintf(b, sizeof(b), p.used ? "%s PRESET %d" : "%s PRESET %d IS EMPTY", pageName(pg), i + 1);
        message(b);
        if (!p.used) return;
        for (int r = 0; r < kRows; r++) {
            const int g = pageGroup(pg, r);
            for (int c = 0; c < kCh; c++) if (inPagePreset(g, c)) val.v[g][c] = p.v[r][c];
        }
        if (pg == PG_LFO) destsNow();
        pagePreset[pg] = i;
    }

    // short press: the mode stays, a second one opens its page; held, or used while held: back to the previous mode on release
    void modeIn(int b, bool on) {
        if (!on) {
            if (modeHeld == b) {
                if (modeUsed || modeTime > kHoldMode) {
                    mode = modeBefore;
                    if (pageBefore >= 0 && page == PG_LOOP) page = pageBefore;
                } else if (!modeDouble) {
                    clicked = b;
                    clickTime = 0.f;
                }
                pageBefore = -1;
                modeHeld = -1;
            }
            return;
        }
        if (shift) {
            switch (b) {
                case xl::MB_DEVICE: setLatch(!latch); message(latch ? "FX LATCH ON" : "FX LATCH OFF"); break;
                case xl::MB_MUTE: for (int i = 0; i < kCh; i++) mute[i] = false; message("ALL MUTES OFF"); break;
                case xl::MB_SOLO: for (int i = 0; i < kCh; i++) solo[i] = false; message("ALL SOLOS OFF"); break;
                default: quant = !quant; message(quant ? "FX QUANT ON" : "FX QUANT OFF"); break;
            }
            return;
        }
        modeDouble = clicked == b && clickTime < kDoubleClick;
        clicked = -1;
        if (modeDouble) page = modePage(b, page == modePage(b, 0) ? 1 : 0);
        if (modeHeld < 0) modeBefore = mode;
        mode = b;
        modeHeld = b;
        modeTime = 0.f;
        modeUsed = false;
        pageBefore = -1;
    }

    // as in HoldFX: on, the effects held stay; off, every latched effect is released
    void setLatch(bool on) {
        latch = on;
        for (int i = 0; i < kCh; i++) {
            fxLatched[i] = on && fxHeld[i];
            if (on) fxHeld[i] = false;
        }
    }

    void arrowIn(int a, bool on) {
        if (a == xl::AR_LEFT) { shift = on; shiftTime = 0.f; return; }
        if (a == xl::AR_RIGHT) {
            if (on && shift) { taps++; message("TAP"); }
            else freeze = on;
            return;
        }
        if (on) {
            arrowUsed = arrowHeld >= 0;                  // both arrows: nothing
            arrowHeld = a;
            arrowTime = 0.f;
            return;
        }
        if (arrowHeld != a) return;
        arrowHeld = -1;
        if (arrowUsed || arrowTime > kHoldArrow) return;  // held: presets, the page stays
        if (a == xl::AR_UP) page = page == 0 ? kArrowPages - 1 : page - 1;
        else page = page + 1 >= kArrowPages ? 0 : page + 1;
    }

    bool presetView() const { return arrowHeld >= 0 && arrowTime > kHoldArrow; }
    bool replacing(int i) const { return topMode[i] == TOP_SAVE && topClear[i]; }

    // ------------------------------------------------------------ time and LEDs (control rate)
    void tick(float dt) {
        lastAge += dt;
        msgAge += dt;
        modeTime += dt;
        clickTime += dt;
        if (modeHeld == MD_LOOP && pageBefore < 0 && (modeUsed || modeTime > kHoldMode)) {   // RECORD ARM held: LOOP page meanwhile
            pageBefore = page;
            page = PG_LOOP;
        }
        arrowTime += dt;
        shiftTime += dt;
        blink += dt;
        if (blink >= 0.5f) blink -= 0.5f;
        for (int l = 0; l < 4; l++) {                    // synced: length in beats of the clock
            const float v = val.v[G_LFO1][2 * l];
            lfo[l].advance((double)dt * (lfoSynced(v) ? bpm / 60.f / lfoDivBeats(lfoDiv(v)) : lfoHz(v)));
            for (int d = 0; d < 2; d++) if (destWait[d][l] > 0.f) destWait[d][l] -= dt;
        }
        computeMods();
        for (int i = 0; i < kCh; i++) {
            if (simulated) moveLoop(i, dt);
            bottomTime[i] += dt;
            if (bottomClear[i] && bottomTime[i] >= kHoldClear) { bottomClear[i] = false; clearLoop(i); }
            if (arrowHeld != xl::AR_UP) bottomReplace[i] = false;
            if (bottomReplace[i] && bottomTime[i] >= kHoldSave) { bottomReplace[i] = false; savePage(replacePage, i); }
            if (topMode[i] < 0) continue;
            topTime[i] += dt;
            if (topMode[i] >= kModes) {
                if (arrowHeld != xl::AR_UP) topClear[i] = false;           // UP released: cancelled
                if (replacing(i) && topTime[i] >= kHoldSave) { topClear[i] = false; save(i); }
                continue;
            }
            if (topClear[i] && topTime[i] >= kHoldClear) {
                topClear[i] = topRestart[i] = false;
                clearLoop(i);
            }
        }
        ledTime += dt;
        refreshTime += dt;
        if (refreshTime >= kLedRefresh) { refreshTime = 0.f; leds.refreshSome(); }
    }

    // next message for the controller, false: nothing to send now
    bool nextOut(xl::Out& o) {
        if (ledTime < kLedPeriod) return false;
        if (askTemplate) {
            askTemplate = false;
            leds.invalidate();
            o = xl::templateMessage();
            ledTime = 0.f;
            return true;
        }
        colours(leds.want);
        if (!leds.next(o)) return false;
        ledTime = 0.f;
        return true;
    }
    void resync() { askTemplate = true; }

    bool startFlash(int i) const {
        return (loop[i] == LS_PLAY || loop[i] == LS_DUB) && sinceStart[i] < kStartFlash &&
               loopLen[i] >= kFlashMinLoop * std::fabs(loopSpeed(val.v[G_SPEED][i]));
    }
    static uint8_t loopColour(int s) {
        switch (s) {
            case LS_REC: return xl::L_RED;
            case LS_PLAY: return xl::L_GREEN;
            case LS_DUB: return xl::L_AMBER;
            case LS_STOP: return xl::L_GREEN_LOW;
            default: return xl::L_OFF;
        }
    }

    void colours(uint8_t* led) const {
        const bool on = blink < 0.25f;
        // knobs: one colour per row (LFO page: per LFO), full when the setting is not at its default
        for (int k = 0; k < 24; k++) {
            const int r = k / 8, c = k % 8, g = pageGroup(page, r);
            uint8_t x = xl::L_OFF;
            if (isUsed(g, c)) {
                const bool full = std::fabs(val.v[g][c] - defaultValue(g, c)) > 0.012f;
                const int tint = page == PG_LFO ? (c / 2) % 2 * 2 : r;        // 0 red, 1 amber, 2 green
                x = tint == 0 ? (full ? xl::L_RED : xl::L_RED_LOW) : tint == 1 ? (full ? xl::L_AMBER : xl::L_AMBER_LOW)
                                                                               : (full ? xl::L_GREEN : xl::L_GREEN_LOW);
            }
            led[xl::LED_KNOB + k] = x;
        }
        for (int i = 0; i < kCh; i++) {
            uint8_t t = xl::L_OFF;
            switch (mode) {
                case MD_FX: t = fxPending[i] && !on ? xl::L_OFF : fxLatched[i] ? xl::L_AMBER : fxHeld[i] ? xl::L_GREEN : fxTail[i] ? xl::L_GREEN_LOW : xl::L_OFF; break;
                case MD_MUTE: t = mute[i] ? xl::L_RED : xl::L_GREEN_LOW; break;
                case MD_SOLO: t = solo[i] ? xl::L_AMBER : xl::L_OFF; break;
                default:
                    t = loop[i] == LS_EMPTY ? xl::L_OFF : loop[i] == LS_STOP ? xl::L_RED_LOW : xl::L_GREEN;
                    if (topClear[i] && topTime[i] > kHoldMode) t = on ? xl::L_RED : xl::L_OFF;   // about to be cleared
                    break;
            }
            if (presetView()) {                           // UP: red (full = stored); DOWN: green, last used amber
                if (arrowHeld == xl::AR_UP) t = replacing(i) && !on ? xl::L_OFF : bank.p[i].used ? xl::L_RED : xl::L_RED_LOW;
                else t = !bank.p[i].used ? xl::L_OFF : i == preset ? xl::L_AMBER : xl::L_GREEN;
            } else if (shift) {                          // tracks that go through the effects
                t = fxTrack[i] ? xl::L_GREEN : xl::L_OFF;
            }
            led[xl::LED_TOP + i] = t;
            uint8_t& lo = led[xl::LED_BOTTOM + i];
            if (bottomClear[i] && bottomTime[i] > kHoldMode) { lo = on ? xl::L_RED : xl::L_OFF; continue; }   // about to be cleared
            const bool stored = bank.page[page][i].used;
            lo = presetView() ? (arrowHeld == xl::AR_UP ? (bottomReplace[i] && !on ? xl::L_OFF : stored ? xl::L_RED : xl::L_RED_LOW)
                                                        : !stored ? xl::L_OFF : i == pagePreset[page] ? xl::L_AMBER : xl::L_GREEN)
                 : shift ? (i >= kPages ? xl::L_OFF : i == page ? xl::L_AMBER : xl::L_AMBER_LOW)
                 : sendButtons() ? (i < kAuxButtons && anySend(i) ? xl::L_AMBER : xl::L_OFF)
                 : speedButton() && i == kSpeedButton ? (anySpeed() ? xl::L_AMBER : xl::L_OFF)
                 : loopPending[i] ? (!on ? xl::L_OFF : loopPending[i] == Looper::P_REC ? xl::L_RED : xl::L_GREEN)
                 : startFlash(i) ? xl::L_OFF : loopColour(loop[i]);
        }
        for (int m = 0; m < 4; m++) led[xl::LED_MODE + m] = mode == m ? xl::L_ON : xl::L_OFF;
        if (shift) {                                      // SHIFT: states of LATCH and QUANT
            for (int m = 0; m < 4; m++) led[xl::LED_MODE + m] = xl::L_OFF;
            if (latch) led[xl::LED_MODE + xl::MB_DEVICE] = xl::L_ON;
            if (quant) led[xl::LED_MODE + xl::MB_RECORD] = xl::L_ON;
        }
        led[xl::LED_ARROW + xl::AR_UP] = arrowHeld == xl::AR_UP ? xl::L_ON : xl::L_OFF;
        led[xl::LED_ARROW + xl::AR_DOWN] = arrowHeld == xl::AR_DOWN ? xl::L_ON : xl::L_OFF;
        led[xl::LED_ARROW + xl::AR_LEFT] = shift ? xl::L_ON : xl::L_OFF;
        led[xl::LED_ARROW + xl::AR_RIGHT] = freeze && !(fxPending[holdfx::FREEZE] && !on) ? xl::L_ON : xl::L_OFF;
    }
};

}  // namespace ldk
