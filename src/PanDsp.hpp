// PAN DSP (no Rack dependency): A/B crossfade + constant-power pan, per channel.
//   - crossfade: linear, x = 0 -> A only, x = 1 -> B only
//   - pan: constant power, gL = sin(pi/2 (1 - p)), gR = sin(pi/2 p), p = 0.5 -> -3 dB each side
//   - no transcendental call: sin(pi/2 x) by a 7th-order polynomial (max error ~1.6e-4, -76 dB)
//   - pan gains cached: recomputed only when the pan position changes
#pragma once

namespace pan_dsp {

constexpr float kCvFullScaleInv = 1.f / 8.f;   // 0..8 V = full travel of the control

inline float clamp01(float x) {
    return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
}

// sin(pi/2 * x), x in [0,1]
inline float sinQuarter(float x) {
    const float x2 = x * x;
    return x * (1.5707963f + x2 * (-0.6459641f + x2 * (0.0796926f - x2 * 0.0046817f)));
}

struct Channel {
    float pan = -1.f;   // invalid value: forces the first computation
    float gL = 0.70710678f;
    float gR = 0.70710678f;

    void setPan(float p) {
        if (p != pan) {
            pan = p;
            gL = sinQuarter(1.f - p);
            gR = sinQuarter(p);
        }
    }

    // xfade and p already clamped to [0,1]; adds the panned signal to sumL / sumR
    void process(float a, float b, float xfade, float p, float& sumL, float& sumR) {
        const float sig = a + xfade * (b - a);
        setPan(p);
        sumL += sig * gL;
        sumR += sig * gR;
    }
};

// Peak follower for the output LEDs (instant attack, exponential release)
struct Peak {
    float v = 0.f;
    void process(float x, float release) {
        const float a = x < 0.f ? -x : x;
        v = a > v ? a : v * release;
    }
};

}  // namespace pan_dsp
