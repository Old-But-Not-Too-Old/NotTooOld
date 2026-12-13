// Seq185 engine - 8-stage pulse-count sequencer (inspired by the RYK M185 / System-100M 185).
// Spec: docs/Specs/Seq185_Specs.md. Pure C++11, no Rack dependency (tests: tests/Seq185Engine_test.cpp).
// License: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace seq185 {

constexpr int NUM_STAGES = 8;
constexpr int MAX_COUNT = 8;

enum GateMode { GATE_OFF, GATE_SINGLE, GATE_MULTI, GATE_DIV2, GATE_DIV3, GATE_DIV4, GATE_RANDOM, GATE_LONG, NUM_GATE_MODES };
enum PlayMode { PLAY_FORWARD, PLAY_REVERSE, PLAY_PINGPONG, PLAY_RANDOM, NUM_PLAY_MODES };
enum SplitMode { SPLIT_OFF, SPLIT_SERIES, SPLIT_PARALLEL, NUM_SPLIT_MODES };

// Scales (list of the M185 + "Off"), bit i = semitone i above the root
#define SEQ185_B(n) (1u << (n))
constexpr int NUM_SCALES = 17;
static const uint16_t SCALE_MASKS[NUM_SCALES] = {
	0,                                                                                    // Off (not quantised)
	0xFFF,                                                                                // Chromatic
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(4) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(9) | SEQ185_B(11),   // Major
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(8) | SEQ185_B(10),   // Minor
	SEQ185_B(0) | SEQ185_B(4) | SEQ185_B(7) | SEQ185_B(9),                                // Major 6th
	SEQ185_B(0) | SEQ185_B(3) | SEQ185_B(7) | SEQ185_B(9),                                // Minor 6th
	SEQ185_B(0) | SEQ185_B(4) | SEQ185_B(7) | SEQ185_B(11),                               // Major 7th
	SEQ185_B(0) | SEQ185_B(3) | SEQ185_B(7) | SEQ185_B(10),                               // Minor 7th
	SEQ185_B(0) | SEQ185_B(1) | SEQ185_B(5) | SEQ185_B(6) | SEQ185_B(10),                 // Iwato
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(6) | SEQ185_B(8) | SEQ185_B(9) | SEQ185_B(11),  // Diminished
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(4) | SEQ185_B(7) | SEQ185_B(9),                  // Pentatonic major
	SEQ185_B(0) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(10),                 // Pentatonic minor
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(9) | SEQ185_B(10),   // Dorian
	SEQ185_B(0) | SEQ185_B(1) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(8) | SEQ185_B(10),   // Phrygian
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(4) | SEQ185_B(6) | SEQ185_B(7) | SEQ185_B(9) | SEQ185_B(11),   // Lydian
	SEQ185_B(0) | SEQ185_B(2) | SEQ185_B(4) | SEQ185_B(5) | SEQ185_B(7) | SEQ185_B(9) | SEQ185_B(10),   // Mixolydian
	SEQ185_B(0) | SEQ185_B(1) | SEQ185_B(3) | SEQ185_B(5) | SEQ185_B(6) | SEQ185_B(8) | SEQ185_B(10),   // Locrian
};
#undef SEQ185_B

static const char* const SCALE_NAMES[NUM_SCALES] = {
	"Off (free)", "Chromatic", "Major", "Minor", "Major 6th", "Minor 6th", "Major 7th", "Minor 7th", "Iwato",
	"Diminished", "Pentatonic major", "Pentatonic minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian"};

// Nearest note of the scale (root 0..11, 0 V = C), tie -> lower note. scale 0 = not quantised.
inline float quantize(float v, int scale, int root) {
	if (scale <= 0 || scale >= NUM_SCALES)
		return v;
	const unsigned mask = SCALE_MASKS[scale];
	const float x = v * 12.f;
	const int n0 = (int)std::floor(x);
	int best = n0;
	float bestD = 1e9f;
	for (int n = n0 - 6; n <= n0 + 7; ++n) {
		const int deg = ((n - root) % 12 + 12) % 12;
		if (!((mask >> deg) & 1u))
			continue;
		const float d = std::fabs((float)n - x);
		if (d < bestD - 1e-5f) {
			bestD = d;
			best = n;
		}
	}
	return (float)best / 12.f;
}

struct Stage {
	float pitch = 0.f;   // 0..1 of RANGE
	int count = 1;       // 1..8
	int gate = GATE_MULTI;
	bool glide = false;
	float aux = 0.5f;    // 0..1
};

