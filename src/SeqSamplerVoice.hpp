// SeqSampler voice: plays a slot of the pool with the SRC, FLTR and AMP parameters resolved at the
// trigger (track values, or the locks of the step). Filter: the state-variable filter of SeqFM /
// FM-LAB (LP24, LP12, HP12, same cutoff and resonance laws), coefficients and its AD envelope at the
// control rate (every kFilterCtrl samples, ramped in between); not computed when it is open (LP
// fully open, HP fully closed) and its envelope cannot move it, so an unused filter costs nothing. Two voices per track: a new trigger starts in
// one while the other fades out in 1.3 ms (monophonic track, no click).
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md section 7.2.
#pragma once
#include "SeqSamplerParams.hpp"
#include "SeqSamplerPool.hpp"
#include <cmath>

namespace ss {

constexpr int kFadeSamples = 64;
constexpr int kMinAttack = 32;      // samples: no click when the start is in the middle of a sound

constexpr int kFilterCtrl = 32;
constexpr float kFilterOpenHz = 19000.f, kFilterClosedHpHz = 21.f, kFilterEnvOct = 8.f;

// one stage of the state-variable filter (trapezoidal integration)
struct SvfStage {
    float ic1 = 0.f, ic2 = 0.f;
    // band-pass (v1) and low-pass (v2) of x; g = tan(pi fc / sr), a = 1 / (1 + g (g + k))
    inline void run(float x, float g, float a, float& v1, float& v2) {
        v1 = a * (ic1 + g * (x - ic2));
        v2 = ic2 + g * v1;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
    }
};

inline float softClip(float x) {
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

// parameter values of one trigger
struct VoiceSetup {
    int smpl = 0;                       // 1..128
    int note = 0, vel = 100;
    float len = -1.f;                   // note length (s), < 0 = infinite
    uint8_t v[kLockables];              // SRC, AMP and LFO values (index p - kFirstLockable)
    int get(int p) const { return v[p - kFirstLockable]; }
};

struct Voice {
    const Sample* s = nullptr;
    int smpl = 0;
    int key = 0;                        // pad that played it (KEYS / REC), 0 = sequencer
    VoiceSetup base;                    // values of the trigger (LFO modulation is added to them)
    float sr = 48000.f;
    bool active = false;
    double pos = 0.0, inc = 1.0;
    int dir = 1;
    int mode = PLAY_FWD;
    double startF = 0, endF = 0, loopF = 0;
    // amplitude envelope
    enum { ATTACK, HOLD, DECAY, SUSTAIN } stage = ATTACK;
    float env = 0.f, atkStep = 1.f, holdLeft = 0.f, decMul = 1.f;
    bool holdInfinite = false, decInfinite = false;
    // fade out (choke)
    int fade = 0;
    // colour
    float bitsQ = 0.f;                  // 0 = off
    int srrHold = 1, srrCount = 0;
    float held = 0.f;
    float lev = 1.f, drive = 0.f, driveComp = 1.f, gain = 1.f, panL = 1.f, panR = 1.f;
    // filter: settings (modulate), envelope and coefficients (control rate), state
    int fType = FT_LP24;
    bool fUsed = false;                 // may be closed: the control rate runs
    bool fOn = false;                   // filtering now (else bypassed)
    float fCut = kCutMax, fRes = 0.f, fAmt = 0.f, fKey = 0.f;   // log2 Hz, 0..1, octaves, octaves
    float fEnv = 0.f, fAtkInc = 1.f, fDecMul = 0.f;
    bool fAttack = true;
    bool fInit = false;                 // state set from the signal at the next sample
    float fWet = 0.f, dWet = 0.f;       // filtered part (crossfade with the dry signal)
    int fCount = 0;
    float g = 0.f, dg = 0.f, a1 = 0.f, da1 = 0.f, a2 = 0.f, da2 = 0.f, k1 = 1.4142f, k2 = 1.8478f;
    SvfStage st1, st2;

    void start(const Sample* smp, const VoiceSetup& vs, float sampleRate) {
        s = smp;
        sr = sampleRate;
        base = vs;
        smpl = vs.smpl;
        active = s && s->frames > 1;
        if (!active) return;
        const double frames = s->frames;
        startF = vs.get(P_STRT) * frames / 128.0;
        double lenF = (vs.get(P_SLEN) + 1) * (frames - startF) / 128.0;
        if (lenF < 2.0) lenF = 2.0;
        endF = startF + lenF;
        if (endF > frames - 1) endF = frames - 1;
        if (endF <= startF + 1) { active = false; return; }
        loopF = startF + vs.get(P_LOOP) * (endF - startF) / 128.0;
        mode = vs.get(P_PLAY);
        dir = mode == PLAY_REV ? -1 : 1;
        pos = mode == PLAY_REV ? endF - 1.0 : startF;
        // envelope
        const float atk = envTime(vs.get(P_ATK));
        float atkSamples = atk * sr;
        if (atkSamples < kMinAttack) atkSamples = kMinAttack;
        atkStep = 1.f / atkSamples;
        env = 0.f;
        stage = ATTACK;
        const int hold = vs.get(P_HOLD);
        holdInfinite = hold == 0 && vs.len < 0.f;
        holdLeft = hold == 0 ? vs.len : envTime(hold);
        const int dec = vs.get(P_DEC);
        decInfinite = dec >= 127;
        decMul = decInfinite ? 1.f : std::exp(-6.9f / (std::max(envTime(dec), 0.001f) * sr));
        fade = 0;
        srrCount = 0;
        // filter envelope (attack and decay at the control rate)
        const float ctl = kFilterCtrl / sr;
        const float fa = envTime(vs.get(P_FATK)), fd = envTime(vs.get(P_FDEC));
        fAtkInc = fa > ctl ? ctl / fa : 1.f;
        fDecMul = std::exp(-6.9f * ctl / std::max(fd, ctl));
        fEnv = 0.f;
        fAttack = true;
        fOn = false;
        fWet = 0.f;
        modulate(nullptr);
        filterControl(true);
        fCount = kFilterCtrl - 1;
    }

    // Continuous parameters (pitch, colour, levels, pan) from the trigger values plus the LFO
    // modulation mod[p - kFirstLockable] (in parameter steps, may be fractional; nullptr = none).
    // Called at the trigger, then at the control rate while an LFO acts on the track.
    void modulate(const float* mod) {
        if (!s) return;
        auto val = [&](int p) {
            float x = (float)base.get(p) + (mod ? mod[p - kFirstLockable] : 0.f);
            const float top = (float)(def(p).count - 1);
            return x < 0.f ? 0.f : x > top ? top : x;
        };
        const float semis = val(P_TUNE) + def(P_TUNE).offset + base.note + (val(P_FINE) + def(P_FINE).offset) * 0.01f;
        inc = (double)s->rate / sr * std::pow(2.0, semis / 12.0);
        const int bits = (int)(val(P_BITS) + 0.5f);
        bitsQ = bits == 0 ? 0.f : (float)(1 << (16 - bits - 1));
        srrHold = 1 + (int)(val(P_SRR) + 0.5f) / 4;
        lev = val(P_LEV) / 100.f;
        const float over = val(P_OVER);
        drive = over > 0.f ? 1.f + over * 0.12f : 0.f;
        driveComp = over > 0.f ? 1.f / std::sqrt(drive) : 1.f;
        gain = (val(P_VOL) / 100.f) * (base.vel / 100.f);
        const float p = (val(P_PAN) - 64.f) / 64.f;
        panL = p > 0.f ? 1.f - p : 1.f;
        panR = p < 0.f ? 1.f + p : 1.f;
        // filter
        fType = base.get(P_FTYPE);
        fCut = cutLog2(val(P_CUT));
        fRes = val(P_RES) / 127.f;
        fAmt = (base.get(P_FENV) + def(P_FENV).offset) / 64.f * kFilterEnvOct;
        float oct = semis / 12.f;
        oct = oct < -8.f ? -8.f : oct > 6.f ? 6.f : oct;
        fKey = base.get(P_KTRK) / 127.f * oct;
        const bool wasUsed = fUsed;
        fUsed = fType == FT_HP12 ? !(fCut < std::log2(kFilterClosedHpHz) && fAmt <= 0.f)
                                 : !(fCut > std::log2(kFilterOpenHz) && fAmt >= 0.f);
        if (fUsed && !wasUsed) fCount = 0;   // coefficients at the next sample
    }

    // filter envelope and coefficients for the next kFilterCtrl samples (first: no ramp). The
    // envelope runs even when the filter is not used (an LFO may close it during the sound).
    void filterControl(bool first) {
        if (fAttack) { fEnv += fAtkInc; if (fEnv >= 1.f) { fEnv = 1.f; fAttack = false; } }
        else fEnv *= fDecMul;
        const float env = fEnv * fAmt;
        bool open = !fUsed;
        if (fUsed) {
            const float knobOct = fCut + (env < 0.f ? env : 0.f);
            open = fType == FT_HP12 ? (knobOct < std::log2(kFilterClosedHpHz) && env <= 0.f)
                                    : knobOct > std::log2(kFilterOpenHz);
        }
        const float target = open ? 0.f : 1.f;
        if (open && (first || fWet <= 0.f)) { fOn = false; fWet = 0.f; dWet = 0.f; return; }   // bypassed
        const bool from = first || !fOn;              // from bypass: no ramp of the coefficients
        if (!open) {
            float lhz = fCut + env + fKey;
            lhz = lhz < 3.f ? 3.f : lhz > 15.5f ? 15.5f : lhz;
            float w = std::exp2(lhz) / sr;
            if (w > 0.45f) w = 0.45f;
            const float gt = std::tan(3.14159265f * w);
            const float r2 = fRes * (2.f - fRes);
            k1 = fType == FT_LP24 ? 0.7654f + (0.04f - 0.7654f) * r2 : 1.4142f + (0.04f - 1.4142f) * r2;
            const float at = 1.f / (1.f + gt * (gt + k1)), bt = 1.f / (1.f + gt * (gt + k2));
            if (from) {
                g = gt; a1 = at; a2 = bt;
                dg = da1 = da2 = 0.f;
            } else {
                const float n = 1.f / kFilterCtrl;
                dg = (gt - g) * n; da1 = (at - a1) * n; da2 = (bt - a2) * n;
            }
        } else {
            dg = da1 = da2 = 0.f;                     // fading out: the last coefficients
        }
        if (!fOn) fInit = true;
        fOn = true;
        if (first) { fWet = target; dWet = 0.f; }      // a note starts filtered at once
        else dWet = (target - fWet) * (1.f / kFilterCtrl);
    }
    // filtered sample, crossfaded with the dry one over kFilterCtrl samples when the filter enters
    // or leaves the open zone (no click)
    inline float filter(float x) {
        if (--fCount < 0) { fCount = kFilterCtrl - 1; filterControl(false); }
        if (!fOn) return x;
        if (fInit) {                                     // from bypass: state from the signal
            fInit = false;
            st1 = SvfStage();
            st2 = SvfStage();
            if (fType != FT_HP12) st1.ic2 = st2.ic2 = x;
        }
        g += dg; a1 += da1; a2 += da2;
        float v1, v2, y;
        st1.run(x, g, a1, v1, v2);
        if (fType == FT_HP12) y = x - k1 * v1 - v2;
        else if (fType == FT_LP12) y = v2;
        else { float w1; st2.run(v2, g, a2, w1, y); }
        fWet += dWet;
        if (fWet >= 1.f) { fWet = 1.f; return y; }
        if (fWet <= 0.f) { fWet = 0.f; return x; }
        return x + fWet * (y - x);
    }

    void stopFade() { if (active && fade == 0) fade = kFadeSamples; }
    // pad released (KEYS / REC): with HOLD = NOTE the hold ends, then the decay, like a note length
    void noteOff() {
        if (!active || !holdInfinite) return;
        holdInfinite = false;
        holdLeft = 0.f;
    }

    // one sample: pre-pan stereo (m*) and panned stereo (p*), added to the outputs
    void render(const Pool& pool, float sr, float& mL, float& mR, float& pL, float& pR) {
        if (!active) return;
        if (pool.get(smpl) != s) { active = false; return; }    // sample replaced: stop
        // read
        float x;   // mono
        if (--srrCount < 0) {
            srrCount = srrHold - 1;
            const int i = (int)pos;
            const float fr = (float)(pos - i);
            const int j = i + 1 < s->frames ? i + 1 : i;
            x = s->at(i) + fr * (s->at(j) - s->at(i));
            if (bitsQ > 0.f) x = std::round(x * bitsQ) / bitsQ;
            held = x;
        } else {
            x = held;
        }
        x *= lev;
        if (drive > 0.f) x = softClip(x * drive) * driveComp;
        x = filter(x);
        // envelope
        switch (stage) {
            case ATTACK:
                env += atkStep;
                if (env >= 1.f) { env = 1.f; stage = HOLD; }
                break;
            case HOLD:
                if (!holdInfinite) {
                    holdLeft -= 1.f / sr;
                    if (holdLeft <= 0.f) stage = decInfinite ? SUSTAIN : DECAY;
                }
                break;
            case DECAY:
                env *= decMul;
                if (env < 0.001f) { active = false; return; }
                break;
            case SUSTAIN: break;
        }
        float g = env * gain;
        if (fade > 0) {
            g *= (float)fade / kFadeSamples;
            if (--fade == 0) { active = false; return; }
        }
        x *= g;
        mL += x; mR += x;
        pL += x * panL; pR += x * panR;
        // advance
        pos += dir * inc;
        if (dir > 0 && pos >= endF) {
            if (mode == PLAY_LOOP && endF - loopF >= 1.0) pos = loopF + std::fmod(pos - loopF, endF - loopF);
            else if (mode == PLAY_PING && endF - loopF >= 2.0) { pos = 2.0 * endF - pos - 2.0; dir = -1; }
            else active = false;
        } else if (dir < 0) {
            const double low = mode == PLAY_PING ? loopF : startF;
            if (pos < low) {
                if (mode == PLAY_PING) { pos = 2.0 * low - pos; dir = 1; }
                else active = false;
            }
        }
    }
    float position() const { return active && s ? (float)(pos / s->frames) : -1.f; }
};

// two voices per track
struct TrackVoice {
    Voice v[2];
    int cur = 0;
    void trigger(const Sample* s, const VoiceSetup& vs, float sr, int key = 0) {
        v[cur].stopFade();
        cur = 1 - cur;
        v[cur].fade = 0;
        v[cur].start(s, vs, sr);
        v[cur].key = key;
    }
    // LFO modulation of the sounding voices
    void modulate(const float* mod) {
        if (v[0].active) v[0].modulate(mod);
        if (v[1].active) v[1].modulate(mod);
    }
    // release of the pad `key`, if the voice it played is still the current one
    void release(int key) { if (key > 0 && v[cur].key == key) v[cur].noteOff(); }
    void render(const Pool& pool, float sr, float& mL, float& mR, float& pL, float& pR) {
        v[0].render(pool, sr, mL, mR, pL, pR);
        v[1].render(pool, sr, mL, mR, pL, pR);
    }
    float position() const { return v[cur].position(); }
    const Sample* sample() const { return v[cur].active ? v[cur].s : nullptr; }
};

}  // namespace ss
