// Twin Echo - DSP core: stereo tape echo, two lines, three heads, one loop.
// Pure C++11, no Rack dependency, no allocation in process().
// License: GPL-3.0-or-later (see LICENSE). Spec: docs/Specs/TwinEcho_Specs.md
//
//  in -> CROSS routing -> (+) -> DRIVE -> tape L / R -> heads -> LOW CUT -> HIGH CUT -+-> OFFSET -> WIDTH -> MIX
//                          ^------------- FEEDBACK <- CROSS matrix <------------------+
//
// Levels are normalized: 1.0 = 5 V. The saturation has unity small-signal gain and the
// filters never exceed 0 dB, so the loop self-oscillates at FEEDBACK = 100 % whatever
// DRIVE and the heads. The make-up gain of DRIVE is outside the loop.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "TwinEchoTime.hpp"

namespace twinecho {

static const float PI = 3.14159265f;
static const float LOWCUT_MIN = 20.f, LOWCUT_MAX = 1000.f;
static const float HIGHCUT_MIN = 500.f, HIGHCUT_MAX = 18000.f;
static const float OFFSET_MAX = 0.03f;

struct Params {
	float timeL = 0.375f, timeR = 0.375f; // seconds, already resolved (divisions, LINK)
	bool head[3] = {true, false, false};
	float offset = 0.f;    // seconds: < 0 delays L, > 0 delays R
	float cross = 0.f;     // 0..1
	float width = 1.f;     // 0..2
	float feedback = 0.4f; // 0..1.1
	float drive = 0.2f;    // 0..1
	float lowCut = 80.f;   // Hz
	float highCut = 6000.f; // Hz, HIGHCUT_MAX = filter out of the circuit
	float flutter = 0.1f;  // 0..1
	float mix = 0.35f;     // 0..1
	bool clean = false;    // time changes: crossfade instead of a pitch glide
	float glide = 0.5f;    // seconds, tape glide (chosen by ear)
};

inline float sat(float v) {
	return v / std::sqrt(1.f + v * v);
}

// 12 dB/oct Butterworth state-variable filter (TPT)
struct Svf {
	float s1 = 0.f, s2 = 0.f;
	struct Coef {
		float g = 0.f, a = 1.f;
		void set(float hz, float fs) {
			g = std::tan(PI * std::min(hz, 0.45f * fs) / fs);
			a = 1.f / (1.f + g * (g + 1.41421356f));
		}
	};
	void reset() { s1 = s2 = 0.f; }
	inline void tick(float x, const Coef& c, float& lp, float& hp) {
		hp = (x - (1.41421356f + c.g) * s1 - s2) * c.a;
		float v1 = c.g * hp, bp = v1 + s1;
		s1 = bp + v1;
		float v2 = c.g * bp;
		lp = v2 + s2;
		s2 = lp + v2;
	}
};

struct Tape {
	std::vector<float> buf;
	int size = 0, w = 0, filled = 0; // filled: samples written since the last clear()
	void init(int n) {
		buf.assign((size_t) n, 0.f);
		size = n;
		w = filled = 0;
	}
	void clear() { filled = 0; } // instant: what is older reads as silence
	inline float at(int d) const { // d samples ago, before the next write
		if (d > filled)
			return 0.f;
		int i = w - d;
		return buf[(size_t) (i < 0 ? i + size : i)];
	}
	inline float read(float d) const {
		int i = (int) d;
		float f = d - (float) i;
		if (f == 0.f)
			return at(i);
		float ym1 = at(i - 1), y0 = at(i), y1 = at(i + 1), y2 = at(i + 2);
		float c1 = 0.5f * (y1 - ym1), c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
		float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
		return ((c3 * f + c2) * f + c1) * f + y0;
	}
	inline void write(float x) {
		buf[(size_t) w] = x;
		if (filled < size)
			filled++;
		if (++w >= size)
			w = 0;
	}
};

struct Engine {
	Params p; // may be changed at any time between two process() calls

	bool ready() const { return tape[0].size > 0; }
	void setSampleRate(float sr) { // allocates
		fs = sr;
		int n = (int) (3.f * MAX_TIME * fs + 0.02f * fs) + 16;
		for (int c = 0; c < 2; c++) {
			tape[c].init(n);
			off[c].init((int) (OFFSET_MAX * fs) + 16);
		}
		kFast = 1.f - std::exp(-1.f / (0.005f * fs));
		kCtl = 1.f - std::exp(-(float) CTL / (0.01f * fs));
		fadeStep = 1.f / (0.03f * fs);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			tape[c].clear();
			off[c].clear();
			lowCut[c].reset();
			highCut[c].reset();
			d1[c] = d2[c] = dNew[c] = target(c);
			offD[c] = offTarget(c);
		}
		fade = 0.f;
		ctl = 0;
		snap = true;
	}

