// Ambre - DSP core: two morphing analog-style oscillators, drive, multimode filter and VCA.
// Pure C++11 (no VCV Rack dependency), testable on a desktop, meant to run on the 4ms MetaModule.
// No allocation in process(). Spec: docs/Specs/Ambre_Specs.md
// License: GPL-3.0-or-later (see LICENSE)
//
//   OSC 1 ─┬─► osc1
//     ▲│   │  (+ SUB 1)
//   FM▼│FM ├─► MIX (+ noise) ─► FILTER + DRIVE ─► AMP ─► out
//   OSC 2 ─┴─► osc2 (+ SUB 2)
//
// - Waveforms are piecewise linear; jumps and corners are band-limited (dsp/Blep.hpp).
// - Oscillators, drive and filter run at 2x the sample rate (Params::hq).
// - Pitch, WAVE, SHAPE and the envelopes are computed at every sample; filter coefficients and
//   knob smoothing every CTRL samples, with linear ramps in between.
// - Signals: 1.0 = 5 V.
#pragma once

#include "dsp/Blep.hpp"
#include "dsp/HalfBand47.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace ambre {

constexpr float TWO_PI = 6.28318530717959f;
constexpr int CTRL = 8; // control period, in samples

// ---------------------------------------------------------------------------
// Calibration constants
// ---------------------------------------------------------------------------
namespace cal {
constexpr float WIDTH_MARGIN = 0.03f;  // pulses stay between 3 % and 97 %: never silent
constexpr float TRI_MARGIN   = 0.01f;
constexpr float SINE_MARGIN  = 0.1f;   // softer limit: a skewed sine stays round, without aliasing
constexpr float TPULSE_START = 0.35f;  // level at the start of the sloping part (it ends at 1)
constexpr float MIX_GAIN     = 0.55f;
constexpr float LEVEL_UNITY  = 0.75f;  // LEVEL knob position for unity gain (square law)
constexpr float FM_MAX       = 4.f;    // index at 100 %: deviation = FM_MAX x frequency of the modulator
constexpr float ENV_OCT      = 8.f;
constexpr float DRIVE_IN_DB  = 30.f;   // DRIVE -100 %: gain into the saturation inside the filter
constexpr float DRIVE_OUT_DB = 30.f;   // DRIVE +100 %: gain into the clipper after the filter
constexpr float HEADROOM     = 4.f;    // level of the ladder saturation at DRIVE 0
constexpr float DC_HZ        = 3.f;
constexpr float SMOOTH_S     = 0.006f;
constexpr float TYPE_FADE_S  = 0.004f;
constexpr float DECLICK_S    = 0.0005f; // each of the two poles after the amp envelope
constexpr float DRIFT_HZ     = 0.15f;
constexpr float CRUSH_TOP    = 48000.f; // noise COLOR, right half: rate of the sample & hold, from here...
constexpr float CRUSH_OCT    = 8.9f;    // ...down by this many octaves (100 Hz)
} // namespace cal

inline float clampf(float x, float lo, float hi) {
	return !(x > lo) ? lo : (x < hi ? x : hi); // NaN gives lo
}

// 2^x, relative error < 1e-6 (0.002 cent).
inline float exp2f_(float x) {
	x = clampf(x, -60.f, 60.f);
	int32_t i = (int32_t) (x + (x < 0.f ? -0.5f : 0.5f));
	const float f = (x - (float) i) * 0.69314718f;
	const float p = 1.f + f * (1.f + f * (0.5f + f * (0.16666667f + f * (0.041666667f + f * (0.0083333333f + f * 0.0013888889f)))));
	const uint32_t bits = (uint32_t) (i + 127) << 23;
	float s;
	std::memcpy(&s, &bits, sizeof(s));
	return p * s;
}
inline double floor_(double x) { // |x| < 2^31, no library call
	const double i = (double) (int32_t) x;
	return i > x ? i - 1. : i;
}
inline float sinQuarter(float x) { // sin(πx/2), |x| <= 1, error < 4e-6
	const float t = 1.57079633f * x, t2 = t * t;
	return t * (1.f + t2 * (-0.16666667f + t2 * (0.0083333333f + t2 * (-0.00019841270f + t2 * 2.7557319e-6f))));
}
inline float sat(float x) { // tanh-like, exactly ±1 from |x| = 3
	x = clampf(x, -3.f, 3.f);
	return x * (27.f + x * x) / (27.f + 9.f * x * x);
}

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(seed) {}
	inline float next() { // [-1, 1)
		s ^= s << 13; s ^= s >> 17; s ^= s << 5;
		return (float) (int32_t) s * (1.f / 2147483648.f);
	}
};

struct Ramp { // linear ramp over one control period
	float v, inc;
	Ramp() : v(0.f), inc(0.f) {}
	inline void to(float target, float invN) { inc = (target - v) * invN; }
	inline float next() { v += inc; return v; }
};

struct DcBlock {
	float x1, y1;
	DcBlock() : x1(0.f), y1(0.f) {}
	inline float process(float x, float r) {
		y1 = x - x1 + r * y1 + 1e-20f;
		x1 = x;
		return y1;
	}
};

