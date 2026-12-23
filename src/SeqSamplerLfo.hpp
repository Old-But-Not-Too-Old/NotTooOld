// SeqSampler LFOs: two per track, slow, computed at the control rate (never per sample).
// Settings of a track's LFOs: the track values, or the locks of the step that triggered last.
// Modulation of a parameter = LFO (-1..1, faded in) x DEPT / 64 x (number of values - 1), in
// parameter steps, added to the trigger value; two LFOs on one destination add up. STRT, LEN and
// LOOP take the value at the trigger, the other destinations follow it during the sound.
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md section 4.1.
#pragma once
#include "SeqSamplerParams.hpp"
#include "SeqSamplerSeq.hpp"
#include "SeqSamplerVoice.hpp"
#include <cmath>

namespace ss {

struct LfoSettings {
    int v[kLfoParams];
    int operator[](int k) const { return v[k]; }
};

// shape of a wave over one cycle (x 0..1), for the screen; RND / SRND from a fixed table
inline float lfoShape(int wave, float x) {
    static const float r[8] = {0.6f, -0.3f, 0.9f, -0.8f, 0.2f, -0.5f, 0.75f, -0.1f};
    x -= std::floor(x);
    switch (wave) {
        case LW_SIN: return std::sin(6.2831853f * x);
        case LW_TRI: return x < 0.25f ? 4.f * x : x < 0.75f ? 2.f - 4.f * x : 4.f * x - 4.f;
        case LW_RND: return r[(int)(x * 8.f) & 7];
        default: {
            const float y = x * 8.f;
            const int i = (int)y & 7;
            const float f = y - std::floor(y);
            return r[i] + (r[(i + 1) & 7] - r[i]) * 0.5f * (1.f - std::cos(3.1415927f * f));
        }
    }
}

struct Lfo {
    double phase = 0.0;       // 0..1
    double run = 0.0;         // cycles since the trigger (mode ONE)
    bool done = false;        // mode ONE: cycle over, the value stays
    float doneValue = 0.f;
    float rPrev = 0.f, rNext = 0.f;   // random values (RND: rNext for the whole cycle; SRND: rPrev -> rNext)
    float held = 0.f;         // mode HOLD
    float since = 1e9f;       // seconds since the trigger (fade in)
    Rng rng;
    // speed in Hz and fade time, recomputed only when their setting changes (pow is costly)
    int hzSpd = -1, hzSync = -1, fadeIdx = -1;
    double hzStep = -1.0, hzValue = 0.0;
    float fadeTime = 0.f;

    void newRandom() { rPrev = rNext; rNext = rng.uniform() * 2.f - 1.f; }
    float wave(int w) const {
        const float x = (float)phase;
        switch (w) {
            case LW_SIN: return std::sin(6.2831853f * x);
            case LW_TRI: return x < 0.25f ? 4.f * x : x < 0.75f ? 2.f - 4.f * x : 4.f * x - 4.f;
            case LW_RND: return rNext;
            default: return rPrev + (rNext - rPrev) * 0.5f * (1.f - std::cos(3.1415927f * x));
        }
    }
    static double startPhase(const LfoSettings& s) { return s[LK_PHAS] / 128.0; }
    // PLAY: free LFOs start on their phase, in step with the sequence
    void reset(const LfoSettings& s) {
        phase = startPhase(s);
        run = 0.0;
        done = false;
        newRandom();
    }
    void trigger(const LfoSettings& s) {
        since = 0.f;
        const int m = s[LK_MODE];
        if (m == LM_TRIG || m == LM_ONE) {
            phase = startPhase(s);
            run = 0.0;
            done = false;
            newRandom();
        } else if (m == LM_HOLD) {
            held = wave(s[LK_WAVE]);
        }
    }
    double hz(const LfoSettings& s, double stepSeconds) {
        if (s[LK_SPD] != hzSpd || s[LK_SYNC] != hzSync || (s[LK_SYNC] && stepSeconds != hzStep)) {
            hzSpd = s[LK_SPD]; hzSync = s[LK_SYNC]; hzStep = stepSeconds;
            hzValue = hzSync ? 1.0 / (lfoSyncSteps(hzSpd) * stepSeconds) : lfoHz(hzSpd);
        }
        return hzValue;
    }
    void advance(const LfoSettings& s, float dt, double stepSeconds) {
        if (since < 1e8f) since += dt;
        if (s[LK_MODE] == LM_ONE && done) return;
        const double d = hz(s, stepSeconds) * dt;
        if (s[LK_MODE] == LM_ONE && run + d >= 1.0) {     // end of the single cycle: value kept
            phase = startPhase(s) + 1.0 - 1e-9;
            phase -= std::floor(phase);
            doneValue = wave(s[LK_WAVE]);
            done = true;
            return;
        }
        run += d;
        phase += d;
        while (phase >= 1.0) { phase -= 1.0; newRandom(); }
    }
    float fadeGain(const LfoSettings& s) {
        if (s[LK_FADE] <= 0 || since >= 1e8f) return 1.f;
        if (s[LK_FADE] != fadeIdx) { fadeIdx = s[LK_FADE]; fadeTime = envTime(fadeIdx); }
        const float g = since / fadeTime;
        return g < 1.f ? g : 1.f;
    }
    // -1..1, faded in
    float value(const LfoSettings& s) {
        const float w = s[LK_MODE] == LM_HOLD ? held : (s[LK_MODE] == LM_ONE && done) ? doneValue : wave(s[LK_WAVE]);
        return w * fadeGain(s);
    }
};

// the two LFOs of a track and the modulation they give
struct TrackLfos {
    Lfo l[kLfos];
    int pat = 0, step = -1;           // trigger whose locks apply (-1: track values)
    float mod[kLockables] = {};       // modulation, parameter steps (index p - kFirstLockable)
    bool continuous = false;          // a destination followed during the sound is modulated
    float out[kLfos] = {};            // LFO values (screen)

