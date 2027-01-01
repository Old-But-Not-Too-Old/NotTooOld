// Tape8CVCore - ranges, names, playing of the curves and output values of Tape 8 CV. No dependency on Rack.
// Tested by tests/Tape8CV_test.cpp.
// License: GPL-3.0-or-later
#pragma once
#include "Tape8Auto.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace tape8cv {

static const int ROWS = 8, CVS = 4, LANES = ROWS * CVS;

// ------------------------------------------------------------------ ranges; the numbers are in the patches
enum Range { R_10V, R_5V, R_1V, R_BI5V, R_BI1V, R_GATE, RANGES };
inline const char* rangeText(int r) {
	static const char* const names[RANGES] = {"0-10 V", "0-5 V", "0-1 V", "+/-5 V", "+/-1 V", "GATE"};
	return names[r < 0 || r >= RANGES ? 0 : r];
}
inline bool bipolar(int r) { return r == R_BI5V || r == R_BI1V; }
inline float top(int r) { return r == R_5V || r == R_BI5V ? 5.f : r == R_1V || r == R_BI1V ? 1.f : 10.f; }
inline float home(int r) { return bipolar(r) ? 0.5f : 0.f; }  // 0 V
// Travel of the knob, 0 to 1, and volts
inline float volts(int r, float v) {
	v = std::min(1.f, std::max(0.f, v));
	return r == R_GATE ? (v > 0.5f ? 10.f : 0.f) : bipolar(r) ? (2.f * v - 1.f) * top(r) : v * top(r);
}
inline float travel(int r, float volt) {
	const float v = r == R_GATE ? (volt > 1.f ? 1.f : 0.f) : bipolar(r) ? 0.5f * (volt / top(r) + 1.f) : volt / top(r);
	return std::min(1.f, std::max(0.f, v));
}
inline std::string voltText(float volt, int decimals) {
	const float unit = decimals == 2 ? 0.005f : 0.05f;
	char t[24];
	std::snprintf(t, sizeof(t), "%.*f V", decimals, std::fabs(volt) < unit ? 0.f : volt);
	return t;
}
// What the user typed; false if it is not a number
inline bool parse(int r, const std::string& s, float& v) {
	const char* b = s.c_str();
	char* end = nullptr;
	const float x = std::strtof(b, &end);
	if (end == b || !std::isfinite(x))
		return false;
	v = travel(r, x);
	return true;
}

// ------------------------------------------------------------------ names
// At most `n` characters (not bytes), without a space at the end
inline std::string shorten(const std::string& s, int n) {
	size_t i = 0;
	for (int k = 0; i < s.size() && k < n; ++k)
		do
			++i;
		while (i < s.size() && ((unsigned char)s[i] & 0xc0) == 0x80);
	while (i > 0 && s[i - 1] == ' ')
		--i;
	return s.substr(0, i);
}
// Name of a CV after the input it goes to (in capitals): "CUTOFF FREQUENCY CV" says no more than "CUTOFF FREQUENCY"
inline std::string fromPort(std::string s) {
	static const char* const ends[] = {" INPUT", " CV", " MODULATION", " MOD", " AMOUNT"};
	for (bool again = true; again;) {
		again = false;
		while (!s.empty() && s.back() == ' ')
			s.pop_back();
		for (const char* e : ends) {
			const std::string x = e;
			if (s.size() > x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0) {
				s.resize(s.size() - x.size());
				again = true;
			}
		}
	}
	const size_t f = s.find("FREQUENCY");  // too long for the screen
	if (f != std::string::npos)
		s.replace(f, 9, "FREQ");
	return s;
}

// ------------------------------------------------------------------ outputs
// One output: reaches a new value in about 5 ms, without steps; a gate at once.
struct Out {
	float now = 0.f, step = 0.f;
	bool fresh = true;  // the first value is there at once

