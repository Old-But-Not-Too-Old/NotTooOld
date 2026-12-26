// LiveDesk - one of the four LFOs: always free (nothing restarts it), computed at the control rate.
// RND: one new value per cycle; SRND: glides from one value to the next, one cycle each (same rule
// as the Seq modules). The last values are kept: the screen shows the cycles really played.
// No Rack dependency (tests/LiveDesk_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 7.
#pragma once
#include "LiveDeskParams.hpp"

#include <cstdint>

namespace ldk {

enum { LW_SIN, LW_TRI, LW_RND, LW_SRND };
constexpr float kLfoShown = 4.f;       // cycles of a random wave on the screen

struct Lfo {
    static constexpr int kHist = 7;
    double phase = 0.0;                // 0..1
    float hist[kHist] = {};            // random values, newest first
    uint32_t rng = 1;

    void seed(uint32_t s) {
        rng = s ? s : 1;
        for (int i = 0; i < kHist + 8; i++) newValue();
    }
    void newValue() {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        for (int i = kHist - 1; i > 0; i--) hist[i] = hist[i - 1];
        hist[0] = (float)(rng >> 8) * (2.f / 16777216.f) - 1.f;
    }
    void advance(double cycles) {
        phase += cycles;
        while (phase >= 1.0) { phase -= 1.0; newValue(); }
    }
    static float shape(int wave, float x) {              // SIN, TRI
        if (wave == LW_SIN) return std::sin(6.2831853f * x);
        return x < 0.25f ? 4.f * x : x < 0.75f ? 2.f - 4.f * x : 4.f * x - 4.f;
    }
    float glide(int n, float x) const { return hist[n + 1] + (hist[n] - hist[n + 1]) * 0.5f * (1.f - std::cos(3.1415927f * x)); }
    float value(int wave) const {
        const float x = (float)phase;
        return wave == LW_RND ? hist[0] : wave == LW_SRND ? glide(0, x) : shape(wave, x);
    }
    // random waves: value some cycles ago (0..kLfoShown)
    float past(int wave, float ago) const {
        const float t = ago - (float)phase;              // 0: start of the current cycle
        int n = t <= 0.f ? 0 : (int)std::ceil(t);
        if (n > kHist - 2) n = kHist - 2;
        return wave == LW_RND ? hist[n] : glide(n, clamp01((float)n - t));
    }
};

}  // namespace ldk
