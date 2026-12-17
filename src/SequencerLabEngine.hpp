// Sequencer Lab engine - 64-step mono sequencer edited with 16 knobs and 8 mode pads.
// Spec: docs/Specs/SequencerLab_Specs.md. Pure C++11, no Rack dependency
// (tests: tests/SequencerLab_test.cpp).
// License: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace seqlab {

constexpr int NUM_STEPS = 64;
constexpr int PAGE_STEPS = 16;
constexpr int NUM_PAGES = NUM_STEPS / PAGE_STEPS;
constexpr int NUM_MODS = 4;

enum Mode { M_NOTE, M_GATE, M_RATCHET, M_ACCUM, M_PROB, M_MUTATE, M_SLIDE, M_GLOBAL, NUM_MODES };
static const char* const MODE_NAMES[NUM_MODES] = {"NOTE", "GATE", "RATCHET", "ACCUM", "PROB", "MUTATE", "SLIDE", "GLOBAL"};

enum Direction { DIR_FORWARD, DIR_REVERSE, DIR_PINGPONG, DIR_PINGPONG2, DIR_RANDOM, DIR_BROWNIAN, NUM_DIRECTIONS };
static const char* const DIRECTION_NAMES[NUM_DIRECTIONS] = {"Forward", "Reverse", "Ping-Pong", "Ping-Pong x2",
                                                             "Random", "Brownian"};

enum ModDest { D_OFF, D_NOTE, D_GATE, D_RATCHET, D_ACCUM, D_PROB, D_MUTATE, D_SLIDE, D_FIRST, D_LAST, D_SHIFT,
               D_TRANSP, NUM_DESTS };
static const char* const DEST_NAMES[NUM_DESTS] = {"Off",    "Note",  "Gate",  "Ratchet", "Accumulate", "Prob",
                                                  "Mutate", "Slide", "First", "Last",    "Shift",      "Transpose"};
static const char* const DEST_SHORT[NUM_DESTS] = {"OFF", "NOTE", "GATE", "RATCH", "ACCUM", "PROB",
                                                  "MUTA", "SLIDE", "FIRST", "LAST", "SHIFT", "TRANS"};

// Global knobs (mode GLOBAL), index = knob 0..15
enum GlobalKnob {
	G_FIRST, G_LAST, G_SHIFT, G_DIR, G_ATT1, G_ATT2, G_ATT3, G_ATT4,
	G_TEMPO, G_ROOT, G_SCALE, G_TRANSP, G_DEST1, G_DEST2, G_DEST3, G_DEST4, NUM_GLOBALS
};
static const char* const GLOBAL_NAMES[NUM_GLOBALS] = {"FIRST", "LAST",  "SHIFT",     "DIR",    "ATT 1",  "ATT 2",
                                                      "ATT 3", "ATT 4", "TEMPO",     "ROOT",   "SCALE",  "TRANSPOSE",
                                                      "DEST 1", "DEST 2", "DEST 3", "DEST 4"};

static const char* const NOTE_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