// ---------------------------------------------------------------------------
// Waveform: crossfade of two neighbours among sine, triangle, saw, transistor pulse, pulse.
// All five share one phase: their fundamentals stay aligned (-sin) when SHAPE is at the centre.
// ---------------------------------------------------------------------------
struct Wave {
	enum { SINE = 0, TRI, SAW, TPULSE, PULSE };
	float w[5];         // weights
	float shift;        // second saw, in cycles (signed)
	float width;        // high part of the pulses
	double edge[5];     // 0: start of cycle; 1: second saw; 2: rise of the pulses; 3, 4: triangle corners
	float up, down;     // triangle slopes, per cycle
	float sineRise, sineUp, sineDown; // the sine is a triangle bent by sin(πx/2), with its own corners
	float tslope, meanT, meanP;

	Wave() { set(0.f, 0.f); }

	void set(float wave, float shape) { // wave 0..1, shape -1..1
		wave = clampf(wave, 0.f, 1.f) * 4.f;
		shape = clampf(shape, -1.f, 1.f);
		const int i = wave >= 3.f ? 3 : (int) wave;
		const float f = wave - (float) i;
		w[0] = w[1] = w[2] = w[3] = w[4] = 0.f;
		w[i] = 1.f - f;
		w[i + 1] = f;

		shift = shape;
		width = 0.5f + (0.5f - cal::WIDTH_MARGIN) * shape;
		edge[0] = 0.;
		edge[1] = -(double) shift;
		edge[2] = 1. - (double) width;
		if (w[TRI] > 0.f) {
			const float rise = 0.5f + (0.5f - cal::TRI_MARGIN) * shape;
			up = 2.f / rise;
			down = -2.f / (1.f - rise);
			edge[3] = 0.5 - 0.5 * (double) rise;
			edge[4] = 0.5 + 0.5 * (double) rise;
		}
		else { up = down = 0.f; edge[3] = 0.25; edge[4] = 0.75; }
		sineRise = 0.5f + (0.5f - cal::SINE_MARGIN) * shape;
		sineUp = 2.f / sineRise;
		sineDown = -2.f / (1.f - sineRise);
		tslope = (1.f - cal::TPULSE_START) / width;
		meanT = 0.5f * (1.f + cal::TPULSE_START) * width - (1.f - width);
		meanP = 2.f * width - 1.f;
	}

	inline bool high(double p) const { return p >= edge[2]; }

	inline float value(double pd) const {
		const float p = (float) pd;
		float y = 0.f;
		if (w[SINE] > 0.f) {
			const float h = 0.5f * sineRise;
			y += w[SINE] * sinQuarter(p < 0.5f - h ? sineDown * p : (p < 0.5f + h ? sineUp * (p - 0.5f) : sineDown * (p - 1.f)));
		}
		if (w[TRI] > 0.f)
			y += w[TRI] * (pd < edge[3] ? down * p : (pd < edge[4] ? up * (p - 0.5f) : down * (p - 1.f)));
		if (w[SAW] > 0.f) {
			double q = pd - edge[1];
			q -= floor_(q);
			y += w[SAW] * (p + (float) q - 1.f);
		}
		const bool h = high(pd);
		if (w[TPULSE] > 0.f)
			y += w[TPULSE] * ((h ? cal::TPULSE_START + (float) (pd - edge[2]) * tslope : -1.f) - meanT);
		if (w[PULSE] > 0.f)
			y += w[PULSE] * ((h ? 1.f : -1.f) - meanP);
		return y;
	}
	// Jump and change of slope when the phase goes up through an edge.
	inline bool corner(int e, float& jump, float& bend) const {
		switch (e) {
			case 0:
				jump = -w[SAW] - 2.f * (w[TPULSE] + w[PULSE]);
				bend = -w[TPULSE] * tslope;
				return true;
			case 1: jump = -w[SAW]; bend = 0.f; return w[SAW] > 0.f;
			case 2:
				jump = (1.f + cal::TPULSE_START) * w[TPULSE] + 2.f * w[PULSE];
				bend = w[TPULSE] * tslope;
				return true;
			case 3: jump = 0.f; bend = w[TRI] * (up - down); return w[TRI] > 0.f;
			default: jump = 0.f; bend = w[TRI] * (down - up); return w[TRI] > 0.f;
		}
	}
};

// Level compensation over WAVE x SHAPE, towards the level of a plain saw.
struct LevelTable {
	static constexpr int NW = 24, NS = 32;
	float g[NW + 1][NS + 1];
	LevelTable() {
		Wave o;
		for (int i = 0; i <= NW; ++i)
			for (int j = 0; j <= NS; ++j) {
				o.set((float) i / NW, 2.f * (float) j / NS - 1.f);
				float e = 0.f, m = 0.f, pk = 0.f;
				const int N = 400;
				for (int n = 0; n < N; ++n) {
					const float y = o.value(((double) n + 0.5) / N);
					m += y; e += y * y;
					pk = std::fabs(y) > pk ? std::fabs(y) : pk;
				}
				m /= (float) N;
				const float rms = std::sqrt(e / (float) N - m * m);
				const float want = std::pow(0.57735f / rms, 0.85f);
				g[i][j] = want < 2.3f / pk ? want : 2.3f / pk; // narrow pulses: limited peak
			}
	}
	inline float read(float wave, float shape) const {
		const float x = clampf(wave, 0.f, 1.f) * (float) NW, y = (clampf(shape, -1.f, 1.f) + 1.f) * 0.5f * (float) NS;
		const int i = x >= (float) NW ? NW - 1 : (int) x, j = y >= (float) NS ? NS - 1 : (int) y;
		const float fx = x - (float) i, fy = y - (float) j;
		const float a = g[i][j] + fy * (g[i][j + 1] - g[i][j]);
		const float b = g[i + 1][j] + fy * (g[i + 1][j + 1] - g[i + 1][j]);
		return a + fx * (b - a);
	}
};
inline const LevelTable& levelTable() {
	static const LevelTable t; // shared by all instances; built by the first Engine constructor
	return t;
}

