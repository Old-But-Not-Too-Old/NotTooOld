// Tape8Auto - automation of Tape 8: curves, and what the audio thread does with them. No dependency on
// Rack. Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
//
// A curve is a list of points joined by straight lines (steps for mute). Times are in beats, so that
// neither the tempo nor the sample rate moves them; values are knob travel, 0 to 1.
// Two points at the same time make a jump. No point: the knob decides.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tape8 {

enum AutoParam { AUTO_VOL, AUTO_PAN, AUTO_AUX1, AUTO_AUX2, AUTO_MUTE, AUTOS };
static const int AUTO_TRACKS = 32;  // TRACKS of Tape8Song.hpp

struct AutoPoint {
	double t = 0.0;
	float v = 0.f;
	AutoPoint() {}
	AutoPoint(double time, float value) : t(time), v(value) {}
	bool operator==(const AutoPoint& p) const { return t == p.t && v == p.v; }
};
typedef std::vector<AutoPoint> Curve;

// What lies under a clip, times counted from its start
struct AutoSeg {
	bool has = false;
	Curve c;
};

namespace curve {

inline bool before(const AutoPoint& p, double t) { return p.t < t; }
inline bool after(double t, const AutoPoint& p) { return t < p.t; }

// Value just after t (`right`) or just before it. The curve is not empty.
inline float at(const Curve& c, double t, bool mute, bool right = true) {
	const Curve::const_iterator it = right ? std::upper_bound(c.begin(), c.end(), t, after) : std::lower_bound(c.begin(), c.end(), t, before);
	if (it == c.begin())
		return c.front().v;
	const AutoPoint& a = *(it - 1);
	if (it == c.end() || mute)
		return a.v;
	const double d = it->t - a.t;
	return d <= 0.0 ? it->v : a.v + (it->v - a.v) * (float)((t - a.t) / d);
}
inline float at(const Curve& c, double t, bool mute, bool right, float manual) { return c.empty() ? manual : at(c, t, mute, right); }

inline void add(Curve& c, double t, float v) {
	if (c.empty() || std::fabs(c.back().t - t) > 1e-9 || std::fabs(c.back().v - v) > 1e-6f)
		c.push_back(AutoPoint(t, v));
}
// Removes the points at t that change nothing
inline void prune(Curve& c, double t) {
	for (size_t i = 0; i < c.size() && c.size() > 1;) {
		bool idle = false;
		if (std::fabs(c[i].t - t) < 1e-9) {
			if (i == 0) {
				idle = std::fabs(c[1].v - c[0].v) < 1e-6f;
			} else if (i + 1 == c.size()) {
				idle = std::fabs(c[i - 1].v - c[i].v) < 1e-6f;
			} else if (c[i - 1].t < c[i].t && c[i].t < c[i + 1].t) {
				const float k = (float)((c[i].t - c[i - 1].t) / (c[i + 1].t - c[i - 1].t));
				idle = std::fabs(c[i - 1].v + (c[i + 1].v - c[i - 1].v) * k - c[i].v) < 1e-5f;
			}
		}
		if (idle)
			c.erase(c.begin() + (std::ptrdiff_t)i);
		else
			++i;
	}
}

// Puts `seg` (absolute times, may be empty) in place of [a, b]. Nothing changes outside; without `resume`,
// what followed b is dropped and the last value stays. `manual`: value of a curve that does not exist yet.
inline Curve replace(const Curve& c, double a, double b, const Curve& seg, bool mute, float manual, bool resume = true) {
	if (c.empty() && seg.empty())
		return c;
	const float l = at(c, a, mute, false, manual), r = at(c, b, mute, true, manual);
	Curve out;
	if (mute) {  // always starts with the state at bar 1, then the changes only
		Curve all;
		all.push_back(AutoPoint(0.0, a > 0.0 ? at(c, 0.0, true, true, manual) : seg.empty() ? l : seg.front().v));
		for (const AutoPoint& p : c)
			if (p.t > 0.0 && p.t < a)
				all.push_back(p);
		all.insert(all.end(), seg.begin(), seg.end());
		if (resume) {
			all.push_back(AutoPoint(b, r));
			for (const AutoPoint& p : c)
				if (p.t > b)
					all.push_back(p);
		}
		for (const AutoPoint& p : all)
			if (out.empty() || p.v != out.back().v)
				out.push_back(p);
		if (out.size() == 1 && out[0].v == manual)
			out.clear();
		return out;
	}
	for (const AutoPoint& p : c)
		if (p.t < a - 1e-9)
			out.push_back(p);
	if (a > 1e-9 || seg.empty())
		add(out, a, l);
	for (const AutoPoint& p : seg)
		add(out, p.t, p.v);
	if (resume) {
		add(out, b, r);
		for (const AutoPoint& p : c)
			if (p.t > b + 1e-9)
				out.push_back(p);
	}
	prune(out, a);
	prune(out, b);
	return out;
}

inline AutoSeg extract(const Curve& c, double a, double b, bool mute) {
	AutoSeg s;
	s.has = !c.empty();
	if (!s.has)
		return s;
	s.c.push_back(AutoPoint(0.0, at(c, a, mute)));
	for (const AutoPoint& p : c)
		if (p.t > a + 1e-9 && p.t < b - 1e-9)
			s.c.push_back(AutoPoint(p.t - a, p.v));
	if (!mute)
		add(s.c, b - a, at(c, b, mute, false));
	return s;
}
inline Curve shifted(const Curve& c, double dt) {
	Curve o = c;
	for (AutoPoint& p : o)
		p.t += dt;
	return o;
}

// Simplifies the runs of points that `chosen` marks (empty: all of them). amount 0..1; the ends of a run stay.
inline Curve thin(const Curve& c, float tol);
inline Curve simplify(const Curve& c, const std::vector<char>& chosen, float amount) {
	if (amount <= 0.f)
		return c;
	const float tol = 0.003f + 0.3f * amount * amount;
	Curve o;
	for (size_t i = 0; i < c.size();) {
		size_t e = i;
		while (e < c.size() && (chosen.empty() || chosen[e]))
			++e;
		if (e == i) {
			o.push_back(c[i++]);
			continue;
		}
		const Curve run = thin(Curve(c.begin() + (std::ptrdiff_t)i, c.begin() + (std::ptrdiff_t)e), tol);
		o.insert(o.end(), run.begin(), run.end());
		i = e;
	}
	return o;
}

// Fewest points that stay within `tol` of a gesture (Douglas-Peucker, on the value)
inline Curve thin(const Curve& c, float tol) {
	if (c.size() < 3)
		return c;
	std::vector<char> keep(c.size(), 0);
	keep.front() = keep.back() = 1;
	std::vector<std::pair<size_t, size_t>> todo(1, std::make_pair((size_t)0, c.size() - 1));
	while (!todo.empty()) {
		const size_t a = todo.back().first, b = todo.back().second;
		todo.pop_back();
		float worst = tol;
		size_t w = 0;
		const double d = c[b].t - c[a].t;
		for (size_t i = a + 1; i < b; ++i) {
			const float k = d > 0.0 ? (float)((c[i].t - c[a].t) / d) : 0.f;
			const float e = std::fabs(c[a].v + (c[b].v - c[a].v) * k - c[i].v);
			if (e > worst) {
				worst = e;
				w = i;
			}
		}
		if (w) {
			keep[w] = 1;
			todo.push_back(std::make_pair(a, w));
			todo.push_back(std::make_pair(w, b));
		}
	}
	Curve o;
	for (size_t i = 0; i < c.size(); ++i)
		if (keep[i])
			o.push_back(c[i]);
	return o;
}

// A gesture recorded over [a, b]: the old curve resumes if it had something left to say
inline Curve write(const Curve& c, const Curve& gesture, float manual, float tol = 0.005f) {
	const double a = gesture.front().t, b = gesture.back().t;
	const bool more = !c.empty() && c.back().t > b + 1e-9;
	return replace(c, a, b, tol > 0.f ? thin(gesture, tol) : gesture, false, manual, more);
}
// Mute or not from t to the next change
inline Curve writeMute(const Curve& c, double t, float v, float manual) {
	const Curve::const_iterator next = std::upper_bound(c.begin(), c.end(), t, after);
	Curve o = replace(c, t, next == c.end() ? t : next->t, Curve(1, AutoPoint(t, v)), true, manual, next != c.end());
	// The next change says the same thing now, but is kept: a second press before it must stop there,
	// not wipe the passage that follows
	if (next != c.end() && next->v == v)
		o.insert(std::upper_bound(o.begin(), o.end(), next->t, after), *next);
	return o;
}

}  // namespace curve