	// Sound now under the heads, per line (for the display)
	float wet[2] = {0.f, 0.f};

	void process(float inL, float inR, float& outL, float& outR) {
		if (ctl == 0)
			control();
		if (++ctl >= CTL)
			ctl = 0;
		smooth(fb, fbT);
		smooth(cross, p.cross);
		smooth(width, p.width);
		smooth(dry, dryT);
		smooth(wetG, wetT);
		smooth(post, postT);
		for (int h = 0; h < 3; h++)
			smooth(hg[h], hgT[h]);
		moveTape();

		float y[2];
		for (int c = 0; c < 2; c++) {
			float x = heads(c, d2[c]);
			if (fade > 0.f)
				x += (heads(c, dNew[c]) - x) * fade;
			float lp, hp, l2, h2;
			lowCut[c].tick(x, lc, lp, hp);
			highCut[c].tick(hp, hc, l2, h2);
			y[c] = l2 + (hp - l2) * open;
			wet[c] = y[c];
		}
		if (fade > 0.f) {
			fade += fadeStep;
			if (fade >= 1.f) {
				for (int c = 0; c < 2; c++)
					d1[c] = d2[c] = dNew[c];
				fade = 0.f;
			}
		}

		float c = cross;
		float sendL = inL + 0.5f * c * (inR - inL), sendR = (1.f - c) * inR;
		tape[0].write(saturate(sendL + fb * (y[0] + c * (y[1] - y[0]))));
		tape[1].write(saturate(sendR + fb * (y[1] + c * (y[0] - y[1]))));

		float o[2];
		for (int k = 0; k < 2; k++) {
			offD[k] += kFast * 0.2f * (offTarget(k) - offD[k]);
			if (std::fabs(offTarget(k) - offD[k]) < 1e-3f)
				offD[k] = offTarget(k);
			off[k].write(y[k]);
			o[k] = off[k].read(offD[k]) * post;
		}
		float m = 0.5f * (o[0] + o[1]), s = 0.5f * (o[0] - o[1]) * width;
		outL = dry * inL + wetG * (m + s);
		outR = dry * inR + wetG * (m - s);
	}

private:
	static const int CTL = 16;
	float fs = 48000.f;
	Tape tape[2], off[2];
	Svf lowCut[2], highCut[2];
	Svf::Coef lc, hc;
	float d1[2], d2[2], dNew[2], offD[2];
	float fade = 0.f, fadeStep = 0.f, kFast = 0.f, kCtl = 0.f, kGlide = 0.f;
	float fb = 0.f, fbT = 0.f, cross = 0.f, width = 1.f, dry = 1.f, dryT = 1.f, wetG = 0.f, wetT = 0.f;
	float post = 1.f, postT = 1.f, open = 0.f, norm = 1.f;
	float hg[3] = {1.f, 0.f, 0.f}, hgT[3] = {1.f, 0.f, 0.f};
	float lcHz = 80.f, hcHz = 6000.f, drv = 0.f, dk = 0.f, gPos = 1.f, gNeg = 1.f, rPos = 1.f, rNeg = 1.f, makeup = 1.f;
	float ph[2] = {0.f, 0.f}, mod[2] = {0.f, 0.f}, modStep[2] = {0.f, 0.f}, flut = 0.f;
	int ctl = 0;
	bool snap = true;