// ---------------------------------------------------------------------------
// Oscillator
// ---------------------------------------------------------------------------
struct Osc {
	double phase;
	Wave wave;        // at the end of the current step
	nto::Blep blep;

	Osc() : phase(0.) {}
	void reset() { phase = 0.; blep.reset(); }

	// One step. `next`: waveform at the end of the step. `inc` may be negative (FM through zero).
	// An edge moved by the modulation of SHAPE is dated at its real crossing.
	inline void step(double inc, const Wave& next) {
		const double p0 = phase, p1 = phase + inc;
		for (int e = 0; e < 5; ++e) {
			float jump, bend;
			if (!next.corner(e, jump, bend)) continue;
			const double r0 = p0 - wave.edge[e], r1 = p1 - next.edge[e];
			const double f0 = floor_(r0), f1 = floor_(r1);
			if (f0 == f1) continue;
			const float n = (float) (f1 - f0);
			const double bound = n > 0.f ? f1 : f0;
			const float x = clampf(1.f - (float) ((bound - r0) / (r1 - r0)), 0.f, 0.999999f);
			if (jump != 0.f) blep.step(n * jump, x);
			if (bend != 0.f) blep.ramp(n * bend * (float) inc, x);
		}
		phase = p1 - floor_(p1);
		wave = next;
	}
	inline float out() { return blep.tick(wave.value(phase)); }
};

// Sub-oscillator: follows the note, not the FM. Keeps the low end steady.
struct Sub {
	enum Type { OFF = 0, OCT1, OCT2, PULSE2, FIFTH };
	double phase;
	int type;
	float gain; // fades out before the type changes
	nto::Blep blep;
	Sub() : phase(0.), type(OFF), gain(0.f) {}
	inline float process(double inc, int want, float slew) {
		if (want != type) {
			gain -= slew;
			if (gain <= 0.f) { gain = 0.f; type = want; blep.reset(); }
		}
		else if (gain < 1.f) gain = gain + slew > 1.f ? 1.f : gain + slew;
		if (type == OFF) return 0.f;
		static const float ratio[5] = {0.f, 0.5f, 0.25f, 0.25f, 2.f / 3.f};
		static const float duty[5] = {0.5f, 0.5f, 0.5f, 0.25f, 1.f / 3.f};
		static const float level[5] = {0.f, 0.65f, 0.65f, 0.72f, 0.68f};
		const double d = type == FIFTH ? inc * (2. / 3.) : inc * (double) ratio[type];
		const double w = (double) duty[type];
		const double p = phase + d;
		if (d > 0.) {
			if (phase < w && p >= w) blep.step(-2.f, clampf((float) ((p - w) / d), 0.f, 0.999999f));
			if (p >= 1.) blep.step(2.f, clampf((float) ((p - 1.) / d), 0.f, 0.999999f));
		}
		phase = p >= 1. ? p - 1. : p;
		return blep.tick((phase < w ? 1.f : -1.f) - (2.f * duty[type] - 1.f)) * level[type] * gain;
	}
};

// ---------------------------------------------------------------------------
// ADSR envelope, every segment from linear to exponential (CURVE)
// ---------------------------------------------------------------------------
struct Envelope {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	Stage stage;
	float v, d, ka, kd, kr;
	float over, under; // how far beyond the end each segment aims
	bool hold;
	Envelope() : stage(IDLE), v(0.f), d(0.f), ka(1.f), kd(1.f), kr(1.f), over(0.3f), under(0.03f), hold(false) {}

	static float coef(float seconds, float rate, float aim) {
		return 1.f - std::exp(-std::log((1.f + aim) / aim) / (seconds * rate));
	}
	void setTimes(float a, float dec, float r, float curve, float rate) {
		over = std::pow(10.f, 2.f - 2.5f * curve);
		under = std::pow(10.f, 2.f - 5.f * curve);
		ka = coef(a, rate, over);
		kd = coef(dec, rate, under);
		kr = coef(r, rate, under);
	}
	inline float next(float sustain) {
		switch (stage) {
			case ATTACK:
				v += ka * (1.f + over - v);
				if (v >= 1.f) { v = 1.f; d = 1.f; stage = DECAY; }
				break;
			case DECAY: {
				d -= kd * (d + under);
				if (d < 0.f) d = 0.f;
				const float target = sustain + (1.f - sustain) * d;
				v += 0.05f * (target - v); // smooths moves of the SUSTAIN knob
				break;
			}
			case RELEASE:
				if (hold) break;
				v -= kr * (v + under);
				if (v < 1e-5f) { v = 0.f; stage = IDLE; }
				break;
			default: break;
		}
		return v;
	}
};

// ---------------------------------------------------------------------------
// Parameters (final values: knobs + CVs, unless noted)
// ---------------------------------------------------------------------------
enum FilterType { LP24 = 0, LP12, LP6, BP, HP6, HP12, NOTCH, PEAK, NUM_TYPES };

struct OscParams {
	float tune;       // volts: OCT + TUNE + FINE
	bool track;       // follows V/OCT (KBT)
	float wave;       // knob: 0..1 (smoothed here)
	float waveCv;     // added after the smoothing: may be an audio signal
	float shape;      // -1..1, CV only, not smoothed: may be an audio signal
	float fm;         // 0..1: FM of this oscillator by the other one
	int sub;          // Sub::Type
	float subLevel, level; // 0..1
	OscParams()
		: tune(0.f), track(true), wave(0.5f), waveCv(0.f), shape(0.f), fm(0.f),
		  sub(Sub::OFF), subLevel(0.7f), level(0.75f) {}
};

