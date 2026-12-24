// SeqTwine voice: one Twine engine per track (monophonic track), then drive, filter and amp
// envelope (the FLTR and AMP pages, same laws as SeqFM / FM-LAB), playing the sound of the trigger:
// for each lockable parameter the lock of the step, else the sound of a sound lock, else the track
// value, plus the LFO modulation. Values are read again at the control rate (the module's control
// block): a knob turned during a long note is heard at once.
//
//   Twine (Plaits / Palette engines, 48 kHz, blocks of 12) ─► OUT/AUX mix ─► DC ─► DRIVE ─► FILTER ─► AMP
//
// The whole voice runs at 48 kHz, the rate of the Twine engines; the module resamples the mix when
// the host runs at another rate. Twine's own lowpass gate is kept open (LEVEL patched at 1,
// COLOUR 1: transparent) and its TRIG input follows the gate of the note: percussive engines are
// struck at the note start, the FM 6-op patches hold their envelopes while the gate is high. A new
// trigger restarts the envelopes from where they are (no click) and gives Twine one block low then
// high (a new edge); a slide step glides to the new pitch (legato if the previous note is held).
// CPU: a voice whose amp envelope has ended costs nothing (the engine is not called); envelope
// coefficients and drive laws come from tables.
// No Rack dependency (tests/SeqTwine_test.cpp). Spec: docs/Specs/SeqTwine_Specs.md section 6.
#pragma once
#include "../twine/src/PaletteVoice.hpp"
#include "SeqTwineParams.hpp"
#include "SeqTwineSeq.hpp"
#include <cmath>
#include <memory>

