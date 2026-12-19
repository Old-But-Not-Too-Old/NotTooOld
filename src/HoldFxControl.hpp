// HoldFX - control layer: clock / tap tempo, hold / latch / gate activation, quantized starts, fades.
// Pure C++11, no VCV Rack dependency (tested by tests/HoldFX_test.cpp). No allocation.
// Spec: docs/Specs/HoldFX_Specs.md (§ 1 to 3). License: GPL-3.0-or-later
#pragma once

#include <cmath>
#include <cstdint>

namespace holdfx {

enum Slot { ROLL, TAPE, GATE, DRIVE, CRUSH, FILTER, DELAY, EQ, FREEZE, NUM_SLOTS };
constexpr int NUM_PADS = 8;  // FREEZE is the 9th slot: an arrow button, no gate input

constexpr float FADE_MIN_S = 0.005f, FADE_MAX_S = 10.f;
inline float fadeSeconds(float knob) {
	return FADE_MIN_S * std::pow(FADE_MAX_S / FADE_MIN_S, knob);
}

// ------------------------------------------------------------------------------------ clock
// Position counted in sixteenth notes, modulo 64 (4 bars: every GATE division divides it).
struct Clock {
	enum Resolution { SIXTEENTH, EIGHTH, QUARTER, PPQN24, NUM_RESOLUTIONS };
	static constexpr double WRAP = 64.0;

	double fs = 48000.0;
	double p16 = 6000.0;  // samples per sixteenth note
	double pos = 0.0;
	double inc = 1.0 / 6000.0;
	int lastTick = 0;
	bool external = false;
	int resolution = SIXTEENTH;

	// external clock
	double sinceEdge = 1e12;
	// tap
	double sinceTap = 1e12;
	double taps[4] = {0.0, 0.0, 0.0, 0.0};
	int tapCount = 0;

	void setSampleRate(double newFs) {
		p16 *= newFs / fs;
		fs = newFs;
		inc = 1.0 / p16;
		sinceEdge = sinceTap = 1e12;
		tapCount = 0;
	}
	double bpm() const {
		return 15.0 * fs / p16;
	}
	void setBpm(double b) {
		b = b < 30.0 ? 30.0 : (b > 300.0 ? 300.0 : b);
		setP16(15.0 * fs / b);
	}
	void setP16(double p) {
		p16 = p;
		inc = 1.0 / p;
	}
	static double sixteenthsPerPulse(int res) {
		return res == EIGHTH ? 2.0 : res == QUARTER ? 4.0 : res == PPQN24 ? 1.0 / 6.0 : 1.0;
	}
	void setExternal(bool e) {
		if (e != external) {
			external = e;
			sinceEdge = 1e12;
			tapCount = 0;
			sinceTap = 1e12;
		}
	}
	// Move to the nearest multiple of `grid` sixteenths.
	void snap(double grid) {
		pos = std::floor(pos / grid + 0.5) * grid;
	}
	// Rising edge of the CLOCK input.
	void edge() {
		const double k = sixteenthsPerPulse(resolution);
		const double p = sinceEdge / k;
		// outside 20..400 BPM: the clock was stopped, keep the last tempo
		if (p >= 0.0375 * fs && p <= 0.75 * fs) {
			const double d = std::fabs(p - p16);
			setP16(d < 0.02 * p16 ? p16 + 0.25 * (p - p16) : p);  // average the jitter
		}
		sinceEdge = 0.0;
		snap(k);
	}
	void tap() {
		if (external)
			return;
		if (sinceTap > 2.05 * fs) {
			tapCount = 0;
		} else {
			for (int i = 3; i > 0; i--)
				taps[i] = taps[i - 1];
			taps[0] = sinceTap;
			if (tapCount < 4)
				tapCount++;
			double sum = 0.0;
			for (int i = 0; i < tapCount; i++)
				sum += taps[i];
			setBpm(60.0 * fs * tapCount / sum);
		}
		sinceTap = 0.0;
		snap(4.0);
	}
	// One sample. True on every new sixteenth note.
	inline bool step() {
		sinceEdge += 1.0;
		sinceTap += 1.0;
		pos += inc;
		const int t = (int)(pos + 1e-9) & 63;
		bool tick = false;
		if (t != lastTick) {
			// a snap can move the position slightly back: that is not a new tick
			tick = ((t - lastTick) & 63) < 32;
			lastTick = t;
		}
		if (pos >= WRAP)
			pos -= WRAP;
		return tick;
	}
	double beatPhase() const {
		const double b = pos * 0.25;
		return b - std::floor(b);
	}
};

// ------------------------------------------------------------------------------------ control
struct Control {
	struct State {
		bool pad = false, gate = false, latched = false;  // raw inputs
		bool demand = false;   // requested by pad, latch or gate
		bool pending = false;  // waiting for the sixteenth note (QUANT) or for enough recorded audio
		bool on = false;       // the envelope rises
		bool oneStep = false;  // released before its quantized start: plays one sixteenth
		float env = 0.f;       // linear envelope 0..1
	};

