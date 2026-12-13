// Grease - DSP core (warm, subtle stereo overdrive, blues-pedal style)
// Pure C++11 (no VCV Rack dependency) so it can be unit-tested on a desktop
// and run on the 4ms MetaModule without changes. No allocation anywhere.
// License: GPL-3.0-or-later (see LICENSE)
//
// Signal flow, per channel (spec: docs/Specs/Grease_Specs.md):
//
//   x ─► LR4 crossover ─┬─ low  (< XOVER) ─────────────────── delay(latency) ──────────────────────┐
//                       └─ high ─► [↑OS] ─► lm + comp · (hm + clip(G · hm)) ─► [↓OS] ─► DC ─► mid bump │
//                                           (hm = HP_body(h), lm = h - hm)              ─► TONE ─────► + ─► MIX ─► LEVEL ─► BYPASS
//   dry = LP4 + HP4 of x (2nd-order allpass, same phase as low + high), delayed by latency.
//
// - The clean high band is always present (diode-in-feedback stage): even at full drive
//   the clipped part only adds a bounded amount (CLIP_LEVEL) to the clean signal.
// - clip(): algebraic sigmoid s(v) = v / sqrt(1 + v²), biased by CHARACTER (even harmonics),
//   unity small-signal gain, antialiased by first-order ADAA on top of the oversampling.
//   With F(v) = sqrt(1 + v²) the ADAA quotient (F(v) - F(vp)) / (v - vp) simplifies to
//   (v + vp) / (F(v) + F(vp)): no division by (v - vp), well conditioned everywhere.
// - Oversampling x2 (47-tap half-band) or x4 (+ a 23-tap half-band stage), linear phase,
//   integer latency compensated on the low band, the dry path and the bypass path.
// - Level compensation: static table (drive × character) of the RMS gain of the stage on a
//   sine of amplitude cal::COMP_REF, built once in the constructor. Applied only to the part
//   that feeds the clipper (hm + clip), so the clean low-mids keep their level.
//
// All levels inside the engine are normalized: 1.0 = Params::inputRef (5 V in the module).
#pragma once

#include <cmath>
#include <cstdint>