// ------------------------------------------------------------------ audio thread
// A pattern of the sequencers starts here (PATTERN output): in sixteenth notes, so it follows the tempo
struct Mark {
	int at = 0, pattern = 1;  // pattern: 1 to 8
	Mark() {}
	Mark(int a, int p) : at(a), pattern(p) {}
	bool operator==(const Mark& m) const { return at == m.at && pattern == m.pattern; }
};
static const int PATTERNS = 8;

// The curves as the audio thread sees them: never changed once handed over
struct AutoSet {
	Curve c[AUTO_TRACKS][AUTOS];
	uint32_t written = 0;  // gestures already in it
	// Where each track has clips (samples, in order): an armed track is heard in between
	std::vector<std::pair<int64_t, int64_t>> busy[AUTO_TRACKS];
	std::vector<Mark> marks;

	bool clipAt(int t, int64_t pos) const {
		const std::vector<std::pair<int64_t, int64_t>>& v = busy[t];
		size_t a = 0, b = v.size();  // first span that ends after pos
		while (a < b) {
			const size_t m = (a + b) / 2;
			if (v[m].second <= pos)
				a = m + 1;
			else
				b = m;
		}
		return a < v.size() && v[a].first <= pos;
	}
};

struct AutoEvent {
	enum Kind { BEGIN, POINT, END, MUTE, TAKE } kind;  // TAKE: begins like BEGIN, its points are already thinned
	uint8_t track, param;
	double t;
	float v, old;  // old: value before the gesture, for a curve that does not exist yet
};

