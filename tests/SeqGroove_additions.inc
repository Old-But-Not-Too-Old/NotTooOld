// Sequencer additions shared by SeqFM, SeqTwine and SeqSampler (docs/Specs/SeqFM_Specs.md section
// 2 bis): ACCU, pads held + 1, A-H + 1 / A-H + 2, DOWN held + knob; then (testSeqAdditions2) DIR, the
// condition 1ST, pattern chains and the arpeggiator; then (testSeqAdditions3) the step copy and
// the reset / random of a page. Included by tests/SeqFM_test.cpp,
// tests/SeqTwine_test.cpp and tests/SeqSampler_test.cpp after their Rig, CHECK and MIDI helpers (the
// namespace is theirs).
// A sound page and its first two parameters (SND_P1 = knob 1 of SND_PAGE): FLTR / CUT / RES unless
// the includer chooses others (SeqSampler: SRC / TUNE / FINE); SLOT_P: the sound / sample slot.
#ifndef SND_PAGE
#define SND_PAGE PG_FLTR
#define SND_P1 P_CUT
#define SND_P2 P_RES
#endif
#ifndef SLOT_P
#define SLOT_P P_SND
#endif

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
        s.set(SND_P1, 0, 11, 3); s.set(SND_P1, 0, 12, 5);
        gridPad(c, 3, true); top(c, 0, true); top(c, 0, false); gridPad(c, 3, false);
        CHECK(s.active(0, 3) && !s.track[0].p().hasLocks(3));
        CHECK(s.get(P_VEL, 0, 3) == 50 && s.get(P_NOTE, 0, 3) == 30 && s.get(P_ACCU, 0, 3) == def(P_ACCU).def);
        CHECK(s.locked(SND_P1, 0, 5));                        // other steps untouched
        CHECK(c.mode == GM_STEPS && s.track[0].p().first == 0 && s.track[0].p().last == 15);

        // ---- A-H + 1: all the steps of the pattern, steps kept
        s.set(P_VEL, 0, 70, 5); s.set(P_NOTE, 0, 31, 5);
        letter(c, 0, true); top(c, 0, true); top(c, 0, false); letter(c, 0, false);
        CHECK(s.active(0, 3) && s.active(0, 5) && !s.track[0].p().hasLocks(5));
        CHECK(s.get(P_VEL, 0, 5) == 50 && s.get(P_NOTE, 0, 5) == 31 && c.selected == 0);

        // ---- DOWN + knob, TRIG page: the value on all the steps that are on
        s.set(P_VEL, 0, 20, 3); s.set(P_VEL, 0, 120, 5);
        CHECK(c.page == PG_TRIG);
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
        s.set(SND_P1, 0, 11, 3); s.set(SND_P1, 0, 12, 5); s.set(SND_P2, 0, 13, 5);
        kpad(c, SND_PAGE);
        const int cut0 = s.get(SND_P1, 0);
        arrow(c, AR_DOWN, true);
        knob(c, 0, 64); knob(c, 0, 20);
        arrow(c, AR_DOWN, false);
        CHECK(s.get(SND_P1, 0) < cut0 && !s.locked(SND_P1, 0, 3) && !s.locked(SND_P1, 0, 5) && s.locked(SND_P2, 0, 5));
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

// ------------------------------------------------------------------ DIR, 1ST, chains, arpeggiator
// triggers of track 0 over n steps of 120 BPM (start first if asked)
static std::vector<Trig> run0(Seq& s, int nSteps, bool start = true) {
    std::vector<Trig> v;
    if (start) s.start();
    for (long i = 0; i < STEP * nSteps; i++) {
        s.process(s.stepsPerSample(SR));
        for (int k = 0; k < s.ntrigs; k++) if (s.trigs[k].track == 0) v.push_back(s.trigs[k]);
    }
    return v;
}
static std::vector<int> stepsOf(const std::vector<Trig>& v) { std::vector<int> r; for (const Trig& g : v) r.push_back(g.step); return r; }
static std::vector<int> patsOf(const std::vector<Trig>& v) { std::vector<int> r; for (const Trig& g : v) r.push_back(g.pat); return r; }
// degrees (from the track root) of the notes played
static std::vector<int> degsOf(Seq& s, const std::vector<Trig>& v) {
    std::vector<int> r;
    for (const Trig& g : v)
        for (int d = -30; d <= 30; d++)
            if (s.pitchOf(0, d) == g.note) { r.push_back(d); break; }
    return r;
}
static void arpSet(Seq& s, int p, int v) { s.set(p, 0, v); }