namespace grease {

constexpr float PI = 3.14159265358979f;

// ---------------------------------------------------------------------------
// Calibration constants
// ---------------------------------------------------------------------------
namespace cal {
constexpr float DRIVE_MAX_DB  = 40.f;    // small-signal gain of the clip path at DRIVE 100 %
constexpr float DRIVE_CURVE   = 6.0f;    // exponential law of the DRIVE knob
constexpr float CLEAN_FADE_START = 0.6f; // above this DRIVE the internal clean signal fades out...
constexpr float CLEAN_MIN     = 0.0f;    // ...down to this weight at DRIVE 100 % (dirty end)
constexpr float CLIP_LEVEL    = 1.0f;    // knee of the clipper (normalized units)
constexpr float BIAS_MAX      = 1.0f;    // sigmoid operating point at CHARACTER 100 %
constexpr float COMP_LEVEL_MIN = 1.f / 64.f; // lowest level of the compensation table
constexpr float ENV_ATTACK_S  = 0.001f;  // peak follower of the clipper input (adaptive compensation)
constexpr float ENV_RELEASE_S = 0.1f;
constexpr float BODY_MIN_HZ   = 80.f;    // pre-emphasis HP at BODY 100 % (fat)
constexpr float BODY_MAX_HZ   = 800.f;   // pre-emphasis HP at BODY 0 % (tight)
constexpr float XOVER_OFF_HZ  = 10.f;    // XOVER knob at 0 ("OFF")
constexpr float XOVER_MIN_HZ  = 40.f;
constexpr float XOVER_MAX_HZ  = 250.f;
constexpr float XOVER_OFF_END = 0.05f;   // knob range [0, 0.05] = OFF zone (10 -> 40 Hz)
constexpr float DC_HZ         = 10.f;
constexpr float BUMP_HZ       = 700.f;   // fixed mid bump of the blues pedal voicing
constexpr float BUMP_Q        = 0.7f;
constexpr float BUMP_DB       = 2.f;     // reached at DRIVE = BUMP_FULL_DRIVE, 0 dB at DRIVE 0...
constexpr float BUMP_MAX_DB   = 2.5f;    // ...then up to this at DRIVE 100 %
constexpr float BUMP_FULL_DRIVE = 0.35f;
constexpr float TONE_LP_MIN_HZ = 1500.f;
constexpr float TONE_LP_MAX_HZ = 20000.f;
constexpr float SHELF_HZ      = 2500.f;
constexpr float SHELF_MAX_DB  = 5.f;
constexpr float SMOOTH_S      = 0.005f;  // parameter smoothing (drive, mix, level...)
constexpr float FADE_S        = 0.005f;  // bypass crossfade
constexpr float ACT_RELEASE_S = 0.1f;    // clip activity LED release
} // namespace cal

// ---------------------------------------------------------------------------
// Knob laws (shared with the Rack module for display)
// ---------------------------------------------------------------------------
inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
// Small-signal linear gain of the clip path, 0 at DRIVE 0.
inline float driveGain(float d) {
	d = clampf(d, 0.f, 1.f);
	const float gmax = std::pow(10.f, cal::DRIVE_MAX_DB / 20.f);
	return gmax * (std::exp(cal::DRIVE_CURVE * d) - 1.f) / (std::exp(cal::DRIVE_CURVE) - 1.f);
}
inline float bodyHz(float b) {
	b = clampf(b, 0.f, 1.f);
	return cal::BODY_MAX_HZ * std::pow(cal::BODY_MIN_HZ / cal::BODY_MAX_HZ, b);
}
inline float xoverHz(float x) {
	x = clampf(x, 0.f, 1.f);
	if (x < cal::XOVER_OFF_END)
		return cal::XOVER_OFF_HZ * std::pow(cal::XOVER_MIN_HZ / cal::XOVER_OFF_HZ, x / cal::XOVER_OFF_END);
	float t = (x - cal::XOVER_OFF_END) / (1.f - cal::XOVER_OFF_END);
	return cal::XOVER_MIN_HZ * std::pow(cal::XOVER_MAX_HZ / cal::XOVER_MIN_HZ, t);
}
// Knob position giving `hz` (inverse of xoverHz in the 40..250 Hz range).
inline float xoverKnob(float hz) {
	return cal::XOVER_OFF_END + (1.f - cal::XOVER_OFF_END) * std::log(hz / cal::XOVER_MIN_HZ) / std::log(cal::XOVER_MAX_HZ / cal::XOVER_MIN_HZ);
}
// LEVEL knob 0..1 -> linear gain, 0 dB at 1/sqrt(2), +6 dB at 1.
inline float levelGain(float k) {
	k = clampf(k, 0.f, 1.f);
	return 2.f * k * k;
}
// Weight of the internal clean signal: 1 (pedal-style clean + clip) up to CLEAN_FADE_START,
// then smoothly down to CLEAN_MIN (mostly clipped signal: dirty).
inline float cleanWeight(float d) {
	float t = clampf((d - cal::CLEAN_FADE_START) / (1.f - cal::CLEAN_FADE_START), 0.f, 1.f);
	t = t * t * (3.f - 2.f * t);
	return 1.f - (1.f - cal::CLEAN_MIN) * t;
}
inline float bias(float character) {
	return cal::BIAS_MAX * clampf(character, 0.f, 1.f);
}

// ---------------------------------------------------------------------------
// Clipper (static part, also used to build the compensation table)
// ---------------------------------------------------------------------------
inline float sig(float v) {
	return v / std::sqrt(1.f + v * v);
}
// Biased sigmoid, unity slope and zero output at u = 0.
//   clip(u) = K (s(u / A + b) - s(b)),  K = A / s'(b),  s'(b) = (1 + b²)^-1.5
struct ClipShape {
	float b = 0.f, sb = 0.f, invA = 1.f / cal::CLIP_LEVEL, K = cal::CLIP_LEVEL;
	void set(float bias_) {
		b = bias_;
		sb = sig(b);
		float d = 1.f / ((1.f + b * b) * std::sqrt(1.f + b * b));
		K = cal::CLIP_LEVEL / d;
	}
	float operator()(float u) const {
		return K * (sig(u * invA + b) - sb);
	}
};

// ---------------------------------------------------------------------------
// Filters
// ---------------------------------------------------------------------------
// One-pole TPT (topology-preserving, safe under modulation). G = g / (1 + g).
inline float onePoleG(float fc, float fs) {
	float g = std::tan(PI * clampf(fc / fs, 1e-6f, 0.49f));
	return g / (1.f + g);
}
struct OnePole {
	float s = 0.f;
	inline float lp(float x, float G) {
		float v = (x - s) * G;
		float y = v + s;
		s = y + v;
		return y;
	}
	inline float hp(float x, float G) {
		return x - lp(x, G);
	}
	void clear() {
		s = 0.f;
	}
};

// State-variable filter (Simper / Cytomic), mixing coefficients m0..m2:
//   out = m0 * in + m1 * band + m2 * low
struct SvfCoef {
	float a1 = 1.f, a2 = 0.f, a3 = 0.f, k = 1.4142f, m0 = 1.f, m1 = 0.f, m2 = 0.f;
	void base(float fc, float fs, float k_, float gMul = 1.f) {
		float g = std::tan(PI * clampf(fc / fs, 1e-6f, 0.49f)) * gMul;
		k = k_;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void setLowpass(float fc, float fs, float q) {
		base(fc, fs, 1.f / q);
		m0 = 0.f; m1 = 0.f; m2 = 1.f;
	}
	void setBell(float fc, float fs, float q, float db) {
		float A = std::pow(10.f, db / 40.f);
		float kk = 1.f / (q * A);
		base(fc, fs, kk);
		m0 = 1.f; m1 = kk * (A * A - 1.f); m2 = 0.f;
	}
	void setHighShelf(float fc, float fs, float q, float db) {
		float A = std::pow(10.f, db / 40.f);
		float kk = 1.f / q;
		base(fc, fs, kk, std::sqrt(A));
		m0 = A * A; m1 = kk * (1.f - A) * A; m2 = 1.f - A * A;
	}
};
struct SvfState {
	float ic1 = 0.f, ic2 = 0.f;
	inline float process(const SvfCoef& c, float v0) {
		float v3 = v0 - ic2;
		float v1 = c.a1 * ic1 + c.a2 * v3;
		float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return c.m0 * v0 + c.m1 * v1 + c.m2 * v2;
	}
	// Low-pass and high-pass outputs at once (mixing coefficients ignored).
	inline void lowHigh(const SvfCoef& c, float v0, float& low, float& high) {
		float v3 = v0 - ic2;
		float v1 = c.a1 * ic1 + c.a2 * v3;
		float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		low = v2;
		high = v0 - c.k * v1 - v2;
	}
	void clear() {
		ic1 = ic2 = 0.f;
	}
};

// ---------------------------------------------------------------------------
// Oversampling: linear-phase half-band FIR (Kaiser, ~80 dB), polyphase, 4K-1 taps
// (only the centre tap 0.5 and the odd taps are non-zero).
// Round trip (up + down) = 2K - 1 samples of the lower rate.
// ---------------------------------------------------------------------------
template <int K>
struct HalfBandCoefs {
	float c[K]; // c[i] = h[mid ± (2i+1)]
	HalfBandCoefs() {
		const double beta = 7.86, pi = 3.14159265358979323846;
		double tmp[K], sum = 0.0;
		for (int i = 0; i < K; i++) {
			int m = 2 * i + 1;
			double r = (double)m / (double)(2 * K);
			double win = i0(beta * std::sqrt(1.0 - r * r)) / i0(beta);
			tmp[i] = std::sin(pi * m * 0.5) / (pi * m) * win;
			sum += 2.0 * tmp[i];
		}
		for (int i = 0; i < K; i++)
			c[i] = (float)(tmp[i] * 0.5 / sum); // odd taps sum to 0.5, centre 0.5: DC gain 1
	}
	static double i0(double x) {
		double s = 1.0, t = 1.0;
		for (int k = 1; k < 30; k++) {
			t *= (x / (2.0 * k)) * (x / (2.0 * k));
			s += t;
		}
		return s;
	}
};

// Newest-first doubled ring buffer: p()[j] = sample from j steps ago, 0 <= j < L.
template <int L>
struct Hist {
	float buf[2 * L];
	int w = 0;
	Hist() {
		clear();
	}
	void clear() {
		for (int i = 0; i < 2 * L; i++)
			buf[i] = 0.f;
		w = 0;
	}
	inline void push(float x) {
		w = (w == 0) ? L - 1 : w - 1;
		buf[w] = buf[w + L] = x;
	}
	inline const float* p() const {
		return buf + w;
	}
};

template <int K>
struct Upsampler2 {
	Hist<2 * K> x;
	// One input sample -> two output samples (even, then odd), delayed by (2K-1)/2 input samples.
	inline void process(const HalfBandCoefs<K>& hb, float in, float& y0, float& y1) {
		x.push(in);
		const float* p = x.p();
		float acc = 0.f;
		for (int i = 1; i <= K; i++)
			acc += hb.c[i - 1] * (p[K - 1 + i] + p[K - i]);
		y0 = 2.f * acc;
		y1 = p[K - 1];
	}
	void clear() {
		x.clear();
	}
};

template <int K>
struct Decimator2 {
	Hist<2 * K> e, o;
	inline float process(const HalfBandCoefs<K>& hb, float v0, float v1) {
		e.push(v0);
		o.push(v1);
		const float* pe = e.p();
		float acc = 0.5f * o.p()[K];
		for (int i = 1; i <= K; i++)
			acc += hb.c[i - 1] * (pe[K - 1 + i] + pe[K - i]);
		return acc;
	}
	void clear() {
		e.clear();
		o.clear();
	}
};

constexpr int HB1_K = 12; // first stage (base <-> 2x): 47 taps
constexpr int HB2_K = 6;  // second stage (2x <-> 4x): 23 taps, wide transition band
// Latency in base-rate samples. x4: the second stage round trip (2*HB2_K-1 samples at 2x)
// is padded with one 2x-rate sample to make it an integer number of base samples.
constexpr int LATENCY_X2 = 2 * HB1_K - 1;           // 23
constexpr int LATENCY_X4 = LATENCY_X2 + HB2_K;      // 29

// Fixed delay (runtime length <= 31 samples).
struct Delay {
	static const int N = 32;
	float buf[N];
	int w = 0;
	Delay() {
		clear();
	}
	void clear() {
		for (int i = 0; i < N; i++)
			buf[i] = 0.f;
		w = 0;
	}
	inline float process(float x, int d) {
		buf[w] = x;
		float y = buf[(w - d) & (N - 1)];
		w = (w + 1) & (N - 1);
		return y;
	}
};

// ---------------------------------------------------------------------------
// Parameters (all normalized knob positions, except level and inputRef)
// ---------------------------------------------------------------------------
struct Params {
	float drive = 0.35f;
	float tone = 0.5f;
	float body = 0.5f;
	float xover = 0.525f;      // ≈ 100 Hz (see xoverKnob)
	float character = 0.3f;
	float mix = 1.f;
	float level = 1.f;         // linear gain (see levelGain)
	float inputRef = 5.f;      // volts that map to 1.0 (the module uses 5 V)
};

// COLOR macro (single knob of the module): sets CHARACTER, BODY and XOVER together, from
// "tight / transistor" (0) to "fat / warm" (1). COLOR 0.5 = the defaults above.
//   character = color^COLOR_CHAR_EXP          (0 -> 0.3 -> 1)
//   body      = color                          (800 Hz -> 253 Hz -> 80 Hz)
//   xover     = 250 Hz · (40/250)^color        (250 Hz -> 100 Hz -> 40 Hz)
constexpr float COLOR_DEFAULT = 0.5f;
constexpr float COLOR_CHAR_EXP = 1.737f;  // 0.5^1.737 = 0.30
inline void applyColor(Params& p, float color) {
	color = clampf(color, 0.f, 1.f);
	p.character = std::pow(color, COLOR_CHAR_EXP);
	p.body = color;
	p.xover = xoverKnob(cal::XOVER_MAX_HZ * std::pow(cal::XOVER_MIN_HZ / cal::XOVER_MAX_HZ, color));
}

// ---------------------------------------------------------------------------
// Adaptive level compensation table: RMS(x) / RMS(w x + clip(G x)) for a sine x of amplitude L
// (w = cleanWeight(drive)), indexed by CHARACTER × DRIVE × level. The level axis is
// logarithmic: L = cal::COMP_LEVEL_MIN · 2^(k / PER_OCT). Looked up with the measured peak level of the
// signal entering the clipper, so the stage keeps the input level whatever the drive and the
// material (heavy drive no longer raises quiet notes and tails).
// ---------------------------------------------------------------------------
struct CompTable {
	static const int ND = 33, NC = 9, NL = 19, NP = 64, PER_OCT = 2;
	// level axis: cal::COMP_LEVEL_MIN .. COMP_LEVEL_MIN · 2^((NL-1)/PER_OCT) = 1/64 .. 32
	float inv[NC][ND][NL];
	CompTable() {
		float sn[NP];
		for (int n = 0; n < NP; n++)
			sn[n] = std::sin(2.f * PI * (n + 0.5f) / NP);
		for (int ci = 0; ci < NC; ci++) {
			ClipShape cs;
			cs.set(bias((float)ci / (NC - 1)));
			for (int di = 0; di < ND; di++) {
				float G = driveGain((float)di / (ND - 1));
				float w = cleanWeight((float)di / (ND - 1));
				for (int li = 0; li < NL; li++) {
					float L = cal::COMP_LEVEL_MIN * std::pow(2.f, (float)li / PER_OCT);
					double sx = 0.0, sy = 0.0, mean = 0.0;
					float y[NP];
					for (int n = 0; n < NP; n++) {
						float x = L * sn[n];
						y[n] = w * x + cs(G * x);
						mean += y[n];
						sx += (double)x * x;
					}
					mean /= NP; // the DC blocker removes the asymmetry offset
					for (int n = 0; n < NP; n++)
						sy += (y[n] - mean) * (y[n] - mean);
					inv[ci][di][li] = (float)std::sqrt(sx / sy);
				}
			}
		}
	}
	float lookup(float drive, float character, float level) const {
		float fd = clampf(drive, 0.f, 1.f) * (ND - 1), fc = clampf(character, 0.f, 1.f) * (NC - 1);
		float fl = level > cal::COMP_LEVEL_MIN ? clampf(std::log2(level / cal::COMP_LEVEL_MIN) * PER_OCT, 0.f, (float)(NL - 1)) : 0.f;
		int d0 = (int)fd, c0 = (int)fc, l0 = (int)fl;
		if (d0 > ND - 2) d0 = ND - 2;
		if (c0 > NC - 2) c0 = NC - 2;
		if (l0 > NL - 2) l0 = NL - 2;
		float td = fd - d0, tc = fc - c0, tl = fl - l0;
		auto at = [&](int c, int d) {
			return inv[c][d][l0] + tl * (inv[c][d][l0 + 1] - inv[c][d][l0]);
		};
		auto atc = [&](int c) {
			float a = at(c, d0);
			return a + td * (at(c, d0 + 1) - a);
		};
		float a = atc(c0);
		return a + tc * (atc(c0 + 1) - a);
	}
};

// ---------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------
class Engine {
public:
	Engine() {
		setSampleRate(48000.f);
		resetState();
		snapSmoothing();
	}

