// LiveDesk - filter of a channel, on the model of SeqFM (same types, same range): LP24, LP12, HP12.
// Trapezoidal state variable filter, a second stage for LP24. Fully open (low-pass at the top of CUT,
// high-pass at the bottom) it leaves the signal untouched and is not computed. CUT can be moved by an
// LFO: coefficients computed at the control rate, gliding in between.
// No Rack dependency (tests/LiveDeskAudio_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 5.
#pragma once
#include "LiveDeskParams.hpp"

#include <algorithm>
#include <cmath>

namespace ldk {

constexpr float kResK = 0.1f;          // damping at RES 100 %: +20 dB at the cutoff (SeqFM goes to 0.04, too much for a mix)

inline bool filterOpen(int type, float cutOct) { return type == FT_HP12 ? cutOct < 4.4f : cutOct > 14.21f; }     // 21 Hz, 19 kHz
inline float filterK(bool lp24, float res) {
    const float r2 = res * (2.f - res), k0 = lp24 ? 0.7654f : 1.4142f;     // Butterworth at RES 0
    return k0 + (kResK - k0) * r2;
}
// gain at w = frequency / cutoff, for the screen
inline float filterResponse(int type, float res, float w) {
    const float w2 = w * w, a = (1.f - w2) * (1.f - w2), k = filterK(type == FT_LP24, res);
    const float g = 1.f / std::sqrt(a + k * k * w2);
    return type == FT_LP24 ? g / std::sqrt(a + 1.8478f * 1.8478f * w2) : type == FT_HP12 ? w2 * g : g;
}

struct Filter {
    enum { N = 10 };                   // stage 1: a1 a2 a3, stage 2: b1 b2 b3, output: input, band, low, low of stage 2
    float c[N] = {}, step[N] = {}, goal[N] = {};
    float fs = 48000.f;
    float cut = 14.3f, res = 0.f, wet = 0.f, w[kFilterTypes] = {1.f, 0.f, 0.f};     // smoothed; cut in log2 Hz
    float s[2][4] = {};
    bool on = false, moving = false;

    void init(float rate) { *this = Filter(); fs = rate; }
    void coefs(float* o) const {
        const float hz = std::min(std::exp2(cut), 0.45f * fs), g = std::tan(3.14159265f * hz / fs);
        const float k = w[FT_LP24] * filterK(true, res) + (1.f - w[FT_LP24]) * filterK(false, res);
        o[0] = 1.f / (1.f + g * (g + k));
        o[1] = g * o[0];
        o[2] = g * o[1];
        o[3] = 1.f / (1.f + g * (g + 1.8478f));
        o[4] = g * o[3];
        o[5] = g * o[4];
        o[6] = 1.f - wet + wet * w[FT_HP12];
        o[7] = -wet * w[FT_HP12] * k;
        o[8] = wet * (w[FT_LP12] - w[FT_HP12]);
        o[9] = wet * w[FT_LP24];
    }
    static bool glide(float& v, float to, float k, float eps) {
        if (v == to) return false;
        v += (to - v) * k;
        if (std::fabs(to - v) < eps) v = to;
        return true;
    }
    // once per control tick of n frames; k: smoothing
    void set(float cutTo, float resTo, int type, float k, int n) {
        const bool open = filterOpen(type, cutTo);
        if (moving) for (int i = 0; i < N; i++) c[i] = goal[i];
        moving = false;
        if (!on) {
            if (open) return;
            cut = cutTo;                                 // wakes up where it is needed, fades in
            res = resTo;
            for (int t = 0; t < kFilterTypes; t++) w[t] = t == type ? 1.f : 0.f;
            wet = 0.f;
            for (int j = 0; j < 2; j++) for (int i = 0; i < 4; i++) s[j][i] = 0.f;
            coefs(c);
            on = true;
        }
        bool m = glide(cut, cutTo, k, 1e-3f);
        m = glide(res, resTo, k, 1e-3f) || m;
        m = glide(wet, open ? 0.f : 1.f, k, 1e-3f) || m;
        for (int t = 0; t < kFilterTypes; t++) m = glide(w[t], t == type ? 1.f : 0.f, k, 1e-3f) || m;
        if (!m) {
            if (wet == 0.f) on = false;
            return;
        }
        coefs(goal);
        for (int i = 0; i < N; i++) step[i] = (goal[i] - c[i]) / n;
        moving = true;
    }
    inline void process(float* x, int chans) {
        if (moving) for (int i = 0; i < N; i++) c[i] += step[i];
        const bool two = c[9] != 0.f || moving;
        for (int j = 0; j < chans; j++) {
            float* z = s[j];
            const float in = x[j], v3 = in - z[1];
            const float v1 = c[0] * z[0] + c[1] * v3, v2 = z[1] + c[1] * z[0] + c[2] * v3;
            z[0] = v1 + v1 - z[0];
            z[1] = v2 + v2 - z[1];
            float y = c[6] * in + c[7] * v1 + c[8] * v2;
            if (two) {
                const float u3 = v2 - z[3];
                const float u1 = c[3] * z[2] + c[4] * u3, u2 = z[3] + c[4] * z[2] + c[5] * u3;
                z[2] = u1 + u1 - z[2];
                z[3] = u2 + u2 - z[3];
                y += c[9] * u2;
            }
            x[j] = y;
        }
    }
};

}  // namespace ldk