    LfoSettings settings(const Seq& seq, int tr, int k) const {
        LfoSettings s;
        for (int i = 0; i < kLfoParams; i++) s.v[i] = seq.get(lfoParam(k, i), tr, step, pat);
        return s;
    }
    // modulation from the LFO values; settings s[k] already resolved
    void compute(const LfoSettings* s) {
        for (int i = 0; i < kLockables; i++) mod[i] = 0.f;
        continuous = false;
        for (int k = 0; k < kLfos; k++) {
            const int p = lfoDestParam(s[k][LK_DEST]);
            const int depth = s[k][LK_DEPT] + def(P_L1DEPT).offset;
            if (p < 0 || depth == 0) { out[k] = 0.f; continue; }   // no effect: value not needed
            out[k] = l[k].value(s[k]);
            mod[p - kFirstLockable] += out[k] * depth / 64.f * (def(p).count - 1);
            if (!lfoAtTrigger(p)) continuous = true;
        }
    }
    void resolve(const Seq& seq, int tr, LfoSettings* s) const {
        for (int k = 0; k < kLfos; k++) s[k] = settings(seq, tr, k);
    }
    void reset(const Seq& seq, int tr) {
        LfoSettings s[kLfos];
        resolve(seq, tr, s);
        for (int k = 0; k < kLfos; k++) l[k].reset(s[k]);
        compute(s);
    }
    // a trigger of the track (pattern pt, step s; s = -1: keyboard / preview)
    void trigger(const Seq& seq, int tr, int pt, int st) {
        pat = pt;
        step = st;
        LfoSettings s[kLfos];
        resolve(seq, tr, s);
        for (int k = 0; k < kLfos; k++) l[k].trigger(s[k]);
        compute(s);
    }
    void tick(const Seq& seq, int tr, float dt) {
        LfoSettings s[kLfos];
        resolve(seq, tr, s);
        const double stepSec = seq.stepSeconds();
        for (int k = 0; k < kLfos; k++) l[k].advance(s[k], dt, stepSec);
        compute(s);
    }
    // destinations taken at the trigger: STRT, LEN, LOOP of the voice setup
    void applyAtTrigger(VoiceSetup& vs) const {
        static const int ps[3] = {P_STRT, P_SLEN, P_LOOP};
        for (int p : ps) {
            const float m = mod[p - kFirstLockable];
            if (m == 0.f) continue;
            vs.v[p - kFirstLockable] = (uint8_t)clampValue(p, (int)std::floor(vs.get(p) + m + 0.5f));
        }
    }
};

}  // namespace ss
