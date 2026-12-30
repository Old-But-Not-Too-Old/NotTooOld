// SeqTracker controller layer: both controllers sorted by MIDI channel, views of the grid, knob
// pages, LEDs (only the changes are sent, plus a slow background refresh).
//   - grid controller (Launchpad Mini MK1 protocol): channel 1
//   - knob controller (LaunchControl mk1, factory template 1): channel 9; templates 2 to 8,
//     channels 10 to 16, for the other modules of the patch (CtrlSlot.hpp)
// Messages, LEDs and knob scaling come from the other Seq* (SeqFMControl.hpp). The grid shows what
// the screen shows: a column = a track, a row = a line. Nothing scrolls: pages of 8 lines.
// No Rack dependency (tests/SeqTracker_test.cpp). Spec: docs/Specs/SeqTracker_Specs.md section 5.
#pragma once
#include "CtrlSlot.hpp"
#include "SeqTrackerGen.hpp"
#include <memory>

namespace trk {

enum Source : uint8_t { IN_GRID, IN_KNOBS, IN_OTHER, IN_COUNT };
constexpr int kGridChannel = 0;
enum { AR_UP, AR_DOWN, AR_LEFT, AR_RIGHT, kArrows };

constexpr uint8_t ledColour(int green, int red) { return (uint8_t)(16 * green + red + 12); }
constexpr uint8_t L_OFF = ledColour(0, 0), L_RED_LOW = ledColour(0, 1), L_RED_MID = ledColour(0, 2), L_RED = ledColour(0, 3),
                  L_GREEN_LOW = ledColour(1, 0), L_GREEN = ledColour(3, 0),
                  L_AMBER_LOW = ledColour(1, 1), L_AMBER = ledColour(3, 3);

inline Source sourceOf(uint8_t status, int slot = 0) {
    if (status < 0x80 || status >= 0xF0) return IN_OTHER;
    const int ch = status & 0x0F;
    return ch == kGridChannel ? IN_GRID : ch == ctrlslot::kFirstChannel + slot ? IN_KNOBS : IN_OTHER;
}

struct Out {
    uint8_t port = IN_GRID, n = 3;
    uint8_t b[9] = {};
};
inline Out msg3(uint8_t port, uint8_t s, uint8_t d1, uint8_t d2) {
    Out o;
    o.port = port; o.b[0] = s; o.b[1] = d1; o.b[2] = d2;
    return o;
}
// knob controller: selects the factory template of a slot (slot 0: template 8, i.e. channel 9)
inline Out templateSysex(int slot = 0) {
    static const uint8_t sx[9] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x0A, 0x77, 0x08, 0xF7};
    Out o;
    o.port = IN_KNOBS; o.n = 9;
    std::memcpy(o.b, sx, 9);
    o.b[7] = (uint8_t)(ctrlslot::kFirstChannel + slot);
    return o;
}
struct OutQueue {
    static constexpr int N = 128;
    Out buf[N];
    int head = 0, tail = 0;
    bool push(const Out& o) {
        const int n = (head + 1) % N;
        if (n == tail) return false;
        buf[head] = o;
        head = n;
        return true;
    }
    bool pop(Out& o) {
        if (tail == head) return false;
        o = buf[tail];
        tail = (tail + 1) % N;
        return true;
    }
};

// Views of the grid
enum View { V_LINE, V_TRCK, V_PATT, V_KEYS, V_GEN, V_PERF, V_SONG, V_PRES, V_PLAN, kViews };   // V_PLAN: only while A is held
inline const char* viewName(int v) {
    static const char* t[kViews] = {"LINE", "TRCK", "PATT", "KEYS", "GEN", "PERF", "SONG", "PRES", "PLAN"};
    return t[clampi(v, 0, kViews - 1)];
}
// Right column. Short press: the view; held: temporary view or modifier.
//   A LINE: held = plan (column = track, row = page), a pad shows its page
//   B TRCK: held + pad = last line; C PATT: held + pad = all the tracks to that pattern
//   D KEYS: keyboard of the track, again = REC; E GEN: generator, again = another draw,
//   held + track button = MAGIC; F PERF: effects while a pad is held (column =
//   effect, row = value), again = everything off, held + pad = lock; elsewhere held = temporary
//   effects; held + track buttons = mute; track buttons alone (PERF) = tracks touched
//   G UNDO, held = CLEAR (lines, patterns; REC: + key = rest); H REDO, held = COPY
//   C + H held: copies a row of patterns (8 tracks)
// Knob controller, pads 1-4: knob pages; 6 SONG (again = on / off), 7 held = FILL, 8 PRESETS. LEFT + RIGHT = FOLW.
//   PATT: a pad asks for its pattern when released, unless a knob set it (REP, LAST) meanwhile.
//   SONG: pads = 64 steps, as the lines of TRCK; pad held + UP = play from there.
//   PRES: pad = recall at the next bar (again = now), COPY + pad = save, CLEAR + pad = delete.
//   CLEAR held + pad 8 of the knob controller, twice: everything back to zero but the presets.
// TRCK view: a column = a page of 8 lines, read downwards, then the next column.
enum { B_LINE, B_TRCK, B_PATT, B_KEYS, B_GEN, B_PERF, B_CLEAR, B_COPY };

constexpr int kGridLeds = 80, kKnobLeds = 12;           // grid, right column 64.., top 72.. ; pads, arrows
constexpr float kShortPress = 0.4f, kRefreshPeriod = 0.05f;
constexpr int kMaxLedsPerTick = 6;
constexpr int kPresets = 64, kAskNew = kPresets, kSongPad = 5, kFillPad = 6, kPresetPad = 7;
enum { CP_LINE, CP_PATT, CP_ROW, CP_STEP };             // what COPY holds

struct Control {
    Seq* seq = nullptr;
    int selected = 0, view = V_LINE, page = PG_LINE;
    int linePage = 0;                                   // page of 8 lines shown (LINE view, screen)
    double now = 0.0;

    bool right[8] = {}, rightUsed[8] = {};
    double rightAt[8] = {};

    // pads held on lines, in press order: cell = track * 64 + line
    int cell[64];                                       // cell of each pad, -1 = not held
    bool justOn[64] = {}, used[64] = {};
    int order[64], nHeld = 0;
    int patHeld[kTracks];                               // PATT: first pad held in each column
    bool patUsed[kTracks] = {};                         // set by a knob or part of a chain: not asked
    bool topHeld[kTracks] = {};
    History hist;
    int editKnob = -1;                                  // knob whose turn is the present undo action
    float editAge = 1e9f;

    // KEYS
    bool rec = false;
    int step = 1, quan = 1, octave = 0, cursor = 0;     // STEP, QUAN, octave shift, next line written
    int keyTrack[64];                                   // track played by each pad, -1
    int lastKey[kTracks];                               // pad sounding on each track, -1
    struct RecNote { int track = -1, pat = 0, line = 0; double t0 = 0.0; };
    RecNote recNote[64];

    // GEN: a pass (undone at once) starts with a knob or a new draw, from the patterns genBase
    Gen gen;
    uint8_t genMask = 1;                                // tracks filled
    bool genOn = false;
    Pattern genBase[kTracks];
    int genPat[kTracks] = {};
    uint64_t genHits[kTracks] = {};