struct Params {
	OscParams osc[2];
	float voct; // volts, 0 = C4
	float color, noise;  // -1..1: red, pink, white at the centre, then slower and slower sample & hold; 0..1
	float cutoff;        // log2(Hz), CV included
	float res;
	int type;
	float drive;         // -1..1
	float key;           // 0..2
	float fEnv;          // -1..1
	float fAtk, fDec, fSus, fRel, curve;
	float envWave, envShape; // -1..1
	float aAtk, aDec, aSus, aRel;
	bool relInf;         // RELEASE at the end stop
	float volume, velocity; // 0..1
	bool drone;          // GATE not patched
	bool gate;
	bool envFromZero;
	float drift;         // cents
	bool oscOuts;        // osc1 or osc2 patched
	bool hq;
	Params()
		: voct(0.f), color(0.f), noise(0.f), cutoff(14.2877f), res(0.f), type(LP24), drive(0.f), key(0.f), fEnv(0.f),
		  fAtk(0.005f), fDec(0.5f), fSus(0.f), fRel(0.5f), curve(0.7f), envWave(0.f), envShape(0.f), aAtk(0.005f),
		  aDec(0.5f), aSus(1.f), aRel(0.3f), relInf(false), volume(0.8f), velocity(1.f), drone(true), gate(false),
		  envFromZero(false), drift(1.5f), oscOuts(true), hq(true) {
		osc[1].tune = 0.03f / 12.f; // 3 cents: slow beating
	}
};

struct Output {
	float out, osc1, osc2; // nominal peak: 1
	float env;             // 0..1
};

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------
class Engine {
public:
	Engine() : tab(levelTable()), deci(nto::Decimator::coefs()), rng(0x1F123BB5u), driftRng(0x9E3779B9u) {
		buildDriveTables();
		setSampleRate(48000.f);
		reset();
	}

	enum { NUM_TIMES = 7 };
	void setSampleRate(float sr) {
		sampleRate = sr;
		invRate = 1.f / sr;
		smooth = 1.f - std::exp(-(float) CTRL / (cal::SMOOTH_S * sr));
		typeSmooth = 1.f - std::exp(-(float) CTRL / (cal::TYPE_FADE_S * sr));
		declick = 1.f - std::exp(-1.f / (cal::DECLICK_S * sr));
		slew10 = 1.f - std::exp(-1.f / (0.01f * sr));
		const float a = 1.f - std::exp(-TWO_PI * cal::DRIFT_HZ * (float) CTRL / sr);
		driftA = a;
		driftNorm = std::sqrt(3.f * (2.f - a) / a); // unit RMS
		for (int i = 0; i < NUM_TIMES; ++i) times[i] = -1.f;
		first = true;
	}

	void reset() {
		for (int i = 0; i < 2; ++i) {
			osc[i].reset();
			sub[i] = Sub();
			drift[i] = 0.f;
		}
		envF = envA = Envelope();
		for (int i = 0; i < NUM_TIMES; ++i) times[i] = -1.f;
		counter = 0;
		lastGate = false;
		noiseClock = 1.f;
		noiseHeld = 0.f;
		ampMid = ampOut = 0.f;
		clearSignal();
		first = true;
	}