	void setSampleRate(float fs) {
		sampleRate = fs;
		smoothA = 1.f - std::exp(-1.f / (cal::SMOOTH_S * fs));
		fadeStep = 1.f / (cal::FADE_S * fs);
		actRelease = std::exp(-1.f / (cal::ACT_RELEASE_S * fs));
		dcG = onePoleG(cal::DC_HZ, fs);
		dirty = true;
		updateCoefs();
	}

	// 2 or 4. Changing it resets the filter states (call from the audio thread).
	void setOversampling(int os_) {
		os_ = (os_ >= 4) ? 4 : 2;
		if (os_ == os)
			return;
		os = os_;
		latency = (os == 4) ? LATENCY_X4 : LATENCY_X2;
		resetState();
		for (int i = 0; i < 2; i++)
			rawDelay[i].clear();
		dirty = true;
		updateCoefs();
	}
	int oversampling() const {
		return os;
	}
	// Processing latency in samples (same for all paths).
	int latencySamples() const {
		return latency;
	}

	// Control rate (e.g. every 16 samples). Cheap when nothing changed.
	void setParams(const Params& p) {
		if (p.drive != prm.drive || p.tone != prm.tone || p.body != prm.body || p.xover != prm.xover ||
		    p.character != prm.character || p.mix != prm.mix || p.level != prm.level || p.inputRef != prm.inputRef)
			dirty = true;
		prm = p;
		updateCoefs();
	}

