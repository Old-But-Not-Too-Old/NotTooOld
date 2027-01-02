// Neverb - laws of the knobs, divisions of PRE-DELAY, starting scenes, and the tail drawn on the
// screen. Pure C++11, no Rack dependency. Tested by tests/Neverb_test.cpp (group screen).
// License: GPL-3.0-or-later (see LICENSE). Spec: docs/Specs/Neverb_Specs.md
#pragma once
#include "NeverbDsp.hpp"

namespace neverb {

// ---------------------------------------------------------------- Knobs, all 0..1 but WIDTH (0..2)
// In the order of Neverb::ParamId
enum Value { LOW_CUT, HIGH_CUT, PRE_DELAY, SIZE, DECAY, DIFFUSION, DAMP, BASS, MOD, LATE, WIDTH, MIX, SCENE_VALUES };

static const float LOW_RATIO = LOWCUT_MAX / LOWCUT_MIN, HIGH_RATIO = HIGHCUT_MAX / HIGHCUT_MIN, DECAY_RATIO = DECAY_MAX / DECAY_MIN;

inline float expOf(float knob, float lo, float ratio) { return lo * std::pow(ratio, knob); }
inline float knobOf(float v, float lo, float ratio) { return std::log(v / lo) / std::log(ratio); }
inline float preSeconds(float knob) { return PREDELAY_MAX * std::pow(clampf(knob, 0.f, 1.f), 2.5f); }
inline float preKnob(float seconds) { return std::pow(clampf(seconds / PREDELAY_MAX, 0.f, 1.f), 0.4f); }

// Exponential law, computed again only when the knob or its CV moves
struct ExpLaw {
	float lo, ratio, knob = -1.f, value = 0.f;
	ExpLaw(float lo, float ratio) : lo(lo), ratio(ratio) {}
	float operator()(float k) {
		if (k != knob) {
			knob = k;
			value = expOf(k, lo, ratio);
		}
		return value;
	}
};

static const int NUM_PRE = 9;
inline const char* preName(int i) {
	static const char* const n[NUM_PRE] = {"0", "1/64", "1/32T", "1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8"};
	return n[i < 0 ? 0 : i >= NUM_PRE ? NUM_PRE - 1 : i];
}
inline int preIndex(float knob) { return (int) (clampf(knob, 0.f, 1.f) * (NUM_PRE - 1) + 0.5f); }
inline float preDivSeconds(int i, float bpm) { // halved until it fits, so that it stays in rhythm
	static const float beats[NUM_PRE] = {0.f, 1.f / 16, 1.f / 12, 1.f / 8, 1.f / 6, 1.f / 4, 1.f / 3, 3.f / 8, 1.f / 2};
	float s = beats[i < 0 ? 0 : i >= NUM_PRE ? NUM_PRE - 1 : i] * 60.f / bpm;
	while (s > PREDELAY_MAX)
		s *= 0.5f;
	return s;
}

// ---------------------------------------------------------------- Scenes of a new module
inline const char* sceneName(int s) {
	static const char* const n[8] = {"Hall", "Small Room", "Drum Room", "Chamber", "Plate", "Cathedral", "Dark Drone", "Air"};
	return n[s & 7];
}
inline float factoryScene(int s, int value) { // as a knob; MIX is common to the scenes
	// Hz, Hz, s, size, s, diffusion, damp, bass, mod, late
	static const float t[8][10] = {{90, 11000, .025f, .65f, 3.f, .75f, .45f, 1.1f, .30f, .75f},
	                               {150, 12000, .002f, .10f, .5f, .80f, .35f, .9f, .10f, .45f},
	                               {200, 14000, .005f, .25f, .9f, .90f, .30f, .7f, .10f, .50f},
	                               {120, 10000, .012f, .40f, 1.6f, .85f, .45f, 1.f, .20f, .65f},
	                               {180, 18000, 0.f, .35f, 2.2f, 1.f, .15f, .8f, .25f, .95f},
	                               {80, 9000, .045f, 1.f, 7.f, .75f, .50f, 1.2f, .35f, .85f},
	                               {40, 3000, .030f, .90f, 14.f, .90f, .70f, 1.3f, .55f, 1.f},
	                               {2000, 18000, .020f, .70f, 4.f, .90f, .10f, .5f, .50f, .90f}};
	if (value >= WIDTH)
		return value == WIDTH ? 1.f : 0.3f;
	const float x = t[s & 7][value];
	switch (value) {
		case LOW_CUT: return clampf(knobOf(x, LOWCUT_MIN, LOW_RATIO), 0.f, 1.f);
		case HIGH_CUT: return clampf(knobOf(x, HIGHCUT_MIN, HIGH_RATIO), 0.f, 1.f);
		case PRE_DELAY: return preKnob(x);
		case DECAY: return knobOf(x, DECAY_MIN, DECAY_RATIO);
		case BASS: return knobOf(x, 0.5f, 4.f);
		default: return x;
	}
}

// ---------------------------------------------------------------- Tail of one attack, per band
// From the same formulas as the engine: what the screen draws is what is heard.
struct TailMap {
	static const int BANDS = 16;
	static constexpr float RANGE = 48.f; // dB, height of a band
	float rate[BANDS], in[BANDS];        // dB per second, dB (input filters)
	float scale = 1.f, start = 0.f, window = 1.f, late = 0.f, early = 0.f; // size, s, s, dB, gain

