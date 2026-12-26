// HoldFX - DSP: freeze, roll, tape, gate, drive, crush, filter, ping-pong delay, 2-band EQ, limiter.
// Pure C++11, no VCV Rack dependency (tested by tests/HoldFX_test.cpp).
// Memory is allocated by Engine::setSampleRate() only, never by process().
// Spec: docs/Specs/HoldFX_Specs.md (§ 4, 5, 8). License: GPL-3.0-or-later
//
// Signal levels are in volts. Stereo buffers are interleaved (L, R).
#pragma once

#include "HoldFxControl.hpp"
#include "dsp/Biquad.hpp"
#include "dsp/FastMath.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <vector>

namespace holdfx {

using brever::clampf;
using brever::equalPowerGains;
using brever::softLimit;

// Calibration constants
namespace cal {
constexpr float LIMIT_V = 7.f;         // output limiter: transparent below, ceiling 1.5 x
constexpr float LOOP_V = 10.f;         // same curve in the delay feedback loop
constexpr float ROLL_MAX_S = 4.f;      // longest ROLL loop
constexpr float ROLL_SEAM_S = 0.05f;   // loop seam: min(LEN / 8, this)
constexpr float SWITCH_S = 0.005f;     // crossfade between two ROLL voices / TAPE restarts
constexpr float TAPE_WINDOW_S = 2.f;   // TAPE jumps back to recent audio beyond this delay
constexpr float TAPE_JUMP_S = 0.2f;
constexpr float TAPE_STOP_V = 0.05f;   // below this speed the level fades to zero
constexpr float FREEZE_S = 2.f;        // recorded audio available to FREEZE
constexpr float FREEZE_XF_S = 0.5f;    // crossfade from one grain to the next (grain = 2 x)
constexpr float FREEZE_MIN_S = 0.5f;   // shortest recording FREEZE accepts
constexpr float DRIVE_REF_V = 5.f;     // knee of the saturation
constexpr float DRIVE_MAX_DB = 36.f;
constexpr float DRIVE_COMP_A = 0.6f;   // level compensation exact for a sine of this amplitude (x knee)
constexpr float FILTER_DEAD = 0.03f;   // neutral zone around the centre of FREQ
constexpr float DELAY_MAX_S = 4.f;
constexpr float DELAY_XF_S = 0.03f;
constexpr float DELAY_LEVEL = 0.8f;
constexpr float SILENCE_V = 1e-3f;     // -80 dB re 10 V: the delay goes to sleep
constexpr float EQ_LOW_HZ = 200.f, EQ_HIGH_HZ = 3000.f, EQ_DB = 15.f;
}  // namespace cal

constexpr int CONTROL_BLOCK = 16;  // samples between two control updates

// ------------------------------------------------------------------------------------ divisions
// Lengths in sixteenth notes.
constexpr int NUM_ROLL_DIV = 9, NUM_GATE_DIV = 12, NUM_DELAY_DIV = 13;
inline float rollDiv(int i) {
	static const float d[NUM_ROLL_DIV] = {0.25f, 0.5f, 2.f / 3.f, 1.f, 4.f / 3.f, 2.f, 4.f, 8.f, 16.f};
	return d[i < 0 ? 0 : i >= NUM_ROLL_DIV ? NUM_ROLL_DIV - 1 : i];
}
inline float gateDiv(int i) {
	static const float d[NUM_GATE_DIV] = {64.f, 32.f, 16.f, 8.f, 16.f / 3.f, 4.f, 8.f / 3.f, 2.f, 4.f / 3.f, 1.f, 2.f / 3.f, 0.5f};
	return d[i < 0 ? 0 : i >= NUM_GATE_DIV ? NUM_GATE_DIV - 1 : i];
}
inline float delayDiv(int i) {
	static const float d[NUM_DELAY_DIV] = {0.5f, 2.f / 3.f, 1.f, 4.f / 3.f, 1.5f, 2.f, 8.f / 3.f, 3.f, 4.f, 16.f / 3.f, 6.f, 8.f, 16.f};
	return d[i < 0 ? 0 : i >= NUM_DELAY_DIV ? NUM_DELAY_DIV - 1 : i];
}

// ------------------------------------------------------------------------------------ knob laws
inline float tapeSeconds(float k) {
	return 0.05f * std::pow(200.f, k);
}
// -1 (reverse) .. 0 (stop, small detent) .. +0.5 (half speed)
inline float tapeSpeed(float k) {
	const float a = std::fabs(k);
	if (a < 0.03f)
		return 0.f;
	const float v = (a - 0.03f) / 0.97f;
	return k < 0.f ? -v : 0.5f * v;
}
inline float driveGain(float k) {
	return std::pow(10.f, k * cal::DRIVE_MAX_DB / 20.f);
}
inline float driveToneHz(float k) {
	return 800.f * std::pow(25.f, k);
}
inline float crushHz(float k, float fs) {
	return fs * std::pow(200.f / fs, k);
}
inline float crushBits(float k) {
	return 16.f - 14.f * k;
}
// FREQ -1..1 without its neutral zone
inline float filterPos(float k) {
	const float a = std::fabs(k);
	if (a <= cal::FILTER_DEAD)
		return 0.f;
	const float p = (a - cal::FILTER_DEAD) / (1.f - cal::FILTER_DEAD);
	return k < 0.f ? -p : p;
}
inline float filterHz(float p) {
	return p <= 0.f ? 20000.f * std::pow(0.002f, -p) : 20.f * std::pow(400.f, p);
}
inline float filterQ(float r) {
	return 0.6f * std::pow(20.f, r);
}

struct Params {
	int rollLen = 3;
	float rollPitch = 0.f;  // semitones per repetition
	float tapeTime = 0.5654f;
	float tapeSpeed = 0.f;  // knob -1..1
	int gateDiv = 7;
	float gateShape = 0.5f;
	float drive = 0.4f, driveTone = 0.7f;
	float crushRate = 0.38f, crushBits = 0.286f;
	float filterFreq = -0.53f, filterReso = 0.3f;
	int delayTime = 7;
	float delayFdbk = 0.45f;
	float eqLow = -cal::EQ_DB, eqHigh = 0.f;  // dB
	float mix = 1.f;  // dry / wet, whole chain
};

// ------------------------------------------------------------------------------------ helpers
struct Frame {
	float l, r;
};

// Soft clipping above ref, exactly transparent below.
inline float softClip(float x, float ref) {
	return std::fabs(x) <= ref ? x : ref * softLimit(x / ref);
}

// Power-of-two stereo ring, always written before being read.
struct Ring {
	std::vector<float> buf;
	uint32_t mask = 0;
	uint32_t w = 0;  // next frame to write

