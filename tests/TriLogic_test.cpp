// TriLogic DSP tests (no Rack):
//   g++ -std=c++11 -O2 -I src tests/TriLogic_test.cpp -o trilogic_test && ./trilogic_test [-v]
// -v prints the knob -> Hz table and an ASCII plot of the 7 waveforms.
#include "TriLogicDsp.hpp"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace trilogic;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

static void testCurve() {
    CHECK(near(knobToHz(0.f), 0.01f, 1e-5f), "f(0) = %g", knobToHz(0.f));
    CHECK(near(knobToHz(0.5f), 1.f, 1e-3f), "f(0.5) = %g", knobToHz(0.5f));
    CHECK(near(knobToHz(0.75f), 20.f, 0.02f), "f(0.75) = %g", knobToHz(0.75f));
    CHECK(near(knobToHz(1.f), 2000.f, 1.f), "f(1) = %g", knobToHz(1.f));
    float prev = 0.f;
    for (int i = 0; i <= 1000; i++) {
        float f = knobToHz(i / 1000.f);
        CHECK(f > prev, "not monotonic at %d", i);
        prev = f;
    }
    const float hz[] = {0.02f, 0.1f, 1.f, 7.f, 100.f, 1500.f};
    for (float h : hz)
        CHECK(near(knobToHz(hzToKnob(h)) / h, 1.f, 1e-4f), "inverse at %g Hz", h);
    for (float o = -20.f; o <= 20.f; o += 0.37f)
        CHECK(near(fastExp2(o) / std::exp2(o), 1.f, 1e-5f), "fastExp2(%g)", o);
}

static void testSine() {
    float err = 0.f;
    for (int i = 0; i < 10000; i++) {
        float p = i / 10000.f;
        err = std::fmax(err, std::fabs(negCos2pi(p) + (float)std::cos(6.283185307179586 * p)));
    }
    CHECK(err < 1e-5f, "sine error %g", err);
}

// value of the morph at phase p (LFO-rate increment)
static float at(float shape, float p, float inc = 1e-6f) {
    Lfo l; l.inc = inc; l.phase = p; l.rPrev = -0.6f; l.rCur = 0.8f;
    return l.morph(shape);
}

static void testNodes() {
    for (int i = 0; i < 1000; i++) {
        float p = (i + 0.5f) / 1000.f;
        CHECK(near(at(0.f, p), negCos2pi(p), 1e-6f), "sine node p=%g", p);
        CHECK(near(at(1.f / 6, p), skewTri(p, 0.5f), 1e-5f), "triangle node p=%g", p);
        CHECK(near(at(2.f / 6, p), 2.f * p - 1.f, 1e-3f), "ramp up node p=%g", p);
        CHECK(near(at(3.f / 6, p), 1.f - 2.f * p, 1e-3f), "ramp down node p=%g", p);
        if (std::fabs(p - 0.5f) > 0.002f && p > 0.002f)
            CHECK(near(at(4.f / 6, p), p < 0.5f ? 1.f : -1.f, 1e-3f), "square node p=%g", p);
        if (p > 0.002f)
            CHECK(near(at(5.f / 6, p), 0.8f, 1e-4f), "stepped random node p=%g", p);
    }
    CHECK(near(at(1.f, 0.f), -0.6f, 1e-6f) && near(at(1.f, 0.5f), 0.1f, 1e-5f) && near(at(1.f, 0.9999f), 0.8f, 1e-4f),
          "smooth random glides over the whole cycle");
}

// the morph must be continuous in SHAPE (no click when turning the knob)
static void testShapeContinuity() {
    float worst = 0.f;
    for (int k = 1; k < 6; k++)
        for (int i = 0; i < 997; i++) {
            float p = (i + 0.3f) / 997.f;
            worst = std::fmax(worst, std::fabs(at(k / 6.f - 1e-6f, p) - at(k / 6.f + 1e-6f, p)));
        }
    CHECK(worst < 0.02f, "shape discontinuity %g at a segment boundary", worst);
}

// at audio rate every edge spans >= 2 samples: max step per sample <= ~1 (2 for a full swing)
static void testAudioRate() {
    const float sr = 48000.f;
    const float freqs[] = {200.f, 2000.f, 4000.f};
    for (float f : freqs)
        for (int s = 0; s <= 60; s++) {
            Lfo l; l.seed(123u + s); l.setFreq(f, 1.f / sr);
            float shape = s / 60.f, prev = l.morph(shape), maxStep = 0.f, peak = 0.f;
            for (int n = 0; n < 4800; n++) {
                l.step();
                float v = l.morph(shape);
                maxStep = std::fmax(maxStep, std::fabs(v - prev));
                peak = std::fmax(peak, std::fabs(v));
                prev = v;
            }
            CHECK(peak <= 1.0001f, "peak %g at shape %g", peak, shape);
            CHECK(maxStep <= 1.05f, "step %g at %g Hz shape %g", maxStep, f, shape);
            CHECK(std::fabs(l.square()) <= 1.f, "square range");
        }
}

static void verbose() {
    std::printf("knob -> Hz\n");
    for (int i = 0; i <= 20; i++)
        std::printf("  %4.2f  %10.4f Hz\n", i / 20.f, knobToHz(i / 20.f));
    const char* names[7] = {"SINE", "TRIANGLE", "RAMP UP", "RAMP DOWN", "SQUARE", "STEP RANDOM", "SMOOTH RANDOM"};
    for (int s = 0; s < 13; s++) {
        float shape = s / 12.f;
        std::printf("\nshape %.3f %s\n", shape, (s % 2 == 0) ? names[s / 2] : "(mid)");
        char rows[9][65];
        for (auto& r : rows) { std::memset(r, ' ', 64); r[64] = 0; }
        for (int x = 0; x < 64; x++) {
            int y = (int)std::lround((1.f - at(shape, (x + 0.5f) / 64.f)) * 4.f);
            rows[y < 0 ? 0 : (y > 8 ? 8 : y)][x] = '*';
        }
        for (auto& r : rows) std::printf("  |%s|\n", r);
    }
}

int main(int argc, char** argv) {
    testCurve();
    testSine();
    testNodes();
    testShapeContinuity();
    testAudioRate();
    if (argc > 1 && !std::strcmp(argv[1], "-v")) verbose();
    if (fails) { std::printf("%d failure(s)\n", fails); return 1; }
    std::printf("all TriLogic tests passed\n");
    return 0;
}
