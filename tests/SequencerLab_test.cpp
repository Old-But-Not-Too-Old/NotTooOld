// Tests of the Sequencer Lab engine and control layer (no Rack).
// g++ -std=c++11 -O2 -I src tests/SequencerLab_test.cpp -o seqlab_test && ./seqlab_test [-v]
#include "SequencerLabControl.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace seqlab;

static int failures = 0, checks = 0;
static bool verbose = false;

#define CHECK(cond)                                                       \
	do {                                                                  \
		++checks;                                                         \
		if (!(cond)) {                                                    \
			++failures;                                                   \
			std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
		}                                                                 \
	} while (0)

static const float SR = 1000.f;  // 120 BPM -> 125 samples per step

struct Rig {
	Model m;
	Engine e;
	Rig() : e(&m) {
		e.setSampleRate(SR);
		e.seed(42);
		e.reset();
	}
	// run n samples with the internal clock, returns the list of steps played
	std::vector<int> run(int samples, std::vector<int>* gateHigh = nullptr) {
		std::vector<int> steps;
		uint32_t t = e.tickCount;
		for (int s = 0; s < samples; ++s) {
			e.process(false, false);
			if (e.tickCount != t) {
				t = e.tickCount;
				steps.push_back(e.curStep);
			}
			if (gateHigh)
				gateHigh->push_back(e.gateOut ? 1 : 0);
		}
		return steps;
	}
	std::vector<int> steps(int n) {
		return run(n * 125 - 1);
	}
};

static std::string str(const std::vector<int>& v) {
	std::string s;
	for (size_t i = 0; i < v.size(); ++i) {
		if (i)
			s += ' ';
		s += std::to_string(v[i] + 1);
	}
	return s;
}

static bool seqIs(const std::vector<int>& v, const char* expect) {
	const std::string s = str(v);
	if (verbose || s != expect)
		std::printf("  got [%s] expected [%s]\n", s.c_str(), expect);
	return s == expect;
}

// number of rising edges of the gate
static int edges(const std::vector<int>& g, int from = 0, int to = -1) {
	to = std::min(to, (int)g.size());
	if (to < 0)
		to = (int)g.size();
	int n = 0;
	for (int i = std::max(1, from); i < to; ++i)
		n += g[i] && !g[i - 1];
	if (from == 0 && !g.empty() && g[0])
		++n;
	return n;
}

static void testScales() {
	CHECK(degreeToSemis(1, 0) == 0);
	CHECK(degreeToSemis(1, 1) == 2);
	CHECK(degreeToSemis(1, 7) == 12);
	CHECK(degreeToSemis(1, -1) == -1);   // B below C
	CHECK(degreeToSemis(1, -7) == -12);
	CHECK(degreeToSemis(11, 5) == 12);   // minor penta
	CHECK(degreeToSemis(0, -13) == -13); // chromatic
	for (int s = 0; s < NUM_SCALES; ++s) {
		const Scale& sc = SCALES[s];
		CHECK(sc.iv[0] == 0);
		for (int k = 1; k < sc.n; ++k)
			CHECK(sc.iv[k] > sc.iv[k - 1] && sc.iv[k] < 12);
		CHECK(std::strlen(sc.shortName) <= 8);
	}
	Model m;
	m.global[G_ROOT] = 9.f;  // A
	CHECK(std::fabs(m.pitch(0) - 0.75f) < 1e-6f);
	m.octave = -1;
	CHECK(std::fabs(m.pitch(7) - 0.75f) < 1e-6f);
}

