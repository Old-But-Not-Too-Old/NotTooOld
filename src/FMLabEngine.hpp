// FM-LAB - DSP core: monophonic four-operator FM voice made for drones.
// Pure C++11 (no VCV Rack dependency), testable on a desktop, runs on the 4ms MetaModule.
// No allocation in process(). Spec: docs/Specs/FMLab_Specs.md
// License: GPL-3.0-or-later (see LICENSE)
//
//   operators (C, A, B1, B2) ─► X, Y ─► DC ─┬─► MIX ─► DRIVE ─► FILTER ─► AMP ─► out
//                                           └─► AMP ─► x, y
//
// - Operators use phase modulation. All modulation amounts are in cycles (radians / 2π).
// - The oscillators, drive and filter run at 2x the sample rate (Params::hq), then three
//   half-band decimators bring x, y and out back to the sample rate.
// - Slow values (pitch, indices, filter coefficient, weights) are computed every CTRL samples
//   and ramped linearly in between; envelopes A, B and amp run at every sample.
#pragma once

#include "dsp/HalfBand47.hpp"
#include <cmath>
#include <cstdint>

namespace fmlab {

constexpr float TWO_PI = 6.28318530717959f;
constexpr int CTRL = 8; // control period, in samples (default; see Engine::setControlPeriod)

// ---------------------------------------------------------------------------
// Calibration constants
// ---------------------------------------------------------------------------
namespace cal {
constexpr float INDEX_MAX    = 10.f;  // radians, LEVEL 100 %, BRIGHT 100 %
constexpr float INDEX_CEIL   = 14.f;  // radians, whatever BRIGHT
constexpr float DEEP         = 0.6f;  // scale of modulators that modulate a modulator
constexpr float HARM_INDEX   = 2.0f;  // extra index at HARM +100 %
constexpr float RICH         = 1.0f;  // harmonics removed from a HARM modulator at high index
constexpr float FEEDBACK_MAX = 2.05f;  // radians, FEEDBACK 100 %, operator with the loop (above ~1.8: noise)
constexpr float FEEDBACK_CARRIER = 1.5f; // radians, same for the carriers C and Y: sine -> saw, never noise
constexpr float FEEDBACK_INDEX = 1.5f;    // extra index of the operator with the loop at FEEDBACK 100 %
constexpr float BEAT_MAX_HZ  = 3.f;   // DETUNE 50 %
constexpr float DETUNE_WIDE  = 0.06f; // extra relative detune at DETUNE 100 %
constexpr float DRIVE_MAX_DB = 32.f;
constexpr float DRIVE_BIAS   = 0.25f; // asymmetry (even harmonics)
constexpr float ENV_OCT      = 8.f;   // filter envelope depth
constexpr float DC_HZ        = 8.f;
constexpr float ALGO_FADE_S  = 0.02f;
constexpr float SMOOTH_S     = 0.008f;
constexpr float DECLICK_S    = 0.0015f; // each of the two poles after the amp envelope
constexpr float VEL_BRIGHT   = 0.5f;  // part of the index controlled by velocity
constexpr float OPEN_HZ      = 19000.f; // low-pass fully open: filter bypassed above this
constexpr float CLOSED_HP_HZ = 21.f;    // same for the high-pass, below this
} // namespace cal

inline float clampf(float x, float lo, float hi) {
	return !(x > lo) ? lo : (x < hi ? x : hi); // NaN gives lo
}

// ---------------------------------------------------------------------------
// Ratios of the stepped knobs
// ---------------------------------------------------------------------------
constexpr int NUM_RATIOS = 19;   // C, B1, B2
constexpr int NUM_RATIOS_A = 36; // A

inline float ratioValue(int i) {
	i = i < 0 ? 0 : (i >= NUM_RATIOS ? NUM_RATIOS - 1 : i);
	return i < 3 ? 0.25f * (float) (i + 1) : (float) (i - 2);
}
inline float ratioValueA(int i) {
	i = i < 0 ? 0 : (i >= NUM_RATIOS_A ? NUM_RATIOS_A - 1 : i);
	if (i < 20) return 0.25f * (float) (i + 1);      // 0.25 .. 5
	if (i < 30) return 5.f + 0.5f * (float) (i - 19); // 5.5 .. 10
	return 10.f + (float) (i - 29);                   // 11 .. 16
}

// ---------------------------------------------------------------------------
// Wavetables: sine, and three band-limited waves with one version per octave.
// Every wave has the RMS level of a sine of amplitude 1.
// ---------------------------------------------------------------------------
struct Tables {
	static constexpr int BITS = 11;
	static constexpr int SIZE = 1 << BITS;
	static constexpr int MIPS = 8; // mip m holds harmonics 1 .. 2^m
	float sine[SIZE + 1];
	float wave[3][MIPS][SIZE + 1]; // from soft to bright: organ, square, saw

