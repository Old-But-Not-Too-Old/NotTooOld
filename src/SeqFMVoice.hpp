// SeqFM voice: one FM-LAB engine per track (monophonic track), playing the sound of the trigger:
// for each lockable parameter the lock of the step, else the sound of a sound lock, else the track
// value, plus the LFO modulation. Values are read again at the control rate: a knob turned during a
// long note is heard at once. A new trigger restarts the envelopes from where they are (no click),
// or, on a slide step, glides to the new pitch (legato if the previous note is still held).
// CPU: a voice whose amp envelope has ended costs nothing (the engine is not called); parameter
// laws are read from tables (no pow / exp per tick, the engine caches its own coefficients).
// No Rack dependency (tests/SeqFM_test.cpp). Spec: docs/Specs/SeqFM_Specs.md section 6.
#pragma once
#include "FMLabEngine.hpp"
#include "SeqFMParams.hpp"
#include "SeqFMSeq.hpp"
#include <cmath>

namespace sfm {

constexpr int kIdleSamples = 512;   // after the amp envelope ends: the declick poles die out

struct TimeTable {
    float t[128];
    TimeTable() { for (int i = 0; i < 128; i++) t[i] = fmTime(i); }
};
inline const TimeTable& timeTable() { static const TimeTable t; return t; }

inline float softClip(float x) {
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

struct Voice {
    fmlab::Engine eng;
    fmlab::Params prm;
    bool hq = false;
    // trigger whose values apply
    int pat = 0, step = -1;
    const uint8_t* snd = nullptr;
    int key = 0;                 // pad that played it (KEYS / REC), 0 = sequencer
    int vel = 100;
    // pitch: note in semitones from the root, pitch played glides to it on slide steps
    float note = 0.f, pitch = 0.f, glideTime = 0.f;
    // gate: note length
    bool gate = false, gateInf = false, retrig = false;
    float gateLeft = 0.f;
    int idle = kIdleSamples;     // samples since the amp envelope ended
    float gain = 0.f, panL = 1.f, panR = 1.f;
    float val[kLockables];       // values played (with the modulation), screen too
    // voice stolen (polyphony limit): short fade, then the voice stops
    float stealGain = 1.f, stealInc = 0.f;

    Voice() {
        prm.drone = false;
        prm.gate = false;
        prm.phaseReset = true;
        for (int k = 0; k < kLockables; k++) val[k] = (float)def(kFirstLockable + k).def;
    }
    void setRate(float sr) { eng.setSampleRate(sr); }
    bool sounding() const { return gate || idle < kIdleSamples; }
    bool stealing() const { return stealInc > 0.f; }
    // loudness used to choose the voice to steal: a released note counts half
    float stealScore() const { return eng.ampLevel() * gain * prm.velocity * (gate ? 2.f : 1.f); }
    // stolen: fades out in about 2 ms, then stops (state cleared, the next note starts clean)
    void steal(float sr) {
        if (!sounding() || stealing()) return;
        stealInc = 1.f / (0.002f * sr);
    }

    // values of the trigger, plus the LFO modulation mod[li(p)] (nullptr = none)
    void resolve(const Seq& seq, int tr, const float* mod) {
        for (int k = 0; k < kLockables; k++) {
            const int p = kFirstLockable + k;
            float x = (float)seq.value(p, tr, step, pat, snd);
            if (mod && mod[k] != 0.f) {
                x += mod[k];
                const float top = (float)(def(p).count - 1);
                x = x < 0.f ? 0.f : x > top ? top : x;
            }
            val[k] = x;
        }
    }
    int iv(int p) const { return (int)(val[li(p)] + 0.5f); }
    float fv(int p) const { return val[li(p)]; }

    // engine parameters from the values
    void apply() {
        const float* T = timeTable().t;
        prm.algo = iv(P_ALGO);
        prm.ratioC = iv(P_RATC);
        prm.ratioA = iv(P_RATA);
        prm.ratioB1 = iv(P_RATB1);
        prm.ratioB2 = iv(P_RATB2);
        prm.harm = (fv(P_HARM) - 64.f) / 64.f;
        prm.detune = fv(P_DTUN) / 127.f;
        prm.feedback = fv(P_FDBK) / 127.f;
        prm.mix = fv(P_OMIX) / 127.f;
        prm.bright = fv(P_BRIG) / 64.f;
        prm.aAtk = T[iv(P_AATK)];
        prm.aDec = T[iv(P_ADEC)];
        prm.aEnd = fv(P_AEND) / 127.f;
        prm.aLevel = fv(P_ALEV) / 127.f;
        prm.bAtk = T[iv(P_BATK)];
        prm.bDec = T[iv(P_BDEC)];
        prm.bEnd = fv(P_BEND) / 127.f;
        prm.bLevel = fv(P_BLEV) / 127.f;
        prm.drive = fv(P_DRIV) / 127.f;
        prm.cutoff = cutLog2(fv(P_CUT));
        prm.res = fv(P_RES) / 127.f;
        prm.type = iv(P_TYPE);
        prm.fEnv = (fv(P_FENV) - 64.f) / 64.f;
        prm.fAtk = T[iv(P_FATK)];
        prm.fDec = T[iv(P_FDEC)];
        prm.keytrack = fv(P_KTRK) / 127.f;
        prm.ampAtk = T[iv(P_ATK)];
        prm.ampDec = T[iv(P_DEC)];
        prm.ampSus = fv(P_SUS) / 127.f;
        const int rel = iv(P_REL);
        prm.relInf = relInfinite(rel);
        prm.ampRel = T[rel > 126 ? 126 : rel];
        const float semis = fv(P_TUNE) + def(P_TUNE).offset + (fv(P_FINE) + def(P_FINE).offset) * 0.01f + pitch;
        prm.pitch = semis / 12.f;
        // velocity: brightness and level up to 100, level only above (100 = gain 1)
        prm.velocity = vel >= 100 ? 1.f : vel / 100.f;
        prm.hq = hq;
        eng.setControlPeriod(hq ? fmlab::CTRL : 4 * fmlab::CTRL);   // Eco: no oversampling, control every 32 samples
        gain =fv(P_VOL) / 100.f * (vel > 100 ? vel / 100.f : 1.f);
        const float p = (fv(P_PAN) - 64.f) / 64.f;
        panL = p > 0.f ? 1.f - p : 1.f;
        panR = p < 0.f ? 1.f + p : 1.f;
    }

    // A trigger: note in semitones from the root, length in seconds (< 0: until noteOff or the
    // next trigger), slide: glide from the pitch played (legato if the previous note is held).
    void trigger(const Seq& seq, int tr, int pt, int st, const uint8_t* sound, int nt, int velocity,
                 float lenSec, bool slide, int k, const float* mod) {
        const bool silent = !sounding() || (!gate && eng.ampLevel() < 1e-4f);
        const bool legato = slide && gate;
        pat = pt;
        step = st;
        snd = sound;
        key = k;
        vel = velocity;
        note = (float)nt;
        resolve(seq, tr, mod);
        glideTime = slide && !silent ? timeTable().t[iv(P_GLID)] : 0.f;
        if (glideTime <= 0.001f) pitch = note;
        if (!legato && prm.gate) retrig = true;   // gate still high: one sample low makes the edge
        gate = true;
        gateInf = lenSec < 0.f;
        gateLeft = lenSec;
        idle = 0;
        stealGain = 1.f;
        stealInc = 0.f;
        apply();
        if (silent) eng.jump();
    }
    // pad released (KEYS / REC): the note ends, if this pad played it
    void release(int k) { if (k > 0 && key == k) { gate = false; key = 0; } }

    // control rate: note length, glide, values (locks, sound, track, LFO)
    void control(const Seq& seq, int tr, const float* mod, float dt) {
        if (!sounding()) return;
        if (gate && !gateInf) {
            gateLeft -= dt;
            if (gateLeft <= 0.f) gate = false;
        }
        if (pitch != note) {
            const float k = glideTime > 0.001f ? 1.f - std::exp(-3.f * dt / glideTime) : 1.f;
            pitch += (note - pitch) * k;
            if (std::fabs(note - pitch) < 0.002f) pitch = note;
        }
        resolve(seq, tr, mod);
        apply();
    }

    float engineOut() {
#ifdef FMLAB_FAST
        return eng.processOut(prm);
#else
        return eng.process(prm).out;
#endif
    }
    // one sample, mono, after the amp envelope and VOL (before the pan)
    float render() {
        if (!gate && idle >= kIdleSamples) return 0.f;
        float out;
        if (retrig) {
            prm.gate = false;
            out = engineOut();
            retrig = false;
        } else {
            prm.gate = gate;
            out = engineOut();
        }
        prm.gate = gate;
        if (!gate && eng.ampLevel() < 1e-6f) idle++;
        else idle = 0;
        if (stealInc > 0.f) {
            stealGain -= stealInc;
            if (stealGain <= 0.f) {   // stolen voice faded out: stop it
                stealGain = 1.f;
                stealInc = 0.f;
                gate = false;
                prm.gate = false;
                key = 0;
                idle = kIdleSamples;
                eng.reset();
                return 0.f;
            }
            out *= stealGain;
        }
        return out * gain;
    }
};

// Polyphony limit: before track t plays a note, if its voice is silent and maxVoices voices are
// already sounding (stolen ones not counted), steal the quietest of the others.
inline void limitVoices(Voice* voice, int n, int t, int maxVoices, float sr) {
    if (voice[t].sounding() && !voice[t].stealing()) return;   // the track's own voice: no new voice
    int count = 0, victim = -1;
    float best = 0.f;
    for (int i = 0; i < n; i++) {
        if (i == t || !voice[i].sounding() || voice[i].stealing()) continue;
        count++;
        const float sc = voice[i].stealScore();
        if (victim < 0 || sc < best) { victim = i; best = sc; }
    }
    if (count >= maxVoices && victim >= 0) voice[victim].steal(sr);
}

}  // namespace sfm