static void testKnobLaw() {
	// bipolar: 63 and 64 give the centre, ends give the ends
	CHECK(ccToIndex(63, 17, 8) == 8);
	CHECK(ccToIndex(64, 17, 8) == 8);
	CHECK(ccToIndex(0, 17, 8) == 0);
	CHECK(ccToIndex(127, 17, 8) == 16);
	CHECK(ccToIndex(0, 4, -1) == 0);
	CHECK(ccToIndex(127, 4, -1) == 3);
	CHECK(ccToIndex(127, 127, 63) == 126);
	// every index is reachable from some knob position, for every target
	Model m;
	for (int mode = 0; mode < NUM_MODES; ++mode) {
		for (int k = 0; k < NUM_KNOBS; ++k) {
			const int n = m.count(mode, k), c = m.center(mode, k);
			std::vector<int> hit(n, 0);
			for (int cc = 0; cc < 128; ++cc)
				hit[ccToIndex(cc, n, c)] = 1;
			bool ok = true;
			for (int i = 0; i < n; ++i)
				ok = ok && hit[i];
			if (!ok)
				std::printf("  mode %d knob %d: some of %d positions unreachable\n", mode, k, n);
			CHECK(ok);
			if (mode != M_GLOBAL)
				break;
		}
	}
	// globals: index round trip
	for (int g = 0; g < NUM_GLOBALS; ++g) {
		for (int i = 0; i < Model::globalCount(g); ++i) {
			m.setGlobalIndex(g, i);
			CHECK(m.globalIndex(g) == i);
		}
	}
	// tempo law: 30 / 120 / 300 at 0 / 0.5 / 1
	CHECK(std::fabs(tempoFromX(0.f) - 30.f) < 0.01f);
	CHECK(std::fabs(tempoFromX(0.5f) - 120.f) < 0.01f);
	CHECK(std::fabs(tempoFromX(1.f) - 300.f) < 0.05f);
	CHECK(std::fabs(xFromTempo(tempoFromX(0.3f)) - 0.3f) < 1e-4f);
	CHECK(divFromX(0.5f) == 4);  // x1 in the centre
	if (verbose)
		for (int i = 0; i <= 8; ++i)
			std::printf("  tempo knob %.3f -> %.1f BPM, div %s\n", i / 8.f, tempoFromX(i / 8.f), DIV_NAMES[divFromX(i / 8.f)]);
}

static void testDirections() {
	{
		Rig r;
		r.m.global[G_LAST] = 4.f;
		CHECK(seqIs(r.steps(9), "1 2 3 4 1 2 3 4 1"));
	}
	{
		Rig r;
		r.m.global[G_LAST] = 4.f;
		r.m.global[G_DIR] = DIR_REVERSE;
		CHECK(seqIs(r.steps(6), "4 3 2 1 4 3"));
	}
	{
		Rig r;
		r.m.global[G_LAST] = 4.f;
		r.m.global[G_DIR] = DIR_PINGPONG;
		CHECK(seqIs(r.steps(10), "1 2 3 4 3 2 1 2 3 4"));
	}
	{
		Rig r;
		r.m.global[G_LAST] = 3.f;
		r.m.global[G_DIR] = DIR_PINGPONG2;
		CHECK(seqIs(r.steps(9), "1 2 3 3 2 1 1 2 3"));
	}
	{  // FIRST > LAST: read backwards
		Rig r;
		r.m.global[G_FIRST] = 6.f;
		r.m.global[G_LAST] = 3.f;
		CHECK(seqIs(r.steps(6), "6 5 4 3 6 5"));
	}
	{  // shift
		Rig r;
		r.m.global[G_FIRST] = 1.f;
		r.m.global[G_LAST] = 4.f;
		r.m.global[G_SHIFT] = 1.f;
		CHECK(seqIs(r.steps(5), "2 3 4 1 2"));
	}
	{  // random stays in range
		Rig r;
		r.m.global[G_FIRST] = 10.f;
		r.m.global[G_LAST] = 13.f;
		r.m.global[G_DIR] = DIR_RANDOM;
		std::vector<int> s = r.steps(200);
		bool ok = true;
		for (int v : s)
			ok = ok && v >= 9 && v <= 12;
		CHECK(ok);
	}
	{  // brownian moves by -1/0/+1 (with wrap)
		Rig r;
		r.m.global[G_LAST] = 8.f;
		r.m.global[G_DIR] = DIR_BROWNIAN;
		std::vector<int> s = r.steps(200);
		bool ok = true;
		for (size_t i = 1; i < s.size(); ++i) {
			const int d = posMod(s[i] - s[i - 1] + 1, 8);
			ok = ok && d <= 2;
		}
		CHECK(ok);
	}
	{  // reset
		Rig r;
		r.m.global[G_LAST] = 8.f;
		r.steps(5);
		r.e.reset();
		CHECK(seqIs(r.run(3 * 125 - 1), "1 2 3"));
	}
}