	// Effect on/off (bypass button XOR gate). Crossfaded over FADE_S.
	void setActive(bool on) {
		active = on;
	}
	bool isActive() const {
		return active;
	}

	// Input and output in volts. `stereo` false: only inL is used (mono source), outR = outL.
	void process(float inL, float inR, bool stereo, float& outL, float& outR) {
		// Bypass crossfade state
		if (active && fade < 1.f) {
			if (fade == 0.f)
				resetState(); // resume from bypass: no stale filter / oversampler content
			fade += fadeStep;
			if (fade > 1.f) fade = 1.f;
		} else if (!active && fade > 0.f) {
			fade -= fadeStep;
			if (fade < 0.f) fade = 0.f;
		}
		const float rawL = rawDelay[0].process(inL, latency);
		const float rawR = stereo ? rawDelay[1].process(inR, latency) : rawL;
		if (fade == 0.f && !active) {
			outL = rawL;
			outR = rawR;
			activity *= actRelease;
			return;
		}

		smoothParams();
		const float ref = prm.inputRef, invRef = 1.f / ref;
		float yL = ch[0].process(*this, inL * invRef) * ref;
		float yR = stereo ? ch[1].process(*this, inR * invRef) * ref : yL;

		if (fade < 1.f) {
			yL = rawL + fade * (yL - rawL);
			yR = rawR + fade * (yR - rawR);
		}
		outL = yL;
		outR = yR;
	}