namespace stw {

constexpr float kRate = 48000.f;     // rate of the Twine engines and of the whole voice
constexpr int kBlock = 12;           // samples per render (Plaits block)
constexpr int kIdleSamples = 512;    // after the amp envelope ends: the declick poles die out

namespace cal {
constexpr float PI = 3.14159265358979f;
constexpr float DRIVE_MAX_DB = 32.f;
constexpr float DRIVE_BIAS = 0.25f;   // asymmetry (even harmonics)
constexpr float ENV_OCT = 8.f;        // filter envelope depth
constexpr float DC_HZ = 8.f;
constexpr float DECLICK_S = 0.0015f;  // each of the two poles after the amp envelope
constexpr float OPEN_HZ = 19000.f;    // low-pass fully open: filter bypassed above this
constexpr float CLOSED_HP_HZ = 21.f;  // same for the high-pass, below this
constexpr float STEAL_S = 0.002f;     // fade of a stolen voice
// The engines are tuned for the 47872.34 Hz of the original hardware: at a true 48 kHz they
// play 4.61 cents sharp (plaits/dsp/dsp.h, kCorrectedPitchOffset). Taken back from the note.
constexpr float TUNING = -0.046105f;
}

inline float clampf(float x, float lo, float hi) { return !(x > lo) ? lo : (x < hi ? x : hi); }

inline int bankSize(int mode, int bank) {
    if (mode == MODE_FM) return kTwineSounds;
    bank = bank < 0 ? 0 : bank >= twine::kClassicBankCount ? twine::kClassicBankCount - 1 : bank;
    return twine::kClassicBankSizes[bank];
}

inline float driveGain(float d) { return std::pow(10.f, d * cal::DRIVE_MAX_DB / 20.f); }

// Laws read from tables: no exp / pow per sample or per tick
struct VoiceTables {
    float time[128];               // envelope times (s)
    float atk[128], dec[128];      // coefficients per sample (amp envelope)
    float atkB[128], decB[128];    // coefficients per block (filter envelope)
    float comp[33];                // RMS compensation of the drive (FM-LAB)
    float gain[33];                // drive gain
    static float attackCoef(float s, float rate) { return 1.f - std::exp(-1.4663f / (s * rate)); }
    static float decayCoef(float s, float rate) { return 1.f - std::exp(-6.9078f / (s * rate)); }
    VoiceTables() {
        for (int i = 0; i < 128; i++) {
            time[i] = fmTime(i);
            atk[i] = attackCoef(time[i], kRate);
            dec[i] = decayCoef(time[i], kRate);
            atkB[i] = attackCoef(time[i], kRate / kBlock);
            decB[i] = decayCoef(time[i], kRate / kBlock);
        }
        for (int i = 0; i <= 32; ++i) {
            const float g = driveGain((float)i / 32.f);
            float m = 0.f, e = 0.f;
            for (int n = 0; n < 64; ++n) {
                const float v = g * std::sin(2.f * cal::PI * (float)n / 64.f) + cal::DRIVE_BIAS;
                const float y = v / std::sqrt(1.f + v * v);
                m += y; e += y * y;
            }
            m /= 64.f; e = e / 64.f - m * m;
            comp[i] = std::sqrt(0.5f / e);
            gain[i] = g;
        }
    }
};
inline const VoiceTables& voiceTables() { static const VoiceTables t; return t; }

inline float softClip(float x) {
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}
// transparent up to 1.7 (8.5 V), then towards 2.2 (FM-LAB)
inline float softVoice(float x) {
    const float a = std::fabs(x);
    if (a <= 1.7f) return x;
    const float t = a - 1.7f;
    const float y = 1.7f + t / (1.f + 2.f * t);
    return x < 0.f ? -y : y;
}

// Attack then exponential decay to a level that stays live (FM-LAB): moving SUSTAIN is heard at once.
struct Envelope {
    enum Stage { IDLE, ATTACK, DECAY, RELEASE };
    Stage stage = IDLE;
    float v = 0.f, d = 0.f;
    float ka = 1.f, kd = 1.f, kr = 1.f;
    bool hold = false;   // release time is infinite
    void trigger() { stage = ATTACK; }
    inline float next(float level) {
        switch (stage) {
            case ATTACK:
                v += ka * (1.3f - v);
                if (v >= 1.f) { v = 1.f; d = 1.f; stage = DECAY; }
                break;
            case DECAY: {
                d -= kd * d;
                const float target = level + (1.f - level) * d;
                v += 0.02f * (target - v);
                break;
            }
            case RELEASE:
                if (!hold) v -= kr * v;
                if (v < 1e-5f) { v = 0.f; stage = IDLE; }
                break;
            default: break;
        }
        return v;
    }
};

struct Voice {
    std::unique_ptr<twine::PaletteVoice> tw;
    twine::Controls tc;
    // trigger whose values apply
    int pat = 0, step = -1;
    const uint8_t* snd = nullptr;
    int key = 0;                 // pad that played it (KEYS / REC), 0 = sequencer
    int vel = 100;
    // pitch: note in semitones from the root, pitch played glides to it on slide steps
    float note = 0.f, pitch = 0.f, glideTime = 0.f;
    // gate: note length
    bool gate = false, gateInf = false, retrig = false, jumpNext = false;
    float gateLeft = 0.f;
    int idle = kIdleSamples;     // samples since the amp envelope ended
    float gain = 0.f, panL = 1.f, panR = 1.f;
    float val[kLockables];       // values played (with the modulation), screen too
    // voice stolen (polyphony limit): short fade, then the voice stops
    float stealGain = 1.f, stealInc = 0.f;

    // ---- after Twine (48 kHz)
    float aux = 0.f;                         // OUT / AUX mix
    Envelope amp, fenv;
    float sus = 0.75f;
    float ampMid = 0.f, ampOut = 0.f;        // amp envelope after the declick poles
    float declick, dcR;
    float dcX1 = 0.f, dcY1 = 0.f;            // DC blocker of the engine output
    // drive
    float dw = 0.f, dg = 1.f, dc = 1.f, adV = 0.f, adF = 1.f, biasOut;
    float dsX1 = 0.f, dsY1 = 0.f;            // DC blocker after the drive
    // filter (FM-LAB: two SVF stages, LP24 / LP12 / HP12 weights, bypass when fully open)
    float cutLog = kCutMax, res = 0.f, fenvAmt = 0.f, ktrk = 0.5f;
    int type = FT_LP24;
    float g = 0.f, k1 = 0.7654f, k2 = 1.8478f, sW[3] = {1.f, 0.f, 0.f}, byp = 1.f;
    float f1a = 0.f, f1b = 0.f, f2a = 0.f, f2b = 0.f;
    bool fresh = true;                       // next block: coefficients at once