	// Every `frames` samples
	void aim(float volt, bool gate, int frames, float sampleRate) {
		if (fresh || gate || std::fabs(volt - now) < 1e-4f) {
			now = volt;
			step = 0.f;
			fresh = false;
			return;
		}
		const float k = 1.f - std::exp(-(float)frames / (0.0015f * sampleRate));
		step = (volt - now) * k / (float)frames;
	}
	// The same, but there exactly when the next call comes: a curve is drawn with straight lines
	void line(float volt, int frames) {
		step = fresh ? 0.f : (volt - now) / (float)frames;
		if (fresh)
			now = volt;
		fresh = false;
	}
	float next() { return now += step; }
};

// ------------------------------------------------------------------ gates
// A gate is an ordinary curve, high above one half: its passages are made of jumps, and another range keeps its shape.
typedef std::vector<std::pair<double, double>> Spans;
inline Spans highs(const tape8::Curve& c, double from, double to) {
	Spans out;
	if (c.empty())
		return out;
	auto emit = [&](double a, double b) {
		a = std::max(a, from);
		b = std::min(b, to);
		if (b > a)
			out.push_back(std::make_pair(a, b));
	};
	bool high = c[0].v > 0.5f;
	double since = from;
	for (size_t i = 1; i < c.size(); ++i) {
		const tape8::AutoPoint &p = c[i - 1], &q = c[i];
		if ((q.v > 0.5f) == high)
			continue;
		const double t = p.t + (q.t - p.t) * (double)((0.5f - p.v) / (q.v - p.v));
		if (high)
			emit(since, t);
		since = t;
		high = !high;
	}
	if (high)
		emit(since, to);
	return out;
}
// Puts the gate up (v = 1) or down (0) over [a, b]
inline tape8::Curve gate(const tape8::Curve& c, double a, double b, float v, float manual) {
	tape8::Curve seg;
	seg.push_back(tape8::AutoPoint(a, v));
	seg.push_back(tape8::AutoPoint(b, v));
	tape8::Curve o = tape8::curve::replace(c, a, b, seg, false, manual > 0.5f ? 1.f : 0.f);
	if (o.size() == 1 && (o[0].v > 0.5f) == (manual > 0.5f))
		o.clear();  // nothing left: the knob says the same
	return o;
}
// Nothing more happens over [a, b]: a straight line between its ends, a gate stays as it was
inline tape8::Curve cleared(const tape8::Curve& c, double a, double b, int range) {
	if (c.empty() || b <= a)
		return c;
	if (range == R_GATE)
		return gate(c, a, b, tape8::curve::at(c, a, false, false) > 0.5f ? 1.f : 0.f, -1.f);
	return tape8::curve::replace(c, a, b, tape8::Curve(), false, 0.f);
}

// ------------------------------------------------------------------ copy and paste
// Passages of several curves: what COPY keeps
struct Passage {
	struct Item {
		int row, cv;  // row: counted from the first one of the zone
		tape8::AutoSeg seg;
	};
	double length = 0.0;
	int from = 0;     // row it was taken from
	std::vector<Item> items;
};
// Puts a passage in place of [at, at + length]; nothing changes outside
inline tape8::Curve pasted(const tape8::Curve& c, double at, double length, const tape8::AutoSeg& seg, float manual) {
	return tape8::curve::replace(c, at, at + length, tape8::curve::shifted(seg.c, at), false, manual);
}

// CVs that the cable on IN goes to: the four of a polyphonic one, or the one chosen for a mono cable
inline bool takes(int channels, int to, int cvIndex) { return channels > 1 ? cvIndex < channels : channels == 1 && cvIndex == to; }

// ------------------------------------------------------------------ audio thread
// Knobs and curves to voltages. The GUI thread hands the curves over as a whole, without a lock.
// The tracks and CVs take the place of the tracks and knobs of Tape 8 (the fifth one, mute, is not used).
class Player {
public:
	tape8::AutoPlayer autos;