	// Clip activity 0..1 (peak, released over ACT_RELEASE_S), for the DRIVE LED.
	float clipActivity() const {
		return activity * fade;
	}

	// Snap smoothed values to their targets (initialization, tests).
	void snapSmoothing() {
		updateCoefs();
		sG = tG; sDrive = tDrive; sChar = tChar; sClean = tClean; sMix = tMix; sLevel = tLevel; sBias = tBias;
		clip.set(sBias);
	}

	void resetState() {
		for (int i = 0; i < 2; i++)
			ch[i].clear();
	}

	const Params& params() const {
		return prm;
	}

private:
	struct Channel {
		SvfState xa, xb, xc;     // LR4 crossover: Butterworth(x) -> LP: Butterworth, HP: Butterworth
		Upsampler2<HB1_K> up1;
		Decimator2<HB1_K> down1;
		Upsampler2<HB2_K> up2;
		Decimator2<HB2_K> down2;
		float pad = 0.f;         // x4: one 2x-rate sample of delay before the second stage
		OnePole body;            // pre-emphasis HP, runs at the oversampled rate
		float vPrev = 0.f, fPrev = 1.f;
		float env = 0.f;          // peak level of the clipper input (hm)
		float gain = -1.f;        // adaptive compensation, ramped; < 0 = not initialized
		float gainStep = 0.f;
		int gainCnt = 0;
		OnePole dc;
		SvfState bump, lp, shelf;
		Delay lowDelay, dryDelay;