	void init(uint32_t minFrames) {
		uint32_t n = 16;
		while (n < minFrames)
			n <<= 1;
		std::vector<float>().swap(buf);
		buf.assign(2 * n, 0.f);
		mask = n - 1;
		w = 0;
	}
	inline void write(float l, float r) {
		buf[2 * w] = l;
		buf[2 * w + 1] = r;
		w = (w + 1) & mask;
	}
	inline Frame at(uint32_t i) const {
		i &= mask;
		return {buf[2 * i], buf[2 * i + 1]};
	}
	inline Frame lerp(uint32_t i, float f) const {
		const Frame a = at(i), b = at(i + 1);
		return {a.l + (b.l - a.l) * f, a.r + (b.r - a.r) * f};
	}
	inline float mono(uint32_t i) const {
		i &= mask;
		return buf[2 * i] + buf[2 * i + 1];
	}
};

// Looks for the position that best continues the sound read at `ref`, so that a long crossfade
// between the two does not cancel (a held tone would pulse otherwise). The work is spread:
// 16 products per call, done after 384 calls.
struct Matcher {
	static constexpr int POINTS = 48, CANDS = 128, PER_CALL = 16;
	uint32_t ref = 0, base = 0, best = 0;
	uint32_t stride = 37, step = 8;
	int cand = CANDS, point = 0;
	float xy = 0.f, yy = 0.f, xx = 0.f, bestScore = 0.f, rho = 0.f;

	void setSampleRate(float fs) {
		stride = (uint32_t)(37.f * fs / 48000.f + 0.5f);
		step = (uint32_t)(8.f * fs / 48000.f + 0.5f);
		cand = CANDS;
	}
	// Frames read after the base position
	uint32_t span() const {
		return POINTS * stride + CANDS * step;
	}
	void start(uint32_t ref_, uint32_t base_) {
		ref = ref_;
		base = best = base_;
		cand = point = 0;
		xy = yy = xx = 0.f;
		bestScore = -1e30f;
		rho = 0.f;
	}
	bool busy() const {
		return cand < CANDS;
	}
	// True on the call that completes the search.
	bool run(const Ring& b) {
		const uint32_t c = base + (uint32_t)cand * step;
		for (int i = 0; i < PER_CALL; i++, point++) {
			const float x = b.mono(ref + (uint32_t)point * stride), y = b.mono(c + (uint32_t)point * stride);
			xy += x * y;
			yy += y * y;
			if (cand == 0)
				xx += x * x;
		}
		if (point < POINTS)
			return false;
		const float score = xy / std::sqrt(yy + 1e-6f);
		if (score > bestScore) {
			bestScore = score;
			best = c;
		}
		point = 0;
		xy = yy = 0.f;
		if (++cand < CANDS)
			return false;
		rho = clampf(bestScore / std::sqrt(xx + 1e-6f), -0.5f, 1.f);
		return true;
	}
};

// Constant-power crossfade of two sounds whose correlation is rho.
inline void crossGains(float t, float rho, float& in, float& out) {
	equalPowerGains(t, in, out);
	if (rho != 0.f) {
		const float g = 1.f / std::sqrt(1.f + 2.f * rho * in * out);
		in *= g;
		out *= g;
	}
}

inline void blendPower(float e, float& l, float& r, const Frame& wet) {
	if (e >= 1.f) {
		l = wet.l;
		r = wet.r;
		return;
	}
	float gw, gd;
	equalPowerGains(e, gw, gd);
	l = gd * l + gw * wet.l;
	r = gd * r + gw * wet.r;
}

// ------------------------------------------------------------------------------------ FREEZE
// Successive grains of the frozen recording, each crossfaded into the next over FREEZE_XF_S.
struct Freeze {
	Ring ring;
	Matcher match;
	brever::XorShift rng;
	uint32_t span2s = 96000, minLen = 24000, xfLen = 24000;
	uint32_t avail = 0;             // frames recorded since the recording (re)started
	uint32_t oldEnd = 0, oldLen = 0;  // previous recording, overwritten progressively
	uint32_t regStart = 0, regLen = 0;
	uint32_t cur = 0, next = 0;
	uint32_t t = 0, xf = 24000;
	float rho = 0.f;
	bool held = false;

