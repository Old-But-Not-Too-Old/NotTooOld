// Sequencer additions shared by SeqFM and SeqTwine (docs/Specs/SeqFM_Specs.md section 2 bis):
// ACCU, pads held + 1, A-H + 1 / A-H + 2, DOWN held + knob. Included by tests/SeqFM_test.cpp and
// tests/SeqTwine_test.cpp after their Rig, CHECK and MIDI helpers (the namespace is theirs).

// degrees played by track 0 over `loops` loops of a 4-step pattern (step 0 only)
static std::vector<int> accuRun(Seq& s, int loops, int muteFrom = -1, int muteTo = -1, int fillFrom = -1) {
    std::vector<int> deg;
    s.start();
    for (long i = 0; i < STEP * 4 * loops; i++) {
        const long loop = i / (STEP * 4);
        s.track[0].mute = loop >= muteFrom && loop < muteTo;
        s.fillAll = fillFrom >= 0 && loop >= fillFrom;
        s.process(s.stepsPerSample(SR));
        for (int k = 0; k < s.ntrigs; k++)
            if (s.trigs[k].track == 0)
                for (int d = -12; d <= 12; d++)
                    if (s.pitchOf(0, s.get(P_NOTE, 0, 0) + def(P_NOTE).offset + d) == s.trigs[k].note) { deg.push_back(d); break; }
    }
    return deg;
}
static bool same(const std::vector<int>& a, std::initializer_list<int> b) { return a == std::vector<int>(b); }
static void accu(Seq& s, int a) { s.set(P_ACCU, 0, a - def(P_ACCU).offset, 0); }

static void letter(Control& c, int t, bool on) { c.midiIn(0x90, (uint8_t)(16 * t + 8), on ? 127 : 0); }
static void arrow(Control& c, int a, bool on) { c.midiIn(0xB8, (uint8_t)(114 + a), on ? 127 : 0); }