// One writer, one reader
class AutoRing {
public:
	AutoRing() : q(SIZE) {}
	uint32_t space() const { return SIZE - (w.load(std::memory_order_relaxed) - r.load(std::memory_order_acquire)); }
	bool push(const AutoEvent& e) {
		if (!space())
			return false;
		const uint32_t i = w.load(std::memory_order_relaxed);
		q[i & (SIZE - 1)] = e;
		w.store(i + 1, std::memory_order_release);
		return true;
	}
	bool pop(AutoEvent& e) {
		const uint32_t i = r.load(std::memory_order_relaxed);
		if (i == w.load(std::memory_order_acquire))
			return false;
		e = q[i & (SIZE - 1)];
		r.store(i + 1, std::memory_order_release);
		return true;
	}

private:
	static const uint32_t SIZE = 1u << 14;
	std::vector<AutoEvent> q;
	std::atomic<uint32_t> w{0}, r{0};
};

// One knob or mute button, as it is at a control step
struct AutoInput {
	float param = 0.f;    // 0..1
	bool held = false;    // by the mouse
	bool quiet = false;   // the GUI is putting it somewhere: not a gesture
	uint32_t moves = 0;   // number of times it did
	uint32_t presses = 0; // mute only: clicks on the button of an automated track
	bool taking = false;  // Tape 8 CV: `take` is written instead of the knob
	float take = 0.f;
};

