// SeqSampler controller layer: both controllers sorted by MIDI channel, grid modes, knob pages,
// parameter locks, LEDs (only the changes are sent, plus a slow background refresh).
//   - grid controller (Launchpad Mini MK1 protocol): channel 1
//   - knob controller (LaunchControl mk1, factory template 1): channel 9; templates 2 to 8,
//     channels 10 to 16, for the other modules of the patch (CtrlSlot.hpp)
//     knobs CC 21-28 / 41-48, pads notes 9-12 / 25-28, arrows CC 114-117
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md sections 1, 3-5, 7.3.
#pragma once
#include "CtrlSlot.hpp"
#include "SeqSamplerParams.hpp"
#include "SeqSamplerPool.hpp"
#include "SeqSamplerSampling.hpp"
#include "SeqSamplerSeq.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace ss {

enum Source : uint8_t { SRC_GRID, SRC_KNOBS, SRC_OTHER, SRC_COUNT };
constexpr int kGridChannel = 0;    // MIDI channel 1
constexpr int kPads = 8;
constexpr int kArrows = 4;         // up, down, left, right
enum { AR_UP, AR_DOWN, AR_LEFT, AR_RIGHT };

// LED colour: velocity 16 * green + red + 12 (both controllers)
constexpr uint8_t ledColour(int green, int red) { return (uint8_t)(16 * green + red + 12); }
constexpr uint8_t L_OFF = ledColour(0, 0), L_RED_LOW = ledColour(0, 1), L_RED = ledColour(0, 3),
                  L_GREEN_LOW = ledColour(1, 0), L_GREEN = ledColour(3, 0),
                  L_AMBER_LOW = ledColour(1, 1), L_AMBER = ledColour(3, 3);

inline Source sourceOf(uint8_t status, int slot = 0) {
    if (status < 0x80 || status >= 0xF0) return SRC_OTHER;
    const int ch = status & 0x0F;
    return ch == kGridChannel ? SRC_GRID : ch == ctrlslot::kFirstChannel + slot ? SRC_KNOBS : SRC_OTHER;
}

// One outgoing message. Up to 9 bytes (the template SysEx); port = target controller.
struct Out {
    uint8_t port = SRC_GRID;
    uint8_t n = 3;
    uint8_t b[9] = {};
};
inline Out msg3(uint8_t port, uint8_t s, uint8_t d1, uint8_t d2) {
    Out o;
    o.port = port; o.n = 3; o.b[0] = s; o.b[1] = d1; o.b[2] = d2;
    return o;
}
// knob controller: selects the factory template of a slot (slot 0: template 8, i.e. channel 9)
inline Out templateSysex(int slot = 0) {
    static const uint8_t sx[9] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x0A, 0x77, 0x08, 0xF7};
    Out o;
    o.port = SRC_KNOBS; o.n = 9;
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
    bool empty() const { return head == tail; }
    int size() const { return (head - tail + N) % N; }
};

// Grid modes, chosen by a short press on the top buttons 1-8: 1 STEPS, 2 FILL, 3 PATTERN, 4 KEYS,
// 5 SAMPLES (again: slots 65-128), 6 REC, 7 SOLO, 8 MUTE. Held, they are modifiers (GridTrig):
//   1 + pads: first / last step; 1 + A-H: clears the track (REC: erases while held); pads held + 1:
//   steps back to the track's settings (locks removed, TRIG values of the track but NOTE);
//   A-H + 1: the same on every step of the pattern; A-H + 2: clears the trigs of the pattern;
//   1 + 2: continuous Fill
//   2 + pad n: Euclidean fill (n steps over the range); 2 + 1 / 2 + 3: rotation; 2 + A-H: Fill
//   3 + pad of column c: all tracks to pattern c; 3 + 1: temporary save; 3 + 2: recall
//   6 + A-H: random notes in the scale; 7 / 8 + A-H: solo / mute, applied when 7 / 8 is released
// PATTERN: 2 held + source pad, then destination pad: copy; 1 held + pad: clears the pattern;
// a pad held + another pad of the same row = chain of these patterns (one loop each);
// a single press cancels the chain of its track. KEYS with the arpeggiator on: the keys held are
// arpeggiated. Knob controller: a second press on the TRIG pad shows the ARP page (and back).
// REC: the grid is the keyboard of the selected track and A-H play their tracks; while playing,
// the hits are written on the nearest step (QUANT) and the knobs of SRC / AMP lock the steps passed.
// Knob controller: a page pad held + a knob = the same change on all tracks. DOWN held + a knob of a
// step parameter: the value on all the steps that are on; of a sound parameter: the track value,
// its locks removed from all the steps (both on the pattern played).
// SAMPLES: 1 held + pad = removes the sample from the pool (not the file); empty pad = target slot
// of the next file loaded from the menu or the next SAVE.
// 5 held + 6: SAMPLING view (take recorder): row 1 pads 1 REC, 2 PLAY, 6 CLEAR, 8 SAVE, rows 2-7 the
// waveform of the take, row 8 the input meter; the 16 knobs set the sampling (page PG_SAMPLING).
enum GridMode { GM_STEPS, GM_FILL, GM_PATTERN, GM_KEYS, GM_SAMPLES, GM_SOLO, GM_MUTE, GM_REC, GM_SAMPLING, kGridModes };
inline const char* gridModeName(int m) {
    static const char* t[kGridModes] = {"STEPS", "FILL", "PATTERN", "KEYS", "SAMPLES", "SOLO", "MUTE", "REC", "SAMPLING"};
    return t[m < 0 || m >= kGridModes ? 0 : m];
}
inline int buttonMode(int b) {
    static const int8_t t[8] = {GM_STEPS, GM_FILL, GM_PATTERN, GM_KEYS, GM_SAMPLES, GM_REC, GM_SOLO, GM_MUTE};
    return b >= 0 && b < 8 ? t[b] : -1;
}
inline bool stepView(int m) { return m == GM_STEPS || m == GM_FILL || m == GM_SOLO || m == GM_MUTE; }

// LED indexes: grid 0..63 (step order), 64..71 A-H, 72..79 top buttons; knob controller 0..7 pads, 8..11 arrows
constexpr int kGridLeds = 80, kKnobLeds = 12;
constexpr float kShortPress = 0.4f;
constexpr float kRefreshPeriod = 0.05f;   // background refresh: one LED of each controller
constexpr int kMaxLedsPerTick = 6;
constexpr float kKnobMoving = 0.15f;      // REC: a knob moved less than this ago is still turning
enum { TB_RANGE = 0, TB_FILL = 1, TB_PATTERN = 2, TB_SAMPLES = 4, TB_RANDOM = 5, TB_SOLO = 6, TB_MUTE = 7 };
enum { SP_REC = 0, SP_PLAY = 1, SP_CLEAR = 5, SP_SAVE = 7 };   // SAMPLING view: pads of row 1 (CLEAR, SAVE apart)

// what the module has to do after a MIDI message
// smpl 0 = track sample; key: pad (1..72) whose release ends the note (HOLD = NOTE), 0 = none;
// off: release of that pad
struct Preview { int track, note, smpl, key; bool off; };