static void testSeqAdditions() {
    // ---- ACCU
    CHECK(knobParam(PG_TRIG, 14) == P_ACCU && def(P_ACCU).count == 9 && def(P_ACCU).def == 4);
    char b[16];
    formatValue(P_ACCU, 7, b, sizeof(b));
    CHECK(!std::strcmp(b, "+3"));
    {
        Seq s;
        s.scale = 1;                                         // a 7-note scale: degrees, not semitones
        s.set(P_LAST, 0, 3);
        s.stepOn(0, 0);
        CHECK(same(accuRun(s, 4), {0, 0, 0, 0}));            // 0: no effect
        accu(s, 3);
        CHECK(same(accuRun(s, 9), {0, 1, 2, 3, 0, 1, 2, 3, 0}));
        accu(s, -2);
        CHECK(same(accuRun(s, 7), {0, -1, -2, 0, -1, -2, 0}));   // start (RESET): back to the note
        // muted loops 1-2: counted, not heard
        accu(s, 3);
        CHECK(same(accuRun(s, 5, 1, 3), {0, 3, 0}));
        // a step that does not play (condition 1:2) does not count
        s.set(P_COND, 0, 1, 0);
        CHECK(same(accuRun(s, 6), {0, 1, 2}));
        s.set(P_COND, 0, 0, 0);
        // retrigs keep the note of their pass
        s.set(P_RTRG, 0, 1, 0);
        CHECK(same(accuRun(s, 3), {0, 0, 1, 1, 2, 2}));
        s.set(P_RTRG, 0, 0, 0);
        // a Fill step counts only when Fill plays it
        s.setState(0, 0, ST_F);
        CHECK(same(accuRun(s, 5, -1, -1, 2), {0, 1, 2}));
        // a pattern change starts again
        s.setState(0, 0, ST_STEP);
        s.track[0].pat[1] = s.track[0].pat[0];
        s.start();
        for (long i = 0; i < STEP * 4 * 2; i++) s.process(s.stepsPerSample(SR));
        CHECK(s.track[0].accN[0] == 2);
        s.setTarget(0, 1);
        for (long i = 0; i < STEP * 4 + 10; i++) s.process(s.stepsPerSample(SR));
        CHECK(s.track[0].cur == 1 && s.track[0].accN[0] == 1);
    }

    // ---- pads held + 1: step back to the track's settings, NOTE kept
    {
        Rig r;
        Control& c = r.ctrl;
        Seq& s = r.seq;
        CHECK(c.mode == GM_STEPS && c.selected == 0);
        s.set(P_VEL, 0, 50);
        s.stepOn(0, 3); s.stepOn(0, 5);
        s.set(P_VEL, 0, 90, 3); s.set(P_NOTE, 0, 30, 3); s.set(P_ACCU, 0, 6, 3);
        s.set(P_CUT, 0, 11, 3); s.set(P_CUT, 0, 12, 5);
        gridPad(c, 3, true); top(c, 0, true); top(c, 0, false); gridPad(c, 3, false);
        CHECK(s.active(0, 3) && !s.track[0].p().hasLocks(3));
        CHECK(s.get(P_VEL, 0, 3) == 50 && s.get(P_NOTE, 0, 3) == 30 && s.get(P_ACCU, 0, 3) == def(P_ACCU).def);
        CHECK(s.locked(P_CUT, 0, 5));                        // other steps untouched
        CHECK(c.mode == GM_STEPS && s.track[0].p().first == 0 && s.track[0].p().last == 15);

        // ---- A-H + 1: all the steps of the pattern, steps kept
        s.set(P_VEL, 0, 70, 5); s.set(P_NOTE, 0, 31, 5);
        letter(c, 0, true); top(c, 0, true); top(c, 0, false); letter(c, 0, false);
        CHECK(s.active(0, 3) && s.active(0, 5) && !s.track[0].p().hasLocks(5));
        CHECK(s.get(P_VEL, 0, 5) == 50 && s.get(P_NOTE, 0, 5) == 31 && c.selected == 0);

        // ---- DOWN + knob, TRIG page: the value on all the steps that are on
        s.set(P_VEL, 0, 20, 3); s.set(P_VEL, 0, 120, 5);
        kpad(c, PG_TRIG);
        arrow(c, AR_DOWN, true);
        knob(c, 1, 64); knob(c, 1, 30);
        arrow(c, AR_DOWN, false);
        const int v = s.get(P_VEL, 0);
        CHECK(v < 50 && s.get(P_VEL, 0, 3) == v && s.get(P_VEL, 0, 5) == v);
        // held pads are ignored while DOWN is held
        gridPad(c, 3, true);
        arrow(c, AR_DOWN, true);
        knob(c, 1, 60);
        arrow(c, AR_DOWN, false);
        gridPad(c, 3, false);
        CHECK(s.get(P_VEL, 0) > v && s.get(P_VEL, 0, 3) == s.get(P_VEL, 0) && s.get(P_VEL, 0, 5) == s.get(P_VEL, 0));
        CHECK(s.active(0, 3));
        // ---- DOWN + knob, sound page: track value, its locks removed from all the steps
        s.set(P_CUT, 0, 11, 3); s.set(P_CUT, 0, 12, 5); s.set(P_RES, 0, 13, 5);
        kpad(c, PG_FLTR);
        const int cut0 = s.get(P_CUT, 0);
        arrow(c, AR_DOWN, true);
        knob(c, 0, 64); knob(c, 0, 20);
        arrow(c, AR_DOWN, false);
        CHECK(s.get(P_CUT, 0) < cut0 && !s.locked(P_CUT, 0, 3) && !s.locked(P_CUT, 0, 5) && s.locked(P_RES, 0, 5));
        // DOWN on another parameter (MIX) sets it as usual
        kpad(c, PG_MIX);
        const int mix0 = s.get(P_MIX, 0);
        arrow(c, AR_DOWN, true);
        knob(c, 0, 64); knob(c, 0, 10);
        arrow(c, AR_DOWN, false);
        CHECK(s.get(P_MIX, 0) < mix0);

        // ---- A-H + 2: clears the trigs of the pattern
        letter(c, 0, true); top(c, 1, true); top(c, 1, false); letter(c, 0, false);
        CHECK(!s.active(0, 3) && !s.active(0, 5) && s.track[0].p().empty() && c.selected == 0);
        CHECK(c.mode == GM_STEPS && !s.fillAll);
    }
}