static void testGates() {
	{  // default 50 % gate: one edge per step, high half of the time
		Rig r;
		std::vector<int> g;
		r.run(125 * 4, &g);
		CHECK(edges(g) == 4);
		int high = 0;
		for (int i = 0; i < 125; ++i)
			high += g[i];
		CHECK(high >= 60 && high <= 64);
	}
	{  // ratchet 3 on step 1
		Rig r;
		r.m.ratchet[0] = 3;
		std::vector<int> g;
		r.run(125, &g);
		CHECK(edges(g) == 3);
	}
	{  // ratchet 4 with gate 100 %: still 4 separate gates
		Rig r;
		r.m.ratchet[0] = 4;
		r.m.gate[0] = 16;
		std::vector<int> g;
		r.run(124, &g);
		CHECK(edges(g) == 4);
	}
	{  // TIE: step 2 continues step 1 (one gate over two steps)
		Rig r;
		r.m.gate[1] = GATE_TIE;
		r.m.note[1] = 3;
		std::vector<int> g;
		r.run(125 * 3, &g);
		CHECK(edges(g, 0, 250) == 1);
		bool high = true;
		for (int i = 1; i < 125 + 60; ++i)
			high = high && g[i];
		CHECK(high);
		CHECK(edges(g, 0, 375) == 2);
	}
	{  // gate 100 %: legato (no gap between steps 1 and 2)
		Rig r;
		r.m.gate[0] = 16;
		std::vector<int> g;
		r.run(250, &g);
		CHECK(edges(g) == 1);
	}
	{  // prob 0 %: muted step
		Rig r;
		r.m.prob[1] = 0;
		std::vector<int> g;
		r.run(125 * 3, &g);
		CHECK(edges(g, 0, 375) == 2);
		CHECK(edges(g, 125, 250) == 0);
	}
	{  // prob 1/2 on a 2-step loop: step 2 plays on passes 1, 3, 5...
		Rig r;
		r.m.global[G_LAST] = 2.f;
		r.m.prob[1] = PROB_PCT_MAX + 1;  // 1/2
		std::vector<int> g;
		r.run(125 * 8, &g);
		int plays[4];
		for (int p = 0; p < 4; ++p)
			plays[p] = edges(g, 125 * (2 * p + 1), 125 * (2 * p + 2));
		CHECK(plays[0] == 1 && plays[1] == 0 && plays[2] == 1 && plays[3] == 0);
	}
	{  // prob 50 %: about half the time
		Rig r;
		r.m.global[G_LAST] = 2.f;
		r.m.prob[1] = 5;
		std::vector<int> g;
		r.run(125 * 400, &g);
		int n = 0;
		for (int p = 0; p < 200; ++p)
			n += edges(g, 125 * (2 * p + 1), 125 * (2 * p + 2)) > 0;
		CHECK(n > 70 && n < 130);
	}
}