	Output process(const Params& p) {
		gates(p);
		if (counter == 0) control(p);
		if (++counter >= CTRL) counter = 0;

		// Envelopes
		float fe, amp;
		if (p.drone) {
			envF.v += slew10 * (p.fSus - envF.v);
			envA.v += slew10 * (1.f - envA.v);
			fe = envF.v;
			amp = envA.v;
		}
		else {
			fe = envF.next(p.fSus);
			amp = envA.next(p.aSus);
		}
		ampMid += declick * (amp - ampMid);
		ampOut += declick * (ampMid - ampOut);
		const bool quiet = !p.drone && envA.stage == Envelope::IDLE && ampOut < 1e-5f;

		Output o;
		o.out = o.osc1 = o.osc2 = 0.f;
		o.env = fe;

		// Pitch and waveforms, at the end of this sample
		float freq[2], gainO[2];
		pitch(p, freq);
		Wave target[2];
		for (int i = 0; i < 2; ++i) {
			const OscParams& q = p.osc[i];
			const float wv = clampf(wKnob[i].next() + fe * eWave.next0(i) + q.waveCv, 0.f, 1.f);
			const float sh = clampf(fe * eShape.next0(i) + q.shape, -1.f, 1.f);
			wvNow[i] = wv;
			shNow[i] = sh;
			gainO[i] = tab.read(wv, sh);
		}

		if (quiet && !p.oscOuts) { // nothing to hear: the phases keep running, nothing else
			for (int i = 0; i < 2; ++i) {
				osc[i].phase += (double) (freq[i] * invRate);
				osc[i].phase -= floor_(osc[i].phase);
				wvOld[i] = wvNow[i];
				shOld[i] = shNow[i];
				osc[i].wave.set(wvNow[i], shNow[i]);
			}
			if (!cleared) clearSignal();
			skipRamps();
			return o;
		}
		cleared = false;

		const float noise = noiseSample(p);

		const float fm1 = rFm[0].next(), fm2 = rFm[1].next();
		const float s1 = subL[0].next(), s2 = subL[1].next(), l1 = lev[0].next(), l2 = lev[1].next();
		const float ng = rNoise.next();
		FilterRamp f;
		f.g = cut.next(); f.k24 = k24.next(); f.k2 = k2.next(); f.lad = wLad.next(); f.lp = mLp.next(); f.bp = mBp.next();
		f.hp = mHp.next(); f.open = open.next(); f.in = inG.next(); f.inW = inW.next(); f.inv = inC.next();
		f.clipW = clW.next(); f.clipG = clG.next(); f.clipC = clC.next();

		for (int n = 0; n < os; ++n) {
			for (int i = 0; i < 2; ++i) {
				if (os == 2 && n == 0) target[i].set(0.5f * (wvOld[i] + wvNow[i]), 0.5f * (shOld[i] + shNow[i]));
				else target[i].set(wvNow[i], shNow[i]);
			}
			// FM both ways: each oscillator hears the previous sample of the other one. The modulators have no
			// DC and their depth follows their note, not their own FM: the average pitches do not move.
			const double note1 = (double) (freq[0] * invOsr), note2 = (double) (freq[1] * invOsr);
			double inc1 = note1, inc2 = note2;
			if (fm1 > 1e-6f) inc1 = limit(note1 + (double) (fm1 * fmSig[1]) * note2);
			if (fm2 > 1e-6f) inc2 = limit(note2 + (double) (fm2 * fmSig[0]) * note1);
			osc[0].step(inc1, target[0]);
			osc[1].step(inc2, target[1]);

			const float y1 = osc[0].out() * gainO[0], y2 = osc[1].out() * gainO[1];
			fmSig[0] = dcF[0].process(y1, dcR);
			fmSig[1] = dcF[1].process(y2, dcR);
			const float u1 = s1 * sub[0].process(note1, p.osc[0].sub, subSlew);
			const float u2 = s2 * sub[1].process(note2, p.osc[1].sub, subSlew);

			if (!quiet) {
				float s = cal::MIX_GAIN * (l1 * y1 + u1 + l2 * y2 + u2) + ng * noise;
				s = filter(dcM.process(s, dcR), f);
				if (os == 2) dS.push(s); else o.out = s;
			}
			const float a = dcX.process(y1 + u1, dcR), b = dcY.process(y2 + u2, dcR);
			if (os == 2) { dX.push(a); dY.push(b); }
			else { o.osc1 = a; o.osc2 = b; }
		}
		for (int i = 0; i < 2; ++i) { wvOld[i] = wvNow[i]; shOld[i] = shNow[i]; }

		if (os == 2) {
			if (!quiet) o.out = dS.read(deci);
			if (p.oscOuts) { o.osc1 = dX.read(deci); o.osc2 = dY.read(deci); }
		}
		const float gain = ampOut * rVol.next();
		o.out = quiet ? 0.f : soft(o.out * gain);
		o.osc1 = soft(o.osc1);
		o.osc2 = soft(o.osc2);
		return o;
	}

	float envLevel() const { return envF.v; }
	float ampLevel() const { return envA.v; }

private:
	enum { S_WAVE0, S_WAVE1, S_SUB0, S_SUB1, S_LEV0, S_LEV1, S_FM0, S_FM1, S_EW, S_ES, S_NOISE, S_VOL, S_CUT, S_RES,
		S_DRIVE, S_KEY, S_FENV, S_VEL, NUM_SMOOTH };
	struct FilterRamp { float g, k24, k2, lad, lp, bp, hp, open, in, inW, inv, clipW, clipG, clipC; };
	static inline double limit(double inc) { return inc > 0.45 ? 0.45 : (inc < -0.45 ? -0.45 : inc); }
	// One ramp read by both oscillators.
	struct SharedRamp : Ramp {
		inline float next0(int i) { return i == 0 ? next() : v; }
	};

	const LevelTable& tab;
	const float* deci;
	float sampleRate, invRate, invOsr, smooth, typeSmooth, declick, slew10;
	int os, counter;
	bool first, lastGate, cleared;

	Osc osc[2];
	Sub sub[2];
	float drift[2], driftA, driftNorm;
	float wvOld[2], wvNow[2], shOld[2], shNow[2];
	float fmSig[2], subSlew;

	Envelope envF, envA;
	float times[NUM_TIMES];
	float ampMid, ampOut;
	float voctNow;
	float noiseClock, noiseHeld, pink[3], red;
	Rng rng, driftRng;

	// Smoothed knobs (control rate), then linear ramps
	float sm[NUM_SMOOTH];
	Ramp wKnob[2], subL[2], lev[2], rFm[2];
	SharedRamp eWave, eShape;
	Ramp rNoise, rVol;
	Ramp cut, k24, k2, wLad, mLp, mBp, mHp, open, inG, inW, inC, clW, clG, clC;
	float wT[4], openS;

	float lad[4], ic1, ic2, clipX, satX, satF;
	float dcR;
	DcBlock dcX, dcY, dcM, dcF[2], dcC;
	nto::Decimator dX, dY, dS;
	float compIn[33], compOut[33];

	void clearSignal() {
		for (int i = 0; i < 2; ++i) { osc[i].blep.reset(); sub[i].blep.reset(); fmSig[i] = 0.f; dcF[i] = DcBlock(); }
		for (int i = 0; i < 4; ++i) lad[i] = 0.f;
		ic1 = ic2 = clipX = satX = 0.f;
		satF = 1.f;
		pink[0] = pink[1] = pink[2] = red = 0.f;
		dcX = dcY = dcM = dcC = DcBlock();
		dX.reset(); dY.reset(); dS.reset();
		cleared = true;
	}