	Clock clock;
	State st[NUM_SLOTS];
	bool ready[NUM_SLOTS];  // written by the engine (ROLL and FREEZE need recorded audio)
	bool latch = false, quant = false;
	bool latchBtn = false, quantBtn = false, tapBtn = false;
	float fadeInc = 1.f / 240.f;
	float tapeInc = 1.f / 240.f;
	uint32_t started = 0;  // bit per slot: starts on this sample
	uint32_t mask = 0;     // bit per slot: the effect is audible (envelope above 0)
	bool busy = false;     // something to do in step()

	Control() {
		for (int i = 0; i < NUM_SLOTS; i++)
			ready[i] = true;
	}

	static bool quantizable(int s) {
		return s == ROLL || s == TAPE || s == GATE;
	}
	void setSampleRate(float fs) {
		clock.setSampleRate(fs);
		tapeInc = 1.f / (FADE_MIN_S * fs);
	}
	void setFade(float seconds) {
		fadeInc = 1.f / (seconds * (float)clock.fs);
	}
	void reset() {
		for (int i = 0; i < NUM_SLOTS; i++)
			st[i] = State();
		latch = quant = latchBtn = quantBtn = tapBtn = false;
		mask = started = 0;
		busy = false;
	}

	// ---- buttons and gates: level inputs, edges detected here (call at control rate)
	void setPad(int s, bool down) {
		if (down && !st[s].pad && latch)
			st[s].latched = !st[s].latched;
		st[s].pad = down;
	}
	void setGate(int s, bool high) {
		st[s].gate = high;
	}
	void setLatchButton(bool down) {
		if (down && !latchBtn) {
			latch = !latch;
			for (int i = 0; i < NUM_SLOTS; i++)
				st[i].latched = latch && st[i].pad;
		}
		latchBtn = down;
	}
	void setQuantButton(bool down) {
		if (down && !quantBtn)
			quant = !quant;
		quantBtn = down;
	}
	void setTapButton(bool down) {
		if (down && !tapBtn)
			clock.tap();
		tapBtn = down;
	}
	// Turn the inputs above into requests. Call after them.
	void updateDemand() {
		for (int i = 0; i < NUM_SLOTS; i++) {
			State& s = st[i];
			const bool d = s.gate || (latch ? s.latched : s.pad);
			if (d && !s.demand) {
				s.pending = true;
				s.oneStep = false;
			} else if (!d && s.demand) {
				if (s.pending && quant && quantizable(i) && ready[i]) {
					s.oneStep = true;  // still starts on the next sixteenth
				} else {
					s.pending = false;
					s.on = false;
				}
			}
			s.demand = d;
			busy = busy || s.pending || s.on || s.env > 0.f;
		}
	}

	inline bool active(int s) const {
		return (mask >> s) & 1u;
	}

	// One sample: clock, quantized starts, envelopes.
	inline void step() {
		const bool tick = clock.step();
		started = 0;
		if (!busy)
			return;
		mask = 0;
		busy = false;
		for (int i = 0; i < NUM_SLOTS; i++) {
			State& s = st[i];
			if (!s.pending && !s.on && s.env <= 0.f)
				continue;
			if (s.oneStep && s.on && tick) {
				s.on = false;
				s.oneStep = false;
			}
			if (s.pending && ready[i] && (tick || !quant || !quantizable(i))) {
				s.pending = false;
				s.on = true;
				started |= 1u << i;
				// At its start the tape plays the live signal: no fade needed from silence
				if (i == TAPE && s.env <= 0.f)
					s.env = 1.f;
			}
			if (s.on) {
				if (s.env < 1.f) {
					s.env += i == TAPE ? tapeInc : fadeInc;
					if (s.env > 1.f)
						s.env = 1.f;
				}
			} else if (s.env > 0.f) {
				s.env -= fadeInc;
				if (s.env < 0.f)
					s.env = 0.f;
			}
			if (s.on || s.env > 0.f)
				mask |= 1u << i;
			busy = busy || s.pending || s.on || s.env > 0.f;
		}
	}

	// Smoothed envelope used by the effects.
	inline float shape(int s) const {
		const float e = st[s].env;
		return e * e * (3.f - 2.f * e);
	}
};

}  // namespace holdfx