struct Control {
    Seq* seq = nullptr;
    Pool* pool = nullptr;
    Sampler* sampler = nullptr;

    int selected = 0;
    int mode = GM_STEPS;
    int page = PG_TRIG;
    int samplesPage = 0;
    double now = 0.0;

    // top buttons 1-8 and A-H: held, press time, used (not a short press)
    bool topHeld[8] = {}, topUsed[8] = {};
    double topAt[8] = {};
    bool letterHeld[kTracks] = {}, letterUsed[kTracks] = {};
    double letterAt[kTracks] = {};
    int rangeAnchor = -1;            // 1 held: first pad pressed
    uint8_t tempFill = 0, heldFill = 0;
    // solo / mute (GridTrig): 7 / 8 held + A-H mark tracks, toggled when the button is released;
    // modes SOLO / MUTE: tracks pressed together, toggled when the last one is released
    bool marked[kTracks] = {};
    int markOwner = -1;              // top button whose marks they are
    bool group[kTracks] = {};
    // REC: hits held (grid 0..63, A-H 64..71) for their length, tracks erased while held
    struct RecHold { int tr = -1, pat = 0, step = 0; double t0 = 0.0; };
    RecHold recHold[72];
    uint8_t eraseMask = 0;
    // REC: knob automation (locks on the steps passed while the knob turns)
    float recVal[kKnobs] = {};
    float recAge[kKnobs];
    int recParam[kKnobs], recTrack[kKnobs];

    // held steps (step views), in press order
    bool held[kSteps] = {};
    bool justOn[kSteps] = {};    // switched on by this press
    bool used[kSteps] = {};      // a knob edited it during the hold
    int holdOrder[kSteps];
    int nHeld = 0;
    bool keyHeld[64] = {};       // KEYS mode: pads held
    int keyTrack[72];            // KEYS / REC: track played by each pad (grid 0..63, A-H 64..71), -1
    // PATTERN view: patterns not empty, refreshed a few per tick (all of them is too long per tick)
    bool patFull[kTracks][kPatterns] = {};
    int patScan = 0;

    // SAMPLING view: PLAY held (loop after kShortPress), track of the take being saved, waveform
    // columns (peak 0..6 pads), refreshed one per tick
    bool playHeld = false;
    double playAt = 0.0;
    int saveTrack = 0;
    // last take saved (take, region, slot): the same one is refused; pending until the result
    int savedTake = -1, savedA = 0, savedB = 0, savedSlot = -1;
    int pendTake = -1, pendA = 0, pendB = 0;
    // SAMPLES: empty slot chosen as the target of the next load / SAVE (-1: none); also set and
    // read by the menu (GUI thread)
    std::atomic<int> targetSlot{-1};
    uint8_t waveCol[8] = {};
    int waveScan = 0;

    int copySrc = -1;            // PATTERN mode, copy (2 held): source, track * 8 + pattern
    int patHeld[kTracks];        // PATTERN mode: column of the first pad held in each row, -1

    // knobs
    int raw[kKnobs];
    float frac[kKnobs] = {};
    int lastKnob = -1;
    float lastKnobAge = 1e9f;
    bool arrow[kArrows] = {};
    bool clutch() const { return arrow[AR_DOWN]; }   // DOWN held: knobs act on all the steps
    bool pagePad[kPads] = {};                 // page pads held
    int togglePad = -1;                       // pad pressed while one of its two pages is shown (altPage)
    bool padUsed = false;                     // ... toggles them when released unused
    bool lastKnobAll = false;
    bool allTracks() const { return mode != GM_SAMPLING && pagePad[pagePadOf(page)]; }
    // page of the knobs: the SAMPLING view has its own
    int knobPage() const { return mode == GM_SAMPLING ? (int)PG_SAMPLING : page; }

    // requests for the module (audio thread)
    bool togglePlay = false;
    Preview preview[16];
    int nPreview = 0;

    // screen
    char msg[40] = {};
    float msgAge = 1e9f;
    float flash[kTracks] = {};
    uint32_t count[SRC_COUNT] = {};

    // LEDs
    OutQueue out;
    ctrlslot::Focus focus;           // does this module have the controllers?
    float focusWait = 0.f;           // just obtained: LEDs sent after this time
    uint8_t sentGrid[kGridLeds], sentKnob[kKnobLeds];
    uint8_t wantGrid[kGridLeds], wantKnob[kKnobLeds];
    int sendCursor = 0;
    int refreshCursor = 0;
    float refreshTimer = 0.f;
    float blink = 0.f;

    Control() {
#if !defined(METAMODULE)
        std::memset(wantGrid, L_OFF, sizeof(wantGrid));      // drawn on the panel
        std::memset(wantKnob, L_OFF, sizeof(wantKnob));
#endif
        for (int i = 0; i < 72; i++) keyTrack[i] = -1;
        for (int t = 0; t < kTracks; t++) patHeld[t] = -1;
        for (int k = 0; k < kKnobs; k++) { raw[k] = -1; recAge[k] = 1e9f; recParam[k] = -1; recTrack[k] = 0; }
        resync();
    }

