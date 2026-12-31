// Panel of a Seq* module played with the mouse (VCV Rack only), included by the module's .cpp after its
// display: `sq` = namespace of its control layer, SEQ_MODULE = its module class.
// SEQ_SAMPLING (SeqSampler): SAMPLING view, pool of samples instead of sounds, notes relative to the sample.
//   - SeqMouseLayer (on SeqMouseBase.inc, common with SeqTracker) covers the whole panel: tracks A-H on the left of the screen, controllers button,
//     knob cells / page tabs / steps of the screen, and the 8 x 8 grid of the unfolded part, drawn from
//     the LED states of the control layer. It sends events (SeqMouse.inc), it changes nothing itself;
// Clicks that hit nothing go through to the module (menu, drag).

#include "SeqMouseBase.inc"

// Anonymous namespace: these classes differ from one module to the other under the same names, the
// linker would keep only one.
namespace {

struct SeqMouseLayer : SeqMouseBase {
    Hit hit(Vec px) const override {
        const Vec p = px.div(mm2px(Vec(1.f, 1.f)));
        for (int t = 0; t < sq::kTracks; t++) if (in(p, 1.7f, 12.5f + 8.8f * t, 7.9f, 8.f)) return {C::MW_TRACK, t};
        if (in(p, 3.5f, 3.f, 31.f, 6.f)) return {H_TAKE, 0};
        if (in(p, 133.3f, 35.f, 6.4f, 25.f)) return {H_FOLD, 0};
        const Vec s = p.minus(screen).div(unit);
        if (in(s, 0.f, 0.f, 240.f, 140.f)) {
            if (s.y >= 126.f) return {C::MW_PAGE, clamp((int)(s.x / 30.f), 0, 7)};
            for (int k = 0; k < sq::kKnobs; k++)
                if (in(s, SEQ_DISPLAY::cellX(k), SEQ_DISPLAY::cellY(k), 28.f, 20.f)) return {C::MW_CELL, k};
            if (module && module->ctrl.page == sq::PG_TRIG && sq::stepView(module->ctrl.gridView()) && in(s, 92.f, 1.f, 56.f, 56.f))
                return {C::MW_PAD, (int)((s.y - 1.f) / 7.f) * 8 + (int)((s.x - 92.f) / 7.f)};
            return {0, 0};
        }
        if (!fold || !fold->open) return {0, 0};
        for (int b = 0; b < 8; b++) if (in(p, GX + b * PX, 4.f, PW, 10.5f)) return {C::MW_TOP, b};
        for (int t = 0; t < 8; t++) if (in(p, GX + 8 * PX, GY + t * PY, PW, PH)) return {C::MW_LETTER, t};
        for (int i = 0; i < 64; i++) if (in(p, GX + i % 8 * PX, GY + i / 8 * PY, PW, PH)) return {C::MW_PAD, i};
        static const int arrows[3] = {sq::AR_LEFT, sq::AR_RIGHT, sq::AR_DOWN};
        for (int a = 0; a < 3; a++) if (in(p, GX + (6 + a) * PX, 115.f, PW, 9.f)) return {C::MW_ARROW, arrows[a]};
        return {0, 0};
    }

