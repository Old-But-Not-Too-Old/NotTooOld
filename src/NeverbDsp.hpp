// Neverb - DSP core: stereo reverb, ring of nested all-passes.
// Pure C++11, no Rack dependency, no allocation in process().
// License: GPL-3.0-or-later (see LICENSE). Spec: docs/Specs/Neverb_Specs.md
//
//  in -> LOW CUT -> HIGH CUT -> PRE-DELAY -> diffusers -+-> early taps --------------+-> WIDTH -> MIX
//                                                       +-> ring of 4 segments: taps -+
//  segment: nested all-pass -> all-pass -> modulated delay ; rotations between the segments
//
// Everything in the ring is lossless (rotations), then every delay, also inside the all-passes,
// loses what its own length asks for: all the resonances die at the same rate, none rings on.
//
// Levels are normalized: 1.0 = 5 V. The gain of every delay is below 1 (exactly 1 when frozen).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace neverb {

static const float PI = 3.14159265f;
static const float LOWCUT_MIN = 20.f, LOWCUT_MAX = 2000.f;
static const float HIGHCUT_MIN = 300.f, HIGHCUT_MAX = 18000.f;
static const float PREDELAY_MAX = 0.5f;
static const float DECAY_MIN = 0.2f, DECAY_MAX = 20.f;

struct Params {
	float lowCut = 120.f;    // Hz
	float highCut = 12000.f; // Hz, HIGHCUT_MAX = filter out of the circuit
	float preDelay = 0.015f; // seconds, already resolved (divisions)
	float size = 0.5f;       // 0..1
	float decay = 2.f;       // seconds to -60 dB, mid frequencies
	float diffusion = 0.75f; // 0..1
	float damp = 0.4f;       // 0..1
	float bass = 1.f;        // 0.5..2, decay of the lows against DECAY
	float mod = 0.25f;       // 0..1
	float late = 0.65f;      // 0 = early reflections only, 1 = tail only
	float width = 1.f;       // 0..2
	float mix = 0.3f;        // 0..1
	bool freeze = false;
};

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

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

struct Line {
	std::vector<float> buf;
	uint32_t mask = 0, w = 0;
	void init(int longest) {
		uint32_t n = 16;
		while (n < (uint32_t) longest + 8)
			n *= 2;
		buf.assign(n, 0.f);
		mask = n - 1;
		w = 0;
	}
	void clear() { std::fill(buf.begin(), buf.end(), 0.f); }
	inline float at(int d) const { return buf[(w - (uint32_t) d) & mask]; } // before the write; d >= 1
	inline float read(float d) const { // Hermite, d >= 2
		int i = (int) d;
		float f = d - (float) i;
		if (f == 0.f)
			return at(i);
		float ym1 = at(i - 1), y0 = at(i), y1 = at(i + 1), y2 = at(i + 2);
		float c1 = 0.5f * (y1 - ym1), c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
		float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
		return ((c3 * f + c2) * f + c1) * f + y0;
	}
	inline void write(float x) { buf[w++ & mask] = x; }
};

// Delay length with its next value: both are read and crossfaded when SIZE or PRE-DELAY changes
struct Len {
	int now = 1, next = 1;
};

// Gain moved in a straight line over each control block: no staircase
struct Ramp {
	float v = 0.f, step = 0.f;
	inline void tick() { v += step; }
	void to(float target, float k, int n, bool snap) {
		if (snap || std::fabs(target - v) < 1e-4f) { // below, the steps would be lost in rounding
			v = target;
			step = 0.f;
		}
		else
			step = k * (target - v) / (float) n;
	}
};

// Loss of one delay: gain for the mids, two shelves for the highs and the lows
struct Loss {
	Ramp mid, hi, lo; // hi: against mid
	float h = 0.f, l = 0.f;
	bool moving() const { return mid.step != 0.f || hi.step != 0.f || lo.step != 0.f; }
	inline void ramp() {
		mid.tick();
		hi.tick();
		lo.tick();
	}
	inline float tick(float v, float kHi, float kLo) {
		h += kHi * (v - h);
		v = h + hi.v * (v - h);
		l += kLo * (v - l);
		return mid.v * v + (lo.v - mid.v) * l;
	}
};

// All-pass as a rotation: keeps the energy even while its angle moves
struct Turn {
	float s = 0.f, c = 1.f, ds = 0.f, dc = 0.f;
	inline void tick() {
		s += ds;
		c += dc;
	}
	void to(float angle, int n, bool snap) {
		const float ts = std::sin(angle), tc = std::cos(angle);
		if (snap) {
			s = ts;
			c = tc;
		}
		ds = (ts - s) / (float) n;
		dc = (tc - c) / (float) n;
	}
};