    // PERF
    long perfAt[64] = {}, perfCount = 0;                // press order of the pads held, 0 = not held
    int8_t perfLock[kPerf];                             // row locked in each column, -1

    // SONG: steps held
    bool stepHeld[kSong] = {}, stepJust[kSong] = {}, stepUsed[kSong] = {};
    int stepFirst = -1;
    SongStep newStep;

    // PRES
    std::unique_ptr<State[]> preset{new State[kPresets]};
    State back;                                         // state before the last recall
    int backStep = 0;                                   // 1: UNDO goes back to it, 2: REDO
    bool presetFull[kPresets] = {};
    int presetNow = -1, presetNext = -1, presetAsk = -1;    // loaded, waiting for the bar, to be confirmed

    int copyFrom = -1;                                  // COPY: source cell, pattern (track * 8 + pattern), row or step
    int copyKind = CP_LINE;
    bool fillHeld = false;
    int arrowPage = 0, arrowOct = 0;                    // before the arrow held

    int raw[kKnobs];
    float frac[kKnobs] = {};
    int lastKnob = -1;
    float lastKnobAge = 1e9f;
    bool arrow[kArrows] = {};
    bool togglePlay = false;

    char msg[40] = {};
    float msgAge = 1e9f;
    float flash[kTracks] = {};

    bool patFull[kTracks][kPatterns] = {};
    int patScan = 0;

    OutQueue out;
    ctrlslot::Focus focus;           // does this module have the controllers?
    float focusWait = 0.f;           // just obtained: LEDs sent after this time
    uint8_t sentGrid[kGridLeds], sentKnob[kKnobLeds], wantGrid[kGridLeds], wantKnob[kKnobLeds];
    int sendCursor = 0, refreshCursor = 0;
    float refreshTimer = 0.f, blink = 0.f;

    Control() {
#if !defined(METAMODULE)
        std::memset(wantGrid, L_OFF, sizeof(wantGrid));     // drawn on the panel
        std::memset(wantKnob, L_OFF, sizeof(wantKnob));
#endif
        for (int i = 0; i < 64; i++) cell[i] = keyTrack[i] = -1;
        for (int t = 0; t < kTracks; t++) patHeld[t] = lastKey[t] = -1;
        for (int f = 0; f < kPerf; f++) perfLock[f] = -1;
        for (int k = 0; k < kKnobs; k++) raw[k] = -1;
        newStep.row = 1;
        resync();
    }

    // ------------------------------------------------------------ helpers
    void message(const char* m) { std::snprintf(msg, sizeof(msg), "%s", m); msgAge = 0.f; }
    int gridView() const {
        if (right[B_LINE]) return V_PLAN;
        if (right[B_TRCK]) return V_TRCK;
        if (right[B_PATT]) return V_PATT;
        if (right[B_KEYS]) return V_KEYS;
        if (right[B_PERF]) return V_PERF;
        return view;
    }
    int cellOf(int pad, int v) const {
        return v == V_TRCK ? selected * kLines + pad % 8 * kPageLines + pad / 8 : (pad % 8) * kLines + linePage * kPageLines + pad / 8;
    }
    // the line of the first pad held (-1: none); its track
    int heldLine() const { return nHeld ? cell[order[0]] % kLines : -1; }
    int heldTrack() const { return nHeld ? cell[order[0]] / kLines : selected; }
    void resetFrac() { for (int k = 0; k < kKnobs; k++) frac[k] = 0.f; }
    void releaseAll() {
        for (int i = 0; i < 64; i++) cell[i] = -1;
        nHeld = 0;
        for (int i = 0; i < 64; i++) { keyUp(i); stepHeld[i] = false; }
        stepFirst = -1;
        for (int t = 0; t < kTracks; t++) patHeld[t] = -1;
        resetFrac();
    }
    // undo: an action begins, then edit() before each pattern it changes
    void begin() { hist.begin(); editKnob = -1; genOn = false; }    // any other edit ends the GEN pass
    void clearHits() { for (int t = 0; t < kTracks; t++) genHits[t] = 0; }
    // patterns replaced from outside (patch loaded, track cleared)
    void forget() {
        releaseAll();
        perfOff();
        hist.clear();
        clearHits();
        genOn = rec = false;
        cursor = 0;
        backStep = 0;
        presetNext = presetAsk = -1;
        seq->pend = nullptr;
        seq->pendDone = false;
    }
    void clearPresets() {
        for (int i = 0; i < kPresets; i++) presetFull[i] = false;
        presetNow = -1;
    }
    bool hitLine(int t, int s) const { return view == V_GEN && genPat[t] == seq->track[t].cur && ((genHits[t] >> s) & 1); }
    Pattern& edit(int t) { hist.touch(*seq, t, seq->track[t].cur); return seq->track[t].p(); }
    int knobPage() const { return view == V_GEN ? (int)PG_GEN : view == V_PERF ? (int)PG_PERF : view == V_PATT ? (int)PG_PATT : view == V_SONG ? (int)PG_SONG : page; }
    void select(int t) {
        if (t == selected) return;
        selected = t;
        resetFrac();
    }
    void showPage(int p) { linePage = clampi(p, 0, kPagesOfLines - 1); }
    void setView(int v) {
        if (v != view) { releaseAll(); genOn = false; clearHits(); perfOff(); }
        if (v == V_GEN && view != V_GEN) genMask = (uint8_t)(1 << selected);
        view = v;
        for (int t = 0; t < kTracks; t++) patHeld[t] = -1;
    }
    void useRight() { for (int b = 0; b < 8; b++) if (right[b]) rightUsed[b] = true; }

    // ------------------------------------------------------------ controllers shared by several modules
    // (CtrlSlot.hpp) after a change of slot: controllers lost = everything held is released, the
    // sequence goes on; controllers obtained = all the LEDs sent again after a short delay
    void focusMoved(bool was) {
        if (focus.here() == was) return;
        out.head = out.tail = 0;
        char b[40];
        if (was) {
            releaseControls();
            std::snprintf(b, sizeof(b), "CONTROLLERS: SLOT %d", focus.active + 1);
        } else {
            focusWait = ctrlslot::kTakeDelay;
            std::snprintf(b, sizeof(b), "CONTROLLERS HERE (SLOT %d)", focus.slot + 1);
        }
        message(b);
    }
    void setSlot(int s) { const bool was = focus.here(); focus.slot = s < 0 ? 0 : s >= ctrlslot::kSlots ? ctrlslot::kSlots - 1 : s; focusMoved(was); }
    void sysexIn(uint8_t b) { const bool was = focus.here(); focus.sysex(b); focusMoved(was); }
    // menu: the knob controller goes to the template of this module, which gets both controllers
    void takeControllers() {
        const bool was = focus.here();
        focus.take();
        focusMoved(was);
        out.push(templateSysex(focus.slot));
        if (was) resync();
    }
    void releaseControls() {
#if !defined(METAMODULE)
        if (ms.any()) { releaseControllers(); return; }    // the mouse holds something: it stays held
#endif
        if (right[B_PERF] && view != V_PERF) perfOff();    // temporary effects
        for (int i = 0; i < 64; i++) perfAt[i] = 0;
        perfUpdate();
        releaseAll();
        for (int b = 0; b < 8; b++) right[b] = topHeld[b] = false;
        for (int a = 0; a < kArrows; a++) arrow[a] = false;
        fillHeld = false;
        copyFrom = presetAsk = -1;
    }

#if !defined(METAMODULE)
#include "SeqTrackerMouse.inc"
#endif

