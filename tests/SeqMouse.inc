// Mouse and keyboard on the controls (src/SeqMouse.inc), included by the test of each module that has
// them: gridPad(), top(), knob(), kpad() are the simulated controllers of the test.
static void mev(Control& c, int what, int act, int i, float v = 0.f) {
    Control::MouseEvent e; e.what = (uint8_t)what; e.act = (uint8_t)act; e.i = (int16_t)i; e.v = v;
    c.mouse(e);
}
static void mclick(Control& c, int what, int i) { mev(c, what, Control::MA_DOWN, i); c.now += 1.0; mev(c, what, Control::MA_UP, i); }
static void mhold(Control& c, int what, int i) { mev(c, what, Control::MA_HOLD, i); c.now += 1.0; }

static void testMouse() {
    typedef Control C;
    const int F1 = def(P_CUT).def;
    {   // click = on / off, even a slow one; right click = held, stays on when released
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        mclick(c, C::MW_PAD, 5); CHECK(s.active(0, 5));
        mclick(c, C::MW_PAD, 5); CHECK(!s.active(0, 5));
        mhold(c, C::MW_PAD, 5); CHECK(s.active(0, 5) && c.nHeld == 1 && c.ms.pad[5]);
        mhold(c, C::MW_PAD, 5); CHECK(s.active(0, 5) && c.nHeld == 0 && !c.ms.pad[5]);
        mhold(c, C::MW_PAD, 5); mhold(c, C::MW_PAD, 5); CHECK(s.active(0, 5));      // already on: stays on
        mhold(c, C::MW_PAD, 5); mclick(c, C::MW_PAD, 5); CHECK(s.active(0, 5) && c.nHeld == 0);   // a click lets go too
    }
    {   // step held: the cells act on it, on it alone; several held; copy; double click
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        mhold(c, C::MW_PAD, 3);
        for (int i = 0; i < 10; i++) mev(c, C::MW_CELL, C::MA_MOVE, 0, 0.0125f);      // NOTE: +6 of 48
        CHECK(s.get(P_NOTE, 0, 3) == 30 && s.get(P_NOTE, 0) == 24);
        mclick(c, C::MW_PAGE, PG_FLTR); CHECK(c.page == PG_FLTR && c.nHeld == 1);
        mev(c, C::MW_CELL, C::MA_MOVE, 0, -0.5f);
        CHECK(s.locked(P_CUT, 0, 3) && s.get(P_CUT, 0, 3) < F1 && s.get(P_CUT, 0) == F1);
        mclick(c, C::MW_PAD, 9); CHECK(s.active(0, 9) && s.get(P_NOTE, 0, 9) == 30 && s.locked(P_CUT, 0, 9));
        CHECK(c.nHeld == 1 && c.ms.pad[3]);
        mhold(c, C::MW_PAD, 4); CHECK(c.nHeld == 2);
        mhold(c, C::MW_PAD, 4); CHECK(c.nHeld == 1 && s.active(0, 4) && !s.locked(P_CUT, 0, 4));   // released: not a copy
        mev(c, C::MW_CELL, C::MA_DEFAULT, 0); CHECK(!s.locked(P_CUT, 0, 3));
        mev(c, 0, C::MA_RELEASE_ALL, 0); CHECK(c.nHeld == 0 && !c.ms.any());
        mev(c, C::MW_CELL, C::MA_MOVE, 0, -0.25f); CHECK(s.get(P_CUT, 0) < F1);
        mev(c, C::MW_CELL, C::MA_DEFAULT, 0); CHECK(s.get(P_CUT, 0) == F1);
        mev(c, C::MW_CELL, C::MA_MOVE, 0, 5.f); CHECK(s.get(P_CUT, 0) == def(P_CUT).count - 1);
        mev(c, C::MW_CELL, C::MA_MOVE, 0, -5.f); CHECK(s.get(P_CUT, 0) == 0);
    }
    {   // small moves add up on a parameter of a few values
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        const int p = knobParam(PG_TRIG, 13);                                         // SLID (none in SeqSampler)
        mev(c, C::MW_CELL, C::MA_START, 13);
        for (int i = 0; i < 40; i++) mev(c, C::MW_CELL, C::MA_MOVE, 13, 0.02f);
        CHECK(p < 0 || (def(p).count == 2 && s.get(p, 0) == 1));
    }
    {   // top buttons: click = mode, held = modifier
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        mclick(c, C::MW_TOP, 2); CHECK(c.mode == GM_PATTERN);
        mclick(c, C::MW_PAD, 8 + 3); CHECK(s.track[1].target == 3);
        mhold(c, C::MW_PAD, 16 + 1); mclick(c, C::MW_PAD, 16 + 4);
        CHECK(s.track[2].chainLo == 1 && s.track[2].chainHi == 4);
        mhold(c, C::MW_PAD, 16 + 1);
        s.track[1].pat[3].step[7].on = ST_STEP;
        mhold(c, C::MW_TOP, 1); CHECK(c.copying());                                    // copy: 2 held
        mclick(c, C::MW_PAD, 8 + 3); mclick(c, C::MW_PAD, 24 + 7);
        CHECK(s.track[3].pat[7].step[7].on == ST_STEP && s.track[3].target == 0);
        mhold(c, C::MW_TOP, 1); CHECK(!c.copying() && c.mode == GM_PATTERN && !c.ms.any());
        mhold(c, C::MW_TOP, 0); mclick(c, C::MW_PAD, 24 + 7); mhold(c, C::MW_TOP, 0);  // 1 held: clear
        CHECK(s.track[3].pat[7].empty() && s.track[3].target == 0 && c.mode == GM_PATTERN);
        mclick(c, C::MW_TOP, 2); CHECK(c.mode == GM_STEPS);
        mhold(c, C::MW_TOP, 1); mclick(c, C::MW_PAD, 3);                               // 2 + pad 4: Euclid
        int n = 0; for (int i = 0; i < 16; i++) n += s.active(0, i);
        CHECK(n == 4);
        mhold(c, C::MW_TOP, 1); CHECK(c.mode == GM_STEPS && !c.topHeld[1]);            // released: no mode
        mhold(c, C::MW_TOP, 0); mclick(c, C::MW_PAD, 4); mclick(c, C::MW_PAD, 11); mhold(c, C::MW_TOP, 0);
        CHECK(s.track[0].p().first == 4 && s.track[0].p().last == 11);
        mhold(c, C::MW_PAD, 2); mclick(c, C::MW_TOP, 3); CHECK(c.mode == GM_KEYS && c.nHeld == 0);
    }
    {   // tracks: select, mute; letters; solo by group; keyboard
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        mclick(c, C::MW_TRACK, 4); CHECK(c.selected == 4);
        mclick(c, C::MW_MUTE, 2); CHECK(s.track[2].mute && c.selected == 4);
        mclick(c, C::MW_MUTE, 2); CHECK(!s.track[2].mute);
        mclick(c, C::MW_LETTER, 1); CHECK(c.selected == 1);
        mclick(c, C::MW_TOP, 7); CHECK(c.mode == GM_MUTE);
        mclick(c, C::MW_LETTER, 5); CHECK(s.track[5].mute);
        mhold(c, C::MW_TOP, 6); mclick(c, C::MW_LETTER, 3); CHECK(!s.track[3].solo);
        mhold(c, C::MW_TOP, 6); CHECK(s.track[3].solo);
        mev(c, C::MW_TOP, C::MA_KEY_DOWN, 0); c.now += 0.1; mev(c, C::MW_TOP, C::MA_KEY_UP, 0); CHECK(c.mode == GM_STEPS);
        mev(c, C::MW_TOP, C::MA_KEY_DOWN, 3); c.now += 1.0; mev(c, C::MW_TOP, C::MA_KEY_UP, 3); CHECK(c.mode == GM_STEPS);
        mev(c, C::MW_TOP, C::MA_KEY_DOWN, 1); mclick(c, C::MW_PAD, 0); mev(c, C::MW_TOP, C::MA_KEY_UP, 1); CHECK(c.mode == GM_STEPS);
    }
    {   // KEYS: note on and off; notes held; none left when the mode changes
        Rig r; C& c = r.ctrl;
        mclick(c, C::MW_TOP, 3); c.nPreview = 0;
        mev(c, C::MW_PAD, C::MA_DOWN, 40); CHECK(c.nPreview == 1 && !c.preview[0].off);
        mev(c, C::MW_PAD, C::MA_UP, 40); CHECK(c.nPreview == 2 && c.preview[1].off && c.preview[1].key == c.preview[0].key);
        c.nPreview = 0; mhold(c, C::MW_PAD, 41); CHECK(c.nPreview == 1 && c.keyHeld[41]);
        mclick(c, C::MW_TOP, 0); CHECK(c.nPreview == 2 && c.preview[1].off && !c.ms.any());
        mclick(c, C::MW_TOP, 5); CHECK(c.mode == GM_REC); c.nPreview = 0;
        mhold(c, C::MW_PAD, 42); mclick(c, C::MW_TOP, 0); CHECK(c.nPreview == 2 && c.preview[1].off && !c.keyHeld[42]);
    }
    {   // pages: click, second page; page held + cell = all tracks; DOWN held = all the steps
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        mclick(c, C::MW_PAGE, 0); CHECK(c.page == altPage(0));
        mclick(c, C::MW_PAGE, 0); CHECK(c.page == PG_TRIG);
        mclick(c, C::MW_PAGE, PG_FLTR);
        mhold(c, C::MW_PAGE, PG_FLTR); CHECK(c.allTracks());
        mev(c, C::MW_CELL, C::MA_MOVE, 0, -5.f); mhold(c, C::MW_PAGE, PG_FLTR);
        for (int t = 0; t < kTracks; t++) CHECK(s.get(P_CUT, t) == 0);
        CHECK(!c.allTracks());
        mclick(c, C::MW_PAGE, 0);
        mclick(c, C::MW_PAD, 0); mclick(c, C::MW_PAD, 6);
        mhold(c, C::MW_ARROW, AR_DOWN); mev(c, C::MW_CELL, C::MA_MOVE, 1, -5.f); mhold(c, C::MW_ARROW, AR_DOWN);
        CHECK(s.get(P_VEL, 0, 0) == 0 && s.get(P_VEL, 0, 6) == 0 && !c.clutch());
        mclick(c, C::MW_ARROW, AR_RIGHT); CHECK(c.selected == 1);
    }
    {   // the controllers are on another module: the mouse still works and does not take them
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        c.midiIn(0xB9, 21, 10); CHECK(!c.focus.here());
        mclick(c, C::MW_PAD, 5); mclick(c, C::MW_PAGE, PG_FLTR); mev(c, C::MW_CELL, C::MA_MOVE, 0, -5.f);
        CHECK(s.active(0, 5) && s.get(P_CUT, 0) == 0 && !c.focus.here());
        // what the mouse holds stays when they come and go; what they hold does not
        mhold(c, C::MW_PAD, 7);
        c.midiIn(0xB8, 21, 10); CHECK(c.focus.here() && c.nHeld == 1);
        gridPad(c, 12, true); top(c, 6, true); CHECK(c.nHeld == 2 && c.topHeld[6]);
        c.midiIn(0xB9, 21, 20);
        CHECK(!c.focus.here() && c.nHeld == 1 && c.held[7] && !c.held[12] && !c.topHeld[6] && c.firstHeld() == 7);
        mhold(c, C::MW_PAD, 7); CHECK(c.nHeld == 0 && s.active(0, 7));
        // KEYS: the note held by the mouse goes on, that of the grid stops
        c.midiIn(0xB8, 21, 10); mclick(c, C::MW_TOP, 3);
        mhold(c, C::MW_PAD, 40); gridPad(c, 42, true); c.nPreview = 0;
        c.midiIn(0xB9, 21, 30);
        CHECK(c.nPreview == 1 && c.preview[0].off && c.preview[0].key == 43 && c.keyHeld[40] && !c.keyHeld[42]);
        mev(c, 0, C::MA_RELEASE_ALL, 0); CHECK(c.nPreview == 2 && c.preview[1].key == 41);
    }
    {   // a knob turned after the mouse: no jump
        Rig r; C& c = r.ctrl; Seq& s = r.seq;
        kpad(c, PG_FLTR); knob(c, 1, 64);
        mev(c, C::MW_CELL, C::MA_MOVE, 1, 0.3f); const int v = s.get(P_RES, 0);
        knob(c, 1, 65); CHECK(v > 30 && std::abs(s.get(P_RES, 0) - v) <= 2);
    }
    {   // random events: nothing stays held after "release all"
        Rig r; C& c = r.ctrl; uint32_t x = 12345;
        auto rnd = [&](int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); };
        for (int i = 0; i < 200000; i++) {
            const int what = 1 + rnd(8), act = rnd(8), mi = rnd(what == C::MW_PAD ? 64 : what == C::MW_CELL ? 16 : 8);
            if (what == C::MW_ARROW && mi == AR_UP) continue;
            mev(c, what, act, mi, (rnd(200) - 100) / 300.f);
            if (rnd(50) == 0) c.midiIn(rnd(2) ? 0xB8 : 0xB9, 21, (uint8_t)rnd(128));
            c.nPreview = 0;
            c.tick(0.001f);
            c.out.head = c.out.tail = 0;
            if (i % 1000 == 999) {
                mev(c, 0, C::MA_RELEASE_ALL, 0);
                bool any = c.nHeld || c.copySrc >= 0 || c.ms.any();
                for (int b = 0; b < 8; b++) any = any || c.topHeld[b] || c.letterHeld[b] || c.pagePad[b];
                for (int k = 0; k < 64; k++) any = any || c.held[k] || c.keyHeld[k] || c.keyTrack[k] >= 0;
                CHECK(!any);
                if (any) { std::printf("  after %d events, mode %d\n", i, c.mode); break; }
            }
        }
    }
}