struct Engine {
	Params p; // may be changed at any time between two process() calls

	bool ready() const { return pre[0].mask > 0; }
	void setSampleRate(float sr) { // allocates
		fs = sr;
		const float ms = 0.001f * fs;
		for (int c = 0; c < 2; c++) {
			pre[c].init((int) (PREDELAY_MAX * fs) + 2);
			early[c].init((int) (EARLY_MS * ms) + 2);
			for (int i = 0; i < DIFF; i++)
				diff[c][i].init((int) (diffMs(c, i) * ms) + 2);
		}
		for (int s = 0; s < SEG; s++) {
			outer[s].init((int) ((segMs(s, 0) + MOD_MS) * ms) + 8);
			inner[s].init((int) (segMs(s, 1) * ms) + 2);
			single[s].init((int) (segMs(s, 2) * ms) + 2);
			delay[s].init((int) ((segMs(s, 3) + MOD_MS) * ms) + 8);
		}
		kFast = 1.f - std::exp(-1.f / (0.012f * fs));
		kCtl = 1.f - std::exp(-(float) CTL / (0.02f * fs));
		fadeStep = 1.f / (0.06f * fs);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			pre[c].clear();
			early[c].clear();
			lowCut[c].reset();
			highCut[c].reset();
			for (int i = 0; i < DIFF; i++)
				diff[c][i].clear();
		}
		for (int s = 0; s < SEG; s++) {
			outer[s].clear();
			inner[s].clear();
			single[s].clear();
			delay[s].clear();
			for (int k = 0; k < 3; k++)
				loss[s][k] = Loss();
			innerG[s] = Ramp();
			mod[s] = mod[s + SEG] = modStep[s] = modStep[s + SEG] = 0.f;
		}
		fade = 0.f;
		ctl = 0;
		snap = true;
	}

	// Level of the reverb before MIX, for the display
	float wet[2] = {0.f, 0.f};

	void process(float inL, float inR, float& outL, float& outR) {
		if (ctl == 0)
			control();
		if (++ctl >= CTL)
			ctl = 0;
		smooth(dry, dryT);
		smooth(wetG, wetT);
		smooth(width, p.width);
		smooth(earlyG, earlyT);
		smooth(lateG, lateT);
		smooth(send, sendT);

		gIn.tick();
		const float gi = gIn.v;

		// Input: filters, pre-delay, diffusers
		const float in[2] = {inL, inR};
		float x[2], e[2] = {0.f, 0.f};
		for (int c = 0; c < 2; c++) {
			float lp, hp, l2, h2;
			lowCut[c].tick(in[c], lc, lp, hp);
			highCut[c].tick(hp, hc, l2, h2);
			pre[c].write(l2 + (hp - l2) * open);
			float v = tap(pre[c], preLen);
			for (int i = 0; i < DIFF; i++)
				v = allpass(diff[c][i], diffLen[c][i], gi, v);
			x[c] = v;
			early[c].write(v);
		}
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < TAPS; i++) // one tap out of four comes from the other side
				e[c] += earlyGain(c, i) * tap(early[i % 4 == 3 ? 1 - c : c], earlyLen[c][i]);

		// Ring
		float d[SEG];
		for (int s = 0; s < SEG; s++)
			d[s] = moved(delay[s], segLen[s][3], s);
		float o[2] = {0.f, 0.f};
		for (int c = 0; c < 2; c++)
			for (int s = 0; s < SEG; s++)
				o[c] += (((s + c) & 2) ? -0.5f : 0.5f) * tap(delay[s], tapLen[c][s]);
		// Ring order, with two rotations across it: no single loop that could be heard turning
		const float in4[SEG] = {ROT_C * d[3] - ROT_S * d[1] + send * x[0], 0.70710678f * (d[0] + d[2]),
		                        ROT_C * d[1] + ROT_S * d[3] + send * x[1], 0.70710678f * (d[2] - d[0])};
		if (ramps)
			for (int s = 0; s < SEG; s++) {
				innerG[s].tick();
				for (int k = 0; k < 3; k++)
					loss[s][k].ramp();
			}
		for (int s = 0; s < SEG; s++) {
			for (int k = 0; k < 3; k++)
				turn[s][k].tick();
			const Turn &t0 = turn[s][0], &t1 = turn[s][1], &t2 = turn[s][2];
			// An all-pass whose delay holds another all-pass
			float v = loss[s][0].tick(moved(outer[s], segLen[s][0], s + SEG), kHi, kLo);
			float a = innerG[s].v * tap(inner[s], segLen[s][1]);
			inner[s].write(t1.c * v - t1.s * a);
			a = t1.s * v + t1.c * a;
			outer[s].write(t0.c * in4[s] - t0.s * a);
			v = t0.s * in4[s] + t0.c * a;
			a = loss[s][1].tick(tap(single[s], segLen[s][2]), kHi, kLo);
			single[s].write(t2.c * v - t2.s * a);
			v = t2.s * v + t2.c * a;
			delay[s].write(loss[s][2].tick(v, kHi, kLo) + 1e-18f);
		}
		if (fade > 0.f) {
			fade += fadeStep;
			if (fade >= 1.f) {
				forLens([](Len& l) { l.now = l.next; });
				fade = 0.f;
			}
		}

		float yL = earlyG * e[0] + lateG * o[0], yR = earlyG * e[1] + lateG * o[1];
		float m = 0.5f * (yL + yR), sd = 0.5f * (yL - yR) * width;
		wet[0] = m + sd;
		wet[1] = m - sd;
		outL = dry * inL + wetG * wet[0];
		outR = dry * inR + wetG * wet[1];
	}

	// Decay time per band (also for the display)
	static float decayHigh(const Params& q) { return q.decay * std::pow(0.1f, q.damp); }
	static float crossHigh(const Params& q) { return 9000.f * std::pow(0.2f, q.damp); }
	// A short DECAY also limits the space: in a cathedral of 0.2 s nothing would be left to hear
	static float sizeScale(float size, float decay) {
		return std::min(0.32f * std::pow(3.125f, clampf(size, 0.f, 1.f)), std::max(0.2f, 0.9f * decay));
	}

