// Mouse and computer keyboard on the controls of a Seq* module (VCV Rack only), included INSIDE its
// struct Control: the same gestures as the two MIDI controllers, whoever has them (CtrlSlot.hpp).
//   - left click = press and release; right click = held until the next click (latch);
//   - what the mouse holds stays held when the MIDI controllers leave for another module;
//   - a knob cell dragged goes through knob(), with a change of value instead of two CC values.
// The module defines kSlotParam (its sound / sample slot: no default value) and, for SeqSampler,
// SEQ_SAMPLING (SAMPLING view, sample pool).
// The events come from the UI thread through MouseRing (below, in the module), read by the audio thread.
// No Rack dependency; tested by tests/SeqMouse.inc.

enum MouseWhat : uint8_t { MW_NONE, MW_PAD, MW_LETTER, MW_TOP, MW_PAGE, MW_ARROW,   // can be held
                           MW_TRACK, MW_MUTE, MW_CELL };
enum MouseAct : uint8_t { MA_DOWN, MA_UP, MA_HOLD, MA_KEY_DOWN, MA_KEY_UP, MA_START, MA_MOVE, MA_DEFAULT, MA_RELEASE_ALL };
struct MouseEvent { uint8_t what, act; int16_t i; float v; };

struct Mouse {
    bool pad[64] = {}, letter[kTracks] = {}, top[8] = {}, page[kPads] = {}, arrow[kArrows] = {};   // held by the mouse
    uint8_t downWhat = MW_NONE;      // pressed with the left button, not released yet
    int downI = 0;
    int mode = GM_STEPS;             // mode in which the pads were pressed
    bool turning = false;            // knob() called by the mouse
    float delta = 0.f;               // ... change, 1 = the whole range
    bool* flag(int what, int i) {
        switch (what) {
            case MW_PAD: return i >= 0 && i < 64 ? &pad[i] : nullptr;
            case MW_LETTER: return i >= 0 && i < kTracks ? &letter[i] : nullptr;
            case MW_TOP: return i >= 0 && i < 8 ? &top[i] : nullptr;
            case MW_PAGE: return i >= 0 && i < kPads ? &page[i] : nullptr;
            case MW_ARROW: return i >= 0 && i < kArrows ? &arrow[i] : nullptr;
        }
        return nullptr;
    }
    bool any() const {
        for (bool b : pad) if (b) return true;
        for (bool b : letter) if (b) return true;
        for (bool b : top) if (b) return true;
        for (bool b : page) if (b) return true;
        for (bool b : arrow) if (b) return true;
        return false;
    }
};
Mouse ms;

// releaseControls() while the mouse holds something: all but what it holds
void releaseControllers() {
#ifdef SEQ_SAMPLING
    if (playHeld && !ms.pad[SP_PLAY]) samplingPad(SP_PLAY, false);
#endif
    for (int i = 0; i < 64; i++) {
        if (ms.pad[i]) continue;
        recRelease(i);
        keyHeld[i] = false;
        if (!held[i]) continue;
        held[i] = false;
        int k = 0;
        for (int j = 0; j < nHeld; j++) if (holdOrder[j] != i) holdOrder[k++] = holdOrder[j];
        nHeld = k;
    }
    for (int t = 0; t < kTracks; t++) {
        if (patHeld[t] >= 0 && !ms.pad[t * 8 + patHeld[t]]) patHeld[t] = -1;
        if (mode == GM_KEYS) keyArp(t);
        if (ms.letter[t]) continue;
        recRelease(64 + t);
        group[t] = letterHeld[t] = false;
        eraseMask &= (uint8_t)~(1 << t);
        heldFill &= (uint8_t)~(1 << t);
    }
    if (markOwner >= 0 && !ms.top[markOwner]) {
        for (int t = 0; t < kTracks; t++) marked[t] = false;
        markOwner = -1;
    }
    copyHeld = 0;
    for (int t = 0; t < kTracks; t++) if (mode == GM_PATTERN && ms.pad[t * 8 + kCopyCol]) copyHeld++;
    if (!copyHeld) copySrc = -1;
    if (!ms.top[TB_FILL]) tempFill = 0;
    updateFill();
    for (int b = 0; b < 8; b++) topHeld[b] = ms.top[b];
    for (int p = 0; p < kPads; p++) pagePad[p] = ms.page[p];
    if (togglePad >= 0 && !ms.page[togglePad]) togglePad = -1;
    for (int a = 0; a < kArrows; a++) arrow[a] = ms.arrow[a];
    for (int k = 0; k < kKnobs; k++) recAge[k] = 1e9f;
    resetAcc();
}

// pads whose hold means something; in the other views a right click is a click
bool holdable(int what, int i) const {
    if (what != MW_PAD) return true;
    const int v = gridView();
#ifdef SEQ_SAMPLING
    if (v == GM_SAMPLING) return i == SP_PLAY;             // PLAY held: loop
    if (v == GM_SAMPLES) return false;
#else
    if (v == GM_SOUNDS) return false;
#endif
    return true;
}