    // ------------------------------------------------------------ MIDI in
    Source midiIn(uint8_t s, uint8_t d1, uint8_t d2) {
        const bool was = focus.here();
        focus.message(s, d1, d2);
        focusMoved(was);
        const Source src = sourceOf(s, focus.slot);
        if (!focus.here() || src == IN_OTHER) {              // the knobs turned for another module: position only
            if ((s & 0xF0) == 0xB0 && (s & 0x0F) >= ctrlslot::kFirstChannel && ctrlslot::knobOf(d1) >= 0) raw[ctrlslot::knobOf(d1)] = d2;
            return IN_OTHER;
        }
        const int type = s & 0xF0;
        const bool on = type == 0x90 && d2 > 0, off = type == 0x80 || (type == 0x90 && d2 == 0);
        if (src == IN_GRID) {
            if (on || off) {
                const int row = d1 >> 4, col = d1 & 15;
                if (row < 8 && col < 8) padIn(row * 8 + col, on);
                else if (row < 8 && col == 8) rightIn(row, on);
            } else if (type == 0xB0 && d1 >= 104 && d1 <= 111) {
                topIn(d1 - 104, d2 > 0);
            }
        } else if (src == IN_KNOBS) {
            if (type == 0xB0) {
                const int k = d1 >= 21 && d1 <= 28 ? d1 - 21 : d1 >= 41 && d1 <= 48 ? 8 + d1 - 41 : -1;
                if (k >= 0) {
                    if (raw[k] >= 0) knob(k, raw[k], d2);
                    raw[k] = d2;
                } else if (d1 >= 114 && d1 <= 117) arrowIn(d1 - 114, d2 > 0);
            } else if (on || off) {
                const int p = d1 >= 9 && d1 <= 12 ? d1 - 9 : d1 >= 25 && d1 <= 28 ? 4 + d1 - 25 : -1;
#include "SeqTrackerKnobPads.inc"
            }
        }
        return src;
    }

    // ------------------------------------------------------------ track buttons (top row)
    void topIn(int t, bool press) {
        const bool other = anyTop();
        topHeld[t] = press;
        if (!press) return;
        char b[40];
        if (right[B_PERF]) {
            seq->track[t].mute = !seq->track[t].mute;
            std::snprintf(b, sizeof(b), "TRACK %d: %s", t + 1, seq->track[t].mute ? "MUTED" : "ON");
            message(b);
        } else if (right[B_CLEAR]) {
            releaseAll();
            begin();
            edit(t).clearLines();
            std::snprintf(b, sizeof(b), "TRACK %d: PATTERN %d CLEARED", t + 1, seq->track[t].cur + 1);
            message(b);
        } else if (right[B_GEN]) {
            begin();
            Pattern& P = edit(t);
            clearHits();
            genPat[t] = seq->track[t].cur;
            genHits[t] = magicFill(P, seq->track[t], t, scaleDef(seq->scale).n, seq->rng);
            select(t);
            genMask = (uint8_t)(1 << t);
            std::snprintf(b, sizeof(b), "TRACK %d: MAGIC", t + 1);
            message(b);
        } else if (gridView() == V_PERF) {
            seq->perf.mask ^= (uint8_t)(1 << t);
            std::snprintf(b, sizeof(b), "TRACK %d: %s", t + 1, (seq->perf.mask >> t) & 1 ? "WITH EFFECTS" : "WITHOUT EFFECTS");
            message(b);
        } else {
            const int v = gridView();
            if ((v == V_TRCK || v == V_KEYS) && t != selected) releaseAll();
            select(t);
            if (view == V_GEN) {                        // several held together: several tracks
                genOn = false;
                genMask = other ? (uint8_t)(genMask | (1 << t)) : (uint8_t)(1 << t);
            }
        }
        useRight();
    }
    bool anyTop() const { for (int t = 0; t < kTracks; t++) if (topHeld[t]) return true; return false; }

    // ------------------------------------------------------------ right column
    void rightIn(int b, bool press) {
        if (press) {
            useRight();
            right[b] = true;
            rightUsed[b] = nHeld > 0;
            rightAt[b] = now;
            presetAsk = -1;
            for (int t = 0; t < kTracks; t++) patHeld[t] = -1;
            if (b <= B_KEYS || b == B_PERF) releaseAll();   // the grid shows something else
            copyFrom = -1;
            return;
        }
        if (!right[b]) return;
        right[b] = false;
        if (b <= B_KEYS || b == B_COPY) releaseAll();
        copyFrom = -1;
        presetAsk = -1;
        if (b == B_PERF && view != V_PERF) perfOff();   // temporary effects
        if (rightUsed[b] || now - rightAt[b] >= kShortPress) return;
        if (b == B_KEYS && view == V_KEYS) setRec(!rec);
        else if (b == B_GEN && view == V_GEN) { gen.seed = seq->rng.next(); generate(); message("NEW DRAW"); }
        else if (b <= B_GEN) { if (b != B_KEYS) rec = false; setView(b); }
        else if (b == B_PERF && view == V_PERF) { perfOff(); message("ALL EFFECTS OFF"); }
        else if (b == B_PERF) { rec = false; setView(V_PERF); }
        else {
            genOn = false;
            releaseAll();
            if (b == B_CLEAR && seq->pend) {            // a preset is waiting for the bar
                seq->pend = nullptr;
                presetNext = -1;
                message("RECALL CANCELLED");
                return;
            }
            const int t = b == B_CLEAR ? hist.undo(*seq) : hist.redo(*seq);
            if (t < 0 && !seq->pend && backStep == (b == B_CLEAR ? 1 : 2)) {   // the last preset recalled
                backStep = 3 - backStep;
                presetNow = -1;
                seq->swapWith(back);
                message(b == B_CLEAR ? "BACK BEFORE THE PRESET" : "PRESET AGAIN");
                hist.clear();
                clearHits();
                return;
            }
            clearHits();
            char m[40];
            if (t < 0) std::snprintf(m, sizeof(m), "NOTHING TO %s", b == B_CLEAR ? "UNDO" : "REDO");
            else std::snprintf(m, sizeof(m), "%s: TRACK %d", b == B_CLEAR ? "UNDO" : "REDO", t + 1);
            message(m);
        }
    }