		void clear() {
			xa.clear(); xb.clear(); xc.clear();
			up1.clear(); down1.clear();
			up2.clear(); down2.clear();
			pad = 0.f;
			body.clear();
			vPrev = 0.f; fPrev = 1.f;
			env = 0.f; gain = -1.f; gainStep = 0.f; gainCnt = 0;
			dc.clear();
			bump.clear(); lp.clear(); shelf.clear();
			lowDelay.clear(); dryDelay.clear();
		}

		// One sample at the oversampled rate, clip antialiased by ADAA:
		//   h = lm + hm  (lm: below the BODY corner, hm = HP_body(h))
		//   out = lm + comp · (hm + clip(G · hm))
		// The level compensation only applies to the part that feeds the clipper: the clean
		// low-mids between XOVER and the BODY corner stay at unity gain (no thinning of the bass).
		inline float stage(Engine& e, float h) {
			float hm = body.hp(h, e.bodyG);
			const float ah = std::fabs(hm);
			env += (ah > env ? e.envAtt : e.envRel) * (ah - env);
			float u = e.sG * hm;
			const ClipShape& cs = e.clip;
			float v = u * cs.invA + cs.b;
			float f = std::sqrt(1.f + v * v);
			float s = (v + vPrev) / (f + fPrev); // ADAA of v / sqrt(1 + v²)
			vPrev = v;
			fPrev = f;
			float c = cs.K * (s - cs.sb);
			float a = std::fabs(u - c) * e.actScale;
			if (a > e.activityInst) e.activityInst = a;
			return (h - hm) + gain * (e.sClean * hm + c);
		}