// Chooses between knob and curve, and turns what the user does into events. The knobs themselves are
// never written: MIDI-Map sets them all the time, and would fight with the curve.
class AutoPlayer {
public:
	AutoRing events;
	std::atomic<bool> resync{true};      // the knobs were all set by something else: no gesture
	std::atomic<bool> untilStop{false};  // a gesture without a mouse lasts until STOP, not 0.5 s

	struct Clock {
		double beat = 0.0, step = 0.0;  // position; beats per control step
		double seconds = 0.0;           // per control step
		bool roll = false, write = false;
	};

	void run(const AutoSet& set, const Clock& k, const AutoInput in[][AUTOS], float out[][AUTOS], int tracks = AUTO_TRACKS) {
		if (resync.exchange(false))
			for (int t = 0; t < tracks; ++t)
				for (int p = 0; p < AUTOS; ++p) {
					Lane& l = lane[t][p];
					l.m = p == AUTO_MUTE ? (in[t][p].param > 0.5f ? 1.f : 0.f) : in[t][p].param;
					l.moves = in[t][p].moves;
					l.presses = in[t][p].presses;
				}
		const bool jump = k.roll && rolled && std::fabs(k.beat - lastBeat - k.step) > 1.5 * k.step;
		for (int t = 0; t < tracks; ++t)
			for (int p = 0; p < AUTOS; ++p) {
				Lane& l = lane[t][p];
				if (l.wait && (int32_t)(set.written - l.ack) >= 0)
					l.wait = false;
				if (p == AUTO_MUTE)
					out[t][p] = mute(l, t, set.c[t][p], k, in[t][p]);
				else
					out[t][p] = knob(l, t, p, set.c[t][p], k, in[t][p], jump);
				l.out = out[t][p];
			}
		rolled = k.roll;
		lastBeat = k.beat;
	}
	bool writing(int t, int p) const { return lane[t][p].writing; }
	bool taking(int t, int p) const { return lane[t][p].taking; }
	bool touched(int t, int p) const { return lane[t][p].touch; }  // the hand is heard, not the curve
	// Moves `v` as the knob goes from m to p: no jump, and both reach the end together
	static float follow(float v, float m, float p) {
		const float d = p - m;
		if (d > 0.f)
			return 1.f - m < 1e-4f ? 1.f : std::min(1.f, v + d * (1.f - v) / (1.f - m));
		return m < 1e-4f ? 0.f : std::max(0.f, v + d * v / m);
	}

private:
	struct Lane {
		float m = 0.f, v = 0.f, out = 0.f;  // knob as last seen; value of the gesture; what was heard
		uint32_t moves = 0, presses = 0;
		bool held = false, touch = false, moved = false, writing = false;
		bool wait = false;                  // written, not yet in the curve
		uint32_t ack = 0;
		double idle = 0.0, pressTime = 0.0, pressBeat = 0.0;
		float pressValue = 0.f, base = 0.f;
		double sentT = 0.0, seenT = 0.0;    // last point sent, last step
		float sentV = 0.f;
		bool taking = false;                // sent: the anchor; lo, hi: slopes from it that pass near all that followed
		float lo = 0.f, hi = 0.f;
	};
	Lane lane[AUTO_TRACKS][AUTOS];
	bool rolled = false;
	double lastBeat = 0.0;
	uint32_t count = 0;