private:
	static const int CTL = 16, SEG = 4, DIFF = 4, TAPS = 8;
	static constexpr float EARLY_MS = 92.f, MOD_MS = 4.f, CROSS_LOW = 250.f, ROT_C = 0.8f, ROT_S = 0.6f;
	float fs = 48000.f;
	Line pre[2], early[2], diff[2][DIFF], outer[SEG], inner[SEG], single[SEG], delay[SEG];
	Len preLen, diffLen[2][DIFF], earlyLen[2][TAPS], segLen[SEG][4], tapLen[2][SEG];
	Svf lowCut[2], highCut[2];
	Svf::Coef lc, hc;
	float lcHz = 120.f, hcHz = 12000.f, open = 0.f;
	Ramp gIn, innerG[SEG];
	Loss loss[SEG][3]; // nested, single, delay
	Turn turn[SEG][3]; // nested outer, nested inner, single
	float angle = 0.5f, kHi = 0.5f, kLo = 0.03f;
	float mod[2 * SEG], modStep[2 * SEG], phase[2 * SEG] = {0.f, 0.25f, 0.5f, 0.75f, 0.6f, 0.1f, 0.85f, 0.35f};
	float modDepth = 0.f, turnPhase[3] = {0.f, 0.f, 0.f}, turnDepth = 0.f;
	float fade = 0.f, fadeStep = 0.f, kFast = 0.f, kCtl = 0.f;
	float dry = 1.f, dryT = 1.f, wetG = 0.f, wetT = 0.f, width = 1.f;
	float earlyG = 0.f, earlyT = 0.f, lateG = 1.f, lateT = 1.f, send = 1.f, sendT = 1.f;
	float sizeSet = -1.f /* scale of the lengths */, preSet = -1.f;
	int ctl = 0;
	float lossKey[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	int turnNow = 0; // all-pass whose angle is next updated
	bool snap = true, ramps = false;

	// Milliseconds at SIZE = 100 %
	static float segMs(int s, int k) { // nested outer, nested inner, single, delay
		static const float t[SEG][4] = {
		    {47.3f, 13.1f, 29.9f, 67.7f}, {53.9f, 17.3f, 23.3f, 79.1f}, {43.1f, 11.3f, 31.7f, 59.9f}, {58.7f, 15.7f, 26.9f, 73.3f}};
		return t[s][k];
	}
	static float diffMs(int c, int i) {
		static const float t[2][DIFF] = {{3.71f, 6.13f, 10.37f, 16.19f}, {4.09f, 5.71f, 11.13f, 15.37f}};
		return t[c][i];
	}
	static float earlyMs(int c, int i) {
		static const float t[2][TAPS] = {{5.3f, 13.9f, 21.1f, 32.3f, 41.9f, 55.1f, 69.7f, 86.3f},
		                                 {7.1f, 11.7f, 24.7f, 29.3f, 45.7f, 59.3f, 66.1f, 90.1f}};
		return t[c][i];
	}
	static float earlyGain(int c, int i) {
		static const float t[2][TAPS] = {{0.60f, 0.47f, -0.41f, 0.33f, -0.28f, 0.23f, 0.18f, -0.14f},
		                                 {0.58f, -0.49f, 0.39f, 0.35f, 0.27f, -0.22f, 0.19f, 0.13f}};
		return t[c][i];
	}
	static float tapPos(int c, int s) { // of the delay of the segment
		static const float t[2][SEG] = {{0.137f, 0.571f, 0.313f, 0.859f}, {0.443f, 0.193f, 0.787f, 0.269f}};
		return t[c][s];
	}

	inline void smooth(float& v, float t) { v += kFast * (t - v); }
	inline float tap(const Line& l, const Len& n) const {
		float a = l.at(n.now);
		return fade > 0.f ? a + (l.at(n.next) - a) * fade : a;
	}
	inline float moved(const Line& l, const Len& n, int i) { // modulated read
		mod[i] += modStep[i];
		float a = l.read((float) n.now + mod[i]);
		return fade > 0.f ? a + (l.read((float) n.next + mod[i]) - a) * fade : a;
	}
	inline float allpass(Line& l, const Len& n, float g, float x) const {
		float a = tap(l, n), u = x - g * a;
		l.write(u);
		return a + g * u;
	}
	template <typename F>
	void forLens(F f) {
		f(preLen);
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < DIFF; i++)
				f(diffLen[c][i]);
			for (int i = 0; i < TAPS; i++)
				f(earlyLen[c][i]);
			for (int s = 0; s < SEG; s++)
				f(tapLen[c][s]);
		}
		for (int s = 0; s < SEG; s++)
			for (int k = 0; k < 4; k++)
				f(segLen[s][k]);
	}
	int samples(float ms) const { return std::max(1, (int) (ms * 0.001f * fs + 0.5f)); }
	void setLengths() {
		const float z = sizeSet, zd = std::sqrt(z); // the diffusers shrink less
		preLen.next = samples(1000.f * preSet);
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < DIFF; i++)
				diffLen[c][i].next = samples(diffMs(c, i) * zd);
			for (int i = 0; i < TAPS; i++)
				earlyLen[c][i].next = samples(earlyMs(c, i) * z);
			for (int s = 0; s < SEG; s++)
				tapLen[c][s].next = samples(segMs(s, 3) * z * tapPos(c, s));
		}
		for (int s = 0; s < SEG; s++)
			for (int k = 0; k < 4; k++) // room for the modulation in front of the delay
				segLen[s][k].next = samples(segMs(s, k) * z) + (k == 3 || k == 0 ? (int) (0.5f * MOD_MS * 0.001f * fs) : 0);
	}
	void control() {
		const float k = snap ? 1.f : kCtl;
		const bool frozen = p.freeze;
		const float pd = clampf(p.preDelay, 0.f, PREDELAY_MAX);
		const float rt = clampf(p.decay, DECAY_MIN, DECAY_MAX);
		const float size = frozen && !snap ? sizeSet : sizeScale(p.size, rt);
		if (snap || (fade <= 0.f && (std::fabs(size - sizeSet) > 5e-4f || std::fabs(pd - preSet) > 1e-5f))) {
			sizeSet = size;
			preSet = pd;
			setLengths();
			if (snap)
				forLens([](Len& l) { l.now = l.next; });
			else
				fade = fadeStep;
		}

		if (snap || std::fabs(p.lowCut - lcHz) > 0.01f) {
			lcHz += k * (p.lowCut - lcHz);
			lc.set(std::max(lcHz, LOWCUT_MIN), fs);
		}
		if (snap || std::fabs(p.highCut - hcHz) > 0.1f) {
			hcHz += k * (p.highCut - hcHz);
			hc.set(std::max(hcHz, 100.f), fs);
		}
		open = clampf((hcHz - 16000.f) / 1900.f, 0.f, 1.f);

		gIn.to(0.62f * p.diffusion, k, CTL, snap);
		if (!frozen || snap)
			angle += k * (std::asin(0.2f + 0.45f * p.diffusion) - angle);
		const float key[6] = {rt, p.damp, p.bass, sizeSet, frozen ? 1.f : 0.f, fs};
		if (snap || ramps || std::memcmp(key, lossKey, sizeof key)) {
			std::memcpy(lossKey, key, sizeof key);
			Params q = p;
			q.decay = rt;
			const float rtHi = decayHigh(q), rtLo = rt * clampf(p.bass, 0.5f, 2.f);
			kLo = 1.f - std::exp(-2.f * PI * CROSS_LOW / fs);
			kHi += k * (1.f - std::exp(-2.f * PI * std::min(crossHigh(q), 0.4f * fs) / fs) - kHi);
			float g2 = 0.f;
			ramps = false;
			const float ln = -6.9077553f / fs; // ln(0.001)
			for (int s = 0; s < SEG; s++) {
				const int len[4] = {segLen[s][0].next, segLen[s][1].next, segLen[s][2].next, segLen[s][3].next};
				for (int j = 0; j < 3; j++) {
					// The highs and lows of the inner all-pass are counted with the outer one
					const float n = (float) len[j == 0 ? 0 : j + 1], nf = j == 0 ? n + (float) len[1] : n;
					const float gm = frozen ? 1.f : std::exp(ln * n / rt);
					loss[s][j].mid.to(gm, k, CTL, snap);
					loss[s][j].hi.to(frozen ? 1.f : std::exp(ln * nf * (1.f / rtHi - 1.f / rt)), k, CTL, snap);
					loss[s][j].lo.to(frozen ? 1.f : std::min(gm * std::exp(ln * nf * (1.f / rtLo - 1.f / rt)), 0.9999f), k, CTL, snap);
				}
				innerG[s].to(frozen ? 1.f : std::exp(ln * (float) len[1] / rt), k, CTL, snap);
				ramps = ramps || innerG[s].step != 0.f || loss[s][0].moving() || loss[s][1].moving() || loss[s][2].moving();
				g2 += 0.25f * std::exp(2.f * ln * (float) (len[0] + len[1] + len[2] + len[3]) / rt);
			}
			// Power of a held sound in the ring: g2 / (1 - g2). A part of it is taken back, at the
			// input, so that the tail already playing keeps its level
			sendT = frozen ? 0.f : 2.f * std::pow(g2 / (1.f - g2), -0.35f);
		}

		// The angles of the all-passes drift slowly. Without loss, so also under FREEZE, where it
		// keeps the sound from repeating
		turnDepth += (snap ? 1.f : 0.1f * kCtl) * ((frozen ? 0.45f : 0.3f * p.mod) - turnDepth);
		static const float turnRate[3] = {0.11f, 0.173f, 0.27f};
		for (int j = 0; j < 3; j++) {
			turnPhase[j] += turnRate[j] * CTL / fs;
			turnPhase[j] -= std::floor(turnPhase[j]);
		}
		for (int n = snap ? 3 * SEG : 1; n > 0; n--) { // one per block, each moving over 12 blocks
			const int s = turnNow / 3, j = turnNow % 3;
			turn[s][j].to((j == 1 ? 0.8f : 1.f) * angle + turnDepth * std::sin(2.f * PI * (turnPhase[j] + 0.27f * (float) s)), 3 * SEG * CTL, snap);
			turnNow = (turnNow + 1) % (3 * SEG);
		}

		lateT = std::sin(0.5f * PI * p.late);
		earlyT = std::cos(0.5f * PI * p.late);
		dryT = p.mix >= 1.f ? 0.f : std::cos(0.5f * PI * p.mix);
		wetT = std::sin(0.5f * PI * p.mix);

		// Modulation: a constant pitch deviation (up to 0.5 %), faster as it gets deeper
		const float rate = 0.25f + 0.85f * p.mod;
		const float dev = frozen ? 0.f : 0.005f * p.mod;
		const float depth = std::min(dev * fs / (2.f * PI * rate), 0.45f * MOD_MS * 0.001f * fs);
		modDepth += (snap ? 1.f : 0.15f * kCtl) * (depth - modDepth);
		if (depth == 0.f && modDepth < 0.01f)
			modDepth = 0.f; // whole samples: no interpolation loss
		for (int i = 0; i < 2 * SEG; i++) { // rates all different: no common cycle
			phase[i] += rate * (0.8f + 0.071f * (float) i) * CTL / fs;
			phase[i] -= std::floor(phase[i]);
			if (modDepth == 0.f && std::fabs(mod[i]) < 0.02f) {
				mod[i] = modStep[i] = 0.f;
				continue;
			}
			modStep[i] = (modDepth * std::sin(2.f * PI * phase[i]) - mod[i]) / (float) CTL;
		}
		if (snap) {
			snap = false;
			dry = dryT;
			wetG = wetT;
			width = p.width;
			earlyG = earlyT;
			lateG = lateT;
			send = sendT;
		}
	}
};

} // namespace neverb
