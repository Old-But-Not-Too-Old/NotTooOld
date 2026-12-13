// HiHat - DSP core (closed + open hi-hat, 80s drum machine character)
// Pure C++11 (no VCV Rack dependency) so it can be unit-tested on a desktop
// and run on the 4ms MetaModule without changes. No allocation anywhere.
// Spec: docs/Specs/HiHat_Specs.md
// License: GPL-3.0-or-later (see LICENSE)
//
// One Voice per sound (CH, OH), same structure, different calibration:
//
//   partials (sines, freq x tune, own decay) --+
//   white noise -> HP -> LP (freq x tune)  ----+--> x source env --> GRIT (N-bit quantiser,
//   click (noise burst -> BP, ~1-2 ms)     ----+                     optional S&H clock x tune)
//                                                --> VCA (hold + exp) --> TONE (LP/HP) --> x vel x accent x level
//
// The 909 hats are 6-bit ROM samples: nothing is sampled here, the model parameters
// (partial frequencies / levels / decays, noise colour, envelopes) were measured on
// recordings with tools/Hihat/analyze.py and fit_partials.py (see tools/Hihat/README.md).
// Every hit is identical (fixed partial phases, noise seed reset), like a ROM playback.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hihat {

constexpr float PI = 3.14159265358979f;
constexpr int MAX_PARTIALS = 24;

struct Partial {
	float freq;      // Hz at TUNE = 0
	float amp;       // linear, strongest = 1
	float relDecay;  // dB/ms relative to the whole sound (< 0 = dies faster)
};

// ---------------------------------------------------------------------------
// Calibration (defaults = classic 909 hats). Tables from tools/Hihat/fit_partials.py.
// ---------------------------------------------------------------------------
namespace cal {

// CH: {frequency Hz, amplitude (strongest = 1), relative decay dB/ms}
constexpr Partial CH_PARTIALS[] = {
	{597.5f, 0.4424f, -0.1493f},
	{919.9f, 0.3496f, -0.1187f},
	{1087.1f, 0.2751f, -0.0835f},
	{1230.4f, 0.3542f, -0.0223f},
	{1621.1f, 0.3912f, -0.0627f},
	{3034.0f, 0.5431f, -0.0616f},
	{3490.2f, 0.3571f, -0.0082f},
	{3633.5f, 0.4443f, +0.0107f},
	{4076.8f, 0.4262f, -0.0777f},
	{4193.5f, 0.3808f, -0.0163f},
	{4622.1f, 1.0000f, -0.0447f},
	{4789.9f, 0.4309f, -0.0563f},
	{4935.3f, 0.4661f, -0.0324f},
	{5345.4f, 0.6223f, -0.0086f},
	{5450.1f, 0.6418f, +0.0190f},
	{6284.5f, 0.7956f, -0.0363f},
	{7386.2f, 0.4900f, +0.0180f},
	{7467.0f, 0.4516f, -0.0237f},
	{7814.6f, 0.3831f, -0.0787f},
	{7943.3f, 0.6007f, +0.0101f},
	{10805.8f, 0.2180f, -0.0407f},
	{11627.3f, 0.1538f, -0.0116f},
	{12093.2f, 0.1410f, -0.0241f},
	{12702.4f, 0.1430f, -0.0192f},
};

// OH: {frequency Hz, amplitude (strongest = 1), relative decay dB/ms}
constexpr Partial OH_PARTIALS[] = {
	{561.1f, 0.3958f, -0.0301f},
	{956.1f, 0.4307f, -0.0271f},
	{1442.5f, 1.0000f, -0.0640f},
	{2160.8f, 0.3663f, -0.0295f},
	{3044.2f, 0.4226f, -0.0332f},
	{3536.8f, 0.7586f, -0.0239f},
	{3674.5f, 0.6096f, -0.0062f},
	{3733.9f, 0.7681f, -0.0190f},
	{4627.6f, 0.3832f, +0.0511f},
	{4857.7f, 0.3851f, -0.0147f},
	{5060.4f, 0.6044f, -0.0513f},
	{5390.6f, 0.6520f, -0.0291f},
	{5483.5f, 0.5384f, -0.0144f},
	{5585.7f, 0.5313f, -0.0099f},
	{5777.4f, 0.6338f, -0.0225f},
	{6534.6f, 0.4354f, -0.0009f},
	{6644.1f, 0.7514f, -0.0364f},
	{6893.8f, 0.6321f, -0.0389f},
	{7136.4f, 0.4853f, +0.0022f},
	{7465.9f, 0.8016f, -0.0549f},
	{7710.5f, 0.3798f, -0.0220f},
	{8250.4f, 0.3908f, -0.0405f},
	{8555.1f, 0.5141f, -0.0041f},
	{10308.2f, 0.4458f, -0.0461f},
};

constexpr float ACCENT = 1.0f;  // accent amount (1 = +6 dB)
constexpr float LEVEL  = 0.8f;
constexpr float GRIT   = 0.5f;  // 0.5 = 6 bits, full clock
constexpr float METAL  = 0.5f;  // 0.5 = calibrated partial / noise balance
// The "sample" (source, before the quantiser) decays naturally down to this level (-18 dB),
// then the VCA takes over the whole slope: long DECAY settings keep a steady 6-bit grain
// instead of falling under the last quantiser step and stopping dead.
constexpr float SRC_FLOOR = 0.125f;

}  // namespace cal

