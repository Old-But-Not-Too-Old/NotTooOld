// Clap - DSP core (analog-style hand clap, 80s drum machine character)
// Pure C++11 (no VCV Rack dependency) so it can be unit-tested on a desktop
// and run on the 4ms MetaModule without changes. No allocation anywhere.
// License: GPL-3.0-or-later (see LICENSE)
//
// Model:
//   noise A -> BP (tone, reso)                         -> VCA <- burst env --+
//   noise B -> BP (tone*TAIL_RATIO) -> HP (voicing)     -> VCA <- tail env  --+-> mix -> drive -> level
//
//   burst env : N impacts (instant attack, exponential decay, `snap` = time to -43 dB),
//               spaced by `spread`, optional random jitter (`humanize`).
//   tail env  : starts on the last impact. Sum of a fast "bump" (u/tf * e^(1-u/tf),
//               peaks tf after the impact) and a slow exponential (`decay` = time to -43 dB).
//
// The default values (namespace clap::cal) were fitted on two TR-909 clap recordings
// with tools/Clap/analyze.py and the fitting scripts described in tools/Clap/README.md:
//   impact tau 3.8 ms, tail bump 0.253 @ 5.9 ms, tail slow 0.237 / tau 50 ms,
//   burst BP 1354 Hz Q 1.28, tail BP 1006 Hz Q 1.56 + HP 490 Hz Q 0.84, spread ~10 ms.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace clap {

constexpr float PI = 3.14159265358979f;

// ---------------------------------------------------------------------------
// Calibration constants (defaults = classic 909 clap)
// ---------------------------------------------------------------------------
namespace cal {
constexpr int   CLAPS       = 4;        // impacts in the burst (last one leads into the tail)
constexpr float SPREAD      = 0.010f;   // s between impacts
constexpr float SNAP        = 0.019f;   // s, impact time to -43 dB (= 5 tau, tau 3.8 ms)
constexpr float TONE        = 1350.f;   // Hz, burst band-pass centre
constexpr float RESO        = 1.3f;     // burst band-pass Q
constexpr float DECAY       = 0.250f;   // s, slow tail time to -43 dB (= 5 tau, tau 50 ms)
constexpr float MIX         = 0.5f;     // 0.5 = 909 balance
constexpr float ACCENT      = 1.0f;     // accent amount (1 = +6 dB)

constexpr float TAIL_RATIO  = 0.745f;   // tail BP frequency / burst BP frequency (1006 / 1350)
constexpr float TAIL_Q      = 1.2f;     // tail BP Q / burst BP Q (1.56 / 1.3)
constexpr float TAIL_HP     = 0.49f;    // tail HP frequency / tail BP frequency (BP mode only)
constexpr float TAIL_HP_Q   = 0.84f;
constexpr float TAIL_FAST   = 0.253f;   // tail bump peak, relative to one impact
constexpr float TAIL_FAST_T = 0.118f;   // bump time constant / slow tail time constant (5.9 / 50)
constexpr float TAIL_SLOW   = 0.237f;   // slow tail start level, relative to one impact
constexpr float TAIL_ONLY   = 3.0f;     // tail gain at MIX = 100 % (so the tail alone is not quiet)
constexpr float TAIL_NORM   = 0.968f;   // tail chain noise gain = burst chain noise gain (measured)

constexpr float OUT_GAIN    = 1.0f;     // global trim so that Init peaks near +-1 (= +-5 V)
}  // namespace cal

constexpr int MAX_CLAPS = 8;

enum FilterMode { MODE_BP = 0, MODE_HP = 1, MODE_LP = 2 };

// All values are "already resolved": the Rack wrapper applies knobs,
// attenuverters and CV before filling this struct.
struct Params {
	int   claps    = cal::CLAPS;   // 1..8   (read at trigger time)
	float spread   = cal::SPREAD;  // s      (read at trigger time)
	float humanize = 0.f;          // 0..1   (read at trigger time)
	float snap     = cal::SNAP;    // s      (read at trigger time)
	float tone     = cal::TONE;    // Hz (includes V/Oct)
	float reso     = cal::RESO;    // Q, 0.5..8
	int   mode     = MODE_BP;
	float decay    = cal::DECAY;   // s
	float mix      = cal::MIX;     // 0..1
	float drive    = 0.f;          // 0..1
	float accent   = cal::ACCENT;  // 0..1
	float level    = 0.8f;         // 0..1
};

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// RBJ biquad, transposed direct form II.
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float s1 = 0.f, s2 = 0.f;

	// Costly (sin/cos): call at control rate only.
	void design(int mode, float sr, float freq, float q) {
		freq = clampf(freq, 20.f, 0.45f * sr);
		const float w0 = 2.f * PI * freq / sr;
		const float cw = std::cos(w0), sw = std::sin(w0);
		const float alpha = sw / (2.f * q);
		const float inv = 1.f / (1.f + alpha);
		switch (mode) {
			case MODE_HP:
				b0 = 0.5f * (1.f + cw) * inv;
				b1 = -(1.f + cw) * inv;
				b2 = b0;
				break;
			case MODE_LP:
				b0 = 0.5f * (1.f - cw) * inv;
				b1 = (1.f - cw) * inv;
				b2 = b0;
				break;
			default:  // band-pass, 0 dB peak gain
				b0 = alpha * inv;
				b1 = 0.f;
				b2 = -alpha * inv;
				break;
		}
		a1 = -2.f * cw * inv;
		a2 = (1.f - alpha) * inv;
	}
	void bypass() {
		b0 = 1.f;
		b1 = b2 = a1 = a2 = 0.f;
	}
	inline float process(float x) {
		const float y = b0 * x + s1;
		s1 = b1 * x - a1 * y + s2;
		s2 = b2 * x - a2 * y;
		return y;
	}
	void clear() {
		s1 = s2 = 0.f;
	}
};