	Tables() {
		for (int i = 0; i <= SIZE; ++i)
			sine[i] = (float) std::sin(6.283185307179586 * (i & (SIZE - 1)) / SIZE);
		for (int w = 0; w < 3; ++w) {
			double power = 0.;
			for (int h = 1; h <= 1 << (MIPS - 1); ++h)
				power += partial(w, h) * partial(w, h);
			const float norm = (float) (1. / std::sqrt(power));
			for (int m = 0; m < MIPS; ++m) {
				float* t = wave[w][m];
				for (int i = 0; i < SIZE; ++i)
					t[i] = m ? wave[w][m - 1][i] : 0.f;
				for (int h = m ? (1 << (m - 1)) + 1 : 1; h <= 1 << m; ++h) {
					const float a = (float) partial(w, h) * norm;
					if (a == 0.f) continue;
					for (int i = 0; i < SIZE; ++i)
						t[i] += a * sine[(i * h) & (SIZE - 1)];
				}
				t[SIZE] = t[0];
			}
		}
	}

	static double partial(int w, int h) {
		switch (w) {
			case 0: return h <= 4 ? 1. / h : 0.;
			case 1: return (h & 1) ? 1. / h : 0.;
			default: return 1. / std::sqrt((double) h) / (1. + h / 24.);
		}
	}

	static inline float read(const float* t, uint32_t phase) {
		const uint32_t i = phase >> (32 - BITS);
		const float f = (float) (phase & ((1u << (32 - BITS)) - 1u)) * (1.f / (float) (1u << (32 - BITS)));
		return t[i] + f * (t[i + 1] - t[i]);
	}
};

inline const Tables& tables() {
	static const Tables t; // shared by all instances; built by the first Engine constructor
	return t;
}

// ---------------------------------------------------------------------------
// Small building blocks
// ---------------------------------------------------------------------------
struct Ramp { // linear ramp over one control period
	float v, inc;
	Ramp() : v(0.f), inc(0.f) {}
	inline void to(float target, float invN) { inc = (target - v) * invN; }
	inline void set(float x) { v = x; inc = 0.f; }
	inline float next() { v += inc; return v; }
};

// FMLAB_MEMO(m, f, x) = f(x), computed again only when x changes: settings that do not move cost
// nothing, same result. FMLAB_FAST: Rack only, the MetaModule compiles the plain code.
#if defined(METAMODULE)
#define FMLAB_MEMO(m, f, ...) f(__VA_ARGS__)
#else
#define FMLAB_FAST
#define FMLAB_MEMO(m, f, ...) m(__VA_ARGS__, [](float v) { return f(v); })
struct Memo {
	float x, y;
	bool known;
	Memo() : x(0.f), y(0.f), known(false) {}
	template <class F> inline float operator()(float in, F f) {
		if (!known || in != x) { x = in; y = f(in); known = true; }
		return y;
	}
};
#endif

struct DcBlock {
	float x1, y1;
	DcBlock() : x1(0.f), y1(0.f) {}
	inline float process(float x, float r) {
		y1 = x - x1 + r * y1;
		x1 = x;
		return y1;
	}
};

// 47-tap half-band, see dsp/HalfBand47.hpp
#ifdef FMLAB_FAST
using Decimator = nto::PairDecimator;
#else
using nto::Decimator;
#endif

// Attack then exponential decay to a level that stays live (moving END or SUSTAIN is heard at once).
struct Envelope {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	Stage stage;
	float v, d;
	float ka, kd, kr;
	bool hold; // release time is infinite
	Envelope() : stage(IDLE), v(0.f), d(0.f), ka(1.f), kd(1.f), kr(1.f), hold(false) {}

	// Attack aims at 1.3 and stops at 1 after `s` seconds; decays reach -60 dB after `s` seconds.
	static float attackCoef(float s, float rate) { return 1.f - std::exp(-1.4663f / (s * rate)); }
	static float decayCoef(float s, float rate) { return 1.f - std::exp(-6.9078f / (s * rate)); }

