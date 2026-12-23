// SeqSampler take recorder (SAMPLING view): mono 16-bit buffer of 30 s at 48 kHz allocated once,
// manual or threshold start (10 ms kept before the threshold), stop by hand, at a length or when
// full; input meter with clip hold; audition voice playing the trimmed region at the original pitch.
// The pool stores a take (Pool::saveReq) from this buffer, which stays untouched meanwhile
// (busy() blocks REC and CLEAR).
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md section 7.3.
#pragma once
#include "SeqSamplerParams.hpp"
#include "SeqSamplerPool.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ss {

constexpr int kTakeFrames = 30 * 48000;   // 30 s at 48 kHz (15 s at 96 kHz)
constexpr int kPreRollMax = 1024;         // >= 10 ms at 96 kHz
constexpr int kTakeBlock = 256;           // frames per block peak
constexpr int kTrimSteps = 16384;         // STRT * 128 + SFIN

struct Sampler {
    enum State { IDLE, ARMED, REC, READY };
    std::vector<int16_t> buf;
    std::vector<uint8_t> blk;   // block peaks |x| (0..255), for the screen and the grid
    int state = IDLE;
    int takeId = 0;             // changes with each new take (SAVE refuses the same take and region twice)
    int len = 0;                // frames of the take (or recorded so far)
    int stopAt = kTakeFrames;   // REC ends there
    float thr = 0.f;            // linear threshold, 0 = off
    float sr = 48000.f;
    // pre-roll ring
    float pre[kPreRollMax];
    int preLen = 480, prePos = 0, preFill = 0;
    // meter
    float meter = 0.f, meterDecay = 0.9995f;
    int clipHold = 0;
    // audition
    bool playing = false, loop = false;
    double playPos = 0.0;
    int regionA = 0, regionB = 0;    // trimmed region [a, b)
    float fadeOut = 0.f;

    Sampler() : buf(kTakeFrames), blk(kTakeFrames / kTakeBlock + 1, 0) { setRate(48000.f); }

    void setRate(float r) {
        sr = r;
        preLen = std::min(kPreRollMax, std::max(1, (int)(0.01f * r)));
        meterDecay = std::exp(-1.f / (0.3f * r));
        clear();
    }
    int capacity() const { return (int)buf.size(); }
    bool hasTake() const { return state == READY && len > 0; }
    float seconds() const { return len / sr; }

    // REC pad: starts (or arms) a take, or stops the one under way. stopFrames <= 0: until full.
    void recPress(float thrLin, int stopFrames) {
        if (state == REC) { finish(); return; }
        if (state == ARMED) { state = IDLE; len = 0; return; }
        playing = false;
        thr = thrLin;
        stopAt = stopFrames > 0 ? std::min(stopFrames, capacity()) : capacity();
        len = 0;
        takeId++;
        std::fill(blk.begin(), blk.end(), 0);
        state = thr > 0.f ? ARMED : REC;
    }
    void finish() {
        state = len >= 2 ? READY : IDLE;
        if (state == IDLE) len = 0;
    }
    void clear() {
        takeId++;
        state = IDLE;
        len = 0;
        playing = false;
        std::fill(blk.begin(), blk.end(), 0);
    }

    // trim positions (0..16383) -> region in frames
    void setRegion(int a16, int b16) {
        if (len <= 0) { regionA = regionB = 0; return; }
        int a = (int)((int64_t)a16 * len / (kTrimSteps - 1));
        int b = (int)((int64_t)b16 * len / (kTrimSteps - 1));
        a = std::min(std::max(a, 0), len - 1);
        b = std::min(std::max(b, a + 1), len);
        regionA = a;
        regionB = b;
    }

    void play(bool looping) {
        if (!hasTake()) return;
        playing = true;
        loop = looping;
        playPos = regionA;
        fadeOut = 0.f;
    }
    void stop() { playing = false; }

    void write(float x) {
        buf[len] = toInt16(x);
        const int b = len / kTakeBlock;
        const int a = std::min(255, (int)(std::fabs(x) * 255.f + 0.5f));
        if (a > blk[b]) blk[b] = (uint8_t)a;
        len++;
    }

    // one sample of input (after GAIN, about ±1); returns the audition output
    float tick(float x) {
        const float a = std::fabs(x);
        meter = a > meter ? a : meter * meterDecay;
        if (a >= 0.999f) clipHold = (int)sr;
        else if (clipHold > 0) clipHold--;
        if (state == ARMED && a >= thr) {
            // the pre-roll first, oldest sample first
            const int n = std::min(preFill, preLen);
            for (int i = 0; i < n && len < stopAt; i++) write(pre[(prePos - n + i + kPreRollMax) % kPreRollMax]);
            state = REC;
        }
        if (state == REC) {
            write(x);
            if (len >= stopAt) finish();
        }
        pre[prePos] = x;
        prePos = (prePos + 1) % kPreRollMax;
        if (preFill < preLen) preFill++;
        // audition
        if (!playing) return 0.f;
        const int i = (int)playPos;
        if (i >= regionB || i >= len) {
            if (loop && regionB > regionA) { playPos = regionA; return 0.f; }
            playing = false;
            return 0.f;
        }
        playPos += 1.0;
        return buf[i] * (1.f / 32768.f);
    }
    // position of the audition head in the take (0..1), -1 if silent
    float playHead() const { return playing && len > 0 ? (float)(playPos / len) : -1.f; }
    // peak |x| of the take between frames a and b (0..1)
    float peak(int a, int b) const {
        int m = 0;
        for (int k = a / kTakeBlock; k <= (b - 1) / kTakeBlock && k < (int)blk.size(); k++) m = std::max(m, (int)blk[k]);
        return m / 255.f;
    }
};

// Metronome of the takes: a short sine click on each beat (accent on the first beat of the bar),
// mixed into MAIN after the sampling input (never recorded, even from MAIN).
// Beats follow the sequencer while it plays, else a count started with the take (beat() is told
// the beat index by the module).
struct Metronome {
    float phase = 0.f, inc = 0.f, env = 0.f, decay = 0.f;
    long last = -1;
    void reset() { last = -1; }
    // beat index (beats since a start); a new index sounds the click
    void beat(long idx, float sr) {
        if (idx == last) return;
        last = idx;
        const bool accent = idx % 4 == 0;
        inc = (accent ? 1600.f : 1000.f) / sr;
        phase = 0.f;
        env = 1.f;
        decay = std::exp(-1.f / (0.012f * sr));   // ~ 50 ms audible
    }
    float tick() {
        if (env < 1e-4f) return 0.f;
        const float s = std::sin(6.2831853f * phase) * env;
        phase += inc;
        if (phase >= 1.f) phase -= 1.f;
        env *= decay;
        return s;
    }
};

}  // namespace ss