	void init(float fs) {
		span2s = (uint32_t)(cal::FREEZE_S * fs);
		minLen = (uint32_t)(cal::FREEZE_MIN_S * fs);
		xfLen = (uint32_t)(cal::FREEZE_XF_S * fs);
		ring.init(span2s + 16);
		match.setSampleRate(fs);
		avail = oldLen = 0;
		held = false;
	}
	bool ready() const {
		return held || avail >= minLen || oldRemaining() >= minLen;
	}
	uint32_t oldRemaining() const {
		const uint32_t free = ring.mask + 1 - avail;
		return oldLen < free ? oldLen : free;
	}
	inline void record(float l, float r) {
		ring.write(l, r);
		if (avail <= ring.mask)
			avail++;
	}
	uint32_t randomStart() {
		// the grain (2 xf) and the search must stay inside the region
		const uint32_t need = 2 * xf + match.span();
		const uint32_t room = regLen > need ? regLen - need : 0;
		return regStart + (uint32_t)((0.5f + 0.5f * rng.next()) * (float)room);
	}
	void start() {
		if (held)
			return;  // pressed again while fading out: same sound
		if (avail >= minLen) {
			regLen = avail < span2s ? avail : span2s;
			regStart = ring.w - regLen;
		} else {
			regLen = oldRemaining();
			regStart = oldEnd - regLen;
		}
		held = true;
		const uint32_t spanM = match.span();
		xf = xfLen;
		if (2 * xf + spanM > regLen)
			xf = (regLen - spanM) / 2;
		// start in the middle of a grain made of the latest audio
		cur = regStart + regLen - xf - 1;
		next = randomStart();
		rho = 0.f;
		t = 0;
		match.cand = Matcher::CANDS;
	}
	void release() {
		held = false;
		oldEnd = regStart + regLen;
		oldLen = regLen;
		// what follows the region in the ring is older: the recording resumes there
		ring.w = oldEnd & ring.mask;
		avail = 0;
	}
	inline Frame process() {
		float gi, go;
		crossGains((float)t / (float)xf, rho, gi, go);
		const Frame a = ring.at(cur), b = ring.at(next);
		cur++;
		next++;
		const uint32_t left = xf - t;
		if (left == 512)
			match.start(next, randomStart());
		else if (match.busy())
			match.run(ring);
		if (++t >= xf) {
			t = 0;
			cur = next;
			next = match.best + 511;  // the search compared with the position 511 frames ago
			rho = match.rho;
		}
		return {go * a.l + gi * b.l, go * a.r + gi * b.r};
	}
};

// ------------------------------------------------------------------------------------ ROLL
struct Roll {
	struct Voice {
		int bank = 0;
		int start = 0;  // first frame of the loop in the bank (may be negative: wraps)
		int len = 0, seam = 0;
		float u = 0.f, ratio = 1.f;
	};
	std::vector<float> bank[2];
	int size = 0, maxAvail = 0, maxLen = 0, maxSeam = 0, switchLen = 240;
	int w[2] = {0, 0}, avail[2] = {0, 0};
	int rec = 0;
	int fragBank = -1, fragEnd = 0, fragAvail = 0;
	Voice v, old;
	int xf = 0;           // frames left in the voice crossfade
	bool queued = false;  // restarted during a crossfade: starts when it ends
	double remain = 0.0;  // frames before the next repetition
	float semis = 0.f;
	double lenNow = 6000.0;  // LEN at the current tempo, fitted to the memory
	float pitch = 0.f;