	static float soft(float x) { // transparent up to 1.7 (8.5 V), then towards 2.2
		const float a = std::fabs(x);
		if (a <= 1.7f) return x;
		const float t = a - 1.7f;
		const float y = 1.7f + t / (1.f + 2.f * t);
		return x < 0.f ? -y : y;
	}

	// ---- notes
	void gates(const Params& p) {
		envA.hold = p.relInf;
		const bool gate = p.gate && !p.drone;
		if (gate && !lastGate) {
			envF.stage = envA.stage = Envelope::ATTACK;
			if (p.envFromZero) { envF.v = 0.f; envA.v = 0.f; } // the two smoothing poles avoid the click
			counter = 0; // filter and levels follow the new note at once
		}
		lastGate = gate;
		if (!gate) {
			if (envF.stage == Envelope::ATTACK || envF.stage == Envelope::DECAY) envF.stage = Envelope::RELEASE;
			// RELEASE at infinity ignores the end of the gate: the envelope stays at SUSTAIN.
			if (!p.relInf && (envA.stage == Envelope::ATTACK || envA.stage == Envelope::DECAY)) envA.stage = Envelope::RELEASE;
		}
		if (p.drone) { // leaving drone mode starts a normal release
			envF.stage = envA.stage = Envelope::DECAY;
			envF.d = 0.f;
			envA.d = 1.f;
		}
	}

	inline void pitch(const Params& p, float* freq) {
		voctNow = clampf(p.voct, -8.f, 8.f);
		for (int i = 0; i < 2; ++i) {
			const float v = p.osc[i].tune + (p.osc[i].track ? voctNow : 0.f) + p.drift * (1.f / 1200.f) * drift[i];
			freq[i] = clampf(261.6256f * exp2f_(v), 0.f, 0.45f * sampleRate);
		}
	}

	inline float noiseSample(const Params& p) {
		if (rNoise.v < 1e-6f && rNoise.inc <= 0.f) return 0.f;
		noiseClock += noiseInc;
		if (noiseClock >= 1.f) {
			noiseClock = noiseClock >= 2.f ? 0.f : noiseClock - 1.f;
			noiseHeld = rng.next();
		}
		const float w = noiseHeld, c = clampf(p.color, -1.f, 0.f);
		float y = w;
		if (c < 0.f) {
			// Pink (Kellet, economy version), then red (one pole at 30 Hz), at the level of the white noise.
			pink[0] = pinkA[0] * pink[0] + pinkB[0] * w;
			pink[1] = pinkA[1] * pink[1] + pinkB[1] * w;
			pink[2] = pinkA[2] * pink[2] + pinkB[2] * w;
			red += redA * (w - red);
			const float pk = 0.32f * (pink[0] + pink[1] + pink[2] + 0.1848f * w), rd = red * redG;
			const float t = -2.f * c;
			y = t < 1.f ? w + t * (pk - w) : pk + (t - 1.f) * (rd - pk);
		}
		return y;
	}
	float pinkA[3], pinkB[3], redA, redG, noiseInc;

	// ---- filter and drive
	inline float filter(float x, const FilterRamp& f) {
		float in = x;
		if (f.inW > 0.f) {
			// v / sqrt(1 + v²) with first-order antiderivative antialiasing (see GreaseDsp.hpp),
			// then the filter saturates a little more, with the resonance.
			const float v = f.in * x * (1.f / cal::HEADROOM), fv = std::sqrt(1.f + v * v);
			const float c = cal::HEADROOM * (v + satX) / (fv + satF);
			satX = v;
			satF = fv;
			in += f.inW * (c - in);
		}
		float y = 0.f;
		if (f.lad > 1e-4f) {
			// Four trapezoidal one-poles in a loop without delay; the loop saturates at its input.
			const float G = f.g / (1.f + f.g), r = 1.f - G;
			const float s = r * (lad[3] + G * (lad[2] + G * (lad[1] + G * lad[0])));
			const float G2 = G * G;
			float u = (in - f.k24 * s) / (1.f + f.k24 * G2 * G2);
			u = cal::HEADROOM * sat(u * (1.f / cal::HEADROOM));
			const float dry = u;
			for (int i = 0; i < 4; ++i) {
				const float v = G * (u - lad[i]);
				const float out = v + lad[i];
				lad[i] = out + v + 1e-20f;
				u = out;
			}
			y = f.lad * (u + f.open * (dry - u)) * (1.f + 0.35f * f.k24); // part of the lost bass
		}
		if (f.lad < 0.9999f) {
			const float v0 = cal::HEADROOM * sat(in * (1.f / cal::HEADROOM));
			const float k = f.k2 + 0.02f * ic1 * ic1; // the damping grows with the level: bounded resonance
			const float a1 = 1.f / (1.f + f.g * (f.g + k));
			const float v3 = v0 - ic2;
			const float bp = a1 * (ic1 + f.g * v3), lp = ic2 + f.g * bp;
			ic1 = 2.f * bp - ic1 + 1e-20f;
			ic2 = 2.f * lp - ic2 + 1e-20f;
			const float hp = v0 - k * bp - lp;
			const float m = f.lp * lp + f.bp * bp + f.hp * hp;
			const float low = f.lp > 0.f && f.hp == 0.f ? f.open : 0.f;
			y += (1.f - f.lad) * (m + low * (v0 - m));
		}
		y *= f.inv;
		if (f.clipW > 0.f) {
			// Hard clipping with first-order antiderivative antialiasing.
			const float v = f.clipG * y, d = v - clipX;
			float c;
			if (std::fabs(d) < 1e-2f) c = clampf(0.5f * (v + clipX), -1.f, 1.f);
			else c = (clipF(v) - clipF(clipX)) / d;
			clipX = v;
			y += f.clipW * (dcC.process(c, dcR) * f.clipC - y);
		}
		return clampf(y, -8.f, 8.f);
	}
	static inline float clipF(float x) {
		const float a = std::fabs(x);
		return a <= 1.f ? 0.5f * x * x : a - 0.5f;
	}

