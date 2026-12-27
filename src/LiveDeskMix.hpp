// LiveDesk - the sound: eight channels (gain, looper, filter, EQ, mute / solo, fader, pan), three stereo
// sends before or after the fader, HoldFX effects on the channels chosen (the others join after them); one clock for the loops, the LFOs
// and the effects.
//   in -> GAIN -> looper -> MIX (input / loop) -> filter -> EQ -> mute, solo -> fader -> pan -> effects -> MAIN
//                                                                  |-> sends (PRE)        |-> sends (POST)
// (menu: filter between GAIN and the looper; DUCK: the other channels are lowered after the EQ)
// each output: level -> low cut, high cut (MAIN: tilt, bass in mono) -> limiter (LiveDeskMaster.hpp)
// No Rack dependency (tests/LiveDeskAudio_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md sections 3, 8.
#pragma once
#include "HoldFxDsp.hpp"
#include "LiveDeskControl.hpp"
#include "LiveDeskEq.hpp"
#include "LiveDeskFilter.hpp"
#include "LiveDeskLoop.hpp"
#include "LiveDeskMaster.hpp"

namespace ldk {

constexpr int kBlock = 32;             // frames between two control ticks
constexpr int kAux = 3;
constexpr float kFxLimitV = 20.f;      // inside the effects; the output limiter comes after the master level

// a gain that glides: ~10 ms smoothing at the control rate, straight line between two ticks
struct Ramp {
    float v = 0.f, step = 0.f, goal = 0.f;
    void set(float target, float k) {
        v = goal;
        goal += (target - goal) * k;
        if (std::fabs(target - goal) < 1e-5f) goal = target;
        step = (goal - v) * (1.f / kBlock);
    }
    inline float next() { return v += step; }
    bool idle() const { return v == 0.f && goal == 0.f; }
};

struct Desk {
    struct Channel {
        Looper loop;
        Filter filter;
        Eq eq;
        Ramp gain, mixIn, mixLoop, mainL, mainR, wet, duck, auxL[kAux], auxR[kAux];
        bool ducked = false;
        Channel() { duck.v = duck.goal = 1.f; }
        bool on = false;               // input patched or loop not empty: computed
        bool aux[kAux] = {};
        // laws with pow() or cos(): computed again only when the setting moves
        float seamKnob = -1.f, seam = 0.f, panKnob = -9.f, pl = 0.f, pr = 0.f;
        float peak = 0.f;              // after the fader, decaying
    };
    Channel ch[kCh];
    Ramp master, auxLevel[kAux];
    Output output[kAux + 1];           // AUX1-3, MAIN
    Room room;
    Ducker ducker;
    int duckSource = -1;               // -1: DUCK off
    float fs = 0.f;

    holdfx::Engine fx;                 // its clock is a copy of this one
    float fadeKnob = -1.f;
    bool filterPre = false;            // copy of Control::filterPre
    holdfx::Clock clock;
    int sinceBeat = -1, sinceBar = -1; // frames since the last one, -1: none yet
    bool clockHigh = false, resetHigh = false;
    int tapsSeen = 0;

    // Not from process(): allocates the loops. seconds: tests only
    void setSampleRate(float rate, float seconds = kLoopMax) {
        clock.setSampleRate(rate);
        fs = rate;
        // the memory is that of kLoopMax at 48 kHz up to 96 kHz (MetaModule: at every rate)
#if defined(METAMODULE)
        const float most = 48000.f;
#else
        const float most = 96000.f;
#endif
        if (rate > most) seconds *= most / rate;
        fx.limitV = kFxLimitV;
        fx.setSampleRate(rate);                                  // first: a few MB, the loops take what is left
        fadeKnob = -1.f;
        for (int i = 0; i < kCh; i++) {
            ch[i].loop.alloc(rate, i < kStereo, seconds);
            ch[i].eq.init(rate);
            ch[i].filter.init(rate);
        }
        for (int o = 0; o <= kAux; o++) output[o].init(rate, o == kAux);
        room.init(rate);
        sinceBeat = sinceBar = -1;
    }
    float loopSeconds(int i) const { return fs > 0.f ? ch[i].loop.cap / fs : 0.f; }