		// x4 path for one 2x-rate sample.
		inline float stage4(Engine& e, float h2) {
			float a, b;
			up2.process(e.hb2, h2, a, b);
			// stage() has state: evaluate the even sample first (argument order is unspecified)
			float ya = stage(e, a);
			float yb = stage(e, b);
			return down2.process(e.hb2, ya, yb);
		}

		inline float process(Engine& e, float x) {
			// LR4 crossover: low = BW2(BW2(x)), high = BW2hp(BW2hp(x)); low + high = 2nd-order allpass.
			float l1, h1, low, high, t;
			xa.lowHigh(e.xoverC, x, l1, h1);
			xb.lowHigh(e.xoverC, l1, low, t);
			xc.lowHigh(e.xoverC, h1, t, high);
			const int d = e.latency;
			float dry = dryDelay.process(low + high, d);
			float lowD = lowDelay.process(low, d);

			// Adaptive compensation, looked up every COMP_DIV samples and ramped in between.
			if (--gainCnt <= 0) {
				gainCnt = COMP_DIV;
				const float target = e.comp.lookup(e.sDrive, e.sChar, env);
				if (gain < 0.f) gain = target;
				gainStep = (target - gain) / COMP_DIV;
			}
			gain += gainStep;

			float h0, hOdd, w;
			up1.process(e.hb1, high, h0, hOdd);
			if (e.os == 4) {
				// Polyphase 2x-rate stream (h0, hOdd) delayed by one 2x sample: (pad, h0), pad = hOdd.
				float p0 = pad, p1 = h0;
				pad = hOdd;
				// One 2x->4x->2x round trip per 2x sample (one continuous 2x-rate stream).
				float y0 = stage4(e, p0);
				float y1 = stage4(e, p1);
				w = down1.process(e.hb1, y0, y1);
			} else {
				float y0 = stage(e, h0); // even sample first (see stage4)
				float y1 = stage(e, hOdd);
				w = down1.process(e.hb1, y0, y1);
			}

			w = dc.hp(w, e.dcG);
			w = bump.process(e.bumpC, w);
			float tl = lp.process(e.lpC, w);
			w += e.lpMix * (tl - w);
			w = shelf.process(e.shelfC, w);
			float wet = lowD + w;

			return (dry + e.sMix * (wet - dry)) * e.sLevel;
		}
	};