    // ------------------------------------------------------------ pads
    void padIn(int i, bool press) {
        const int v = gridView();
        if (!press) {
            if (cell[i] >= 0) releaseLine(i);
            keyUp(i);
            if (perfAt[i]) { perfAt[i] = 0; perfUpdate(); }
            if (stepHeld[i]) stepRelease(i);
            for (int t = 0; t < kTracks; t++) if (patHeld[t] == i) { patHeld[t] = -1; if (!patUsed[t]) ask(t, i / 8); }
            return;
        }
        useRight();
        char b[40];
        if (v == V_PLAN) {
            select(i % 8);
            showPage(i / 8);
            cursor = linePage * kPageLines;
            std::snprintf(b, sizeof(b), "LINES %d-%d", linePage * 8 + 1, linePage * 8 + 8);
            message(b);
        } else if (v == V_PATT) {
            pattern(i % 8, i / 8, i);
        } else if (v == V_KEYS) {
            keyDown(i);
        } else if (v == V_PERF) {
            perfPad(i);
        } else if (v == V_SONG) {
            stepPress(i);
        } else if (v == V_PRES) {
            presetPress(i);
        } else if (v == V_GEN) {                        // shows the track, the grid is the result
            select(i % 8);
            genOn = false;
            genMask = (uint8_t)(1 << selected);
        } else if (right[B_TRCK]) {
            const int s = cellOf(i, V_TRCK) % kLines;
            begin();
            edit(selected).last = s;
            std::snprintf(b, sizeof(b), "TRACK %d: LAST LINE %d", selected + 1, s + 1);
            message(b);
        } else {
            pressLine(i, cellOf(i, v));
        }
    }
    // ------------------------------------------------------------ PERF
    void perfPad(int i) {
        const int f = i % 8, r = i / 8;
        char b[40];
        if (right[B_PERF] && view == V_PERF) {
            perfLock[f] = perfLock[f] == r ? -1 : (int8_t)r;
            std::snprintf(b, sizeof(b), "%s: %s %s", perfName(f, true), perfValue(f, r), perfLock[f] < 0 ? "FREE" : "LOCKED");
        } else {
            if (perfLock[f] == r) perfLock[f] = -1;     // free when the pad is released
            perfAt[i] = ++perfCount;
            std::snprintf(b, sizeof(b), "%s: %s", perfName(f, true), perfValue(f, r));
        }
        message(b);
        perfUpdate();
    }
    // of each column: the last pad pressed among those held, else the one locked
    void perfUpdate() {
        for (int f = 0; f < kPerf; f++) {
            int row = perfLock[f];
            long best = 0;
            for (int r = 0; r < kPerfRows; r++) if (perfAt[r * 8 + f] > best) { best = perfAt[r * 8 + f]; row = r; }
            seq->perf.fx[f] = (int8_t)row;
        }
    }
    void perfOff() {
        for (int i = 0; i < 64; i++) perfAt[i] = 0;
        for (int f = 0; f < kPerf; f++) perfLock[f] = -1;
        seq->perf.off();
    }

    void pattern(int t, int k, int pad) {
        char b[40];
        genOn = false;
        if (right[B_PATT] && right[B_COPY]) {           // the eight tracks
            if (copyFrom < 0 || copyKind != CP_ROW) {
                copyFrom = k;
                copyKind = CP_ROW;
                std::snprintf(b, sizeof(b), "COPY ROW %d (ALL TRACKS) TO?", k + 1);
            } else {
                begin();
                for (int i = 0; i < kTracks; i++) { hist.touch(*seq, i, k); seq->copyPattern(i, copyFrom, i, k); }
                std::snprintf(b, sizeof(b), "ROW %d COPIED TO ROW %d", copyFrom + 1, k + 1);
            }
        } else if (right[B_PATT]) {
            seq->launchRow(k);
            std::snprintf(b, sizeof(b), "ALL TRACKS: PATTERN %d", k + 1);
        } else if (right[B_CLEAR]) {
            begin();
            hist.touch(*seq, t, k);
            seq->track[t].pat[k].clear();
            std::snprintf(b, sizeof(b), "TRACK %d: PATTERN %d CLEARED", t + 1, k + 1);
        } else if (right[B_COPY]) {
            if (copyFrom < 0 || copyKind != CP_PATT) {
                copyFrom = t * kPatterns + k;
                copyKind = CP_PATT;
                std::snprintf(b, sizeof(b), "COPY PATTERN %d OF TRACK %d TO?", k + 1, t + 1);
            } else {
                begin();
                hist.touch(*seq, t, k);
                seq->copyPattern(copyFrom / kPatterns, copyFrom % kPatterns, t, k);
                std::snprintf(b, sizeof(b), "COPIED TO PATTERN %d OF TRACK %d", k + 1, t + 1);
            }
        } else {
            select(t);
            if (patHeld[t] >= 0 && patHeld[t] != pad) {
                patUsed[t] = true;
                seq->setTarget(t, patHeld[t] / 8);
                seq->setChain(t, patHeld[t] / 8, k);
                std::snprintf(b, sizeof(b), "TRACK %d: CHAIN %d-%d", t + 1, seq->track[t].chainLo + 1, seq->track[t].chainHi + 1);
            } else {
                patHeld[t] = pad;                       // asked when released
                patUsed[t] = false;
                resetFrac();
                return;
            }
        }
        message(b);
    }
    void ask(int t, int k) {
        char b[40];
        genOn = false;
        seq->clearChain(t);
        seq->setTarget(t, k);
        std::snprintf(b, sizeof(b), "TRACK %d: PATTERN %d", t + 1, k + 1);
        message(b);
    }
    int patOf(int t) const { return patHeld[t] >= 0 ? patHeld[t] / 8 : seq->track[t].cur; }

    // ------------------------------------------------------------ SONG
    void setSong(bool on) {
        seq->setSong(on);
        message(on && !seq->songOn ? "SONG: NO STEP YET" : !on ? "SONG OFF" : seq->running ? "SONG ON: NEXT BAR" : "SONG ON");
    }
    static int stepOf(int pad) { return pad % 8 * 8 + pad / 8; }    // downwards, as the lines of TRCK
    void stepPress(int i) {
        const int s = stepOf(i);
        SongStep& x = seq->song[s];
        char b[40];
        if (right[B_CLEAR]) {
            x = SongStep();
            std::snprintf(b, sizeof(b), "STEP %d CLEARED", s + 1);
        } else if (right[B_COPY]) {
            if (copyFrom < 0 || copyKind != CP_STEP) {
                copyFrom = s;
                copyKind = CP_STEP;
                std::snprintf(b, sizeof(b), "COPY STEP %d TO?", s + 1);
            } else {
                x = seq->song[copyFrom];
                std::snprintf(b, sizeof(b), "COPIED TO STEP %d", s + 1);
            }
        } else {
            stepJust[i] = !x.row;
            stepUsed[i] = false;
            stepHeld[i] = true;
            if (stepFirst < 0) stepFirst = i;
            if (stepJust[i]) x = newStep;
            resetFrac();
            std::snprintf(b, sizeof(b), "STEP %d: PATTERNS %d x%d", s + 1, x.row, x.rep + 1);
        }
        message(b);
    }
    void stepRelease(int i) {
        stepHeld[i] = false;
        if (!stepJust[i] && !stepUsed[i]) seq->song[stepOf(i)] = SongStep();
        if (stepFirst != i) return;
        stepFirst = -1;
        for (int j = 0; j < kSong && stepFirst < 0; j++) if (stepHeld[j]) stepFirst = j;
        resetFrac();
    }

