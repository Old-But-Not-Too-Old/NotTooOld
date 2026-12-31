// Panel of SeqTracker played with the mouse (VCV Rack only), included by SeqTracker.cpp after its
// display. On SeqMouseBase.inc, common with the other Seq*: folding, events, controllers button.
//   - always: tracks 1-8 on the left of the screen, lines and knob cells of the screen;
//   - unfolded: the 8 x 8 grid with its track and view buttons, the 8 pads and the 4 arrows of the
//     knob controller, drawn from the LED states of the control layer.
// It sends events (SeqTrackerMouse.inc), it changes nothing itself. Clicks that hit nothing go
// through to the module (menu, drag).

#include "SeqMouseBase.inc"

namespace {

struct SeqMouseLayer : SeqMouseBase {
    typedef SeqTrackerDisplay D;
    const float QY = 11.f, QH = 10.f;                               // rows of the grid (mm)
    const float KY = 105.8f, KH = 7.7f, AY = 115.f, AH = 9.f;       // pads, then arrows of the knob controller

    static bool oneTrack(const C& c) {                              // the screen shows every column of one track
        const int v = c.gridView();
        return v == sq::V_TRCK || (v == sq::V_GEN && c.gen.what != sq::GT_NOTE);
    }
    Hit hit(Vec px) const override {
        const Vec p = px.div(mm2px(Vec(1.f, 1.f)));
        for (int t = 0; t < sq::kTracks; t++) if (in(p, 1.7f, 12.5f + 8.8f * t, 7.9f, 8.f)) return {C::MW_TRACK, t};
        if (in(p, 3.5f, 3.f, 31.f, 6.f)) return {H_TAKE, 0};
        if (in(p, FX, FY, FW, FH)) return {H_FOLD, 0};
        const Vec s = p.minus(screen).div(unit);
        if (in(s, 0.f, 0.f, 240.f, 140.f)) {
            if (s.y >= 102.f) {
                for (int k = 0; k < sq::kKnobs; k++)
                    if (in(s, D::colX(k % 8), 102.f + k / 8 * 19.f, D::COL, 19.f)) return {C::MW_CELL, k};
                return {0, 0};
            }
            if (!module || s.y < D::TOP) return {0, 0};
            const C& c = module->ctrl;
            const int v = c.gridView(), r = (int)((s.y - D::TOP) / D::ROW);
            if (r > 7 || v == sq::V_KEYS || v == sq::V_PLAN) return {0, 0};
            if (v == sq::V_TRCK) return {C::MW_PAD, r * 8 + c.linePage};
            if (oneTrack(c) || s.x < D::X0) return {0, 0};
            return {C::MW_PAD, r * 8 + clamp((int)((s.x - D::X0) / D::COL), 0, 7)};
        }
        if (!fold || !fold->open) return {0, 0};
        for (int b = 0; b < 8; b++) {
            if (in(p, GX + b * PX, 4.f, PW, 10.5f)) return {C::MW_TOP, b};
            if (in(p, GX + 8 * PX, GY + b * QY, PW, QH)) return {C::MW_LETTER, b};
            if (in(p, GX + b * PX, KY, PW, KH)) return {C::MW_PAGE, b};
        }
        for (int i = 0; i < 64; i++) if (in(p, GX + i % 8 * PX, GY + i / 8 * QY, PW, QH)) return {C::MW_PAD, i};
        for (int a = 0; a < 4; a++) if (in(p, GX + (5 + a) * PX, AY, PW, AH)) return {C::MW_ARROW, arrowOf(a)};
        return {0, 0};
    }
    static int arrowOf(int a) {
        static const int t[4] = {sq::AR_UP, sq::AR_LEFT, sq::AR_RIGHT, sq::AR_DOWN};
        return t[a];
    }

