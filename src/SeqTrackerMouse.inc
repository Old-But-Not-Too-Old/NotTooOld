// Mouse and computer keyboard on the controls of SeqTracker (VCV Rack only), included INSIDE
// trk::Control: the same gestures as the two MIDI controllers, whoever has them (CtrlSlot.hpp).
// Same principles and same events as SeqMouse.inc (SeqFM, SeqTwine, SeqSampler), other gestures:
//   - left click = press and release; right click = held until the next click (latch);
//   - what the mouse holds stays held when the MIDI controllers leave for another module;
//   - letting go of a latch only lets go: no line erased, no pattern asked, no undo;
//   - a knob cell dragged goes through knob(), with a change of value instead of two CC values.
// No Rack dependency; tested by tests/SeqTracker_test.cpp.

enum MouseWhat : uint8_t { MW_NONE, MW_PAD, MW_LETTER, MW_TOP, MW_PAGE, MW_ARROW,   // can be held; LETTER: right column, PAGE: pads of the knob controller
                           MW_TRACK, MW_MUTE, MW_CELL };
enum MouseAct : uint8_t { MA_DOWN, MA_UP, MA_HOLD, MA_KEY_DOWN, MA_KEY_UP, MA_START, MA_MOVE, MA_DEFAULT, MA_RELEASE_ALL };
struct MouseEvent { uint8_t what, act; int16_t i; float v; };

struct Mouse {
    bool pad[64] = {}, letter[8] = {}, top[8] = {}, page[8] = {}, arrow[kArrows] = {};   // held by the mouse
    uint8_t downWhat = MW_NONE;      // pressed with the left button, not released yet
    int downI = 0;
    bool turning = false;            // knob() called by the mouse
    float delta = 0.f;               // ... change, 1 = the whole range
    bool* flag(int what, int i) {
        if (i < 0) return nullptr;
        switch (what) {
            case MW_PAD: return i < 64 ? &pad[i] : nullptr;
            case MW_LETTER: return i < 8 ? &letter[i] : nullptr;
            case MW_TOP: return i < 8 ? &top[i] : nullptr;
            case MW_PAGE: return i < 8 ? &page[i] : nullptr;
            case MW_ARROW: return i < kArrows ? &arrow[i] : nullptr;
        }
        return nullptr;
    }
    bool any() const {
        for (bool b : pad) if (b) return true;
        for (int i = 0; i < 8; i++) if (letter[i] || top[i] || page[i]) return true;
        for (bool b : arrow) if (b) return true;
        return false;
    }
};
Mouse ms;

// does the module hold this pad? (some presses act at once and hold nothing)
bool padHeld(int i) const { return cell[i] >= 0 || keyTrack[i] >= 0 || perfAt[i] || stepHeld[i] || patHeld[i % 8] == i; }

// releaseControls() while the mouse holds something: all but what it holds
void releaseControllers() {
    bool shown = false;                                 // a view shown only while its button was held
    for (int b = 0; b < 8; b++) if (right[b] && !ms.letter[b] && (b <= B_KEYS || b == B_PERF)) shown = true;
    if (right[B_PERF] && !ms.letter[B_PERF] && view != V_PERF) perfOff();
    if (shown) releaseAll();
    int n = 0;
    for (int j = 0; j < nHeld; j++) {
        if (ms.pad[order[j]]) order[n++] = order[j];
        else cell[order[j]] = -1;
    }
    nHeld = n;
    stepFirst = -1;
    for (int i = 0; i < 64; i++) {
        if (!ms.pad[i]) { keyUp(i); stepHeld[i] = false; perfAt[i] = 0; }
        if (stepHeld[i] && stepFirst < 0) stepFirst = i;
    }
    perfUpdate();
    for (int t = 0; t < kTracks; t++) if (patHeld[t] >= 0 && !ms.pad[patHeld[t]]) patHeld[t] = -1;
    for (int b = 0; b < 8; b++) { right[b] = ms.letter[b]; topHeld[b] = ms.top[b]; }
    for (int a = 0; a < kArrows; a++) arrow[a] = ms.arrow[a];
    fillHeld = ms.page[kFillPad];
    if (!right[B_COPY]) copyFrom = -1;
    presetAsk = -1;
    resetFrac();
}

