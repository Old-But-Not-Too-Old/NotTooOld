// PAN DSP tests (no Rack):
//   g++ -std=c++11 -O2 -I src tests/Pan_test.cpp -o pan_test && ./pan_test [-v]
// -v prints the pan law table (gains L / R and total power).
#include "PanDsp.hpp"
#include <cstdio>
#include <cstring>
#include <cmath>

using namespace pan_dsp;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

static void testSinQuarter() {
    for (int i = 0; i <= 1000; i++) {
        const float x = i / 1000.f;
        const float ref = (float)std::sin(1.5707963267948966 * x);
        CHECK(near(sinQuarter(x), ref, 2e-4f), "sinQuarter(%g) = %g, ref %g", x, sinQuarter(x), ref);
    }
    CHECK(sinQuarter(0.f) == 0.f, "sinQuarter(0) = %g", sinQuarter(0.f));
}

static void testPanLaw(bool verbose) {
    Channel c;
    for (int i = 0; i <= 20; i++) {
        const float p = i / 20.f;
        c.setPan(p);
        const float pw = c.gL * c.gL + c.gR * c.gR;
        CHECK(near(pw, 1.f, 5e-4f), "power at pan %g = %g", p, pw);
        if (verbose)
            std::printf("pan %4.2f  gL %6.4f  gR %6.4f  power %6.4f (%+.3f dB)\n",
                        p, c.gL, c.gR, pw, 10.0 * std::log10(pw));
    }
    c.setPan(0.f);
    CHECK(near(c.gL, 1.f, 2e-4f) && c.gR == 0.f, "hard left: %g %g", c.gL, c.gR);
    c.setPan(1.f);
    CHECK(c.gL == 0.f && near(c.gR, 1.f, 2e-4f), "hard right: %g %g", c.gL, c.gR);
    c.setPan(0.5f);
    CHECK(near(c.gL, 0.70711f, 2e-4f) && near(c.gR, 0.70711f, 2e-4f), "centre: %g %g", c.gL, c.gR);
}

static void testCrossfade() {
    Channel c;
    float l, r;
    l = r = 0.f; c.process(2.f, -3.f, 0.f, 0.f, l, r);
    CHECK(near(l, 2.f, 1e-3f) && r == 0.f, "x=0 -> A only: %g %g", l, r);
    l = r = 0.f; c.process(2.f, -3.f, 1.f, 1.f, l, r);
    CHECK(l == 0.f && near(r, -3.f, 1e-3f), "x=1 -> B only: %g %g", l, r);
    l = r = 0.f; c.process(2.f, -3.f, 0.5f, 0.f, l, r);
    CHECK(near(l, -0.5f, 1e-3f), "x=0.5 -> mean: %g", l);
    // accumulation into the stereo sum
    Channel c2;
    l = r = 1.f; c2.process(4.f, 0.f, 0.f, 0.5f, l, r);
    CHECK(near(l, 1.f + 4.f * 0.70711f, 2e-3f) && near(r, l, 1e-6f), "sum: %g %g", l, r);
}

static void testPeak() {
    Peak p;
    p.process(-6.f, 0.9f);
    CHECK(p.v == 6.f, "instant attack on negative: %g", p.v);
    p.process(1.f, 0.9f);
    CHECK(near(p.v, 5.4f, 1e-5f), "release: %g", p.v);
}

int main(int argc, char** argv) {
    const bool verbose = argc > 1 && std::strcmp(argv[1], "-v") == 0;
    testSinQuarter();
    testPanLaw(verbose);
    testCrossfade();
    testPeak();
    if (fails) {
        std::printf("%d test(s) FAILED\n", fails);
        return 1;
    }
    std::printf("all Pan tests passed\n");
    return 0;
}