static void testPitch() {
	{  // notes, root, octave
		Rig r;
		r.m.note[0] = 0;
		r.m.note[1] = 2;   // E in C major
		r.m.note[2] = -1;  // B below
		r.run(1);
		CHECK(std::fabs(r.e.pitchOut[0] - 0.f) < 1e-6f);
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] - 4.f / 12.f) < 1e-6f);
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] + 1.f / 12.f) < 1e-6f);
	}
	{  // slide 50 % into step 2: glides over half a step, gate held (legato)
		Rig r;
		r.m.note[1] = 7;  // C5
		r.m.slide[1] = 5;
		std::vector<int> g;
		r.run(125, &g);
		r.run(31, &g);
		CHECK(r.e.pitchOut[0] > 0.4f && r.e.pitchOut[0] < 0.6f);
		r.run(80, &g);
		CHECK(std::fabs(r.e.pitchOut[0] - 1.f) < 1e-6f);
		CHECK(edges(g) == 1);
	}
	{  // mutate 100 %: notes stay in the scale and within one octave
		Rig r;
		r.m.global[G_LAST] = 1.f;  // LAST min is 2 in the UI, but the engine accepts 1
		r.m.mutate[0] = MUTATE_MAX;
		bool ok = true, moved = false;
		for (int k = 0; k < 100; ++k) {
			r.run(125);
			const int semis = roundi(r.e.pitchOut[0] * 12.f);
			ok = ok && std::abs(semis) <= 12;
			const int pc = posMod(semis, 12);
			ok = ok && (pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11);
			moved = moved || semis != 0;
		}
		CHECK(ok);
		CHECK(moved);
	}
	{  // third and fifth: +2 / +4 degrees in the scale (C major: E and G above C, F# not possible)
		Rig r;
		r.m.note[1] = 3;  // F: third A, fifth C
		r.run(1);
		CHECK(std::fabs(r.e.pitchOut[1] - 4.f / 12.f) < 1e-6f);
		CHECK(std::fabs(r.e.pitchOut[2] - 7.f / 12.f) < 1e-6f);
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[1] - 9.f / 12.f) < 1e-6f);
		CHECK(std::fabs(r.e.pitchOut[2] - 12.f / 12.f) < 1e-6f);
	}
	{  // transposition in scale degrees: +1 in C major turns C D E into D E F
		Rig r;
		r.m.global[G_LAST] = 3.f;
		r.m.note[1] = 1;
		r.m.note[2] = 2;
		r.m.global[G_TRANSP] = 1.f;
		const float expect[3] = {2.f, 4.f, 5.f};
		bool ok = true;
		r.run(1);
		for (int k = 0; k < 3; ++k) {
			ok = ok && std::fabs(r.e.pitchOut[0] - expect[k] / 12.f) < 1e-6f;
			r.run(125);
		}
		CHECK(ok);
	}
	{  // TRANSP input: +5 V = +2 octaves, -5 V = -2 octaves, 1 degree = 5 / (2 N) V, adds to the knob
		Rig r;
		r.m.global[G_LAST] = 1.f;
		r.e.transpIn = 5.f;
		r.run(1);
		CHECK(std::fabs(r.e.pitchOut[0] - 2.f) < 1e-6f);
		r.e.transpIn = -7.f;  // clamped to -5 V
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] + 2.f) < 1e-6f);
		r.e.transpIn = 5.f / 14.f;  // one degree in C major: D
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] - 2.f / 12.f) < 1e-6f);
		r.m.global[G_TRANSP] = 2.f;  // + knob: F
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] - 5.f / 12.f) < 1e-6f);
		CHECK(r.e.transpose() == 3);
		r.m.global[G_SCALE] = 0.f;  // chromatic: 1 degree = 5/24 V
		r.m.global[G_TRANSP] = 0.f;
		r.e.transpIn = 5.f * 7.f / 24.f;
		r.run(125);
		CHECK(std::fabs(r.e.pitchOut[0] - 7.f / 12.f) < 1e-6f);
	}
	{  // accumulator +3 on a 1-step loop: 0 +1 +2 +3 0 +1 ...; -2: 0 -1 -2 0 ...
		const int amounts[2] = {3, -2};
		const char* expect[2] = {"0 2 4 5 0 2 4 5 0", "0 -1 -3 0 -1 -3 0 -1 -3"};  // semitones in C major
		for (int a = 0; a < 2; ++a) {
			Rig r;
			r.m.global[G_LAST] = 1.f;
			r.m.accum[0] = (int8_t)amounts[a];
			std::vector<int> semis;
			r.run(1);
			for (int k = 0; k < 9; ++k) {
				semis.push_back(roundi(r.e.pitchOut[0] * 12.f));
				r.run(125);
			}
			std::string got;
			for (size_t k = 0; k < semis.size(); ++k)
				got += (k ? " " : "") + std::to_string(semis[k]);
			if (verbose || got != expect[a])
				std::printf("  accum %+d: [%s] expected [%s]\n", amounts[a], got.c_str(), expect[a]);
			CHECK(got == expect[a]);
		}
	}
	{  // accumulator counts passes of its own step only, and restarts on reset
		Rig r;
		r.m.global[G_LAST] = 2.f;
		r.m.accum[1] = 1;
		r.m.note[1] = 7;
		std::vector<int> semis;
		r.run(1);
		for (int k = 0; k < 6; ++k) {
			semis.push_back(roundi(r.e.pitchOut[0] * 12.f));
			r.run(125);
		}
		CHECK(semis[1] == 12 && semis[3] == 14 && semis[5] == 12);
		r.e.reset();
		r.run(126);
		CHECK(roundi(r.e.pitchOut[0] * 12.f) == 12);
	}
}