    // ---- texts
    static const char* letterName(int b) {
        static const char* t[8] = {"LINE", "TRCK", "PATT", "KEYS", "GEN", "PERF", "UNDO", "REDO"};
        return t[b];
    }
    static const char* letterHold(int b) {
        static const char* t[8] = {"+ page", "+ last", "+ all", "", "+ magic", "+ mute", "+ clear", "+ copy"};
        return t[b];
    }
    static const char* pageName(int p) {
        static const char* t[8] = {"LINE", "TRCK", "ROW", "SETUP", "", "SONG", "FILL", "PRES"};
        return t[p];
    }
    void help(Hit h, char* b, int n) const override {
        static const char* letter[8] = {"Lines of the 8 tracks. Held: choose the page",
            "Lines of the track. Held + pad: last line", "Patterns. Held + pad: that row on all tracks",
            "Keyboard. Again: record", "Generator. Again: another draw. Held + track: magic",
            "Effects. Again: all off. Held + track: mute", "Undo. Held: clear a line, pattern, track", "Redo. Held: copy, then where"};
        static const char* page[8] = {"Knobs: line held, or the new lines", "Knobs: settings of the track",
            "Knobs: note and velocity of 8 tracks", "Knobs: tempo, scale, clock", "", "Song. Again: on / off",
            "Fill, while held", "Presets. H held: save. G held: delete"};
        const C& c = module->ctrl;
        const int i = h.i;
        b[0] = 0;
        switch (h.what) {
            case C::MW_TRACK: std::snprintf(b, n, "Track %d. Right click: mute", i + 1); break;
            case C::MW_TOP:
                std::snprintf(b, n, c.right[sq::B_PERF] ? "Track %d: mute" : c.right[sq::B_CLEAR] ? "Track %d: clear the pattern" :
                    c.right[sq::B_GEN] ? "Track %d: magic" : c.gridView() == sq::V_PERF ? "Track %d: with / without effects" : "Track %d", i + 1);
                break;
            case C::MW_LETTER: std::snprintf(b, n, "%s", letter[i]); break;
            case C::MW_PAGE: std::snprintf(b, n, "%s", page[i]); break;
            case C::MW_ARROW:
                std::snprintf(b, n, "%s", i == sq::AR_UP ? (c.stepFirst >= 0 ? "Play from the step held" : "Play / stop") :
                    i == sq::AR_DOWN ? "Knobs: all the lines of the pattern" : c.gridView() == sq::V_KEYS ? "Octave" : "Page of 8 lines. Both: follow");
                break;
            case C::MW_CELL: {
                const int p = sq::knobParam(c.knobPage(), i);
                if (p >= 0) std::snprintf(b, n, p == sq::P_NOTE ? "%s: drag" : "%s: drag. Double click: default", sq::paramName(p, module->seq.track[c.trackOf(i)].type(), true));
                break;
            }
            case C::MW_PAD: padHelp(i, b, n); break;
        }
    }
    void padHelp(int i, char* b, int n) const {
        const C& c = module->ctrl;
        const int v = c.gridView(), t = i % 8 + 1, r = i / 8 + 1;
        const bool clear = c.right[sq::B_CLEAR], copy = c.right[sq::B_COPY];
        const char* to = c.copyFrom >= 0 ? "Copy here" : "Copy this one";
        if (v == sq::V_PLAN) std::snprintf(b, n, "Track %d, lines %d-%d", t, r * 8 - 7, r * 8);
        else if (v == sq::V_KEYS) std::snprintf(b, n, c.rec ? "Play and record" : "Play");
        else if (v == sq::V_PERF) std::snprintf(b, n, c.right[sq::B_PERF] && c.view == sq::V_PERF ? "Lock / free" : "While pressed. Right click: stays");
        else if (v == sq::V_GEN) std::snprintf(b, n, "Fill track %d", t);
        else if (v == sq::V_PRES) std::snprintf(b, n, "Preset %d: %s", i + 1, copy ? "save" : clear ? "delete" : "recall at the next bar");
        else if (v == sq::V_PATT && c.right[sq::B_PATT] && !copy) std::snprintf(b, n, "All tracks: pattern %d", r);
        else if (c.right[sq::B_TRCK]) std::snprintf(b, n, "Last line of the pattern");
        else if (clear) std::snprintf(b, n, "Clear");
        else if (copy) std::snprintf(b, n, "%s", to);
        else if (v == sq::V_PATT) std::snprintf(b, n, "Track %d, pattern %d. Right click + pad: chain", t, r);
        else if (v == sq::V_SONG) std::snprintf(b, n, "Step %d: on / off. Right click: hold", C::stepOf(i) + 1);
        else {
            const int x = c.cellOf(i, v);
            std::snprintf(b, n, "Track %d, line %d: on / off. Right click: hold", x / sq::kLines + 1, x % sq::kLines + 1);
        }
    }
    // a: small, in the corner; b: what the pad has or plays
    void padText(int i, int v, char* a, char* b, int n) const {
        const C& c = module->ctrl;
        const sq::Seq& q = module->seq;
        const int t = i % 8, r = i / 8;
        a[0] = b[0] = 0;
        if (v == sq::V_PLAN) std::snprintf(b, n, "%d-%d", r * 8 + 1, r * 8 + 8);
        else if (v == sq::V_PATT) {
            const sq::Track& T = q.track[t];
            std::snprintf(a, n, "%d", r + 1);
            if (c.patFull[t][r] || T.pat[r].rep) std::snprintf(b, n, T.pat[r].rep ? "%dx%d" : "%d", T.pat[r].last + 1, T.pat[r].rep + 1);
        } else if (v == sq::V_KEYS) {
            const sq::Line l = c.keyLine(i);
            if (q.track[c.selected].type() == sq::TT_DRUM) std::snprintf(b, n, "%d", l.vel);
            else q.formatNote(c.selected, l, b, n);
        } else if (v == sq::V_PERF) {
            std::snprintf(a, n, "%s", sq::perfName(t, false));
            std::snprintf(b, n, "%s", sq::perfValue(t, r));
        } else if (v == sq::V_SONG) {
            const sq::SongStep& x = q.song[C::stepOf(i)];
            std::snprintf(a, n, "%d", C::stepOf(i) + 1);
            if (x.row) std::snprintf(b, n, "%dx%d", x.row, x.rep + 1);
        } else if (v == sq::V_PRES) std::snprintf(b, n, "%d", i + 1);
        else {
            const int x = c.cellOf(i, v), lt = x / sq::kLines, s = x % sq::kLines;
            const sq::Track& T = q.track[lt];
            const sq::Line& l = T.p().line[s];
            if (s > T.p().last && l.empty()) return;
            std::snprintf(a, n, "%d", s + 1);
            if (sq::sounds(T.type(), l.note)) q.formatNote(lt, l, b, n);
            else if (l.hasCmd()) sq::cmdName(l.cmd[0] ? l.cmd[0] : l.cmd[1], b, n);
        }
    }

