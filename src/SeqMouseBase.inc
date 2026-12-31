// Common part of the mouse layer of the Seq* modules (VCV Rack only), included by SeqMousePanel.inc
// (SeqFM, SeqTwine, SeqSampler) and SeqTrackerPanel.inc: `sq` = namespace of the control layer,
// SEQ_MODULE = module class.
//   - SeqFold unfolds the panel to the right (PanelFold.hpp) and brings the neighbours back;
//   - SeqMouseBase turns clicks, drags and keys into events (MouseEvent) sent to the audio thread, and
//     has the drawing helpers. What is under the mouse (hit) and what it does (help) are the module's.
// Anonymous namespace: these classes differ from one module to the other under the same names, the
// linker would keep only one.
namespace {

static const int FOLD_W0 = 28, FOLD_W1 = 53;                       // HP

struct SeqFold {
    ModuleWidget* mw = nullptr;
    SEQ_MODULE* module = nullptr;
    bool open = false;
    std::vector<panelfold::Pushed> pushed;

    static int hp(float px) { return (int)std::lround(px / RACK_GRID_WIDTH); }
    void init(ModuleWidget* w, SEQ_MODULE* m) {                     // widget created: state of the patch
        mw = w;
        module = m;
        if (!m) {                                                   // module browser: shown unfolded
            open = true;
            mw->box.size.x = FOLD_W1 * RACK_GRID_WIDTH;
            return;
        }
        open = m->fold.open;
        pushed = m->fold.pushed;
        if (m->fold.id != m->id) pushed.clear();                    // a copy: its neighbours are not those
        m->fold.loaded = false;
        if (open) mw->box.size.x = FOLD_W1 * RACK_GRID_WIDTH;
        store();
    }
    void store() {
        module->fold.open = open;
        module->fold.pushed = pushed;
        module->fold.id = module->id;
    }
    void step() {                                                   // a preset does not fold the panel
        if (module && module->fold.loaded) { module->fold.loaded = false; store(); }
    }
    void toggle() {
        app::RackWidget* rack = APP->scene->rack;
        const float x0 = mw->box.pos.x;
        std::vector<panelfold::Item> row;
        for (ModuleWidget* o : rack->getModules())
            if (o != mw && o->module && std::fabs(o->box.pos.y - mw->box.pos.y) < 1.f)
                row.push_back(panelfold::Item{o->module->id, hp(o->box.pos.x - x0), hp(o->box.size.x)});
        const std::vector<panelfold::Move> moves = open ? panelfold::close(row, 0, FOLD_W0, FOLD_W1, pushed)
                                                        : panelfold::open(row, 0, FOLD_W0, FOLD_W1, pushed);
        if (open) pushed.clear();
        open = !open;
        mw->box.size.x = (open ? FOLD_W1 : FOLD_W0) * RACK_GRID_WIDTH;
        for (const panelfold::Move& m : moves)
            if (ModuleWidget* o = rack->getModule(m.id)) o->box.pos.x = x0 + m.x * RACK_GRID_WIDTH;
        rack->setModulePosForce(mw, mw->box.pos);                   // nothing overlaps: only updates the expanders
        store();
    }
};

// ---- module shown when there is none (browser): newDemo() of SeqDemo.inc / SeqTrackerPanel.inc
void demoThreads(SEQ_MODULE* m) {                                  // outside the engine: no MIDI, no files
    m->stopThreads = true;
    if (m->midiThread.joinable()) m->midiThread.join();
#ifdef SEQ_SAMPLING
    if (m->loaderThread.joinable()) m->loaderThread.join();
#endif
}
void demoMouse(sq::Control& c, int what, int act, int i) {
    sq::Control::MouseEvent e;
    e.what = (uint8_t)what;
    e.act = (uint8_t)act;
    e.i = (int16_t)i;
    e.v = 0.f;
    c.mouse(e);
}
void demoPlay(SEQ_MODULE* m, float seconds) {
    demoMouse(m->ctrl, sq::Control::MW_ARROW, sq::Control::MA_DOWN, sq::AR_UP);
    demoMouse(m->ctrl, sq::Control::MW_ARROW, sq::Control::MA_UP, sq::AR_UP);
    Module::ProcessArgs a;
    a.sampleRate = 48000.f;
    a.sampleTime = 1.f / a.sampleRate;
    for (a.frame = 0; a.frame < (int64_t)(seconds * a.sampleRate); a.frame++) m->process(a);
    m->ctrl.msgAge = 1e9f;                                          // no message left on the screen
}

struct SeqMouseBase : Widget {
    typedef sq::Control C;
    struct Hit {
        int what, i;
        bool operator==(const Hit& o) const { return what == o.what && i == o.i; }
    };
    enum { H_FOLD = 100, H_TAKE };

