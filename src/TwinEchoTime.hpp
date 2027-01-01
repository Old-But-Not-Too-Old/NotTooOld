// Twin Echo - note divisions, LINK / RATIO. Pure C++11, no Rack dependency.
// License: GPL-3.0-or-later (see LICENSE). Spec: docs/Specs/TwinEcho_Specs.md
#pragma once
#include <cmath>

namespace twinecho {

static const int NUM_DIVS = 14;
static const int NUM_RATIOS = 7;
static const float MAX_TIME = 4.f; // seconds per line, before the heads (x1, x2, x3)

// Sorted by length, in quarter notes
inline float divBeats(int i) {
	static const float b[NUM_DIVS] = {1.f / 8, 1.f / 6, 1.f / 4, 1.f / 3, 3.f / 8, 1.f / 2, 2.f / 3,
	                                  3.f / 4, 1.f, 4.f / 3, 3.f / 2, 2.f, 3.f, 4.f};
	return b[i < 0 ? 0 : i >= NUM_DIVS ? NUM_DIVS - 1 : i];
}
inline const char* divName(int i) {
	static const char* const n[NUM_DIVS] = {"1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T",
	                                        "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/2D", "1/1"};
	return n[i < 0 ? 0 : i >= NUM_DIVS ? NUM_DIVS - 1 : i];
}
inline float ratioValue(int i) {
	static const float r[NUM_RATIOS] = {1.f / 2, 2.f / 3, 3.f / 4, 1.f, 4.f / 3, 3.f / 2, 2.f};
	return r[i < 0 ? 0 : i >= NUM_RATIOS ? NUM_RATIOS - 1 : i];
}
inline const char* ratioName(int i) {
	static const char* const n[NUM_RATIOS] = {"1:2", "2:3", "3:4", "1:1", "4:3", "3:2", "2:1"};
	return n[i < 0 ? 0 : i >= NUM_RATIOS ? NUM_RATIOS - 1 : i];
}
// Too long for the tape: halved until it fits, so that it stays in rhythm
inline float fitTime(float s) {
	while (s > MAX_TIME)
		s *= 0.5f;
	return s;
}
inline float divSeconds(int div, float bpm) {
	return fitTime(divBeats(div) * 60.f / bpm);
}

// Knob 0..1 -> division, with some hysteresis so that a noisy CV does not chatter
inline int divIndex(float knob, int current) {
	float x = (knob < 0.f ? 0.f : knob > 1.f ? 1.f : knob) * (NUM_DIVS - 1);
	if (current >= 0 && std::fabs(x - (float) current) < 0.55f)
		return current;
	return (int) (x + 0.5f);
}

// Tempo of the CLOCK input
struct ClockIn {
	enum Resolution { SIXTEENTH, EIGHTH, QUARTER, PPQN24, NUM_RESOLUTIONS };
	int resolution = SIXTEENTH;
	float bpm = 120.f; // kept when the clock stops

	void setSampleRate(float sr) {
		fs = sr;
		restart();
	}
	void restart() { // unplugged, other resolution
		since = -1.0;
		count = 0;
	}
	inline void step() {
		if (since >= 0.0)
			since += 1.0;
	}
	void edge() {
		static const double perBeat[NUM_RESOLUTIONS] = {4.0, 2.0, 1.0, 24.0};
		const double beat = since * perBeat[resolution];
		const bool measured = since > 0.0 && beat >= 0.15 * fs && beat <= 3.0 * fs; // 20..400 BPM
		since = 0.0;
		if (!measured) { // first pulse, or the clock was stopped: last tempo kept
			count = 0;
			return;
		}
		if (count == 0 || std::fabs(beat - mean) > 0.02 * mean) { // new tempo: at once
			mean = beat;
			count = 1;
			bpm = (float) (60.0 * fs / mean);
			return;
		}
		if (count < 32)
			count++;
		mean += (beat - mean) / count; // averages the jitter
		const float b = (float) (60.0 * fs / mean);
		if (std::fabs(b - bpm) > 0.001f * bpm)
			bpm = b;
	}

private:
	double fs = 48000.0, since = -1.0, mean = 0.0;
	int count = 0;
};

// Echoes of one impulse (mono input), computed from the real structure: what the screen
// draws is what is heard. Levels relative to the input, DRIVE left out. Not for the audio thread.
struct EchoMap {
	struct Setup {
		float timeL, timeR, cross, feedback, width, offset;
		bool head[3];
	};
#if defined(METAMODULE)
	static const int MAX = 160;
#else
	static const int MAX = 600;
#endif
	struct Echo {
		float t, a[2], pass[2]; // seconds, level L / R, times through the loop filters
	};
	Echo echo[MAX];
	int count = 0;

	void compute(const Setup& s, float window) {
		const float TINY = 0.005f;
		int n = 0;
		for (int h = 0; h < 3; h++)
			n += s.head[h] ? 1 : 0;
		if (n == 0)
			n = 1;
		const float T[2] = {s.timeL, s.timeR}, c = s.cross;
		countIn = 0;
		float w[2] = {1.f, 1.f - c}, g[2] = {0.f, 0.f};
		for (int i = -1; i < countIn; i++) {
			float t = 0.f;
			if (i >= 0) {
				const Echo e = in[i];
				t = e.t;
				for (int k = 0; k < 2; k++) {
					const float own = (1.f - c) * e.a[k], other = c * e.a[1 - k], sum = own + other;
					w[k] = s.feedback * sum;
					g[k] = sum > 0.f ? (own * e.pass[k] + other * e.pass[1 - k]) / sum : 0.f;
				}
			}
			for (int k = 0; k < 2; k++)
				for (int h = 0; h < 3; h++)
					if (s.head[h] && w[k] / n > TINY)
						add(in, countIn, t + T[k] * (h + 1), k, w[k] / n, g[k] + 1.f, window, i + 1);
		}
		// After the loop: level of the heads, OFFSET, WIDTH
		count = 0;
		const float level = std::sqrt((float) n), same = 0.5f * (1.f + s.width) * level, across = 0.5f * (1.f - s.width) * level;
		for (int i = 0; i < countIn; i++)
			for (int k = 0; k < 2; k++) {
				const float d = k ? s.offset : -s.offset, t = in[i].t + (d > 0.f ? d : 0.f);
				if (in[i].a[k] <= 0.f)
					continue;
				add(echo, count, t, k, in[i].a[k] * same, in[i].pass[k], window, 0);
				if (across != 0.f)
					add(echo, count, t, 1 - k, in[i].a[k] * across, in[i].pass[k], window, 0);
			}
	}

private:
	Echo in[MAX];
	int countIn = 0;

	static void add(Echo* e, int& n, float t, int k, float a, float pass, float window, int from) {
		if (t >= window)
			return;
		int i = n;
		while (i > from && e[i - 1].t > t + 0.0002f)
			i--;
		if (!(i > from && std::fabs(e[i - 1].t - t) <= 0.0002f)) {
			if (i >= MAX)
				return;
			if (n < MAX)
				n++;
			for (int j = n - 1; j > i; j--)
				e[j] = e[j - 1];
			e[i] = Echo{t, {0.f, 0.f}, {0.f, 0.f}};
			i++;
		}
		Echo& x = e[i - 1];
		const float old = std::fabs(x.a[k]), add = std::fabs(a);
		x.pass[k] = (x.pass[k] * old + pass * add) / (old + add);
		x.a[k] += a;
	}
};

} // namespace twinecho