	void updateCoefs() {
		if (!dirty)
			return;
		dirty = false;
		const float fs = sampleRate;
		tG = driveGain(prm.drive);
		tDrive = clampf(prm.drive, 0.f, 1.f);
		tChar = clampf(prm.character, 0.f, 1.f);
		tClean = cleanWeight(prm.drive);
		tMix = clampf(prm.mix, 0.f, 1.f);
		tLevel = prm.level;
		tBias = bias(prm.character);
		xoverC.setLowpass(xoverHz(prm.xover), fs, 0.70710678f);
		bodyG = onePoleG(bodyHz(prm.body), (float)os * fs);
		envAtt = 1.f - std::exp(-1.f / (cal::ENV_ATTACK_S * os * fs));
		envRel = 1.f - std::exp(-1.f / (cal::ENV_RELEASE_S * os * fs));
		float bumpDb = cal::BUMP_DB * clampf(prm.drive / cal::BUMP_FULL_DRIVE, 0.f, 1.f) +
		               (cal::BUMP_MAX_DB - cal::BUMP_DB) * clampf((prm.drive - cal::BUMP_FULL_DRIVE) / (1.f - cal::BUMP_FULL_DRIVE), 0.f, 1.f);
		bumpC.setBell(cal::BUMP_HZ, fs, cal::BUMP_Q, bumpDb);
		float tone = clampf(prm.tone, 0.f, 1.f);
		float lpHz = cal::TONE_LP_MIN_HZ * std::pow(cal::TONE_LP_MAX_HZ / cal::TONE_LP_MIN_HZ, clampf(tone / 0.5f, 0.f, 1.f));
		if (lpHz > 0.45f * fs) lpHz = 0.45f * fs;
		lpC.setLowpass(lpHz, fs, 0.70710678f);
		lpMix = clampf((0.5f - tone) / 0.1f, 0.f, 1.f); // LP fully in below 40 %, out at 50 %
		shelfC.setHighShelf(cal::SHELF_HZ, fs, 0.70710678f, cal::SHELF_MAX_DB * clampf((tone - 0.5f) / 0.5f, 0.f, 1.f));
	}

	inline void smoothParams() {
		const float a = smoothA;
		sG += a * (tG - sG);
		sDrive += a * (tDrive - sDrive);
		sChar += a * (tChar - sChar);
		sClean += a * (tClean - sClean);
		sMix += a * (tMix - sMix);
		sLevel += a * (tLevel - sLevel);
		if (sBias != tBias) {
			sBias += a * (tBias - sBias);
			if (std::fabs(tBias - sBias) < 1e-5f) sBias = tBias;
			clip.set(sBias);
		}
		// activity: peak hold with release, from the previous sample's instantaneous value
		activity = activityInst > activity ? activityInst : activity * actRelease;
		if (activity > 1.f) activity = 1.f;
		activityInst = 0.f;
	}

	// Shared data
	HalfBandCoefs<HB1_K> hb1;
	HalfBandCoefs<HB2_K> hb2;
	CompTable comp;
	Channel ch[2];
	Delay rawDelay[2];
	Params prm;
	bool dirty = true;
	bool active = true;
	float fade = 1.f;
	int os = 4;
	int latency = LATENCY_X4;

	float sampleRate = 48000.f;
	float smoothA = 0.f, fadeStep = 0.f, actRelease = 0.f;
	float bodyG = 0.f, dcG = 0.f, envAtt = 0.f, envRel = 0.f;
	static const int COMP_DIV = 8;
	SvfCoef xoverC, bumpC, lpC, shelfC;
	float lpMix = 0.f;
	ClipShape clip;

	// targets / smoothed values
	float tG = 0.f, tDrive = 0.f, tChar = 0.f, tClean = 1.f, tMix = 1.f, tLevel = 1.f, tBias = 0.f;
	float sG = 0.f, sDrive = 0.f, sChar = 0.f, sClean = 1.f, sMix = 1.f, sLevel = 1.f, sBias = 0.f;

	float activity = 0.f, activityInst = 0.f;
	const float actScale = 1.f / (2.f * cal::CLIP_LEVEL);
};

} // namespace grease
