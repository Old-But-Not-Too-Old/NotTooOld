// SeqSampler voice: plays a slot of the pool with the SRC and AMP parameters resolved at the
// trigger (track values, or the locks of the step). Two voices per track: a new trigger starts in
// one while the other fades out in 1.3 ms (monophonic track, no click).
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md section 7.2.
#pragma once
#include "SeqSamplerParams.hpp"
#include "SeqSamplerPool.hpp"
#include <cmath>

namespace ss {

constexpr int kFadeSamples = 64;
constexpr int kMinAttack = 32;      // samples: no click when the start is in the middle of a sound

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
    float heldL = 0.f, heldR = 0.f;
    float lev = 1.f, drive = 0.f, driveComp = 1.f, gain = 1.f, panL = 1.f, panR = 1.f;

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
        modulate(nullptr);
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
        float l, r;
        if (--srrCount < 0) {
            srrCount = srrHold - 1;
            const int i = (int)pos;
            const float fr = (float)(pos - i);
            const int j = i + 1 < s->frames ? i + 1 : i;
            l = s->at(i, 0) + fr * (s->at(j, 0) - s->at(i, 0));
            r = s->at(i, 1) + fr * (s->at(j, 1) - s->at(i, 1));
            if (bitsQ > 0.f) { l = std::round(l * bitsQ) / bitsQ; r = std::round(r * bitsQ) / bitsQ; }
            heldL = l; heldR = r;
        } else {
            l = heldL; r = heldR;
        }
        l *= lev; r *= lev;
        if (drive > 0.f) { l = softClip(l * drive) * driveComp; r = softClip(r * drive) * driveComp; }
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
        l *= g; r *= g;
        mL += l; mR += r;
        pL += l * panL; pR += r * panR;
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