	Player() : set(new tape8::AutoSet) {}
	~Player() {
		delete set;
		delete fresh.load();
		delete old.load();
	}
	Player(const Player&) = delete;
	Player& operator=(const Player&) = delete;

	// GUI thread
	void give(const tape8::Curve* c) {
		tape8::AutoSet* n = new tape8::AutoSet;
		n->written = written;
		for (int i = 0; i < LANES; ++i)
			n->c[i / CVS][i % CVS] = c[i];
		delete fresh.exchange(n, std::memory_order_acq_rel);  // one that was never taken
		sweep();
	}
	void sweep() { delete old.exchange(nullptr, std::memory_order_acq_rel); }
	// What the knobs and the inputs have written since the last call: curve after curve, `c` being what they are now.
	// True if at least one is finished: the curves must then be given, even if they are the same.
	bool collect(const tape8::Curve* c, std::vector<std::pair<int, tape8::Curve>>& done) {
		tape8::AutoEvent e;
		bool any = false;
		while (autos.events.pop(e)) {
			const int lane = e.track * CVS + e.param;
			if (lane >= LANES || e.param >= CVS)
				continue;
			Gesture& g = gesture[lane];
			if (e.kind == tape8::AutoEvent::BEGIN || e.kind == tape8::AutoEvent::TAKE) {
				g.on = true;
				g.take = e.kind == tape8::AutoEvent::TAKE;
				g.old = e.old;
				g.c.assign(1, tape8::AutoPoint(e.t, e.v));
				continue;
			}
			if (g.on)
				g.c.push_back(tape8::AutoPoint(e.t, e.v));
			if (e.kind != tape8::AutoEvent::END)
				continue;
			++written;
			any = true;
			if (!g.on)
				continue;
			g.on = false;
			size_t i = 0;
			while (i < done.size() && done[i].first != lane)
				++i;
			if (i == done.size())
				done.push_back(std::make_pair(lane, c[lane]));
			done[i].second = tape8::curve::write(done[i].second, g.c, g.old, g.take ? 0.f : 0.005f);
			tape8::Curve().swap(g.c);
		}
		return any;
	}
	void forget() {  // the curves have been replaced as a whole
		for (Gesture& g : gesture)
			g.on = false;
	}

	// Every `frames` samples
	struct Place {
		double beat = 0.0, bpm = 120.0;
		bool roll = false, write = false;
	};
	void step(const Place& at, const tape8::AutoInput in[][tape8::AUTOS], const int* range, int frames, float sampleRate) {
		if (!old.load(std::memory_order_acquire))
			if (tape8::AutoSet* n = fresh.exchange(nullptr, std::memory_order_acq_rel)) {
				old.store(set, std::memory_order_release);
				set = n;
			}
		tape8::AutoPlayer::Clock k;
		k.beat = at.beat;
		k.seconds = frames / sampleRate;
		k.step = k.seconds * at.bpm / 60.0;
		k.roll = at.roll;
		k.write = at.write;
		autos.run(*set, k, in, now, ROWS);
		for (int i = 0; i < LANES; ++i) {
			const int t = i / CVS, c = i % CVS, r = range[i];
			const float v = volts(r, now[t][c]);
			if (r == R_GATE || (!autos.taking(t, c) && (set->c[t][c].empty() || autos.touched(t, c))))
				out[i].aim(v, r == R_GATE, frames, sampleRate);
			else
				out[i].line(v, frames);
		}
	}
	float next(int lane) { return out[lane].next(); }
	float value(int lane) const { return now[lane / CVS][lane % CVS]; }  // 0 to 1

private:
	struct Gesture {
		bool on = false, take = false;
		float old = 0.f;
		tape8::Curve c;
	} gesture[LANES];       // GUI thread
	uint32_t written = 0;   // GUI thread: gestures finished
	tape8::AutoSet* set;
	std::atomic<tape8::AutoSet*> fresh{nullptr}, old{nullptr};
	float now[ROWS][tape8::AUTOS] = {};
	Out out[LANES];
};

}  // namespace tape8cv