    // ------------------------------------------------------------ PRES
    void presetPress(int i) {
        char b[40];
        if (right[B_COPY] || right[B_CLEAR]) {
            const bool save = right[B_COPY];
            if (presetFull[i] && presetAsk != i) {
                presetAsk = i;
                std::snprintf(b, sizeof(b), save ? "PRESET %d IS FULL: AGAIN = REPLACE" : "PRESET %d: AGAIN = DELETE", i + 1);
            } else if (save) {
                presetAsk = -1;
                seq->capture(preset[i]);
                presetFull[i] = true;
                presetNow = i;
                std::snprintf(b, sizeof(b), "PRESET %d SAVED", i + 1);
            } else {
                std::snprintf(b, sizeof(b), presetFull[i] ? "PRESET %d DELETED" : "PRESET %d IS EMPTY", i + 1);
                presetAsk = -1;
                presetFull[i] = false;
                if (presetNow == i) presetNow = -1;
                if (presetNext == i) { presetNext = -1; seq->pend = nullptr; }
            }
        } else if (!presetFull[i]) {
            std::snprintf(b, sizeof(b), "PRESET %d IS EMPTY", i + 1);
        } else {
            const bool again = presetNext == i;         // before the bar: at once
            back = preset[i];
            backStep = 0;
            presetNext = i;
            seq->recall(&back, !again);
            std::snprintf(b, sizeof(b), seq->pend ? "PRESET %d: NEXT BAR" : "PRESET %d", i + 1);
        }
        message(b);
    }
    // an empty module, the presets stay; UNDO goes back
    void startNew() {
        presetAsk = presetNext = -1;
        backStep = 0;
        back.clear();
        seq->recall(&back, true);
        message(seq->pend ? "ALL CLEARED AT THE NEXT BAR" : "ALL CLEARED (UNDO = BACK)");
    }
    // the engine has loaded the preset: `back` holds what was there
    void recalled() {
        releaseAll();
        hist.clear();
        clearHits();
        genOn = false;
        editKnob = -1;
        presetNow = presetNext;
        presetNext = -1;
        backStep = 1;
    }
    void pressLine(int i, int c) {
        const int t = c / kLines, s = c % kLines;
        Line& l = seq->track[t].p().line[s];
        char b[40];
        if (right[B_CLEAR]) {
            begin();
            edit(t).line[s] = Line();
            std::snprintf(b, sizeof(b), "TRACK %d: LINE %d CLEARED", t + 1, s + 1);
            message(b);
            return;
        }
        if (right[B_COPY]) {
            if (copyFrom < 0 || copyKind != CP_LINE) {
                copyFrom = c;
                copyKind = CP_LINE;
                std::snprintf(b, sizeof(b), "COPY LINE %d OF TRACK %d TO?", s + 1, t + 1);
            } else {
                const Line from = seq->track[copyFrom / kLines].p().line[copyFrom % kLines];
                begin();
                edit(t).line[s] = from;
                std::snprintf(b, sizeof(b), "COPIED TO LINE %d OF TRACK %d", s + 1, t + 1);
            }
            message(b);
            return;
        }
        if (cell[i] >= 0) return;
        select(t);
        showPage(s / kPageLines);
        justOn[i] = l.empty();
        used[i] = false;
        if (nHeld == 0) begin();                        // one action until the last pad is released
        if (justOn[i]) {
            edit(t);
            seq->put(t, s);
            if (s > seq->track[t].p().last) {
                std::snprintf(b, sizeof(b), "AFTER THE LAST LINE (%d)", seq->track[t].p().last + 1);
                message(b);
            }
        }
        seq->hear(t, l);
        cell[i] = c;
        order[nHeld++] = i;
        resetFrac();
    }
    void releaseLine(int i) {
        if (!justOn[i] && !used[i]) edit(cell[i] / kLines).line[cell[i] % kLines] = Line();
        cell[i] = -1;
        int k = 0;
        for (int j = 0; j < nHeld; j++) if (order[j] != i) order[k++] = order[j];
        nHeld = k;
        resetFrac();
    }

    // ------------------------------------------------------------ arrows, knobs
    void arrowIn(int a, bool press) {
        arrow[a] = press;
        if (!press) return;
        if (a == AR_UP) {
            if (stepFirst >= 0) {                       // SONG: from the step held
                for (int i = 0; i < kSong; i++) if (stepHeld[i]) stepUsed[i] = true;
                seq->songGo(stepOf(stepFirst));
                char b[40];
                std::snprintf(b, sizeof(b), seq->running ? "SONG FROM STEP %d: NEXT BAR" : "SONG FROM STEP %d", stepOf(stepFirst) + 1);
                message(b);
                if (seq->running) return;
            }
            togglePlay = true;
        } else if (a == AR_LEFT || a == AR_RIGHT) {
            if (arrow[a == AR_LEFT ? AR_RIGHT : AR_LEFT]) {     // both: FOLW, the first one is taken back
                showPage(arrowPage);
                octave = arrowOct;
                seq->follow = !seq->follow;
                message(seq->follow ? "PAGE FOLLOWS THE PLAYBACK" : "PAGE STAYS");
                return;
            }
            arrowPage = linePage;
            arrowOct = octave;
            if (nHeld && gridView() == V_LINE) return;  // the lines held stay on the grid
            if (gridView() == V_KEYS) {
                octave = clampi(octave + (a == AR_LEFT ? -1 : 1), -3, 3);
                char b[24];
                std::snprintf(b, sizeof(b), "KEYS: OCTAVE %+d", octave);
                message(b);
                return;
            }
            showPage(linePage + (a == AR_LEFT ? -1 : 1));
        }
    }
    // Value scaling (see SeqFMControl.hpp): the range left on the value's side is spread over the
    // travel left on the knob's side, no jump and no dead zone.
    static float scaled(float v, int n, int r0, int r1) {
        const float top = (float)(n - 1);
        if (r1 > r0) return v + (top - v) * (float)(r1 - r0) / (float)(127 - r0);
        return v - v * (float)(r0 - r1) / (float)r0;
    }
    // ... or dragged with the mouse (VCV Rack): the value follows, r0 and r1 are not used
    float moved(float v, int n, int r0, int r1) const {
#if !defined(METAMODULE)
        if (ms.turning) {
            const float x = v + ms.delta * (float)(n - 1);
            return x < 0.f ? 0.f : x > (float)(n - 1) ? (float)(n - 1) : x;
        }
#endif
        return scaled(v, n, r0, r1);
    }
    // line and track a knob acts on (line -1: values of the new lines)
    int knobLine(int p) const { return isLineParam(p) ? heldLine() : -1; }
    int trackOf(int k) const { return knobPage() == PG_ROW || knobPage() == PG_PERF || knobPage() == PG_PATT ? k % 8 : knobPage() == PG_LINE ? heldTrack() : selected; }

