// Transport shared by SeqFM, SeqTwine, SeqSampler and SeqTracker: the same CLK, RST and RUN inputs
// and outputs, with the same rules, so that each one plays alone or follows another one (or Tape 8,
// or any clock). Times in base steps (sixteenth notes). No Rack dependency (tests/SeqClock.inc).
//   - CLK unplugged: internal tempo. Plugged: the pulses give the position and the tempo; the
//     playback waits for the first pulse after a start, and never goes past the next pulse;
//   - RUN: a rising edge starts, a falling edge stops; between edges PLAY still works;
//   - RST: back to step 1 (when following a clock: played at the next pulse);
//   - RUN and RST both plugged: RUN pauses and goes on from the same place, only RST rewinds. This is
//     what Tape 8 sends: a pause without RST, RST at each start.
//   - PATTERN: 1 V to 8 V = pattern 1 to 8 for all the tracks. A new value starts it at once from step 1
//     (when following a clock: at the next pulse), and every start or RST puts that pattern back; in
//     between, the patterns are free. Other voltages: no order.
// All the masters send RST and CLK on the same sample or RST just before.
#pragma once
#include <cmath>

namespace seqclock {

constexpr double kTogether = 0.002;     // s: a pulse this long before a start belongs to it

// ------------------------------------------------------------------ external clock
struct Follower {
    bool ext = false;           // CLK plugged
    bool armed = false;         // started, waits for the first pulse
    int res = 0;                // CLK input: 0 one pulse per sixteenth note, 1 24 PPQN
    long pulses = 0;            // pulses since the start
    double period = 0.0;        // seconds between pulses (0 = not known)
    double since = 1e9;         // seconds since the last pulse
    bool broken = false;        // the interval that ends at the next pulse holds a stop or a pause
    bool longer = false;        // the last interval was much longer than the others

    double pulseSteps() const { return res ? 1.0 / 6.0 : 1.0; }
    double stepSeconds(int bpm) const { return ext && period > 0.0 ? period / pulseSteps() : 15.0 / bpm; }
    void count(double t) { pulses = (long)std::floor(t / pulseSteps() + 1e-7); }
    void setRes(int r, double t) {
        if (r == res) return;
        res = r;
        period = 0.0;
        count(t);
    }
    // cable plugged or removed: the playback goes on from where it is
    void setExternal(bool on, double t) {
        if (on == ext) return;
        ext = on;
        armed = false;
        period = 0.0;
        if (on) count(t);
    }
    void start(double& t) {
        armed = ext;
        pulses = 0;
        broken = true;
        if (armed && since < kTogether) pulse(t);
    }
    void resume(double& t) {
        broken = true;
        if (ext && since < kTogether) pulse(t);
    }
    void clockIn(double& t, bool running) {
        // the tempo: not from an interval with a pause in it (one long interval is ignored, two in
        // a row are a new tempo)
        const bool jump = period > 0.0 && since > 2.5 * period && !longer;
        if (since < 4.0 && !jump && !(broken && period > 0.0)) period = since;
        longer = jump;
        broken = false;
        since = 0.0;
        if (running) pulse(t);
    }
    void pulse(double& t) {
        if (armed) { armed = false; pulses = 0; }
        else pulses++;
        const double x = pulses * pulseSteps();
        if (t < x) t = x;
    }
    // advance allowed from t: never past the next pulse
    double limit(double t, double step) const {
        if (!ext) return step;
        const double lim = (pulses + 1) * pulseSteps() - 1e-4;
        return t + step <= lim ? step : t < lim ? lim - t : 0.0;
    }
};

// ------------------------------------------------------------------ inputs
struct Edge {
    bool known = false, high = false;   // the first value read is not an edge
    bool process(float v) {
        const bool was = high || !known;
        high = high ? v > 0.1f : v >= 1.f;
        known = true;
        return high && !was;
    }
};

inline int patternOf(float v) {                 // 1 to 8, 0 = no order
    const int n = (int)std::floor(v + 0.5f);
    return n >= 1 && n <= 8 && std::fabs(v - n) < 0.3f ? n : 0;
}

// S: a sequencer with running, paused, start(), stop(), pause(), resume(), reset(), setExternal(),
// clockIn() and allTo(pattern from 0). One call per sample, before the sequencer; true: the playback went back to step 1.
struct Transport {
    Edge clk, rst;
    bool runSeen = false, runWas = false;
    int pattern = 0;                    // PATTERN input: the one asked for, 0 = none
    template <class S>
    void start(S& seq) {
        if (pattern) seq.allTo(pattern - 1);
        seq.start();
    }
    template <class S>
    void reset(S& seq) {
        if (pattern) seq.allTo(pattern - 1);
        seq.reset();
    }
    template <class S>
    bool process(S& seq, bool toggle, bool runOn, float run, bool rstOn, float rstV, bool clkOn, float clkV,
                 bool patOn = false, float patV = 0.f) {
        bool rewound = false;
        seq.setExternal(clkOn);
        const int asked = patOn ? patternOf(patV) : 0;
        const bool change = asked && asked != pattern;
        pattern = asked;
        if (toggle) {                                   // PLAY button, arrow of the controller
            if (seq.running) seq.stop();
            else { start(seq); rewound = true; }
        }
        if (runOn) {
            const bool high = runWas && runSeen ? run > 0.1f : run >= 1.f;
            if (!runSeen || high != runWas) {
                if (high && !seq.running) {
                    if (rstOn && seq.paused) seq.resume();
                    else { start(seq); rewound = true; }
                } else if (!high && seq.running) {
                    if (rstOn) seq.pause();
                    else seq.stop();
                }
            }
            runWas = high;
        }
        runSeen = runOn;
        if (rst.process(rstV) || (change && !rewound)) { reset(seq); rewound = true; }
        if (clk.process(clkV)) seq.clockIn();
        return rewound;
    }
};

// ------------------------------------------------------------------ clock output
// Pulses per base step of the CLK output: 1/16, 1/8, 1/4, 24 PPQN, 48 PPQN
constexpr int kOutRates = 5;
inline double outRate(int i) {
    static const double t[kOutRates] = {1.0, 0.5, 0.25, 6.0, 12.0};
    return t[i < 0 || i >= kOutRates ? 0 : i];
}
// Every pulse is sent, even when the position jumps (tempo of the master going up): a sequencer that
// counts them stays in place.
struct ClockOut {
    long sent = -1;
    double rate = 0.0;
    float high = 0.f, low = 0.f;        // s left
    void restart() {                    // back to step 1: a new edge, even in the middle of a pulse
        sent = -1;
        low = high > 0.f ? 1e-9f : 0.f;
        high = 0.f;
    }
    bool process(bool playing, double t, double pps, double stepSeconds, float dt) {
        bool gap = false;
        if (high > 0.f) { high -= dt; if (high <= 0.f) { low = 0.0005f; gap = true; } }
        else if (low > 0.f) { low -= dt; gap = true; }
        if (playing) {
            const long i = (long)std::floor(t * pps + 1e-7);
            if (pps != rate) { if (sent >= 0) sent = i; rate = pps; }      // resolution changed: from here
            else if (i < sent || i > sent + 24) sent = i;
            if (i > sent && high <= 0.f && !gap) {
                sent++;
                const float w = i > sent ? 0.001f : (float)(0.5 * stepSeconds / pps);
                high = w < 0.005f ? w : 0.005f;
            }
        }
        return high > 0.f;
    }
};

}  // namespace seqclock