// Per-sound calibration. Plain values so the offline renderer can override them.
struct VoiceCal {
	const Partial* partials;
	int nPartials;
	float partialGain;  // partial sum (normalised to unit RMS) gain
	float noiseGain;    // noise (normalised to ~unit RMS) gain
	float noiseHp, noiseHpQ;
	float noiseLp, noiseLpQ;
	float noiseFloor;   // white noise added under the high-passed noise (broadband floor)
	float clickGain;    // click start level, relative to the source
	float clickTau;     // s
	float clickFreq, clickQ;
	float hold;         // s, envelope plateau before the decay
	float natSlope;     // dB/ms, max decay of the "sample" itself (before the quantiser)
	float decay;        // s, default DECAY (time to -60 dB, hold included)
	float srcScale;     // source level into the quantiser (full scale = +-1)
	float outGain;      // so that Init peaks near +-1 (= +-5 V)
};

inline VoiceCal chCal() {
	// fitted by tools/Hihat/fit_model.py on "HHC 9x9 Clean 02" (envelope) + Clean 02 / MPC 05 (spectrum)
	VoiceCal c;
	c.partials = cal::CH_PARTIALS;
	c.nPartials = int(sizeof(cal::CH_PARTIALS) / sizeof(Partial));
	c.partialGain = 1.0f;
	c.noiseGain = 1.02f;
	c.noiseHp = 6594.f;   // HP above LP: a broad bump around 5 kHz over the white floor
	c.noiseHpQ = 0.66f;
	c.noiseLp = 4554.f;
	c.noiseLpQ = 0.54f;
	c.noiseFloor = 0.255f;
	c.clickGain = 0.665f;
	c.clickTau = 0.00136f;
	c.clickFreq = 188.f;
	c.clickQ = 0.55f;
	c.hold = 0.003f;
	c.natSlope = 0.12f;   // most of the CH decay is the VCA (after the DAC), else the 6-bit source dies early
	c.decay = 0.162f;
	c.srcScale = 0.171f;  // source peak ~0.95 of the quantiser full scale (no clipping)
	c.outGain = 1.05f;
	return c;
}

