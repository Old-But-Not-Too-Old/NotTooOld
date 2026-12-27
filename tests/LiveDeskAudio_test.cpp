// LiveDesk, sound: loops and console, driven through Control like the module does.
//   g++ -std=c++11 -O2 -I src tests/LiveDeskAudio_test.cpp -o livedesk_audio_test && ./livedesk_audio_test
//   groups, can run in parallel: loop grid sync mix eq filt fx mast ; cpu alone
#include "LiveDeskMix.hpp"
#include <chrono>
#include <functional>
#include <limits>
#include <string>
#include <vector>

using namespace ldk;
static const double kPi = 3.14159265358979323846;
static int checks = 0, fails = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails <= 40) { std::printf("FAIL line %d: %s  ", __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)

struct Rig {
    Desk d;
    Control c;
    bool in[kCh] = {};
    int64_t n = 0;                          // frames done
    float clockPeriod = 0.f;                // frames between pulses (sixteenths), 0: no clock
    double nextPulse = 0.0; int high = 0;
    bool reset = false;
    float out[8] = {};
    std::function<void(int64_t, float (*)[2])> source = [](int64_t, float (*)[2]) {};
    std::function<void(int64_t)> onFrame = [](int64_t) {};
    explicit Rig(float fs = 48000.f, float seconds = 20.f) {
        d.setSampleRate(fs, seconds);
        c.simulated = false;
    }
    void frame() {
        if (n % kBlock == 0) {
            d.clock.setExternal(clockPeriod > 0.f);
            c.tick(kBlock / d.fs);
            d.control(c, in);
        }
        float x[kCh][2] = {};
        source(n, x);
        if (clockPeriod > 0.f && n >= nextPulse) { nextPulse += clockPeriod; high = 48; }
        d.process(x, high > 0 ? 10.f : 0.f, reset ? 10.f : 0.f, out);
        if (high > 0) high--;
        onFrame(n);
        n++;
    }
    void run(int64_t frames) { while (frames-- > 0) frame(); }
    void until(int64_t to) { while (n < to) frame(); }
    void press(int i) { c.bottomPress(i); c.bottomClear[i] = false; }
    void loopOnly(int i) { c.val.v[G_MIX][i] = 1.f; }
    // a channel straight to the main output at gain 1
    void unity(int i) { c.val.v[G_GAIN][i] = 0.5f; c.val.v[G_VOL][i] = std::sqrt(0.5f); c.val.v[G_MST3][MC_MAIN] = std::sqrt(1.f / 1.4125f); c.val.v[G_PAN][i] = 0.5f; }
};
static float code(int64_t n) {               // noise that tells the frame
    uint32_t h = (uint32_t)n * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return (float)(h % 20011) / 20011.f * 8.f - 4.f;
}
static const float LSB = 10.f / 32767.f;

static void testLoop() {
    // free take: exact length, exact content, no click with a sine that does not close
    for (int i : {0, 6}) {
        Rig r;
        r.in[i] = true; r.unity(i); r.loopOnly(i);
        const double w = 2 * kPi * 217.3 / 48000;
        r.source = [&](int64_t n, float (*x)[2]) { x[i][0] = 4.f * std::sin(w * n); x[i][1] = 4.f * std::cos(w * n); };
        r.run(3200);
        r.press(i); r.run(32 * 700);
        CHECK(r.d.ch[i].loop.state == LS_REC, "state %d", r.d.ch[i].loop.state);
        r.press(i); r.run(32 * 40);
        Looper& l = r.d.ch[i].loop;
        CHECK(l.state == LS_PLAY && l.len == 32 * 700, "len %d", l.len);
        CHECK(l.seam > 0 && l.baked == l.seam, "seam %d %d", l.baked, l.seam);
        r.run(9600);
        float worst = 0.f, top = 0.f, last = r.out[0];
        for (int k = 0; k < 32 * 1500; k++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; top = std::max(top, std::fabs(last)); }
        CHECK(worst < 4.f * w * 1.7, "step %g for %g", worst, 4 * w);
        CHECK(top > (i ? 2.6f : 3.8f), "level %g", top);
        // stop and start again: no click either
        for (int m = 0; m < 6; m++) {
            if (m & 1) r.c.setLoop(i, LS_PLAY); else r.c.setLoop(i, LS_STOP);
            for (int k = 0; k < 2400; k++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; }
            if (!(m & 1)) CHECK(r.out[0] == 0.f, "stopped but %g", r.out[0]);
        }
        CHECK(worst < 4.f * w * 1.7, "stop/start step %g", worst);
        r.c.clearLoop(i);
        for (int k = 0; k < 2400; k++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; }
        CHECK(worst < 4.f * w * 1.7, "clear step %g", worst);
        CHECK(l.state == LS_EMPTY && l.len == 0 && r.c.loop[i] == LS_EMPTY, "not cleared");
    }
    // content, then speed 2, reverse, half, back to 1; the seam at its shortest
    {
        Rig r;
        const int i = 1;
        r.in[i] = true; r.unity(i); r.loopOnly(i); r.c.val.v[G_SEAM][i] = 0.f;
        r.source = [&](int64_t n, float (*x)[2]) { x[i][0] = code(n); x[i][1] = -code(n); };
        r.run(19200); r.press(i); r.run(9600); r.press(i); r.run(4800);
        Looper& l = r.d.ch[i].loop;
        int bad = 0;
        for (int k = l.seam; k < l.len; k++) bad += std::fabs(l.buf[0][k] * LSB - code(19200 + k)) > 2 * LSB || std::fabs(l.buf[1][k] * LSB + code(19200 + k)) > 2 * LSB;
        CHECK(!bad, "%d frames differ", bad);
        r.run(9600);
        int64_t p = l.pos >> 32; r.run(1000);
        CHECK(((l.pos >> 32) - p - 1000) % l.len == 0, "1x moved %d", (int)((l.pos >> 32) - p));
        for (float target : {2.f, -1.f, 0.5f, 1.f}) {
            float best = 9.f, knob = 0.f;
            for (int q = 0; q <= 1000; q++) if (std::fabs(loopSpeed(q / 1000.f) - target) < best) { best = std::fabs(loopSpeed(q / 1000.f) - target); knob = q / 1000.f; }
            r.c.val.v[G_SPEED][i] = knob; r.run(19200);
            const int64_t a = l.pos; r.run(2000);
            double moved = (l.pos - a) / 4294967296.0, want = 2000.0 * loopSpeed(knob);
            double e = std::fmod(moved - want, (double)l.len); if (e > l.len / 2.0) e -= l.len; if (e < -l.len / 2.0) e += l.len;
            CHECK(std::fabs(e) < 0.1, "speed %g: %g for %g", target, moved, want);
        }
        CHECK((uint32_t)l.pos == 0, "1x again but between two frames");
    }
    // overdub: the old sound times FDBK plus the new one
    for (float fb : {1.f, 0.5f}) {
        Rig r;
        const int i = 5;
        r.in[i] = true; r.unity(i); r.loopOnly(i); r.c.val.v[G_FDBK][i] = fb;
        float v = 2.f;
        r.source = [&](int64_t, float (*x)[2]) { x[i][0] = v; };
        r.run(320); r.press(i); r.run(9600); r.press(i); r.run(9600);
        Looper& l = r.d.ch[i].loop;
        v = 1.f; r.press(i); r.run(9600 * 3);
        CHECK(l.state == LS_DUB, "no dub");
        float want = 2.f; for (int k = 0; k < 3; k++) want = want * fb + 1.f;
        v = 0.f; r.press(i); r.run(4800);
        CHECK(std::fabs(l.buf[0][5000] * LSB - want) < 0.02f, "fb %g: %g for %g", fb, l.buf[0][5000] * LSB, want);
        const int16_t keep = l.buf[0][5000]; r.run(9600 * 3);
        CHECK(l.buf[0][5000] == keep, "changed after the overdub");
        for (int k = 0; k < 40; k++) { v = 9.f; if (k == 0) r.press(i); r.run(9600); }
        for (int k = 0; k < l.len; k++) if (std::abs((int)l.buf[0][k]) > 32767) CHECK(false, "wrap");
        CHECK(l.buf[0][5000] > 25000, "saturates, does not wrap: %d", l.buf[0][5000]);
    }
    // long seam taken late, longest loop, no memory
    {
        Rig r(48000.f, 2.f);
        r.in[0] = true;
        r.press(0); r.run(48000 * 3);
        CHECK(r.d.ch[0].loop.state == LS_PLAY && r.d.ch[0].loop.len == 96000, "longest: %d", r.d.ch[0].loop.len);
        CHECK(std::fabs(r.c.loopMax[0] - 2.f) < 0.01f, "max %g", r.c.loopMax[0]);
        Rig z(48000.f, 0.5f);
        z.in[0] = true; z.press(0); z.run(6400);
        CHECK(z.d.ch[0].loop.cap == 0 && z.c.loop[0] == LS_EMPTY && z.c.msgAge < 1.f, "no memory");
        z.source = [](int64_t, float (*x)[2]) { x[0][0] = 1.f; }; z.run(4800);
        CHECK(z.out[0] > 0.1f, "console works without loops: %g", z.out[0]);
    }
    // random presses at random speeds: positions stay inside, output stays finite
    {
        Rig r(48000.f, 2.f);
        unsigned s = 1; auto rnd = [&]() { s = s * 1664525u + 1013904223u; return s >> 8; };
        for (int i = 0; i < kCh; i++) r.in[i] = true;
        r.source = [&](int64_t n, float (*x)[2]) { for (int i = 0; i < kCh; i++) { x[i][0] = code(n + i) * 3.f; x[i][1] = n % 9973 ? -x[i][0] : std::numeric_limits<float>::quiet_NaN(); } };
        for (int k = 0; k < 4000; k++) {
            const int i = rnd() % kCh;
            switch (rnd() % 7) {
                case 0: r.c.clearLoop(i); break;
                case 1: r.c.setLoop(i, LS_STOP); break;
                case 2: r.c.val.v[rnd() % kGroups][i] = (rnd() % 1001) / 1000.f; break;
                case 3: r.c.loopQuant = rnd() % kQuants; break;
                case 4: r.clockPeriod = rnd() % 2 ? 4000.f + rnd() % 4000 : 0.f; r.nextPulse = (double)r.n; break;
                default: r.press(i); break;
            }
            r.run(rnd() % 900);
            r.reset = rnd() % 50 == 0; r.frame(); r.reset = false;
            for (int o = 0; o < 8; o++) CHECK(r.out[o] >= -10.6f && r.out[o] <= 10.6f, "out %d %g", o, r.out[o]);
            for (int q = 0; q < kCh; q++) { const Looper& l = r.d.ch[q].loop; if (l.len) CHECK(l.pos >= 0 && (l.pos >> 32) < l.len && l.len <= l.cap, "pos"); }
        }
    }
}

// starts and ends on the bar / beat, early or late
static void testBeats() {                                        // beats on the screen, and those left before the loop starts
    Rig r; r.in[0] = true; r.c.loopQuant = Q_BAR; r.clockPeriod = 6000.f;
    r.run(96000 * 2 + 64);
    for (int b = 0; b < 4; b++) {
        r.until(96000 * 2 + 24000 * b + 12000);
        CHECK(r.c.grid && r.c.beat == b && r.c.beatsLeft == 4 - b, "beat %d for %d, %d left", r.c.beat, b, r.c.beatsLeft);
    }
    r.press(0); r.run(640);
    CHECK(r.c.loopPending[0] == Looper::P_REC && r.c.beatsLeft == 1, "waiting");
    r.until(96000 * 3 + 640);
    CHECK(!r.c.loopPending[0] && r.c.loop[0] == LS_REC && r.c.beat == 0, "started on beat 1");
    r.c.loopQuant = Q_BEAT; r.run(64); CHECK(r.c.grid && r.c.beatsLeft == 0, "beats: no countdown");
    r.c.loopQuant = Q_FREE; r.run(64); CHECK(!r.c.grid, "free: beats not shown");
}

static void testGrid() {
    testBeats();
    const int bar = 96000, beat = 24000;                          // 120 BPM
    struct Case { int quant, start, stop, from, len; };
    const Case cases[] = {
        {Q_BAR, 50000, 250000, bar, 2 * bar},                     // both early
        {Q_BAR, bar + 3200, 3 * bar + 4800, bar, 2 * bar},        // both a little late
        {Q_BAR, bar + 16000, 3 * bar + 16000, 2 * bar, 2 * bar},  // too late: next bar
        {Q_BEAT, 100000, 170000, bar, 3 * beat},                  // both late, by 4000 and 2000
        {Q_BEAT, 104000, 191900, 120000, 3 * beat},               // too late: next beat
        {Q_BEAT, 119000, 191900, 120000, 3 * beat},
    };
    for (const Case& k : cases) for (int seamKnob = 0; seamKnob < 2; seamKnob++) {
        Rig r;
        const int i = 0;
        r.in[i] = true; r.unity(i); r.loopOnly(i); r.c.loopQuant = k.quant; r.c.val.v[G_SEAM][i] = seamKnob ? 0.8f : 0.f;
        int64_t firstBar = -1;
        r.source = [&](int64_t n, float (*x)[2]) { x[i][0] = code(n); x[i][1] = 0.f; };
        r.onFrame = [&](int64_t n) { if (r.d.sinceBar == 0 && firstBar < 0) firstBar = n; };
        r.until(k.start / 32 * 32); r.press(i);
        r.until(k.stop / 32 * 32); r.press(i);
        r.until(500000);
        Looper& l = r.d.ch[i].loop;
        CHECK(l.state == LS_PLAY, "state %d", l.state);
        CHECK(std::abs(l.len - k.len) <= 1, "quant %d start %d: len %d for %d", k.quant, k.start, l.len, k.len);
        CHECK(l.beats == (k.len + 1) / beat, "beats %d", l.beats);
        int64_t from = -1;                                        // which frame is in the buffer?
        for (int64_t t = k.from - 4000; t < k.from + 4000; t++) {
            bool same = true;
            for (int q = 0; q < 4 && same; q++) same = std::fabs(l.buf[0][l.seam + 100 + q] * LSB - code(t + l.seam + 100 + q)) < 2 * LSB;
            if (same) { from = t; break; }
        }
        CHECK(std::llabs(from - k.from) <= 2, "quant %d start %d: from %d for %d (first bar %d)", k.quant, k.start, (int)from, k.from, (int)firstBar);
        int bad = 0;
        for (int q = l.seam; q < l.len; q++) bad += std::fabs(l.buf[0][q] * LSB - code(from + q)) > 2 * LSB;
        CHECK(!bad, "%d frames differ", bad);
        const int64_t phase = (r.n - from) % l.len;               // plays in time
        CHECK(std::llabs((l.pos >> 32) - phase) <= 40, "phase %d for %d", (int)(l.pos >> 32), (int)phase);
    }
    // a second press cancels; without clock AUTO is free, with a clock it waits for the bar
    Rig r;
    r.in[0] = true; r.c.loopQuant = Q_BAR;
    r.until(48000); r.press(0); r.run(64);
    CHECK(r.c.loopPending[0] == Looper::P_REC && r.c.loop[0] == LS_EMPTY, "should wait");
    r.press(0); r.run(100000);
    CHECK(r.c.loop[0] == LS_EMPTY && !r.c.loopPending[0], "not cancelled");
    Rig a;
    a.until(48000); a.press(0); a.run(64);
    CHECK(a.c.loop[0] == LS_REC, "AUTO without clock: free");
    Rig b;
    b.clockPeriod = 6000.f; b.until(48000); b.press(0); b.run(64);
    CHECK(b.c.loop[0] == LS_EMPTY && b.c.loopPending[0] == Looper::P_REC, "AUTO with a clock: bar");
    b.until(96100);
    CHECK(b.c.loop[0] == LS_REC, "started on the bar");
    // stop during a take: kept up to the last bar
    b.until(96000 * 3 + 32000); b.c.setLoop(0, LS_STOP); b.run(64);
    CHECK(b.c.loop[0] == LS_STOP && std::abs(b.d.ch[0].loop.len - 2 * bar) <= 2, "stopped take %d", b.d.ch[0].loop.len);
}

// follows the clock: drift, tempo change, RESET
static void testSync() {
    for (float period : {6000.f, 6003.7f, 5721.3f}) {
        Rig r;
        const int i = 2;
        r.in[i] = true; r.unity(i); r.loopOnly(i);
        const double w = 2 * kPi * 110.0 / 48000;
        r.source = [&](int64_t n, float (*x)[2]) { x[i][0] = x[i][1] = 3.f * std::sin(w * n); };
        r.clockPeriod = period;
        r.run(1000); r.press(i);
        r.until((int64_t)(period * 40)); r.press(i);
        r.until((int64_t)(period * 100));
        Looper& l = r.d.ch[i].loop;
        CHECK(l.state == LS_PLAY && l.beats > 0 && l.beats % 4 == 0, "state %d beats %d", l.state, l.beats);
        float worst = 0.f, last = r.out[0]; double off = 0.0;
        // bars are at multiples of 16 periods
        for (int64_t k = 0; k < (int64_t)(period * 16 * 12); k++) {
            r.frame();
            worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0];
            if (k % 1000 == 0) {
                double ph = std::fmod(r.n / (double)(period * 4), l.beats) / l.beats, e = std::fabs(ph - (double)l.pos / 4294967296.0 / l.len);
                // the start of the loop is one of the bars of its length
                double g = 4.0 / l.beats; e = std::fmod(e, g); e = std::min(e, g - e);
                off = std::max(off, e * l.len);
            }
        }
        CHECK(off < 0.003 * 48000, "period %g: off by %g frames", period, off);
        CHECK(worst < 3.f * w * 2.2, "period %g: step %g for %g", period, worst, 3 * w);
        // tempo change: starts again on the bars, no click
        r.clockPeriod = period * 0.9f; r.run((int64_t)(period * 32)); worst = 0.f; last = r.out[0];
        int starts = 0, onBar = 0;
        for (int64_t k = 0; k < (int64_t)(period * 16 * 8); k++) {
            const float before = l.sinceStart; const float xf = l.xf; const int bc = l.beatCount;
            r.frame();
            worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0];
            if (l.beatCount == 0 && bc != 0) { starts++; onBar += (l.pos >> 32) <= 2 || (l.pos >> 32) >= l.len - 1450; }
            (void)before; (void)xf;
        }
        CHECK(starts > 0 && onBar == starts, "%d starts, %d in time", starts, onBar);
        CHECK(worst < 3.f * w * 2.6 + 0.06f, "tempo change: step %g", worst);
    }
    // RESET: beat 1 now, and the loop starts again with it
    Rig r;
    r.in[0] = true; r.clockPeriod = 6000.f;
    r.run(1000); r.press(0); r.until(6000 * 16 * 2 + 1000 - 1000 % 32); r.press(0);
    r.until(6000 * 16 * 3 + 6000 * 5 - 1);
    r.reset = true; r.run(48); r.reset = false; r.run(200);
    CHECK(r.d.sinceBar >= 0 && r.d.sinceBar < 300, "bar %d", r.d.sinceBar);
    CHECK((r.d.ch[0].loop.pos >> 32) < 300, "loop at %d", (int)(r.d.ch[0].loop.pos >> 32));
    // slow quarter clock: a pulse is not a new start
    Rig q;
    q.d.clock.resolution = holdfx::Clock::QUARTER; q.clockPeriod = 72000.f;                 // 40 BPM
    int bars = 0; q.onFrame = [&](int64_t) { bars += q.d.sinceBar == 0; };
    q.run(72000 * 9 - 100);
    CHECK(bars == 3, "%d bars in 9 beats", bars);
    CHECK(std::fabs(q.d.clock.bpm() - 40.0) < 0.2, "bpm %g", q.d.clock.bpm());
    // tap
    Rig t;
    for (int k = 0; k < 5; k++) { t.c.taps++; t.run(48000 * 60 / 100 / 32 * 32); }
    CHECK(std::fabs(t.c.bpm - 100.f) < 0.5f, "tap %g", t.c.bpm);
}

