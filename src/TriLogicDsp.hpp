// TriLogic DSP - three morphing LFOs (no Rack dependency, used by src/TriLogic.cpp and tests/).
//
// FREQ knob: one continuous range, 0.01 Hz (100 s) .. 2 kHz. The knob position x in [0,1] maps
// to octaves above kFMin through a cubic g(x) = x (A + x (B + x C)) chosen so that
//   x = 0.5 -> 1 Hz, x = 0.75 -> 20 Hz  (three quarters of the travel is LFO territory).
// The FREQ CV adds to the octave value (1 V/oct). Keep kFMin/kFMax/A/B/C in sync with
// tools/TriLogic/make_panel.py (Hz marks around the knob).
//
// SHAPE morph, 7 waveforms over 6 equal segments, each transition a "natural" morph:
//   SINE -(crossfade)-> TRIANGLE -(skew)-> RAMP UP -(skew, through triangle)-> RAMP DOWN
//   -(clip gain)-> SQUARE -(crossfade)-> STEPPED RANDOM -(slew width)-> SMOOTH RANDOM
// All waveforms are in phase: low at phase 0, high at phase 0.5 (square high on the first half).
//
// Anti-aliasing at audio rates without BLEP: every edge is a ramp at least w = 2 * phase
// increment wide (two samples), so the waveforms stay continuous. At LFO rates w is tiny and
// the edges are perfectly sharp.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace trilogic {

constexpr float kFMin = 0.01f;            // knob fully CCW
constexpr float kFMax = 2000.f;           // knob fully CW
constexpr float kOctaves = 17.6096405f;   // log2(kFMax / kFMin)
constexpr float kCurveA = 0.88513051f;    // g(x) = x (A + x (B + x C)), A + B + C = 1
constexpr float kCurveB = -0.63711017f;
constexpr float kCurveC = 0.75197966f;
constexpr float kHzAbsMin = 0.001f;       // with CV
constexpr float kHzAbsMax = 4000.f;       // with CV (also capped to 0.25 * sample rate)
constexpr int   kNumShapes = 7;

// 2^x, relative error < 3e-6. x is clamped to [-24, 24].
inline float fastExp2(float x) {
    x = x < -24.f ? -24.f : (x > 24.f ? 24.f : x);
    int   i = (int)(x + 128.5f) - 128;
    float r = x - (float)i;
    float p = 1.f + r * (0.69314718f + r * (0.24022651f + r * (0.05550411f
            + r * (0.00961813f + r * 0.00133336f))));
    uint32_t bits = (uint32_t)(i + 127) << 23;
    float s;
    std::memcpy(&s, &bits, sizeof(s));
    return p * s;
}

// knob position [0,1] -> octaves above kFMin
inline float knobToOct(float x) {
    x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
    return kOctaves * x * (kCurveA + x * (kCurveB + x * kCurveC));
}

inline float knobToHz(float x) { return kFMin * std::exp2(knobToOct(x)); }

// inverse (display / typed values only, not used in process()): bisection, g is monotonic
inline float hzToKnob(float hz) {
    if (!(hz > kFMin)) return 0.f;
    if (hz >= kFMax) return 1.f;
    const float oct = std::log2(hz / kFMin);
    float lo = 0.f, hi = 1.f;
    for (int i = 0; i < 40; i++) {
        float m = 0.5f * (lo + hi);
        (knobToOct(m) < oct ? lo : hi) = m;
    }
    return 0.5f * (lo + hi);
}

// -cos(2 pi p), p in [0,1): low at 0, high at 0.5. Polynomial, error ~4e-6.
inline float negCos2pi(float p) {
    float q = p < 0.25f ? p + 0.75f : p - 0.25f;   // -cos(2 pi p) = sin(2 pi (p - 0.25))
    // sin(2 pi q) = sin(pi x), x folded to [-0.5, 0.5]
    float x = q < 0.25f ? 2.f * q : (q < 0.75f ? 1.f - 2.f * q : 2.f * q - 2.f);
    float x2 = x * x;
    return x * (3.14159265f + x2 * (-5.16771278f + x2 * (2.55016404f
              + x2 * (-0.59926453f + x2 * 0.08214589f))));
}