static void testSeqAdditions2() {
    char b[16];
    CHECK(knobParam(PG_TRIG, 15) == P_DIR && def(P_DIR).count == kDirs);
    formatValue(P_DIR, DIR_PEND, b, sizeof(b));
    CHECK(!std::strcmp(b, "PEND"));
    formatValue(P_COND, COND_FIRST, b, sizeof(b));
    CHECK(!std::strcmp(b, "1ST"));
    CHECK(knobParam(PG_ARP, 0) == P_AMODE && knobParam(PG_ARP, 8) == P_AOF1 && knobParam(PG_ARP, 15) == P_AOF8);
    CHECK(pagePadOf(PG_ARP) == PG_TRIG && isTrackParam(P_AOF8) && !isStepParam(P_DIR) && !isLockable(P_AMODE));
    formatValue(P_ANLEN, 19, b, sizeof(b));
    CHECK(!std::strcmp(b, "100%"));

    // ---- DIR
    {
        Seq s;
        s.set(P_LAST, 0, 3);
        for (int i = 0; i < 4; i++) s.stepOn(0, i);
        CHECK(stepsOf(run0(s, 8)) == std::vector<int>({0, 1, 2, 3, 0, 1, 2, 3}));
        s.set(P_DIR, 0, DIR_REV);
        CHECK(stepsOf(run0(s, 8)) == std::vector<int>({3, 2, 1, 0, 3, 2, 1, 0}));
        s.set(P_DIR, 0, DIR_PEND);
        CHECK(stepsOf(run0(s, 12)) == std::vector<int>({0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1}));
        s.set(P_DIR, 0, DIR_RND);
        std::vector<int> r = stepsOf(run0(s, 64));
        int seen = 0;
        for (int x : r) { CHECK(x >= 0 && x <= 3); seen |= 1 << x; }
        CHECK(r.size() == 64 && seen == 15);
        s.set(P_DIR, 0, DIR_DRNK);
        r = stepsOf(run0(s, 64));
        bool walk = r.size() == 64 && r[0] == 0;
        int fwd = 0;
        for (size_t i = 1; i < r.size(); i++) {
            const int d = posMod(r[i] - r[i - 1], 4);
            walk = walk && (d == 0 || d == 1 || d == 3);
            fwd += d == 1;
        }
        CHECK(walk && fwd > 16);
        // loop length = the range: the pattern change comes after four steps in RND too
        s.track[0].pat[1] = s.track[0].pat[0];
        s.start();
        run0(s, 2, false);
        s.setTarget(0, 1);
        std::vector<Trig> v = run0(s, 6, false);
        CHECK(v.size() == 6 && v[1].pat == 0 && v[2].pat == 1);
    }
    // ---- condition 1ST: the first loop only, again after a pattern change
    {
        Seq s;
        s.set(P_LAST, 0, 3);
        s.stepOn(0, 0);
        s.set(P_COND, 0, COND_FIRST, 0);
        CHECK(run0(s, 12).size() == 1);
        s.track[0].pat[1] = s.track[0].pat[0];
        s.start();
        run0(s, 2, false);
        s.setTarget(0, 1);
        CHECK(run0(s, 12, false).size() == 1);
    }
    // ---- pattern chains
    {
        Seq s;
        for (int k = 0; k < 3; k++) { s.setTarget(0, k); s.set(P_LAST, 0, 3); s.stepOn(0, 0); }
        s.setTarget(0, 0);
        s.setChain(0, 2, 0);
        CHECK(s.track[0].chainLo == 0 && s.track[0].chainHi == 2);
        CHECK(patsOf(run0(s, 16)) == std::vector<int>({0, 1, 2, 0}));
        s.stop();
        CHECK(patsOf(run0(s, 8)) == std::vector<int>({0, 1}));   // start: from the first pattern of the chain
        s.clearChain(0);
        s.setTarget(0, 0);
        CHECK(patsOf(run0(s, 8)) == std::vector<int>({0, 0}));
        // gestures: pad held + pad of the same row = chain; a single press cancels it
        Rig r;
        Control& c = r.ctrl;
        topTap(c, TB_PATTERN);
        CHECK(c.mode == GM_PATTERN);
        gridPad(c, 8 + 1, true); gridPad(c, 8 + 3, true);
        gridPad(c, 8 + 3, false); gridPad(c, 8 + 1, false);
        CHECK(r.seq.track[1].chainLo == 1 && r.seq.track[1].chainHi == 3 && r.seq.track[1].target == 1);
        c.computeLeds();
        CHECK(c.wantGrid[8 + 2] == L_GREEN_LOW && c.wantGrid[8 + 3] == L_GREEN_LOW && c.wantGrid[8 + 5] == L_OFF);
        r.seq.saveSnapshot();
        tap(c, 8 + 5);
        CHECK(!r.seq.track[1].chained() && r.seq.track[1].target == 5);
        CHECK(r.seq.recallSnapshot() && r.seq.track[1].chainLo == 1 && r.seq.track[1].chainHi == 3);
        top(c, TB_PATTERN, true); tap(c, 4); top(c, TB_PATTERN, false);   // 3 + column: all tracks
        CHECK(!r.seq.track[1].chained() && r.seq.track[1].target == 4);
        // a pad held + a pad of another row: two pattern changes, no chain
        gridPad(c, 0, true); tap(c, 16 + 2); gridPad(c, 0, false);
        CHECK(!r.seq.track[0].chained() && !r.seq.track[2].chained() && r.seq.track[2].target == 2);
    }
    // ---- PATTERN mode: 8 patterns, 2 held = copy, 1 held = clear
    {
        Rig r;
        Control& c = r.ctrl;
        Seq& s = r.seq;
        CHECK(kPatterns == 8);
        topTap(c, TB_PATTERN);
        tap(c, 7); CHECK(s.track[0].target == 7);                         // column 8 = pattern 8
        gridPad(c, 8 + 6, true); tap(c, 8 + 7); gridPad(c, 8 + 6, false);
        CHECK(s.track[1].chainLo == 6 && s.track[1].chainHi == 7);
        top(c, TB_PATTERN, true); tap(c, 7); top(c, TB_PATTERN, false);
        for (int t = 0; t < kTracks; t++) CHECK(s.track[t].target == 7 && !s.track[t].chained());
        for (int t = 0; t < kTracks; t++) s.setTarget(t, 0);
        s.track[1].pat[0].clear();
        s.track[1].pat[0].step[9].on = ST_STEP;
        s.track[1].pat[0].last = 30;
        top(c, TB_FILL, true);
        tap(c, 8); CHECK(c.copySrc == 8);
        tap(c, 16 + 7); CHECK(c.copySrc < 0);
        tap(c, 8); tap(c, 24 + 3);                                        // a second copy, 2 still held
        tap(c, 8);                                                        // a source alone: forgotten on release
        top(c, TB_FILL, false);
        CHECK(c.copySrc < 0 && c.mode == GM_PATTERN);
        CHECK(s.track[2].pat[7].step[9].on == ST_STEP && s.track[2].pat[7].last == 30 && s.track[3].pat[3].step[9].on == ST_STEP);
        for (int t = 0; t < kTracks; t++) CHECK(s.track[t].target == 0);  // no pattern asked for
        top(c, TB_RANGE, true); tap(c, 16 + 7); top(c, TB_RANGE, false);
        CHECK(s.track[2].pat[7].empty() && s.track[2].target == 0 && c.mode == GM_PATTERN);
        CHECK(!s.track[3].pat[3].empty() && !s.track[1].pat[0].empty());
        top(c, TB_PATTERN, true); top(c, TB_RANGE, true); tap(c, 8); top(c, TB_RANGE, false); top(c, TB_PATTERN, false);
        CHECK(!s.track[1].pat[0].empty());                                // 3 + 1 saves: the pads do not clear
        topTap(c, TB_FILL); CHECK(c.mode == GM_FILL);                     // alone: still the FILL mode
    }
    // ---- arpeggiator, from the steps
    {
        Seq s;
        s.scale = 1;                                         // Major: an octave = 7 degrees
        s.stepOn(0, 0);
        s.set(P_LEN, 0, 8, 0);                               // 4 steps
        arpSet(s, P_AMODE, ARP_UP);
        arpSet(s, P_ASPD, 5);                                // a note per step
        arpSet(s, P_ARNG, 1);                                // 2 octaves
        std::vector<Trig> v = run0(s, 6);
        CHECK(degsOf(s, v) == std::vector<int>({0, 7, 0, 7}));
        CHECK(v.size() == 4 && !v[0].cont && v[1].cont && v[3].cont && v[1].step == 0);
        CHECK(std::fabs(v[0].len - 0.5f * s.stepSeconds()) < 1e-4f);   // NLEN 50 %
        arpSet(s, P_AMODE, ARP_DOWN);
        CHECK(degsOf(s, run0(s, 6)) == std::vector<int>({7, 0, 7, 0}));
        arpSet(s, P_AMODE, ARP_CYCLE);
        arpSet(s, P_ARNG, 2);
        arpSet(s, P_ASPD, 2);                                // two notes per step
        CHECK(degsOf(s, run0(s, 6)) == std::vector<int>({0, 7, 14, 7, 0, 7, 14, 7}));
        // offsets: OFS1..OFS3 in turn
        arpSet(s, P_AMODE, ARP_UP);
        arpSet(s, P_ARNG, 0);
        arpSet(s, P_ASPD, 5);
        arpSet(s, P_ALEN, 2);
        arpSet(s, P_AOF2, 12 + 2);
        arpSet(s, P_AOF3, 12 + 4);
        CHECK(degsOf(s, run0(s, 6)) == std::vector<int>({0, 2, 4, 0}));
        // NLEN 100 %: the gate overlaps the next note; the last one stops with the step (LEN)
        arpSet(s, P_ANLEN, 19);
        s.set(P_LEN, 0, 5, 0);                               // 1.5 steps
        v = run0(s, 4);
        CHECK(v.size() == 2 && v[0].len > s.stepSeconds() && std::fabs(v[1].len - 0.5f * s.stepSeconds()) < 1e-3f);
        // SHUF: each cycle plays every note once; RND: within the notes
        s.set(P_LEN, 0, 13, 0);                              // 32 steps
        arpSet(s, P_ALEN, 0);
        arpSet(s, P_ARNG, 3);
        arpSet(s, P_AMODE, ARP_SHUF);
        std::vector<int> d = degsOf(s, run0(s, 16));
        CHECK(d.size() == 16);
        for (int cyc = 0; cyc < 4 && d.size() == 16; cyc++) {
            int seen = 0;
            for (int i = 0; i < 4; i++) seen |= 1 << (d[cyc * 4 + i] / 7);
            CHECK(seen == 15);
        }
        arpSet(s, P_AMODE, ARP_RND);
        for (int x : degsOf(s, run0(s, 16))) CHECK(x == 0 || x == 7 || x == 14 || x == 21);
        // muted: nothing heard; OFF again: one note
        s.track[0].mute = true;
        CHECK(run0(s, 4).empty());
        s.track[0].mute = false;
        arpSet(s, P_AMODE, ARP_OFF);
        CHECK(run0(s, 4).size() == 1);
    }
    // ---- arpeggiator, from the keys (KEYS mode, stopped)
    {
        Rig r;
        Control& c = r.ctrl;
        Seq& s = r.seq;
        s.set(P_AMODE, 0, ARP_UP);
        s.set(P_ASPD, 0, 2);
        topTap(c, TB_PATTERN + 1);                           // 4: KEYS
        CHECK(c.mode == GM_KEYS);
        gridPad(c, 56, true); gridPad(c, 58, true);          // bottom row: two degrees apart
        CHECK(c.nPreview == 0 && s.track[0].run.on && s.track[0].run.keys && s.track[0].run.n == 2);
        std::vector<Trig> v = run0(s, 2, false);
        // two steps at 1/2: notes at 0, 0.5, 1, 1.5 and the one due on the last sample
        CHECK(v.size() == 5 && v[0].note == v[2].note && v[1].note == v[3].note && v[1].note > v[0].note);
        gridPad(c, 58, false);
        CHECK(s.track[0].run.on && s.track[0].run.n == 1);
        gridPad(c, 58, true);
        topTap(c, TB_PATTERN + 1);                           // leaving KEYS: the arpeggio stops
        CHECK(c.mode == GM_STEPS && !s.track[0].run.on);
        // keys held while playing: the steps of the track are not arpeggiated meanwhile
        s.stepOn(0, 0);
        topTap(c, TB_PATTERN + 1);
        gridPad(c, 56, true);
        s.start();
        v = run0(s, 1, false);
        CHECK(s.track[0].run.keys && v.size() == 3);         // the keys' notes (0, 0.5, 1), not the step's
        gridPad(c, 56, false);
        CHECK(!s.track[0].run.on);
    }
    // ---- ARP page: second press on the TRIG pad; held TRIG pad + knob = all tracks, no toggle
    {
        Rig r;
        Control& c = r.ctrl;
        CHECK(c.page == PG_TRIG);
        kpad(c, PG_TRIG);
        CHECK(c.page == PG_ARP);
        c.computeLeds();
        CHECK(c.wantKnob[PG_TRIG] == L_RED);
        knob(c, 0, 0); knob(c, 0, 60);
        CHECK(r.seq.get(P_AMODE, 0) != ARP_OFF && r.seq.get(P_AMODE, 1) == ARP_OFF);
        c.midiIn(0x98, (uint8_t)Control::padNote(PG_TRIG), 127);
        knob(c, 2, 0); knob(c, 2, 127);
        c.midiIn(0x88, (uint8_t)Control::padNote(PG_TRIG), 0);
        CHECK(c.page == PG_ARP);
        for (int t = 0; t < kTracks; t++) CHECK(r.seq.get(P_ARNG, t) == kArpMaxRange - 1);
        kpad(c, PG_TRIG);
        CHECK(c.page == PG_TRIG);
        kpad(c, SND_PAGE);
        kpad(c, PG_TRIG);
        CHECK(c.page == PG_TRIG);
        knob(c, 15, 0); knob(c, 15, 127);
        CHECK(r.seq.get(P_DIR, 0) == DIR_DRNK);
        // temporary save: DIR and ARP of the track
        r.seq.saveSnapshot();
        r.seq.track[0].init();
        CHECK(r.seq.recallSnapshot() && r.seq.get(P_DIR, 0) == DIR_DRNK && r.seq.get(P_AMODE, 0) != ARP_OFF);
    }
}

