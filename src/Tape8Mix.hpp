// Tape8Mix - the mixer of Tape 8: volume, pan, mute, solo, two stereo sends and returns, master.
// No dependency on Rack. Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
//
// track -> mute, solo -> volume -> pan -> master
//                    |-> send (PRE)   |-> send (POST, default)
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
		Glide mainL, mainR, sendL[2], sendR[2];
		float panKnown = -9.f, pl = 1.f, pr = 1.f;
	} strip[TRACKS];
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

	void control(float sampleRate, bool first = false) {
		const float k = first ? 1.f : 1.f - std::exp(-MIX_BLOCK / (0.005f * sampleRate));
		bool solo = false;
		for (const Strip& s : strip)
			solo = solo || s.solo;
		for (Strip& s : strip) {
			if (s.pan != s.panKnown) {
				s.panKnown = s.pan;
				panGains(s.pan, s.pl, s.pr);
			}
			const float on = s.mute || (solo && !s.solo) ? 0.f : 1.f;
			s.mainL.set(on * s.vol * s.pl, k);
			s.mainR.set(on * s.vol * s.pr, k);
			for (int i = 0; i < 2; ++i) {
				const float g = on * s.aux[i] * (pre[i] ? 1.f : s.vol);
				s.sendL[i].set(g * s.pl, k);
				s.sendR[i].set(g * s.pr, k);
			}
		}
		for (int i = 0; i < 2; ++i)
			ret[i].set(retGain[i], k);
		master.set(masterGain, k);
	}

	// Volts. `click` joins the master only.
	void process(const float* l, const float* r, const float returns[2][2], float click) {
		float ml = 0.f, mr = 0.f;
		float a[2][2] = {};
		for (int t = 0; t < TRACKS; ++t) {
			Strip& s = strip[t];
			ml += l[t] * s.mainL.next();
			mr += r[t] * s.mainR.next();
			for (int i = 0; i < 2; ++i) {
				a[i][0] += l[t] * s.sendL[i].next();
				a[i][1] += r[t] * s.sendR[i].next();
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