    // ------------------------------------------------------------ helpers
    void message(const char* m) {
        std::snprintf(msg, sizeof(msg), "%s", m);
        msgAge = 0.f;
    }
    int firstHeld() const { return nHeld > 0 ? holdOrder[0] : -1; }
    void resetAcc() { for (int k = 0; k < kKnobs; k++) frac[k] = 0.f; }
    void releaseAllSteps() {
        for (int s = 0; s < kSteps; s++) held[s] = false;
        nHeld = 0;
        resetAcc();
    }
    void addPreview(int track, int note, int smpl, int key = 0) {
        if (nPreview < 16) preview[nPreview++] = Preview{track, note, smpl, key, false};
    }
    // a pad of the keyboard / A-H released (KEYS, REC): slot 0..71
    void addRelease(int slot) {
        if (keyTrack[slot] >= 0 && nPreview < 16) preview[nPreview++] = Preview{keyTrack[slot], 0, 0, slot + 1, true};
        keyTrack[slot] = -1;
    }
    void addKeyPreview(int slot, int track, int note) {
        keyTrack[slot] = track;
        addPreview(track, note, 0, slot + 1);
    }
    void select(int t) {
        if (t < 0 || t >= kTracks || t == selected) return;
        releaseAllSteps();
        selected = t;
    }
    void setMode(int m) {
        if (m == GM_SAMPLES && mode == GM_SAMPLES) samplesPage = 1 - samplesPage;
        else if (m == mode) m = GM_STEPS;              // short press on the current mode: back to STEPS
        if (m != mode) releaseAllSteps();
        if (m != mode && mode == GM_KEYS) {            // keys still held: released (notes, arpeggios)
            for (int i = 0; i < 64; i++) if (keyHeld[i]) { keyHeld[i] = false; addRelease(i); }
            for (int t = 0; t < kTracks; t++) seq->arpKeys(t, nullptr, 0, 0, false);
        }
        for (int t = 0; t < kTracks; t++) patHeld[t] = -1;
        mode = m;
        copySrc = -1;
        for (int t = 0; t < kTracks; t++) group[t] = false;
    }
    // modes 7 / 8 held show theirs on A-H; 3 held shows the patterns on the grid
    int soloMuteView() const {
        if (topHeld[TB_SOLO]) return GM_SOLO;
        if (topHeld[TB_MUTE]) return GM_MUTE;
        return mode == GM_SOLO || mode == GM_MUTE ? mode : -1;
    }
    bool patternsShown() const { return topHeld[TB_PATTERN] && !topHeld[TB_RANGE] && !topHeld[TB_FILL]; }
    // PATTERN mode with 2 or 1 held: the pads copy or clear
    bool copying() const { return mode == GM_PATTERN && topHeld[TB_FILL] && !topHeld[TB_RANGE] && !topHeld[TB_PATTERN]; }
    bool clearing() const { return mode == GM_PATTERN && topHeld[TB_RANGE] && !topHeld[TB_FILL] && !topHeld[TB_PATTERN]; }
    int gridView() const { return patternsShown() ? (int)GM_PATTERN : mode; }
    void mark(int owner, int t) {
        if (markOwner != owner) {
            for (int i = 0; i < kTracks; i++) marked[i] = false;
            markOwner = owner;
        }
        marked[t] = !marked[t];
    }
    void toggleSoloMute(bool solo, int t) {
        if (solo) seq->toggleSolo(t);
        else seq->toggleMute(t);
    }
    // any press: the top buttons held are modifiers, not short presses
    void anyPress() {
        for (int b = 0; b < 8; b++) if (topHeld[b]) topUsed[b] = true;
        for (int t = 0; t < kTracks; t++) if (letterHeld[t]) letterUsed[t] = true;
    }
    bool anyHeld() const {
        if (nHeld > 0) return true;
        for (int t = 0; t < kTracks; t++) if (letterHeld[t]) return true;
        return false;
    }
    void updateFill() { seq->fillMask = tempFill | heldFill; }
    bool anyFill() const { return seq->fillAll || seq->fillMask; }
    static int padNote(int p) { return p < 4 ? 9 + p : 25 + (p - 4); }
    // KEYS: degrees of the scale, +1 per column, about a fourth per row (Chromatic: 5 semitones),
    // bottom left one octave below the sample pitch
    int keyRow() const { const int n = seq->scaleSize(); return (5 * n + 6) / 12; }
    int keyDegree(int i) const { return (i % 8) + keyRow() * (7 - i / 8) - seq->scaleSize(); }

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
        if (playHeld) samplingPad(SP_PLAY, false);         // SAMPLING view: PLAY released
        for (int i = 0; i < 72; i++) recRelease(i);        // keys and hits held: notes released
        for (int i = 0; i < 64; i++) keyHeld[i] = false;
        for (int t = 0; t < kTracks; t++) {
            seq->arpKeys(t, nullptr, 0, 0, false);
            patHeld[t] = -1;
            marked[t] = group[t] = letterHeld[t] = false;
        }
        markOwner = copySrc = togglePad = -1;
        eraseMask = tempFill = heldFill = 0;
        updateFill();
        for (int b = 0; b < 8; b++) topHeld[b] = false;
        for (int p = 0; p < kPads; p++) pagePad[p] = false;
        for (int a = 0; a < kArrows; a++) arrow[a] = false;
        for (int k = 0; k < kKnobs; k++) recAge[k] = 1e9f;
        releaseAllSteps();
    }

#if !defined(METAMODULE)
#define SEQ_SAMPLING
    static constexpr int kSlotParam = P_SMPL;