    SEQ_MODULE* module = nullptr;
    std::unique_ptr<SEQ_MODULE> demo;                               // module browser: `module` is this one, only drawn
    SeqFold* fold = nullptr;
    NVGcontext* vg = nullptr;
    Vec screen;                                                     // top left corner of the screen (mm)
    float unit = 0.5f;                                              // mm per unit of its 240 x 140 canvas

    // ---- layout (mm)
    const float GX = FOLD_W0 * 5.08f + 6.8f, PX = 12.6f, PW = 11.6f, GY = 17.f, PY = 12.f, PH = 11.f;

    static bool in(Vec p, float x, float y, float w, float h) { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
    float FX = 133.3f, FY = 35.f, FW = 6.4f, FH = 25.f;             // fold button; upright when higher than wide

    virtual Hit hit(Vec px) const = 0;
    virtual void help(Hit h, char* b, int n) const = 0;             // what a click would do
    bool hasController() const {
        return module->midiIn[SEQ_MODULE::P_GRID].getDeviceId() >= 0 || module->midiIn[SEQ_MODULE::P_KNOBS].getDeviceId() >= 0;
    }

    // ---- events
    int dragCell = -1, lastCell = -1;
    double lastCellTime = -1.0;
    bool pressed = false;
    void send(int what, int act, int i, float v = 0.f) {
        C::MouseEvent e;
        e.what = (uint8_t)what;
        e.act = (uint8_t)act;
        e.i = (int16_t)i;
        e.v = v;
        module->mouseRing.push(e);
    }
    void onButton(const ButtonEvent& e) override {
        if (!module || demo || e.action != GLFW_PRESS) return;
        const Hit h = hit(e.pos);
        const bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
        if (!h.what || (!right && e.button != GLFW_MOUSE_BUTTON_LEFT)) return;
        if (right && (h.what == H_FOLD || h.what == H_TAKE || h.what == C::MW_CELL)) return;   // menu of the module
        e.consume(this);
        if (h.what == H_FOLD) { fold->toggle(); return; }
        if (h.what == H_TAKE) { if (hasController()) module->reqTemplate = true; return; }
        if (h.what == C::MW_CELL) {
            const double now = system::getTime();
            const bool twice = lastCell == h.i && now - lastCellTime < 0.35;
            lastCell = twice ? -1 : h.i;
            lastCellTime = now;
            dragCell = twice ? -1 : h.i;
            send(C::MW_CELL, twice ? C::MA_DEFAULT : C::MA_START, h.i);
            return;
        }
        if (h.what == C::MW_TRACK) { send(right ? C::MW_MUTE : C::MW_TRACK, C::MA_DOWN, h.i); return; }
        if (right || (h.what == C::MW_ARROW && h.i == sq::AR_DOWN)) { send(h.what, C::MA_HOLD, h.i); return; }
        send(h.what, C::MA_DOWN, h.i);
        pressed = true;
    }
    void onDragMove(const DragMoveEvent& e) override {
        if (!module || dragCell < 0 || e.button != GLFW_MOUSE_BUTTON_LEFT || e.mouseDelta.y == 0.f) return;
        const float fine = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL ? 0.1f : 1.f;
        send(C::MW_CELL, C::MA_MOVE, dragCell, -fine * e.mouseDelta.y / (150.f * getAbsoluteZoom()));
        lastCell = -1;                                              // moved: not the first click of a double click
    }
    void onDragEnd(const DragEndEvent& e) override {
        if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
        dragCell = -1;
        if (module && pressed) send(0, C::MA_UP, 0);
        pressed = false;
    }

    // ---- computer keyboard, mouse over the module: 1-8 = top buttons, A-H = tracks, Esc = release all
    struct Key { int key, what, i; };
    std::vector<Key> keys;                                          // held
    bool key(const HoverKeyEvent& e) {
        if (!module || demo || (e.mods & RACK_MOD_MASK)) return false;
        if (e.key == GLFW_KEY_ESCAPE) {
            if (e.action != GLFW_PRESS || !module->ctrl.ms.any()) return false;
            send(0, C::MA_RELEASE_ALL, 0);
            return true;
        }
        int what = 0, i = 0;
        if (e.key >= GLFW_KEY_1 && e.key <= GLFW_KEY_8) { what = C::MW_TOP; i = e.key - GLFW_KEY_1; }
        else if (e.keyName.size() == 1 && e.keyName[0] >= 'a' && e.keyName[0] <= 'h') { what = C::MW_LETTER; i = e.keyName[0] - 'a'; }
        else return false;
        if (e.action == GLFW_PRESS) {
            keys.push_back(Key{e.key, what, i});
            send(what, C::MA_KEY_DOWN, i);
        }
        return true;
    }
    void step() override {
        // released, wherever the mouse is now
        for (size_t k = 0; k < keys.size();) {
            if (glfwGetKey(APP->window->win, keys[k].key) == GLFW_PRESS) { k++; continue; }
            send(keys[k].what, C::MA_KEY_UP, keys[k].i);
            keys.erase(keys.begin() + k);
        }
        if (fold) fold->step();
        if (parent) box.size = parent->box.size;
        Widget::step();
    }

    // ---- drawing (mm)
    static NVGcolor led(uint8_t c) {                                // LED code of the controllers
        const int g = (c - 12) >> 4 & 3, r = (c - 12) & 3;
        if (c < 12 || (!g && !r)) return nvgRGB(0x26, 0x28, 0x2c);
        if (g && r) return g > 1 || r > 1 ? nvgRGB(0xff, 0xb0, 0x20) : nvgRGB(0x6b, 0x4a, 0x12);
        if (g) return g > 1 ? nvgRGB(0x3f, 0xd0, 0x60) : nvgRGB(0x1f, 0x5a, 0x2c);
        return r > 1 ? nvgRGB(0xff, 0x40, 0x30) : nvgRGB(0x6b, 0x22, 0x1c);
    }
    static NVGcolor ink(NVGcolor c) {
        return 0.3f * c.r + 0.6f * c.g + 0.1f * c.b > 0.52f ? nvgRGB(0x10, 0x11, 0x14) : nvgRGB(0xd8, 0xd8, 0xdc);
    }
    void button(float x, float y, float w, float h, NVGcolor c, bool held) {
        const float m = mm2px(1.f);
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x * m, y * m, w * m, h * m, 1.1f * m);
        nvgFillColor(vg, c);
        nvgFill(vg);
        nvgStrokeColor(vg, held ? nvgRGB(0xff, 0xff, 0xff) : nvgRGB(0x0c, 0x0d, 0x0f));
        nvgStrokeWidth(vg, (held ? 0.7f : 0.3f) * m);
        nvgStroke(vg);
    }
    void text(float x, float y, NVGcolor c, const char* s, float size, int align = NVG_ALIGN_CENTER) {
        const float m = mm2px(1.f);
        nvgFontSize(vg, size * m);
        nvgFillColor(vg, c);
        nvgTextAlign(vg, align | NVG_ALIGN_MIDDLE);
        nvgText(vg, x * m, y * m, s, NULL);
    }
    void rect(float x, float y, float w, float h, NVGcolor c) {
        const float m = mm2px(1.f);
        nvgBeginPath(vg);
        nvgRect(vg, x * m, y * m, w * m, h * m);
        nvgFillColor(vg, c);
        nvgFill(vg);
    }