inline VoiceCal ohCal() {
	// fitted by tools/Hihat/fit_model.py on "HHO 9x9 Color 02" (envelope) + the three OH (spectrum)
	VoiceCal c;
	c.partials = cal::OH_PARTIALS;
	c.nPartials = int(sizeof(cal::OH_PARTIALS) / sizeof(Partial));
	c.partialGain = 1.0f;
	c.noiseGain = 1.09f;
	c.noiseHp = 4391.f;
	c.noiseHpQ = 0.34f;
	c.noiseLp = 10090.f;
	c.noiseLpQ = 0.50f;
	c.noiseFloor = 0.423f;
	c.clickGain = 0.437f;
	c.clickTau = 0.0023f;
	c.clickFreq = 814.f;
	c.clickQ = 0.80f;
	c.hold = 0.0086f;
	c.natSlope = 0.09f;
	c.decay = 0.357f;
	c.srcScale = 0.22f;   // source peak ~0.95 of the quantiser full scale (no clipping)
	c.outGain = 1.05f;
	return c;
}

// All values "already resolved": the Rack wrapper applies knobs and CV first.
struct Params {
	float tune   = 1.f;          // frequency ratio (1 = original), includes V/Oct
	float decay  = 0.f;          // s, time to -60 dB; <= 0 means "calibrated default"
	float level  = cal::LEVEL;   // 0..1
	float tone   = 0.f;          // -1 (dark) .. 0 (neutral) .. +1 (thin)
	float metal  = cal::METAL;   // 0..1
	float grit   = cal::GRIT;    // 0..1
	float accent = cal::ACCENT;  // 0..1
};

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// dB/ms slope -> per-sample multiplier
inline float slopeCoef(float dbPerMs, float sr) {
	return std::pow(10.f, -dbPerMs * 1000.f / (20.f * sr));
}

enum FilterType { F_LP, F_HP, F_BP };

// RBJ biquad, transposed direct form II.
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float s1 = 0.f, s2 = 0.f;

	// Costly (sin/cos): control rate only.
	void design(int type, float sr, float freq, float q) {
		freq = clampf(freq, 10.f, 0.45f * sr);
		const float w0 = 2.f * PI * freq / sr;
		const float cw = std::cos(w0), sw = std::sin(w0);
		const float alpha = sw / (2.f * q);
		const float inv = 1.f / (1.f + alpha);
		switch (type) {
			case F_HP:
				b0 = 0.5f * (1.f + cw) * inv;
				b1 = -(1.f + cw) * inv;
				b2 = b0;
				break;
			case F_LP:
				b0 = 0.5f * (1.f - cw) * inv;
				b1 = (1.f - cw) * inv;
				b2 = b0;
				break;
			default:  // band-pass, 0 dB peak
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
	// Complex response at w (rad/sample). Setup-time only.
	void response(float w, float& re, float& im) const {
		const float c1 = std::cos(w), s1w = std::sin(w), c2 = std::cos(2.f * w), s2w = std::sin(2.f * w);
		const float nr = b0 + b1 * c1 + b2 * c2, ni = -b1 * s1w - b2 * s2w;
		const float dr = 1.f + a1 * c1 + a2 * c2, di = -a1 * s1w - a2 * s2w;
		const float d = dr * dr + di * di;
		re = (nr * dr + ni * di) / d;
		im = (ni * dr - nr * di) / d;
	}
};

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 1u) : s(seed) {}
	inline float next() {  // [-1, 1)
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return float(int32_t(s)) * (1.f / 2147483648.f);
	}
};

class Voice {
public:
	static constexpr int CONTROL_DIV = 16;

	explicit Voice(const VoiceCal& c = chCal()) {
		setCal(c);
	}

	void setCal(const VoiceCal& c) {
		vc = c;
		nPart = std::min(c.nPartials, MAX_PARTIALS);
		float sumSq = 0.f;
		for (int i = 0; i < nPart; i++) {
			sumSq += c.partials[i].amp * c.partials[i].amp;
			// fixed "random" start phase per partial (golden ratio sequence)
			const float ph = 2.f * PI * std::fmod(0.618034f * float(i + 1), 1.f);
			initRe[i] = std::cos(ph);
			initIm[i] = std::sin(ph);
		}
		partNorm = sumSq > 0.f ? 1.f / std::sqrt(0.5f * sumSq) : 0.f;  // partial sum -> unit RMS
		setSampleRate(sampleRate);
		reset();
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		invSr = 1.f / sr;
		chokeStep = 1.f / (0.002f * sr);
		clickCoef = std::exp(-invSr / std::max(vc.clickTau, 1e-4f));
		holdSamples = uint32_t(vc.hold * sr);
		computeNoiseNorm();
		dirty = true;
		update(p);
	}