static void testMix() {
    auto level = [](Rig& r, int o) { r.run(9600); return r.out[o]; };
    {   // gains of a stereo and of a mono channel
        Rig r;
        r.source = [&](int64_t, float (*x)[2]) { x[0][0] = 1.f; x[0][1] = 2.f; x[4][0] = 1.f; };
        r.in[0] = true; r.unity(0);
        CHECK(std::fabs(level(r, 0) - 1.f) < 0.002f && std::fabs(r.out[1] - 2.f) < 0.004f, "%g %g", r.out[0], r.out[1]);
        r.c.val.v[G_PAN][0] = 1.f;
        CHECK(std::fabs(level(r, 0)) < 1e-3f && std::fabs(r.out[1] - 2.f) < 0.004f, "right: %g %g", r.out[0], r.out[1]);
        r.in[0] = false; r.in[4] = true; r.unity(4);
        CHECK(std::fabs(level(r, 0) - 0.7071f) < 0.002f && std::fabs(r.out[1] - 0.7071f) < 0.002f, "mono %g %g", r.out[0], r.out[1]);
        r.c.val.v[G_VOL][4] = 0.f;
        CHECK(level(r, 0) == 0.f, "fader closed %g", r.out[0]);
        for (int k = 0; k < kCh; k++) r.in[k] = false;
        CHECK(level(r, 1) == 0.f, "nothing patched");
    }
    {   // sends before / after the fader, mute, solo, levels of the AUX outputs
        Rig r;
        r.source = [&](int64_t, float (*x)[2]) { for (int i = 0; i < kCh; i++) x[i][0] = x[i][1] = 1.f; };
        r.in[0] = r.in[1] = true; r.unity(0); r.unity(1);
        const float u = std::sqrt(1.f / 1.4125f);
        for (int a = 0; a < 3; a++) { r.c.val.v[G_AUX1 + a][0] = u; r.c.val.v[G_AUX1 + a][1] = 0.f; r.c.val.v[G_MST3][MC_AUX1 + a] = u; }
        r.c.auxPost[1] = true;
        CHECK(std::fabs(level(r, 2) - 1.f) < 0.003f && std::fabs(r.out[4] - 1.f) < 0.003f, "%g %g", r.out[2], r.out[4]);
        r.c.val.v[G_VOL][0] = 0.f;
        CHECK(std::fabs(level(r, 2) - 1.f) < 0.003f && std::fabs(r.out[4]) < 1e-3f && std::fabs(r.out[6] - 1.f) < 0.003f, "fader down: pre %g post %g", r.out[2], r.out[4]);
        r.c.mute[0] = true;
        CHECK(std::fabs(level(r, 2)) < 1e-3f && std::fabs(r.out[0] - 1.f) < 0.004f, "mute: aux %g main %g", r.out[2], r.out[0]);
        r.c.mute[0] = false; r.unity(0); r.c.solo[1] = true;
        CHECK(std::fabs(level(r, 2)) < 1e-3f && std::fabs(r.out[0] - 1.f) < 0.004f, "solo: aux %g main %g", r.out[2], r.out[0]);
        r.c.solo[1] = false; r.c.val.v[G_MST3][MC_AUX1] = 0.f;
        CHECK(std::fabs(level(r, 2)) < 1e-3f && std::fabs(r.out[0] - 2.f) < 0.01f, "aux level: %g main %g", r.out[2], r.out[0]);
        CHECK(r.c.level[0] > 0.8f && r.c.level[0] < 1.1f && r.c.mainLevel > 1.7f, "meters %g %g", r.c.level[0], r.c.mainLevel);
        // presets keep PRE / POST and the grid of the loops
        r.c.loopQuant = Q_BEAT; r.c.save(3); r.c.auxPost[1] = false; r.c.loopQuant = Q_FREE; r.c.recall(3);
        CHECK(r.c.auxPost[1] && r.c.loopQuant == Q_BEAT, "preset");
    }
    {   // a mute does not click
        Rig r;
        const double w = 2 * kPi * 60.0 / 48000;
        r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = x[0][1] = 4.f * std::sin(w * n); };
        r.in[0] = true; r.unity(0); r.run(9600);
        float worst = 0.f, last = r.out[0];
        for (int k = 0; k < 20; k++) { r.c.mute[0] = !r.c.mute[0]; for (int j = 0; j < 1300; j++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; } }
        CHECK(worst < 0.06f, "step %g", worst);
    }
    {   // two desks at once do not share anything
        Rig a, b;
        a.source = b.source = [&](int64_t, float (*x)[2]) { x[0][0] = x[0][1] = 1.f; };
        a.in[0] = b.in[0] = true; a.unity(0); b.unity(0);
        for (int k = 0; k < 9600; k++) { a.frame(); b.frame(); }
        CHECK(std::fabs(a.out[0] - 1.f) < 0.003f && std::fabs(b.out[0] - 1.f) < 0.003f, "%g %g", a.out[0], b.out[0]);
    }
}