#include "SeqMouse.inc"
#endif

    // ------------------------------------------------------------ MIDI in
    Source midiIn(uint8_t s, uint8_t d1, uint8_t d2) {
        const bool was = focus.here();
        focus.message(s, d1, d2);
        focusMoved(was);
        const Source src = sourceOf(s, focus.slot);
        if (!focus.here() || src == SRC_OTHER) {              // the knobs turned for another module: position only
            if ((s & 0xF0) == 0xB0 && (s & 0x0F) >= ctrlslot::kFirstChannel && ctrlslot::knobOf(d1) >= 0) raw[ctrlslot::knobOf(d1)] = d2;
            return SRC_OTHER;
        }
        count[src]++;
        if (src == SRC_GRID) gridIn(s & 0xF0, d1, d2);
        else if (src == SRC_KNOBS) knobsIn(s & 0xF0, d1, d2);
        return src;
    }

    void gridIn(int type, int d1, int d2) {
        const bool noteOn = type == 0x90 && d2 > 0, noteOff = type == 0x80 || (type == 0x90 && d2 == 0);
        if (noteOn || noteOff) {
            const int row = d1 >> 4, col = d1 & 15;
            if (row > 7) return;
            if (col < 8) padIn(row * 8 + col, noteOn);
            else if (col == 8) letterIn(row, noteOn);
        } else if (type == 0xB0 && d1 >= 104 && d1 <= 111) {
            topIn(d1 - 104, d2 > 0);
        }
    }

    void padIn(int i, bool press) {
        if (press) anyPress();
        if (mode == GM_SAMPLING) { samplingPad(i, press); return; }
        if (press && patternsShown()) {                    // 3 + pad: all tracks to that pattern
            const int c = i % 8;
            if (c < kPatterns) {
                for (int t = 0; t < kTracks; t++) { seq->clearChain(t); seq->setTarget(t, c); }
                char b[32];
                std::snprintf(b, sizeof(b), "ALL TRACKS: PATTERN %d", c + 1);
                message(b);
            }
            return;
        }
        if (stepView(mode)) {
            if (press) {
                if (held[i]) return;
                if (topHeld[0]) { setRange(i); return; }
                if (topHeld[1]) {
                    seq->euclid(selected, i + 1, mode == GM_FILL);
                    char b[32];
                    std::snprintf(b, sizeof(b), "EUCLID %d%s", i + 1, mode == GM_FILL ? " (FILL)" : "");
                    message(b);
                    return;
                }
                const uint8_t st = seq->state(selected, i);
                if (mode == GM_FILL) {
                    justOn[i] = !(st & ST_F);
                    if (justOn[i]) seq->setState(selected, i, st | ST_F);
                } else {
                    justOn[i] = !(st & ST_N);
                    if (justOn[i]) seq->setState(selected, i, ST_STEP);
                }
                used[i] = false;
                held[i] = true;
                holdOrder[nHeld++] = i;
                resetAcc();
            } else if (held[i]) {
                const int src = nHeld > 1 && holdOrder[0] != i ? holdOrder[0] : -1;
                if (src >= 0 && !used[i]) {                // pad held, another tapped: step copied
                    seq->copyStep(selected, src, i);
                    used[src] = true;
                    char b[40];
                    std::snprintf(b, sizeof(b), "STEP %d COPIED TO %d", src + 1, i + 1);
                    message(b);
                } else if (!justOn[i] && !used[i]) {
                    const uint8_t st = seq->state(selected, i);
                    seq->setState(selected, i, mode == GM_FILL ? (uint8_t)(st & ~ST_F) : (uint8_t)0);
                }
                held[i] = false;
                int k = 0;
                for (int j = 0; j < nHeld; j++) if (holdOrder[j] != i) holdOrder[k++] = holdOrder[j];
                nHeld = k;
                resetAcc();
            }
            return;
        }
        if (mode == GM_KEYS) {
            if (press == keyHeld[i]) return;
            keyHeld[i] = press;
            if (press && seq->arpOn(selected)) { keyTrack[i] = selected; keyArp(selected); }
            else if (press) addKeyPreview(i, selected, seq->pitchOf(selected, keyDegree(i)));
            else { const int t = keyTrack[i]; addRelease(i); if (t >= 0) keyArp(t); }
            return;
        }
        if (mode == GM_REC) {                              // keyboard, recorded while playing
            keyHeld[i] = press;
            const int ni = clampValue(P_NOTE, keyDegree(i) - def(P_NOTE).offset);
            if (press) recPress(i, selected, ni);
            else recRelease(i);
            return;
        }
        if (mode == GM_PATTERN) {
            const int t = i / 8, c = i % 8;
            if (!press) { if (patHeld[t] == c) patHeld[t] = -1; return; }
            char b[40];
            if (clearing()) {
                seq->track[t].pat[c].clear();
                std::snprintf(b, sizeof(b), "TRACK %c: PATTERN %d CLEARED", 'A' + t, c + 1);
            } else if (copying()) {
                if (copySrc < 0) {
                    copySrc = t * 8 + c;
                    std::snprintf(b, sizeof(b), "COPY %c%d TO?", 'A' + t, c + 1);
                } else {
                    const int st = copySrc / 8, sp = copySrc % 8;
                    seq->copyPattern(st, sp, t, c);
                    std::snprintf(b, sizeof(b), "%c%d COPIED TO %c%d", 'A' + st, sp + 1, 'A' + t, c + 1);
                    copySrc = -1;
                }
            } else if (patHeld[t] >= 0 && patHeld[t] != c) {   // pad held + pad: chain
                seq->setChain(t, patHeld[t], c);
                std::snprintf(b, sizeof(b), "TRACK %c: CHAIN %d-%d", 'A' + t, seq->track[t].chainLo + 1, seq->track[t].chainHi + 1);
            } else {
                patHeld[t] = c;
                seq->clearChain(t);
                seq->setTarget(t, c);
                std::snprintf(b, sizeof(b), "TRACK %c: PATTERN %d", 'A' + t, c + 1);
            }
            message(b);
            return;
        }
        if (!press) return;
        if (mode == GM_SAMPLES) {
            const int slot = samplesPage * 64 + i;
            char b[40];
            if (!pool) return;
            if (topHeld[TB_RANGE]) {                       // 1 + pad: removed from the pool
                if (pool->get(slot + 1)) {
                    pool->requestRemove(slot);
                    std::snprintf(b, sizeof(b), "SLOT %03d REMOVED", slot + 1);
                    message(b);
                }
            } else if (pool->get(slot + 1)) {
                seq->set(P_SMPL, selected, slot + 1);
                addPreview(selected, 0, 0);
            } else if (pool->current.load() == slot) {
                message("LOADING");
            } else if (targetSlot.load() == slot) {
                targetSlot.store(-1);
                message("TARGET OFF");
            } else {
                targetSlot.store(slot);
                std::snprintf(b, sizeof(b), "TARGET SLOT %03d", slot + 1);
                message(b);
            }
        }
    }

    // KEYS with the arpeggiator: the keys of track t held, to its arpeggio
    void keyArp(int t) {
        int8_t d[kArpNotes];
        int n = 0;
        for (int j = 0; j < 64 && n < kArpNotes; j++)
            if (keyHeld[j] && keyTrack[j] == t) d[n++] = (int8_t)keyDegree(j);
        seq->arpKeys(t, d, n, seq->get(P_VEL, t), false);
    }

    // 1 held + pads: first pad = first step (the last one follows if before it); next pads = last step
    void setRange(int i) {
        Pattern& P = seq->track[selected].p();
        if (rangeAnchor < 0) {
            rangeAnchor = i;
            P.first = i;
            if (P.last < i) P.last = i;
        } else {
            P.first = rangeAnchor < i ? rangeAnchor : i;
            P.last = rangeAnchor < i ? i : rangeAnchor;
        }
        char b[32];
        std::snprintf(b, sizeof(b), "RANGE %d-%d", P.first + 1, P.last + 1);
        message(b);
    }

    void letterIn(int t, bool press) {
        if (press) {
            anyPress();
            letterHeld[t] = true;
            letterUsed[t] = false;
            letterAt[t] = now;
            if (topHeld[0] && mode == GM_REC) {            // REC, 1 + A-H: erase while held
                eraseMask |= (uint8_t)(1 << t);
                letterUsed[t] = true;
            } else if (topHeld[0]) {                       // 1 + A-H: clear the track
                seq->track[t].init();
                if (t == selected) releaseAllSteps();
                char b[24];
                std::snprintf(b, sizeof(b), "TRACK %c CLEARED", 'A' + t);
                message(b);
                letterUsed[t] = true;
            } else if (topHeld[1]) {                       // 2 + A-H: Fill until 2 is released
                tempFill |= (uint8_t)(1 << t);
                letterUsed[t] = true;
            } else if (topHeld[TB_RANDOM]) {               // 6 + A-H: random notes in the scale
                seq->randomNotes(t);
                char b[32];
                std::snprintf(b, sizeof(b), "TRACK %c: RANDOM NOTES", 'A' + t);
                message(b);
                letterUsed[t] = true;
            } else if (topHeld[TB_SOLO] || topHeld[TB_MUTE]) {   // 7 / 8 + A-H: marked
                mark(topHeld[TB_SOLO] ? TB_SOLO : TB_MUTE, t);
                letterUsed[t] = true;
            } else if (mode == GM_FILL) {                  // FILL: Fill while held, short press selects
                heldFill |= (uint8_t)(1 << t);
            } else if (mode == GM_SOLO || mode == GM_MUTE) group[t] = true;
            else if (mode == GM_REC) recPress(64 + t, t, seq->track[t].trigDef[P_NOTE]);
            else select(t);
            updateFill();
            return;
        }
        if (!letterHeld[t]) return;
        letterHeld[t] = false;
        eraseMask &= (uint8_t)~(1 << t);
        recRelease(64 + t);
        if (mode == GM_FILL && (heldFill >> t & 1)) {
            heldFill &= (uint8_t)~(1 << t);
            if (!letterUsed[t] && now - letterAt[t] < kShortPress) select(t);
        }
        heldFill &= (uint8_t)~(1 << t);
        updateFill();
        // modes SOLO / MUTE: the group is toggled when its last track is released
        if (!group[t]) return;
        for (int i = 0; i < kTracks; i++) if (group[i] && letterHeld[i]) return;
        for (int i = 0; i < kTracks; i++)
            if (group[i]) {
                group[i] = false;
                if (mode == GM_SOLO || mode == GM_MUTE) toggleSoloMute(mode == GM_SOLO, i);
            }
    }

    void topIn(int b, bool press) {
        if (press) {
            const bool busy = anyHeld();
            anyPress();
            topHeld[b] = true;
            topAt[b] = now;
            topUsed[b] = busy;
            if (b == 0) rangeAnchor = -1;
            if (b == 1 && topHeld[0]) {                    // 1 + 2: continuous Fill
                seq->fillAll = !seq->fillAll;
                message(seq->fillAll ? "FILL: ON (ALL TRACKS)" : "FILL: OFF");
                topUsed[0] = topUsed[1] = true;
            } else if ((b == 0 || b == 2) && topHeld[1]) { // 2 + 1 / 2 + 3: rotation
                seq->track[selected].p().rotate(b == 0);
                message(b == 0 ? "ROTATE LEFT" : "ROTATE RIGHT");
                topUsed[1] = topUsed[b] = true;
            } else if (b == 0 && nHeld > 0 && stepView(mode)) {   // pads held + 1: steps reset
                for (int j = 0; j < nHeld; j++) {
                    seq->resetStep(selected, holdOrder[j]);
                    used[holdOrder[j]] = true;
                }
                message(nHeld > 1 ? "STEPS RESET" : "STEP RESET");
                topUsed[0] = true;
            } else if (b == 0 && lettersOnly()) {          // A-H held + 1: all the steps of the pattern reset
                char m[40] = "STEPS RESET:";
                for (int t = 0; t < kTracks; t++) {
                    if (!letterHeld[t]) continue;
                    seq->resetSteps(t);
                    letterUsed[t] = true;
                    const size_t n = std::strlen(m);
                    if (n + 2 < sizeof(m)) { m[n] = ' '; m[n + 1] = (char)('A' + t); m[n + 2] = 0; }
                }
                message(m);
                topUsed[0] = true;
            } else if (b == 1 && lettersOnly(1)) {         // A-H held + 2: clear the trigs of the pattern
                char m[40] = "TRIGS CLEARED:";
                for (int t = 0; t < kTracks; t++) {
                    if (!letterHeld[t]) continue;
                    seq->track[t].p().clearSteps();
                    letterUsed[t] = true;
                    group[t] = false;
                    recHold[64 + t].tr = -1;
                    if (t == selected) releaseAllSteps();
                    const size_t n = std::strlen(m);
                    if (n + 2 < sizeof(m)) { m[n] = ' '; m[n + 1] = (char)('A' + t); m[n + 2] = 0; }
                }
                message(m);
                topUsed[1] = true;
            } else if (b == TB_RANDOM && topHeld[TB_SAMPLES]) {   // 5 + 6: SAMPLING view (again: leave it)
                setMode(mode == GM_SAMPLING ? GM_SAMPLES : GM_SAMPLING);
                topUsed[TB_SAMPLES] = topUsed[b] = true;
            } else if ((b == 0 || b == 1) && topHeld[TB_PATTERN]) {   // 3 + 1: save, 3 + 2: recall
                if (b == 0) { seq->saveSnapshot(); message("ALL TRACKS SAVED"); }
                else message(seq->recallSnapshot() ? "ALL TRACKS RECALLED" : "NOTHING SAVED");
                topUsed[TB_PATTERN] = topUsed[b] = true;
            }
            return;
        }
        if (!topHeld[b]) return;
        topHeld[b] = false;
        if (b == TB_FILL) copySrc = -1;
        if (b == 1 && tempFill) { tempFill = 0; updateFill(); }
        if (markOwner == b) {                              // 7 / 8 released: marked tracks toggled
            for (int t = 0; t < kTracks; t++)
                if (marked[t]) { marked[t] = false; toggleSoloMute(b == TB_SOLO, t); }
            markOwner = -1;
        }
        if (!topUsed[b] && now - topAt[b] < kShortPress && buttonMode(b) >= 0) setMode(buttonMode(b));
    }

    // a letter held and no top button (other than 1 and except, the one just pressed)
    bool lettersOnly(int except = 0) const {
        for (int b = 1; b < 8; b++) if (b != except && topHeld[b]) return false;
        for (int t = 0; t < kTracks; t++) if (letterHeld[t]) return true;
        return false;
    }

    // ------------------------------------------------------------ REC
    // hit on track tr with note index ni: heard at once, written on the nearest step while playing
    void recPress(int slot, int tr, int ni) {
        addKeyPreview(slot, tr, seq->pitchOf(tr, ni + def(P_NOTE).offset));
        recHold[slot].tr = -1;
        if (!seq->running) return;               // armed: recording starts with PLAY
        const int s = seq->recordHit(tr, ni);
        if (s < 0) return;
        RecHold& h = recHold[slot];
        h.tr = tr; h.pat = seq->track[tr].cur; h.step = s; h.t0 = seq->t;
    }
    // release: LEN = the time the pad was held
    void recRelease(int slot) {
        addRelease(slot);
        RecHold& h = recHold[slot];
        if (h.tr < 0) return;
        const Track& T = seq->track[h.tr];
        if (seq->running && seq->t >= h.t0 && T.pat[h.pat].step[h.step].on) {
            const int li = Seq::lenIndexFor((seq->t - h.t0) / T.L);
            seq->track[h.tr].pat[h.pat].step[h.step].v[P_LEN] = (uint8_t)li;
        }
        h.tr = -1;
    }
    // every tick: erasing, and the locks of the knobs still turning
    void recTick(float dt) {
        for (int k = 0; k < kKnobs; k++) recAge[k] += dt;
        if (mode != GM_REC || !seq->running) return;
        for (int t = 0; t < kTracks; t++) if ((eraseMask >> t) & 1) seq->eraseNearest(t);
        for (int k = 0; k < kKnobs; k++) if (recAge[k] < kKnobMoving) recLock(k);
    }
    void recLock(int k) {
        const int p = recParam[k], tr = recTrack[k];
        if (!isLockable(p)) return;
        double off;
        const int s = seq->nearestStep(tr, off);
        if (s < 0 || !seq->track[tr].p().step[s].on) return;
        seq->set(p, tr, (int)std::floor(recVal[k] + 0.5f), s);
    }

    void knobsIn(int type, int d1, int d2) {
        if (type == 0xB0) {
            int k = -1;
            if (d1 >= 21 && d1 <= 28) k = d1 - 21;
            else if (d1 >= 41 && d1 <= 48) k = 8 + d1 - 41;
            if (k >= 0) {
                if (raw[k] >= 0) knob(k, raw[k], d2);
                raw[k] = d2;
                return;
            }
            if (d1 >= 114 && d1 <= 117) arrowIn(d1 - 114, d2 > 0);
            return;
        }
        const bool noteOn = type == 0x90 && d2 > 0, noteOff = type == 0x80 || (type == 0x90 && d2 == 0);
        if (!noteOn && !noteOff) return;
        int p = -1;
        if (d1 >= 9 && d1 <= 12) p = d1 - 9;
        else if (d1 >= 25 && d1 <= 28) p = 4 + d1 - 25;
        if (p < 0) return;
        pagePad[p] = noteOn;
        if (noteOff) {
            if (p == togglePad) {                          // second page of the pad <-> first
                if (!padUsed) page = page == p ? altPage(p) : p;
                togglePad = -1;
            }
            resetAcc();
            return;
        }
        if (pageAvailable(p)) {
            if (mode == GM_SAMPLING) {                     // a page pad leaves the SAMPLING view
                setMode(GM_SAMPLES);
                page = p;
            } else if (altPage(p) >= 0 && pagePadOf(page) == p) {   // TRIG <-> ARP when released
                togglePad = p;
                padUsed = false;
            } else {
                page = p;
            }
            resetAcc();
        }
        else {
            char b[32];
            std::snprintf(b, sizeof(b), "%s: NOT YET (V2)", pageName(p));
            message(b);
        }
    }

    bool anyPagePad() const { for (int p = 0; p < kPads; p++) if (pagePad[p]) return true; return false; }
    // page pad held + LEFT / RIGHT: the page shown reset / random, for the steps held or the track
    void editPage(bool random) {
        padUsed = true;                                    // the page pad does not toggle its pages
        const int pg = page;
        const int n = stepView(mode) ? nHeld : 0;
        char b[40];
        if (!seq->editPage(selected, pg, holdOrder, n, random)) {
            std::snprintf(b, sizeof(b), "%s: NO %s HERE", pageName(pg), random ? "RANDOM" : "RESET");
        } else {
            for (int j = 0; j < n; j++) used[holdOrder[j]] = true;
            if (n > 0) std::snprintf(b, sizeof(b), "%s %s: %d STEP%s", pageName(pg), random ? "RANDOM" : "RESET", n, n > 1 ? "S" : "");
            else std::snprintf(b, sizeof(b), "%s %s: TRACK %c", pageName(pg), random ? "RANDOM" : "RESET", 'A' + selected);
        }
        message(b);
    }
    void arrowIn(int a, bool press) {
        arrow[a] = press;
        if (!press) return;
        if (a == AR_UP) togglePlay = true;
        else if (a == AR_LEFT || a == AR_RIGHT) {
            if (anyPagePad()) {                            // page pad held: reset / random of the page
                editPage(a == AR_RIGHT);
            } else if (nHeld > 0) {
                for (int j = 0; j < nHeld; j++) {
                    seq->clearLocks(selected, holdOrder[j], a == AR_LEFT ? page : -1);
                    used[holdOrder[j]] = true;
                }
                message(a == AR_LEFT ? "PAGE LOCKS CLEARED" : "ALL LOCKS CLEARED");
            } else {
                select((selected + (a == AR_LEFT ? kTracks - 1 : 1)) % kTracks);
            }
        }
    }

    // New value of a knob moved from CC r0 to r1 (value scaling): the range left on the value's
    // side is spread over the travel left on the knob's side, so the value reaches its end with
    // the knob, without a jump, and the offset between both disappears at the ends.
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

    // a knob moved from CC r0 to r1
    void knob(int k, int r0, int r1) {
        const int pg = knobPage();
        const int p = knobParam(pg, k);
        lastKnob = k;
        lastKnobAge = 0.f;
        padUsed = true;
        if (p < 0 || r0 == r1) return;
        const int n = def(p).count;
        const int t = knobTrack(pg, k, selected);
        const bool all = allTracks() && !isGlobalParam(p);
        const bool spread = clutch() && pg != PG_MIX && pg != PG_SAMPLING && (isStepParam(p) || isLockable(p));   // DOWN held
        lastKnobAll = all;
        if (!all && !spread && mode == GM_REC && seq->running && isLockable(p)) {   // REC: automation
            if (recAge[k] >= kKnobMoving || recParam[k] != p || recTrack[k] != t) {
                double off;
                recVal[k] = (float)seq->get(p, t, seq->nearestStep(t, off));
            }
            float v = moved(recVal[k], n, r0, r1);
            recVal[k] = v < 0.f ? 0.f : v > n - 1 ? (float)(n - 1) : v;
            recParam[k] = p; recTrack[k] = t; recAge[k] = 0.f;
            recLock(k);
            return;
        }
        const bool onSteps = !all && !spread && nHeld > 0 && stepView(mode) && page != PG_MIX && (isStepParam(p) || isLockable(p));
        const int ref = onSteps ? holdOrder[0] : -1;
        const int cur = seq->get(p, t, ref);
        const float nf = moved(cur + frac[k], n, r0, r1);
        int nv = (int)std::floor(nf + 0.5f);
        if (nv < 0) nv = 0;
        if (nv > n - 1) nv = n - 1;
        frac[k] = nf - nv;
        if (frac[k] > 0.5f || frac[k] < -0.5f) frac[k] = 0.f;
        const int steps = nv - cur;
        if (steps == 0) return;
        if (spread) {
            for (int j = 0; j < nHeld; j++) used[holdOrder[j]] = true;   // held pads stay as they are
            char b[32];
            std::snprintf(b, sizeof(b), "ALL STEPS: %s", def(p).name);
            message(b);
        }
        if (onSteps) {
            for (int j = 0; j < nHeld; j++) {
                const int s = holdOrder[j];
                if (mode == GM_FILL) { if (!seq->state(t, s)) seq->setState(t, s, ST_F); }
                else seq->stepOn(t, s);
                used[s] = true;
                seq->set(p, t, s == ref ? nv : seq->get(p, t, s) + steps, s);
            }
        } else if (all) {                                  // the same change on every track
            for (int tr = 0; tr < kTracks; tr++) {
                seq->set(p, tr, tr == t ? nv : seq->get(p, tr) + steps);
                if (spread) seq->spread(tr, p);
            }
        } else {
            seq->set(p, t, nv);
            if (spread) seq->spread(t, p);
        }
    }

    // ------------------------------------------------------------ SAMPLING
    bool saving() const { return pool && pool->saveState.load() != 0; }
    // the take and region shown were saved, and the sample is still in its slot
    bool alreadySaved() const {
        return sampler && savedTake == sampler->takeId && savedA == sampler->regionA && savedB == sampler->regionB
            && pool && savedSlot >= 0 && pool->get(savedSlot + 1);
    }
    void samplingPad(int i, bool press) {
        if (!sampler) return;
        if (i == SP_PLAY && !press) {                      // PLAY released: a loop stops
            if (playHeld && sampler->loop) sampler->stop();
            playHeld = false;
            return;
        }
        if (!press || (i != SP_REC && i != SP_PLAY && i != SP_CLEAR && i != SP_SAVE)) return;
        if (i == SP_PLAY) {
            if (sampler->playing) { sampler->stop(); return; }
            if (!sampler->hasTake()) { message("NO TAKE"); return; }
            sampler->play(false);
            playHeld = true;
            playAt = now;
            return;
        }
        // the save reads the take until its COPY stage is over; a second SAVE waits for the first
        if (i == SP_SAVE ? saving() : (pool && pool->takeInUse())) { message("SAVING..."); return; }
        if (i == SP_REC) {
            const int was = sampler->state;
            const int steps = rlenSteps(seq->get(P_SRLEN, 0));
            const int frames = steps > 0 ? (int)std::lround(steps * seq->stepSeconds() * sampler->sr) : 0;
            const int th = seq->get(P_STHR, 0);
            sampler->recPress(th > 0 ? std::pow(10.f, thrDb(th) / 20.f) : 0.f, frames);
            if (was == Sampler::IDLE || was == Sampler::READY) {   // new take: trim reset
                seq->set(P_SSTRT, 0, 0); seq->set(P_SSFIN, 0, 0);
                seq->set(P_SEND, 0, 127); seq->set(P_SEFIN, 0, 127);
            }
        } else if (i == SP_SAVE) {
            if (!sampler->hasTake()) { message("NO TAKE"); return; }
            if (!pool) return;
            if (alreadySaved()) {
                char b[32];
                std::snprintf(b, sizeof(b), "ALREADY SAVED (%03d)", savedSlot + 1);
                message(b);
                return;
            }
            sampler->stop();
            pool->saveReq = Pool::SaveReq{sampler->buf.data() + sampler->regionA, sampler->regionB - sampler->regionA,
                                          sampler->sr, seq->get(P_SNORM, 0) != 0, targetSlot.load()};
            saveTrack = selected;
            pendTake = sampler->takeId; pendA = sampler->regionA; pendB = sampler->regionB;
            pool->saveState.store(1, std::memory_order_release);
            message("SAVING...");
        } else if (i == SP_CLEAR) {
            sampler->clear();
            message("TAKE CLEARED");
        }
    }
    // every tick: trim region, PLAY held = loop, result of a save
    void samplingTick() {
        if (sampler) {
            const int a = seq->get(P_SSTRT, 0) * 128 + seq->get(P_SSFIN, 0);
            const int b = seq->get(P_SEND, 0) * 128 + seq->get(P_SEFIN, 0);
            sampler->setRegion(a, b);
            if (playHeld && sampler->playing && !sampler->loop && now - playAt >= kShortPress) sampler->loop = true;
            if (mode == GM_SAMPLING) {                    // one waveform column per tick
                const int c = waveScan;
                waveScan = (waveScan + 1) % 8;
                const int span = sampler->state == Sampler::READY ? sampler->len
                               : sampler->state == Sampler::REC ? sampler->stopAt : 0;
                const int x0 = (int)((int64_t)c * span / 8), x1 = (int)((int64_t)(c + 1) * span / 8);
                const int x1r = std::min(x1, sampler->len);
                const float pk = x1r > x0 ? sampler->peak(x0, x1r) : 0.f;
                waveCol[c] = (uint8_t)(pk <= 0.f ? 0 : std::min(6, 1 + (int)(pk * 6.f)));
            }
        }
        {                                                  // a target filled meanwhile: dropped
            const int ts = targetSlot.load();
            if (ts >= 0 && pool && pool->get(ts + 1)) targetSlot.store(-1);
        }
        if (pool && pool->saveState.load(std::memory_order_acquire) == 2) {
            char b[40];
            if (pool->saveResult == Pool::SAVE_POOL_FULL) std::snprintf(b, sizeof(b), "POOL FULL");
            else {
                seq->set(P_SMPL, saveTrack, pool->saveSlot + 1);
                savedTake = pendTake; savedA = pendA; savedB = pendB; savedSlot = pool->saveSlot;
                if (targetSlot.load() == pool->saveSlot) targetSlot.store(-1);
                if (pool->saveResult == Pool::SAVE_OK) std::snprintf(b, sizeof(b), "SAVED %03d %.20s", pool->saveSlot + 1, pool->saveName);
                else std::snprintf(b, sizeof(b), "WRITE FAILED (SLOT %03d)", pool->saveSlot + 1);
            }
            message(b);
            pool->saveState.store(0, std::memory_order_release);
        }
    }

    // ------------------------------------------------------------ time
    void tick(float dt) {
        const bool was = focus.here();
        focus.poll();
        focusMoved(was);
        now += dt;
        msgAge += dt;
        lastKnobAge += dt;
        blink += dt;
        if (blink >= 0.25f) blink -= 0.25f;
        for (int t = 0; t < kTracks; t++) if (flash[t] > 0.f) flash[t] -= dt;
        refreshTimer += dt;
        recTick(dt);
#if !defined(METAMODULE)
        mouseSync();
#endif
        samplingTick();
        computeLeds();
        if (!focus.here()) return;
        if (focusWait > 0.f) {
            focusWait -= dt;
            if (focusWait > 0.f) return;
            resync();
        }
        sendLeds();
    }
    void trigFlash(int t) { flash[t] = 0.08f; }

    // ------------------------------------------------------------ LEDs
    void resync() {
        std::memset(sentGrid, 0xFF, sizeof(sentGrid));
        std::memset(sentKnob, 0xFF, sizeof(sentKnob));
        if (!focus.here()) return;
        out.push(msg3(SRC_GRID, 0xB0 | kGridChannel, 0, 0));
        out.push(msg3(SRC_KNOBS, 0xB0 | focus.channel(), 0, 0));
    }

    Out ledMessage(bool knobs, int i, uint8_t c) const {
        if (knobs) {
            if (i < kPads) return msg3(SRC_KNOBS, 0x90 | focus.channel(), (uint8_t)padNote(i), c);
            return msg3(SRC_KNOBS, 0xB0 | focus.channel(), (uint8_t)(114 + i - kPads), c);
        }
        if (i < 64) return msg3(SRC_GRID, 0x90 | kGridChannel, (uint8_t)(16 * (i / 8) + i % 8), c);
        if (i < 72) return msg3(SRC_GRID, 0x90 | kGridChannel, (uint8_t)(16 * (i - 64) + 8), c);
        return msg3(SRC_GRID, 0xB0 | kGridChannel, (uint8_t)(104 + i - 72), c);
    }

    void computeLeds() {
        const bool on = blink < 0.125f;
        const Track& T = seq->track[selected];
        const Pattern& P = T.p();
        const int view = gridView();
        if (view == GM_PATTERN)
            for (int n = 0; n < 4; n++) {
                patFull[patScan / kPatterns][patScan % kPatterns] = !seq->track[patScan / kPatterns].pat[patScan % kPatterns].empty();
                patScan = (patScan + 1) % (kTracks * kPatterns);
            }
        // grid
        for (int i = 0; i < 64; i++) {
            uint8_t c = L_OFF;
            if (stepView(view)) {
                const uint8_t st = P.step[i].on;
                const bool inRange = i >= P.first && i <= P.last;
                const bool edge = i == P.first || i == P.last;
                if (inRange) {
                    if (mode == GM_FILL) {
                        c = st == ST_STEP ? L_GREEN : st == ST_F ? L_AMBER : st == ST_N ? L_RED_LOW : edge ? L_AMBER_LOW : L_OFF;
                    } else if (st & ST_N) {
                        const Step& s = P.step[i];
                        c = P.hasLocks(i) ? L_AMBER : (s.v[P_COND] != COND_ALWAYS || s.v[P_PROB] < 100 || s.v[P_MUTA] > 0) ? L_GREEN_LOW : L_GREEN;
                    } else if (edge) c = L_AMBER_LOW;
                    if (seq->running && T.pos == i) c = (st & (mode == GM_FILL ? ST_F : ST_N)) ? L_RED : L_RED_LOW;
                }
                if (held[i]) c = L_RED;
            } else if (view == GM_PATTERN) {
                const int t = i / 8, col = i % 8;
                const Track& U = seq->track[t];
                if (copySrc == t * 8 + col) c = on ? L_RED : L_OFF;
                else if (U.cur == col) c = U.target == col ? L_GREEN : (on ? L_GREEN : L_OFF);
                else if (U.target == col) c = on ? L_AMBER : L_OFF;
                else if (U.chained() && col >= U.chainLo && col <= U.chainHi) c = L_GREEN_LOW;
                else c = patFull[t][col] ? L_AMBER_LOW : L_OFF;
            } else if (view == GM_KEYS || view == GM_REC) {
                // pitch of the sample (with TUNE 0) amber, other roots faint amber
                const int d = keyDegree(i);
                c = keyHeld[i] ? L_RED : seq->pitchOf(selected, d) == 0 ? L_AMBER
                  : posMod(d, seq->scaleSize()) == 0 ? L_AMBER_LOW : L_GREEN_LOW;
            } else if (view == GM_SAMPLING) {
                c = samplingLed(i, on);
            } else if (view == GM_SAMPLES) {
                const int slot = samplesPage * 64 + i;
                const int cur = seq->get(P_SMPL, selected);
                if (pool && pool->current.load() == slot) c = on ? L_RED_LOW : L_OFF;
                else if (targetSlot.load() == slot) c = on ? L_AMBER : L_OFF;
                else if (pool && pool->get(slot + 1)) c = cur == slot + 1 ? L_AMBER : L_GREEN_LOW;
            }
            wantGrid[i] = c;
        }
        // A-H (colours of GridTrig): SOLO view: solo green, muted faint red, marked amber; MUTE view:
        // muted red, solo faint green, marked amber; other views: muted red (faint if not selected)
        const int smv = soloMuteView();
        for (int t = 0; t < kTracks; t++) {
            const Track& U = seq->track[t];
            const int owner = smv == GM_SOLO ? TB_SOLO : TB_MUTE;
            const bool picked = smv >= 0 && ((markOwner == owner && marked[t]) || (mode == smv && group[t]));
            const bool sel = t == selected;
            uint8_t c;
            if (smv == GM_SOLO) c = picked ? L_AMBER : U.solo ? L_GREEN : U.mute ? L_RED_LOW : L_OFF;
            else if (smv == GM_MUTE) c = picked ? L_AMBER : U.mute ? L_RED : U.solo ? L_GREEN_LOW : L_OFF;
            else if (seq->inFill(t)) c = on ? L_AMBER : L_OFF;
            else if (U.mute) c = sel ? L_RED : L_RED_LOW;
            else c = flash[t] > 0.f ? L_AMBER : sel ? L_GREEN : U.solo ? L_GREEN_LOW : L_OFF;
            wantGrid[64 + t] = c;
        }
        // top buttons: current mode amber, other modes faint green; 2 blinks while a track is in Fill
        for (int b = 0; b < 8; b++) {
            const int m = buttonMode(b);
            uint8_t c = L_OFF;
            if (m >= 0) c = mode == m ? (mode == GM_SAMPLES && samplesPage ? L_RED : L_AMBER) : L_GREEN_LOW;
            if (mode == GM_SAMPLING && (b == TB_SAMPLES || b == TB_RANDOM)) c = L_RED;
            if (m == GM_REC && mode == GM_REC) c = seq->running && !on ? L_OFF : L_RED;   // REC: red, blinks while recording
            if (topHeld[b]) c = L_AMBER;
            if (b == 1 && anyFill()) c = on ? L_AMBER : L_OFF;
            wantGrid[72 + b] = c;
        }
        // knob controller pads: pages
        for (int p = 0; p < kPads; p++) {
            uint8_t c = pageAvailable(p) ? L_GREEN_LOW : L_OFF;
            if (nHeld > 0 && (pageHasLocks(p) || (altPage(p) >= 0 && pageHasLocks(altPage(p))))) c = L_RED_LOW;
            if (p == pagePadOf(page)) c = page != p ? L_RED : L_AMBER;   // second page: red
            if (mode == GM_SAMPLING) c = L_OFF;
            wantKnob[p] = c;
        }
        wantKnob[kPads + AR_UP] = seq->running ? L_GREEN : L_OFF;
        wantKnob[kPads + AR_DOWN] = clutch() ? L_RED : L_OFF;
        wantKnob[kPads + AR_LEFT] = arrow[AR_LEFT] ? L_RED : L_OFF;
        wantKnob[kPads + AR_RIGHT] = arrow[AR_RIGHT] ? L_RED : L_OFF;
    }

    // SAMPLING view: LED of pad i
    uint8_t samplingLed(int i, bool on) const {
        if (!sampler) return L_OFF;
        const Sampler& S = *sampler;
        const int r = i / 8, c = i % 8;
        const bool take = S.hasTake();
        if (r == 0) {
            switch (c) {
                case SP_REC: return S.state == Sampler::REC ? L_RED : S.state == Sampler::ARMED ? (on ? L_RED : L_OFF) : L_RED_LOW;
                case SP_PLAY: return S.playing ? L_GREEN : take ? L_GREEN_LOW : L_OFF;
                case SP_SAVE: return saving() ? (on ? L_AMBER : L_OFF) : !take || alreadySaved() ? L_OFF : L_AMBER;
                case SP_CLEAR: return take ? L_RED_LOW : L_OFF;
                default: return L_OFF;
            }
        }
        if (r == 7) {                                       // input meter, -48..0 dB
            if (c == 7 && S.clipHold > 0) return L_RED;
            const float db = S.meter > 1e-6f ? 20.f * std::log10(S.meter) : -120.f;
            if (db < -48.f + 6.f * c) return L_OFF;
            return c < 5 ? L_GREEN : c < 7 ? L_AMBER : L_RED;
        }
        // rows 2-7: waveform, bottom up
        const int level = 7 - r;                            // 1..6
        if (waveCol[c] < level) return L_OFF;
        const int span = S.state == Sampler::READY ? S.len : S.state == Sampler::REC ? S.stopAt : 0;
        if (span <= 0) return L_OFF;
        const int x0 = (int)((int64_t)c * span / 8), x1 = (int)((int64_t)(c + 1) * span / 8);
        if (S.playing && (int)S.playPos >= x0 && (int)S.playPos < x1) return L_RED;
        if (S.state != Sampler::READY) return L_GREEN;
        return (x1 > S.regionA && x0 < S.regionB) ? L_GREEN : L_GREEN_LOW;
    }

    bool pageHasLocks(int pg) const {
        const Pattern& P = seq->track[selected].p();
        for (int j = 0; j < nHeld; j++)
            for (int k = 0; k < kKnobs; k++) {
                const int p = knobParam(pg, k);
                if (isLockable(p) && pg != PG_MIX && P.lock[holdOrder[j]][p - kFirstLockable] != kNoLock) return true;
            }
        return false;
    }

    // sends the LEDs that differ (a few per tick), and one LED of each controller every 50 ms
    void sendLeds() {
        int sent = 0;
        const int total = kGridLeds + kKnobLeds;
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

}  // namespace ss