	inline void smooth(float& v, float t) { v += kFast * (t - v); }
	// Whole samples: with FLUTTER at 0 the repeats are exact copies (no interpolation loss)
	float target(int c) const {
		float s = std::min(std::max(c ? p.timeR : p.timeL, 0.005f), MAX_TIME);
		return std::floor(s * fs + 0.5f);
	}
	// 2 samples at least, for the interpolation; the same on both sides when centred
	float offTarget(int c) const {
		float s = std::min(std::max(c ? p.offset : -p.offset, 0.f), OFFSET_MAX);
		return std::floor(s * fs + 0.5f) + 2.f;
	}
	inline float heads(int c, float d) const {
		float x = 0.f;
		for (int h = 0; h < 3; h++)
			if (hg[h] > 1e-4f)
				x += hg[h] * tape[c].read(std::max(2.f, d * (float) (h + 1) + mod[c]));
		return x;
	}
	inline float limit(float x) const { // linear up to 7.5 V, never above 12.5 V
		float a = std::fabs(x);
		if (a <= 1.5f)
			return x;
		a = 1.5f + sat(a - 1.5f);
		return x < 0.f ? -a : a;
	}
	// Asymmetric (even harmonics) but with a slope of 1 at 0 and less elsewhere: below
	// 100 % of FEEDBACK the loop always decays. A biased sigmoid does not guarantee it.
	inline float saturate(float x) const {
		if (dk > 0.f)
			x += dk * (x < 0.f ? sat(gNeg * x) * rNeg - x : sat(gPos * x) * rPos - x);
		return limit(x);
	}
	void moveTape() {
		for (int c = 0; c < 2; c++) {
			mod[c] += modStep[c];
			if (fade > 0.f)
				continue;
			float t = target(c);
			if (p.clean) {
				if (d2[c] != t) {
					dNew[0] = target(0);
					dNew[1] = target(1);
					fade = fadeStep;
					return;
				}
			}
			else if (d2[c] != t || d1[c] != t) {
				d1[c] += kGlide * (t - d1[c]);
				d2[c] += kGlide * (d1[c] - d2[c]);
				if (std::fabs(t - d1[c]) < 0.01f && std::fabs(t - d2[c]) < 0.01f)
					d1[c] = d2[c] = t;
			}
		}
	}
	void control() {
		float k = snap ? 1.f : kCtl;
		int n = 0;
		for (int h = 0; h < 3; h++)
			n += p.head[h] ? 1 : 0;
		n = std::max(n, 1);
		for (int h = 0; h < 3; h++)
			hgT[h] = p.head[h] ? 1.f / (float) n : 0.f; // loop gain <= 1 for any combination
		fbT = p.feedback;
		kGlide = 1.f - std::exp(-4.f / (std::max(p.glide, 0.01f) * fs));

		if (snap || std::fabs(p.drive - drv) > 1e-5f) {
			drv += k * (p.drive - drv);
			dk = drv < 0.001f ? 0.f : std::min(1.f, drv * 8.f);
			float g = std::exp(1.7f * drv); // x1 .. x5.5
			gPos = g * (1.f + 0.35f * drv);
			gNeg = g * (1.f - 0.35f * drv);
			rPos = 1.f / gPos;
			rNeg = 1.f / gNeg;
			// Make-up: RMS level of a 3.5 V sine kept through the saturation
			static const float pt[4] = {0.13656f, 0.38890f, 0.58203f, 0.68655f}; // 0.7 sin
			float sum = 0.f, sq = 0.f;
			for (int i = 0; i < 4; i++) {
				float a = saturate(pt[i]), b = saturate(-pt[i]);
				sum += a + b;
				sq += a * a + b * b;
			}
			sum *= 0.125f;
			makeup = 0.7f * 0.70710678f / std::sqrt(0.125f * sq - sum * sum);
		}
		postT = std::sqrt((float) n) * makeup;

		lcHz += k * (p.lowCut - lcHz);
		hcHz += k * (p.highCut - hcHz);
		lc.set(std::max(lcHz, LOWCUT_MIN), fs);
		hc.set(std::max(hcHz, 100.f), fs);
		open = std::min(std::max((hcHz - 16000.f) / 1900.f, 0.f), 1.f);

		dryT = std::cos(0.5f * PI * p.mix);
		wetT = std::sin(0.5f * PI * p.mix);
		if (p.mix >= 1.f)
			dryT = 0.f;

		// Wow (0.7 Hz) and flutter (6.3 Hz): constant pitch deviation, 2.4 % and 1 % at most
		// (41 and 17 cents). Curve of power 1.5: fine settings at the start of the knob
		flut += k * (p.flutter - flut);
		if (flut < 1e-4f)
			flut = 0.f;
		const float depth = flut * std::sqrt(flut);
		ph[0] += 0.7f * CTL / fs;
		ph[1] += 6.3f * CTL / fs;
		for (int i = 0; i < 2; i++)
			ph[i] -= std::floor(ph[i]);
		for (int c = 0; c < 2; c++) {
			float a = 2.f * PI;
			float m = depth * fs / a
			          * (0.024f / 0.7f * std::sin(a * ph[0] + 0.6f * c) + 0.01f / 6.3f * std::sin(a * ph[1] + 1.1f * c));
			if (flut == 0.f)
				mod[c] = modStep[c] = 0.f;
			else
				modStep[c] = (m - mod[c]) / (float) CTL;
		}
		if (snap) {
			snap = false;
			fb = fbT;
			cross = p.cross;
			width = p.width;
			dry = dryT;
			wetG = wetT;
			post = postT;
			for (int h = 0; h < 3; h++)
				hg[h] = hgT[h];
		}
	}
};

} // namespace twinecho