    // ---- texts
    const char* hold(int b) const {                                 // what button b does while held
        if (module && module->ctrl.mode == sq::GM_PATTERN && b < 2) return b ? "+ copy" : "+ clear";
        return topHold(b);
    }
    static const char* topHold(int b) {
#ifdef SEQ_SAMPLING
        static const char* t[8] = {"+ range", "+ euclid", "+ all tracks", "", "+ 6: record", "+ random", "", ""};
        return t[b];
    }
    static void noteName(int semis, char* b, int n) { std::snprintf(b, n, semis ? "%+d" : "%d", semis); }   // 0 = pitch of the sample
    // name of sample s (0..127), empty: none. The loader thread frees no sample between uiEnter and uiLeave.
    bool slotName(int s, char* b, int n) const {
        module->pool.uiEnter();
        const sq::Sample* p = module->pool.get(s + 1);
        std::snprintf(b, n, "%s", p ? p->name.c_str() : "");
        module->pool.uiLeave();
        return p != nullptr;
    }
#else
        static const char* t[8] = {"+ range", "+ euclid", "+ all tracks", "", "", "+ random", "", ""};
        return t[b];
    }
    static void noteName(int semis, char* b, int n) {               // 0 = C4
        static const char* t[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        std::snprintf(b, n, "%s%d", t[sq::posMod(semis, 12)], 4 + sq::floorDiv(semis, 12));
    }
    bool slotName(int s, char* b, int n) const {                    // name of sound s (0..127), empty: none
        const sq::Sound* p = module->pool.get(s + 1);
        std::snprintf(b, n, "%s", p ? p->name : "");
        return p != nullptr;
    }
#endif
    int stepNote(int s) const {
        const sq::Seq& q = module->seq;
        return q.pitchOf(module->ctrl.selected, q.get(sq::P_NOTE, module->ctrl.selected, s) + sq::def(sq::P_NOTE).offset);
    }
    int keyNote(int i) const { return module->seq.pitchOf(module->ctrl.selected, module->ctrl.keyDegree(i)); }
    // what a click would do
    void help(Hit h, char* b, int n) const override {
        const C& c = module->ctrl;
        const int v = c.gridView(), i = h.i;
        const char L = (char)('A' + (h.what == C::MW_PAD ? i / 8 : i));
        b[0] = 0;
        switch (h.what) {
            case C::MW_PAD:
                if (v == sq::GM_PATTERN) {
                    if (c.patternsShown()) std::snprintf(b, n, "All tracks to pattern %d", i % 8 + 1);
                    else if (c.clearing()) std::snprintf(b, n, "Clear pattern %c%d", L, i % 8 + 1);
                    else if (c.copying()) std::snprintf(b, n, c.copySrc < 0 ? "Copy pattern %c%d" : "Copy to %c%d", L, i % 8 + 1);
                    else if (c.patHeld[i / 8] >= 0 && c.patHeld[i / 8] != i % 8) std::snprintf(b, n, "Track %c: chain up to pattern %d", L, i % 8 + 1);
                    else std::snprintf(b, n, "Track %c: pattern %d. Right click = start of a chain", L, i % 8 + 1);
                } else if (v == sq::GM_KEYS || v == sq::GM_REC) {
                    char t[8];
                    noteName(keyNote(i), t, sizeof(t));
                    std::snprintf(b, n, "%s %s. Right click = hold", v == sq::GM_REC ? "Record" : "Play", t);
#ifdef SEQ_SAMPLING
                } else if (v == sq::GM_SAMPLING) {
                    const bool playing = module->sampler.playing;
                    std::snprintf(b, n, "%s", i == sq::SP_REC ? "Record: start / stop" : i == sq::SP_PLAY ? (playing ? "Stop" : "Play the take. Right click = loop")
                        : i == sq::SP_CLEAR ? "Clear the take" : i == sq::SP_SAVE ? "Save the take as a sample of the track" : "");
                } else if (v == sq::GM_SAMPLES) {
                    const int s = c.samplesPage * 64 + i;
                    char nm[28];
                    const bool full = slotName(s, nm, sizeof(nm));
                    if (c.topHeld[sq::TB_RANGE]) std::snprintf(b, n, full ? "Remove %03d from the pool" : "", s + 1);
                    else if (full) std::snprintf(b, n, "Track %c: %03d %s", 'A' + c.selected, s + 1, nm);
                    else std::snprintf(b, n, "Slot %03d: target of the next file or take", s + 1);
#else
                } else if (v == sq::GM_SOUNDS) {
                    const int s = c.soundsPage * 64 + i;
                    char nm[28];
                    const bool full = slotName(s, nm, sizeof(nm));
                    if (c.topHeld[sq::TB_RANGE]) std::snprintf(b, n, full ? "Clear slot %03d" : "", s + 1);
                    else if (c.topHeld[sq::TB_RANDOM] || !full) std::snprintf(b, n, "Save the sound of track %c in slot %03d", 'A' + c.selected, s + 1);
                    else std::snprintf(b, n, "Load %03d %s", s + 1, nm);
#endif
                } else if (c.topHeld[sq::TB_RANGE]) std::snprintf(b, n, "Range: first step, then last step");
                else if (c.topHeld[sq::TB_FILL]) std::snprintf(b, n, "Euclidean fill: %d steps", i + 1);
                else if (c.held[i]) std::snprintf(b, n, "Release step %d", i + 1);
                else if (c.nHeld > 0) std::snprintf(b, n, "Copy step %d here. Right click = hold too", c.firstHeld() + 1);
                else std::snprintf(b, n, "Step %d: on / off. Right click = hold", i + 1);
                break;
            case C::MW_TRACK: std::snprintf(b, n, "Track %c: select. Right click = mute", L); break;
            case C::MW_LETTER:
                if (c.topHeld[sq::TB_RANGE]) std::snprintf(b, n, c.mode == sq::GM_REC ? "Erase track %c while held" : "Clear track %c (patterns and sound)", L);
                else if (c.topHeld[sq::TB_FILL]) std::snprintf(b, n, "Fill on track %c", L);
                else if (c.topHeld[sq::TB_RANDOM]) std::snprintf(b, n, "Random notes on track %c", L);
                else if (c.soloMuteView() >= 0) std::snprintf(b, n, c.soloMuteView() == sq::GM_SOLO ? "Solo track %c" : "Mute track %c", L);
                else if (c.mode == sq::GM_REC) std::snprintf(b, n, "Play and record track %c", L);
                else std::snprintf(b, n, "Select track %c. Right click = hold", L);
                break;
            case C::MW_TOP:
                if (c.topHeld[i]) std::snprintf(b, n, "Release button %d", i + 1);
                else if (i == 0 && c.nHeld > 0) std::snprintf(b, n, "Reset the steps held");
                else if (i == 0 && c.lettersOnly()) std::snprintf(b, n, "Reset all the steps of the tracks held");
                else if (i == 1 && c.lettersOnly()) std::snprintf(b, n, "Clear the steps of the tracks held");
                else if (i == 1 && c.topHeld[0]) std::snprintf(b, n, "Continuous Fill: on / off");
                else if (i < 3 && i != 1 && c.topHeld[1]) std::snprintf(b, n, i ? "Rotate right" : "Rotate left");
#ifdef SEQ_SAMPLING
                else if (i == 5 && c.topHeld[4]) std::snprintf(b, n, c.mode == sq::GM_SAMPLING ? "Leave the SAMPLING view" : "SAMPLING view: record a sample");
#endif
                else if (i < 2 && c.topHeld[2]) std::snprintf(b, n, i ? "Recall all the tracks" : "Save all the tracks (temporary)");
                else std::snprintf(b, n, "%s.%s%s", sq::gridModeName(sq::buttonMode(i)), hold(i)[0] ? " Right click = hold " : "", hold(i));
                break;
            case C::MW_PAGE: std::snprintf(b, n, sq::pageAvailable(i) ? "Page %s. Right click = hold: all tracks" : "No page here", sq::pageName(i)); break;
            case C::MW_CELL:
                if (sq::knobParam(c.knobPage(), i) >= 0)
                    std::snprintf(b, n, c.allTracks() ? "Drag: all the tracks" : c.clutch() ? "Drag: all the steps" : c.nHeld && sq::stepView(c.mode) ? "Drag: the steps held" : "Drag: the track. Ctrl = fine");
                break;
            case C::MW_ARROW:
                if (i == sq::AR_DOWN) std::snprintf(b, n, c.clutch() ? "Release" : "Hold: the knobs act on all the steps");
                else if (c.anyPagePad()) std::snprintf(b, n, i == sq::AR_LEFT ? "Reset this page" : "Random values on this page");
                else if (c.nHeld) std::snprintf(b, n, i == sq::AR_LEFT ? "Clear the locks of this page" : "Clear all the locks");
                else std::snprintf(b, n, i == sq::AR_LEFT ? "Previous track" : "Next track");
                break;
        }
    }

    void draw(const DrawArgs& args) override {
        if (!start(args)) return;
        const NVGcolor OFF = led(0);
        const C* c = module ? &module->ctrl : nullptr;
        char b[64];
        // tracks: pattern played, selected, muted, solo; a bar = it plays
        for (int t = 0; t < sq::kTracks; t++) {
            const float y = 12.5f + 8.8f * t;
            NVGcolor col = OFF;
            int pat = 0;
            bool hit = false;
            if (module) {
                const sq::Track& T = module->seq.track[t];
                const bool sel = t == c->selected;
                col = led(T.mute ? (sel ? sq::L_RED : sq::L_RED_LOW) : sel ? sq::L_GREEN : T.solo ? sq::L_GREEN_LOW : sq::L_OFF);
                pat = T.cur;
                hit = c->flash[t] > 0.f;
            }
            button(1.7f, y, 7.9f, 8.f, col, false);
            const char l[2] = {(char)('A' + t), 0};
            text(4.3f, y + 3.9f, ink(col), l, 4.6f);
            std::snprintf(b, sizeof(b), "%d", pat + 1);
            text(7.6f, y + 4.1f, ink(col), b, 3.3f);
            if (hit) rect(2.6f, y + 6.7f, 6.1f, 0.8f, nvgRGB(0xff, 0xb0, 0x20));
        }
        drawCommon();
        if (fold && fold->open) drawGrid(c);
        drawFrame();
    }

    void drawGrid(const C* c) {
        const float x0 = FOLD_W0 * 5.08f;
        char a[24], b[64];
        rect(x0, 0.f, (FOLD_W1 - FOLD_W0) * 5.08f, 128.5f, nvgRGB(0x17, 0x18, 0x1c));
        for (int k = 0; k < 8; k++) {
            const float x = GX + k * PX;
            const NVGcolor col = led(c->wantGrid[72 + k]);
            button(x, 4.f, PW, 10.5f, col, c->topHeld[k]);
            std::snprintf(b, sizeof(b), "%d", k + 1);
            text(x + PW / 2.f, 6.3f, ink(col), b, 2.9f);
            text(x + PW / 2.f, 9.3f, ink(col), sq::gridModeName(sq::buttonMode(k)), 2.65f);
            text(x + PW / 2.f, 12.2f, ink(col), hold(k), 2.1f);
        }
        const int v = c->gridView();
        for (int i = 0; i < 64; i++) {
            const float x = GX + i % 8 * PX, y = GY + i / 8 * PY;
            const NVGcolor col = led(c->wantGrid[i]);
            button(x, y, PW, PH, col, sq::stepView(v) ? c->held[i] : c->ms.pad[i]);
            a[0] = b[0] = 0;
            float size = 3.6f;
            if (sq::stepView(v)) {
                std::snprintf(a, sizeof(a), "%d", i + 1);
                if (module->seq.state(c->selected, i)) noteName(stepNote(i), b, sizeof(b));
            } else if (v == sq::GM_PATTERN) {
                std::snprintf(b, sizeof(b), "%c%d", 'A' + i / 8, i % 8 + 1);
#ifdef SEQ_SAMPLING
            } else if (v == sq::GM_SAMPLING) {
                std::snprintf(b, sizeof(b), "%s", i == sq::SP_REC ? "REC" : i == sq::SP_PLAY ? "PLAY" : i == sq::SP_CLEAR ? "CLEAR" : i == sq::SP_SAVE ? "SAVE" : "");
                size = 2.8f;
            } else if (v == sq::GM_SAMPLES) {
                const int s = c->samplesPage * 64 + i;
#else
            } else if (v == sq::GM_SOUNDS) {
                const int s = c->soundsPage * 64 + i;
#endif
                std::snprintf(a, sizeof(a), "%03d", s + 1);
                slotName(s, b, 8);
                size = 2.5f;
            } else noteName(keyNote(i), b, sizeof(b));
            NVGcolor dim = ink(col);
            dim.a = 0.75f;
            text(x + 0.9f, y + 2.f, dim, a, 2.5f, NVG_ALIGN_LEFT);
            text(x + PW / 2.f, y + 6.6f, ink(col), b, size);
        }
        for (int t = 0; t < 8; t++) {
            const float x = GX + 8 * PX, y = GY + t * PY;
            const NVGcolor col = led(c->wantGrid[64 + t]);
            const sq::Track& T = module->seq.track[t];
            button(x, y, PW, PH, col, c->letterHeld[t]);
            const char l[2] = {(char)('A' + t), 0};
            text(x + PW / 2.f, y + 4.6f, ink(col), l, 5.f);
            text(x + PW / 2.f, y + 8.9f, ink(col), T.mute ? "MUTED" : T.solo ? "SOLO" : "", 2.3f);
        }
        static const char* an[3] = {"<", ">", "ALL"};
        for (int k = 0; k < 3; k++) {
            const float x = GX + (6 + k) * PX;
            const NVGcolor col = k == 2 && c->clutch() ? led(sq::L_AMBER) : nvgRGB(0x33, 0x36, 0x3b);
            button(x, 115.f, PW, 9.f, col, k == 2 && c->clutch());
            text(x + PW / 2.f, 119.6f, ink(col), an[k], k < 2 ? 5.f : 3.2f);
        }
        drawHelp(73.5f);
    }
};

}  // namespace

#include "SeqDemo.inc"