    // ------------------------------------------------------------ parameters (those kept here, then Seq)
    int count(int p, int t, int s) const {
        if (p == P_GDENS) return Gen::densCount(gen.where);
        if (p == P_GLOW || p == P_GHIGH) return genCount(gen.slot(seq->track[selected].type()));
        return seq->count(p, t, &seq->lineRef(t, s));
    }
    int get(int p, int t, int s) const {
        const int sl = gen.slot(seq->track[selected].type());
        switch (p) {
            case P_STEP: return step;
            case P_QUAN: return quan;
            case P_GWHER: return gen.where;
            case P_GDENS: return gen.dens[gen.where];
            case P_GROT: return gen.rot;
            case P_GWHAT: return gen.what;
            case P_GHOW: return gen.how;
            case P_GLOW: return gen.low[sl];
            case P_GHIGH: return gen.high[sl];
            case P_GCMD: return gen.cmd;
            case P_GSPAN: return gen.span;
            case P_GREPL: return gen.repl;
            case P_REP: return seq->track[t].pat[patOf(t)].rep;
            case P_PLAST: return seq->track[t].pat[patOf(t)].last;
            case P_SROW: return (stepFirst >= 0 && seq->song[stepOf(stepFirst)].row ? seq->song[stepOf(stepFirst)].row : newStep.row) - 1;
            case P_SREP: return stepFirst >= 0 ? seq->song[stepOf(stepFirst)].rep : newStep.rep;
            case P_SONG: return seq->songOn;
            default: return seq->get(p, t, s);
        }
    }
    void setGen(int p, int v) {
        const int sl = gen.slot(seq->track[selected].type());
        switch (p) {
            case P_GWHER: gen.where = v; break;
            case P_GDENS: gen.dens[gen.where] = v; break;
            case P_GROT: gen.rot = v; break;
            case P_GWHAT: gen.what = v; genOn = false; return;   // the pass is kept, the next knob starts another
            case P_GHOW: gen.how = v; break;
            case P_GLOW: gen.low[sl] = v; break;
            case P_GHIGH: gen.high[sl] = v; break;
            case P_GCMD: gen.cmd = v; if (gen.what < GT_FX1) return; break;
            case P_GSPAN: gen.span = v; break;
            case P_GREPL: gen.repl = v; break;
            default: return;
        }
        generate();
    }
    void format(int p, int t, int s, char* b, size_t n) const {
        static const char* where[] = {"RAND", "EUCL", "EVRY", "BLCK", "EMPT", "FULL"};
        static const char* what[] = {"NOTE", "VEL", "LEN", "PROB", "FX1", "FX2"};
        static const char* how[] = {"CNST", "RAMP", "TRI", "RAND", "WALK"};
        if (p >= P_REP) { formatParam(p, get(p, t, s), b, n); return; }
        if (!isGenParam(p) && p != P_STEP && p != P_QUAN) { seq->format(p, t, s, b, n); return; }
        const int v = get(p, t, s), sl = gen.slot(seq->track[selected].type());
        if (p == P_GWHER) std::snprintf(b, n, "%s", where[v]);
        else if (p == P_GWHAT) std::snprintf(b, n, "%s", v <= GT_LEN ? paramName(P_NOTE + v, seq->track[selected].type()) : what[v]);
        else if (p == P_GHOW) std::snprintf(b, n, "%s", how[v]);
        else if (p == P_GSPAN) std::snprintf(b, n, "%s", v ? "PATT" : "PAGE");
        else if (p == P_GCMD) { if (v) cmdName(v, b, n); else std::snprintf(b, n, "ANY"); }
        else if (p == P_GLOW || p == P_GHIGH) {
            if (sl == GT_NOTE) noteName(seq->semis(v - kDegMax), b, n);
            else if (sl == GT_LEN) formatParam(P_LEN, v, b, n);
            else if (sl == GT_MODX && seq->track[selected].set[P_RNGX] == RG_BI5) std::snprintf(b, n, "%d", v - 64);
            else std::snprintf(b, n, "%d", v);
        } else formatParam(p, v, b, n);
    }

    // ------------------------------------------------------------ GEN
    void generate() {
        if (!genOn) {
            begin();
            for (int t = 0; t < kTracks; t++) {
                genHits[t] = 0;
                if (!((genMask >> t) & 1)) continue;
                genPat[t] = seq->track[t].cur;
                genBase[t] = edit(t);
            }
            genOn = true;
        }
        for (int t = 0; t < kTracks; t++) {
            if (!((genMask >> t) & 1)) continue;
            Pattern& P = seq->track[t].pat[genPat[t]];
            const int a = gen.span ? 0 : linePage * kPageLines;
            P = genBase[t];
            genHits[t] = gen.apply(P, seq->track[t], t, a, gen.span ? P.last : a + kPageLines - 1);
        }
    }

    // ------------------------------------------------------------ KEYS
    void setRec(bool on) {
        rec = on;
        begin();
        cursor = linePage * kPageLines;
        message(on ? (seq->running ? "RECORDING" : "STEP RECORDING") : "REC OFF");
    }
    // degree of a pad: +1 per column, about a fourth per row, an octave under the root at bottom left
    int keyDegree(int i) const {
        const int n = scaleDef(seq->scale).n;
        return i % 8 + (5 * n + 6) / 12 * (7 - i / 8) - n + octave * n;
    }
    // line of a pad: NOTE = scale, DRUM = velocity by row, MOD = 64 values from bottom left
    Line keyLine(int i) const {
        const Track& T = seq->track[selected];
        Line l = T.fresh;
        if (T.type() == TT_NOTE) l.note = noteOfDegree(keyDegree(i));
        else if (T.type() == TT_DRUM) { l.note = kNoteZero; l.vel = (uint8_t)(127 - 16 * (i / 8)); }
        else l.note = (uint8_t)(N_FIRST + ((7 - i / 8) * 8 + i % 8) * 127 / 63);
        return l;
    }
    void keyDown(int i) {
        const int t = selected;
        if (rec && right[B_CLEAR]) {                    // rest
            if (!seq->running) { begin(); edit(t).line[cursor] = Line(); moveCursor(); }
            return;
        }
        Line l = keyLine(i);
        seq->track[t].fresh.note = l.note;
        keyTrack[i] = t;
        lastKey[t] = i;
        int s = -1, delay = 0;
        if (rec) {
            if (seq->running) s = seq->recordLine(t, quan != 0, delay);
            else { begin(); s = cursor; }
        }
        seq->play(t, l);
        if (s < 0) return;
        if (delay > 0)
            for (int f = 0; f < kFx; f++)
                if (l.cmd[f] == C_NONE) { l.cmd[f] = C_DLY; l.val[f] = (uint8_t)delay; break; }
        edit(t).line[s] = l;
        if (seq->running) {
            recNote[i].track = t; recNote[i].pat = seq->track[t].cur; recNote[i].line = s; recNote[i].t0 = seq->t;
        } else moveCursor();
    }
    void moveCursor() {
        const int n = seq->track[selected].p().last + 1;
        cursor = (cursor + step) % n;
        showPage(cursor / kPageLines);
    }
    void keyUp(int i) {
        const int t = keyTrack[i];
        if (t < 0) return;
        keyTrack[i] = -1;
        if (lastKey[t] == i) { lastKey[t] = -1; seq->keyOff(t); }
        RecNote& r = recNote[i];
        if (r.track >= 0 && seq->running && seq->t >= r.t0)      // LEN = time held
            seq->track[r.track].pat[r.pat].line[r.line].len = (uint8_t)Seq::lenIndexFor((seq->t - r.t0) / seq->track[r.track].L);
        r.track = -1;
    }