// Loudness compensation so that TONE / RESO / MODE change the colour more
// than the level. White noise power through a constant-peak band-pass is
// proportional to bandwidth (freq / Q); through a low-pass to freq.
inline float noiseComp(int mode, float freq, float q) {
	switch (mode) {
		case MODE_HP:
			return 0.6f;
		case MODE_LP:
			return clampf(std::sqrt(cal::TONE / freq), 0.25f, 4.f) * 0.6f;
		default:
			return clampf(std::sqrt((q / cal::RESO) * (cal::TONE / freq)), 0.25f, 4.f);
	}
}

class Voice {
public:
	Voice() {
		setSampleRate(48000.f);
		reset();
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		invSr = 1.f / sr;
		chokeStep = 1.f / (0.002f * sr);  // 2 ms fade on choke
		// white noise spreads its power over sr/2: keep the filtered level constant
		noiseScale = std::sqrt(sr / 48000.f);
		dirty = true;
		update(p);
	}

	void reset() {
		active = false;
		burstEnv = slowEnv = fastExp = 0.f;
		tailOn = false;
		chokeGain = 1.f;
		choking = false;
		nImpacts = nextImpact = 0;
		t = 0;
		fBurst.clear();
		fTail.clear();
		fTailHp.clear();
	}

	// Call at control rate (e.g. every 16 samples). Cheap when nothing moved.
	void update(const Params& params) {
		if (dirty || params.tone != p.tone || params.reso != p.reso || params.mode != p.mode) {
			const float q = clampf(params.reso, 0.5f, 8.f);
			const float ft = params.tone * cal::TAIL_RATIO;
			fBurst.design(params.mode, sampleRate, params.tone, q);
			fTail.design(params.mode, sampleRate, ft, q * cal::TAIL_Q);
			if (params.mode == MODE_BP)
				fTailHp.design(MODE_HP, sampleRate, ft * cal::TAIL_HP, cal::TAIL_HP_Q);
			else
				fTailHp.bypass();
			comp = noiseComp(params.mode, params.tone, q);
			compTail = noiseComp(params.mode, ft, q * cal::TAIL_Q) * (params.mode == MODE_BP ? cal::TAIL_NORM : 1.f);
		}
		if (dirty || params.decay != p.decay) {
			const float tauS = std::max(params.decay, 0.005f) * 0.2f;  // decay = 5 tau
			const float tauF = tauS * cal::TAIL_FAST_T;
			slowCoef = std::exp(-invSr / tauS);
			fastCoef = std::exp(-invSr / tauF);
			fastInvTau = invSr / tauF;  // per-sample increment of u / tauF
		}
		if (dirty || params.mix != p.mix) {
			const float m = clampf(params.mix, 0.f, 1.f);
			if (m <= 0.5f) {
				gBurst = 1.f;
				gTail = 2.f * m;
			}
			else {
				gBurst = 2.f * (1.f - m);
				gTail = 1.f + (2.f * m - 1.f) * (cal::TAIL_ONLY - 1.f);
			}
		}
		p = params;
		dirty = false;
	}

	// Starts a new clap. CLAPS / SPREAD / HUMANIZE / SNAP are frozen here.
	// The previous tail keeps decaying until the new tail starts (no click).
	void trigger(bool accent) {
		active = true;
		choking = false;
		chokeGain = 1.f;
		hitGain = accent ? 1.f + clampf(p.accent, 0.f, 1.f) : 1.f;

		nImpacts = p.claps < 1 ? 1 : (p.claps > MAX_CLAPS ? MAX_CLAPS : p.claps);
		const float spreadS = std::max(p.spread, 0.0005f) * sampleRate;
		const float h = clampf(p.humanize, 0.f, 1.f);
		float when = 0.f;
		for (int i = 0; i < nImpacts; i++) {
			float at = i * spreadS;
			float amp = 1.f;
			if (h > 0.f) {
				if (i > 0)
					at += h * 0.35f * spreadS * hrng.next();   // +-35 % timing jitter
				amp = 1.f - h * 0.5f * (0.5f + 0.5f * hrng.next());  // up to -50 %
			}
			if (at < when)
				at = when;  // keep impacts ordered
			when = at;
			impactAt[i] = uint32_t(at);
			impactAmp[i] = amp;
		}
		snapCoef = std::exp(-5.f * invSr / std::max(p.snap, 0.001f));
		nextImpact = 0;
		t = 0;
	}