	inline void trigger() { stage = ATTACK; }
	inline float next(float level) {
		switch (stage) {
			case ATTACK:
				v += ka * (1.3f - v);
				if (v >= 1.f) { v = 1.f; d = 1.f; stage = DECAY; }
				break;
			case DECAY: {
				d -= kd * d;
				const float target = level + (1.f - level) * d;
				v += 0.02f * (target - v); // smooths moves of the level knob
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

// ---------------------------------------------------------------------------
// Parameters (final values: knobs + CVs)
// ---------------------------------------------------------------------------
enum FilterType { LP24 = 0, LP12, HP12 };

struct Params {
	float pitch;    // volts, 0 = C4, knobs included
	int algo;       // 0..7
	int ratioC, ratioA, ratioB1, ratioB2; // knob steps
	float harm;     // -1..1
	float detune, feedback, mix; // 0..1
	float aAtk, aDec, aEnd, aLevel; // seconds, seconds, 0..1, 0..1
	float bAtk, bDec, bEnd, bLevel;
	float drive;    // 0..1
	float cutoff;   // log2(Hz), CV included
	float res;      // 0..1
	int type;       // FilterType
	float fEnv;     // -1..1
	float fAtk, fDec;
	float keytrack; // 0..1
	float ampAtk, ampDec, ampSus, ampRel;
	bool relInf;    // RELEASE at the end stop
	float bright;   // 0..2
	float velocity; // 0..1
	bool drone;     // GATE not patched
	bool gate;
	bool phaseReset; // reset phases when a note starts from silence
	bool hq;        // 2x oversampling
	Params()
		: pitch(0.f), algo(0), ratioC(3), ratioA(3), ratioB1(3), ratioB2(3), harm(0.f), detune(0.f),
		  feedback(0.f), mix(0.f), aAtk(0.0005f), aDec(2.f), aEnd(1.f), aLevel(0.35f), bAtk(0.0005f),
		  bDec(2.f), bEnd(1.f), bLevel(0.f), drive(0.f), cutoff(14.2877f), res(0.f), type(LP24),
		  fEnv(0.f), fAtk(0.0005f), fDec(0.4f), keytrack(0.5f), ampAtk(0.0005f), ampDec(2.f),
		  ampSus(1.f), ampRel(0.5f), relInf(false), bright(1.f), velocity(1.f), drone(true),
		  gate(false), phaseReset(true), hq(true) {}
};

struct Output {
	float out, x, y; // nominal peak: 1
};

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------
class Engine {
public:
	enum Op { C = 0, A, B1, B2 };

	Engine() : tab(tables()), deci(Decimator::coefs()) {
		buildDriveComp();
		setSampleRate(48000.f);
		reset();
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		smooth = 1.f - std::exp(-(float) ctrl / (cal::SMOOTH_S * sr));
		declick = 1.f - std::exp(-1.f / (cal::DECLICK_S * sr));
		first = true;
	}

	void reset() {
		for (int i = 0; i < 4; ++i) { phase[i] = 0; inc[i] = 0; }
		clearSignal();
		envA = envB = envF = envAmp = Envelope();
		counter = 0;
		algo = oldAlgo = 0;
		fade = 1.f;
		lastGate = false;
		first = true;
		bypass = 1.f;
		ampMid = ampOut = 0.f;
	}

#ifdef FMLAB_FAST
	Output process(const Params& p) { return run<true>(p); }
	// Main output only (SeqFM): X and Y are not decimated.
	float processOut(const Params& p) { return run<false>(p).out; }

	template <bool XY>
	Output run(const Params& p) {
#else
	Output process(const Params& p) {
#endif
		gates(p);
		if (counter == 0) control(p);
		if (++counter >= ctrl) counter = 0;

		Output o;
		o.out = o.x = o.y = 0.f;
		float amp;
		if (p.drone) {
			const float k = 1.f - ampSlew;
			envA.v = 1.f - (1.f - envA.v) * k;
			envB.v = 1.f - (1.f - envB.v) * k;
			envAmp.v = 1.f - (1.f - envAmp.v) * k;
			amp = envAmp.v;
		}
		else {
			envA.next(p.aEnd);
			envB.next(p.bEnd);
			amp = envAmp.next(p.ampSus);
			if (envAmp.stage == Envelope::IDLE && ampOut < 1e-5f) {
				ampMid = ampOut = 0.f;
				if (!silent) { clearSignal(); silent = true; }
				return o;
			}
		}
		silent = false;

		const float ia = idxA.next(), ib = idxB.next();
		const float la = levA.next(), lb = levB.next();
		ea = envA.v * ia; eb = envB.v * ib;
		ca = envA.v * la; cb = envB.v * lb;
		fb = fbk.next();
		fc = fbc.next();
		const float wx = mixX.next(), wy = mixY.next();
		const float dw = driveW.next(), dg = driveG.next(), dc = driveC.next();
		const float g = cut.next();
		const float w24 = lp24.next(), w12 = lp12.next(), whp = hp12.next(), wby = byp.next();

#ifdef FMLAB_FAST
		// filter gains: the same for the two samples of the oversampling
		const float ga1 = 1.f / (1.f + g * (g + k1)), ga2 = 1.f / (1.f + g * (g + k2));
		// samples of the oversampling, kept out of the memory of the filters and of the output:
		// a value written alone, then read in a block, makes the processor wait
		float xs[2] = {}, ys[2] = {}, ss[2] = {};
#endif

		if (fade < 1.f) fade = fade + fadeInc > 1.f ? 1.f : fade + fadeInc;

		for (int n = 0; n < os; ++n) {
			float x, y;
			render(algo, fbNew, x, y);
			if (fade < 1.f) {
				float x0, y0;
				render(oldAlgo, fbOld, x0, y0);
				x = x0 + fade * (x - x0);
				y = y0 + fade * (y - y0);
			}
			for (int i = 0; i < 4; ++i) phase[i] += inc[i];
			x = dcX.process(x, dcR);
			y = dcY.process(y, dcR);

			float s = wx * x + wy * y;
			if (dw > 0.f) {
				const float v = dg * s + cal::DRIVE_BIAS;
				const float fv = std::sqrt(1.f + v * v);
				// v / sqrt(1 + v²) with first-order antiderivative antialiasing (see GreaseDsp.hpp)
				const float shaped = ((v + adV) / (fv + adF) - biasOut) * dc;
				adV = v;
				adF = fv;
				s += dw * (dcS.process(shaped, dcR) - s);
			}
#ifdef FMLAB_FAST
			ss[n] = filter(s, g, ga1, ga2, w24, w12, whp, wby);
			xs[n] = x;
			ys[n] = y;
		}
		float ox = xs[0], oy = ys[0], om = ss[0];
		if (os == 2) {
			if (XY) { ox = dX.process(xs[0], xs[1], deci); oy = dY.process(ys[0], ys[1], deci); }
			om = dS.process(ss[0], ss[1], deci);
		}
#else
			s = filter(s, g, w24, w12, whp, wby);
			if (os == 2) { dX.push(x); dY.push(y); dS.push(s); }
			else { o.x = x; o.y = y; o.out = s; }
		}
		if (os == 2) { o.x = dX.read(deci); o.y = dY.read(deci); o.out = dS.read(deci); }
#endif

		// Two smoothing poles round the corners of the envelope: no click at the shortest times.
		ampMid += declick * (amp - ampMid);
		ampOut += declick * (ampMid - ampOut);
		const float gain = ampOut * vel.next();
#ifdef FMLAB_FAST
		if (XY) { o.x = ox * gain; o.y = oy * gain; }
		o.out = soft(om * gain);
#else
		o.x *= gain;
		o.y *= gain;
		o.out = soft(o.out * gain);
#endif
		return o;
	}

	// The next control period takes the parameters at once, without smoothing nor algorithm
	// crossfade (SeqFM: a note that starts from silence, possibly with another sound).
	void jump() { first = true; }

	// Control period in samples (CTRL by default). SeqFM: 32 in Eco mode, up to eight voices at once.
	void setControlPeriod(int n) {
		n = n < 1 ? 1 : n;
		if (n == ctrl) return;
		ctrl = n;
		counter = 0;
		times = Times(); // envelope coefficients of the filter depend on the control rate
		setSampleRate(sampleRate);
	}

	float ampLevel() const { return envAmp.v; }
	float envALevel() const { return envA.v; }
	float envBLevel() const { return envB.v; }

private:
	const Tables& tab;
	const float* deci;
	float sampleRate, smooth;
	int ctrl = CTRL;
	int os, counter;
	bool first, silent, lastGate;

	uint32_t phase[4], inc[4];
	struct Wave { const float *a0, *a1, *b0, *b1; float mip, morph; bool sine; } wave[4];
	float fbNew[4][2], fbOld[4][2]; // last two samples of each operator, per algorithm in the crossfade
	int algo, oldAlgo;
	float fade, fadeInc;

	Envelope envA, envB, envF, envAmp;
	float ampMid, ampOut, declick; // amp envelope after smoothing
	float ampSlew, dcR, bypass, biasOut;
	float adV, adF; // previous drive input and its antiderivative
	float ea, eb, ca, cb, fb, fc; // current modulation indices (cycles) and envelope-carrier levels

	// smoothed parameters (control rate)
	float sHarm, sDet, sFb, sMix, sLa, sLb, sBright, sDrive, sRes, sCut, sFenv, sVel, sW[3];
	Ramp idxA, idxB, levA, levB, fbk, fbc, mixX, mixY, driveW, driveG, driveC, cut, lp24, lp12, hp12, byp, vel;
	float k1, k2;       // damping of the two filter stages
	float f1a, f1b, f2a, f2b;
	DcBlock dcX, dcY, dcS;
	Decimator dX, dY, dS;
	float comp[33];
#ifdef FMLAB_FAST
	Memo mSlew, mPitch, mCos, mSin, mDrive, mHz, mKnob, mTan, mLog[4];
#endif

	void clearSignal() {
		for (int i = 0; i < 4; ++i) fbNew[i][0] = fbNew[i][1] = fbOld[i][0] = fbOld[i][1] = 0.f;
		f1a = f1b = f2a = f2b = 0.f;
		adV = 0.f;
		adF = 1.f;
		dcX = dcY = dcS = DcBlock();
		dX.reset(); dY.reset(); dS.reset();
		silent = true;
	}

	static float soft(float x) { // transparent up to 1.7 (8.5 V), then towards 2.2
		const float a = std::fabs(x);
		if (a <= 1.7f) return x;
		const float t = a - 1.7f;
		const float y = 1.7f + t / (1.f + 2.f * t);
		return x < 0.f ? -y : y;
	}

	static float driveGain(float d) { return std::pow(10.f, d * cal::DRIVE_MAX_DB / 20.f); }

	// RMS compensation of the drive stage on a sine of amplitude 1.
	void buildDriveComp() {
		biasOut = cal::DRIVE_BIAS / std::sqrt(1.f + cal::DRIVE_BIAS * cal::DRIVE_BIAS);
		for (int i = 0; i <= 32; ++i) {
			const float g = driveGain((float) i / 32.f);
			float m = 0.f, e = 0.f;
			for (int n = 0; n < 64; ++n) {
				const float v = g * std::sin(TWO_PI * (float) n / 64.f) + cal::DRIVE_BIAS;
				const float y = v / std::sqrt(1.f + v * v);
				m += y; e += y * y;
			}
			m /= 64.f; e = e / 64.f - m * m;
			comp[i] = std::sqrt(0.5f / e);
		}
	}

	void gates(const Params& p) {
		envAmp.hold = p.relInf;
		const bool gate = p.gate && !p.drone;
		if (gate && !lastGate) {
			if (ampOut < 1e-3f && p.phaseReset)
				for (int i = 0; i < 4; ++i) phase[i] = 0;
			envA.trigger(); envB.trigger(); envF.trigger(); envAmp.trigger();
			counter = 0; // indices and filter follow the new note at once
		}
		lastGate = gate;
		// RELEASE at infinity ignores the end of the gate: the envelope stays at SUSTAIN.
		if (!gate && !p.relInf && (envAmp.stage == Envelope::ATTACK || envAmp.stage == Envelope::DECAY))
			envAmp.stage = Envelope::RELEASE;
		if (p.drone) { // leaving drone mode starts a normal release
			envAmp.stage = envA.stage = envB.stage = Envelope::DECAY;
			envAmp.d = envA.d = envB.d = 1.f;
			envF.stage = Envelope::IDLE;
			envF.v = 0.f;
		}
	}

	inline void follow(float& s, float target) { s += (first ? 1.f : smooth) * (target - s); }

	void control(const Params& p) {
		os = (p.hq && sampleRate < 80000.f) ? 2 : 1;
		const float osr = sampleRate * (float) os;
		const float invN = first ? 1.f : 1.f / (float) ctrl;
		if (first) sHarm = sDet = sFb = sMix = sLa = sLb = sBright = sDrive = sRes = sCut = sFenv = sVel
			= sW[0] = sW[1] = sW[2] = 0.f;

		follow(sHarm, clampf(p.harm, -1.f, 1.f));
		follow(sDet, clampf(p.detune, 0.f, 1.f));
		follow(sFb, clampf(p.feedback, 0.f, 1.f));
		follow(sMix, clampf(p.mix, 0.f, 1.f));
		follow(sLa, clampf(p.aLevel, 0.f, 1.f));
		follow(sLb, clampf(p.bLevel, 0.f, 1.f));
		follow(sBright, clampf(p.bright, 0.f, 2.f));
		follow(sDrive, clampf(p.drive, 0.f, 1.f));
		follow(sRes, clampf(p.res, 0.f, 1.f));
		follow(sCut, clampf(p.cutoff, 0.f, 16.f));
		follow(sFenv, clampf(p.fEnv, -1.f, 1.f));
		follow(sVel, clampf(p.velocity, 0.f, 1.f));
		for (int i = 0; i < 3; ++i) follow(sW[i], p.type == i ? 1.f : 0.f);

		ampSlew = 1.f - FMLAB_MEMO(mSlew, std::exp, -1.f / (0.01f * sampleRate));
		dcR = 1.f - TWO_PI * cal::DC_HZ / osr;
		fadeInc = 1.f / (cal::ALGO_FADE_S * sampleRate);

		// Algorithm: crossfade. A change during a fade waits for its end.
		const int want = p.algo < 0 ? 0 : (p.algo > 7 ? 7 : p.algo);
		if (first) { algo = want; fade = 1.f; }
		else if (want != algo && fade >= 1.f) {
			oldAlgo = algo; algo = want; fade = 0.f;
			for (int i = 0; i < 4; ++i) { fbOld[i][0] = fbNew[i][0]; fbOld[i][1] = fbNew[i][1]; }
		}

		envelopes(p);

		// Frequencies
		const float f0 = 261.6256f * FMLAB_MEMO(mPitch, std::exp2, clampf(p.pitch, -8.f, 6.f));
		const float beat = cal::BEAT_MAX_HZ * clampf(2.f * sDet, 0.f, 1.f);
		const float wideT = clampf(2.f * sDet - 1.f, 0.f, 1.f);
		const float wide = cal::DETUNE_WIDE * wideT * wideT;
		float f[4];
		f[C] = f0 * ratioValue(p.ratioC);
		f[A] = f0 * ratioValueA(p.ratioA) * (1.f + wide) + beat;
		f[B1] = f0 * ratioValue(p.ratioB1);
		f[B2] = f0 * ratioValue(p.ratioB2) * (1.f - 0.8f * wide) - 0.71f * beat;
		for (int i = 0; i < 4; ++i)
			inc[i] = (uint32_t) (int32_t) (clampf(f[i] / osr, -0.49f, 0.49f) * 4294967040.f);

		// Modulation indices, limited so that the sidebands do not fold back into the audio band
		const float limit = osr - 20000.f;
		const float fmax = f[C] > f[B1] ? f[C] : f[B1];
		const float bright = sBright * (1.f - cal::VEL_BRIGHT * (1.f - sVel));
		const float fB = f[B1] > f[B2] ? f[B1] : f[B2];
		// HARM to the right: a rich modulator of constant RMS level has a weaker fundamental, so the
		// index rises with HARM (B only where B1 is a modulator), and the sound keeps getting brighter.
		const float pos = sHarm > 0.f ? sHarm : 0.f;
		const bool b1Mod = algo == 0 || algo == 3 || algo == 4;
		// Same with FEEDBACK, for the operator with the loop: A in 1, 3, 6, 7; B1 or B2 in the others.
		const bool loopA = algo == 0 || algo == 2 || algo == 5 || algo == 6;
		const float boost = 1.f + cal::FEEDBACK_INDEX * sFb;
		const float ia = index(sLa, bright * (1.f + cal::HARM_INDEX * pos) * (loopA ? boost : 1.f), fmax, f[A], limit);
		const float ib = index(sLb, bright * (b1Mod ? 1.f + cal::HARM_INDEX * pos : 1.f) * (loopA ? 1.f : boost), fmax, fB, limit);
		idxA.to(ia / TWO_PI, invN);
		idxB.to(ib / TWO_PI, invN);
		levA.to(clampf(sLa * bright, 0.f, 1.f), invN);
		levB.to(clampf(sLb * bright, 0.f, 1.f), invN);
		// 0.5: mean of two samples. A rich wave turns to noise sooner: less feedback with HARM.
		const float fbAmount = sFb * (0.4f + 0.6f * sFb) * 0.5f / TWO_PI;
		fbk.to(cal::FEEDBACK_MAX * fbAmount / (1.f + 2.f * pos), invN);
		fbc.to(cal::FEEDBACK_CARRIER * fbAmount / (1.f + 2.f * std::fabs(sHarm)), invN);

		// Waveforms. A modulated carrier gets fewer harmonics: each one carries its own sidebands.
		const float neg = sHarm < 0.f ? -sHarm : 0.f;
		const float spread = envA.v * ia * f[A] + envB.v * ib * fB;
		const float fbRich = 6.f * cal::FEEDBACK_MAX * sFb * (0.4f + 0.6f * sFb);
		setWave(wave[C], neg, f[C] * (1.f + 0.5f * fbRich) + spread, limit);
		// Same for a rich modulator: its harmonics widen the spectrum in proportion to the index.
		setWave(wave[A], pos, f[A] * (1.f + cal::RICH * envA.v * ia + fbRich) + envB.v * ib * cal::DEEP * fB, limit);
		setWave(wave[B1], pos, f[B1] * (1.f + cal::RICH * envB.v * ib + fbRich) + spread, limit);
		setWave(wave[B2], 0.f, f[B2], limit);

		// Between constant power (-3 dB) and constant gain (-6 dB): X and Y are often nearly in phase.
		const float mx = FMLAB_MEMO(mCos, std::cos, 0.25f * TWO_PI * sMix), my = sMix < 1e-4f ? 0.f : FMLAB_MEMO(mSin, std::sin, 0.25f * TWO_PI * sMix);
		const float mg = 1.f - 0.36f * mx * my;
		mixX.to(mx * mg, invN);
		mixY.to(my * mg, invN);

		// Drive
		const float dw = sDrive < 1e-4f ? 0.f : clampf(sDrive * 12.f, 0.f, 1.f);
		const float pos32 = sDrive * 32.f;
		const int i0 = pos32 >= 32.f ? 31 : (int) pos32;
		driveW.to(dw, invN);
		if (dw == 0.f && driveW.v < 1e-3f) driveW.set(0.f);
		driveG.to(FMLAB_MEMO(mDrive, driveGain, sDrive), invN);
		driveC.to(comp[i0] + (pos32 - (float) i0) * (comp[i0 + 1] - comp[i0]), invN);

		// Filter
		const float env = envF.v * sFenv * cal::ENV_OCT;
		const float hz = FMLAB_MEMO(mHz, std::exp2, clampf(sCut + env + p.keytrack * clampf(p.pitch, -8.f, 6.f), 3.f, 15.5f));
		// Knob fully open and envelope not closing it: key tracking does not matter.
		const float hzKnob = FMLAB_MEMO(mKnob, std::exp2, clampf(sCut + (env < 0.f ? env : 0.f), 3.f, 15.5f));
		const bool open = p.type == HP12 ? (hzKnob < cal::CLOSED_HP_HZ && env <= 0.f) : hzKnob > cal::OPEN_HZ;
		follow(bypass, open ? 1.f : 0.f);
		if (first) bypass = open ? 1.f : 0.f;
		if (bypass > 0.9999f) bypass = 1.f;
		byp.to(bypass, invN);
		cut.to(FMLAB_MEMO(mTan, std::tan, 0.5f * TWO_PI * clampf(hz / osr, 1e-5f, 0.45f)), invN);
		const float r2 = sRes * (2.f - sRes);
		const float kMax = 1.4142f;
		const float k24 = 0.7654f + (0.04f - 0.7654f) * r2; // Butterworth 4 at RES 0
		const float k12 = kMax + (0.04f - kMax) * r2;
		k1 = sW[0] * k24 + (1.f - sW[0]) * k12;
		k2 = 1.8478f;
		lp24.to(sW[0], invN);
		lp12.to(sW[1], invN);
		hp12.to(sW[2], invN);

		vel.to(sVel, invN);
		if (first) {
			Ramp* all[] = {&idxA, &idxB, &levA, &levB, &fbk, &fbc, &mixX, &mixY, &driveW, &driveG, &driveC,
				&cut, &lp24, &lp12, &hp12, &byp, &vel};
			for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); ++i)
				all[i]->set(all[i]->v + all[i]->inc);
			first = false;
		}
	}

	// Envelope coefficients need exp(): one envelope per control period would be enough, but
	// the cost is small next to the operators. They are only recomputed when a time changes.
	struct Times { float t[9]; Times() { for (int i = 0; i < 9; ++i) t[i] = -1.f; } } times;
	float timesRate = 0.f;
	inline bool changed(int i, float s) {
		if (times.t[i] == s) return false;
		times.t[i] = s;
		return true;
	}
	void envelopes(const Params& p) {
		if (timesRate != sampleRate) { times = Times(); timesRate = sampleRate; }
		const float ctl = sampleRate / (float) ctrl;
		if (changed(0, p.aAtk)) envA.ka = Envelope::attackCoef(p.aAtk, sampleRate);
		if (changed(1, p.aDec)) envA.kd = Envelope::decayCoef(p.aDec, sampleRate);
		if (changed(2, p.bAtk)) envB.ka = Envelope::attackCoef(p.bAtk, sampleRate);
		if (changed(3, p.bDec)) envB.kd = Envelope::decayCoef(p.bDec, sampleRate);
		if (changed(4, p.fAtk)) envF.ka = Envelope::attackCoef(p.fAtk, ctl);
		if (changed(5, p.fDec)) envF.kd = Envelope::decayCoef(p.fDec, ctl);
		if (changed(6, p.ampAtk)) envAmp.ka = Envelope::attackCoef(p.ampAtk, sampleRate);
		if (changed(7, p.ampDec)) envAmp.kd = Envelope::decayCoef(p.ampDec, sampleRate);
		if (changed(8, p.ampRel)) envAmp.kr = Envelope::decayCoef(p.ampRel, sampleRate);
		// The filter envelope runs at the control rate, without the level smoothing.
		if (envF.stage == Envelope::ATTACK) envF.next(0.f);
		else if (envF.stage == Envelope::DECAY) envF.v -= envF.kd * envF.v;
	}

	static float index(float level, float bright, float fCarrier, float fMod, float limit) {
		float i = cal::INDEX_MAX * level * level * bright;
		if (i > cal::INDEX_CEIL) i = cal::INDEX_CEIL;
		const float room = (limit - fCarrier) / (fMod > 1.f ? fMod : 1.f) - 1.f;
		return i < room ? i : (room > 0.f ? room : 0.f);
	}

	// HARM: sine -> organ (1/3) -> square (2/3) -> bright saw (1), richer and richer over the whole
	// travel; each wave is read between two band-limited versions.
	void setWave(Wave& w, float h, float bandwidth, float limit) {
		w.sine = h < 1e-4f;
		if (w.sine) return;
		const float harmonics = limit / (bandwidth > 1.f ? bandwidth : 1.f);
		const float m = clampf(harmonics > 1.f ? FMLAB_MEMO(mLog[&w - wave], std::log2, harmonics) - 1.f : 0.f, 0.f, (float) (Tables::MIPS - 1));
		int m0 = (int) m;
		if (m0 > Tables::MIPS - 2) m0 = Tables::MIPS - 2;
		w.mip = m - (float) m0;
		int seg;
		seg = h < 1.f / 3.f ? 0 : (h < 2.f / 3.f ? 1 : 2);
		w.morph = 3.f * h - (float) seg;
		w.a0 = seg ? tab.wave[seg - 1][m0] : tab.sine;
		w.a1 = seg ? tab.wave[seg - 1][m0 + 1] : tab.sine;
		w.b0 = tab.wave[seg][m0];
		w.b1 = tab.wave[seg][m0 + 1];
	}

	// Operator output; `mod` in cycles.
	inline float op(int i, float mod) const {
		const uint32_t ph = phase[i] + ((uint32_t) (int32_t) (mod * 16777216.f) << 8);
		const Wave& w = wave[i];
		if (w.sine) return Tables::read(tab.sine, ph);
		const float a0 = Tables::read(w.a0, ph), a1 = Tables::read(w.a1, ph);
		const float b0 = Tables::read(w.b0, ph), b1 = Tables::read(w.b1, ph);
		const float a = a0 + w.mip * (a1 - a0), b = b0 + w.mip * (b1 - b0);
		return a + w.morph * (b - a);
	}
	// Operator with self-modulation, `amount` in cycles. FEEDBACK acts on one operator per algorithm
	// (loop drawn on the panel, up to noise) and, more gently, on the carriers C and Y: it is heard
	// in every algorithm, whatever LEVEL A, LEVEL B and MIX.
	inline float opFb(int i, float mod, float (*st)[2], float amount) const {
		const float y = op(i, mod + amount * (st[i][0] + st[i][1]));
		st[i][1] = st[i][0];
		st[i][0] = y;
		return y;
	}

	inline void render(int alg, float (*st)[2], float& x, float& y) const {
		float a, b1, b2;
		const float da = ea * cal::DEEP, db = eb * cal::DEEP;
		switch (alg) {
			case 0:
				b2 = op(B2, 0.f); b1 = opFb(B1, eb * b2, st, fc); a = opFb(A, 0.f, st, fb);
				x = opFb(C, ea * a + eb * b1, st, fc); y = b1; break;
			case 1:
				a = op(A, 0.f); b2 = opFb(B2, 0.f, st, fb);
				x = opFb(C, ea * a, st, fc); y = opFb(B1, eb * b2, st, fc); break;
			case 2:
				a = ea * opFb(A, 0.f, st, fb);
				// B2 as a second X carrier; LEVEL B has no modulation role here, so it sets B2.
				x = levelSum(opFb(C, a, st, fc), op(B2, a), cb); y = opFb(B1, a, st, fc); break;
			case 3:
				b2 = opFb(B2, 0.f, st, fb); b1 = opFb(B1, db * b2, st, fc); a = op(A, db * b1);
				x = opFb(C, ea * a, st, fc); y = b1; break;
			case 4:
				b2 = op(B2, 0.f); b1 = opFb(B1, db * b2, st, fb); a = opFb(A, db * (b1 + b2), st, fc);
				x = opFb(C, ea * a, st, fc); y = a; break;
			case 5:
				a = opFb(A, 0.f, st, fb); b2 = op(B2, 0.f);
				x = opFb(C, ea * a + eb * b2, st, fc); y = opFb(B1, da * a + eb * b2, st, fc); break;
			case 6:
				a = opFb(A, 0.f, st, fb); b2 = op(B2, 0.f);
				x = levelSum(opFb(C, ea * a, st, fc), a, ca); y = levelSum(opFb(B1, eb * b2, st, fc), b2, cb); break;
			default:
				a = op(A, 0.f); b2 = op(B2, 0.f); b1 = opFb(B1, 0.f, st, fb);
				x = levelSum(opFb(C, ea * a, st, fc), b2, cb); y = cb * b1; break;
		}
	}
	// Two carriers, the second at level l, with a roughly constant loudness.
	static inline float levelSum(float a, float b, float l) { return (a + l * b) / (1.f + 0.45f * l); }

#ifdef FMLAB_FAST // a1, a2: gains of the two stages
	inline float filter(float in, float g, float a1, float a2, float w24, float w12, float whp, float wby) {
#else
	inline float filter(float in, float g, float w24, float w12, float whp, float wby) {
#endif
		if (wby >= 1.f) { // open: keep the state close to the signal for a smooth return
			f1a = f2a = 0.f;
			f1b = f2b = whp > 0.5f ? 0.f : in;
			return in;
		}
#ifndef FMLAB_FAST
		float a1 = 1.f / (1.f + g * (g + k1));
#endif
		float v3 = in - f1b;
		float bp = a1 * (f1a + g * v3);
		float lp = f1b + g * bp;
		f1a = 2.f * bp - f1a;
		f1b = 2.f * lp - f1b;
		const float hp = in - k1 * bp - lp;
#ifdef FMLAB_FAST
		a1 = a2;
#else
		a1 = 1.f / (1.f + g * (g + k2));
#endif
		v3 = lp - f2b;
		const float bp2 = a1 * (f2a + g * v3);
		const float lp2 = f2b + g * bp2;
		f2a = 2.f * bp2 - f2a;
		f2b = 2.f * lp2 - f2b;
		const float y = w24 * lp2 + w12 * lp + whp * hp;
		return y + wby * (in - y);
	}
};

} // namespace fmlab
