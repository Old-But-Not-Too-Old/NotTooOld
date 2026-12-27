// LiveDesk - one looper: first take (free, or on the beats of the clock), playback from -2x to 2x,
// overdub with feedback, stop, clear. 16-bit storage (+-10 V), stereo or mono.
//   - seam: the recording goes on for a moment after the end; this tail is mixed into the start of
//     the loop, once (equal power): the loop closes without a hole and costs nothing afterwards
//   - quantized: starts and ends wait for the next beat / bar; a press up to kGrace late counts as on
//     time (the start is taken from a short memory of the input, the end from the frames counted)
//   - at 1x a loop recorded on the clock follows it: small errors by a tiny change of speed over the
//     next turn, large ones (tempo changed) by a jump with a short crossfade
// Memory: alloc() only, never in process(). No Rack dependency (tests/LiveDeskAudio_test.cpp).
// Spec: docs/Specs/LiveDesk_Specs.md section 6.
#pragma once
#include "HoldFxDsp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace ldk {

enum LoopState { LS_EMPTY, LS_REC, LS_PLAY, LS_DUB, LS_STOP };

constexpr float kLoopMax = 180.f;      // longest loop, seconds
constexpr float kSeamMax = 2.f;        // longest seam, seconds (stored after the loop)
constexpr float kGrace = 0.15f;        // seconds
constexpr float kStoreV = 10.f;

inline int16_t toStore(float v) {
    v = holdfx::softClip(v, 8.f);      // transparent below 8 V, never above 12 V
    v = (v < -kStoreV ? -kStoreV : v > kStoreV ? kStoreV : v) * (32767.f / kStoreV);
    return (int16_t)(int)(v >= 0.f ? v + 0.5f : v - 0.5f);
}

struct Looper {
    enum Pending { P_NONE, P_REC, P_END, P_RESUME };

    std::unique_ptr<int16_t[]> buf[2];
    int chans = 1;                     // 2: stereo
    int cap = 0;                       // longest loop, frames (0: no memory, the looper does nothing)
    int extra = 0;                     // frames after cap, for the seam
    float fs = 48000.f;

    // memory of the input, for a take started a little late
    static constexpr int RING = 16384;
    std::unique_ptr<int16_t[]> ring;
    int ringW = 0;

    int state = LS_EMPTY;
    int pending = P_NONE;
    int len = 0;                       // frames
    int w = 0;                         // frames written since the start of the take (seam included)
    int filled = 0, fillEnd = 0, fillFrom = 0;    // start of the take copied from the ring
    int baked = 0, seam = 0;           // seam: frames done / to do
    int64_t pos = 0;                   // 32.32
    int64_t inc = (int64_t)1 << 32, trim = 0;
    float speed = 1.f, speedTo = 1.f, feedback = 1.f, seamSeconds = 0.02f;
    float env = 0.f, dub = 0.f;        // output and overdub gains, ramped
    int64_t pos2 = 0;                  // second reader during a jump
    float xf = 1.f;
    bool fadingOut = false;            // cleared: the end of the sound
    // clock
    int beats = 0, beatCount = 0;      // length in beats (0: free loop)
    bool synced = false;
    bool onGrid = false;               // take started on a line of the grid
    int beatsNow = 0;                  // beats since the start of the take
    int takeBeats = 0, takeMark = 0;   // same, and frames, at the last line of the grid
    float sinceStart = 1e9f;           // seconds since the loop last passed its start (LED)

    // Allocates seconds of loop at rate, less if memory is short. Not from process().
    void alloc(float rate, bool stereo, float seconds) {
        fs = rate;
        chans = stereo ? 2 : 1;
        cap = extra = 0;
        buf[0].reset(); buf[1].reset(); ring.reset();
        clearNow();
        ring.reset(new (std::nothrow) int16_t[RING * chans]);
        if (!ring) return;
        std::memset(ring.get(), 0, sizeof(int16_t) * RING * chans);
        const int tail = (int)(kSeamMax * rate) + 64;
        const int step = (int)(30.f * rate);                     // memory short: 150 s, 120 s, 90 s, 60 s, then halves
        for (int n = (int)(seconds * rate); n >= (int)rate; n = n >= 3 * step ? n - step : n / 2) {
            buf[0].reset(new (std::nothrow) int16_t[n + tail]);
            if (stereo && buf[0]) buf[1].reset(new (std::nothrow) int16_t[n + tail]);
            if (buf[0] && (!stereo || buf[1])) { cap = n; extra = tail; return; }
            buf[0].reset(); buf[1].reset();
        }
    }
    void clearNow() {
        state = LS_EMPTY;
        pending = P_NONE;
        len = w = filled = fillEnd = baked = seam = 0;
        pos = trim = 0;
        env = dub = 0.f;
        xf = 1.f;
        fadingOut = synced = false;
        beats = beatCount = 0;
    }