static void testModulation() {
	Rig r;
	r.m.global[G_LAST] = 4.f;
	r.m.global[G_DEST1] = D_NOTE;
	r.m.global[G_ATT1] = 1.f;
	r.e.modIn[0] = 2.5f;  // +0.5 -> +1 octave (2 * 7 * 0.5 = 7 degrees)
	r.run(1);
	CHECK(std::fabs(r.e.pitchOut[0] - 1.f) < 1e-6f);
	r.m.global[G_DEST1] = D_TRANSP;  // +0.5 -> +4 degrees (7 * 0.5 rounded) = G
	r.e.reset();
	r.run(1);
	CHECK(std::fabs(r.e.pitchOut[0] - 7.f / 12.f) < 1e-6f);
	r.m.global[G_DEST1] = D_LAST;
	r.e.modIn[0] = -5.f;   // LAST 4 - 63 -> 1
	r.e.reset();
	CHECK(seqIs(r.run(3 * 125 - 1), "1 1 1"));
}

static void testExternalClock() {
	{  // x1, 1 pulse per step
		Model m;
		Engine e(&m);
		e.setSampleRate(SR);
		e.reset();
		int steps = 0;
		uint32_t t = 0;
		for (int s = 0; s < 1000; ++s) {
			e.process(true, s % 100 == 0);
			if (e.tickCount != t) {
				t = e.tickCount;
				++steps;
			}
		}
		CHECK(steps == 10);
		CHECK(std::fabs(e.measuredBpm - 150.f) < 0.5f);
	}
	{  // x2 and /2
		const float xs[2] = {5.5f / 9.f, 3.5f / 9.f};
		const int expect[2] = {19, 5};  // x2: first pulse, period unknown -> 1 step
		for (int k = 0; k < 2; ++k) {
			Model m;
			m.global[G_TEMPO] = xs[k];
			Engine e(&m);
			e.setSampleRate(SR);
			e.reset();
			int steps = 0;
			uint32_t t = 0;
			for (int s = 0; s < 1050; ++s) {
				e.process(true, s % 100 == 0 && s < 1000);
				if (e.tickCount != t) {
					t = e.tickCount;
					++steps;
				}
			}
			if (steps != expect[k])
				std::printf("  div %s: %d steps\n", DIV_NAMES[divFromX(xs[k])], steps);
			CHECK(steps == expect[k]);
		}
	}
	{  // 24 PPQN: 6 pulses per step
		Model m;
		Engine e(&m);
		e.clockRes = 3;
		e.setSampleRate(SR);
		e.reset();
		int steps = 0;
		uint32_t t = 0;
		for (int s = 0; s < 1200; ++s) {
			e.process(true, s % 10 == 0);
			if (e.tickCount != t) {
				t = e.tickCount;
				++steps;
			}
		}
		CHECK(steps == 20);
	}
}

static void testSwing() {
	Rig r;
	r.m.swing = 75.f;  // even steps delayed by half a step
	std::vector<int> times;
	uint32_t t = 0;
	for (int s = 0; s < 500; ++s) {
		r.e.process(false, false);
		if (r.e.tickCount != t) {
			t = r.e.tickCount;
			times.push_back(s);
		}
	}
	CHECK(times.size() >= 4);
	if (times.size() >= 4) {
		CHECK(times[1] - times[0] == 125 + 62);
		CHECK(times[2] - times[0] == 250);
	}
}