void knobPad(int p, bool on) {
    const bool off = !on;
#include "SeqTrackerKnobPads.inc"
}
// lines, steps and patterns held by the mouse are let go (another button is pressed)
void mouseDropPads() {
    for (int i = 0; i < 64; i++) if (ms.pad[i] && !perfAt[i]) mouseRelease(MW_PAD, i, false);
}
void mousePress(int what, int i) {
    switch (what) {
        case MW_PAD: padIn(i, true); break;
        case MW_LETTER: mouseDropPads(); rightIn(i, true); break;
        case MW_TOP: topIn(i, true); break;
        case MW_PAGE: knobPad(i, true); break;
        case MW_ARROW:
            arrowIn(i, true);
            // LEFT held + RIGHT (page follows the playback): both are let go
            if (i == AR_LEFT || i == AR_RIGHT) mouseRelease(MW_ARROW, AR_LEFT + AR_RIGHT - i, false);
            break;
    }
}
// click: a short press, however long the button stayed down; else the end of a hold
void mouseRelease(int what, int i, bool click, bool key = false) {
    bool* f = ms.flag(what, i);
    if (!f || !*f) return;
    *f = false;
    switch (what) {
        case MW_PAD:
            if (!click) {
                used[i] = stepUsed[i] = true;
                if (patHeld[i % 8] == i) patUsed[i % 8] = true;
            }
            padIn(i, false);
            break;
        case MW_LETTER:
            if (click) rightAt[i] = now;
            else if (!key) rightUsed[i] = true;
            rightIn(i, false);
            break;
        case MW_TOP: topIn(i, false); break;
        case MW_PAGE: knobPad(i, false); break;
        case MW_ARROW: arrowIn(i, false); break;
    }
}
void mouseReleaseAll() {
    for (int i = 0; i < 64; i++) mouseRelease(MW_PAD, i, false);
    for (int i = 0; i < 8; i++) {
        mouseRelease(MW_LETTER, i, false);
        mouseRelease(MW_TOP, i, false);
        mouseRelease(MW_PAGE, i, false);
    }
    for (int i = 0; i < kArrows; i++) mouseRelease(MW_ARROW, i, false);
    ms.downWhat = MW_NONE;
}
// what was held is forgotten when the module let it go by itself (view changed, preset loaded), or
// when the same button was released on the controllers
void mouseSync() {
    for (int i = 0; i < 64; i++) if (ms.pad[i] && !padHeld(i)) ms.pad[i] = false;
    for (int i = 0; i < 8; i++) {
        if (!right[i]) ms.letter[i] = false;
        if (!topHeld[i]) ms.top[i] = false;
    }
    for (int a = 0; a < kArrows; a++) if (!arrow[a]) ms.arrow[a] = false;
    if (!fillHeld) ms.page[kFillPad] = false;
}

// track button beside the screen: selects the track, whatever is held
void mouseTrack(int t) {
    const int v = gridView();
    if ((v == V_TRCK || v == V_KEYS) && t != selected) { mouseDropPads(); releaseAll(); }
    select(t);
    if (view == V_GEN) { genOn = false; genMask = (uint8_t)(1 << t); }
}

void mouse(const MouseEvent& e) {
    bool* f = ms.flag(e.what, e.i);
    const bool track = e.i >= 0 && e.i < kTracks, cellOk = e.i >= 0 && e.i < kKnobs;
    mouseSync();
    switch (e.act) {
        case MA_DOWN:
        case MA_HOLD: {
            if (e.what == MW_TRACK && track) { mouseTrack(e.i); break; }
            if (e.what == MW_MUTE && track) {
                char b[24];
                seq->track[e.i].mute = !seq->track[e.i].mute;
                std::snprintf(b, sizeof(b), "TRACK %d: %s", e.i + 1, seq->track[e.i].mute ? "MUTED" : "ON");
                message(b);
                break;
            }
            if (!f) break;
            if (*f) { mouseRelease(e.what, e.i, false); break; }
            // held for nothing: PLAY, pads of the knob controller but FILL
            const bool once = e.act == MA_HOLD && ((e.what == MW_ARROW && e.i == AR_UP) || (e.what == MW_PAGE && e.i != kFillPad));
            // another view chosen: the one held is let go first
            if (e.act == MA_DOWN && e.what == MW_LETTER && e.i <= B_PERF)
                for (int b = 0; b <= B_PERF; b++) mouseRelease(MW_LETTER, b, false);
            *f = true;
            mousePress(e.what, e.i);
            if (once) { mouseRelease(e.what, e.i, true); break; }
            if (e.act == MA_DOWN) { ms.downWhat = e.what; ms.downI = e.i; }
            break;
        }
        case MA_UP:
            if (ms.downWhat != MW_NONE) mouseRelease(ms.downWhat, ms.downI, true);
            ms.downWhat = MW_NONE;
            break;
        case MA_KEY_DOWN:
            if (f && !*f) { *f = true; mousePress(e.what, e.i); }
            break;
        case MA_KEY_UP: mouseRelease(e.what, e.i, false, true); break;
        case MA_START:
            if (cellOk) { frac[e.i] = 0.f; lastKnob = e.i; lastKnobAge = 0.f; }
            break;
        case MA_MOVE: if (cellOk) mouseTurn(e.i, e.v); break;
        case MA_DEFAULT: if (cellOk) mouseDefault(e.i); break;
        case MA_RELEASE_ALL: mouseReleaseAll(); break;
    }
    mouseSync();
}
void mouseTurn(int k, float delta) {
    ms.turning = true;
    ms.delta = delta;
    knob(k, 0, 1);
    ms.turning = false;
}
// double click on a knob cell: the default value (none for the note, the density and range of GEN)
void mouseDefault(int k) {
    const int p = knobParam(knobPage(), k);
    if (p < 0 || p == P_NOTE || p == P_GDENS || p == P_GLOW || p == P_GHIGH) return;
    const int t = trackOf(k), s = arrow[AR_DOWN] && isLineParam(p) ? -1 : knobLine(p);
    const int n = count(p, t, s);
    int d = def(p).def;
    if (p == P_VAL1 || p == P_VAL2) d = cmdDef(seq->lineRef(t, s).cmd[p == P_VAL2]).def;
    frac[k] = 0.f;
    if (n > 1) mouseTurn(k, (float)(d - get(p, t, s)) / (float)(n - 1));
}