// level of a sine through channel i, dB, after it settles
static double gainAt(float hz, int i, const std::function<void(Rig&)>& set) {
    Rig r;
    r.in[i] = true; r.unity(i);
    const double w = 2 * kPi * hz / 48000;
    r.source = [&](int64_t n, float (*x)[2]) { x[i][0] = x[i][1] = 0.5f * std::sin(w * n); };
    set(r);
    r.run(14400);
    double e = 0.0; for (int k = 0; k < 9600; k++) { r.frame(); e += r.out[0] * r.out[0]; }
    return 10.0 * std::log10(e / 9600 / 0.125 + 1e-12) + (i >= kStereo ? 3.0103 : 0.0);
}
static void testEq() {
    for (int i : {0, 5}) {
        auto g = [&](float hz, float low, float mid, float high) {
            return gainAt(hz, i, [&](Rig& r) { r.c.val.v[G_LOW][i] = low; r.c.val.v[G_MID][i] = mid; r.c.val.v[G_HIGH][i] = high; });
        };
        CHECK(std::fabs(g(30, 1, .5f, .5f) - 9) < 0.6, "low boost");
        CHECK(std::fabs(g(200, 1, .5f, .5f) - 4.5) < 0.4, "low corner");
        CHECK(std::fabs(g(5000, 1, .5f, .5f)) < 0.3, "low leaves the top");
        CHECK(g(40, 0, .5f, .5f) < -20, "low cut %g", g(40, 0, .5f, .5f));
        CHECK(std::fabs(g(1000, .5f, 1, .5f) - 9) < 0.2 && std::fabs(g(1000, .5f, 0, .5f) + 24) < 0.3, "mid");
        CHECK(std::fabs(g(30, .5f, 0, .5f)) < 0.5, "mid leaves the bottom %g", g(30, .5f, 0, .5f));
        CHECK(std::fabs(g(16000, .5f, .5f, 1) - 9) < 0.6 && g(16000, .5f, .5f, 0) < -20, "high %g %g", g(16000, .5f, .5f, 1), g(16000, .5f, .5f, 0));
        CHECK(std::fabs(g(100, .5f, .5f, 0)) < 0.3, "high leaves the bottom");
    }
    {   // back to 0 dB: nothing computed, exact signal
        Rig r;
        r.in[0] = true; r.unity(0);
        r.source = [](int64_t n, float (*x)[2]) { x[0][0] = code(n); x[0][1] = 0.f; };
        r.c.val.v[G_LOW][0] = 0.2f; r.c.val.v[G_HIGH][0] = 0.9f; r.run(9600);
        CHECK(r.d.ch[0].eq.band[0].on && !r.d.ch[0].eq.band[1].on, "bands");
        r.c.val.v[G_LOW][0] = r.c.val.v[G_HIGH][0] = 0.5f; r.run(96000);        // the limiter also comes back
        CHECK(!r.d.ch[0].eq.band[0].on && !r.d.ch[0].eq.band[2].on, "still computed");
        CHECK(std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY)) < 1e-3f, "%g for %g", r.out[0], code(r.n - 1 - Limiter::DELAY));
    }
    {   // the EQ also acts on the sends, and jumps of the knobs do not click
        Rig r;
        r.in[0] = true; r.unity(0); r.c.val.v[G_AUX1][0] = 1.f;
        const double w = 2 * kPi * 100.0 / 48000;
        r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = x[0][1] = std::sin(w * n); };
        r.run(9600);
        float worst = 0.f, last = r.out[0];
        for (int k = 0; k < 40; k++) { for (int b = 0; b < 3; b++) r.c.val.v[G_HIGH + b][0] = (k + b) & 1 ? 1.f : 0.f; for (int j = 0; j < 1111; j++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; } }
        CHECK(worst < 0.11f, "step %g", worst);
        r.c.val.v[G_LOW][0] = 0.f; r.c.val.v[G_MID][0] = r.c.val.v[G_HIGH][0] = 0.5f; r.run(9600);
        float top = 0.f; for (int k = 0; k < 960; k++) { r.frame(); top = std::max(top, std::fabs(r.out[2])); }
        CHECK(top < 0.4f, "send not filtered: %g", top);
    }
}