	void send(AutoEvent::Kind kind, int t, int p, double beat, float v, float old = 0.f) {
		AutoEvent e;
		e.kind = kind;
		e.track = (uint8_t)t;
		e.param = (uint8_t)p;
		e.t = beat;
		e.v = v;
		e.old = old;
		if (kind == AutoEvent::POINT && events.space() < 256)
			return;  // the disk thread is stuck: a coarser curve, but its end is kept
		const bool ok = events.push(e);
		if (ok && (kind == AutoEvent::END || kind == AutoEvent::MUTE)) {
			lane[t][p].ack = ++count;
			lane[t][p].wait = true;
		}
	}
	// a jump comes from the loop or from the ruler, nearly always on a beat
	static double onBeat(double b, double step) {
		const double r = std::floor(b + 0.5);
		return std::fabs(b - r) < 2.0 * step ? r : b;
	}
	// from `beat`, possibly some time ago: `seen` is the last step, the knob was still until then
	void begin(Lane& l, int t, int p, double beat, float v, double seen) {
		l.writing = true;
		l.sentT = beat;
		l.seenT = std::max(beat, seen);
		l.sentV = v;
		send(AutoEvent::BEGIN, t, p, beat, v, v);
	}
	void point(Lane& l, int t, int p, double beat, float v) {
		if (v != l.sentV && beat > l.sentT) {
			if (l.seenT > l.sentT)
				send(AutoEvent::POINT, t, p, l.seenT, l.sentV);  // it was still until now
			send(AutoEvent::POINT, t, p, beat, v);
			l.sentT = beat;
			l.sentV = v;
		}
		l.seenT = beat;
	}
	void end(Lane& l, int t, int p, double beat) {
		l.writing = false;
		send(AutoEvent::END, t, p, std::max(beat, l.sentT), l.v);
	}

	// A voltage written as it comes, for as long as `write`, `roll` and `taking` last. A point is sent only when
	// a straight line from the one before would be wrong by more than TAKE_TOL: a slow LFO costs little.
	static constexpr float TAKE_TOL = 0.0045f;
	void takeFrom(Lane& l, double beat, float v) {
		l.sentT = l.seenT = beat;
		l.sentV = l.v = v;
		l.lo = -INFINITY;
		l.hi = INFINITY;
	}
	void takeBegin(Lane& l, int t, int p, double beat, float v) {
		l.writing = true;
		takeFrom(l, beat, v);
		send(AutoEvent::TAKE, t, p, beat, v, l.out);
	}
	void takeEnd(Lane& l, int t, int p, double beat) {
		if (l.seenT > l.sentT)
			send(AutoEvent::POINT, t, p, l.seenT, l.v);
		end(l, t, p, std::max(beat, l.seenT));
	}
	float take(Lane& l, int t, int p, const Clock& k, const AutoInput& in, bool jump) {
		const bool want = in.taking && k.roll && k.write;
		if (!l.taking) {
			if (l.writing)  // the knob was being written
				end(l, t, p, k.beat);
			l.touch = l.moved = false;
			l.idle = 0.0;
			l.taking = true;
			// from where the head was when PLAY was pressed
			const bool start = !rolled && k.beat >= lastBeat && k.beat - lastBeat < 3.0 * k.step;
			takeBegin(l, t, p, start ? onBeat(lastBeat, k.step) : k.beat, in.take);
		} else if (!want) {
			takeEnd(l, t, p, k.roll && !jump ? k.beat : lastBeat);
			l.taking = false;
		} else if (jump) {
			takeEnd(l, t, p, onBeat(lastBeat + k.step, k.step));
			takeBegin(l, t, p, onBeat(k.beat, k.step), in.take);
		} else if (k.beat > l.seenT) {
			for (int again = 0; again < 2; ++again) {
				const float d = (float)(k.beat - l.sentT), slope = (in.take - l.sentV) / d;
				l.lo = std::max(l.lo, (in.take - TAKE_TOL - l.sentV) / d);
				l.hi = std::min(l.hi, (in.take + TAKE_TOL - l.sentV) / d);
				if ((slope >= l.lo && slope <= l.hi) || l.seenT <= l.sentT)
					break;
				send(AutoEvent::POINT, t, p, l.seenT, l.v);
				takeFrom(l, l.seenT, l.v);
			}
			l.seenT = k.beat;
			l.v = in.take;
		}
		l.m = in.param;  // the knob is not a gesture meanwhile
		l.moves = in.moves;
		l.held = in.held;
		return l.v;
	}