    // ------------------------------------------------------------ commands (control rate)
    // quantized: wait for the grid; late: frames since the last line of the grid, -1: none yet
    void command(int to, bool quantized, int late) {
        if (!cap) return;
        const bool onTime = late >= 0 && late <= (int)(kGrace * fs) && late < RING / 2;
        switch (to) {
            case LS_REC:
                if (state != LS_EMPTY) break;
                if (pending == P_REC) pending = P_NONE;          // second press: cancelled
                else if (!quantized) startTake(0, false);
                else if (onTime) startTake(late, true);
                else pending = P_REC;
                break;
            case LS_PLAY:
                if (state == LS_REC) {
                    if (pending == P_END) { pending = P_NONE; break; }
                    if (!quantized) endTake(w, 0);
                    else if (onTime && takeBeats > 0 && w - takeMark == late) endTake(takeMark, takeBeats);
                    else pending = P_END;
                } else if (state == LS_STOP) {
                    if (pending == P_RESUME) { pending = P_NONE; break; }
                    if (!quantized) resume(0, false);
                    else if (onTime) resume(late, true);
                    else pending = P_RESUME;
                } else if (state == LS_DUB) {
                    state = LS_PLAY;
                }
                break;
            case LS_DUB:
                if (state == LS_PLAY) state = LS_DUB;
                break;
            case LS_STOP:
                pending = P_NONE;
                if (state == LS_REC) {                           // take kept, up to the last line if there is one
                    if (takeBeats > 0) endTake(takeMark, takeBeats);
                    else endTake(w, 0);
                    env = 0.f;
                }
                if (state != LS_EMPTY) state = LS_STOP;
                break;
            default:                                             // clear, with a short fade
                if (env > 0.f && len > 0) { state = LS_EMPTY; pending = P_NONE; fadingOut = true; }
                else clearNow();
                break;
        }
    }

    // a beat of the clock, before the frame that falls on it; line: also a line of the grid (beat or bar)
    void onBeat(bool line) {
        if (state == LS_REC) {
            if (!line) { beatsNow++; return; }
            takeMark = w;
            takeBeats = onGrid ? ++beatsNow : 0;
            if (pending == P_END) endTake(takeMark, takeBeats);
            return;
        }
        if (pending == P_REC && line) { startTake(0, true); return; }
        if (pending == P_RESUME && line) { resume(0, true); return; }
        if (!synced || beats <= 0 || (state != LS_PLAY && state != LS_DUB)) return;
        if (++beatCount < beats) return;
        beatCount = 0;                                           // the loop should be at its start now
        trim = 0;
        if (speed != 1.f || speedTo != 1.f) return;
        double e = (double)pos / 4294967296.0;                   // frames ahead of the clock
        if (e > 0.5 * len) e -= len;
        if (std::fabs(e) > 0.03 * fs) jump(0);
        else if (std::fabs(e) > 0.0005 * fs) {
            double t = -e / len;
            t = t < -0.01 ? -0.01 : t > 0.01 ? 0.01 : t;
            trim = (int64_t)(t * 4294967296.0);
        } else {
            wholeFrame();
        }
    }
    // RESET: the next beat is the start of every loop that follows the clock
    void onReset() { if (beats > 0) beatCount = beats - 1; }

    // back to whole frames (no interpolation): at most half a sample, not heard
    void wholeFrame() {
        pos = (pos + ((int64_t)1 << 31)) >> 32 << 32;
        if (pos >= (int64_t)len << 32) pos = 0;
    }
    void startTake(int late, bool grid) {
        clearNow();
        state = LS_REC;
        fillFrom = (ringW - late + RING) & (RING - 1);
        fillEnd = late;
        w = late;
        onGrid = grid;
        beatsNow = takeBeats = takeMark = 0;
    }
    void fill(int n) {
        for (; n > 0 && filled < fillEnd; n--, filled++)
            for (int c = 0; c < chans; c++) buf[c][filled] = ring[((fillFrom + filled) & (RING - 1)) * chans + c];
    }
    void endTake(int length, int inBeats) {
        fill(fillEnd);
        pending = P_NONE;
        len = std::min(std::max(length, 64), cap);
        for (; w < len; w++) for (int c = 0; c < chans; c++) buf[c][w] = 0;      // shorter than 64 frames
        beats = inBeats;
        synced = inBeats > 0;
        beatCount = 0;
        seam = std::min(std::min((int)(seamSeconds * fs), len / 2), extra);
        baked = 0;
        pos = (int64_t)((w - len) % len) << 32;
        trim = 0;
        env = dub = 0.f;
        state = LS_PLAY;
        sinceStart = 0.f;
    }
    void resume(int late, bool onClock) {
        pending = P_NONE;
        state = LS_PLAY;
        pos = (int64_t)(late % len) << 32;
        trim = 0;
        synced = onClock && beats > 0;
        beatCount = 0;
        sinceStart = 0.f;
    }
    void jump(int frame) {
        pos2 = pos;
        xf = 0.f;
        pos = (int64_t)frame << 32;
        sinceStart = 0.f;
    }