	void reset() {
		active = false;
		choking = false;
		chokeGain = 1.f;
		srcEnv = vcaEnv = clickEnv = 0.f;
		fNoiseHp.clear();
		fNoiseLp.clear();
		fClick.clear();
		fToneLp.clear();
		fToneHp.clear();
		held = 0.f;
		clockPhase = 1.f;
		ctrl = 0;
	}

	// Call at control rate (every CONTROL_DIV samples). Cheap when nothing moved.
	void update(const Params& np) {
		const float tune = clampf(np.tune, 0.125f, 8.f);
		if (dirty || tune != p.tune) {
			for (int i = 0; i < nPart; i++) {
				const float f = vc.partials[i].freq * tune;
				if (f < 0.45f * sampleRate) {
					const float w = 2.f * PI * f * invSr;
					rotC[i] = std::cos(w);
					rotS[i] = std::sin(w);
					audible[i] = 1.f;
				}
				else {
					rotC[i] = 1.f;
					rotS[i] = 0.f;
					audible[i] = 0.f;
				}
			}
			fNoiseHp.design(F_HP, sampleRate, vc.noiseHp * tune, vc.noiseHpQ);
			fNoiseLp.design(F_LP, sampleRate, vc.noiseLp * tune, vc.noiseLpQ);
			fClick.design(F_BP, sampleRate, vc.clickFreq * tune, vc.clickQ);
		}
		const float decay = np.decay > 0.f ? np.decay : vc.decay;
		if (dirty || decay != p.decay) {
			// total slope after the hold, split between the source and the VCA
			const float tail = std::max(decay - vc.hold, 0.005f);
			const float total = 60.f / (tail * 1000.f);  // dB/ms
			const float src = std::min(total, vc.natSlope);
			srcCoef = slopeCoef(src, sampleRate);
			vcaCoef = slopeCoef(total - src, sampleRate);
			for (int i = 0; i < nPart; i++)
				ampStep[i] = slopeCoef(-vc.partials[i].relDecay, sampleRate / CONTROL_DIV);
		}
		if (dirty || np.metal != p.metal) {
			const float m = clampf(np.metal, 0.f, 1.f);
			const float pm = m <= 0.5f ? 2.f * m : 1.f + 2.f * (m - 0.5f);
			const float nm = m <= 0.5f ? 1.f + 2.f * (0.5f - m) : 2.f * (1.f - m);
			const float pg = vc.partialGain * pm, ng = vc.noiseGain * nm;
			// keep the loudness of the calibrated balance
			const float ref = std::sqrt(vc.partialGain * vc.partialGain + vc.noiseGain * vc.noiseGain);
			const float now = std::sqrt(pg * pg + ng * ng);
			const float k = now > 0.f ? ref / now : 1.f;
			gPart = pg * k * partNorm;
			gNoise = ng * k;
		}
		if (dirty || np.grit != p.grit || tune != p.tune) {
			const float g = clampf(np.grit, 0.f, 1.f);
			if (g <= 0.f) {
				qStep = 0.f;
				clockInc = 1.f;
			}
			else {
				const float bits = g <= 0.5f ? 16.f - 20.f * g : 6.f - 6.f * (g - 0.5f);
				qStep = 2.f / std::pow(2.f, bits);
				if (g <= 0.5f)
					clockInc = 1.f;
				else {
					const float lo = std::min(8000.f * tune, sampleRate);
					clockInc = std::pow(lo / sampleRate, 2.f * (g - 0.5f));
				}
			}
		}
		if (dirty || np.tone != p.tone || velLp != designedVelLp) {
			const float t = clampf(np.tone, -1.f, 1.f);
			const float lp = (t < 0.f ? 20000.f * std::pow(1500.f / 20000.f, -t) : 20000.f) * velLp;
			if (lp < 0.45f * sampleRate)
				fToneLp.design(F_LP, sampleRate, lp, 0.707f);
			else
				fToneLp.bypass();
			if (t > 0.f)
				fToneHp.design(F_HP, sampleRate, 20.f * std::pow(300.f, t), 0.707f);
			else
				fToneHp.bypass();
			designedVelLp = velLp;
		}
		p = np;
		p.tune = tune;
		p.decay = decay;
		dirty = false;
	}