// ------------------------------------------------------------------ step copy, page reset / random
static void ppad(Control& c, int p, bool on) { c.midiIn(on ? 0x98 : 0x88, (uint8_t)Control::padNote(p), on ? 127 : 0); }

static void testSeqAdditions3() {
    // ---- step copy: pad held, other pads tapped
    {
        Rig r;
        Seq& s = r.seq;
        Control& c = r.ctrl;
        s.stepOn(0, 2);
        s.set(P_VEL, 0, 50, 2);
        s.set(P_NOTE, 0, 30, 2);
        s.set(SND_P1, 0, 11, 2);                            // a lock
        s.stepOn(0, 5);                                      // a step that is on, another off (6)
        s.set(SND_P2, 0, 7, 5);
        gridPad(c, 2, true);
        tap(c, 5);
        tap(c, 6);
        gridPad(c, 2, false);
        for (int st : {2, 5, 6}) {
            CHECK(s.state(0, st) == ST_STEP);                // the source stays on (used)
            CHECK(s.get(P_VEL, 0, st) == 50 && s.get(P_NOTE, 0, st) == 30);
            CHECK(s.locked(SND_P1, 0, st) && s.get(SND_P1, 0, st) == 11);
        }
        CHECK(!s.locked(SND_P2, 0, 5));                      // overwritten
        CHECK(std::strstr(c.msg, "COPIED TO 7") != nullptr);
        // FILL state copied too
        s.setState(0, 9, ST_F);
        gridPad(c, 9, true);
        CHECK(s.state(0, 9) == ST_STEP);                     // STEPS mode: a Fill step pressed becomes a step
        s.setState(0, 9, ST_F);
        tap(c, 10);
        gridPad(c, 9, false);
        CHECK(s.state(0, 10) == ST_F && s.state(0, 9) == ST_F);
        // two pads held + knob: a lock on both, no copy
        s.stepOn(0, 20);
        s.set(P_VEL, 0, 90, 20);
        gridPad(c, 20, true);
        gridPad(c, 21, true);
        knob(c, 0, 0); knob(c, 0, 10);
        gridPad(c, 21, false);
        gridPad(c, 20, false);
        CHECK(s.get(P_VEL, 0, 21) != 90 && s.state(0, 20) == ST_STEP && s.state(0, 21) == ST_STEP);
        // pads held + 1 (steps reset): no copy either
        s.set(P_VEL, 0, 33, 20);
        gridPad(c, 20, true);
        gridPad(c, 22, true);
        topTap(c, 0);
        gridPad(c, 22, false);
        gridPad(c, 20, false);
        CHECK(s.get(P_VEL, 0, 20) == s.get(P_VEL, 0) && s.get(P_VEL, 0, 22) == s.get(P_VEL, 0));
        // pads held + LEFT (locks cleared): no copy, the steps stay on
        gridPad(c, 2, true);
        gridPad(c, 23, true);
        arrow(c, AR_LEFT, true); arrow(c, AR_LEFT, false);
        gridPad(c, 23, false);
        gridPad(c, 2, false);
        CHECK(s.state(0, 23) == ST_STEP && s.state(0, 2) == ST_STEP && s.get(P_VEL, 0, 23) != 50);
        // one pad alone still toggles
        tap(c, 23);
        CHECK(s.state(0, 23) == 0);
    }
    // ---- page reset / random: page pad held + LEFT / RIGHT
    {
        Rig r;
        Seq& s = r.seq;
        Control& c = r.ctrl;
        CHECK(pageEditable(PG_TRIG) && pageEditable(SND_PAGE) && pageEditable(PG_ARP) && !pageEditable(PG_MIX) && !pageEditable(PG_SETUP));
        CHECK(randomizable(P_VEL) && !randomizable(P_FIRST) && !randomizable(P_LAST) && !randomizable(P_SPD));
        CHECK(!randomizable(P_VOL) && resettable(P_VOL) && !resettable(SLOT_P) && !randomizable(SLOT_P) && !resettable(P_BPM));
        const int slot = s.get(SLOT_P, 0);
        kpad(c, SND_PAGE);
        CHECK(c.page == SND_PAGE);
        // random of the track: several tries change the first two knobs
        bool changed = false;
        for (int k = 0; k < 4 && !changed; k++) {
            ppad(c, SND_PAGE, true);
            arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
            ppad(c, SND_PAGE, false);
            changed = s.get(SND_P1, 0) != def(SND_P1).def && s.get(SND_P2, 0) != def(SND_P2).def;
        }
        CHECK(changed && c.selected == 0);                   // no track change
        CHECK(s.get(SND_P1, 1) == def(SND_P1).def);          // only the selected track
        CHECK(s.get(SLOT_P, 0) == slot && s.get(P_VOL, 0) == def(P_VOL).def);
        CHECK(std::strstr(c.msg, "RANDOM: TRACK A") != nullptr);
        // reset of the track
        ppad(c, SND_PAGE, true);
        arrow(c, AR_LEFT, true); arrow(c, AR_LEFT, false);
        ppad(c, SND_PAGE, false);
        CHECK(s.get(SND_P1, 0) == def(SND_P1).def && s.get(SND_P2, 0) == def(SND_P2).def);
        CHECK(c.page == SND_PAGE);
        // steps held: random locks on them, reset removes them
        s.stepOn(0, 3);
        gridPad(c, 3, true);
        gridPad(c, 4, true);
        ppad(c, SND_PAGE, true);
        arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
        ppad(c, SND_PAGE, false);
        gridPad(c, 4, false);
        gridPad(c, 3, false);
        CHECK(s.locked(SND_P1, 0, 3) && s.locked(SND_P1, 0, 4) && !s.locked(SND_P1, 0, 5));
        CHECK(s.state(0, 3) == ST_STEP && s.state(0, 4) == ST_STEP);   // no copy, no toggle
        CHECK(s.get(SND_P1, 0) == def(SND_P1).def);           // the track is left as it is
        CHECK(!s.locked(SLOT_P, 0, 3));
        gridPad(c, 3, true);
        ppad(c, SND_PAGE, true);
        arrow(c, AR_LEFT, true); arrow(c, AR_LEFT, false);
        ppad(c, SND_PAGE, false);
        gridPad(c, 3, false);
        CHECK(!s.locked(SND_P1, 0, 3) && s.locked(SND_P1, 0, 4) && s.state(0, 3) == ST_STEP);
        // TRIG: range and speed kept by the random, reset by the reset; step values of held steps
        kpad(c, PG_TRIG);
        CHECK(c.page == PG_TRIG);
        s.set(P_LAST, 0, 7);
        s.set(P_SPD, 0, 2);
        ppad(c, PG_TRIG, true);
        arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
        ppad(c, PG_TRIG, false);
        CHECK(c.page == PG_TRIG);                             // the TRIG pad used: no ARP toggle
        CHECK(s.get(P_LAST, 0) == 7 && s.get(P_SPD, 0) == 2);
        ppad(c, PG_TRIG, true);
        arrow(c, AR_LEFT, true); arrow(c, AR_LEFT, false);
        ppad(c, PG_TRIG, false);
        CHECK(s.get(P_LAST, 0) == def(P_LAST).def && s.get(P_SPD, 0) == def(P_SPD).def && s.get(P_VEL, 0) == def(P_VEL).def);
        s.set(P_NOTE, 0, 40, 3);
        s.set(P_VEL, 0, 20, 3);
        gridPad(c, 3, true);
        ppad(c, PG_TRIG, true);
        arrow(c, AR_LEFT, true); arrow(c, AR_LEFT, false);
        ppad(c, PG_TRIG, false);
        gridPad(c, 3, false);
        CHECK(s.get(P_NOTE, 0, 3) == 40 && s.get(P_VEL, 0, 3) == s.get(P_VEL, 0) && s.state(0, 3) == ST_STEP);
        // ARP: random of the track
        kpad(c, PG_TRIG);
        CHECK(c.page == PG_ARP);
        changed = false;
        for (int k = 0; k < 6 && !changed; k++) {
            ppad(c, PG_TRIG, true);
            arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
            ppad(c, PG_TRIG, false);
            changed = s.get(P_AOF1, 0) != def(P_AOF1).def;
        }
        CHECK(changed && c.page == PG_ARP);
        // MIX, SETUP: nothing
        kpad(c, PG_MIX);
        const int mix = s.get(P_MIX, 0);
        ppad(c, PG_MIX, true);
        arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
        ppad(c, PG_MIX, false);
        CHECK(s.get(P_MIX, 0) == mix && std::strstr(c.msg, "NO RANDOM") != nullptr && c.selected == 0);
        // without a page pad, LEFT / RIGHT still change track
        arrow(c, AR_RIGHT, true); arrow(c, AR_RIGHT, false);
        CHECK(c.selected == 1);
    }
}