	// Fades the current sound out in ~2 ms.
	void choke() {
		if (active)
			choking = true;
	}

	bool isActive() const {
		return active;
	}
	// Output envelope (for the panel LED), 0..1.
	float envelope() const {
		return active ? clampf(chokeGain * (gBurst * burstEnv + gTail * tailEnv), 0.f, 1.f) : 0.f;
	}

	// Returns the audio sample, nominal +-1.
	float process() {
		if (!active)
			return 0.f;

		// ---- impact scheduler ----
		while (nextImpact < nImpacts && t >= impactAt[nextImpact]) {
			burstEnv = std::max(burstEnv, impactAmp[nextImpact]);
			if (nextImpact == nImpacts - 1) {  // last impact leads into the tail
				// keep what is left of a previous tail, the new one starts on top of it
				slowEnv = std::max(slowEnv, cal::TAIL_SLOW);
				fastExp = 1.f;
				fastU = 0.f;
				tailOn = true;
			}
			nextImpact++;
		}
		t++;

		// ---- envelopes ----
		burstEnv *= snapCoef;
		slowEnv *= slowCoef;
		float fast = 0.f;
		if (tailOn) {
			fast = cal::TAIL_FAST * 2.7182818f * fastU * fastExp;  // u/tf * e^(1 - u/tf)
			fastU += fastInvTau;
			fastExp *= fastCoef;
		}
		tailEnv = slowEnv + fast;

		if (choking) {
			chokeGain -= chokeStep;
			if (chokeGain <= 0.f) {
				finish();
				return 0.f;
			}
		}
		if (nextImpact >= nImpacts && burstEnv < 1e-4f && tailEnv < 1e-4f && fastU > 1.f) {
			finish();
			return 0.f;
		}

		// ---- noise -> filters -> VCAs (independent noises: burst and tail add in power) ----
		const float b = fBurst.process(rngA.next() * noiseScale) * burstEnv * gBurst * comp;
		const float tl = fTailHp.process(fTail.process(rngB.next() * noiseScale)) * tailEnv * gTail * compTail;
		float x = (b + tl) * cal::OUT_GAIN * 3.f * hitGain * chokeGain;

		// ---- drive: soft clip, rough level compensation ----
		const float d = clampf(p.drive, 0.f, 1.f);
		if (d > 0.f) {
			const float g = 1.f + d * d * 12.f;
			const float y = x * g;
			x = (y / (1.f + std::fabs(y))) * (1.f + d);
		}
		return x * p.level;
	}

private:
	struct Rng {
		uint32_t s;
		explicit Rng(uint32_t seed) : s(seed) {}
		inline float next() {  // [-1, 1)
			s ^= s << 13;
			s ^= s >> 17;
			s ^= s << 5;
			return float(int32_t(s)) * (1.f / 2147483648.f);
		}
	};

	void finish() {
		active = false;
		burstEnv = slowEnv = tailEnv = fastExp = 0.f;
		tailOn = false;
		chokeGain = 1.f;
		choking = false;
		fBurst.clear();
		fTail.clear();
		fTailHp.clear();
	}

	Params p;
	bool dirty = true;
	float sampleRate = 48000.f, invSr = 1.f / 48000.f;

	Biquad fBurst, fTail, fTailHp;
	float comp = 1.f, compTail = 1.f, noiseScale = 1.f;
	float gBurst = 1.f, gTail = 1.f;
	float slowCoef = 0.f, fastCoef = 0.f, fastInvTau = 0.f;

	bool active = false;
	uint32_t t = 0;
	int nImpacts = 0, nextImpact = 0;
	uint32_t impactAt[MAX_CLAPS] = {};
	float impactAmp[MAX_CLAPS] = {};
	float snapCoef = 0.f;
	float burstEnv = 0.f, tailEnv = 0.f;
	float slowEnv = 0.f, fastExp = 0.f, fastU = 0.f;
	bool tailOn = false;
	float hitGain = 1.f;

	bool choking = false;
	float chokeGain = 1.f, chokeStep = 0.f;

	Rng rngA{0x9E3779B9u};  // burst noise
	Rng rngB{0x7F4A7C15u};  // tail noise
	Rng hrng{0x2545F491u};  // humanize draws (separate so Init stays deterministic)
};

}  // namespace clap