	void init(float fs) {
		maxLen = (int)(cal::ROLL_MAX_S * fs) + 2;
		maxSeam = (int)(cal::ROLL_SEAM_S * fs);
		switchLen = (int)(cal::SWITCH_S * fs);
		maxAvail = maxLen + maxSeam + 8;
		size = maxAvail + 2 * switchLen;  // the old voice still plays while its bank records again
		for (int b = 0; b < 2; b++) {
			std::vector<float>().swap(bank[b]);
			bank[b].assign(2 * (size_t)size, 0.f);
			w[b] = avail[b] = 0;
		}
		rec = 0;
		fragBank = -1;
		xf = 0;
		queued = false;
	}
	int seamFor(int len) const {
		const int s = len / 8;
		return s < maxSeam ? s : maxSeam;
	}
	double fit(double len, int frames) const {
		while (len > 64.0 && (int)len + seamFor((int)len) + 4 > frames)
			len *= 0.5;
		return len;
	}
	void set(double len, float pitch_) {
		lenNow = fit(len, maxAvail);
		pitch = pitch_;
	}
	bool ready() const {
		return fragBank >= 0 || enough();
	}
	bool enough() const {
		return avail[rec] >= (int)lenNow + seamFor((int)lenNow) + 4;
	}
	inline void record(float l, float r) {
		int& p = w[rec];
		bank[rec][2 * (size_t)p] = l;
		bank[rec][2 * (size_t)p + 1] = r;
		if (++p >= size)
			p = 0;
		if (avail[rec] < maxAvail)
			avail[rec]++;
	}
	void newVoice(bool crossfade) {
		old = v;
		xf = crossfade ? switchLen : 0;
		const double len = fit(lenNow, fragAvail);
		v.bank = fragBank;
		v.len = (int)len;
		v.seam = seamFor(v.len);
		v.start = fragEnd - v.len;
		v.u = 0.f;
		v.ratio = semis == 0.f ? 1.f : brever::fastExp2(semis / 12.f);
		remain += len;
	}
	void start(bool crossfade) {
		if (crossfade && xf > 0) {
			queued = true;
			return;
		}
		queued = false;
		if (enough() || fragBank < 0) {  // LEN may have grown since ready(): newVoice() shortens it
			fragBank = rec;
			fragEnd = w[rec];
			fragAvail = avail[rec];
			rec ^= 1;
			avail[rec] = 0;
		}
		semis = 0.f;
		remain = 0.0;
		newVoice(crossfade);
	}
	inline Frame read(int b, int i, float f) const {
		while (i < 0)
			i += size;
		while (i >= size)
			i -= size;
		const float* p = &bank[b][0];
		const float l = p[2 * i], r = p[2 * i + 1];
		if (f == 0.f)
			return {l, r};
		const int j = i + 1 < size ? i + 1 : 0;
		return {l + (p[2 * j] - l) * f, r + (p[2 * j + 1] - r) * f};
	}
	// The end of the loop crossfades into what preceded its start: f(u) is periodic, without a step.
	inline Frame play(Voice& x) const {
		const int i = (int)x.u;
		const float f = x.u - (float)i;
		Frame a = read(x.bank, x.start + i, f);
		const float s = x.u - (float)(x.len - x.seam);
		if (s > 0.f) {
			float gi, go;
			equalPowerGains(s / (float)x.seam, gi, go);
			const Frame b = read(x.bank, x.start + i - x.len, f);
			a.l = go * a.l + gi * b.l;
			a.r = go * a.r + gi * b.r;
		}
		x.u += x.ratio;
		while (x.u >= (float)x.len)
			x.u -= (float)x.len;
		return a;
	}
	inline Frame process() {
		if (queued && xf == 0)
			start(true);
		remain -= 1.0;
		if (remain < 0.0) {  // next repetition
			semis = clampf(semis + pitch, -24.f, 24.f);
			const double len = fit(lenNow, fragAvail);
			const float drift = v.u < 0.5f * (float)v.len ? v.u : v.u - (float)v.len;
			if (v.ratio == 1.f && semis == 0.f && std::fabs(len - (double)v.len) <= 2.0 && std::fabs(drift) < 48.f)
				remain += len;  // same loop: it carries on by itself
			else
				newVoice(true);
		}
		Frame a = play(v);
		if (xf > 0) {
			const Frame b = play(old);
			float gi, go;
			equalPowerGains(1.f - (float)xf / (float)switchLen, gi, go);
			a.l = gi * a.l + go * b.l;
			a.r = gi * a.r + go * b.r;
			xf--;
		}
		return a;
	}
};

// ------------------------------------------------------------------------------------ TAPE
struct Tape {
	struct Head {
		uint32_t i = 0;
		float f = 0.f, v = 1.f;
	};
	Ring ring;
	Matcher match;
	Head h, old;
	float fs = 48000.f;
	float target = 0.f, slew = 1e-4f;
	float rho = 0.f;
	bool queued = false;  // restarted during a crossfade: starts when it ends
	int xf = 0, xfLen = 240, switchLen = 240, jumpLen = 9600;
	uint32_t window = 96000;

