// LFOs aimed at the speed (SPD) or depth (DEPT) of another LFO of the same track (not itself):
// shared by SeqSampler, SeqFM and SeqTwine (same LFO code). Included by tests/SeqSampler_test.cpp,
// tests/SeqFM_test.cpp and tests/SeqTwine_test.cpp after their CHECK macro (the namespace is theirs).

static void lfoSet(Seq& s, int k, int lk, int v) { s.set(lfoParam(k, lk), 0, v); }
// destination of LFO `from` aimed at LFO `to` (another one)
static int destOf(int from, int to, bool depth) { return kLfoDestsVoice + 2 * (to > from ? to - 1 : to) + (depth ? 1 : 0); }
// cycles run by LFO k of track 0 over `seconds`, at the control rate of the modules
static double lfoCycles(Seq& s, TrackLfos& lf, int k, float seconds) {
    const float dt = 32.f / 48000.f;
    lf.reset(s, 0);
    lf.l[k].run = 0.0;
    for (int i = 0; i < (int)(seconds / dt); i++) lf.tick(s, 0, dt);
    return lf.l[k].run;
}

static void testLfoCrossMod() {
    // speed table: the old law on the knob values, linear in between
    for (int i = 0; i < 128; i++) CHECK(std::fabs(lfoHz((float)i) - 0.01f * std::pow(1000.f, i / 127.f)) < 1e-5f * (1.f + lfoHz((float)i)));
    CHECK(lfoHz(63.5f) > lfoHz(63.f) && lfoHz(63.5f) < lfoHz(64.f) && lfoHz(-3.f) == lfoHz(0.f) && lfoHz(200.f) == lfoHz(127.f));
    // destinations: the voice ones unchanged, then SPD / DEPT of the other LFOs, in order
    // (SeqSampler: then its filter, added later; lfoEnd = end of the LFO destinations)
    const int lfoEnd = kLfoDestsVoice + 2 * (kLfos - 1);
    CHECK(kLfoDests >= lfoEnd && lfoDestParam(0, kLfoDests) < 0);
    for (int d = lfoEnd; d < kLfoDests; d++) CHECK(isLockable(lfoDestParam(0, d)) && !isLfoParam(lfoDestParam(0, d)));
    CHECK(lfoDestParam(0, kLfoDestsVoice) == P_L2SPD && lfoDestParam(0, kLfoDestsVoice + 1) == P_L2DEPT);
    CHECK(lfoDestParam(1, kLfoDestsVoice) == P_L1SPD && lfoDestParam(1, kLfoDestsVoice + 1) == P_L1DEPT);
    CHECK(lfoDestParam(0, lfoEnd - 1) == lfoParam(kLfos - 1, LK_DEPT));
    CHECK(lfoDestParam(kLfos - 1, lfoEnd - 1) == lfoParam(kLfos - 2, LK_DEPT));
    char b[16], want[8];
    for (int k = 0; k < kLfos; k++) {
        for (int d = 0; d < kLfoDests; d++) {
            const int p = lfoDestParam(k, d);
            CHECK(d == 0 ? p < 0 : isLockable(p));
            CHECK(p != lfoParam(k, LK_SPD) && p != lfoParam(k, LK_DEPT));   // never itself
            if (d < kLfoDestsVoice) CHECK(p == lfoDestParam(0, d));
        }
        for (int j = 0; j < kLfos; j++) {
            if (j == k) continue;
            formatValue(lfoParam(k, LK_DEST), destOf(k, j, false), b, sizeof(b));
            std::snprintf(want, sizeof(want), "L%dSP", j + 1);
            CHECK(!std::strcmp(b, want));
            formatValue(lfoParam(k, LK_DEST), destOf(k, j, true), b, sizeof(b));
            std::snprintf(want, sizeof(want), "L%dDP", j + 1);
            CHECK(!std::strcmp(b, want) && lfoDestParam(k, destOf(k, j, true)) == lfoParam(j, LK_DEPT));
        }
    }

    const int voiceDest = 1;
    const int pv = lfoDestParam(0, voiceDest);
    {
        // LFO 2 at SPD 64 (0.34 Hz); LFO 1 (SIN at its top, very slow) on L2SP, depth +32: + 63.5 steps
        Seq s;
        TrackLfos lf;
        lfoSet(s, 1, LK_SPD, 64); lfoSet(s, 1, LK_DEST, voiceDest); lfoSet(s, 1, LK_DEPT, 96);
        const double base = lfoCycles(s, lf, 1, 1.f);
        CHECK(std::fabs(base - lfoHz(64.f)) < 0.01);
        lfoSet(s, 0, LK_SPD, 0); lfoSet(s, 0, LK_PHAS, 32); lfoSet(s, 0, LK_DEST, destOf(0, 1, false));
        lfoSet(s, 0, LK_DEPT, 64 + 32);
        const double fast = lfoCycles(s, lf, 1, 1.f);
        if (verbose) std::printf("  LFO 1 on L2SP: LFO 2 %.2f -> %.2f cycles/s\n", base, fast);
        CHECK(fast > 9.0 && fast < 10.1);
        CHECK(lf.continuous);                                 // LFO 2 still on its destination
        // negative depth: slower, down to the slowest speed
        lfoSet(s, 0, LK_DEPT, 0);
        CHECK(lfoCycles(s, lf, 1, 1.f) < 0.02);
        // the cross modulation is not a voice destination
        lfoSet(s, 1, LK_DEST, 0);
        lfoCycles(s, lf, 1, 0.1f);
        for (int i = 0; i < kLockables; i++) CHECK(lf.mod[i] == 0.f);
        CHECK(!lf.continuous);
    }
    {
        // DEPT: LFO 2 at depth 0 does nothing; LFO 1 on L2DP opens it
        Seq s;
        TrackLfos lf;
        lfoSet(s, 1, LK_SPD, 0); lfoSet(s, 1, LK_PHAS, 32); lfoSet(s, 1, LK_DEST, voiceDest); lfoSet(s, 1, LK_DEPT, 64);
        lfoCycles(s, lf, 1, 0.05f);
        CHECK(lf.mod[pv - kFirstLockable] == 0.f);
        lfoSet(s, 0, LK_SPD, 0); lfoSet(s, 0, LK_PHAS, 32); lfoSet(s, 0, LK_DEST, destOf(0, 1, true)); lfoSet(s, 0, LK_DEPT, 127);
        lfoCycles(s, lf, 1, 0.05f);
        const float full = (def(pv).count - 1) * 63.f / 64.f;
        CHECK(lf.mod[pv - kFirstLockable] > 0.95f * full && lf.mod[pv - kFirstLockable] <= full + 0.01f);
    }
    {
        // a loop between two LFOs (each on the other's speed): stable, speeds within the range
        Seq s;
        TrackLfos lf;
        lfoSet(s, 0, LK_SPD, 64); lfoSet(s, 0, LK_DEST, destOf(0, 1, false)); lfoSet(s, 0, LK_DEPT, 127);
        lfoSet(s, 1, LK_SPD, 40); lfoSet(s, 1, LK_DEST, destOf(1, 0, false)); lfoSet(s, 1, LK_DEPT, 100);
        lfoSet(s, 1, LK_WAVE, LW_SRND);
        const double c = lfoCycles(s, lf, 0, 20.f);
        CHECK(c == c && c > 20.0 * lfoHz(0.f) && c < 20.0 * lfoHz(127.f));
        CHECK(lf.l[0].phase >= 0.0 && lf.l[0].phase < 1.0);
        if (verbose) std::printf("  LFO 1 <-> LFO 2 on their SPD: %.2f cycles of LFO 1 in 20 s\n", c);
        // SYNC = BPM: modulated speed on the nearest division
        lfoSet(s, 0, LK_DEST, voiceDest); lfoSet(s, 1, LK_DEST, 0);
        lfoSet(s, 0, LK_SYNC, 1); lfoSet(s, 0, LK_SPD, 8 * 3);   // 4 steps per cycle: 2 Hz at 120 BPM
        const double sync = lfoCycles(s, lf, 0, 2.f);
        CHECK(std::fabs(sync - 4.0) < 0.05);
    }
}