    int quant = Q_AUTO;                // copy of Control::loopQuant
    bool quantized() const { return quant == Q_AUTO ? clock.external : quant != Q_FREE; }
    bool onBars() const { return quant == Q_AUTO || quant == Q_BAR; }
    // frames already played since the last line of the grid, -1: none yet
    int late() const { const int s = onBars() ? sinceBar : sinceBeat; return s < 0 ? -1 : s + 1; }

    // ------------------------------------------------------------ control tick: commands, gains
    // in: true when the input of the channel is patched
    void control(Control& c, const bool* in) {
        const float dt = kBlock / fs;
        for (; tapsSeen != c.taps; tapsSeen++) clock.tap();
        c.bpm = (float)clock.bpm();
        quant = c.loopQuant;
        c.grid = quantized();
        c.beat = (clock.lastTick >> 2) & 3;
        c.beatsLeft = c.grid && onBars() ? 4 - c.beat : 0;
        filterPre = c.filterPre;
        const float peakDecay = std::exp(-dt / 0.25f);
        const float k = std::min(1.f, dt / 0.01f);
        const float* m1 = c.val.v[G_MST1];
        const float* m2 = c.val.v[G_MST2];
        const float* m3 = c.val.v[G_MST3];
        duckSource = m1[MC_DUCK] >= 0.5f ? pick(m1[MC_SOURCE], kCh) : -1;
        if (duckSource >= 0 || ducker.env > 0.f)
            c.duckGain = ducker.control(duckSource >= 0, duckSource >= 0 && c.audible(duckSource), m2[MC_DEPTH], duckRelease(m3[MC_RELEASE]), dt);
        else c.duckGain = 1.f;
        for (int i = 0; i < kCh; i++) {
            Channel& h = ch[i];
            Looper& l = h.loop;
            if (c.loopCmd[i] >= 0) {
                if (c.loopCmd[i] == LS_REC && !l.cap) c.message("NO MEMORY FOR THIS LOOP");
                l.command(c.loopCmd[i], quantized(), late());
                c.loopCmd[i] = -1;
            }
            if (h.seamKnob != c.val.v[G_SEAM][i]) h.seam = seamSeconds(h.seamKnob = c.val.v[G_SEAM][i]);
            l.control(loopSpeed(c.val.v[G_SPEED][i]), c.val.v[G_FDBK][i], h.seam, dt);
            // state for the screen and the LEDs
            c.loop[i] = l.state;
            c.loopPending[i] = l.pending;
            c.loopLen[i] = (l.state == LS_REC ? l.w : l.len) / fs;
            c.loopPos[i] = (float)(l.pos >> 32) / fs;
            c.loopMax[i] = l.cap / fs;
            c.sinceStart[i] = l.sinceStart;

            const bool wasOn = h.on;
            h.on = in[i] || !l.silent();
            h.peak *= peakDecay;
            c.level[i] = h.peak;
            if (!h.on && !wasOn) continue;
            const float mix = c.val.v[G_MIX][i];
            h.gain.set(inputGain(c.val.v[G_GAIN][i]), k);
            h.mixIn.set(ldk::mixIn(mix), k);
            h.mixLoop.set(ldk::mixLoop(mix), k);
            h.filter.set(cutOctaves(c.liveValue(G_CUT, i)), c.val.v[G_RES][i], pick(c.val.v[G_TYPE][i], kFilterTypes), k, kBlock);
            h.eq.set(eqDb(c.liveValue(G_LOW, i)), eqDb(c.liveValue(G_MID, i)), eqDb(c.liveValue(G_HIGH, i)), k, kBlock);
            h.duck.set(i == duckSource ? 1.f : c.duckGain, 1.f);
            h.ducked = h.duck.v != 1.f || h.duck.goal != 1.f;
            const float a = c.audible(i) ? 1.f : 0.f;
            const float f = a * faderGain(c.liveValue(G_VOL, i));
            const float pan = bipolar(c.liveValue(G_PAN, i));
            if (i < kStereo) { h.pl = std::min(1.f, 1.f - pan); h.pr = std::min(1.f, 1.f + pan); }   // balance
            else if (pan != h.panKnob) {                                                             // constant power
                const float x = (pan + 1.f) * 0.78539816f;
                h.pl = std::cos(x);
                h.pr = std::sin(x);
                h.panKnob = pan;
            }
            const float pl = h.pl, pr = h.pr;
            h.mainL.set(f * pl, k);
            h.mainR.set(f * pr, k);
            h.wet.set(c.fxTrack[i] ? 1.f : 0.f, k);
            for (int s = 0; s < kAux; s++) {
                const float g = sendGain(c.liveValue(G_AUX1 + s, i));
                const float pre = i < kStereo ? a : 0.70710678f * a;      // as the pan law at the centre
                h.auxL[s].set(g * (c.auxPost[s] ? f * pl : pre), k);
                h.auxR[s].set(g * (c.auxPost[s] ? f * pr : pre), k);
                h.aux[s] = !h.auxL[s].idle() || !h.auxR[s].idle();
            }
        }
        master.set(sendGain(m3[MC_MAIN]), k);
        for (int s = 0; s < kAux; s++) auxLevel[s].set(sendGain(m3[MC_AUX1 + s]), k);
        for (int o = 0; o <= kAux; o++) {
            Output& q = output[o];
            q.control(m1[MC_AUX1 + o], m2[MC_AUX1 + o], limitVolts(m1[MC_LIMIT]), k, kBlock);
            q.peak *= peakDecay;
            c.outLevel[o] = q.peak;
            c.limited[o] = q.reduction();
        }
        room.control(m3[MC_TILT], m2[MC_MONO], k, kBlock);
        c.mainLevel = output[kAux].peak;
        controlEffects(c);
    }