    void knob(int k, int r0, int r1) {
        const int p = knobParam(knobPage(), k);
        lastKnob = k;
        lastKnobAge = 0.f;
        if (p < 0 || r0 == r1) return;
        const int t = trackOf(k), s = knobLine(p);
        if (p == P_LEN && !usesLen(seq->track[t].type())) { for (int j = 0; j < nHeld; j++) used[order[j]] = true; return; }
        const bool all = arrow[AR_DOWN] && isLineParam(p);
        const int ref = all ? -1 : s;
        const int n = count(p, t, ref);
        if (n < 2) return;
        const int cur = get(p, t, ref);
        const float nf = moved(cur + frac[k], n, r0, r1);
        const int nv = clampi((int)std::floor(nf + 0.5f), 0, n - 1);
        frac[k] = nf - nv;
        if (frac[k] > 0.5f || frac[k] < -0.5f) frac[k] = 0.f;
        if (nv == cur) return;
        if (isGenParam(p)) { setGen(p, nv); return; }
        if (p == P_STEP) { step = nv; return; }
        if (p == P_QUAN) { quan = nv; return; }
        if (p == P_SONG) { setSong(nv != 0); return; }
        if (p == P_SROW || p == P_SREP) {               // the steps held, else the new ones
            if (p == P_SROW) newStep.row = (uint8_t)(nv + 1);
            else newStep.rep = (uint8_t)nv;
            for (int i = 0; i < kSong; i++) {
                if (!stepHeld[i]) continue;
                stepUsed[i] = true;
                SongStep& x = seq->song[stepOf(i)];
                if (p == P_SROW || !x.row) x.row = newStep.row;
                if (p == P_SREP) x.rep = (uint8_t)nv;
            }
            return;
        }
        if ((all || p == P_LAST || p == P_REP || p == P_PLAST) && (editKnob != k || editAge > 1.f)) {   // a turn of the knob = an action
            begin();
            editKnob = k;
        }
        editAge = 0.f;
        if (p == P_REP || p == P_PLAST) {
            const int x = patOf(t);
            hist.touch(*seq, t, x);
            if (p == P_REP) seq->track[t].pat[x].rep = nv;
            else seq->track[t].pat[x].last = nv;
            patUsed[t] = true;
            return;
        }
        if (all || p == P_LAST || s >= 0) edit(t);
        if (all) { spread(t, p, nv); return; }
        seq->set(p, t, nv, s);
        if (s < 0) return;
        if (knobPage() == PG_ROW) {                     // the row of the pad held, on any track
            for (int j = 0; j < nHeld; j++) used[order[j]] = true;
        } else {
            for (int j = 0; j < nHeld; j++) {
                const int c = cell[order[j]], ct = c / kLines, cs = c % kLines;
                used[order[j]] = true;
                if (j == 0) continue;
                edit(ct);
                // commands: the same one on every line held; values: the same change
                const bool same = p == P_CMD1 || p == P_CMD2;
                seq->set(p, ct, same ? nv : seq->get(p, ct, cs) + nv - cur, cs);
            }
        }
        const Line& l = seq->lineRef(t, s);
        if (p == P_NOTE) {
            if (l.note >= N_FIRST) seq->track[t].fresh.note = l.note;   // the next line takes this note
            seq->hear(t, l);
        }
    }
    // DOWN held: the value for the new lines and on all the filled lines of the pattern
    void spread(int t, int p, int v) {
        seq->set(p, t, v);
        Pattern& P = seq->track[t].p();
        for (int s = 0; s < kLines; s++) {
            Line& l = P.line[s];
            if (l.empty()) continue;
            if (p == P_NOTE && l.note < N_FIRST) continue;
            if (p == P_VAL1 || p == P_VAL2) {           // only where the command is the same
                const int i = p == P_VAL2;
                if (l.cmd[i] != seq->track[t].fresh.cmd[i]) continue;
            }
            seq->set(p, t, v, s);
        }
        for (int j = 0; j < nHeld; j++) used[order[j]] = true;
        char b[40];
        std::snprintf(b, sizeof(b), "TRACK %d, ALL LINES: %s", t + 1, paramName(p, seq->track[t].type()));
        message(b);
    }