static void testFilter() {
    // measured response = the curve of the screen, for the three types
    for (int type = 0; type < kFilterTypes; type++) for (float res : {0.f, 0.7f}) for (int i : {1, 6}) {
        const float knob = 0.6f, fc = std::exp2(cutOctaves(knob));
        for (float ratio : {0.25f, 1.f, 4.f}) {
            const double g = gainAt(fc * ratio, i, [&](Rig& r) { r.c.val.v[G_CUT][i] = knob; r.c.val.v[G_RES][i] = res; r.c.val.v[G_TYPE][i] = type / 2.f; });
            const double want = 20.0 * std::log10(filterResponse(type, res, ratio));
            CHECK(std::fabs(g - want) < (want < -40 ? 2.5 : 0.7), "type %d res %g x%g: %g dB for %g", type, res, ratio, g, want);
        }
    }
    for (int type = 0; type < kFilterTypes; type++) {     // open: not computed, exact signal; closing and opening again too
        Rig r;
        r.in[0] = true; r.unity(0); r.c.val.v[G_TYPE][0] = type / 2.f; r.c.val.v[G_CUT][0] = type == FT_HP12 ? 0.f : 1.f;
        r.source = [](int64_t n, float (*x)[2]) { x[0][0] = code(n); };
        r.run(9600); CHECK(!r.d.ch[0].filter.on, "type %d", type);
        r.c.val.v[G_CUT][0] = 0.5f; r.run(9600); CHECK(r.d.ch[0].filter.on, "type %d", type);
        r.c.val.v[G_CUT][0] = type == FT_HP12 ? 0.f : 1.f; r.run(19200);
        CHECK(!r.d.ch[0].filter.on && std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY)) < 1e-3f, "type %d: still on", type);
    }
    {   // default: after the loop, which stays raw; menu: before, recorded
        for (int pre = 0; pre < 2; pre++) {
            Rig r;
            r.in[4] = true; r.unity(4); r.loopOnly(4); r.c.filterPre = pre; r.c.val.v[G_CUT][4] = 0.3f;
            const double w = 2 * kPi * 3000.0 / 48000;
            r.source = [&](int64_t n, float (*x)[2]) { x[4][0] = 4.f * std::sin(w * n); };
            r.run(9600); r.press(4); r.run(9600); r.press(4); r.run(9600);
            const Looper& l = r.d.ch[4].loop;
            int top = 0; for (int k = 2000; k < 9000; k++) top = std::max(top, std::abs((int)l.buf[0][k]));
            CHECK(pre ? top < 300 : top > 12000, "pre %d: %d recorded", pre, top);
            CHECK(std::fabs(r.out[0]) < 0.05f, "pre %d: %g heard", pre, r.out[0]);
            r.c.save(0); r.c.filterPre = !pre; r.c.recall(0); CHECK(r.c.filterPre == (pre != 0), "preset");
        }
    }
    {   // jumps of every knob, fastest LFO on CUT, full resonance: finite, bounded, comes back to silence
        Rig r;
        r.in[0] = r.in[5] = true; r.unity(0); r.unity(5);
        bool play = true;
        r.source = [&](int64_t n, float (*x)[2]) { for (int i : {0, 5}) x[i][0] = x[i][1] = play ? code(n + i) : 0.f; };
        r.c.val.v[G_LFO1][0] = 1.f; r.c.val.v[G_LFO1][1] = 2.f / 3.f; r.c.val.v[G_LFO2][0] = (1 + 8 * kCh) / (float)(kDests - 1); r.c.val.v[G_LFO2][1] = 1.f;
        unsigned s = 5; auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) % 1001 / 1000.f; };
        float peak = 0.f, moved = 0.f;
        for (int k = 0; k < 600; k++) {
            for (int i : {0, 5}) { r.c.val.v[G_CUT][i] = rnd(); r.c.val.v[G_RES][i] = k & 1 ? 1.f : rnd(); r.c.val.v[G_TYPE][i] = rnd(); }
            for (int j = 0; j < 480; j++) { r.frame(); CHECK(r.out[0] == r.out[0], "NaN"); for (int i : {0, 5}) peak = std::max(peak, r.d.ch[i].peak); }
            moved = std::max(moved, std::fabs(r.c.liveValue(G_CUT, 0) - r.c.val.v[G_CUT][0]));
        }
        CHECK(peak < 60.f, "peak %g", peak);
        CHECK(moved > 0.2f, "LFO on CUT");
        play = false; r.run(48000 * 2);
        CHECK(std::fabs(r.out[0]) < 1e-3f, "rings: %g", r.out[0]);
    }
}

