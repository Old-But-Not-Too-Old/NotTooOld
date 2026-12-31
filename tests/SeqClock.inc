// Included by the tests of SeqFM, SeqTwine, SeqSampler and SeqTracker: transport shared by the four
// modules (src/SeqClock.hpp). The test defines before: clkPrepare(Seq&) (track 1 plays on its 16
// steps) and clkRun(Seq&) (one sample; the step of track 1 that starts, -1 if none).
struct ClkSignals { float clk = 0.f, rst = 0.f, run = 0.f; };
struct ClkUnit {
    std::unique_ptr<Seq> seq{new Seq};
    seqclock::Transport tr;
    seqclock::ClockOut co;
    int rate = 0, rstLeft = 0;                  // resolution of the CLK output
    ClkSignals out;
    std::vector<std::pair<long, int>> hits;     // sample, step
    bool all(int k) const {                     // every track plays pattern k, and stays on it
        for (int i = 0; i < kTracks; i++)
            if (seq->track[i].cur != k || seq->track[i].target != k || seq->track[i].chained()) return false;
        return true;
    }
    long pulses = 0;
    ClkUnit() { clkPrepare(*seq); }
    // c, r, u: cables CLK, RST, RUN plugged; pat: PATTERN input in volts, < 0 = no cable
    void step(long n, bool toggle, const ClkSignals& in, bool c, bool r, bool u, float pat = -1.f) {
        if (tr.process(*seq, toggle, u, u ? in.run : 0.f, r, r ? in.rst : 0.f, c, c ? in.clk : 0.f, pat >= 0.f, pat)) { co.restart(); rstLeft = 240; }
        const int s = clkRun(*seq);
        if (s >= 0) hits.push_back(std::make_pair(n, s));
        const float was = out.clk;
        out.clk = co.process(seq->playing(), seq->t, seqclock::outRate(rate), seq->stepSeconds(), 1.f / 48000.f) ? 10.f : 0.f;
        if (out.clk > was) pulses++;
        out.rst = rstLeft > 0 ? 10.f : 0.f;
        if (rstLeft > 0) rstLeft--;
        out.run = seq->running ? 10.f : 0.f;
    }
};
// the same steps, at most `late` samples after the master
static bool clkSame(const ClkUnit& a, const ClkUnit& b, long late, size_t from = 0) {
    bool ok = !a.hits.empty() && (a.hits.size() == b.hits.size() || a.hits.size() == b.hits.size() + 1);
    for (size_t i = from; ok && i < b.hits.size(); i++) {
        const long d = b.hits[i].first - a.hits[i].first;
        ok = a.hits[i].second == b.hits[i].second && d >= 0 && d <= late;
        if (!ok) std::printf("  hit %d: step %d at %ld, expected %d at %ld\n", (int)i, b.hits[i].second, b.hits[i].first, a.hits[i].second, a.hits[i].first);
    }
    return ok;
}

