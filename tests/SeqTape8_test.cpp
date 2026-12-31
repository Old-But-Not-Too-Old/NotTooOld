// SeqFM and SeqTracker following the real engine of Tape 8 (CLK, RST, RUN), outside Rack: start,
// pauses anywhere in a step, stop.
//   g++ -std=c++11 -O2 -I src tests/SeqTape8_test.cpp -o seqtape8_test && ./seqtape8_test
#include "Tape8Engine.hpp"
#include "SeqFMSeq.hpp"
#include "SeqTrackerSeq.hpp"
#include <cstdio>
#include <memory>

static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::printf("FAIL line %d  %s\n", __LINE__, #c); } } while (0)

struct Tape {
    std::unique_ptr<tape8::Engine> e{new tape8::Engine};
    float in[tape8::TRACKS] = {};
    int n = 0;
    long pulses = -1;                    // sixteenth notes since the last RST
    bool clk = false, rst = false;
    explicit Tape(double bpm) {
        e->newFolder = []() { return std::string("."); };   // nothing is recorded
        e->wantBpm.store((float)bpm);
        e->setSampleRate(48000);
        for (int i = 0; i < 4000; i++) step();
    }
    void step() {
        e->process(in, in, 0xff);
        if (++n % 64 == 0) e->service();
        if (e->resetOut && !rst) pulses = -1;
        if (e->clockOut && !clk) pulses++;
        rst = e->resetOut;
        clk = e->clockOut;
    }
};

template <class S>
struct Follow {
    std::unique_ptr<S> s{new S};
    seqclock::Transport tr;
    void cables(const tape8::Engine& e) {
        tr.process(*s, false, true, e.runOut ? 10.f : 0.f, true, e.resetOut ? 10.f : 0.f, true, e.clockOut ? 10.f : 0.f,
                   true, (float)e.patternOut);
    }
};

int main() {
    for (double bpm : {92.0, 127.3, 171.0}) {
        Tape t(bpm);
        Follow<sfm::Seq> f;
        Follow<trk::Seq> k;
        for (int i = 0; i < 16; i++) {
            f.s->setState(0, i, sfm::ST_STEP);
            k.s->put(0, i);
            k.s->track[0].p().line[i].note = trk::noteOfDegree(0);
        }
        f.s->track[0].p().first = 0;
        f.s->track[0].p().last = k.s->track[0].p().last = 15;
        f.s->bpm = 60;                                       // their own tempo does not matter
        k.s->bpm = 200;
        long hf = 0, hk = 0, bad = 0, badTempo = 0;
        auto run = [&](long n) {
            for (long i = 0; i < n; i++) {
                t.step();
                f.cables(*t.e);
                k.cables(*t.e);
                f.s->process(f.s->stepsPerSample(48000.f));
                k.s->process(1.0 / 48000.0);
                if (f.s->ntrigs) { hf++; if (f.s->trigs[0].step != t.pulses % 16) bad++; }
                if (k.s->fired & 1) { hk++; if (k.s->track[0].played != t.pulses % 16) bad++; }
                k.s->fired = 0;
                if (hf > 4 && f.s->playing() && std::fabs(f.s->stepSeconds() * bpm / 15.0 - 1.0) > 0.01) badTempo++;
            }
        };
        run(3000);
        CHECK(hf == 0 && hk == 0);
        t.e->press(tape8::CMD_PLAY);
        run(60000);
        CHECK(hf > 6 && hf == hk && t.pulses + 1 == hf);
        for (int p = 0; p < 40; p++) {                       // pause, wait, go on
            t.e->press(tape8::CMD_PLAY);
            run(9000 + 331 * p);
            CHECK(!f.s->running && f.s->paused && !k.s->running);
            const long at = hf;
            t.e->press(tape8::CMD_PLAY);
            run(21000 + 997 * p);
            CHECK(hf > at && hf == hk && t.pulses + 1 == hf);
        }
        CHECK(bad == 0);
        CHECK(badTempo == 0);
        t.e->press(tape8::CMD_STOP);                         // stop, start: step 1
        run(20000);
        CHECK(!f.s->running);
        hf = hk = 0;
        t.e->press(tape8::CMD_PLAY);
        run(50000);
        CHECK(hf == t.pulses + 1 && hf == hk && hf > 4 && bad == 0);

        // markers: P1 at 0, P2 at 20, P1 at 27; both play each pattern from step 1, on the clock of the marker
        t.e->press(tape8::CMD_STOP);
        run(20000);
        {
            std::lock_guard<std::mutex> lock(t.e->mx);
            t.e->song.setMark(0, 1);
            t.e->song.setMark(20, 2);
            t.e->song.setMark(27, 1);
        }
        for (int i = 0; i < 16; i++) {
            f.s->allTo(1); k.s->allTo(1);
            f.s->setState(0, i, sfm::ST_STEP);
            k.s->put(0, i);
            k.s->track[0].p().line[i].note = trk::noteOfDegree(0);
        }
        f.s->track[0].p().first = 0;
        f.s->track[0].p().last = k.s->track[0].p().last = 15;
        run(3000);
        t.e->press(tape8::CMD_PLAY);
        long hits = 0, wrong = 0;
        t.pulses = -1;
        for (long i = 0; i < 48000 * 8 && t.pulses < 40; i++) {
            t.step();
            f.cables(*t.e);
            k.cables(*t.e);
            f.s->process(f.s->stepsPerSample(48000.f));
            k.s->process(1.0 / 48000.0);
            const int from = t.pulses >= 27 ? 27 : t.pulses >= 20 ? 20 : 0, pat = from == 20 ? 1 : 0;
            if (f.s->ntrigs) {
                hits++;
                if (f.s->trigs[0].step != (t.pulses - from) % 16 || f.s->trigs[0].pat != pat || !(k.s->fired & 1) ||
                    k.s->track[0].played != (t.pulses - from) % 16 || k.s->track[7].cur != pat) wrong++;
            }
            k.s->fired = 0;
        }
        CHECK(hits == 41 && wrong == 0);
    }
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