// the effects are those of HoldFX (tests/HoldFX_test.cpp): here, only what connects them to the desk
static void testFx() {
    auto start = [](Rig& r) {
        r.in[0] = true; r.unity(0); r.c.val.v[G_AUX1][0] = std::sqrt(1.f / 1.4125f); r.c.val.v[G_MST3][MC_AUX1] = std::sqrt(1.f / 1.4125f);
        r.source = [](int64_t n, float (*x)[2]) { x[0][0] = code(n) * 0.5f; x[0][1] = code(n + 77777) * 0.5f; };
        r.run(48000 * 3 / 2);
        r.c.mode = MD_FX;
    };
    for (int i = 0; i < 8; i++) {       // held: changes the main output, never the sends; released: gone
        Rig r; start(r);
        double diff = 0.0; float aux = 0.f;
        r.c.topIn(i, true);
        for (int k = 0; k < 24000; k++) { r.frame(); diff += std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY) * 0.5f); aux = std::max(aux, std::fabs(r.out[2] - code(r.n - 1 - Limiter::DELAY) * 0.5f)); }
        CHECK(diff / 24000 > 0.02, "%s does nothing: %g", fxName(i), diff / 24000);
        CHECK(aux < 2e-3f, "%s in the sends: %g", fxName(i), aux);
        r.c.topIn(i, false);
        r.run(i == holdfx::DELAY ? 48000 * 12 : 4800); diff = 0.0;
        for (int k = 0; k < 2400; k++) { r.frame(); diff = std::max(diff, (double)std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY) * 0.5f)); }
        CHECK(diff < 5e-3, "%s still there: %g", fxName(i), diff);
        CHECK(!r.c.fxTail[i] && !r.c.fxPending[i], "%s state", fxName(i));
    }
    {   // MIX at 0: effects not heard; FREEZE holds the sound of a channel that stops
        Rig r; start(r);
        r.c.val.v[G_FXG][FG_MIX] = 0.f; r.run(9600); r.c.topIn(3, true); r.run(4800);
        CHECK(std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY) * 0.5f) < 5e-3f, "MIX 0");
        r.c.topIn(3, false); r.c.val.v[G_FXG][FG_MIX] = 1.f; r.run(9600);
        r.c.arrowIn(xl::AR_RIGHT, true); r.run(4800);
        r.source = [](int64_t, float (*)[2]) {};
        r.run(96000);
        double e = 0.0, a = 0.0; for (int k = 0; k < 4800; k++) { r.frame(); e += std::fabs(r.out[0]); a += std::fabs(r.out[2]); }
        CHECK(e / 4800 > 0.2 && a == 0.0, "freeze %g, send %g", e / 4800, a);
        r.c.arrowIn(xl::AR_RIGHT, false); r.run(9600);
        CHECK(std::fabs(r.out[0]) < 1e-3f, "freeze released %g", r.out[0]);
    }
    for (int i = 0; i <= 8; i++) {      // a channel out of the effects: untouched by each of them and by FREEZE; the other one goes through
        Rig r; start(r);
        r.c.fxTrack[0] = false; r.run(48000 * 5 / 2);     // FREEZE plays the last two seconds
        auto press = [&](bool on) { if (i < 8) r.c.topIn(i, on); else r.c.arrowIn(xl::AR_RIGHT, on); };
        press(true); double worst = 0.0;
        for (int k = 0; k < 24000; k++) { r.frame(); worst = std::max(worst, (double)std::fabs(r.out[0] - code(r.n - 1 - Limiter::DELAY) * 0.5f)); }
        CHECK(worst < 2e-3, "effect %d on a channel out of the effects: %g", i, worst);
    }
    {   // FREEZE holds channel 1 while channel 2, out of the effects, plays on; the switch does not click
        Rig r; r.in[0] = r.in[1] = true; r.unity(0); r.unity(1); r.c.mode = MD_FX;
        r.source = [](int64_t n, float (*x)[2]) { x[0][0] = x[0][1] = 2.f * std::sin(n * 0.02f); x[1][0] = x[1][1] = 1.f; };
        r.c.fxTrack[1] = false; r.run(48000 * 3 / 2);
        r.c.arrowIn(xl::AR_RIGHT, true); r.run(9600);
        r.source = [](int64_t, float (*x)[2]) { x[1][0] = x[1][1] = 1.f; }; r.run(96000);
        double mean = 0.0, e = 0.0; for (int k = 0; k < 9600; k++) { r.frame(); mean += r.out[0] / 9600; e += std::fabs(r.out[0] - 1.f) / 9600; }
        CHECK(std::fabs(mean - 1.0) < 0.05 && e > 0.1, "freeze beside a direct channel: mean %g, pad %g", mean, e);
        Rig q; q.in[0] = true; q.unity(0); q.source = [](int64_t, float (*x)[2]) { x[0][0] = x[0][1] = 1.f; }; q.run(9600);
        float dev = 0.f; q.c.fxTrack[0] = false;
        for (int k = 0; k < 9600; k++) { q.frame(); if (k == 4800) q.c.fxTrack[0] = true; dev = std::max(dev, std::fabs(q.out[0] - 1.f)); }
        CHECK(dev < 1e-3f, "in or out with no effect: %g", dev);
    }
    {   // QUANT: starts on the sixteenth of the shared clock; same position in both
        Rig r; start(r);
        r.clockPeriod = 5000.f; r.nextPulse = (double)r.n; r.run(5000 * 20);
        CHECK(std::fabs(r.d.fx.ctl.clock.pos - r.d.clock.pos) < 1e-9 && r.d.fx.ctl.clock.p16 == r.d.clock.p16, "clocks");
        r.c.quant = true;
        r.run(1000); r.c.topIn(holdfx::GATE, true); r.run(64);
        CHECK(r.c.fxPending[holdfx::GATE] && !r.d.fx.ctl.st[holdfx::GATE].on, "should wait");
        const double from = r.d.clock.pos; int waited = 0;
        while (!r.d.fx.ctl.st[holdfx::GATE].on && waited < 9000) { r.frame(); waited++; }
        CHECK(std::floor(r.d.clock.pos + 1e-6) == std::fmod(std::floor(from) + 1.0, 64.0) && r.d.clock.pos - std::floor(r.d.clock.pos + 1e-6) < 0.01, "started at %g, pressed at %g", r.d.clock.pos, from);
        r.run(64); CHECK(!r.c.fxPending[holdfx::GATE], "still waiting");
    }
    {   // LATCH through the desk, then a loud mix: turning MASTER down gives a clean signal back
        Rig r; start(r);
        r.c.setLatch(true); r.c.topIn(4, true); r.run(320); r.c.topIn(4, false); r.run(9600);
        CHECK(r.d.fx.ctl.st[4].on, "latched"); r.c.topIn(4, true); r.c.topIn(4, false); r.run(9600);
        CHECK(!r.d.fx.ctl.st[4].on, "latch off");
        r.source = [](int64_t, float (*x)[2]) { x[0][0] = x[0][1] = 8.f; };
        r.c.val.v[G_VOL][0] = 1.f; r.c.val.v[G_MST3][MC_MAIN] = 0.5f * std::sqrt(1.f / 1.4125f); r.run(96000);
        CHECK(std::fabs(r.out[0] - 4.f) < 0.02f, "16 V at -12 dB: %g", r.out[0]);
        r.c.val.v[G_MST3][MC_MAIN] = 1.f; r.run(9600);
        CHECK(r.out[0] > 6.99f && r.out[0] <= 7.001f, "limiter %g", r.out[0]);
    }
    // every wave on the volume of a held sound: no click, stays under the maximum; a slow LFO keeps its time
    for (int wave = 0; wave < kWaves; wave++) {
        Rig r; r.in[0] = true; r.unity(0);
        r.source = [](int64_t, float (*x)[2]) { x[0][0] = x[0][1] = 1.f; };
        r.c.val.v[G_LFO1][0] = 0.95f; r.c.val.v[G_LFO1][1] = wave / 3.f; r.c.val.v[G_LFO2][0] = 1.f / (kDests - 1); r.c.val.v[G_LFO2][1] = 1.f;
        r.run(9600);
        float worst = 0.f, last = r.out[0], lo = 9.f, hi = 0.f;
        for (int k = 0; k < 48000 * 6; k++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; lo = std::min(lo, last); hi = std::max(hi, last); }
        CHECK(worst < 0.006f, "wave %d: step %g", wave, worst);
        CHECK(lo < 0.35f && hi > 1.5f && hi < 2.001f, "wave %d: %g to %g", wave, lo, hi);
    }
    {
        Rig r;                              // 16 bars at 120 BPM = 32 s
        r.c.val.v[G_LFO1][0] = 0.f; r.run(48000 * 24);
        CHECK(std::fabs(r.c.lfo[0].phase - 0.75) < 1e-3, "slow LFO: %g", r.c.lfo[0].phase);
    }
    {   // an LFO on an EQ band is heard
        Rig r; start(r);
        const double w = 2 * kPi * 60.0 / 48000;
        r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = x[0][1] = std::sin(w * n); };
        r.c.val.v[G_LFO1][0] = 0.9f; r.c.val.v[G_LFO2][0] = 17.f / (kDests - 1); r.c.val.v[G_LFO2][1] = 1.f;
        float lo = 9.f, hi = 0.f;
        for (int k = 0; k < 60; k++) { float p = 0.f; for (int j = 0; j < 800; j++) { r.frame(); p = std::max(p, std::fabs(r.out[0])); } lo = std::min(lo, p); hi = std::max(hi, p); }
        CHECK(hi > 1.8f && lo < 0.5f, "LFO > CH1 LOW: %g to %g", lo, hi);
    }
}

