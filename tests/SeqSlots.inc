// Included by the tests of SeqFM, SeqTwine and SeqSampler (same controller layer): testSlots().
// controllers shared by two modules (CtrlSlot.hpp): slots, template SysEx, releases, LEDs, knobs
static int drain(Control& c, int* grid = nullptr) {
    Out o;
    int n = 0;
    while (c.out.pop(o)) { n++; if (grid && o.port == SRC_GRID) (*grid)++; }
    return n;
}
static void templateTo(Control& c, int number) {     // as the MetaModule gets it: bytes, a clock in between
    const uint8_t b[10] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0xF8, 0x0A, 0x77, (uint8_t)number, 0xF7};
    for (int i = 0; i < 10; i++) c.sysexIn(b[i]);
}
static void testSlots() {
    std::unique_ptr<Seq> sa(new Seq), sb(new Seq);
    std::unique_ptr<Control> pa(new Control), pb(new Control);
    Control &a = *pa, &b = *pb;
    a.seq = sa.get(); b.seq = sb.get();
    const float dt = 32.f / 48000.f;
    auto both = [&](uint8_t s, uint8_t d1, uint8_t d2) { a.midiIn(s, d1, d2); b.midiIn(s, d1, d2); };
    auto run = [&](int n, int& ga, int& gb) { ga = gb = 0; for (int i = 0; i < n; i++) { a.tick(dt); b.tick(dt); drain(a, &ga); drain(b, &gb); } };
    int ga, gb;
    CHECK(a.focus.here() && !a.focus.shown());
    b.setSlot(1);
    CHECK(!b.focus.here() && b.focus.shown() && b.out.empty());
    run(200, ga, gb);
    CHECK(ga > 0 && gb == 0);                        // one module lights the grid
    // user template: nothing changes; another SysEx either
    templateTo(a, 2); templateTo(b, 2);
    CHECK(a.focus.here() && !b.focus.here());
    a.sysexIn(0xF0); a.sysexIn(0x00); a.sysexIn(0x21); a.sysexIn(0x09); a.sysexIn(0xF7);
    CHECK(a.focus.here());
    // factory template 2
    templateTo(a, 9); templateTo(b, 9);
    CHECK(!a.focus.here() && b.focus.here() && a.out.empty());
    a.tick(dt); b.tick(dt);
    CHECK(drain(a) == 0 && drain(b) == 0);           // short delay before the LEDs
    run(200, ga, gb);
    CHECK(ga == 0 && gb >= 16);
    a.resync();
    CHECK(a.out.empty());
    // knobs of slot 2: position followed by slot 1, value unchanged; no jump on return
    both(0xB9, 21, 10); both(0xB9, 21, 90);
    CHECK(a.raw[0] == 90 && b.raw[0] == 90 && a.lastKnob < 0 && b.lastKnob == 0);
    // LEDs of the knob controller on the channel of the slot
    CHECK(b.ledMessage(true, 0, L_RED).b[0] == 0x99 && a.ledMessage(true, 0, L_RED).b[0] == 0x98);
    CHECK(templateSysex(b.focus.slot).b[7] == 9);
    // without SysEx: the first control used on the template, not a release
    both(0x88, 9, 0); both(0xB8, 114, 0);
    CHECK(!a.focus.here());
    both(0x98, 60, 127);                             // not a control of this controller
    CHECK(!a.focus.here());
    both(0xB8, 22, 64);
    CHECK(a.focus.here() && !b.focus.here());
    // taken from the menu of slot 2: slot 1 sees it at its next tick
    b.takeControllers();
    bool sx = false;
    Out o;
    while (b.out.pop(o)) if (o.n == 9 && o.b[7] == 9) sx = true;
    CHECK(sx && b.focus.here() && a.focus.here());
    a.tick(dt);
    CHECK(!a.focus.here());
    b.tick(dt);
    CHECK(b.focus.here());
    // key held in KEYS when the controllers leave: its note is released, its release is ignored
    both(0xB8, 22, 65);
    a.mode = GM_KEYS;
    a.nPreview = 0;
    both(0x90, 0x34, 127);
    CHECK(a.nPreview == 1 && !a.preview[0].off && b.nPreview == 0);
    a.nPreview = 0;
    both(0x90, 0x08, 127);                           // A held as well
    templateTo(a, 9); templateTo(b, 9);
    CHECK(a.nPreview == 1 && a.preview[0].off && !a.keyHeld[3 * 8 + 4] && !a.letterHeld[0]);
    both(0x90, 0x34, 0);
    CHECK(a.nPreview == 1 && b.nPreview == 0 && b.nHeld == 0);
    // steps: only the module that has the grid
    both(0x90, 0x05, 127); both(0x90, 0x05, 0);
    CHECK(sb->state(0, 5) != 0 && sa->state(0, 5) == 0);
}