	// Starts a hit. velocity 0..1 (1 = normal 909 hit), accent from the gate.
	void trigger(float velocity, bool accent) {
		const float v = clampf(velocity, 0.f, 1.f);
		hitGain = v * std::sqrt(v) * (accent ? 1.f + clampf(p.accent, 0.f, 1.f) : 1.f);
		velLp = 0.35f + 0.65f * v;
		if (velLp != designedVelLp)
			update(p);

		for (int i = 0; i < nPart; i++) {
			re[i] = initRe[i];
			im[i] = initIm[i];
			amp[i] = vc.partials[i].amp;
		}
		rngNoise.s = 0x9E3779B9u;
		rngClick.s = 0x7F4A7C15u;
		fNoiseHp.clear();
		fNoiseLp.clear();
		fClick.clear();
		srcEnv = 1.f;
		vcaEnv = 1.f;
		clickEnv = vc.clickGain;
		holdLeft = holdSamples;
		held = 0.f;
		clockPhase = 1.f;  // sample on the first output
		ctrl = 0;
		choking = false;
		chokeGain = 1.f;
		active = true;
	}

	// Fades the sound out in ~2 ms.
	void choke() {
		if (active)
			choking = true;
	}

	bool isActive() const {
		return active;
	}
	// Envelope for the panel LED, 0..1.
	float envelope() const {
		return active ? clampf(srcEnv * vcaEnv * chokeGain, 0.f, 1.f) : 0.f;
	}

	// Returns the audio sample, nominal +-1.
	float process() {
		if (!active)
			return 0.f;

		// ---- control rate: partial decays + oscillator renormalisation ----
		if (--ctrl <= 0) {
			ctrl = CONTROL_DIV;
			for (int i = 0; i < nPart; i++) {
				amp[i] = std::min(amp[i] * ampStep[i], 2.f * vc.partials[i].amp);
				const float g = 1.5f - 0.5f * (re[i] * re[i] + im[i] * im[i]);
				re[i] *= g;
				im[i] *= g;
			}
		}

		// ---- source ----
		float part = 0.f;
		for (int i = 0; i < nPart; i++) {
			const float r = re[i] * rotC[i] - im[i] * rotS[i];
			const float s = re[i] * rotS[i] + im[i] * rotC[i];
			re[i] = r;
			im[i] = s;
			part += amp[i] * audible[i] * s;
		}
		const float w = rngNoise.next();
		const float noise = fNoiseLp.process(fNoiseHp.process(w) + vc.noiseFloor * w) * noiseNorm;
		const float click = fClick.process(rngClick.next()) * 1.7320508f * clickEnv;
		float src = (gPart * part + gNoise * noise + click) * srcEnv * vc.srcScale;

		// ---- GRIT: sample & hold clock, then N-bit quantiser (full scale +-1) ----
		clockPhase += clockInc;
		if (clockPhase >= 1.f) {
			clockPhase -= 1.f;
			if (qStep > 0.f) {
				src = clampf(src, -1.f, 1.f);
				src = qStep * std::floor(src / qStep + 0.5f);
			}
			held = src;
		}
		float x = held;

		// ---- envelopes ----
		if (holdLeft > 0)
			holdLeft--;
		else {
			vcaEnv *= vcaCoef;
			if (srcEnv > cal::SRC_FLOOR)
				srcEnv *= srcCoef;
			else
				vcaEnv *= srcCoef;  // source on its floor: the VCA keeps the total slope
		}
		clickEnv *= clickCoef;

		if (choking) {
			chokeGain -= chokeStep;
			if (chokeGain <= 0.f) {
				finish();
				return 0.f;
			}
		}
		if (srcEnv * vcaEnv < 3e-5f && clickEnv < 3e-5f) {  // -90 dB
			finish();
			return 0.f;
		}

		// ---- VCA, tone, gains ----
		x *= vcaEnv;
		x = fToneHp.process(fToneLp.process(x));
		return x * vc.outGain * hitGain * chokeGain * p.level;
	}

private:
	// Gain that brings the noise path (white noise -> HP + floor -> LP, at TUNE = 0) to unit RMS.
	// Numerical integration of |H|^2, at setup only.
	void computeNoiseNorm() {
		Biquad hp, lp;
		hp.design(F_HP, sampleRate, vc.noiseHp, vc.noiseHpQ);
		lp.design(F_LP, sampleRate, vc.noiseLp, vc.noiseLpQ);
		const int n = 256;
		float acc = 0.f;
		for (int k = 0; k < n; k++) {
			const float w = PI * (k + 0.5f) / n;
			float hr, hi, lr, li;
			hp.response(w, hr, hi);
			lp.response(w, lr, li);
			hr += vc.noiseFloor;
			const float r = hr * lr - hi * li, i = hr * li + hi * lr;
			acc += r * r + i * i;
		}
		const float rms = std::sqrt(acc / n) * 0.57735027f;  // white noise in [-1, 1): RMS 1/sqrt(3)
		noiseNorm = rms > 1e-6f ? 1.f / rms : 1.f;
	}