    bool start(const DrawArgs& args) {
        vg = args.vg;
        std::shared_ptr<Font> font = APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
        if (!font || font->handle < 0) return false;
        nvgFontFaceId(vg, font->handle);
        return true;
    }
    bool here() const { return module && !demo && hasController() && module->ctrl.focus.here(); }
    void drawCommon() {                                             // controllers and fold buttons
        const float m = mm2px(1.f);
        const bool open = fold && fold->open, dev = !module || demo || hasController();
        button(3.5f, 3.f, 31.f, 6.f, here() ? nvgRGB(0x2c, 0x8a, 0x44) : led(0), false);
        text(19.f, 6.1f, dev ? nvgRGB(0xff, 0xff, 0xff) : nvgRGB(0x8a, 0x8c, 0x92), here() ? "CONTROLLERS HERE" : dev ? "TAKE CONTROLLERS" : "NO CONTROLLER", 2.9f);
        const NVGcolor fc = open ? nvgRGB(0xff, 0x7a, 0x2f) : nvgRGB(0x33, 0x36, 0x3b);
        const bool upright = FH > FW;
        button(FX, FY, FW, FH, fc, false);
        nvgSave(vg);
        nvgTranslate(vg, (FX + FW / 2.f + (upright ? 0.1f : 0.f)) * m, (FY + FH / 2.f + (upright ? 0.f : 0.1f)) * m);
        if (upright) nvgRotate(vg, -M_PI / 2.f);
        text(0.f, 0.f, open ? ink(fc) : nvgRGB(0xff, 0xff, 0xff), open ? "CLOSE GRID" : "OPEN GRID", upright ? 3.2f : 2.6f);
        nvgRestore(vg);
    }
    void drawFrame() {                                              // green: the MIDI controllers are here
        if (!here()) return;
        const float m = mm2px(1.f);
        nvgBeginPath(vg);
        nvgRect(vg, 0.6f * m, 0.6f * m, box.size.x - 1.2f * m, box.size.y - 1.2f * m);
        nvgStrokeColor(vg, nvgRGB(0x50, 0xe0, 0x70));
        nvgStrokeWidth(vg, 1.2f * m);
        nvgStroke(vg);
    }
    void drawHelp(float w) {                                        // what a click would do here
        char b[64];
        button(GX, 115.f, w, 9.f, nvgRGB(0x0c, 0x0d, 0x0f), false);
        b[0] = 0;
        if (parent && !demo && APP->event->getDraggedWidget() == nullptr) {
            const Vec p = APP->scene->rack->getMousePos().minus(parent->box.pos);
            if (box.zeroPos().contains(p)) {
                const Hit h = hit(p);
                if (h.what == H_FOLD) std::snprintf(b, sizeof(b), "Fold the grid");
                else if (h.what == H_TAKE) std::snprintf(b, sizeof(b), hasController() ? "Give the MIDI controllers to this module" : "No MIDI controller (menu)");
                else help(h, b, sizeof(b));
            }
        }
        if (!b[0]) std::snprintf(b, sizeof(b), "%s", !demo && module->ctrl.ms.any() ? "Esc = release what is held" : "Click = press. Right click = hold.");
        text(GX + 2.f, 119.6f, nvgRGB(0xff, 0xb0, 0x20), b, 3.f, NVG_ALIGN_LEFT);
    }
};

}  // namespace