    // speed and feedback, once per control tick
    void control(float speedKnob, float fb, float seamS, float dt) {
        speedTo = speedKnob;
        feedback = fb;
        seamSeconds = seamS;
        if (speed != speedTo) {                                  // ~20 ms glide
            trim = 0;
            speed += (speedTo - speed) * std::min(1.f, dt / 0.02f);
            if (std::fabs(speed - speedTo) < 0.002f) speed = speedTo;
            inc = (int64_t)((double)speed * 4294967296.0);
            if (speed == 1.f && len > 0) wholeFrame();
        }
        sinceStart += dt;
    }

    // ------------------------------------------------------------ audio
    bool silent() const { return state == LS_EMPTY && !fadingOut; }

    inline float read(int c, int64_t p) const {
        const int i = (int)(p >> 32);
        const uint32_t f = (uint32_t)p;
        const int16_t* b = buf[c].get();
        const float k = kStoreV / 32767.f;
        if (f == 0) return b[i] * k;
        const int i1 = i + 1 < len ? i + 1 : 0, i2 = i1 + 1 < len ? i1 + 1 : 0, i0 = i > 0 ? i - 1 : len - 1;
        const float x = f * (1.f / 4294967296.f);
        const float y0 = b[i0], y1 = b[i], y2 = b[i1], y3 = b[i2];
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return (((c3 * x + c2) * x + c1) * x + y1) * k;
    }
    inline bool advance(int64_t& p) const {                      // true when the start is passed
        const int64_t end = (int64_t)len << 32;
        p += inc + trim;
        if (p >= end) { p -= end; if (p >= end) p = 0; return true; }
        if (p < 0) { p += end; if (p < 0) p = 0; return true; }
        return false;
    }

    // one frame: input x (chans values), loop alone in y
    inline void process(const float* x, float* y) {
        y[0] = y[1] = 0.f;
        if (!cap) return;
        int16_t s[2];
        for (int c = 0; c < chans; c++) {
            s[c] = toStore(x[c]);
            ring[ringW * chans + c] = s[c];
        }
        ringW = (ringW + 1) & (RING - 1);
        if (state == LS_EMPTY && !fadingOut) return;

        if (state == LS_REC) {
            fill(8);
            for (int c = 0; c < chans; c++) buf[c][w] = s[c];
            if (++w >= cap) {                                    // longest loop: ends by itself
                if (takeBeats > 0) endTake(takeMark, takeBeats);
                else endTake(w, 0);
            }
            return;
        }
        // seam: the tail goes on being recorded, and is mixed into the start as it comes
        if (baked < seam) {
            if (w < len + seam) {
                for (int c = 0; c < chans; c++) buf[c][w] = s[c];
                w++;
            }
            for (int n = 0; n < 64 && baked < seam && baked < w - len; n++, baked++) {
                const float t = (baked + 0.5f) / seam, a = t * t * (3.f - 2.f * t);
                const float in = std::sqrt(a), out = std::sqrt(1.f - a);
                for (int c = 0; c < chans; c++)
                    buf[c][baked] = toStore((buf[c][baked] * in + buf[c][len + baked] * out) * (kStoreV / 32767.f));
            }
        }
        // output gain: 3 ms in, 12 ms out; a loop stopped by SPEED is silent
        // (a take ended late: the start is mixed first, in 2-3 ms at most)
        const bool ready = baked >= std::min(seam, w - len);
        const bool on = (state == LS_PLAY || state == LS_DUB) && std::fabs(speed) > 0.005f;
        if (on) { if (ready && env < 1.f) env = std::min(1.f, env + 333.f / fs); }
        else if (env > 0.f) {
            env -= 83.f / fs;
            if (env <= 0.f) {
                env = 0.f;
                if (fadingOut) { clearNow(); return; }
                if (state == LS_STOP) { pos = 0; dub = 0.f; }
            }
        }
        if (env <= 0.f && !on) return;

        for (int c = 0; c < chans; c++) y[c] = read(c, pos);
        if (xf < 1.f) {
            for (int c = 0; c < chans; c++) y[c] = y[c] * xf + read(c, pos2) * (1.f - xf);
            advance(pos2);
            xf += 200.f / fs;                                    // 5 ms
        }
        for (int c = 0; c < chans; c++) y[c] *= env;

        const int from = (int)(pos >> 32);
        if (advance(pos)) sinceStart = 0.f;
        // overdub: each frame of the loop is rewritten once per turn, when the reader leaves it
        const float to = state == LS_DUB ? 1.f : 0.f;
        if (dub != to) dub = to > dub ? std::min(1.f, dub + 200.f / fs) : std::max(0.f, dub - 200.f / fs);
        if (dub > 0.f) {
            const int dest = (int)(pos >> 32), dir = inc + trim >= 0 ? 1 : -1;
            const float keep = (1.f - (1.f - feedback) * dub) * (kStoreV / 32767.f);
            for (int j = from, n = 0; j != dest && n < 4; n++) {
                for (int c = 0; c < chans; c++) buf[c][j] = toStore(buf[c][j] * keep + x[c] * dub);
                j += dir;
                if (j >= len) j = 0;
                else if (j < 0) j = len - 1;
            }
        }
    }
};

}  // namespace ldk