static void testClock() {
    const ClkSignals none;
    {   // nothing plugged: internal tempo, PLAY; one pulse per step
        ClkUnit a;
        for (long n = 0; n < 20 * 6000 - 10; n++) a.step(n, n == 0, none, false, false, false);
        CHECK(a.hits.size() == 20 && a.pulses == 20);
        for (size_t i = 0; i < a.hits.size(); i++) CHECK(a.hits[i].second == (int)i % 16 && std::labs(a.hits[i].first - (long)i * 6000) <= 1);
        a.step(0, true, none, false, false, false);
        CHECK(!a.seq->running && !a.seq->paused);
    }
    for (int res = 0; res < 2; res++) {   // three in a row, each with another tempo of its own; the tempo of the first moves
        ClkUnit a, b, c;
        b.seq->bpm = 71; c.seq->bpm = 190;
        a.rate = b.rate = res ? 3 : 0;
        b.seq->ck.setRes(res, 0.0); c.seq->ck.setRes(res, 0.0);
        ClkSignals ia, ib;
        for (long n = 0; n < 600000; n++) {
            if (n == 100000) a.seq->bpm = 174;
            if (n == 250000) a.seq->bpm = 64;
            if (n == 400000) a.seq->bpm = 131;
            const ClkSignals oa = a.out, ob = b.out;     // one sample per cable
            a.step(n, n == 1000 || n == 450000 || n == 470000, none, false, false, false);
            b.step(n, false, oa, true, true, true);
            c.step(n, false, ob, true, true, true);
        }
        CHECK(clkSame(a, b, 3));
        CHECK(clkSame(a, c, 6));
        CHECK(std::fabs(c.seq->stepSeconds() - 15.0 / 131) < 0.002);
    }
    {   // what Tape 8 sends: RUN and RST, the first clock 2 ms later; a pause in the middle of a step
        ClkUnit b;
        ClkSignals in;
        const long lead = 96, st = 5000;
        long pos = -lead;
        double sec = 0.0;
        for (long n = 0; n < 330000; n++) {
            const bool roll = n >= 2000 && !(n >= 2000 + lead + 5 * st + 2000 && n < 150000);
            in.run = roll ? 10.f : 0.f;
            in.rst = n >= 2000 && n < 2048 ? 10.f : 0.f;
            in.clk = roll && pos >= 0 && pos % st < 48 ? 10.f : 0.f;
            if (roll) pos++;
            b.step(n, false, in, true, true, true);
            if (n == 100000) CHECK(!b.seq->running && b.seq->paused);
            if (n == 160000) sec = b.seq->stepSeconds();
        }
        CHECK(std::fabs(sec - st / 48000.0) < 1e-4);         // the pause is not taken for a tempo
        CHECK(b.hits.size() > 30 && b.hits[0].first == 2000 + lead);
        for (size_t i = 0; i < b.hits.size(); i++) CHECK(b.hits[i].second == (int)i % 16);
        if (b.hits.size() > 6) CHECK(b.hits[6].first == 150000 + 3000);
        in = ClkSignals();                                   // stopped, then RST: step 1 at the next start
        b.step(0, false, in, true, true, true);
        CHECK(b.seq->paused);
        in.rst = 10.f; b.step(0, false, in, true, true, true);
        CHECK(!b.seq->paused && !b.seq->running);
        b.hits.clear();
        in.rst = 0.f; in.run = 10.f;
        for (int n = 0; n < 200; n++) b.step(n, false, in, true, true, true);
        CHECK(b.hits.empty() && b.seq->running && !b.seq->playing());   // waits for the clock
        in.clk = 10.f; b.step(200, false, in, true, true, true);
        CHECK(b.hits.size() == 1 && b.hits[0].second == 0);
    }
    {   // RUN alone: step 1 at each start; PLAY works between the edges; RST alone
        ClkUnit b;
        ClkSignals in;
        in.run = 10.f;
        long n = 0;
        for (; n < 15000; n++) b.step(n, false, in, false, false, true);
        CHECK(b.hits.size() == 3);
        in.run = 0.f; b.step(n++, false, in, false, false, true);
        CHECK(!b.seq->running && !b.seq->paused);
        b.hits.clear();
        b.step(n++, true, in, false, false, true);
        for (int i = 0; i < 7000; i++) b.step(n++, false, in, false, false, true);
        CHECK(b.seq->running && b.hits.size() == 2 && b.hits[0].second == 0);
        b.hits.clear();
        in.rst = 10.f;
        for (int i = 0; i < 100; i++) b.step(n++, false, in, false, true, false);
        CHECK(b.hits.size() == 1 && b.hits[0].second == 0 && b.out.rst > 0.f);
    }
    {   // CLK unplugged, then plugged again while playing: no step lost or played twice
        ClkUnit a, b;
        b.seq->bpm = 123;
        for (long n = 0; n < 400000; n++) {
            const ClkSignals oa = a.out;
            a.step(n, n == 0, none, false, false, false);
            b.step(n, false, oa, n < 100000 || n > 250000, true, true);
        }
        CHECK(b.hits.size() >= 65);
        for (size_t i = 0; i < b.hits.size(); i++) CHECK(b.hits[i].second == (int)i % 16);
        CHECK(std::labs(a.hits.back().first - b.hits.back().first) <= 2);
    }
    CHECK(seqclock::patternOf(0.f) == 0 && seqclock::patternOf(1.f) == 1 && seqclock::patternOf(7.8f) == 8 && seqclock::patternOf(2.5f) == 0 &&
          seqclock::patternOf(9.f) == 0 && seqclock::patternOf(-1.f) == 0);
    {   // PATTERN, internal tempo: at once, all the tracks, from step 1; free in between
        ClkUnit a;
        long n = 0;
        a.step(n++, false, none, false, false, false, 3.f);
        CHECK(a.all(2) && !a.seq->running);                  // stopped: ready
        a.step(n++, false, none, false, false, false, 0.f);
        a.step(n++, false, none, false, false, false, 1.f);
        CHECK(a.all(0));
        a.seq->setChain(1, 0, 3);
        a.step(n++, true, none, false, false, false, 1.f);
        CHECK(a.seq->running && a.all(0));                   // the start gives the pattern again, the chain is gone
        a.hits.clear();
        for (int i = 0; i < 6000 * 5 + 100; i++) a.step(n++, false, none, false, false, false, 1.f);
        CHECK(a.hits.size() == 5 && a.hits.back().second == 5);
        a.seq->setChain(1, 0, 3);
        for (int i = 0; i < 100; i++) a.step(n++, false, none, false, false, false, 1.f);
        CHECK(a.seq->track[1].chained());                    // nothing new asked: changed by hand
        a.step(n++, false, none, false, false, false, 1.5f);
        a.step(n++, false, none, false, false, false, 0.f);
        CHECK(a.seq->track[1].chained());                    // not an order
        a.out.rst = 0.f;
        a.step(n++, false, none, false, false, false, 5.f);
        CHECK(a.all(4) && a.seq->running && a.out.rst > 0.f);   // the RST output follows
        a.step(n++, false, none, false, false, false, 1.f);
        CHECK(a.all(0) && a.hits.back().second == 0);
        a.seq->allTo(2);
        a.step(n++, false, none, false, false, false);       // cable removed: nothing moves
        CHECK(a.seq->running && a.seq->track[3].target == 2);
        a.step(n++, false, none, false, false, false, 1.f);  // plugged again
        CHECK(a.all(0));
    }
    {   // PATTERN with CLK, RST and RUN: 2 ms before the pulse; a pause keeps what is played
        ClkUnit b;
        ClkSignals in;
        const long st = 5000, lead = 96;
        bool armed = false;
        for (long n = 0; n < 60 * st; n++) {
            const long k = n / st;                           // P1 from pulse 0, P2 from 21, P1 from 40
            in.run = 10.f;
            in.rst = n < 48 ? 10.f : 0.f;
            in.clk = n >= lead && (n - lead) % st < 48 ? 10.f : 0.f;
            const float pat = n < 21 * st ? 1.f : n < 40 * st ? 2.f : 1.f;
            b.step(n, false, in, true, true, true, pat);
            if (n == 21 * st) armed = b.all(1) && !b.seq->playing();
            if (n == 30 * st) CHECK(b.all(1) && b.seq->playing());
            (void)k;
        }
        CHECK(armed);
        std::vector<std::pair<long, int>> p1;                // track 1 has steps in P1 only
        for (const auto& h : b.hits) if (h.first >= 40 * st) p1.push_back(h);
        CHECK(b.hits.size() == 21 + 20 && p1.size() == 20);
        for (size_t i = 0; i < p1.size(); i++) CHECK(p1[i].second == (int)i % 16 && p1[i].first == (long)(40 + i) * st + lead);
        b.seq->setTarget(2, 6);
        in.run = 0.f; b.step(0, false, in, true, true, true, 1.f);
        in.run = 10.f; b.step(1, false, in, true, true, true, 1.f);
        CHECK(b.seq->running && b.seq->track[2].target == 6);   // pause: the change made by hand stays
        in.rst = 10.f; b.step(2, false, in, true, true, true, 1.f);
        CHECK(b.all(0));                                        // RST: the pattern asked for
    }
}