	float knob(Lane& l, int t, int p, const Curve& c, const Clock& k, const AutoInput& in, bool jump) {
		if (l.taking || (in.taking && k.roll && k.write))
			return take(l, t, p, k, in, jump);
		const bool special = !c.empty() || (k.write && k.roll) || l.wait || l.touch;
		const bool quiet = in.quiet || in.moves != l.moves;
		l.moves = in.moves;
		if (!special) {
			l.m = l.v = in.param;
			l.held = false;
			return in.param;
		}
		// ---- hands
		if (in.held && !l.held) {
			if (!l.touch) {
				l.touch = true;
				l.moved = false;
				l.v = l.out;
			}
			l.pressTime = 0.0;
			l.pressBeat = k.beat;
			l.pressValue = l.v;
		}
		if (quiet) {
			l.m = in.param;
		} else if (std::fabs(in.param - l.m) > 5e-4f || (in.param != l.m && (in.param == 0.f || in.param == 1.f))) {
			if (!l.touch) {
				l.touch = true;
				l.v = l.out;
				l.pressBeat = k.beat;
				l.pressValue = l.v;
			}
			l.v = follow(l.v, l.m, in.param);
			l.m = in.param;
			l.moved = true;
			l.idle = 0.0;
		} else {
			l.idle += k.seconds;
		}
		l.pressTime += k.seconds;
		const bool stopped = rolled && !k.roll;
		const bool wasHeld = l.held;
		l.held = in.held;
		if (l.touch) {
			bool done = false;
			if (!in.held)
				done = wasHeld || stopped || (l.idle > 0.5 && !(untilStop.load(std::memory_order_relaxed) && k.roll && k.write));
			if (l.writing && jump) {
				end(l, t, p, onBeat(lastBeat + k.step, k.step));
				if (!done)
					begin(l, t, p, onBeat(k.beat, k.step), l.v, 0.0);
			}
			if (jump) {
				l.pressBeat = onBeat(k.beat, k.step);
				l.pressValue = l.v;
			}
			const bool want = k.roll && k.write && !done && (l.moved || l.pressTime > 0.3);
			if (l.writing && !want)
				end(l, t, p, k.roll ? k.beat : lastBeat);
			else if (!l.writing && want)
				begin(l, t, p, std::min(l.pressBeat, k.beat), l.pressValue, k.beat - k.step);
			if (l.writing)
				point(l, t, p, k.beat, l.v);
			if (!k.roll)
				l.pressBeat = k.beat;
			if (done) {
				l.touch = l.moved = false;
				l.idle = 0.0;
			}
			if (l.touch)
				return l.v;
		}
		if (l.wait)
			return l.v;
		if (c.empty())
			return l.v = in.param;
		return curve::at(c, k.beat, false);
	}

	float mute(Lane& l, int t, const Curve& c, const Clock& k, const AutoInput& in) {
		const float knobbed = in.param > 0.5f ? 1.f : 0.f;
		const bool special = !c.empty() || (k.write && k.roll) || l.wait || l.touch;
		bool press = in.presses != l.presses;
		l.presses = in.presses;
		if (!special) {
			l.m = knobbed;
			return knobbed;
		}
		press = press || knobbed != l.m;
		l.m = knobbed;
		const float played = curve::at(c, k.beat, true, true, knobbed);
		if (press) {
			l.v = l.out > 0.5f ? 0.f : 1.f;
			l.base = played;
			l.touch = true;
			if (k.write && k.roll) {
				l.touch = false;
				send(AutoEvent::MUTE, t, AUTO_MUTE, k.beat, l.v, l.out);
			}
		}
		if (l.touch && (played != l.base || c.empty() || (rolled && !k.roll)))
			l.touch = false;  // not written: until the curve changes
		return l.touch || l.wait ? l.v : played;
	}
};

}  // namespace tape8