// Values already combined (knob + CV) and clamped by the Rack glue.
struct Params {
	Stage stage[NUM_STAGES];
	int stages = 8;          // 1..8
	int mode = PLAY_FORWARD;
	bool fixed = false;
	int countOffset = 0;     // added to every COUNT, result clamped 1..8
	float gateTime = 0.5f;   // 0.05..0.95 of the clock period
	float porta = 0.1f;      // seconds
	float prob = 0.5f;       // GATE_RANDOM probability
	float range = 2.f;       // volts for a full PITCH knob
	int scale = 2;           // 0 = off
	int root = 0;            // 0..11
	float transpose = 0.f;   // V/Oct
	int split = SPLIT_OFF;
	int splitAt = 5;         // 2..8, first stage of sequence B
	int aRep = 3;            // 1..8
	int bRep = 1;            // 1..8
	float tempo = 120.f;     // BPM, 4 pulses per beat
	// context menu options
	bool patternMode = false;          // gate mode 6: false = Random, true = Pattern
	uint8_t pattern = 0x19;            // bit k = pulse k (default 1-0-0-1-1-0-0-0)
	bool slur = false;                 // Long gate slur
	bool pingPongRepeat = false;       // ping-pong plays both ends twice
	bool clockX2 = false;
	bool transposeBeforeQuant = false;
	bool auxBipolar = false;           // AUX out 0..10 V or -5..5 V
	bool auxGlide = false;
	bool bTransposesA = false;
	bool bResetsA = false;
};

struct Engine {
	Params p;

	// ---- outputs (volts), updated by process()
	float cv1 = 0.f, cv2 = 0.f, aux = 0.f;
	bool gate1 = false, gate2 = false, clockOut = false, eoc = false;

	struct Player {
		int stage = 0;   // absolute stage 0..7
		int idx = 0;     // position in the cycle (direction pattern)
		int pulse = 0;   // pulse within the stage
		int part = 0;    // series split: 0 = A, 1 = B
		int rep = 0;     // series split repeat counter
		bool active = false;
	};
	struct Gate {
		bool high = false;
		bool tie = false;    // slurred long gate waiting for the next stage
		int remain = 0;      // samples before release, -1 = hold until the next pulse
		int lowHold = 0;     // forced low samples (retrigger)
		bool out() const { return high && lowHold == 0; }
	};

	Player a, b;
	Gate ga, gb;
	bool running = true;
	bool armed = true;   // next pulse restarts the sequence
	int fixedPos = 0;

	// ---- read-only state (lights, tests)
	int stageA() const { return a.active ? a.stage : -1; }
	int stageB() const { return b.active ? b.stage : -1; }
	float period() const { return periodSamples; }

	void setSampleRate(float sr) {
		sampleRate = sr;
		ms = std::max(1, (int)(sr * 0.001f + 0.5f));
		periodSamples = 0.125f * sr;
		lastInterval = 0;
		update();
	}

	// Arms a restart: the next pulse plays the first stage.
	void reset() { armed = true; }

	void setRunning(bool r) {
		if (r == running)
			return;
		running = r;
		if (running) {
			intPhase = 1.f;  // internal clock: first pulse right away
		}
		else {
			ga = Gate();
			gb = Gate();
			x2Countdown = 0;
		}
	}

	// Control rate: glide coefficient and CV targets (knobs move while a stage plays).
	void update() {
		const float tau = p.porta / 3.f;  // ~95 % of the way after PORTA
		glideCoef = tau < 1e-4f ? 1.f : 1.f - std::exp(-1.f / (tau * sampleRate));
		computeTargets();
	}

	// One sample. extConnected: CLOCK input patched (replaces the internal clock).
	void process(bool extConnected, bool extEdge) {
		bool edge = false;
		if (sinceEdge < 0x7fffffff)
			++sinceEdge;
		const int mult = p.clockX2 ? 2 : 1;
		if (extConnected) {
			if (extEdge) {
				edge = true;
				registerInterval(sinceEdge, mult);
				sinceEdge = 0;
				x2Countdown = p.clockX2 ? std::max(1, (int)(periodSamples + 0.5f)) : 0;
			}
			else if (x2Countdown > 0 && --x2Countdown == 0) {
				edge = true;
			}
		}
		else if (running) {
			const float pulsesPerSec = p.tempo * 4.f * mult / 60.f;
			periodSamples = sampleRate / pulsesPerSec;
			intPhase += pulsesPerSec / sampleRate;
			if (intPhase >= 1.f) {
				intPhase -= 1.f;
				if (intPhase >= 1.f)
					intPhase = 0.f;
				edge = true;
			}
		}

		if (running && edge) {
			stepClock();
			clockTrig = ms;
		}

		// gates
		gate1 = ga.out();
		gate2b = gb.out();
		tickGate(ga);
		tickGate(gb);

		// glide
		cvA = glideA ? cvA + (tgtA - cvA) * glideCoef : tgtA;
		cvB = glideB ? cvB + (tgtB - cvB) * glideCoef : tgtB;
		auxN = (p.auxGlide && glideA) ? auxN + (auxTgt - auxN) * glideCoef : auxTgt;

		const bool par = p.split == SPLIT_PARALLEL;
		cv1 = cvA;
		aux = p.auxBipolar ? auxN * 10.f - 5.f : auxN * 10.f;
		cv2 = par ? cvB : aux;
		gate2 = par ? (b.active && gate2b) : (gate1 && auxTgt >= 0.5f);

		clockOut = clockTrig > 0;
		eoc = eocTrig > 0;
		if (clockTrig > 0)
			--clockTrig;
		if (eocTrig > 0)
			--eocTrig;
	}