	void finish() {
		active = false;
		choking = false;
		chokeGain = 1.f;
		srcEnv = vcaEnv = clickEnv = 0.f;
		held = 0.f;
	}

	VoiceCal vc;
	Params p;
	bool dirty = true;
	float sampleRate = 48000.f, invSr = 1.f / 48000.f;

	int nPart = 0;
	float partNorm = 1.f;
	float initRe[MAX_PARTIALS] = {}, initIm[MAX_PARTIALS] = {};
	float re[MAX_PARTIALS] = {}, im[MAX_PARTIALS] = {};
	float rotC[MAX_PARTIALS] = {}, rotS[MAX_PARTIALS] = {};
	float amp[MAX_PARTIALS] = {}, ampStep[MAX_PARTIALS] = {}, audible[MAX_PARTIALS] = {};

	Biquad fNoiseHp, fNoiseLp, fClick, fToneLp, fToneHp;
	float noiseNorm = 1.f;
	float gPart = 1.f, gNoise = 1.f;
	float qStep = 0.f, clockInc = 1.f, clockPhase = 1.f, held = 0.f;

	bool active = false;
	float srcEnv = 0.f, vcaEnv = 0.f, clickEnv = 0.f;
	float srcCoef = 1.f, vcaCoef = 1.f, clickCoef = 0.f;
	uint32_t holdSamples = 0, holdLeft = 0;
	int ctrl = 0;
	float hitGain = 1.f, velLp = 1.f, designedVelLp = 1.f;

	bool choking = false;
	float chokeGain = 1.f, chokeStep = 0.f;

	Rng rngNoise, rngClick;
};

// The pair, with the 909 rule: a closed hit chokes the open hat.
struct Kit {
	Voice ch{chCal()};
	Voice oh{ohCal()};
	bool chokeEnabled = true;

	void setSampleRate(float sr) {
		ch.setSampleRate(sr);
		oh.setSampleRate(sr);
	}
	void triggerClosed(float vel, bool accent) {
		if (chokeEnabled)
			oh.choke();
		ch.trigger(vel, accent);
	}
	void triggerOpen(float vel, bool accent) {
		oh.trigger(vel, accent);
	}
};

}  // namespace hihat