	// RMS compensation of both drives, on two detuned saws at the default level.
	void buildDriveTables() {
		for (int i = 0; i <= 32; ++i) {
			const float gi = std::pow(10.f, (float) i / 32.f * cal::DRIVE_IN_DB / 20.f);
			const float go = std::pow(10.f, (float) i / 32.f * cal::DRIVE_OUT_DB / 20.f);
			float e0 = 0.f, e1 = 0.f, e2 = 0.f;
			for (int a = 0; a < 32; ++a)
				for (int b = 0; b < 32; ++b) {
					const float x = cal::MIX_GAIN * (((float) a + (float) b + 1.f) / 16.f - 2.f);
					const float v = gi * x / cal::HEADROOM;
					const float s = cal::HEADROOM * sat(v / std::sqrt(1.f + v * v)), c = clampf(go * x, -1.f, 1.f);
					e0 += x * x; e1 += s * s; e2 += c * c;
				}
			compIn[i] = std::sqrt(e0 / e1);
			compOut[i] = std::sqrt(e0 / e2);
		}
	}
	static float lookup(const float* t, float x) {
		const float p = clampf(x, 0.f, 1.f) * 32.f;
		const int i = p >= 32.f ? 31 : (int) p;
		return t[i] + (p - (float) i) * (t[i + 1] - t[i]);
	}

	// ---- control rate
	inline float follow(int i, float target) {
		sm[i] += (first ? 1.f : smooth) * (target - sm[i]);
		if (std::fabs(target - sm[i]) < 1e-6f) sm[i] = target;
		return sm[i];
	}
	static inline float square(float x) { return x * x; }