// ------------------------------------------------------------------ scales
struct Scale {
	const char* name;
	const char* shortName;  // <= 8 chars, for the screen
	int n;
	int iv[12];
};
constexpr int NUM_SCALES = 27;
static const Scale SCALES[NUM_SCALES] = {
	{"Chromatic", "Chroma", 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
	{"Major", "Major", 7, {0, 2, 4, 5, 7, 9, 11}},
	{"Minor", "Minor", 7, {0, 2, 3, 5, 7, 8, 10}},
	{"Harmonic minor", "HarmMin", 7, {0, 2, 3, 5, 7, 8, 11}},
	{"Melodic minor", "MelMin", 7, {0, 2, 3, 5, 7, 9, 11}},
	{"Dorian", "Dorian", 7, {0, 2, 3, 5, 7, 9, 10}},
	{"Phrygian", "Phryg", 7, {0, 1, 3, 5, 7, 8, 10}},
	{"Lydian", "Lydian", 7, {0, 2, 4, 6, 7, 9, 11}},
	{"Mixolydian", "Mixo", 7, {0, 2, 4, 5, 7, 9, 10}},
	{"Locrian", "Locrian", 7, {0, 1, 3, 5, 6, 8, 10}},
	{"Major pentatonic", "PentMaj", 5, {0, 2, 4, 7, 9}},
	{"Minor pentatonic", "PentMin", 5, {0, 3, 5, 7, 10}},
	{"Blues", "Blues", 6, {0, 3, 5, 6, 7, 10}},
	{"Whole tone", "WholeT", 6, {0, 2, 4, 6, 8, 10}},
	{"Hirajoshi", "Hira", 5, {0, 2, 3, 7, 8}},
	{"In-sen", "In-sen", 5, {0, 1, 5, 7, 10}},
	{"Iwato", "Iwato", 5, {0, 1, 5, 6, 10}},
	{"Kumoi", "Kumoi", 5, {0, 2, 3, 7, 9}},
	{"Yo", "Yo", 5, {0, 2, 5, 7, 9}},
	{"Pelog (approx.)", "Pelog", 5, {0, 1, 3, 7, 8}},
	{"Chinese", "Chinese", 5, {0, 4, 6, 7, 11}},
	{"Hungarian minor", "HungMin", 7, {0, 2, 3, 6, 7, 8, 11}},
	{"Hungarian major", "HungMaj", 7, {0, 3, 4, 6, 7, 9, 10}},
	{"Ukrainian dorian", "UkrDor", 7, {0, 2, 3, 6, 7, 9, 10}},
	{"Phrygian dominant", "PhrDom", 7, {0, 1, 4, 5, 7, 8, 10}},
	{"Double harmonic", "DblHarm", 7, {0, 1, 4, 5, 7, 8, 11}},
	{"Neapolitan minor", "NeapMin", 7, {0, 1, 3, 5, 7, 8, 11}},
};

inline int floorDiv(int a, int b) {
	int q = a / b;
	if ((a % b != 0) && ((a < 0) != (b < 0)))
		--q;
	return q;
}

inline int posMod(int a, int b) {
	const int r = a % b;
	return r < 0 ? r + b : r;
}

inline int clampi(int v, int lo, int hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

inline int roundi(float v) {
	return (int)std::floor(v + 0.5f);
}

// Scale degree (0 = root) -> semitones above the root
inline int degreeToSemis(int scale, int degree) {
	const Scale& s = SCALES[clampi(scale, 0, NUM_SCALES - 1)];
	const int oct = floorDiv(degree, s.n);
	return oct * 12 + s.iv[degree - oct * s.n];
}

// ------------------------------------------------------------------ value ranges
// Step parameters are stored as indices.
constexpr int GATE_TIE = 0, GATE_MAX = 16, GATE_DEFAULT = 8;
constexpr int ACCUM_MAX = 4;        // -4..+4 degrees
constexpr int PROB_PCT_MAX = 10;    // indices 0..10 = 0..100 %
constexpr int PROB_DEFAULT = 10;
constexpr int NUM_PROB = 18;        // 11..17 = 1/2 .. 1/8
constexpr int MUTATE_MAX = 20;      // x 5 %
constexpr int SLIDE_MAX = 10;       // x 10 %
constexpr int TRANSP_MAX = 7;       // -7..+7 degrees

inline int probDivisor(int code) {  // 0 = percentage
	return code > PROB_PCT_MAX ? code - PROB_PCT_MAX + 1 : 0;
}

// TEMPO knob x (0..1): 30..120 BPM on the left half, 120..300 on the right half
inline float tempoFromX(float x) {
	x = std::min(std::max(x, 0.f), 1.f);
	return x < 0.5f ? 30.f * std::pow(4.f, 2.f * x) : 120.f * std::pow(2.5f, 2.f * x - 1.f);
}
inline float xFromTempo(float bpm) {
	bpm = std::min(std::max(bpm, 30.f), 300.f);
	return bpm < 120.f ? 0.5f * std::log(bpm / 30.f) / std::log(4.f)
	                   : 0.5f + 0.5f * std::log(bpm / 120.f) / std::log(2.5f);
}
// External clock: same knob = division / multiplication
constexpr int NUM_DIVS = 9;
static const int DIV_NUM[NUM_DIVS] = {1, 1, 1, 1, 1, 2, 3, 4, 8};  // steps
static const int DIV_DEN[NUM_DIVS] = {8, 4, 3, 2, 1, 1, 1, 1, 1};  // per pulses
static const char* const DIV_NAMES[NUM_DIVS] = {"/8", "/4", "/3", "/2", "x1", "x2", "x3", "x4", "x8"};
inline int divFromX(float x) {
	return clampi((int)(x * NUM_DIVS), 0, NUM_DIVS - 1);
}

// CLOCK input resolution (menu): steps / pulses
constexpr int NUM_CLOCK_RES = 4;
static const int RES_NUM[NUM_CLOCK_RES] = {1, 2, 4, 1};
static const int RES_DEN[NUM_CLOCK_RES] = {1, 1, 1, 6};
static const char* const RES_NAMES[NUM_CLOCK_RES] = {"1 pulse = 1 step (16th)", "1 pulse = 1 eighth (2 steps)",
                                                     "1 pulse = 1 quarter (4 steps)", "24 PPQN (6 pulses per step)"};

// Outputs: main note, third, fifth (+2 / +4 scale degrees)
constexpr int NUM_VOICES = 3;
static const int VOICE_DEGREES[NUM_VOICES] = {0, 2, 4};

// ------------------------------------------------------------------ the sequence
struct Model {
	int8_t note[NUM_STEPS];     // scale degree, 0 = root
	uint8_t gate[NUM_STEPS];    // 0 = TIE, 1..16 = n/16
	uint8_t ratchet[NUM_STEPS]; // 1..4
	int8_t accum[NUM_STEPS];    // -4..4 degrees per pass
	uint8_t prob[NUM_STEPS];    // 0..17
	uint8_t mutate[NUM_STEPS];  // 0..20
	uint8_t slide[NUM_STEPS];   // 0..10
	float global[NUM_GLOBALS];  // value in its own unit (see globalIndex())
	int octave = 0;             // -3..3
	float swing = 50.f;         // 50..75 % (menu)

	Model() {
		initSteps();
		initGlobals();
	}

	void initSteps() {
		for (int i = 0; i < NUM_STEPS; ++i) {
			note[i] = 0;
			gate[i] = GATE_DEFAULT;
			ratchet[i] = 1;
			accum[i] = 0;
			prob[i] = PROB_DEFAULT;
			mutate[i] = 0;
			slide[i] = 0;
		}
	}

	void initGlobals() {
		global[G_FIRST] = 1.f;
		global[G_LAST] = 16.f;
		global[G_SHIFT] = 0.f;
		global[G_DIR] = 0.f;
		for (int k = 0; k < NUM_MODS; ++k) {
			global[G_ATT1 + k] = 0.f;
			global[G_DEST1 + k] = 0.f;
		}
		global[G_TEMPO] = xFromTempo(120.f);
		global[G_ROOT] = 0.f;
		global[G_SCALE] = 1.f;  // Major
		global[G_TRANSP] = 0.f;
		octave = 0;
		swing = 50.f;
	}

	int gi(int g) const {
		return roundi(global[g]);
	}
	int scale() const {
		return clampi(gi(G_SCALE), 0, NUM_SCALES - 1);
	}
	int root() const {
		return clampi(gi(G_ROOT), 0, 11);
	}
	int scaleN() const {
		return SCALES[scale()].n;
	}

	// ---- knob targets: number of positions, centre index (-1 = unipolar), index get / set
	static int globalCount(int g) {
		switch (g) {
			case G_FIRST: return 64;
			case G_LAST: return 63;
			case G_SHIFT: return 64;
			case G_DIR: return NUM_DIRECTIONS;
			case G_TEMPO: return 127;
			case G_ROOT: return 12;
			case G_SCALE: return NUM_SCALES;
			case G_TRANSP: return 2 * TRANSP_MAX + 1;
			default: return g >= G_DEST1 ? NUM_DESTS : 41;  // ATT: -100..100 % by 5 %
		}
	}
	static int globalCenter(int g) {
		if (g >= G_ATT1 && g <= G_ATT4)
			return 20;
		if (g == G_TRANSP)
			return TRANSP_MAX;
		return g == G_TEMPO ? 63 : -1;
	}
	int globalIndex(int g) const {
		const float v = global[g];
		int idx;
		switch (g) {
			case G_FIRST: idx = roundi(v) - 1; break;
			case G_LAST: idx = roundi(v) - 2; break;
			case G_TEMPO: idx = roundi(v * 126.f); break;
			case G_TRANSP: idx = roundi(v) + TRANSP_MAX; break;
			default: idx = (g >= G_ATT1 && g <= G_ATT4) ? roundi(v * 20.f) + 20 : roundi(v);
		}
		return clampi(idx, 0, globalCount(g) - 1);
	}
	void setGlobalIndex(int g, int idx) {
		idx = clampi(idx, 0, globalCount(g) - 1);
		switch (g) {
			case G_FIRST: global[g] = (float)(idx + 1); break;
			case G_LAST: global[g] = (float)(idx + 2); break;
			case G_TEMPO: global[g] = idx / 126.f; break;
			case G_TRANSP: global[g] = (float)(idx - TRANSP_MAX); break;
			default: global[g] = (g >= G_ATT1 && g <= G_ATT4) ? (idx - 20) / 20.f : (float)idx;
		}
	}

	int count(int mode, int knob) const {
		switch (mode) {
			case M_NOTE: return 4 * scaleN() + 1;
			case M_GATE: return GATE_MAX + 1;
			case M_RATCHET: return 4;
			case M_ACCUM: return 2 * ACCUM_MAX + 1;
			case M_PROB: return NUM_PROB;
			case M_MUTATE: return MUTATE_MAX + 1;
			case M_SLIDE: return SLIDE_MAX + 1;
			default: return globalCount(knob);
		}
	}
	int center(int mode, int knob) const {
		switch (mode) {
			case M_NOTE: return 2 * scaleN();
			case M_GATE: return GATE_DEFAULT;
			case M_ACCUM: return ACCUM_MAX;
			case M_PROB: return PROB_PCT_MAX;
			case M_GLOBAL: return globalCenter(knob);
			default: return -1;
		}
	}
	// knob 0..15; step = page * 16 + knob (ignored in GLOBAL)
	int index(int mode, int knob, int page) const {
		const int s = page * PAGE_STEPS + knob;
		switch (mode) {
			case M_NOTE: return clampi(note[s] + 2 * scaleN(), 0, 4 * scaleN());
			case M_GATE: return gate[s];
			case M_RATCHET: return ratchet[s] - 1;
			case M_ACCUM: return accum[s] + ACCUM_MAX;
			case M_PROB: return prob[s];
			case M_MUTATE: return mutate[s];
			case M_SLIDE: return slide[s];
			default: return globalIndex(knob);
		}
	}
	void setIndex(int mode, int knob, int page, int idx) {
		const int s = page * PAGE_STEPS + knob;
		idx = clampi(idx, 0, count(mode, knob) - 1);
		switch (mode) {
			case M_NOTE: note[s] = (int8_t)(idx - 2 * scaleN()); break;
			case M_GATE: gate[s] = (uint8_t)idx; break;
			case M_RATCHET: ratchet[s] = (uint8_t)(idx + 1); break;
			case M_ACCUM: accum[s] = (int8_t)(idx - ACCUM_MAX); break;
			case M_PROB: prob[s] = (uint8_t)idx; break;
			case M_MUTATE: mutate[s] = (uint8_t)idx; break;
			case M_SLIDE: slide[s] = (uint8_t)idx; break;
			default: setGlobalIndex(knob, idx);
		}
	}

	// ---- whole-mode edits (64 steps): default values / musical random values
	void initMode(int mode) {
		for (int i = 0; i < NUM_STEPS; ++i) {
			switch (mode) {
				case M_NOTE: note[i] = 0; break;
				case M_GATE: gate[i] = GATE_DEFAULT; break;
				case M_RATCHET: ratchet[i] = 1; break;
				case M_ACCUM: accum[i] = 0; break;
				case M_PROB: prob[i] = PROB_DEFAULT; break;
				case M_MUTATE: mutate[i] = 0; break;
				case M_SLIDE: slide[i] = 0; break;
				default: return;  // GLOBAL: nothing
			}
		}
	}

	// rng: xorshift32 state (must not be 0)
	void randomizeMode(int mode, uint32_t& rng) {
		auto r32 = [&rng]() {
			rng ^= rng << 13;
			rng ^= rng >> 17;
			rng ^= rng << 5;
			return rng;
		};
		auto range = [&r32](int lo, int hi) { return lo + (int)(r32() % (uint32_t)(hi - lo + 1)); };
		auto chance = [&r32](int pct) { return (int)(r32() % 100u) < pct; };
		const int n = scaleN();
		for (int i = 0; i < NUM_STEPS; ++i) {
			switch (mode) {
				case M_NOTE: note[i] = (int8_t)range(-n, n); break;  // +-1 octave
				case M_GATE: gate[i] = (uint8_t)(chance(10) ? GATE_TIE : range(4, GATE_MAX)); break;
				case M_RATCHET: ratchet[i] = (uint8_t)(chance(6) ? 2 : 1); break;
				case M_ACCUM:
					accum[i] = (int8_t)(chance(70) ? 0 : (chance(50) ? 1 : -1) * range(1, ACCUM_MAX));
					break;
				case M_PROB: {
					const int c = (int)(r32() % 100u);
					prob[i] = (uint8_t)(c < 70 ? PROB_DEFAULT : c < 90 ? range(5, 9) : range(PROB_PCT_MAX + 1, PROB_PCT_MAX + 3));
					break;
				}
				case M_MUTATE: mutate[i] = (uint8_t)(chance(70) ? 0 : range(2, 8)); break;
				case M_SLIDE: slide[i] = (uint8_t)(chance(75) ? 0 : range(2, 6)); break;
				default: return;
			}
		}
	}

	// exchange the step data (not the global settings) with another model: undo / redo
	void swapSteps(Model& o) {
		for (int i = 0; i < NUM_STEPS; ++i) {
			std::swap(note[i], o.note[i]);
			std::swap(gate[i], o.gate[i]);
			std::swap(ratchet[i], o.ratchet[i]);
			std::swap(accum[i], o.accum[i]);
			std::swap(prob[i], o.prob[i]);
			std::swap(mutate[i], o.mutate[i]);
			std::swap(slide[i], o.slide[i]);
		}
	}
	void copySteps(const Model& o) {
		for (int i = 0; i < NUM_STEPS; ++i) {
			note[i] = o.note[i];
			gate[i] = o.gate[i];
			ratchet[i] = o.ratchet[i];
			accum[i] = o.accum[i];
			prob[i] = o.prob[i];
			mutate[i] = o.mutate[i];
			slide[i] = o.slide[i];
		}
	}

	// Pitch (V/Oct, C4 = 0 V) of a scale degree, with root and octave
	float pitch(int degree) const {
		return (root() + degreeToSemis(scale(), degree)) / 12.f + (float)octave;
	}
};

// ------------------------------------------------------------------ knob law
// Knob position 0..127 -> index among n positions; centre >= 0: bipolar, 63 and 64 give the centre.
inline int ccToIndex(int cc, int n, int centre) {
	cc = clampi(cc, 0, 127);
	if (n <= 1)
		return 0;
	if (centre < 0)
		return clampi(cc * n / 128, 0, n - 1);
	if (cc <= 63)
		return clampi(roundi(cc * centre / 63.f), 0, centre);
	return clampi(centre + roundi((cc - 64) * (n - 1 - centre) / 63.f), centre, n - 1);
}

// ------------------------------------------------------------------ engine
struct Engine {
	Model* m = nullptr;

	// options (menu)
	int clockRes = 0;  // RES_*

	// inputs set by the glue before process()
	float modIn[NUM_MODS] = {};  // volts
	float transpIn = 0.f;        // TRANSP input, volts: -5..+5 V = -2..+2 octaves in scale degrees

	// outputs: main note, third, fifth
	float pitchOut[NUM_VOICES] = {};
	bool gateOut = false;

	// display / state
	bool running = true;
	int curStep = -1;          // step being played (0..63), -1 before the first step
	bool curSilent = true;     // current step muted (prob) or tie on silence
	bool curTie = false;
	bool curMutated = false;
	int curAccum = 0;          // accumulator offset of the current step
	uint32_t pass = 0;
	uint32_t tickCount = 0;    // steps since reset
	float measuredBpm = 0.f;   // external clock, 0 = unknown
	float beatPhase = 0.f;     // 0..1 within the quarter note, for the screen
	int rangeFirst = 0, rangeLast = 15;  // effective range (0-based, after modulation)

	explicit Engine(Model* model = nullptr) : m(model) {}

	void setSampleRate(float sr) {
		sampleRate = sr > 1.f ? sr : 48000.f;
	}
	void seed(uint32_t s) {
		rng = s ? s : 0x1234567u;
	}

	void setRunning(bool r) {
		if (r && !running)
			phase = 1.0;  // internal clock: first step at once
		running = r;
		if (!running) {
			gateOut = false;
			swingPending = false;
		}
	}

	void reset() {
		started = false;
		pass = 0;
		tickCount = 0;
		rawTicks = 0;
		pulseIdx = -1;
		subLeft = 0;
		swingPending = false;
		phase = 1.0;
		curStep = -1;
		for (int i = 0; i < NUM_STEPS; ++i)
			accCount[i] = 0;
	}

	// Modulation value of a destination, -1..1 (sum of the 4 slots, clamped)
	float mod(int dest) const {
		float v = 0.f;
		for (int k = 0; k < NUM_MODS; ++k) {
			if (m->gi(G_DEST1 + k) == dest) {
				const float in = std::min(std::max(modIn[k] / 5.f, -1.f), 1.f);
				v += in * m->global[G_ATT1 + k];
			}
		}
		return std::min(std::max(v, -1.f), 1.f);
	}

	// TRANSP input in scale degrees: +-5 V = +-2 octaves of the scale
	int transposeInput() const {
		const float v = std::min(std::max(transpIn / 5.f, -1.f), 1.f);
		return roundi(v * 2.f * m->scaleN());
	}

	// Transposition in scale degrees (knob + modulation, then the TRANSP input)
	int transpose() const {
		return clampi(m->gi(G_TRANSP) + roundi(mod(D_TRANSP) * TRANSP_MAX), -2 * TRANSP_MAX, 2 * TRANSP_MAX) +
		       transposeInput();
	}

	void process(bool clockConnected, bool clockEdge) {
		++now;
		if (clockConnected) {
			if (clockEdge)
				externalPulse();
			if (subLeft > 0 && now >= subNext)
				fireSub();
		} else {
			const float bpm = tempoFromX(m->global[G_TEMPO]);
			stepLen = sampleRate * 60.f / (bpm * 4.f);
			if (running) {
				if (phase >= 1.0 - 1e-9) {
					phase -= 1.0;
					if (phase >= 1.0 || phase < 0.0)
						phase = 0.0;
					rawTick();
				}
				phase += 1.0 / stepLen;
			}
		}
		if (swingPending && now >= swingAt) {
			swingPending = false;
			doStep();
		}
		updateOutputs();
		if (stepLen > 0.f && running)
			beatPhase = std::fmod((float)((tickCount + 3u) % 4u) * 0.25f + (float)(now - stepStart) / (4.f * stepLen), 1.f);
	}

	// ---- internals (public for tests)
	struct Plan {
		int pos = 0;      // position in the range order
		int idx = 0;      // step 0..63
		uint32_t pass = 0;
		bool plays = true;
	};

	float sampleRate = 48000.f;
	int64_t now = 0;
	double phase = 1.0;        // internal clock, 1 = step due
	float stepLen = 6000.f;    // samples per step (last known)
	uint32_t rng = 0x1234567u;

	// external clock
	int64_t lastPulse = -1;
	float pulsePeriod = 0.f;
	int pulseIdx = -1;
	int subLeft = 0, subTotal = 0;
	int64_t subStart = 0, subNext = 0;
	float subGroupLen = 0.f;

	// swing
	uint32_t rawTicks = 0;
	bool swingPending = false;
	int64_t swingAt = 0;

	// sequence position
	bool started = false;
	Plan cur, next;
	int dirSign = 1;
	int rndCount = 0;
	uint8_t accCount[NUM_STEPS] = {};  // passes counted by the accumulator, per step

	// current step playback
	int64_t stepStart = 0;
	float curLen = 6000.f;
	int curRatchet = 1;
	float curFrac = 0.5f;
	bool holdToEnd = false;
	bool sounding = false;     // a note is sounding (for TIE / slide)
	float noteFrac = 0.5f;     // gate fraction of the sounding note (used by TIE)
	bool gateActive = false;   // this step produces a gate
	float glideFrom[NUM_VOICES] = {}, glideTo[NUM_VOICES] = {};
	float glideLen = 0.f;

	uint32_t rand32() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return rng;
	}
	float rand01() {
		return (rand32() >> 8) * (1.f / 16777216.f);
	}

	void externalPulse() {
		if (lastPulse >= 0) {
			const float p = (float)(now - lastPulse);
			if (p < sampleRate * 4.f)
				pulsePeriod = p;
		}
		lastPulse = now;
		if (pulsePeriod > 0.f) {
			const float spp = (float)(RES_NUM[clockRes]) / RES_DEN[clockRes];  // steps per pulse
			measuredBpm = sampleRate * 60.f / pulsePeriod * spp / 4.f;
		}
		if (!running)
			return;
		const int d = divFromX(m->global[G_TEMPO]);
		int p = RES_NUM[clockRes] * DIV_NUM[d];
		int q = RES_DEN[clockRes] * DIV_DEN[d];
		for (int g = 2; g <= 8; ++g)
			while (p % g == 0 && q % g == 0) {
				p /= g;
				q /= g;
			}
		pulseIdx = (pulseIdx + 1) % q;
		if (pulseIdx != 0)
			return;
		subTotal = p;
		subLeft = (pulsePeriod > 0.f || p == 1) ? p : 1;
		subStart = now;
		subGroupLen = pulsePeriod * q;
		subNext = now;
		if (subGroupLen > 0.f)
			stepLen = subGroupLen / p;
		fireSub();
	}

	void fireSub() {
		--subLeft;
		rawTick();
		const int k = subTotal - subLeft;
		subNext = subStart + (int64_t)(subGroupLen * k / subTotal);
	}

	void rawTick() {
		if (swingPending) {
			swingPending = false;
			doStep();
		}
		const bool odd = (rawTicks & 1u) != 0;
		++rawTicks;
		const float swing = std::min(std::max(m->swing, 50.f), 75.f) / 100.f;
		if (odd && swing > 0.501f) {
			swingPending = true;
			swingAt = now + (int64_t)((swing - 0.5f) * 2.f * stepLen);
		} else {
			doStep();
		}
	}

	// Effective range after modulation, as first/last 0-based
	void range(int& a, int& b, int& len, int& sgn, int& shift) {
		const float mf = mod(D_FIRST), ml = mod(D_LAST), ms = mod(D_SHIFT);
		a = clampi(m->gi(G_FIRST) + roundi(mf * 63.f), 1, 64) - 1;
		b = clampi(m->gi(G_LAST) + roundi(ml * 63.f), 1, 64) - 1;
		len = std::abs(b - a) + 1;
		sgn = a <= b ? 1 : -1;
		shift = posMod(m->gi(G_SHIFT) + roundi(ms * 63.f), len);
		rangeFirst = a;
		rangeLast = b;
	}

	bool rollPlays(int idx, uint32_t ps) {
		int code = m->prob[idx];
		const int div = probDivisor(code);
		if (div > 0)
			return ps % (uint32_t)div == 0;
		code = clampi(code + roundi(mod(D_PROB) * 10.f), 0, PROB_PCT_MAX);
		if (code >= PROB_PCT_MAX)
			return true;
		if (code <= 0)
			return false;
		return rand01() < code * 0.1f;
	}

	// First plan after a reset
	Plan startPlan() {
		int a, b, len, sgn, shift;
		range(a, b, len, sgn, shift);
		Plan p;
		const int dir = m->gi(G_DIR);
		p.pos = dir == DIR_REVERSE ? len - 1 : 0;
		dirSign = 1;
		rndCount = 0;
		p.pass = 0;
		p.idx = a + posMod(p.pos + shift, len) * sgn;
		p.plays = rollPlays(p.idx, p.pass);
		return p;
	}

	Plan advance(const Plan& c) {
		int a, b, len, sgn, shift;
		range(a, b, len, sgn, shift);
		Plan p;
		p.pass = c.pass;
		int pos = clampi(c.pos, 0, len - 1);
		switch (m->gi(G_DIR)) {
			default:
			case DIR_FORWARD:
				if (++pos >= len) {
					pos = 0;
					++p.pass;
				}
				break;
			case DIR_REVERSE:
				if (--pos < 0) {
					pos = len - 1;
					++p.pass;
				}
				break;
			case DIR_PINGPONG:
				if (len == 1) {
					pos = 0;
					++p.pass;
				} else {
					if (pos >= len - 1)
						dirSign = -1;
					pos += dirSign;
					if (pos >= len - 1) {
						pos = len - 1;
						dirSign = -1;
					} else if (pos <= 0) {
						pos = 0;
						dirSign = 1;
						++p.pass;
					}
				}
				break;
			case DIR_PINGPONG2:
				if (dirSign > 0) {
					if (pos >= len - 1)
						dirSign = -1;
					else
						++pos;
				} else {
					if (pos <= 0) {
						dirSign = 1;
						++p.pass;
					} else {
						--pos;
					}
				}
				break;
			case DIR_RANDOM:
			case DIR_BROWNIAN:
				if (m->gi(G_DIR) == DIR_RANDOM)
					pos = (int)(rand32() % (uint32_t)len);
				else
					pos = posMod(pos + (int)(rand32() % 3u) - 1, len);
				if (++rndCount >= len) {
					rndCount = 0;
					++p.pass;
				}
				break;
		}
		p.pos = pos;
		p.idx = a + posMod(pos + shift, len) * sgn;
		p.plays = rollPlays(p.idx, p.pass);
		return p;
	}

	int effGate(int idx) {  // 1..16 (not for TIE steps)
		return clampi(m->gate[idx] + roundi(mod(D_GATE) * 16.f), 1, GATE_MAX);
	}

	// Accumulator: offset of this pass, then advance the step's counter (0, 1 .. |a|, 0 ...)
	int accumulate(int i) {
		const int a = clampi(m->accum[i] + roundi(mod(D_ACCUM) * ACCUM_MAX), -ACCUM_MAX, ACCUM_MAX);
		if (a == 0) {
			accCount[i] = 0;
			return 0;
		}
		const int n = std::abs(a);
		if (accCount[i] > n)
			accCount[i] = 0;
		const int off = a > 0 ? accCount[i] : -(int)accCount[i];
		accCount[i] = (uint8_t)((accCount[i] + 1) % (n + 1));
		return off;
	}

	void doStep() {
		if (!running)
			return;
		if (!started) {
			next = startPlan();
			started = true;
		}
		cur = next;
		next = advance(cur);
		pass = cur.pass;
		curStep = cur.idx;

		const int i = cur.idx;
		const bool tie = m->gate[i] == GATE_TIE;
		++tickCount;

		stepStart = now;
		curLen = stepLen > 1.f ? stepLen : sampleRate * 0.125f;
		holdToEnd = false;
		curTie = tie;
		curMutated = false;

		// look-ahead: the next step continues this note (TIE) or slides into it
		bool nextLegato = false;
		if (next.plays) {
			const int j = next.idx;
			nextLegato = m->gate[j] == GATE_TIE ||
			             clampi(m->slide[j] + roundi(mod(D_SLIDE) * 10.f), 0, SLIDE_MAX) > 0;
		}

		// pitch is kept unless a new note starts below (a glide always ends within its step)
		for (int v = 0; v < NUM_VOICES; ++v)
			glideFrom[v] = glideTo[v];
		glideLen = 0.f;

		if (!cur.plays) {
			gateActive = false;
			sounding = false;
			curSilent = true;
		} else if (tie) {
			// continue the sounding note (if any) over this step
			gateActive = sounding;
			curSilent = !sounding;
			curRatchet = 1;
			curFrac = noteFrac;
			holdToEnd = sounding && (nextLegato || noteFrac >= 1.f);
		} else {
			const int n = m->scaleN();
			curAccum = accumulate(i);
			int deg = m->note[i] + curAccum + transpose() + roundi(mod(D_NOTE) * 2.f * n);
			const float mp = std::min(std::max(m->mutate[i] * 0.05f + mod(D_MUTATE), 0.f), 1.f);
			if (mp > 0.f && rand01() < mp) {
				const int A = std::max(1, roundi(mp * n));
				const int off = 1 + (int)(rand32() % (uint32_t)A);
				deg += (rand32() & 1u) ? off : -off;
				curMutated = true;
			}
			const int sl = clampi(m->slide[i] + roundi(mod(D_SLIDE) * 10.f), 0, SLIDE_MAX);
			const bool glide = sl > 0 && sounding;
			for (int v = 0; v < NUM_VOICES; ++v) {
				const float target = m->pitch(deg + VOICE_DEGREES[v]);
				glideFrom[v] = glide ? pitchOut[v] : target;
				glideTo[v] = target;
			}
			glideLen = glide ? sl * 0.1f * curLen : 0.f;
			const int g = effGate(i);
			const int r = clampi(m->ratchet[i] + roundi(mod(D_RATCHET) * 3.f), 1, 4);
			curRatchet = r;
			curFrac = g / 16.f;
			if (r > 1 && g >= GATE_MAX)
				curFrac = 0.9f;
			noteFrac = g / 16.f;
			gateActive = true;
			holdToEnd = nextLegato || (r == 1 && g >= GATE_MAX);
			sounding = true;
			curSilent = false;
		}
	}

	void updateOutputs() {
		// pitch (glide)
		const float t0 = glideLen > 0.f ? (float)(now - stepStart) / glideLen : 1.f;
		for (int v = 0; v < NUM_VOICES; ++v)
			pitchOut[v] = t0 >= 1.f ? glideTo[v] : glideFrom[v] + (glideTo[v] - glideFrom[v]) * t0;
		if (!running || !gateActive || curStep < 0) {
			gateOut = false;
			return;
		}
		const float t = (float)(now - stepStart);
		if (t >= 2.f * curLen) {  // clock stopped: release
			gateOut = false;
			return;
		}
		const float sub = curLen / curRatchet;
		int k = (int)(t / sub);
		if (k >= curRatchet) {
			gateOut = holdToEnd;
			return;
		}
		if (k == curRatchet - 1 && holdToEnd) {
			gateOut = true;
			return;
		}
		gateOut = (t - k * sub) < curFrac * sub;
	}
};

}  // namespace seqlab
