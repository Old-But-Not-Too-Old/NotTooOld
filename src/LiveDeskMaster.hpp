// LiveDesk - MAST page: what each of the four stereo outputs goes through (low cut, high cut, limiter),
// what MAIN alone has (tilt, bass in mono), and the ducking of the channels by one of them.
// Everything left open is not computed, except the limiter: it delays the outputs by 64 frames (1.3 ms
// at 48 kHz), all of them alike, so that the gain is already down when a peak comes out.
// No Rack dependency (tests/LiveDeskAudio_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 5.
#pragma once
#include "LiveDeskFilter.hpp"

#include <algorithm>
#include <cmath>

namespace ldk {

// Peak limiter, both sides together. The gain moves in straight lines from one block to the next, each
// end low enough for the blocks on both sides of it: the output never passes the ceiling.
struct Limiter {
    enum { N = 32, DELAY = 2 * N };
    float buf[DELAY][2] = {};
    int w = 0, inBlock = 0, hold = 0, holdBlocks = 45;
    float peak = 0.f, need = 1.f;          // of the block coming in; gain asked by the previous one
    float gain = 1.f, step = 0.f, node = 1.f;
    float back = 0.003f, ceiling = 7.f;

    void init(float fs) {
        *this = Limiter();
        back = 1.f - std::exp(-N / (0.2f * fs));     // release 200 ms, after 30 ms of hold: a bass note is not distorted
        holdBlocks = (int)(0.03f * fs / N);
    }
    void endOfBlock() {
        const float n = peak > ceiling ? ceiling / peak : 1.f, both = std::min(n, need);
        gain = node;                                 // no rounding error left
        if (both <= node) { node = both; if (both < 1.f) hold = holdBlocks; }
        else if (hold > 0) hold--;
        else {
            node = std::min(both, node + (1.f - node) * back);
            if (node > 0.9999f) node = both;
        }
        step = (node - gain) * (1.f / N);
        need = n;
        peak = 0.f;
        inBlock = 0;
    }
    inline void process(float& l, float& r) {
        const float p = std::max(std::fabs(l), std::fabs(r));
        if (p > peak) peak = p;
        float* z = buf[w];
        const float ol = z[0], or_ = z[1];
        z[0] = l; z[1] = r;
        w = (w + 1) & (DELAY - 1);
        gain += step;
        l = ol * gain;
        r = or_ * gain;
        if (++inBlock >= N) endOfBlock();
    }
};

// one stereo output
struct Output {
    Filter low[2], high;
    Limiter limiter;
    bool steep = false;                    // MAIN: 24 dB per octave (Butterworth), sends: 12
    float peak = 0.f;                      // before the limiter, decaying

    void init(float fs, bool main) {
        low[0].init(fs); low[1].init(fs); high.init(fs);
        limiter.init(fs);
        steep = main;
        peak = 0.f;
    }
    void control(float lowKnob, float highKnob, float ceiling, float k, int n) {
        const float cut = lowCutOctaves(lowKnob);
        low[0].set(cut, steep ? 0.2884f : 0.f, FT_HP12, k, n);          // damping 0.7654, then 1.8478
        if (steep) low[1].set(cut, -0.1532f, FT_HP12, k, n);
        high.set(highCutOctaves(highKnob), 0.f, FT_LP12, k, n);
        limiter.ceiling = ceiling;
    }
    inline void filters(float* x) {
        if (low[0].on) low[0].process(x, 2);
        if (low[1].on) low[1].process(x, 2);
        if (high.on) high.process(x, 2);
    }
    inline void limit(float* x) {
        const float p = std::max(std::fabs(x[0]), std::fabs(x[1]));
        if (p > peak) peak = p;
        limiter.process(x[0], x[1]);
    }
    float reduction() const { return 1.f - limiter.gain; }
};

// MAIN: tone of the room in one knob, around 700 Hz; bass in mono (high-pass on the difference of the sides)
struct Room {
    Filter side;
    float lp[2] = {}, a = 0.09f;
    float lo = 1.f, hi = 1.f, loS = 0.f, hiS = 0.f, loTo = 1.f, hiTo = 1.f;
    bool tilted = false;
    void init(float fs) { *this = Room(); side.init(fs); a = 1.f - std::exp(-6.2831853f * 700.f / fs); }
    void control(float tilt, float mono, float k, int n) {
        const float db = tiltDb(tilt), g = db == 0.f ? 1.f : std::pow(10.f, db / 20.f);
        lo = loTo; hi = hiTo;
        Filter::glide(hiTo, g, k, 1e-4f);
        Filter::glide(loTo, 1.f / g, k, 1e-4f);
        loS = (loTo - lo) / n; hiS = (hiTo - hi) / n;
        tilted = lo != 1.f || hi != 1.f || loTo != 1.f || hiTo != 1.f;
        side.set(monoOctaves(mono), 0.f, FT_HP12, k, n);
    }
    inline void process(float* x) {
        if (tilted) {
            lo += loS; hi += hiS;
            for (int c = 0; c < 2; c++) { lp[c] += a * (x[c] - lp[c]); x[c] = x[c] * hi + lp[c] * (lo - hi); }
        }
        if (side.on) {
            const float m = 0.5f * (x[0] + x[1]);
            float s = 0.5f * (x[0] - x[1]);
            side.process(&s, 1);
            x[0] = m + s;
            x[1] = m - s;
        }
    }
};

// DUCK: the level of one channel (after its mute, before its fader) lowers all the others
struct Ducker {
    float env = 0.f, hold = 0.f, peak = 0.f;         // peak: of the source since the last control tick
    // gain of the other channels; peak in volts: full depth from 2.5 V
    float control(bool on, bool audible, float depth, float release, float dt) {
        const float want = on && audible ? std::min(1.f, std::max(0.f, (peak - 0.1f) / 2.4f)) : 0.f;
        peak = 0.f;
        if (want >= env) { env += (want - env) * std::min(1.f, dt / 0.0015f); hold = 0.012f; }
        else if (hold > 0.f) hold -= dt;
        else env = std::max(want, env * std::exp(-3.f * dt / release));
        if (env < 1e-4f) env = 0.f;
        return 1.f - depth * env;
    }
};

}  // namespace ldk