    void draw(const DrawArgs& args) override {
        if (!start(args)) return;
        const C* c = module ? &module->ctrl : nullptr;
        char b[8];
        // tracks: selected, muted, pattern played; a bar = it plays
        for (int t = 0; t < sq::kTracks; t++) {
            const float y = 12.5f + 8.8f * t;
            NVGcolor col = led(sq::L_OFF);
            int pat = 0;
            if (module) {
                const sq::Track& T = module->seq.track[t];
                const bool sel = t == c->selected;
                col = led(T.mute ? (sel ? sq::L_RED : sq::L_RED_LOW) : sel ? sq::L_GREEN : sq::L_OFF);
                pat = T.cur;
            }
            button(1.7f, y, 7.9f, 8.f, col, false);
            std::snprintf(b, sizeof(b), "%d", t + 1);
            text(4.3f, y + 3.9f, ink(col), b, 4.6f);
            const char l[3] = {'P', (char)('1' + pat), 0};
            text(7.4f, y + 4.1f, ink(col), l, 2.4f);
            if (c && c->flash[t] > 0.f) rect(2.6f, y + 6.7f, 6.1f, 0.8f, nvgRGB(0xff, 0xb0, 0x20));
        }
        drawCommon();
        if (fold && fold->open && module) drawGrid(*c);
        drawFrame();
    }