// triangle with its peak at phase s (s in (0,1)): -1 at 0, +1 at s, -1 at 1
inline float skewTri(float p, float s) {
    return p < s ? -1.f + 2.f * p / s : 1.f - 2.f * (p - s) / (1.f - s);
}

// trapezoid: rises from -1 to +1 over [0, r], stays high, falls over a width e centred on c,
// stays low. Ramp down = trap(p, w, 1 - w, (1 + w) / 2), square = trap(p, w, w, 0.5).
inline float trap(float p, float r, float e, float c) {
    if (p < r) return -1.f + 2.f * p / r;
    const float a = c - 0.5f * e;
    if (p < a) return 1.f;
    const float v = 1.f - 2.f * (p - a) / e;
    return v < -1.f ? -1.f : v;
}

inline float noise(uint32_t& s) {               // xorshift32 -> [-1, 1)
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(int32_t)s * (1.f / 2147483648.f);
}

struct Lfo {
    float    phase = 0.f;
    float    inc   = 0.f;         // phase increment per sample
    float    rPrev = 0.f, rCur = 0.f;
    uint32_t rng   = 0x9e3779b9u;

    void seed(uint32_t s) { rng = s ? s : 1u; rPrev = 0.f; rCur = noise(rng); }
    void reset() { phase = 0.f; }

    // hz already clamped by the caller
    void setFreq(float hz, float sampleTime) { inc = hz * sampleTime; }

    // advance one sample; draws a new random target at each cycle start
    void step() {
        phase += inc;
        if (phase >= 1.f) {
            phase -= 1.f;
            if (phase >= 1.f) phase = 0.f;
            rPrev = rCur;
            rCur  = noise(rng);
        }
    }

    float edge() const {          // minimum edge width (phase units)
        float w = 2.f * inc;
        return w < 1e-6f ? 1e-6f : (w > 0.25f ? 0.25f : w);
    }

    // square, in phase with the morph's square: high on the first half
    float square() const {
        const float w = edge();
        return trap(phase, w, w, 0.5f);
    }

    // random: glide from rPrev to rCur over the first `width` of the cycle (smoothstep, whose
    // peak slope is 1.5x the linear one: hence the 1.5 * edge floor)
    float random(float width) const {
        const float wmin = 1.5f * edge();
        width = width < wmin ? wmin : width;
        float u = phase / width;
        u = u > 1.f ? 1.f : u;
        u = u * u * (3.f - 2.f * u);
        return rPrev + (rCur - rPrev) * u;
    }

    // shape in [0,1] -> waveform in [-1,1]
    float morph(float shape) const {
        shape = shape < 0.f ? 0.f : (shape > 1.f ? 1.f : shape);
        const float t = shape * (float)(kNumShapes - 1);
        int seg = (int)t;
        if (seg > kNumShapes - 2) seg = kNumShapes - 2;
        const float u = t - (float)seg;
        const float w = edge();
        const float p = phase;
        switch (seg) {
            case 0: {                                      // sine -> triangle
                const float tri = skewTri(p, 0.5f);
                return negCos2pi(p) + u * (tri - negCos2pi(p));
            }
            case 1: {                                      // triangle -> ramp up
                float s = 0.5f + 0.5f * u;
                s = s > 1.f - w ? 1.f - w : s;
                return skewTri(p, s);
            }
            case 2: {                                      // ramp up -> ramp down
                float s = 1.f - u;
                s = s > 1.f - w ? 1.f - w : (s < w ? w : s);
                return skewTri(p, s);
            }
            case 3: {                                      // ramp down -> square
                const float e = (1.f - w) - u * (1.f - 2.f * w);   // falling edge width
                const float c = 0.5f * (1.f + w) - 0.5f * w * u;   // falling edge centre
                return trap(p, w, e, c);
            }
            case 4:                                        // square -> stepped random
                return square() + u * (random(w) - square());
            default:                                       // stepped -> smooth random
                return random(w + u * (1.f - w));
        }
    }
};

} // namespace trilogic