	static float hz(int i) { return 30.f * std::pow(16000.f / 30.f, (float) i / (BANDS - 1)); }
	static float earlySeconds(int i) { // left side; the right one is close
		static const float ms[8] = {5.3f, 13.9f, 21.1f, 32.3f, 41.9f, 55.1f, 69.7f, 86.3f};
		return 0.001f * ms[i & 7];
	}
	static float earlyLevel(int i) {
		static const float g[8] = {0.60f, 0.47f, 0.41f, 0.33f, 0.28f, 0.23f, 0.18f, 0.14f};
		return g[i & 7];
	}
	static float db(float gain) { return 20.f * std::log10(gain + 1e-4f); }

	void compute(const Params& p) {
		const float rt = clampf(p.decay, DECAY_MIN, DECAY_MAX);
		Params q = p;
		q.decay = rt;
		const float rtHi = Engine::decayHigh(q), fHi = Engine::crossHigh(q), rtLo = rt * clampf(p.bass, 0.5f, 2.f);
		scale = Engine::sizeScale(p.size, rt);
		start = p.preDelay + 0.006f * scale;
		late = 0.6f * db(std::sin(0.5f * PI * p.late));
		early = std::cos(0.5f * PI * p.late);
		float longest = 0.f;
		for (int i = 0; i < BANDS; i++) {
			const float f = hz(i);
			rate[i] = 60.f / rt + lossRate(f / fHi, 1.f / rtHi - 1.f / rt, true) + lossRate(f / 250.f, 1.f / rtLo - 1.f / rt, false);
			const float a = p.lowCut / f, b = f / p.highCut;
			in[i] = -10.f * std::log10(1.f + a * a * a * a);
			if (p.highCut < 17500.f)
				in[i] -= 10.f * std::log10(1.f + b * b * b * b);
			longest = std::max(longest, (RANGE + in[i]) / rate[i]);
		}
		window = 0.5f;
		while (window < (p.preDelay + longest) * 0.85f && window < 32.f)
			window *= 2.f;
	}
	// dB per second added by one of the shelves of the engine (Loss), over the delays of an average
	// segment. r: frequency against the corner; extra: 1/s, decay rate wanted beyond it
	float lossRate(float r, float extra, bool high) const {
		static const float len[3] = {0.0651f, 0.0280f, 0.0700f}; // seconds at SIZE = 100 %: nested, single, delay
		float db = 0.f, total = 0.f;
		for (int i = 0; i < 3; i++) {
			const float t = len[i] * scale, g = std::exp(-6.9077553f * t * extra), g2 = g * g, r2 = r * r;
			db -= 10.f * std::log10((high ? 1.f + g2 * r2 : g2 + r2) / (1.f + r2));
			total += t;
		}
		return db / total;
	}
	// Half height of a band, 0..1; hold: 0 = decays, 1 = frozen
	float level(int band, float seconds, float hold) const {
		return clampf(1.f + (in[band] + late - rate[band] * (seconds - start) * (1.f - hold)) / RANGE, 0.f, 1.f);
	}
};

} // namespace neverb