	// ------------------------------------------------------------------ internals
	float sampleRate = 44100.f;
	int ms = 44;
	float periodSamples = 5512.5f;
	int sinceEdge = 0x7fffffff;
	int lastInterval = 0;
	int x2Countdown = 0;
	float intPhase = 1.f;
	int clockTrig = 0, eocTrig = 0;
	bool gate2b = false;
	float cvA = 0.f, cvB = 0.f, tgtA = 0.f, tgtB = 0.f, auxN = 0.5f, auxTgt = 0.5f;
	bool glideA = false, glideB = false;
	float glideCoef = 1.f;
	uint32_t rng = 0x185185u;

	uint32_t rnd() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return rng;
	}
	float rndUnit() { return (float)(rnd() >> 8) * (1.f / 16777216.f); }

	void registerInterval(int n, int mult) {
		const int maxN = (int)(2.f * sampleRate);
		if (n > maxN) {  // first pulse, or clock restarted after a pause: keep the previous period
			lastInterval = 0;
			return;
		}
		const float avg = lastInterval > 0 ? 0.5f * (float)(n + lastInterval) : (float)n;
		lastInterval = n;
		periodSamples = std::max(2.f, avg / (float)mult);
	}

	void tickGate(Gate& g) {
		if (g.lowHold > 0)
			--g.lowHold;
		if (g.high && g.remain > 0 && --g.remain == 0)
			g.high = false;
	}

	int gateSamples() const {
		int n = (int)(p.gateTime * periodSamples);
		const int maxN = (int)periodSamples - ms;  // always low before the next pulse
		if (n > maxN)
			n = maxN;
		return std::max(1, n);
	}

	int stagesEff() const { return p.fixed ? NUM_STAGES : clampi(p.stages, 1, NUM_STAGES); }
	static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

	void segA(int& lo, int& hi) const {
		lo = 0;
		hi = stagesEff() - 1;
		if (p.split != SPLIT_OFF)
			hi = std::min(hi, clampi(p.splitAt, 2, NUM_STAGES) - 2);
	}
	bool segB(int& lo, int& hi) const {
		lo = clampi(p.splitAt, 2, NUM_STAGES) - 1;
		hi = stagesEff() - 1;
		return p.split != SPLIT_OFF && lo <= hi;
	}

	int countOf(int s, bool isB) const {
		int c = clampi(p.stage[s].count + p.countOffset, 1, MAX_COUNT);
		if (isB && p.split == SPLIT_PARALLEL)
			c *= clampi(p.bRep, 1, 8);
		return c;
	}

	static int cycleLen(int mode, int L, bool ppRep) {
		if (mode == PLAY_PINGPONG && L > 1)
			return ppRep ? 2 * L : 2 * L - 2;
		return L;
	}
	static int mapIdx(int mode, int idx, int L, bool ppRep) {
		if (mode == PLAY_REVERSE)
			return L - 1 - idx;
		if (mode == PLAY_PINGPONG && idx >= L)
			return ppRep ? 2 * L - 1 - idx : 2 * L - 2 - idx;
		return idx;
	}

	void start(Player& pl, int lo, int hi, int mode) {
		pl.idx = 0;
		pl.pulse = 0;
		pl.stage = lo + (mode == PLAY_RANDOM ? 0 : mapIdx(mode, 0, hi - lo + 1, p.pingPongRepeat));
		pl.active = true;
	}

	// Next stage; returns true when the cycle wraps.
	bool advance(Player& pl, int lo, int hi, int mode) {
		const int L = hi - lo + 1;
		const int P = cycleLen(mode, L, p.pingPongRepeat);
		if (pl.idx >= P)
			pl.idx = P - 1;
		bool wrap = false;
		if (++pl.idx >= P) {
			pl.idx = 0;
			wrap = true;
		}
		pl.stage = lo + (mode == PLAY_RANDOM ? (int)(rnd() % (uint32_t)L) : mapIdx(mode, pl.idx, L, p.pingPongRepeat));
		pl.pulse = 0;
		return wrap;
	}

	// Gate of the current pulse; returns true on a new rising edge.
	bool gateClock(Gate& g, const Player& pl, bool isB) {
		const Stage& s = p.stage[pl.stage];
		const int c = countOf(pl.stage, isB);
		const int k = pl.pulse;
		bool open = false, sustain = false, hold = false;
		switch (s.gate) {
			case GATE_SINGLE: open = k == 0; break;
			case GATE_MULTI: open = true; break;
			case GATE_DIV2: open = k % 2 == 0; break;
			case GATE_DIV3: open = k % 3 == 0; break;
			case GATE_DIV4: open = k % 4 == 0; break;
			case GATE_RANDOM:
				open = p.patternMode ? ((p.pattern >> (k & 7)) & 1u) != 0 : rndUnit() < p.prob;
				break;
			case GATE_LONG:
				open = true;
				sustain = k > 0;
				hold = k < c - 1 || p.slur;
				break;
			default: break;
		}
		if (!open) {
			g = Gate();
			return false;
		}
		bool rise = false;
		if (!sustain) {
			if (!g.high)
				rise = true;
			else if (!g.tie) {
				g.lowHold = ms;  // retrigger
				rise = true;
			}
		}
		g.high = true;
		g.tie = s.gate == GATE_LONG && k == c - 1 && p.slur;
		g.remain = hold ? -1 : gateSamples();
		return rise;
	}

	float stagePitch(int s, bool withTranspose) const {
		const float v = p.stage[s].pitch * p.range;
		const float t = withTranspose ? p.transpose : 0.f;
		if (p.transposeBeforeQuant)
			return quantize(v + t, p.scale, p.root);
		return quantize(v, p.scale, p.root) + t;
	}

	void computeTargets() {
		const bool par = p.split == SPLIT_PARALLEL;
		float a0 = stagePitch(a.stage, true);
		if (par && b.active) {
			tgtB = std::fmax(-10.f, std::fmin(10.f, stagePitch(b.stage, true)));
			if (p.bTransposesA)
				a0 += stagePitch(b.stage, false);
		}
		tgtA = std::fmax(-10.f, std::fmin(10.f, a0));
		auxTgt = p.stage[a.stage].aux;
	}

	void stepClock() {
		bool restart = armed;
		bool endOfCycle = false;
		if (!armed && p.fixed && ++fixedPos >= clampi(p.stages, 1, NUM_STAGES) * 4) {
			restart = true;
			endOfCycle = true;
		}
		if (restart)
			fixedPos = 0;
		armed = false;

		const bool par = p.split == SPLIT_PARALLEL;
		int la, ha, lb, hb;
		segA(la, ha);
		const bool bOk = segB(lb, hb);

		// sequence B first: its gate may reset A on the same pulse
		bool bRise = false;
		if (par && bOk) {
			const int mB = p.mode == PLAY_RANDOM ? PLAY_FORWARD : p.mode;
			const bool entering = restart || !b.active;
			if (entering)
				start(b, lb, hb, mB);
			else if (++b.pulse >= countOf(b.stage, true))
				advance(b, lb, hb, mB);
			if (b.pulse == 0)
				glideB = p.stage[b.stage].glide;
			bRise = gateClock(gb, b, true);
		}
		else {
			b.active = false;
			gb = Gate();
		}
		if (par && p.bResetsA && bRise)
			restart = true;

		if (p.split == SPLIT_SERIES && bOk) {
			const int mode = p.mode == PLAY_RANDOM ? PLAY_FORWARD : p.mode;
			if (restart) {
				a.part = 0;
				a.rep = 0;
				start(a, la, ha, mode);
			}
			else if (++a.pulse >= countOf(a.stage, false)) {
				int lo = la, hi = ha;
				if (a.part == 1) {
					lo = lb;
					hi = hb;
				}
				if (advance(a, lo, hi, mode)) {
					if (p.mode == PLAY_RANDOM) {
						a.part = (int)(rnd() & 1u);
						a.rep = 0;
						endOfCycle = true;
					}
					else if (++a.rep >= clampi(a.part ? p.bRep : p.aRep, 1, 8)) {
						a.rep = 0;
						if (a.part == 1)
							endOfCycle = true;
						a.part ^= 1;
					}
					if (a.part == 0)
						start(a, la, ha, mode);
					else
						start(a, lb, hb, mode);
				}
			}
		}
		else {
			a.part = 0;
			a.rep = 0;
			if (restart)
				start(a, la, ha, p.mode);
			else if (++a.pulse >= countOf(a.stage, false) && advance(a, la, ha, p.mode))
				endOfCycle = true;
		}
		if (a.pulse == 0)
			glideA = p.stage[a.stage].glide;
		gateClock(ga, a, false);
		computeTargets();

		// in FIXED mode only the forced restart marks the end of the loop
		if (endOfCycle && (!p.fixed || restart))
			eocTrig = ms;
	}
};

}  // namespace seq185