    void drawGrid(const C& c) {
        const float x0 = FOLD_W0 * 5.08f, mid = PW / 2.f;
        char a[24], b[24];
        rect(x0, 0.f, (FOLD_W1 - FOLD_W0) * 5.08f, 128.5f, nvgRGB(0x17, 0x18, 0x1c));
        const int v = c.gridView();
        for (int k = 0; k < 8; k++) {
            static const char* types[sq::kTypes] = {"NOTE", "DRUM", "MOD"};
            const float x = GX + k * PX;
            NVGcolor col = led(c.wantGrid[72 + k]);
            button(x, 4.f, PW, 10.5f, col, c.topHeld[k]);
            std::snprintf(b, sizeof(b), "%d", k + 1);
            text(x + mid, 8.f, ink(col), b, 5.f);
            text(x + mid, 12.2f, ink(col), module->seq.track[k].mute ? "MUTED" : types[module->seq.track[k].type()], 2.3f);

            const float rx = GX + 8 * PX, ry = GY + k * QY;
            col = led(c.wantGrid[64 + k]);
            button(rx, ry, PW, QH, col, c.right[k]);
            const char l[2] = {(char)('A' + k), 0};
            text(rx + 1.f, ry + 2.f, ink(col), l, 2.5f, NVG_ALIGN_LEFT);
            text(rx + mid, ry + 5.f, ink(col), k == sq::B_KEYS && c.rec ? "REC" : letterName(k), 3.2f);
            text(rx + mid, ry + 8.3f, ink(col), letterHold(k), 2.1f);

            if (k == 4) continue;                                   // nothing on this pad
            col = led(c.wantKnob[k]);
            button(x, KY, PW, KH, col, k == sq::kFillPad && c.fillHeld);
            text(x + mid, KY + KH / 2.f + 0.1f, ink(col), pageName(k), 3.f);
        }
        for (int i = 0; i < 64; i++) {
            const float x = GX + i % 8 * PX, y = GY + i / 8 * QY;
            const NVGcolor col = led(c.wantGrid[i]);
            button(x, y, PW, QH, col, c.ms.pad[i]);
            padText(i, v, a, b, sizeof(b));
            NVGcolor dim = ink(col);
            dim.a = 0.75f;
            text(x + 0.9f, y + 2.f, dim, a, 2.3f, NVG_ALIGN_LEFT);
            text(x + mid, y + (a[0] ? 6.2f : 5.1f), ink(col), b, std::strlen(b) > 4 ? 3.1f : 3.7f);
        }
        for (int k = 0; k < 4; k++) {
            static const char* name[4] = {"", "<", ">", "ALL"};
            const float x = GX + (5 + k) * PX, m = mm2px(1.f);
            const int ar = arrowOf(k);
            const bool on = ar == sq::AR_UP ? module->seq.running : c.arrow[ar];
            const NVGcolor col = on ? led(ar == sq::AR_UP ? sq::L_GREEN : sq::L_AMBER) : nvgRGB(0x33, 0x36, 0x3b);
            button(x, AY, PW, AH, col, ar != sq::AR_UP && c.arrow[ar]);
            text(x + mid, AY + 4.6f, ink(col), name[k], k == 3 ? 3.2f : 5.f);
            if (k) continue;
            nvgBeginPath(vg);                                       // play
            nvgMoveTo(vg, (x + mid - 1.6f) * m, (AY + 2.4f) * m);
            nvgLineTo(vg, (x + mid + 2.2f) * m, (AY + 4.5f) * m);
            nvgLineTo(vg, (x + mid - 1.6f) * m, (AY + 6.6f) * m);
            nvgClosePath(vg);
            nvgFillColor(vg, ink(col));
            nvgFill(vg);
        }
        drawHelp(5 * PX - 1.f);
    }
};

// Song shown in the module browser of Rack and on the screenshots of the VCV Library
SEQ_MODULE* newDemo() {
    SEQ_MODULE* m = new SEQ_MODULE;
    demoThreads(m);
    sq::Seq& q = m->seq;
    q.rng.seed(7);
    q.scale = 2;                                                    // A minor
    q.root = 9;
    static const uint8_t types[sq::kTracks] = {sq::TT_NOTE, sq::TT_NOTE, sq::TT_DRUM, sq::TT_DRUM, sq::TT_DRUM, sq::TT_MOD, sq::TT_NOTE, sq::TT_NOTE};
    for (int t = 0; t < sq::kTracks; t++) q.set(sq::P_TYPE, t, types[t]);
    static const struct { uint8_t t, s; int8_t note; uint8_t vel, cmd; int8_t val; } lines[] = {
        {0, 0, -7, 100, 0, 0}, {0, 3, -7, 80, 0, 0}, {0, 6, -4, 100, sq::C_GLD, 8}, {0, 8, -7, 100, 0, 0}, {0, 11, -5, 100, 0, 0}, {0, 14, -7, 90, sq::C_RTR, 2},
        {1, 1, 0, 100, 0, 0}, {1, 2, 2, 90, 0, 0}, {1, 5, 4, 100, sq::C_ACC, 2}, {1, 7, 1, 100, 0, 0}, {1, 10, 7, 80, 0, 0}, {1, 13, 4, 100, 0, 0},
        {2, 0, 0, 120, 0, 0}, {2, 4, 0, 120, 0, 0}, {2, 8, 0, 120, 0, 0}, {2, 12, 0, 120, 0, 0},
        {3, 4, 0, 110, 0, 0}, {3, 7, 0, 60, sq::C_RUP, 4}, {3, 12, 0, 110, 0, 0},
        {4, 0, 0, 60, 0, 0}, {4, 2, 0, 100, 0, 0}, {4, 4, 0, 60, 0, 0}, {4, 6, 0, 100, 0, 0}, {4, 8, 0, 60, 0, 0}, {4, 10, 0, 100, 0, 0}, {4, 14, 0, 100, 0, 0},
        {5, 0, 127, 0, 0, 0}, {5, 4, 30, 127, sq::C_GLD, 64}, {5, 12, 64, 60, 0, 0},
        {6, 0, 0, 90, 0, 0}, {6, 5, 3, 90, 0, 0}, {6, 8, 3, 90, 0, 0}, {7, 3, 4, 90, 0, 0}, {7, 6, 2, 90, sq::C_RTR, 3}, {7, 11, 7, 90, 0, 0}};
    for (const auto& x : lines) {
        sq::Line& l = q.track[x.t].pat[0].line[x.s];
        l.note = types[x.t] == sq::TT_MOD ? (uint8_t)(sq::N_FIRST + x.note) : sq::noteOfDegree(x.note);
        l.vel = x.vel;
        l.cmd[0] = x.cmd;
        l.val[0] = (uint8_t)(x.cmd ? x.val - sq::cmdDef(x.cmd).offset : 0);
    }
    demoPlay(m, 0.66f);
    return m;
}

}  // namespace