static void testMaster() {
    const float zero = std::sqrt(1.f / 1.4125f);
    auto hz = [](float f, float lo, float range) { return std::log2(f / lo) / range; };                     // knob for a frequency
    {   // MAIN: low cut 24 dB per octave, high cut 12, tilt; all open: nothing
        auto g = [&](float f, int group, int col, float v) { return gainAt(f, 0, [&](Rig& r) { r.c.val.v[group][col] = v; }); };
        const float at100 = hz(100, 20, 5.643856f), at2k = hz(2000, 500, 5.321928f);
        CHECK(std::fabs(g(100, G_MST1, MC_MAIN, at100) + 3) < 0.3 && std::fabs(g(50, G_MST1, MC_MAIN, at100) + 24.1) < 1 && std::fabs(g(1000, G_MST1, MC_MAIN, at100)) < 0.05, "low cut %g %g", g(100, G_MST1, MC_MAIN, at100), g(50, G_MST1, MC_MAIN, at100));
        CHECK(std::fabs(g(2000, G_MST2, MC_MAIN, at2k) + 3) < 0.3 && g(8000, G_MST2, MC_MAIN, at2k) < -22 && std::fabs(g(100, G_MST2, MC_MAIN, at2k)) < 0.05, "high cut %g", g(2000, G_MST2, MC_MAIN, at2k));
        CHECK(std::fabs(g(40, G_MST3, MC_TILT, 1) + 6) < 0.2 && std::fabs(g(12000, G_MST3, MC_TILT, 1) - 6) < 0.4 && std::fabs(g(40, G_MST3, MC_TILT, 0) - 6) < 0.2, "tilt %g %g", g(40, G_MST3, MC_TILT, 1), g(12000, G_MST3, MC_TILT, 1));
        CHECK(std::fabs(g(40, G_MST1, MC_AUX1, 1.f)) < 0.01, "low cut of AUX1 heard in MAIN");
    }
    {   // sends: each its own filters, 12 dB per octave
        Rig r; r.in[0] = true; r.unity(0);
        for (int a = 0; a < 3; a++) r.c.val.v[G_AUX1 + a][0] = r.c.val.v[G_MST3][MC_AUX1 + a] = zero;
        r.c.val.v[G_MST1][MC_AUX2] = hz(200, 20, 5.643856f);
        const double w = 2 * kPi * 50 / 48000; r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = x[0][1] = std::sin(w * n); };
        r.run(14400); double e[4] = {}; for (int k = 0; k < 9600; k++) { r.frame(); for (int o = 0; o < 4; o++) e[o] += r.out[2 * o] * r.out[2 * o] / 4800; }
        CHECK(std::fabs(e[0] - 1) < 0.01 && std::fabs(e[1] - 1) < 0.01 && std::fabs(e[3] - 1) < 0.01 && std::fabs(10 * std::log10(e[2]) + 24.1) < 1, "sends %g %g %g %g", e[0], e[1], e[2], e[3]);
    }
    for (float f : {30.f, 3000.f}) {      // BASS MONO: a bass on the left goes to both sides, the rest stays
        Rig r; r.in[0] = true; r.unity(0); r.c.val.v[G_MST2][MC_MONO] = 1.f;
        const double w = 2 * kPi * f / 48000; r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = std::sin(w * n); x[0][1] = 0.f; };
        r.run(14400); double l = 0, q = 0; for (int k = 0; k < 9600; k++) { r.frame(); l += r.out[0] * r.out[0] / 4800; q += r.out[1] * r.out[1] / 4800; }
        if (f < 100) CHECK(std::fabs(l - 0.25) < 0.03 && std::fabs(q - 0.25) < 0.03, "bass %g %g", l, q);
        else CHECK(std::fabs(l - 1) < 0.02 && q < 0.01, "rest %g %g", l, q);
    }
    for (int o = 0; o < 8; o += 2) {      // limiter: never above the ceiling, clean, both sides alike, then back
        Rig r; r.in[0] = true; r.unity(0); r.c.val.v[G_VOL][0] = std::sqrt(0.5f);
        for (int a = 0; a < 3; a++) r.c.val.v[G_AUX1 + a][0] = r.c.val.v[G_MST3][MC_AUX1 + a] = zero;
        r.c.val.v[G_MST1][MC_LIMIT] = 0.25f;                       // 2.5 V
        const double w = 2 * kPi * 60 / 48000; float amp = 1.f;
        r.source = [&](int64_t n, float (*x)[2]) { x[0][0] = amp * (float)std::sin(w * n); x[0][1] = 0.5f * x[0][0]; };
        r.run(9600); CHECK(r.c.limited[o ? o / 2 - 1 : 3] == 0.f, "works too early");
        amp = 10.f; float top = 0.f; r.n += 200;                   // sudden, in the middle of a wave
        for (int k = 0; k < 24000; k++) { r.frame(); top = std::max(top, std::fabs(r.out[o])); }
        CHECK(top <= 2.501f && top > 2.4f && r.c.limited[o ? o / 2 - 1 : 3] > 0.7f, "out %d: top %g", o, top);
        double s = 0, c = 0, e = 0, bal = 0; for (int k = 0; k < 8000; k++) { r.frame(); s += r.out[o] * std::sin(w * r.n) / 4000; c += r.out[o] * std::cos(w * r.n) / 4000; e += r.out[o] * r.out[o] / 4000; bal = std::max(bal, (double)std::fabs(r.out[o + 1] - 0.5f * r.out[o])); }
        CHECK(std::sqrt(std::max(0.0, e - s * s - c * c) / e) < 0.02 && bal < 1e-3, "out %d: distortion %g, sides %g", o, std::sqrt(std::max(0.0, e - s * s - c * c) / e), bal);
        amp = 1.f; r.run(96000); CHECK(r.c.limited[o ? o / 2 - 1 : 3] < 1e-3f, "does not come back");
    }
    {   // random peaks: the ceiling holds on every frame
        Rig r; r.in[0] = true; r.unity(0); r.c.val.v[G_MST1][MC_LIMIT] = 0.f; float top = 0.f;
        r.source = [](int64_t n, float (*x)[2]) { x[0][0] = code(n) * (n / 1777 % 5 == 0 ? 3.f : 0.1f); x[0][1] = code(n + 9) * (n % 4001 == 0 ? 4.f : 0.1f); };
        r.run(960); for (int k = 0; k < 96000; k++) { r.frame(); top = std::max(top, std::max(std::fabs(r.out[0]), std::fabs(r.out[1]))); }
        CHECK(top <= 1.0005f, "top %g", top);
    }
    {   // DUCK: channel 1 lowers channel 2, on MAIN and in the sends, not itself; fader down: still; muted: no more; off: nothing
        Rig r; r.in[0] = r.in[1] = true; r.unity(0); r.unity(1); r.c.val.v[G_VOL][0] = 0.f;
        r.c.val.v[G_AUX1][1] = r.c.val.v[G_MST3][MC_AUX1] = r.c.val.v[G_AUX2][0] = r.c.val.v[G_MST3][MC_AUX2] = zero;
        float kick = 0.f; r.source = [&](int64_t, float (*x)[2]) { x[0][0] = x[0][1] = kick; x[1][0] = x[1][1] = 1.f; };
        auto run = [&](float s) { r.run((int64_t)(s * 48000)); };
        kick = 5.f; run(0.3f); CHECK(std::fabs(r.out[0] - 1.f) < 0.004f, "off: %g", r.out[0]);
        r.c.val.v[G_MST1][MC_DUCK] = 1.f; r.c.val.v[G_MST1][MC_SOURCE] = 0.f; r.c.val.v[G_MST2][MC_DEPTH] = 0.8f; r.c.val.v[G_MST3][MC_RELEASE] = std::log(0.2f / 0.03f) / std::log(2.f / 0.03f);
        run(0.02f); CHECK(std::fabs(r.out[0] - 0.2f) < 0.01f && std::fabs(r.out[2] - 0.2f) < 0.01f && std::fabs(r.out[4] - 5.f) < 0.05f, "down %g %g, source %g", r.out[0], r.out[2], r.out[4]);
        float worst = 0.f, last = r.out[0]; kick = 0.f;
        for (int k = 0; k < 4800; k++) { r.frame(); worst = std::max(worst, std::fabs(r.out[0] - last)); last = r.out[0]; }
        CHECK(last > 0.6f && last < 0.9f && worst < 0.01f, "coming back %g, step %g", last, worst);
        run(0.2f); CHECK(r.out[0] > 0.95f, "back %g", r.out[0]);
        run(0.5f); r.c.mute[0] = true; kick = 5.f; run(0.1f); CHECK(std::fabs(r.out[0] - 1.f) < 0.004f, "muted source %g", r.out[0]);
        r.c.mute[0] = false; run(0.1f); CHECK(r.out[0] < 0.3f, "again %g", r.out[0]);
        r.c.val.v[G_MST1][MC_DUCK] = 0.f; run(1.f); CHECK(std::fabs(r.out[0] - 1.f) < 0.004f && !r.d.ch[1].ducked && r.d.ducker.env == 0.f, "switched off %g", r.out[0]);
    }
}