void mousePress(int what, int i) {
    switch (what) {
        case MW_PAD: {
            const bool copying = copyHeld > 0 && copySrc >= 0;
            padIn(i, true);
            if (copying && copySrc < 0)                     // copy done: column 8 released
                for (int t = 0; t < kTracks; t++) if (ms.pad[t * 8 + kCopyCol]) mouseRelease(MW_PAD, t * 8 + kCopyCol, false);
            break;
        }
        case MW_LETTER: letterIn(i, true); break;
        case MW_TOP:
            // steps held by the mouse: 1 resets them, any other button lets them go
            if (i != TB_RANGE) for (int s = 0; s < kSteps; s++) if (ms.pad[s] && held[s]) mouseRelease(MW_PAD, s, false);
            topIn(i, true);
            break;
        case MW_PAGE: knobsIn(0x90, padNote(i), 127); break;
        case MW_ARROW: arrowIn(i, true); break;
    }
}
// click: a short press, however long the button stayed down; else the end of a hold
void mouseRelease(int what, int i, bool click, bool key = false) {
    bool* f = ms.flag(what, i);
    if (!f || !*f) return;
    *f = false;
    switch (what) {
        case MW_PAD:
            if (!click && held[i]) used[i] = true;          // a step held stays on
            padIn(i, false);
            if (mode != GM_KEYS && mode != GM_REC) recRelease(i);
            break;
        case MW_LETTER:
            if (click) letterAt[i] = now;
            else if (!key) letterUsed[i] = true;
            letterIn(i, false);
            break;
        case MW_TOP:
            if (click) topAt[i] = now;
            else if (!key) topUsed[i] = true;
            topIn(i, false);
            break;
        case MW_PAGE:
            if (!click) padUsed = true;
            knobsIn(0x80, padNote(i), 0);
            break;
        case MW_ARROW: arrowIn(i, false); break;
    }
}
void mouseReleaseAll() {
    for (int i = 0; i < 64; i++) mouseRelease(MW_PAD, i, false);
    for (int i = 0; i < kTracks; i++) mouseRelease(MW_LETTER, i, false);
    for (int i = 0; i < 8; i++) mouseRelease(MW_TOP, i, false);
    for (int i = 0; i < kPads; i++) mouseRelease(MW_PAGE, i, false);
    for (int i = 0; i < kArrows; i++) mouseRelease(MW_ARROW, i, false);
    ms.downWhat = MW_NONE;
}
// what was held is forgotten when the module let it go by itself (mode, track or step cleared)
void mouseSync() {
    if (ms.mode != mode) {
#ifdef SEQ_SAMPLING
        if (playHeld && ms.pad[SP_PLAY]) samplingPad(SP_PLAY, false);
#endif
        for (int i = 0; i < 64; i++) if (ms.pad[i]) { ms.pad[i] = false; recRelease(i); keyHeld[i] = false; }
        ms.mode = mode;
    } else if (stepView(mode)) {
        for (int i = 0; i < 64; i++) if (ms.pad[i] && !held[i]) ms.pad[i] = false;
    }
}

void mouse(const MouseEvent& e) {
    bool* f = ms.flag(e.what, e.i);
    mouseSync();
    switch (e.act) {
        case MA_DOWN:
        case MA_HOLD: {
            if (e.what == MW_TRACK && e.i >= 0 && e.i < kTracks) { select(e.i); break; }
            if (e.what == MW_MUTE && e.i >= 0 && e.i < kTracks) {
                seq->toggleMute(e.i);
                char b[24];
                std::snprintf(b, sizeof(b), "TRACK %c: %s", 'A' + e.i, seq->track[e.i].mute ? "MUTED" : "ON");
                message(b);
                break;
            }
            if (!f) break;
            if (*f) { mouseRelease(e.what, e.i, false); break; }
            // column 8 of PATTERN (copy) is held by a simple click too: it does nothing by itself
            const bool copy = e.what == MW_PAD && gridView() == GM_PATTERN && !patternsShown() && e.i % 8 == kCopyCol;
            const bool once = e.act == MA_HOLD && !holdable(e.what, e.i);
            *f = true;
            mousePress(e.what, e.i);
            if (once) { mouseRelease(e.what, e.i, true); break; }
            if (e.act == MA_DOWN && !copy) { ms.downWhat = e.what; ms.downI = e.i; }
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
            if (e.i >= 0 && e.i < kKnobs) { frac[e.i] = 0.f; lastKnob = e.i; lastKnobAge = 0.f; }
            break;
        case MA_MOVE:
            if (e.i < 0 || e.i >= kKnobs) break;
            ms.turning = true;
            ms.delta = e.v;
            knob(e.i, 0, 1);
            ms.turning = false;
            break;
        case MA_DEFAULT: if (e.i >= 0 && e.i < kKnobs) mouseDefault(e.i); break;
        case MA_RELEASE_ALL: mouseReleaseAll(); break;
    }
    mouseSync();
}

// double click on a knob cell: the default value; steps held: back to the value of the track
void mouseDefault(int k) {
    const int pg = knobPage(), p = knobParam(pg, k);
    if (p < 0 || p == kSlotParam) return;
    const int t = knobTrack(pg, k, selected);
    lastKnob = k;
    lastKnobAge = 0.f;
    lastKnobAll = false;
    frac[k] = 0.f;
    if (nHeld > 0 && stepView(mode) && pg != PG_MIX && (isStepParam(p) || isLockable(p))) {
        for (int j = 0; j < nHeld; j++) {
            const int s = holdOrder[j];
            if (isLockable(p)) seq->track[t].p().lock[s][li(p)] = kNoLock;
            else seq->set(p, t, seq->get(p, t), s);
            used[s] = true;
        }
    } else seq->set(p, t, def(p).def);
}