	void init(float fs_) {
		fs = fs_;
		ring.init((uint32_t)(2.6f * fs));
		match.setSampleRate(fs);
		switchLen = (int)(cal::SWITCH_S * fs);
		jumpLen = (int)(cal::TAPE_JUMP_S * fs);
		window = (uint32_t)(cal::TAPE_WINDOW_S * fs);
		xf = 0;
		queued = false;
	}
	void set(float speed, float seconds) {
		target = speed;
		slew = (1.f - speed) / (seconds * fs);
	}
	inline void record(float l, float r) {
		ring.write(l, r);
	}
	// Called after record(): the head is on the live signal.
	void start(bool crossfade) {
		if (crossfade && xf > 0) {
			queued = true;
			if (xfLen > switchLen) {  // long jump under way: finish it quickly, from where it is
				xf = 1 + (int)((float)xf / (float)xfLen * (float)(switchLen - 1));
				xfLen = switchLen;
			}
			return;
		}
		queued = false;
		old = h;
		h.i = ring.w - 1;
		h.f = 0.f;
		h.v = 1.f;
		rho = 0.f;
		xfLen = switchLen;
		xf = crossfade ? xfLen : 0;
		match.cand = Matcher::CANDS;
	}
	inline Frame play(Head& x) {
		const float a = std::fabs(x.v);
		Frame o = {0.f, 0.f};
		if (a > 0.f) {
			o = ring.lerp(x.i, x.f);
			if (a < cal::TAPE_STOP_V) {
				const float t = a / cal::TAPE_STOP_V, g = t * t * (3.f - 2.f * t);
				o.l *= g;
				o.r *= g;
			}
		}
		if (x.v < target) {
			x.v += slew;
			if (x.v > target)
				x.v = target;
		} else if (x.v > target) {
			x.v -= slew;
			if (x.v < target)
				x.v = target;
		}
		x.f += x.v;
		const float n = std::floor(x.f);
		x.f -= n;
		x.i += (uint32_t)(int)n;
		return o;
	}
	uint32_t delay(const Head& x) const {
		return (ring.w - 1 - x.i) & ring.mask;
	}
	inline Frame process() {
		if (queued && xf == 0)
			start(true);
		if (h.v == 0.f) {
			// silent: stay on recent audio, ready to leave again
			h.i = ring.w - 1 - match.span();
			h.f = 0.f;
			match.cand = Matcher::CANDS;
		} else if (match.busy()) {
			if (match.run(ring)) {
				old = h;
				h.i = match.best + (h.i - match.ref);
				rho = match.rho;
				xf = xfLen = jumpLen;
			}
		} else if (xf == 0 && delay(h) > window) {
			match.start(h.i, ring.w - 1 - match.span());
		}
		Frame a = play(h);
		if (xf > 0) {
			const Frame b = play(old);
			float gi, go;
			crossGains(1.f - (float)xf / (float)xfLen, rho, gi, go);
			a.l = gi * a.l + go * b.l;
			a.r = gi * a.r + go * b.r;
			xf--;
		}
		return a;
	}
};

// ------------------------------------------------------------------------------------ GATE
struct GateFx {
	float div = 2.f, shape = 0.5f, k = 10.f, offset = 0.125f, maxStep = 0.04f;
	double phase = 0.0, inc = 0.0;
	float g = 1.f;

	void init(float fs) {
		maxStep = 1.f / (0.0005f * fs);
	}
	void set(float div_, float shape_, double p16, float fs) {
		div = div_;
		shape = shape_;
		const double period = p16 * div;
		inc = 1.0 / period;
		// slope of the edges: sine at 0, 1 ms edges at 1
		float kMax = (float)period / (3.14159265f * 0.001f * fs);
		kMax = kMax < 1.f ? 1.f : kMax;
		k = std::pow(kMax, shape);
		offset = 0.25f * (1.f - shape);  // the sine starts at its top, the square at its opening edge
	}
	void start(bool restart) {
		phase = 0.0;
		if (!restart)
			g = 1.f;
	}
	inline float process(bool synced, double clockPos) {
		double p;
		if (synced) {
			p = clockPos / div;
		} else {
			p = phase;
			phase += inc;
			if (phase >= 1.0)
				phase -= 1.0;
		}
		float x = (float)(p - std::floor(p)) + offset;
		if (x >= 0.5f)
			x -= 1.f;
		float y = x * (8.f - 16.f * std::fabs(x));  // sin(2 pi x)
		y += 0.225f * (y * std::fabs(y) - y);
		const float t = clampf(0.5f + 0.5f * y * k, 0.f, 1.f);
		g += clampf(t - g, -maxStep, maxStep);
		return g;
	}
};

// ------------------------------------------------------------------------------------ DRIVE
struct DriveFx {
	float gain = 1.f, comp = 1.f, a = 1.f;
	float gT = 1.f, cT = 1.f, aT = 1.f;
	float gS = 0.f, cS = 0.f, aS = 0.f;
	float vp[2] = {0.f, 0.f}, fp[2] = {1.f, 1.f}, lp[2] = {0.f, 0.f};
	float kDrive = -1.f, kTone = -1.f;

	void set(float drive, float tone, float fs, bool wake) {
		if (drive != kDrive) {
			kDrive = drive;
			gT = driveGain(drive);
			// RMS of s(A sin) is sqrt(1 - 1 / sqrt(1 + A²))
			const float A = gT * cal::DRIVE_COMP_A;
			cT = cal::DRIVE_COMP_A * 0.70710678f / std::sqrt(1.f - 1.f / std::sqrt(1.f + A * A));
		}
		if (tone != kTone) {
			kTone = tone;
			aT = 1.f - std::exp(-6.28318531f * driveToneHz(tone) / fs);
		}
		if (wake) {
			gain = gT;
			comp = cT;
			a = aT;
		}
		const float inv = 1.f / CONTROL_BLOCK;
		gS = (gT - gain) * inv;
		cS = (cT - comp) * inv;
		aS = (aT - a) * inv;
	}
	inline float channel(int c, float x) {
		const float v = x * gain * (1.f / cal::DRIVE_REF_V);
		const float F = std::sqrt(1.f + v * v);
		const float y = (v + vp[c]) / (F + fp[c]) * comp * cal::DRIVE_REF_V;
		vp[c] = v;
		fp[c] = F;
		lp[c] += a * (y - lp[c]);
		return lp[c];
	}
	void wake(float l, float r) {
		const float x[2] = {l, r};
		for (int c = 0; c < 2; c++) {
			vp[c] = x[c] * gain * (1.f / cal::DRIVE_REF_V);
			fp[c] = std::sqrt(1.f + vp[c] * vp[c]);
			lp[c] = vp[c] / fp[c] * comp * cal::DRIVE_REF_V;
		}
	}
	inline void process(float e, float& l, float& r) {
		gain += gS;
		comp += cS;
		a += aS;
		l += e * (channel(0, l) - l);
		r += e * (channel(1, r) - r);
	}
};

// ------------------------------------------------------------------------------------ CRUSH
struct CrushFx {
	float phase = 1.f, inc = 1.f, q = 1.f, iq = 1.f;
	float kRate = -1.f, kBits = -1.f;
	float hl = 0.f, hr = 0.f;