static void testCpu() {
    auto time = [](const char* name, bool loops, float speed, bool dub, bool lfo, bool eq = false, bool fx = false, bool filt = false, bool mast = false) {
        Rig r;
        for (int i = 0; i < kCh; i++) { r.in[i] = true; for (int a = 0; a < 3; a++) r.c.val.v[G_AUX1 + a][i] = 0.6f; }
        r.source = [](int64_t n, float (*x)[2]) { for (int i = 0; i < kCh; i++) x[i][0] = x[i][1] = ((n * (i + 3)) & 255) * 0.01f - 1.28f; };
        if (loops) { for (int i = 0; i < kCh; i++) r.press(i); r.run(96000); for (int i = 0; i < kCh; i++) r.press(i); r.run(9600); }
        for (int i = 0; i < kCh; i++) r.c.val.v[G_SPEED][i] = speed;
        if (dub) for (int i = 0; i < kCh; i++) r.press(i);
        if (lfo) for (int l = 0; l < 4; l++) { r.c.val.v[G_LFO2][2 * l] = (l + 3) / (kDests - 1.f); r.c.val.v[G_LFO2][2 * l + 1] = 0.9f; }
        if (mast) {   // every filter of the MAST page, DUCK, limiters at work
            for (int k = MC_AUX1; k <= MC_MAIN; k++) { r.c.val.v[G_MST1][k] = 0.3f; r.c.val.v[G_MST2][k] = 0.7f; }
            r.c.val.v[G_MST1][MC_LIMIT] = 0.3f; r.c.val.v[G_MST1][MC_DUCK] = 1.f; r.c.val.v[G_MST2][MC_MONO] = 0.6f; r.c.val.v[G_MST3][MC_TILT] = 0.7f;
        }
        if (filt) for (int i = 0; i < kCh; i++) { r.c.val.v[G_CUT][i] = 0.6f; r.c.val.v[G_RES][i] = 0.5f; }
        if (eq) for (int i = 0; i < kCh; i++) for (int b = 0; b < 3; b++) r.c.val.v[G_HIGH + b][i] = 0.3f;
        if (fx) { r.run(48000); for (int i = 0; i < kCh; i++) r.c.topIn(i, true); r.c.arrowIn(xl::AR_RIGHT, true); }
        r.run(9600);
        const auto t0 = std::chrono::steady_clock::now();
        r.run(48000 * 10);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  %-44s %.3f %% of real time\n", name, s * 10.0);
    };
    {   // the test bench itself, and the control tick
        Rig r; const auto t0 = std::chrono::steady_clock::now(); r.run(48000 * 10);
        std::printf("  %-44s %.3f %% of real time\n", "nothing patched (bench and control tick)", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 10.0);
    }
    time("console, 3 sends per channel", false, 0.75f, false, false);
    time("+ 8 loops at 1x", true, Values().v[G_SPEED][0], false, false);
    time("+ 8 loops, other speed", true, 0.9f, false, false);
    time("+ 8 loops, other speed, overdub, 4 LFOs", true, 0.9f, true, true);
    time("8 loops at 1x, 24 EQ bands", true, 0.75f, false, false, true);
    time("8 loops at 1x, 8 filters LP24", true, 0.75f, false, false, false, false, true);
    time("8 loops at 1x, 8 effects and FREEZE", true, 0.75f, false, false, false, true);
    time("8 loops at 1x, whole MAST page", true, 0.75f, false, false, false, false, false, true);
    time("everything but the MAST page", true, 0.9f, true, true, true, true, true);
    time("everything", true, 0.9f, true, true, true, true, true, true);
}

int main(int argc, char** argv) {
    auto want = [&](const char* g) { if (argc < 2) return std::string(g) != "cpu"; for (int i = 1; i < argc; i++) if (std::string(argv[i]) == g) return true; return false; };
    if (want("loop")) testLoop();
    if (want("grid")) testGrid();
    if (want("sync")) testSync();
    if (want("mix")) testMix();
    if (want("eq")) testEq();
    if (want("filt")) testFilter();
    if (want("fx")) testFx();
    if (want("mast")) testMaster();
    if (want("cpu")) testCpu();
    std::printf("%d checks, %d failures\n", checks, fails);
    return fails ? 1 : 0;
}