    Voice() : tw(new twine::PaletteVoice()) {
        for (int k = 0; k < kLockables; k++) val[k] = (float)def(kFirstLockable + k).def;
        // Twine's lowpass gate kept open, TRIG follows the gate, no internal modulation
        tc.triggerPatched = true;
        tc.levelPatched = true;
        tc.level = 2.f;           // compressed by Plaits to 1 (gain 1, accent 1)
        tc.lpgColour = 1.f;       // transparent LPG at level 1
        tc.decay = 0.5f;
        tc.frequencyAmount = tc.timbreAmount = tc.morphAmount = 0.f;
        declick = 1.f - std::exp(-1.f / (cal::DECLICK_S * kRate));
        dcR = 1.f - 2.f * cal::PI * cal::DC_HZ / kRate;
        biasOut = cal::DRIVE_BIAS / std::sqrt(1.f + cal::DRIVE_BIAS * cal::DRIVE_BIAS);
        apply();
    }
    bool sounding() const { return gate || idle < kIdleSamples; }
    bool stealing() const { return stealInc > 0.f; }
    float ampLevel() const { return amp.v; }
    float filterEnvLevel() const { return fenv.v; }
    // loudness used to choose the voice to steal: a released note counts half
    float stealScore() const { return amp.v * gain * (gate ? 2.f : 1.f); }
    // stolen: fades out in about 2 ms, then stops (state cleared, the next note starts clean)
    void steal() {
        if (!sounding() || stealing()) return;
        stealInc = 1.f / (cal::STEAL_S * kRate);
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

    // pitch of the engine, MIDI note (60 = C4)
    float notePlayed() const {
        return 60.f + 12.f * (fv(P_OCT) + def(P_OCT).offset) + fv(P_FREQ) + def(P_FREQ).offset
             + (fv(P_FINE) + def(P_FINE).offset) * 0.01f + pitch;
    }

    // engine and post parameters from the values
    void apply() {
        const VoiceTables& T = voiceTables();
        const int mode = iv(P_MODE), bank = iv(P_BANK);
        tc.mode = mode == MODE_FM ? twine::MODE_FM : twine::MODE_CLASSIC;
        tc.bank = bank;
        tc.sound = twineSound(mode, bankSize(mode, bank), iv(P_TSND));
        tc.note = clampf(notePlayed() + cal::TUNING, 12.f, 120.f);
        tc.harmonics = fv(P_HARM) / 127.f;
        tc.timbre = fv(P_TIMB) / 127.f;
        tc.morph = fv(P_MORP) / 127.f;
        aux = fv(P_AUX) / 127.f;
        // filter
        cutLog = cutLog2(fv(P_CUT));
        res = fv(P_RES) / 127.f;
        type = iv(P_TYPE);
        fenvAmt = (fv(P_FENV) + def(P_FENV).offset) / 64.f;
        ktrk = fv(P_KTRK) / 127.f;
        fenv.ka = T.atkB[iv(P_FATK)];
        fenv.kd = T.decB[iv(P_FDEC)];
        // drive
        const float d = fv(P_DRIV) / 127.f;
        dw = d < 1e-4f ? 0.f : clampf(d * 12.f, 0.f, 1.f);
        const float pos = d * 32.f;
        const int i0 = pos >= 32.f ? 31 : (int)pos;
        dg = T.gain[i0] + (pos - (float)i0) * (T.gain[i0 + 1] - T.gain[i0]);
        dc = T.comp[i0] + (pos - (float)i0) * (T.comp[i0 + 1] - T.comp[i0]);
        // amp
        amp.ka = T.atk[iv(P_ATK)];
        amp.kd = T.dec[iv(P_DEC)];
        sus = fv(P_SUS) / 127.f;
        const int rel = iv(P_REL);
        amp.hold = relInfinite(rel);
        amp.kr = T.dec[rel > 126 ? 126 : rel];
        gain = fv(P_VOL) / 100.f * vel / 100.f;
        const float p = (fv(P_PAN) - 64.f) / 64.f;
        panL = p > 0.f ? 1.f - p : 1.f;
        panR = p < 0.f ? 1.f + p : 1.f;
    }

    // A trigger: note in semitones from the root, length in seconds (< 0: until noteOff or the
    // next trigger), slide: glide from the pitch played (legato if the previous note is held).
    void trigger(const Seq& seq, int tr, int pt, int st, const uint8_t* sound, int nt, int velocity,
                 float lenSec, bool slide, int k, const float* mod) {
        const bool silent = !sounding() || (!gate && amp.v < 1e-4f);
        const bool legato = slide && gate;
        pat = pt;
        step = st;
        snd = sound;
        key = k;
        vel = velocity;
        note = (float)nt;
        resolve(seq, tr, mod);
        glideTime = slide && !silent ? voiceTables().time[iv(P_GLID)] : 0.f;
        if (glideTime <= 0.001f) pitch = note;
        if (!legato) {
            if (gate) retrig = true;      // Twine: one block low makes the edge
            amp.trigger();
            fenv.trigger();
        }
        gate = true;
        gateInf = lenSec < 0.f;
        gateLeft = lenSec;
        idle = 0;
        stealGain = 1.f;
        stealInc = 0.f;
        apply();
        if (silent) {                     // from silence: the sound at once, clean state
            jumpNext = true;
            fresh = true;
            f1a = f1b = f2a = f2b = 0.f;
            dcX1 = dcY1 = dsX1 = dsY1 = 0.f;
            adV = 0.f;
            adF = 1.f;
            ampMid = ampOut = 0.f;
            amp.v = 0.f;
            fenv.v = 0.f;
        }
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

    void stop() {
        stealGain = 1.f;
        stealInc = 0.f;
        gate = false;
        key = 0;
        idle = kIdleSamples;
        amp.stage = Envelope::IDLE;
        amp.v = 0.f;
        ampMid = ampOut = 0.f;
    }

    // One block of kBlock samples at 48 kHz, mono, after the amp envelope and VOL (before the pan).
    // Returns false (out not written) when the voice is silent.
    bool render(float* out) {
        if (!sounding()) return false;
        if (jumpNext) { tw->jump(); jumpNext = false; }
        // Twine: TRIG high while the gate is, one block low to strike again
        tc.trigger = gate && !retrig ? 1.f : 0.f;
        retrig = false;
        float o[kBlock], a[kBlock];
        tw->render(tc, o, a, kBlock);

        // ---- block rate: gate, filter envelope, filter coefficients
        if (!gate && !amp.hold && (amp.stage == Envelope::ATTACK || amp.stage == Envelope::DECAY))
            amp.stage = Envelope::RELEASE;
        if (fenv.stage == Envelope::ATTACK) fenv.next(0.f);
        else if (fenv.stage == Envelope::DECAY) fenv.v -= fenv.kd * fenv.v;
        const float env = fenv.v * fenvAmt * cal::ENV_OCT;
        const float key = ktrk * (tc.note - 60.f) / 12.f;
        const float hz = std::exp2(clampf(cutLog + env + key, 3.f, 15.5f));
        const float hzKnob = std::exp2(clampf(cutLog + (env < 0.f ? env : 0.f), 3.f, 15.5f));
        const bool open = type == FT_HP12 ? (hzKnob < cal::CLOSED_HP_HZ && env <= 0.f) : hzKnob > cal::OPEN_HZ;
        const float sm = fresh ? 1.f : 0.25f;   // ~1 ms smoothing at the block rate
        byp += sm * ((open ? 1.f : 0.f) - byp);
        if (byp > 0.9999f) byp = 1.f;
        if (byp < 1e-4f) byp = 0.f;
        for (int i = 0; i < 3; i++) sW[i] += sm * ((type == i ? 1.f : 0.f) - sW[i]);
        const float r2 = res * (2.f - res);
        const float k24 = 0.7654f + (0.04f - 0.7654f) * r2;   // Butterworth 4 at RES 0
        const float k12 = 1.4142f + (0.04f - 1.4142f) * r2;
        k1 = sW[0] * k24 + (1.f - sW[0]) * k12;
        const float gT = std::tan(cal::PI * clampf(hz / kRate, 1e-5f, 0.45f));
        if (fresh) g = gT;
        const float gInc = (gT - g) * (1.f / kBlock);
        fresh = false;

        for (int i = 0; i < kBlock; i++) {
            float s = o[i] + aux * (a[i] - o[i]);
            // DC blocker
            dcY1 = s - dcX1 + dcR * dcY1;
            dcX1 = s;
            s = dcY1;
            if (dw > 0.f) {
                const float v = dg * s + cal::DRIVE_BIAS;
                const float fv = std::sqrt(1.f + v * v);
                // v / sqrt(1 + v²) with first-order antiderivative antialiasing (FM-LAB)
                const float shaped = ((v + adV) / (fv + adF) - biasOut) * dc;
                adV = v;
                adF = fv;
                dsY1 = shaped - dsX1 + dcR * dsY1;
                dsX1 = shaped;
                s += dw * (dsY1 - s);
            }
            g += gInc;
            s = filter(s);
            const float e = amp.next(sus);
            ampMid += declick * (e - ampMid);
            ampOut += declick * (ampMid - ampOut);
            float x = softVoice(s * ampOut) * gain;
            if (!gate && amp.stage == Envelope::IDLE) idle++;
            else idle = 0;
            if (stealInc > 0.f) {
                stealGain -= stealInc;
                if (stealGain <= 0.f) {   // stolen voice faded out: stop it
                    for (int j = i; j < kBlock; j++) out[j] = 0.f;
                    stop();
                    return true;
                }
                x *= stealGain;
            }
            out[i] = x;
        }
        return true;
    }

    inline float filter(float in) {
        if (byp >= 1.f) {   // open: keep the state close to the signal for a smooth return
            f1a = f2a = 0.f;
            f1b = f2b = sW[2] > 0.5f ? 0.f : in;
            return in;
        }
        float a1 = 1.f / (1.f + g * (g + k1));
        float v3 = in - f1b;
        float bp = a1 * (f1a + g * v3);
        float lp = f1b + g * bp;
        f1a = 2.f * bp - f1a;
        f1b = 2.f * lp - f1b;
        const float hp = in - k1 * bp - lp;
        a1 = 1.f / (1.f + g * (g + k2));
        v3 = lp - f2b;
        const float bp2 = a1 * (f2a + g * v3);
        const float lp2 = f2b + g * bp2;
        f2a = 2.f * bp2 - f2a;
        f2b = 2.f * lp2 - f2b;
        const float y = sW[0] * lp2 + sW[1] * lp + sW[2] * hp;
        return y + byp * (in - y);
    }
};

// Polyphony limit: before track t plays a note, if its voice is silent and maxVoices voices are
// already sounding (stolen ones not counted), steal the quietest of the others.
inline void limitVoices(Voice* voice, int n, int t, int maxVoices) {
    if (voice[t].sounding() && !voice[t].stealing()) return;   // the track's own voice: no new voice
    int count = 0, victim = -1;
    float best = 0.f;
    for (int i = 0; i < n; i++) {
        if (i == t || !voice[i].sounding() || voice[i].stealing()) continue;
        count++;
        const float sc = voice[i].stealScore();
        if (victim < 0 || sc < best) { victim = i; best = sc; }
    }
    if (count >= maxVoices && victim >= 0) voice[victim].steal();
}

}  // namespace stw