	void set(float rate, float bits, float fs) {
		if (rate != kRate) {
			kRate = rate;
			inc = crushHz(rate, fs) / fs;
		}
		if (bits != kBits) {
			kBits = bits;
			q = 20.f * std::pow(2.f, -crushBits(bits));
			iq = 1.f / q;
		}
	}
	inline float quant(float x) const {
		const float s = x * iq;
		return q * (float)(int)(s + (s < 0.f ? -0.5f : 0.5f));
	}
	inline void process(float e, float& l, float& r) {
		phase += inc;
		if (phase >= 1.f) {
			phase -= 1.f;
			hl = quant(l);
			hr = quant(r);
		}
		l += e * (hl - l);
		r += e * (hr - r);
	}
};

// ------------------------------------------------------------------------------------ FILTER
// TPT state-variable filter (Simper / Cytomic), 12 dB/oct.
struct FilterFx {
	float g = 1.f, k = 1.f, mix = 0.f, level = 1.f;
	float gS = 0.f, kS = 0.f, mixS = 0.f, levelS = 0.f;
	float gT = 1.f, kT = 1.f, mixT = 0.f, levelT = 1.f;
	float a1 = 1.f, a2 = 0.f, a3 = 0.f;
	bool hp = false, moving = true;
	float lastPos = 9.f, lastRes = -1.f;
	float s1[2] = {0.f, 0.f}, s2[2] = {0.f, 0.f};

	void wake() {
		s1[0] = s1[1] = s2[0] = s2[1] = 0.f;
		mix = mixT = 0.f;
		lastPos = 9.f;
	}
	// e: envelope. The cutoff travels from neutral to the knob, the resonance rises with it.
	void set(float freq, float reso, float e, float fs, bool first) {
		const float pos = filterPos(freq) * e, res = reso * e;
		if (pos != lastPos || res != lastRes) {
			lastPos = pos;
			lastRes = res;
			const bool newHp = pos > 0.f;
			const float fc = clampf(filterHz(pos), 20.f, 0.45f * fs);
			const float q = filterQ(res);
			gT = std::tan(3.14159265f * fc / fs);
			kT = 1.f / q;
			levelT = q > 1.f ? std::sqrt(std::sqrt(kT)) : 1.f;  // part of the resonance gain
			mixT = clampf(std::fabs(pos) / cal::FILTER_DEAD, 0.f, 1.f);
			if (newHp != hp) {
				if (mix <= 0.f) {
					hp = newHp;
					first = true;
				} else {
					// crossing the centre: reach neutral first
					mixT = 0.f;
					gT = g;
					lastPos = 9.f;
				}
			}
			if (first) {
				g = gT;
				k = kT;
				level = levelT;
			}
		}
		const float inv = 1.f / CONTROL_BLOCK;
		gS = (gT - g) * inv;
		kS = (kT - k) * inv;
		levelS = (levelT - level) * inv;
		mixS = (mixT - mix) * inv;
		moving = first || gS != 0.f || kS != 0.f;
	}
	// End of a control block: remove the rounding of the ramps.
	void settle() {
		g = gT;
		k = kT;
		level = levelT;
		mix = mixT;
	}
	inline float channel(int c, float x, float m) {
		const float v3 = x - s2[c];
		const float v1 = a1 * s1[c] + a2 * v3;
		const float v2 = s2[c] + a2 * s1[c] + a3 * v3;
		s1[c] = 2.f * v1 - s1[c];
		s2[c] = 2.f * v2 - s2[c];
		const float y = hp ? x - k * v1 - v2 : v2;
		return x + m * (level * y - x);
	}
	// env: linear envelope, so that the last samples of a fade reach exactly 0
	inline void process(float env, float& l, float& r) {
		g += gS;
		k += kS;
		level += levelS;
		mix += mixS;
		if (moving) {
			a1 = 1.f / (1.f + g * (g + k));
			a2 = g * a1;
			a3 = g * a2;
		}
		const float m = env < 0.125f ? 8.f * env * mix : mix;
		l = channel(0, l, m);
		r = channel(1, r, m);
	}
};

// ------------------------------------------------------------------------------------ DELAY
// Ping-pong: mono input -> left line -> right line -> left line...
struct DelayFx {
	std::vector<float> buf;  // interleaved: left line, right line
	int size = 0, w = 0, filled = 0;
	int tCur = 1, tOld = 1, tWant = 1;
	int xf = 0, xfLen = 1440;
	int quiet = 0;
	bool awake = false;
	float fb = 0.f, fbT = 0.f, fs = 48000.f;
	float dcX = 0.f, dcY = 0.f, dcR = 0.9987f;