    // buttons and knobs of the effects -> HoldFX, and their state for the screen and the LEDs
    void controlEffects(Control& c) {
        const float* a = c.val.v[G_FX1];
        const float* b = c.val.v[G_FX2];
        holdfx::Params& p = fx.p;
        p.rollLen = pick(a[0], holdfx::NUM_ROLL_DIV);
        p.rollPitch = 0.5f * (pick(b[0], 17) - 8);
        p.tapeTime = a[1];
        p.tapeSpeed = 2.f * b[1] - 1.f;
        p.gateDiv = pick(a[2], holdfx::NUM_GATE_DIV);
        p.gateShape = b[2];
        p.drive = a[3];
        p.driveTone = b[3];
        p.crushRate = a[4];
        p.crushBits = b[4];
        p.filterFreq = 2.f * a[5] - 1.f;
        p.filterReso = b[5];
        p.delayTime = pick(a[6], holdfx::NUM_DELAY_DIV);
        p.delayFdbk = b[6];
        p.eqLow = bipolar(a[7]) * holdfx::cal::EQ_DB;
        p.eqHigh = bipolar(b[7]) * holdfx::cal::EQ_DB;
        p.mix = c.val.v[G_FXG][FG_MIX];
        if (fadeKnob != c.val.v[G_FXG][FG_FADE]) fx.ctl.setFade(holdfx::fadeSeconds(fadeKnob = c.val.v[G_FXG][FG_FADE]));
        fx.ctl.quant = c.quant;                                  // LATCH is done by Control
        for (int i = 0; i < kFx; i++) {
            const bool want = i == holdfx::FREEZE ? c.freeze : c.fxOn(i);
            if (want && !fx.ctl.st[i].pad && !fx.ok) c.message("NO MEMORY FOR THE EFFECTS");
            fx.ctl.setPad(i, want);
        }
        fx.ctl.updateDemand();
        for (int i = 0; i < kFx; i++) {
            const holdfx::Control::State& s = fx.ctl.st[i];
            c.fxPending[i] = fx.ok && s.pending;
            c.fxTail[i] = fx.ok && !s.demand && (s.env > 0.f || (i == holdfx::DELAY && fx.tailActive()));
        }
    }

