// LiveDesk - three-band EQ of a channel: low shelf, bell, high shelf (trapezoidal state variable
// filters, after Andrew Simper's formulas). Gains can be moved by an LFO: the coefficients are
// computed at the control rate and glide in between. A band at 0 dB is not computed.
// No Rack dependency (tests/LiveDeskAudio_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 5.
#pragma once
#include <cmath>

namespace ldk {

constexpr float kEqHz[3] = {200.f, 1000.f, 4000.f};      // low, mid, high
constexpr float kEqQ[3] = {0.707f, 0.6f, 0.707f};

struct EqBand {
    enum { N = 6 };                    // a1 a2 a3 m0 m1 m2
    float c[N] = {}, step[N] = {}, goal[N] = {};
    float tanw = 0.f, db = 0.f;
    float s1[2] = {}, s2[2] = {};
    bool on = false, moving = false;

    void init(int band, float fs) {
        *this = EqBand();
        tanw = std::tan(3.14159265f * kEqHz[band] / fs);
    }
    void coefs(int band, float* o) const {
        const float s = std::exp(db * 0.028782314f);     // 10^(db/80)
        const float A = s * s, G = A * A;                // G: gain of the band
        float g = tanw, k = 1.f / kEqQ[band];
        if (band == 0) { g /= s; o[3] = 1.f; o[4] = k * (A - 1.f); o[5] = G - 1.f; }
        else if (band == 1) { k /= A; o[3] = 1.f; o[4] = k * (G - 1.f); o[5] = 0.f; }
        else { g *= s; o[3] = G; o[4] = k * (1.f - A) * A; o[5] = 1.f - G; }
        o[0] = 1.f / (1.f + g * (g + k));
        o[1] = g * o[0];
        o[2] = g * o[1];
    }
    // once per control tick of n frames; k: smoothing
    void set(int band, float target, float k, int n) {
        if (moving) for (int i = 0; i < N; i++) c[i] = goal[i];
        if (db == target) {
            moving = false;
            on = db != 0.f;
            return;
        }
        if (!on) {                                       // wakes up at 0 dB: transparent
            coefs(band, c);
            s1[0] = s1[1] = s2[0] = s2[1] = 0.f;
        }
        db += (target - db) * k;
        if (std::fabs(target - db) < 0.01f) db = target;
        coefs(band, goal);
        for (int i = 0; i < N; i++) step[i] = (goal[i] - c[i]) / n;
        on = moving = true;
    }
    inline void process(float* x, int chans) {
        if (moving) for (int i = 0; i < N; i++) c[i] += step[i];
        const float a1 = c[0], a2 = c[1], a3 = c[2], m0 = c[3], m1 = c[4], m2 = c[5];    // no reload after each store
        for (int j = 0; j < chans; j++) {
            const float in = x[j], p = s1[j], q = s2[j], v3 = in - q;
            const float v1 = a1 * p + a2 * v3, v2 = q + a2 * p + a3 * v3;
            s1[j] = v1 + v1 - p;
            s2[j] = v2 + v2 - q;
            x[j] = m0 * in + m1 * v1 + m2 * v2;
        }
    }
};

struct Eq {
    EqBand band[3];
    void init(float fs) { for (int b = 0; b < 3; b++) band[b].init(b, fs); }
    void set(float low, float mid, float high, float k, int n) {
        band[0].set(0, low, k, n);
        band[1].set(1, mid, k, n);
        band[2].set(2, high, k, n);
    }
    inline void process(float* x, int chans) { for (int b = 0; b < 3; b++) if (band[b].on) band[b].process(x, chans); }
};

}  // namespace ldk