	void control(const Params& p) {
		if (first) {
			for (int i = 0; i < NUM_SMOOTH; ++i) sm[i] = 0.f;
			for (int i = 0; i < 4; ++i) wT[i] = 0.f;
			voctNow = clampf(p.voct, -8.f, 8.f);
		}
		os = (p.hq && sampleRate < 80000.f) ? 2 : 1;
		const float osr = sampleRate * (float) os;
		const float invN = first ? 1.f : 1.f / (float) CTRL;
		invOsr = 1.f / osr;
		dcR = 1.f - TWO_PI * cal::DC_HZ / osr;
		subSlew = 1.f / (0.004f * osr);

		for (int i = 0; i < 2; ++i) {
			const OscParams& q = p.osc[i];
			wKnob[i].to(follow(S_WAVE0 + i, clampf(q.wave, 0.f, 1.f)), invN);
			rFm[i].to(cal::FM_MAX * square(follow(S_FM0 + i, clampf(q.fm, 0.f, 1.f))), invN);
			subL[i].to(follow(S_SUB0 + i, clampf(q.subLevel, 0.f, 1.f)), invN);
			lev[i].to(square(follow(S_LEV0 + i, clampf(q.level, 0.f, 1.f)) / cal::LEVEL_UNITY), invN);
			drift[i] += driftA * (driftRng.next() * driftNorm - drift[i]);
		}
		eWave.to(follow(S_EW, clampf(p.envWave, -1.f, 1.f)), invN);
		eShape.to(follow(S_ES, clampf(p.envShape, -1.f, 1.f)), invN);
		rNoise.to(square(follow(S_NOISE, clampf(p.noise, 0.f, 1.f))), invN);
		const float vol = follow(S_VOL, clampf(p.volume, 0.f, 1.f));
		rVol.to(square(vol / 0.8f) * follow(S_VEL, clampf(p.velocity, 0.f, 1.f)), invN);

		envelopes(p);

		// Noise colour
		const float w0 = TWO_PI * invRate;
		redA = 1.f - std::exp(-30.f * w0);
		redG = std::sqrt((2.f - redA) / redA);
		if (redG > 22.f) redG = 22.f;
		static const float pa[3] = {0.99765f, 0.963f, 0.57f}, pb[3] = {0.099046f, 0.2965164f, 1.0526913f};
		for (int i = 0; i < 3; ++i) { pinkA[i] = pa[i]; pinkB[i] = pb[i]; }
		const float crush = clampf(p.color, 0.f, 1.f);
		noiseInc = crush < 0.005f ? 1e6f : cal::CRUSH_TOP * exp2f_(-cal::CRUSH_OCT * crush) * invRate;

		filterControl(p, invN);

		if (first) {
			Ramp* all[] = {&wKnob[0], &wKnob[1], &subL[0], &subL[1], &lev[0], &lev[1], &eWave, &eShape, &rFm[0], &rFm[1], &rNoise, &rVol, &cut,
				&k24, &k2, &wLad, &mLp, &mBp, &mHp, &open, &inG, &inW, &inC, &clW, &clG, &clC};
			for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); ++i) {
				all[i]->v += all[i]->inc;
				all[i]->inc = 0.f;
			}
			for (int i = 0; i < 2; ++i) {
				wvOld[i] = wvNow[i] = clampf(p.osc[i].wave + p.osc[i].waveCv, 0.f, 1.f);
				shOld[i] = shNow[i] = clampf(p.osc[i].shape, -1.f, 1.f);
				osc[i].wave.set(wvNow[i], shNow[i]);
			}
			first = false;
		}
	}

	// While nothing is computed, the ramps not read by the idle path still have to reach their targets.
	inline void skipRamps() {
		Ramp* all[] = {&subL[0], &subL[1], &lev[0], &lev[1], &rFm[0], &rFm[1], &rNoise, &rVol, &cut,
			&k24, &k2, &wLad, &mLp, &mBp, &mHp, &open, &inG, &inW, &inC, &clW, &clG, &clC};
		for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); ++i) all[i]->next();
	}

	void filterControl(const Params& p, float invN) {
		const int type = p.type < 0 ? 0 : (p.type >= NUM_TYPES ? NUM_TYPES - 1 : p.type);
		const float res = follow(S_RES, clampf(p.res, 0.f, 1.f));
		const float cutK = follow(S_CUT, clampf(p.cutoff, 0.f, 20.f));
		const float env = envF.v * follow(S_FENV, clampf(p.fEnv, -1.f, 1.f)) * cal::ENV_OCT;
		const float key = follow(S_KEY, clampf(p.key, 0.f, 2.f)) * voctNow;
		const float hz = exp2f_(clampf(cutK + env + key, 3.f, 14.6f));
		const float fc = clampf(hz * invOsr, 1e-5f, 0.45f);
		cut.to(std::tan(0.5f * TWO_PI * fc), invN);

		// Low-pass types become transparent at the top of the travel, whatever KEY.
		const float hzKnob = exp2f_(clampf(cutK + (env < 0.f ? env : 0.f), 3.f, 16.f));
		float o = clampf((hzKnob - 13000.f) / 6500.f, 0.f, 1.f);
		o = o * o * (3.f - 2.f * o);
		openS = first ? o : openS + smooth * (o - openS);
		if (std::fabs(o - openS) < 1e-5f) openS = o;
		open.to(openS, invN);

		// Ladder: self-oscillation from about 95 %, resonance stronger in the treble.
		const float hi = clampf((std::log2(hz) - 7.f) * (1.f / 7.f), 0.f, 1.f);
		k24.to(res * (4.15f + 0.45f * hi), invN);
		// Two-pole filters. Damping 2 at RES 0 makes the 6 dB types and PEAK perfectly flat.
		const bool flat = type == LP6 || type == HP6 || type == PEAK;
		const float kTop = flat ? 2.f : 1.4142f;
		const float r2 = res * (2.f - res);
		const float kWant = kTop + (0.05f - kTop) * r2;
		static const float mix[NUM_TYPES][3] = {{1, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1.4142f, 0}, {0, 1, 1}, {0, 0, 1}, {1, 0, 1}, {1, 0, -1}};
		const float ts = first ? 1.f : typeSmooth;
		const float want[4] = {type == LP24 ? 1.f : 0.f, mix[type][0], mix[type][1], mix[type][2]};
		for (int i = 0; i < 4; ++i) {
			wT[i] += ts * (want[i] - wT[i]);
			if (std::fabs(want[i] - wT[i]) < 1e-4f) wT[i] = want[i];
		}
		k2.to(first ? kWant : k2.v + ts * (kWant - k2.v), invN);
		wLad.to(wT[0], invN);
		mLp.to(wT[1], invN);
		mBp.to(wT[2], invN);
		mHp.to(wT[3], invN);
		if (wT[0] >= 1.f && wLad.v >= 0.9999f) ic1 = ic2 = 0.f;
		if (wT[0] <= 0.f && wLad.v <= 1e-4f) lad[0] = lad[1] = lad[2] = lad[3] = 0.f;

		const float dr = follow(S_DRIVE, clampf(p.drive, -1.f, 1.f));
		const float neg = dr < 0.f ? -dr : 0.f, pos = dr > 0.f ? dr : 0.f;
		inG.to(exp2f_(neg * cal::DRIVE_IN_DB * 0.16609640f), invN);
		inC.to(lookup(compIn, neg), invN);
		inW.to(clampf(neg * 12.f, 0.f, 1.f), invN);
		if (neg == 0.f && inW.v < 1e-3f) inW.v = inW.inc = 0.f;
		clW.to(clampf(pos * 12.f, 0.f, 1.f), invN);
		if (pos == 0.f && clW.v < 1e-3f) clW.v = clW.inc = 0.f;
		clG.to(exp2f_(pos * cal::DRIVE_OUT_DB * 0.16609640f), invN);
		clC.to(lookup(compOut, pos), invN);
	}

	void envelopes(const Params& p) { // exp() and log() only when a knob moves
		const float want[NUM_TIMES] = {p.fAtk, p.fDec, p.fRel, p.aAtk, p.aDec, p.aRel, p.curve};
		bool f = false, a = false;
		for (int i = 0; i < NUM_TIMES; ++i)
			if (times[i] != want[i]) {
				times[i] = want[i];
				if (i < 3 || i == 6) f = true;
				if (i >= 3) a = true;
			}
		const float c = clampf(p.curve, 0.f, 1.f), lo = 0.0005f;
		if (f) envF.setTimes(clampf(p.fAtk, lo, 100.f), clampf(p.fDec, lo, 100.f), clampf(p.fRel, lo, 100.f), c, sampleRate);
		if (a) envA.setTimes(clampf(p.aAtk, lo, 100.f), clampf(p.aDec, lo, 100.f), clampf(p.aRel, lo, 100.f), c, sampleRate);
	}
};

} // namespace ambre