	void init(float fs_) {
		fs = fs_;
		size = (int)(cal::DELAY_MAX_S * fs) + 4;
		std::vector<float>().swap(buf);
		buf.assign(2 * (size_t)size, 0.f);
		w = filled = 0;
		xfLen = (int)(cal::DELAY_XF_S * fs);
		dcR = 1.f - 6.28318531f * 10.f / fs;
		xf = 0;
		awake = false;
	}
	void set(double len, float feedback) {
		while (len > (double)(size - 4))
			len *= 0.5;
		tWant = (int)(len + 0.5);
		if (tWant < 1)
			tWant = 1;
		fbT = feedback;
	}
	void wake() {
		awake = true;
		filled = quiet = 0;
		xf = 0;
		tCur = tWant;
		fb = fbT;
		dcX = dcY = 0.f;
	}
	inline Frame tap(int t) const {
		if (t > filled)
			return {0.f, 0.f};  // nothing written there since the last sleep
		int i = w - t;
		if (i < 0)
			i += size;
		return {buf[2 * (size_t)i], buf[2 * (size_t)i + 1]};
	}
	inline void process(float send, float& l, float& r) {
		if (xf == 0 && tWant != tCur && std::abs(tWant - tCur) > tCur / 300) {
			tOld = tCur;
			tCur = tWant;
			xf = xfLen;
		}
		Frame e = tap(tCur);
		if (xf > 0) {
			const Frame o = tap(tOld);
			float gi, go;
			equalPowerGains(1.f - (float)xf / (float)xfLen, gi, go);
			e.l = gi * e.l + go * o.l;
			e.r = gi * e.r + go * o.r;
			xf--;
		}
		// no DC in the loop: it would pile up at 100 % feedback
		const float m = 0.5f * (l + r);
		dcY = m - dcX + dcR * dcY;
		dcX = m;
		const float in = send * dcY;

		fb += 0.002f * (fbT - fb);
		if (std::fabs(fbT - fb) < 1e-4f)
			fb = fbT;
		const float nl = softClip(in + fb * e.r, cal::LOOP_V);
		const float nr = softClip(fb * e.l, cal::LOOP_V);
		buf[2 * (size_t)w] = nl;
		buf[2 * (size_t)w + 1] = nr;
		if (++w >= size)
			w = 0;
		if (filled < size)
			filled++;

		l += cal::DELAY_LEVEL * e.l;
		r += cal::DELAY_LEVEL * e.r;

		// Asleep once everything still in the loop is inaudible
		if (send > 0.f || std::fabs(nl) > cal::SILENCE_V || std::fabs(nr) > cal::SILENCE_V)
			quiet = 0;
		else if (++quiet > 2 * tCur && xf == 0)
			awake = false;
	}
};

// ------------------------------------------------------------------------------------ EQ
struct EqFx {
	brever::BiquadCoef low, high;
	brever::BiquadState ls[2], hs[2];
	float dbLow = 1e9f, dbHigh = 1e9f;

	void wake() {
		for (int c = 0; c < 2; c++) {
			ls[c].clear();
			hs[c].clear();
		}
	}
	void set(float lowDb, float highDb, float fs) {
		if (lowDb != dbLow) {
			dbLow = lowDb;
			low.setLowShelf(fs, cal::EQ_LOW_HZ, lowDb);
		}
		if (highDb != dbHigh) {
			dbHigh = highDb;
			high.setHighShelf(fs, cal::EQ_HIGH_HZ, highDb);
		}
	}
	inline void process(float env, float& l, float& r) {
		const float m = env < 0.125f ? 8.f * env : 1.f;
		l += m * (hs[0].process(high, ls[0].process(low, l)) - l);
		r += m * (hs[1].process(high, ls[1].process(low, r)) - r);
	}
};

// ------------------------------------------------------------------------------------ chain
struct Engine {
	Control ctl;
	Params p;
	float fs = 0.f;
	bool ok = false;  // false: not enough memory, the signal passes through

	Freeze freeze;
	Roll roll;
	Tape tape;
	GateFx gate;
	DriveFx drive;
	CrushFx crush;
	FilterFx filter;
	DelayFx delay;
	EqFx eq;
	uint32_t was = 0;  // Control::mask of the previous sample
	int count = 0;
	float mix = 1.f, mixA = 0.004f;  // smoothed dry / wet
	float limitV = cal::LIMIT_V;  // LiveDesk has its own limiter, after the master level