static void testController() {
	Model m;
	Controller c(&m);
	double t = 0.0;
	c.tick(t);
	// short press on pad 2: GATE stays selected
	c.pad(M_GATE, true);
	CHECK(c.selected == M_GATE);
	c.tick(t += 0.1);
	c.pad(M_GATE, false);
	CHECK(c.selected == M_GATE);
	// long press on pad 3: temporary, back to GATE on release
	c.pad(M_RATCHET, true);
	c.tick(t += 0.5);
	CHECK(c.selected == M_RATCHET && c.temporary());
	c.pad(M_RATCHET, false);
	CHECK(c.selected == M_GATE && !c.temporary());

	// pickup: gate of step 1 is 8 (centre); a knob at 0 does nothing
	c.knob(0, 0);
	CHECK(m.gate[0] == 8);
	CHECK(!c.popCaught);
	c.knob(0, 40);
	CHECK(m.gate[0] == 8);
	c.knob(0, 100);  // crosses the centre: caught
	CHECK(c.caught[0]);
	CHECK(m.gate[0] == ccToIndex(100, 17, 8));
	c.knob(0, 0);
	CHECK(m.gate[0] == 0);  // TIE
	c.knob(15, 64);  // at the centre already: caught at once
	CHECK(c.caught[15] && m.gate[15] == 8);

	// mode change: the knobs stay where they are and edit nothing until moved and caught
	c.pad(M_PROB, true);
	c.tick(t += 0.1);
	c.pad(M_PROB, false);
	CHECK(c.selected == M_PROB && !c.caught[0] && !c.caught[15]);
	c.knob(0, 0);   // knob still at 0: prob of step 1 stays 100 %
	CHECK(m.prob[0] == PROB_DEFAULT);
	c.pad(M_GATE, true);
	c.pad(M_GATE, false);

	// page change: knob 1 edits step 17, uncaught
	c.arrow(A_RIGHT, true);
	c.tick(t += 0.1);
	c.arrow(A_RIGHT, false);
	CHECK(c.page == 1 && !c.caught[0]);
	c.knob(0, 64);
	c.knob(0, 127);
	CHECK(m.gate[16] == 16 && m.gate[0] == 0);
	for (int k = 0; k < 3; ++k) {
		c.arrow(A_LEFT, true);
		c.arrow(A_LEFT, false);
	}
	CHECK(c.page == 0);

	// octave, run / stop, reset
	c.arrow(A_UP, true);
	c.tick(t += 0.1);
	c.arrow(A_UP, false);
	CHECK(m.octave == 1 && c.events == 0);
	c.arrow(A_UP, true);
	c.tick(t += 0.5);
	c.arrow(A_UP, false);
	CHECK(m.octave == 1 && (c.events & EV_RUN_TOGGLE));
	c.arrow(A_DOWN, true);
	c.tick(t += 0.5);
	c.arrow(A_DOWN, false);
	CHECK(m.octave == 1 && (c.events & EV_RESET));
	c.events = 0;

	// GLOBAL mode, jump: knob 12 = transposition, knob 9 = tempo
	c.pickup = false;
	c.pad(M_GLOBAL, true);
	c.pad(M_GLOBAL, false);
	c.knob(G_TRANSP, 127);
	CHECK(m.gi(G_TRANSP) == TRANSP_MAX);
	c.knob(G_TEMPO, 127);
	CHECK(std::fabs(tempoFromX(m.global[G_TEMPO]) - 300.f) < 0.1f);

	// NOTE: knob range follows the scale (pentatonic: 21 positions)
	m.global[G_SCALE] = 10.f;
	CHECK(m.count(M_NOTE, 0) == 21);
	c.pad(M_NOTE, true);
	c.pad(M_NOTE, false);
	c.knob(0, 127);
	CHECK(m.note[0] == 10);
	// ACCUM: bipolar, -4..4
	c.pad(M_ACCUM, true);
	c.pad(M_ACCUM, false);
	c.knob(2, 0);
	CHECK(m.accum[2] == -ACCUM_MAX);
	c.knob(2, 64);
	CHECK(m.accum[2] == 0);
}