    // ------------------------------------------------------------ time, LEDs
    void tick(float dt) {
        const bool was = focus.here();
        focus.poll();
        focusMoved(was);
        now += dt;
        seq->recording = rec;
        if (seq->pendDone) { seq->pendDone = false; recalled(); }
        msgAge += dt;
        lastKnobAge += dt;
        editAge += dt;
        if (cursor > seq->track[selected].p().last) cursor = 0;
        blink += dt;
        if (blink >= 0.25f) blink -= 0.25f;
        for (int t = 0; t < kTracks; t++) {
            if (flash[t] > 0.f) flash[t] -= dt;
            if ((seq->fired >> t) & 1) flash[t] = 0.08f;
        }
        seq->fired = 0;
        const int pos = seq->track[selected].played;
        if (seq->follow && seq->running && pos >= 0 && nHeld == 0) showPage(pos / kPageLines);
        for (int n = 0; n < 2; n++) {                   // is a pattern empty? a few per tick
            patFull[patScan / kPatterns][patScan % kPatterns] = !seq->track[patScan / kPatterns].pat[patScan % kPatterns].empty();
            patScan = (patScan + 1) % (kTracks * kPatterns);
        }
        refreshTimer += dt;
#if !defined(METAMODULE)
        mouseSync();
#endif
        computeLeds();
        if (!focus.here()) return;
        if (focusWait > 0.f) {
            focusWait -= dt;
            if (focusWait > 0.f) return;
            resync();
        }
        sendLeds();
    }
    void resync() {
        std::memset(sentGrid, 0xFF, sizeof(sentGrid));
        std::memset(sentKnob, 0xFF, sizeof(sentKnob));
        if (!focus.here()) return;
        out.push(msg3(IN_GRID, 0xB0 | kGridChannel, 0, 0));
        out.push(msg3(IN_KNOBS, 0xB0 | focus.channel(), 0, 0));
    }
    uint8_t lineColour(int t, int s) const {
        const Track& T = seq->track[t];
        const Line& l = T.p().line[s];
        if (seq->running && T.played == s && T.playedPat == T.cur) return l.empty() ? L_RED_LOW : L_RED_MID;   // discreet on the empty lines
        if (s > T.p().last || l.empty()) return L_OFF;
        if (l.hasCmd()) return L_AMBER;
        if (l.note == N_OFF) return L_AMBER_LOW;
        return l.prob < 100 ? L_GREEN_LOW : L_GREEN;
    }
    // plan: the 8 lines of page p of track t
    uint8_t planColour(int t, int p) const {
        const Track& T = seq->track[t];
        bool full = false;
        for (int s = p * 8; s < p * 8 + 8 && !full; s++) full = !T.p().line[s].empty();
        if (seq->running && T.played >= 0 && T.played / 8 == p) return full ? L_RED_MID : L_RED_LOW;
        if (p * 8 > T.p().last) return L_OFF;
        if (p == linePage) return full ? L_AMBER : L_AMBER_LOW;
        return full ? L_GREEN : L_GREEN_LOW;
    }
    void computeLeds() {
        const bool on = blink < 0.125f;
        const int v = gridView();
        for (int i = 0; i < 64; i++) {
            const int t = i % 8, r = i / 8;
            uint8_t c;
            if (v == V_PLAN) c = planColour(t, r);
            else if (v == V_PATT) {
                const Track& T = seq->track[t];
                if (copyFrom >= 0 && (copyKind == CP_PATT ? copyFrom == t * kPatterns + r : copyKind == CP_ROW && copyFrom == r)) c = on ? L_RED : L_OFF;
                else if (patHeld[t] == i) c = L_RED;
                else if (T.cur == r) c = T.target == r || on ? L_GREEN : L_OFF;
                else if (T.target == r) c = on ? L_AMBER : L_OFF;
                else if (T.chained() && r >= T.chainLo && r <= T.chainHi) c = L_GREEN_LOW;
                else c = patFull[t][r] ? L_AMBER_LOW : L_OFF;
            } else if (v == V_SONG) {
                const int s = stepOf(i);
                c = !seq->song[s].row ? L_OFF : seq->songOn ? L_GREEN : L_GREEN_LOW;
                if (seq->songStep == s) c = L_RED_MID;
                if (stepHeld[i]) c = L_RED;
                if (copyFrom == s && copyKind == CP_STEP) c = on ? L_RED : L_OFF;
            } else if (v == V_PRES) {
                c = presetAsk == i ? (on ? L_RED : L_OFF) : presetNext == i ? (on ? L_AMBER : L_OFF) : presetNow == i ? L_AMBER : presetFull[i] ? L_GREEN : L_OFF;
            } else if (v == V_PERF) {
                c = seq->perf.fx[t] == r ? (perfAt[i] ? L_AMBER : L_RED_MID) : perfLock[t] == r ? L_RED_LOW : t & 1 ? L_AMBER_LOW : L_GREEN_LOW;
            } else if (v == V_KEYS) {
                const Track& T = seq->track[selected];
                if (keyTrack[i] >= 0) c = L_RED;
                else if (T.type() == TT_NOTE) c = posMod(keyDegree(i), scaleDef(seq->scale).n) == 0 ? L_AMBER : L_GREEN_LOW;
                else c = T.type() == TT_DRUM ? (r < 3 ? L_AMBER : r < 6 ? L_GREEN : L_GREEN_LOW) : (r + t) % 2 ? L_GREEN_LOW : L_AMBER_LOW;
            } else {
                const int x = cellOf(i, v);
                c = lineColour(x / kLines, x % kLines);
                if (right[B_TRCK] && x % kLines == seq->track[selected].p().last) c = L_AMBER_LOW;
                if (cell[i] >= 0) c = L_RED;
                if (copyFrom == x && copyKind == CP_LINE) c = on ? L_RED : L_OFF;
            }
            wantGrid[i] = c;
        }
        for (int b = 0; b < 8; b++) {
            uint8_t c = L_GREEN_LOW;
            if (b <= B_PERF && view == b) c = b == B_KEYS && rec ? (seq->running && !on ? L_OFF : L_RED) : L_AMBER;
            if (right[b]) c = b == B_CLEAR ? L_RED : L_AMBER;
            wantGrid[64 + b] = c;
        }
        for (int t = 0; t < kTracks; t++) {
            const Track& T = seq->track[t];
            if (view == V_GEN && ((genMask >> t) & 1)) wantGrid[72 + t] = T.mute ? L_RED : L_AMBER;
            else if (v == V_PERF) {
                const bool in = (seq->perf.mask >> t) & 1;
                wantGrid[72 + t] = T.mute ? (in ? L_RED : L_RED_LOW) : flash[t] > 0.f ? L_AMBER : in ? L_GREEN : L_OFF;
            } else wantGrid[72 + t] = T.mute ? (t == selected ? L_RED : L_RED_LOW) : flash[t] > 0.f ? L_AMBER : t == selected ? L_GREEN : L_OFF;
        }
        for (int p = 0; p < 8; p++) wantKnob[p] = p >= kPages ? L_OFF : p == knobPage() && view != V_PRES ? L_AMBER : L_GREEN_LOW;
        wantKnob[kSongPad] = seq->songOn ? (on ? L_GREEN : view == V_SONG ? L_AMBER : L_OFF) :   // on: blinks in every view
            view == V_SONG ? L_AMBER : L_GREEN_LOW;
        wantKnob[kFillPad] = seq->fill ? L_AMBER : L_GREEN_LOW;
        wantKnob[kPresetPad] = presetAsk == kAskNew ? (on ? L_RED : L_OFF) : view == V_PRES ? L_AMBER : L_GREEN_LOW;
        wantKnob[8 + AR_UP] = seq->running ? L_GREEN : L_OFF;
        for (int a = AR_DOWN; a <= AR_RIGHT; a++) wantKnob[8 + a] = arrow[a] ? L_RED : a != AR_DOWN && seq->follow ? L_GREEN : L_OFF;   // left + right lit: FOLW
    }
    Out ledMessage(bool knobs, int i, uint8_t c) const {
        if (knobs) {
            if (i < 8) return msg3(IN_KNOBS, 0x90 | focus.channel(), (uint8_t)(i < 4 ? 9 + i : 21 + i), c);
            return msg3(IN_KNOBS, 0xB0 | focus.channel(), (uint8_t)(106 + i), c);
        }
        if (i < 64) return msg3(IN_GRID, 0x90 | kGridChannel, (uint8_t)(16 * (i / 8) + i % 8), c);
        if (i < 72) return msg3(IN_GRID, 0x90 | kGridChannel, (uint8_t)(16 * (i - 64) + 8), c);
        return msg3(IN_GRID, 0xB0 | kGridChannel, (uint8_t)(32 + i), c);
    }
    void sendLeds() {
        const int total = kGridLeds + kKnobLeds;
        int sent = 0;
        for (int n = 0; n < total && sent < kMaxLedsPerTick; n++) {
            const int i = (sendCursor + n) % total;
            const bool knobs = i >= kGridLeds;
            const int j = knobs ? i - kGridLeds : i;
            uint8_t& s = knobs ? sentKnob[j] : sentGrid[j];
            const uint8_t w = knobs ? wantKnob[j] : wantGrid[j];
            if (s == w) continue;
            if (!out.push(ledMessage(knobs, j, w))) return;
            s = w;
            sent++;
            sendCursor = (i + 1) % total;
        }
        if (refreshTimer >= kRefreshPeriod) {
            refreshTimer = 0.f;
            refreshCursor = (refreshCursor + 1) % kGridLeds;
            if (sentGrid[refreshCursor] != 0xFF) out.push(ledMessage(false, refreshCursor, sentGrid[refreshCursor]));
            const int k = refreshCursor % kKnobLeds;
            if (sentKnob[k] != 0xFF) out.push(ledMessage(true, k, sentKnob[k]));
        }
    }
};

}  // namespace trk