	// Allocates the buffers: never from process().
	bool setSampleRate(float newFs) {
		if (newFs == fs && ok)
			return true;
		fs = newFs;
		ctl.setSampleRate(fs);
		for (int i = 0; i < NUM_SLOTS; i++) {
			Control::State& s = ctl.st[i];
			s.env = 0.f;
			s.on = false;
			s.pending = s.demand;
		}
		ctl.mask = was = 0;
		ctl.busy = true;
		ctl.ready[ROLL] = ctl.ready[FREEZE] = false;  // nothing recorded yet
		drive.kTone = crush.kRate = -1.f;
		eq.dbLow = eq.dbHigh = 1e9f;
		filter.lastPos = 9.f;
		count = 0;
		mix = p.mix;
		mixA = 1.f - std::exp(-1.f / (0.005f * fs));
		try {
			freeze.init(fs);
			roll.init(fs);
			tape.init(fs);
			gate.init(fs);
			delay.init(fs);
			ok = true;
		} catch (std::bad_alloc&) {
			ok = false;
		}
		return ok;
	}
	bool tailActive() const {
		return delay.awake;
	}

	// Slow computations, every CONTROL_BLOCK samples and when an effect wakes up.
	void control(bool endOfBlock) {
		const double p16 = ctl.clock.p16;
		roll.set(p16 * rollDiv(p.rollLen), p.rollPitch);
		if (ctl.active(TAPE))
			tape.set(tapeSpeed(p.tapeSpeed), tapeSeconds(p.tapeTime));
		if (ctl.active(GATE))
			gate.set(gateDiv(p.gateDiv), p.gateShape, p16, fs);
		if (ctl.active(DRIVE))
			drive.set(p.drive, p.driveTone, fs, !((was >> DRIVE) & 1u));
		if (ctl.active(CRUSH))
			crush.set(p.crushRate, p.crushBits, fs);
		if (ctl.active(FILTER)) {
			if (endOfBlock && ((was >> FILTER) & 1u))
				filter.settle();
			filter.set(p.filterFreq, p.filterReso, ctl.shape(FILTER), fs, !((was >> FILTER) & 1u));
		}
		if (delay.awake || ctl.active(DELAY))
			delay.set(p16 * delayDiv(p.delayTime), p.delayFdbk);
		if (ctl.active(EQ)) {
			const float e = ctl.shape(EQ);
			eq.set(p.eqLow * e, p.eqHigh * e, fs);
		}
		ctl.ready[ROLL] = roll.ready();
		ctl.ready[FREEZE] = freeze.ready();
	}

	inline void process(float& l, float& r) {
		if (!ok)
			return;
		const float dryL = l, dryR = r;
		ctl.step();
		// an effect that wakes up needs its settings at once
		const uint32_t woken = ctl.mask & ~was;
		const bool wake = woken != 0 || (ctl.started & ((1u << TAPE) | (1u << GATE)));
		if (woken & (1u << FILTER))
			filter.wake();
		const bool end = --count <= 0;
		if (end || wake) {
			count = CONTROL_BLOCK;
			control(end);
		}

		// FREEZE
		if (ctl.started & (1u << FREEZE))
			freeze.start();
		if (ctl.active(FREEZE)) {
			blendPower(ctl.shape(FREEZE), l, r, freeze.process());
		} else {
			if (freeze.held)
				freeze.release();
			freeze.record(l, r);
		}

		// ROLL
		if (ctl.started & (1u << ROLL))
			roll.start(((was >> ROLL) & 1u));
		roll.record(l, r);
		if (ctl.active(ROLL))
			blendPower(ctl.shape(ROLL), l, r, roll.process());

		// TAPE
		tape.record(l, r);
		if (ctl.started & (1u << TAPE))
			tape.start(((was >> TAPE) & 1u));
		if (ctl.active(TAPE))
			blendPower(ctl.shape(TAPE), l, r, tape.process());

		// GATE
		if (ctl.started & (1u << GATE))
			gate.start((was >> GATE) & 1u);
		if (ctl.active(GATE)) {
			const float g = 1.f - ctl.shape(GATE) * (1.f - gate.process(ctl.quant, ctl.clock.pos));
			l *= g;
			r *= g;
		}

		if (ctl.active(DRIVE)) {
			if (!((was >> DRIVE) & 1u))
				drive.wake(l, r);
			drive.process(ctl.shape(DRIVE), l, r);
		}
		if (ctl.active(CRUSH)) {
			if (!((was >> CRUSH) & 1u))
				crush.phase = 1.f;  // sample at once
			crush.process(ctl.shape(CRUSH), l, r);
		}
		if (ctl.active(FILTER))
			filter.process(ctl.st[FILTER].env, l, r);

		// DELAY
		if (ctl.active(DELAY) && !delay.awake)
			delay.wake();
		if (delay.awake)
			delay.process(ctl.shape(DELAY), l, r);

		if (ctl.active(EQ)) {
			if (!((was >> EQ) & 1u))
				eq.wake();
			eq.process(ctl.st[EQ].env, l, r);
		}

		was = ctl.mask;

		l = softClip(l, limitV);
		r = softClip(r, limitV);

		// Linear law: without any effect both sides are the same signal, MIX then changes nothing
		if (mix != p.mix) {
			mix += mixA * (p.mix - mix);
			if (std::fabs(p.mix - mix) < 1e-4f)
				mix = p.mix;
		}
		if (mix < 1.f) {
			l = dryL + mix * (l - dryL);
			r = dryR + mix * (r - dryR);
		}
	}
};

}  // namespace holdfx