static void testCombos() {
	Model m;
	Controller c(&m);
	double t = 0.0;
	c.tick(t);
	for (int i = 0; i < NUM_STEPS; ++i)
		m.note[i] = (int8_t)(i % 5);
	m.gate[3] = 2;
	// hold right + NOTE pad: random notes within +-1 octave on the 64 steps, no mode / page change
	c.setMode(M_GATE);
	c.arrow(A_RIGHT, true);
	c.tick(t += 0.1);
	c.pad(M_NOTE, true);
	CHECK(c.selected == M_GATE);
	c.pad(M_NOTE, false);
	CHECK(c.selected == M_GATE && c.padsHeld == 0);
	c.arrow(A_RIGHT, false);
	CHECK(c.page == 0);  // the combination used the arrow: no page change
	CHECK(c.messageVisible() && c.msg == MSG_RANDOM && c.msgMode == M_NOTE);
	int changed = 0, lo = 99, hi = -99;
	for (int i = 0; i < NUM_STEPS; ++i) {
		changed += m.note[i] != (int8_t)(i % 5);
		lo = std::min(lo, (int)m.note[i]);
		hi = std::max(hi, (int)m.note[i]);
	}
	CHECK(changed > 30 && lo >= -7 && hi <= 7 && lo < 0 && hi > 0);
	CHECK(m.gate[3] == 2);  // other modes untouched
	// undo (left + right), then redo
	c.arrow(A_LEFT, true);
	c.arrow(A_RIGHT, true);
	CHECK(c.msg == MSG_UNDO);
	c.arrow(A_RIGHT, false);
	c.arrow(A_LEFT, false);
	CHECK(c.page == 0);
	bool same = true;
	for (int i = 0; i < NUM_STEPS; ++i)
		same = same && m.note[i] == (int8_t)(i % 5);
	CHECK(same);
	c.arrow(A_RIGHT, true);
	c.arrow(A_LEFT, true);
	CHECK(c.msg == MSG_REDO);
	c.arrow(A_LEFT, false);
	c.arrow(A_RIGHT, false);
	same = true;
	for (int i = 0; i < NUM_STEPS; ++i)
		same = same && m.note[i] == (int8_t)(i % 5);
	CHECK(!same);
	// hold left + GATE pad: gates back to 50 % on 64 steps; the edited mode's knobs are uncaught
	c.knob(3, 0);
	c.knob(3, 127);  // sweeps over the stored value: caught
	CHECK(c.caught[3]);
	c.arrow(A_LEFT, true);
	c.tick(t += 0.6);  // held longer than a long press: still a combination
	c.pad(M_GATE, true);
	c.pad(M_GATE, false);
	c.arrow(A_LEFT, false);
	CHECK(c.page == 0 && !c.caught[3] && c.msg == MSG_INIT);
	bool all = true;
	for (int i = 0; i < NUM_STEPS; ++i)
		all = all && m.gate[i] == GATE_DEFAULT;
	CHECK(all);
	// GLOBAL pad in a combination: nothing changes, no mode change
	Model before = m;
	c.arrow(A_RIGHT, true);
	c.pad(M_GLOBAL, true);
	c.pad(M_GLOBAL, false);
	c.arrow(A_RIGHT, false);
	CHECK(c.selected == M_GATE && std::memcmp(before.note, m.note, sizeof(m.note)) == 0);
	// a plain arrow press still changes page
	c.arrow(A_RIGHT, true);
	c.arrow(A_RIGHT, false);
	CHECK(c.page == 1);

	// random distributions over many draws
	Model r;
	uint32_t rng = 12345u;
	int r2 = 0, rOther = 0, tie = 0, p100 = 0, pN = 0, acc0 = 0;
	for (int n = 0; n < 50; ++n) {
		r.randomizeMode(M_RATCHET, rng);
		r.randomizeMode(M_GATE, rng);
		r.randomizeMode(M_PROB, rng);
		r.randomizeMode(M_ACCUM, rng);
		for (int i = 0; i < NUM_STEPS; ++i) {
			r2 += r.ratchet[i] == 2;
			rOther += r.ratchet[i] > 2 || r.ratchet[i] < 1;
			tie += r.gate[i] == GATE_TIE;
			CHECK(r.gate[i] == GATE_TIE || r.gate[i] >= 4);
			p100 += r.prob[i] == PROB_DEFAULT;
			pN += r.prob[i] > PROB_PCT_MAX;
			CHECK(r.prob[i] >= 5 && r.prob[i] <= PROB_PCT_MAX + 3);
			acc0 += r.accum[i] == 0;
			CHECK(r.accum[i] >= -ACCUM_MAX && r.accum[i] <= ACCUM_MAX);
		}
	}
	const int total = 50 * NUM_STEPS;
	CHECK(rOther == 0 && r2 > total / 50 && r2 < total / 8);
	CHECK(tie > total / 20 && tie < total / 6);
	CHECK(p100 > total * 6 / 10 && pN > 0);
	CHECK(acc0 > total * 6 / 10);
	if (verbose)
		std::printf("random: ratchet 2 = %d / %d, TIE = %d, prob 100 %% = %d, 1/N = %d, accum 0 = %d\n", r2, total, tie,
		            p100, pN, acc0);
}

int main(int argc, char** argv) {
	verbose = argc > 1 && std::strcmp(argv[1], "-v") == 0;
	testScales();
	testKnobLaw();
	testDirections();
	testGates();
	testPitch();
	testModulation();
	testExternalClock();
	testSwing();
	testController();
	testCombos();
	std::printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
