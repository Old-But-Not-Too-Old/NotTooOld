// Tape8Mix - the mixer of Tape 8: volume, pan, mute, solo, two stereo sends and returns, master.
// No dependency on Rack. Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
//
// track -> mute, solo -> volume -> pan -> master
//                    |-> send (PRE)   |-> send (POST, default)
// A row that holds a group is fed by its 8 tracks, mixed the same way: tracks -> sum() -> row -> master.
// Their sends go straight to the effects, but follow the volume and mute of the row.
#pragma once
#include "Tape8Song.hpp"

namespace tape8 {

static const int MIX_BLOCK = 32;  // samples between two calls of control()

// A gain that glides: ~5 ms smoothing, straight line between two control ticks
struct Glide {
	float v = 0.f, step = 0.f, goal = 0.f;
	void set(float target, float k) {
		v = goal;
		goal += (target - goal) * k;
		if (std::fabs(target - goal) < 1e-5f)
			goal = target;
		step = (goal - v) * (1.f / MIX_BLOCK);
	}
	float next() { return v += step; }
	void jump(float x) {
		v = goal = x;
		step = 0.f;
	}
};

struct Mixer {
	struct Strip {
		float vol = 1.f, pan = 0.f;  // gain; -1..1
		float aux[2] = {0.f, 0.f};   // gain
		bool mute = false, solo = false;
		float on = 1.f;              // 0: muted, by itself or by a solo
		Glide mainL, mainR, sendL[2], sendR[2];
		float panKnown = -9.f, pl = 1.f, pr = 1.f;
	} strip[TRACKS];
	int group[ROWS] = {-1, -1, -1, -1, -1, -1, -1, -1};  // of each row
	float retGain[2] = {1.f, 1.f}, masterGain = 1.f;
	bool pre[2] = {false, false};
	Glide ret[2], master;
	float send[2][2] = {}, out[2] = {};
	float bus[2] = {};  // before MASTER, without the metronome: what a track records when nothing is patched to it

	// One law for mono and stereo tracks: constant power, 0 dB in the middle, +3 dB on one side at the
	// end. It pans a mono track and works as a balance on a stereo one.
	static void panGains(float p, float& l, float& r) {
		const float a = (p + 1.f) * 0.78539816f;
		l = p >= 1.f ? 0.f : 1.41421356f * std::cos(a);
		r = p <= -1.f ? 0.f : 1.41421356f * std::sin(a);
		if (p == 0.f)
			l = r = 1.f;
	}

	// Tracks that share their solos. `row`: the one they are mixed into
	void strips(int first, int n, float k, const Strip* row) {
		bool solo = false;
		for (int t = first; t < first + n; ++t)
			solo = solo || strip[t].solo;
		for (int t = first; t < first + n; ++t) {
			Strip& s = strip[t];
			if (s.pan != s.panKnown) {
				s.panKnown = s.pan;
				panGains(s.pan, s.pl, s.pr);
			}
			s.on = s.mute || (solo && !s.solo) ? 0.f : 1.f;
			s.mainL.set(s.on * s.vol * s.pl, k);
			s.mainR.set(s.on * s.vol * s.pr, k);
			const float on = s.on * (row ? row->on : 1.f), vol = s.vol * (row ? row->vol : 1.f);
			for (int i = 0; i < 2; ++i) {
				const float g = on * s.aux[i] * (pre[i] ? 1.f : vol);
				s.sendL[i].set(g * s.pl, k);
				s.sendR[i].set(g * s.pr, k);
			}
		}
	}

	void control(float sampleRate, bool first = false) {
		const float k = first ? 1.f : 1.f - std::exp(-MIX_BLOCK / (0.005f * sampleRate));
		strips(0, ROWS, k, nullptr);
		for (int r = 0; r < ROWS; ++r)
			if (group[r] >= 0)
				strips(firstOf(group[r]), GROUP_TRACKS, k, &strip[r]);
		for (int i = 0; i < 2; ++i)
			ret[i].set(retGain[i], k);
		master.set(masterGain, k);
	}

	// Volts. First of all: the rows that hold a group receive the mix of its tracks.
	void sum(float* l, float* r) {
		for (int row = 0; row < ROWS; ++row) {
			if (group[row] < 0)
				continue;
			float a = 0.f, b = 0.f;
			for (int t = firstOf(group[row]), end = t + GROUP_TRACKS; t < end; ++t) {
				a += l[t] * strip[t].mainL.next();
				b += r[t] * strip[t].mainR.next();
			}
			l[row] = a;
			r[row] = b;
		}
	}
	// Volts. `click` joins the master only.
	void process(const float* l, const float* r, const float returns[2][2], float click) {
		float ml = 0.f, mr = 0.f;
		float a[2][2] = {};
		for (int t = 0; t < ROWS; ++t) {
			Strip& s = strip[t];
			ml += l[t] * s.mainL.next();
			mr += r[t] * s.mainR.next();
			for (int i = 0; i < 2; ++i) {
				a[i][0] += l[t] * s.sendL[i].next();
				a[i][1] += r[t] * s.sendR[i].next();
			}
			if (group[t] < 0)
				continue;
			for (int u = firstOf(group[t]), end = u + GROUP_TRACKS; u < end; ++u)
				for (int i = 0; i < 2; ++i) {
					a[i][0] += l[u] * strip[u].sendL[i].next();
					a[i][1] += r[u] * strip[u].sendR[i].next();
				}
		}
		for (int i = 0; i < 2; ++i) {
			const float g = ret[i].next();
			ml += returns[i][0] * g;
			mr += returns[i][1] * g;
			send[i][0] = a[i][0];
			send[i][1] = a[i][1];
		}
		const float g = master.next();
		bus[0] = ml;
		bus[1] = mr;
		out[0] = (ml + click) * g;
		out[1] = (mr + click) * g;
	}
};

}  // namespace tape8