    // ------------------------------------------------------------ one frame
    static inline bool edge(bool& high, float v) {
        if (high) { if (v < 0.5f) high = false; return false; }
        if (v >= 1.f) { high = true; return true; }
        return false;
    }
    void clockFrame(float clockV, float resetV) {
        if (edge(resetHigh, resetV)) restartBar();
        if (edge(clockHigh, clockV) && clock.external) {
            const bool first = clock.sinceEdge > 0.75 * fs * holdfx::Clock::sixteenthsPerPulse(clock.resolution);   // the clock starts: this is beat 1
            clock.edge();
            if (first) restartBar();
        }
        if (sinceBeat >= 0) sinceBeat++;
        if (sinceBar >= 0) sinceBar++;
        fx.ctl.clock.pos = clock.pos;                            // the engine steps its own copy: same ticks
        fx.ctl.clock.lastTick = clock.lastTick;
        fx.ctl.clock.inc = clock.inc;
        fx.ctl.clock.p16 = clock.p16;
        if (!clock.step() || (clock.lastTick & 3)) return;
        const bool bar = (clock.lastTick & 15) == 0;
        sinceBeat = 0;
        if (bar) sinceBar = 0;
        for (int i = 0; i < kCh; i++) ch[i].loop.onBeat(bar || !onBars());
    }
    void restartBar() {
        const bool justNow = sinceBar >= 0 && sinceBar < 0.02f * fs;   // RESET just after the clock pulse of beat 1
        if (justNow) return;
        clock.pos = 0.0;
        clock.lastTick = 63;                                     // the next step is a tick: beat 1
        for (int i = 0; i < kCh; i++) ch[i].loop.onReset();
    }

    // in: volts, [channel][L R] (mono channels: L); out: main L R, AUX1 L R, AUX2 L R, AUX3 L R
    void process(const float in[kCh][2], float clockV, float resetV, float* out) {
        clockFrame(clockV, resetV);
        float bus[2 + 2 * kAux] = {}, dryL = 0.f, dryR = 0.f;    // dry: channels around the effects
        for (int i = 0; i < kCh; i++) {
            Channel& h = ch[i];
            if (!h.on) continue;
            const bool st = i < kStereo;
            const float g = h.gain.next(), mi = h.mixIn.next(), ml = h.mixLoop.next();
            float x[2], y[2];
            for (int c = 0; c < 2; c++) {
                const float v = in[i][c];
                x[c] = v > -24.f ? (v < 24.f ? v : 24.f) * g : v <= -24.f ? -24.f * g : 0.f;     // 0: not a number
            }
            if (filterPre && h.filter.on) h.filter.process(x, st ? 2 : 1);
            h.loop.process(x, y);
            float e[2] = {x[0] * mi + y[0] * ml, x[1] * mi + y[1] * ml};
            if (!filterPre && h.filter.on) h.filter.process(e, st ? 2 : 1);
            h.eq.process(e, st ? 2 : 1);
            if (i == duckSource) ducker.peak = std::max(ducker.peak, std::max(std::fabs(e[0]), st ? std::fabs(e[1]) : 0.f));
            if (h.ducked) {
                const float d = h.duck.next();
                e[0] *= d;
                e[1] *= d;
            }
            const float l = e[0], r = st ? e[1] : l;
            const float ol = l * h.mainL.next(), or_ = r * h.mainR.next();
            const float wet = h.wet.next();
            bus[0] += ol * wet;
            bus[1] += or_ * wet;
            dryL += ol * (1.f - wet);
            dryR += or_ * (1.f - wet);
            for (int s = 0; s < kAux; s++) {
                if (!h.aux[s]) continue;
                bus[2 + 2 * s] += l * h.auxL[s].next();
                bus[3 + 2 * s] += r * h.auxR[s].next();
            }
            const float p = std::max(std::fabs(ol), std::fabs(or_));
            if (p > h.peak) h.peak = p;
        }
        fx.process(bus[0], bus[1]);
        const float m = master.next();
        bus[0] = (bus[0] + dryL) * m;
        bus[1] = (bus[1] + dryR) * m;
        output[kAux].filters(bus);
        room.process(bus);
        output[kAux].limit(bus);
        for (int s = 0; s < kAux; s++) {
            const float a = auxLevel[s].next();
            bus[2 + 2 * s] *= a;
            bus[3 + 2 * s] *= a;
            output[s].filters(bus + 2 + 2 * s);
            output[s].limit(bus + 2 + 2 * s);
        }
        // the ceiling is at most LIMIT_V: a last guard, transparent
        for (int o = 0; o < 2 + 2 * kAux; o++) out[o] = holdfx::softClip(bus[o], holdfx::cal::LIMIT_V);
    }
};

}  // namespace ldk
