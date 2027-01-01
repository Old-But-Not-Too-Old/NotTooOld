// Tape 8 CV - ranges, names, curves, outputs, without Rack.
//   g++ -std=c++11 -O2 -I src tests/Tape8CV_test.cpp -o tape8cv_test && ./tape8cv_test
#include "../src/Tape8CVCore.hpp"
#include "../src/Tape8Link.hpp"
#include <cstddef>
#include <functional>

using namespace tape8cv;
static int checks = 0, fails = 0;
static void check(bool ok, const char* what) {
	++checks;
	if (!ok) {
		++fails;
		printf("  FAIL %s\n", what);
	}
}
static bool near(float a, float b, float e = 1e-4f) { return std::fabs(a - b) < e; }

typedef tape8::Curve Curve;
typedef tape8::AutoPoint P;

// Plays from `beat` for `beats`; f(beat, volts of lane 0) after each step of 32 samples
struct Bench {
	Player p;
	Player::Place at;
	tape8::AutoInput in[ROWS][tape8::AUTOS];
	int range[LANES];
	Curve c[LANES];
	float sr = 48000.f, volt = 0.f, most = 0.f;
	Bench() { std::fill(range, range + LANES, (int)R_10V); }
	void step(int lane = 0) {
		p.step(at, in, range, 32, sr);
		for (int i = 0; i < 32; ++i)
			for (int k = 0; k < LANES; ++k) {
				const float v = p.next(k);
				if (k != lane)
					continue;
				most = std::max(most, std::fabs(v - volt));
				volt = v;
			}
		if (at.roll)
			at.beat += 32.0 / sr * at.bpm / 60.0;
	}
};

static void curves() {
	const Curve ramp = {P(0.0, 0.f), P(4.0, 1.f), P(4.0, 0.25f), P(8.0, 0.25f), P(12.0, 0.75f)};
	for (int r = 0; r < RANGES; ++r) {  // exact voltages in every range, on every lane
		const int lane = (r * 7 + 3) % LANES;
		Bench b;
		b.range[lane] = r;
		b.c[lane] = ramp;
		b.p.give(b.c);
		b.at.roll = true;
		while (b.at.beat < 14.0) {
			const double t = b.at.beat;
			b.step(lane);
			const float want = volts(r, tape8::curve::at(ramp, t, false));
			check(near(b.volt, want, 2e-3f), "voltage of the curve");
			if (r == R_GATE)
				check(b.volt == 0.f || b.volt == 10.f, "a gate has no ramp");
		}
		check(near(b.volt, volts(r, 0.75f), 1e-3f), "the last value stays");
	}
	Bench b;  // the head, stopped: at once where it is put, and after a loop
	b.c[0] = ramp;
	b.p.give(b.c);
	for (double t : {2.0, 10.0, 0.0, 3.0, 100.0}) {
		b.at.beat = t;
		b.step();
		check(near(b.volt, 10.f * tape8::curve::at(ramp, t, false), 1e-3f), "the head is moved");
	}
	b.at.beat = 3.9;
	b.at.roll = true;
	b.step();
	b.at.beat = 1.0;
	b.step();
	check(near(b.volt, 2.5f, 1e-2f), "back to the start of the loop");

	b.at.roll = false;  // a knob with a curve: heard as long as it is held, then the curve again
	b.at.beat = 1.0;
	b.step();
	b.in[0][0].held = true;
	b.step();
	b.in[0][0].param = 0.5f;
	b.most = 0.f;
	for (int i = 0; i < 100; ++i)
		b.step();
	check(b.volt > 5.f && b.most < 0.5f, "the hand is heard, without a step");
	b.in[0][0].held = false;
	b.step();
	b.step();
	check(near(b.volt, 2.5f, 1e-3f), "the curve again");
	b.in[0][1].param = 0.3f;  // without a curve: the knob
	for (int i = 0; i < 100; ++i)
		b.step(1);
	check(near(b.volt, 3.f, 1e-2f), "no curve: the knob");
	b.c[0].clear();
	b.p.give(b.c);
	b.p.give(b.c);
	for (int i = 0; i < 100; ++i)
		b.step();
	check(near(b.volt, 5.f, 1e-2f), "curve cleared: the knob");
	tape8::AutoEvent e;
	check(!b.p.autos.events.pop(e), "nothing is written without AUTO");
}

// Writing. `heard`: what was at the output at each step, to compare with the curve afterwards
struct Session : Bench {
	std::vector<P> heard;
	std::vector<std::pair<int, Curve>> done;
	int undos = 0, stall = 0;  // stall: steps during which the GUI does nothing
	Session() {
		at.roll = at.write = true;
		p.give(c);
	}
	void collect() {
		done.clear();
		if (p.collect(c, done)) {
			undos += !done.empty();
			for (auto& d : done)
				c[d.first] = d.second;
			p.give(c);
		}
	}
	void run(double to, std::function<void(double)> f, int lane = 0) {
		for (int n = 0; at.beat < to; ++n) {
			f(at.beat);
			const double t = at.beat;
			step(lane);
			heard.push_back(P(t, p.value(lane)));
			if (--stall <= 0 && n % 23 == 0)
				collect();
		}
	}
	void finish(int lane = 0) {
		at.roll = false;
		for (int i = 0; i < 30; ++i) {
			step(lane);
			collect();
		}
	}
	float worst(int lane, double a, double b) const {
		float w = 0.f;
		for (const P& q : heard)
			if (q.t >= a && q.t <= b)
				w = std::max(w, std::min(std::fabs(tape8::curve::at(c[lane], q.t, false) - q.v), std::fabs(tape8::curve::at(c[lane], q.t, false, false) - q.v)));
		return w;
	}
};

static void writing() {
	const Curve base = {P(0.0, 0.2f), P(16.0, 0.8f)};
	{  // a knob held by the mouse, on a curve: replaced during the gesture, as it was after
		Session s;
		s.c[5] = base;
		s.p.give(s.c);
		tape8::AutoInput& k = s.in[1][1];
		s.run(4.0, [](double) {}, 5);
		k.moves = 1;
		k.param = tape8::curve::at(base, 4.0, false);
		k.held = true;
		s.run(8.0, [&](double b) { k.param = 0.4f + 0.3f * (float)std::sin(b); }, 5);
		k.held = false;
		s.run(12.0, [](double) {}, 5);
		s.finish(5);
		check(s.undos == 1, "a gesture is one undo");
		check(s.worst(5, 4.0, 8.0) < 0.0065f, "the curve is what was heard");
		check(near(tape8::curve::at(s.c[5], 3.0, false), tape8::curve::at(base, 3.0, false)) && near(tape8::curve::at(s.c[5], 10.0, false), tape8::curve::at(base, 10.0, false), 1e-3f), "nothing changes outside the gesture");
	}
	for (int type = 0; type < 4; ++type) {  // a voltage: slow LFO, fast one, random steps, noise
		Session s;
		const int lane = 9;
		s.range[lane] = R_BI5V;
		tape8::AutoInput& k = s.in[2][1];
		k.param = 0.3f;
		srand(type);
		float held = 0.f;
		int n = 0;
		auto f = [&](double b) {
			if (++n % 400 == 0 || type == 3)
				held = rand() / (float)RAND_MAX;
			const float x = type == 0 ? 0.5f + 0.5f * (float)std::sin(b * 0.8) : type == 1 ? 0.5f + 0.4f * (float)std::sin(b * 60.0) : held;
			k.take = travel(R_BI5V, volts(R_BI5V, x));
			k.taking = b >= 2.0 && b < 14.0;
		};
		s.run(16.0, f, lane);
		s.finish(lane);
		const float w = s.worst(lane, 2.0, 14.0);
		check(s.undos == 1, "a take is one undo");
		check(w <= 0.00501f, "within 0.5 % of the input");
		check(near(tape8::curve::at(s.c[lane], 1.0, false), 0.3f), "the knob before it");
		for (size_t i = 1; i < s.c[lane].size(); ++i)
			check(s.c[lane][i - 1].t <= s.c[lane][i].t, "points in order");
		if (type == 0)
			check(s.c[lane].size() < 60, "few points for a slow LFO");
		printf("  take %d: %d points for %d steps, worst %.4f\n", type, (int)s.c[lane].size(), (int)s.heard.size(), w);
	}
	{  // a loop: each pass replaces the one before, the take never stops
		Session s;
		tape8::AutoInput& k = s.in[0][0];
		k.taking = true;
		for (int pass = 0; pass < 3; ++pass) {
			s.heard.clear();
			s.run(8.0, [&](double b) { k.take = 0.1f * (float)(pass + 1) + 0.05f * (float)b; });
			s.at.beat -= 4.0;
		}
		s.finish();
		check(s.undos == 3, "a pass is one undo");
		check(s.worst(0, 4.01, 7.99) < 0.006f, "the last pass stays");
		check(near(tape8::curve::at(s.c[0], 1.0, false), 0.15f, 6e-3f), "what comes before the loop too");
	}
	{  // STOP, AUTO and R
		Session s;
		tape8::AutoInput& k = s.in[0][0];
		k.taking = true;
		k.take = 0.9f;
		s.at.write = false;
		s.run(1.0, [](double) {});
		check(s.c[0].empty() && near(s.volt, 0.f), "AUTO off: nothing is written, the knob is heard");
		s.at.write = true;
		s.run(2.0, [&](double b) { k.take = 0.9f * (float)(b - 1.0); });
		check(near(s.volt, 9.f, 2e-2f), "the input is heard while it is written");
		s.at.roll = false;
		s.finish();
		const Curve c = s.c[0];
		check(!c.empty() && near(c.back().v, 0.9f, 2e-3f) && c.back().t > 1.99 && c.back().t < 2.01, "written until STOP");
		s.at.beat = 0.5;
		s.step();
		s.step();
		check(near(s.volt, 0.f, 1e-3f) && s.c[0] == c, "then the curve is heard");
	}
	{  // from the very start: nothing of the knob before it
		Session s;
		s.at.roll = false;
		s.step();
		s.at.beat = 0.0004;  // the head leaves a little before Tape 8 says so
		s.step();
		s.at.roll = true;
		s.at.beat = 0.0019;  // what Tape 8 says first
		s.in[0][0].taking = true;
		s.run(2.0, [&](double b) { s.in[0][0].take = 0.5f + 0.2f * (float)b; });
		s.finish();
		check(s.c[0].size() == 2 && s.c[0][0].t == 0.0 && near(s.c[0][0].v, 0.5f, 1e-3f), "a take from bar 1 starts at bar 1");
	}
	{  // a controller: the knob only moves, without a hand on it
		Session s;
		tape8::AutoInput& k = s.in[0][0];
		s.run(2.0, [&](double b) { k.param = b < 1.0 ? 0.f : 0.5f * (float)(b - 1.0); });
		s.run(6.0, [](double) {});
		s.finish();
		check(s.undos == 1 && s.worst(0, 1.05, 2.9) < 0.0065f && near(s.c[0].back().v, 0.5f, 1e-2f), "MIDI: until the knob is still");
		check(s.c[0].back().t < 3.3, "MIDI: half a second");
	}
	{  // the GUI is stuck for five seconds: four LFOs are not lost
		Session s;
		s.stall = 7500;
		for (int c = 0; c < 4; ++c)
			s.in[3][c].taking = true;
		s.run(16.0, [&](double b) {
			for (int c = 0; c < 4; ++c)
				s.in[3][c].take = 0.5f + 0.4f * (float)std::sin(b * (5.0 + c));
		}, 15);
		s.finish(15);
		check(s.worst(15, 0.1, 15.9) <= 0.00501f, "nothing lost while the GUI is stuck");
		check(s.undos == 1 && !s.c[12].empty() && !s.c[13].empty() && !s.c[14].empty(), "four CVs, one undo");
	}
	check(takes(1, 2, 2) && !takes(1, 2, 0) && !takes(0, 0, 0) && takes(4, 2, 0) && takes(2, 3, 1) && !takes(2, 2, 2) && takes(16, 0, 3), "mono: TO, polyphonic: A to D");
}

static void copies() {
	srand(3);
	for (int n = 0; n < 400; ++n) {
		Curve c[2];
		for (Curve& x : c)
			for (int i = rand() % 12; i > 0; --i) {
				const double t = rand() % 32 * 0.5;
				x.insert(std::upper_bound(x.begin(), x.end(), t, tape8::curve::after), P(t, rand() % 11 * 0.1f));
			}
		if (c[0].empty())
			continue;
		const double a = rand() % 16, len = 1 + rand() % 8, to = rand() % 20;
		const float manual = 0.37f;
		const tape8::AutoSeg seg = tape8::curve::extract(c[0], a, a + len, false);
		const Curve o = pasted(c[1], to, len, seg, manual);
		bool in = true, out = true, order = true;
		for (double t = 0.01; t < 32.0; t += 0.0937) {
			const float v = tape8::curve::at(o, t, false, true, manual);
			if (t > to && t < to + len)
				in = in && near(v, tape8::curve::at(c[0], t - to + a, false), 1e-3f);
			else
				out = out && near(v, tape8::curve::at(c[1], t, false, true, manual), 1e-3f);
		}
		for (size_t i = 1; i < o.size(); ++i)
			order = order && o[i - 1].t <= o[i].t;
		check(in, "what is pasted is what was copied");
		check(out, "nothing changes outside what is pasted");
		check(order, "pasted points in order");
	}
	const Curve g = gate(Curve(), 1.0, 2.0, 1.f, 0.f);
	check(highs(pasted(g, 4.0, 4.0, tape8::curve::extract(g, 0.0, 4.0, false), 0.f), 0, 16) == Spans({{1.0, 2.0}, {5.0, 6.0}}), "a gate is duplicated");
}

static void gates() {
	Curve c = gate(Curve(), 1.0, 2.0, 1.f, 0.f);
	check(highs(c, 0, 16) == Spans({{1.0, 2.0}}), "a passage");
	c = gate(c, 2.0, 3.0, 1.f, 0.f);
	check(highs(c, 0, 16) == Spans({{1.0, 3.0}}) && c.size() == 4, "the next one joins it");
	c = gate(c, 1.5, 2.5, 0.f, 0.f);
	check(highs(c, 0, 16) == Spans({{1.0, 1.5}, {2.5, 3.0}}), "a hole");
	check(highs(c, 1.25, 2.75) == Spans({{1.25, 1.5}, {2.5, 2.75}}), "what is in sight");
	check(highs(cleared(c, 1.25, 2.0, R_GATE), 0, 16) == Spans({{1.0, 2.0}, {2.5, 3.0}}), "cleared: it stays as it was");
	check(gate(gate(Curve(), 0.0, 1.0, 1.f, 0.f), 0.0, 1.0, 0.f, 0.f).empty(), "drawn and removed: no curve");
	check(highs(gate(Curve(), 1.0, 2.0, 0.f, 1.f), 0, 4) == Spans({{0.0, 1.0}, {2.0, 4.0}}), "knob up: a hole");
	check(highs({P(0, 0.f), P(4, 1.f), P(8, 0.f)}, 0, 16) == Spans({{2.0, 6.0}}), "another range becomes a gate");
	Curve r = cleared({P(0, 0.f), P(1, 1.f), P(2, 0.f), P(4, 1.f)}, 0.5, 3.0, R_10V);
	check(near(tape8::curve::at(r, 1.0, false), 0.5f) && near(tape8::curve::at(r, 3.5, false), 0.75f) && near(tape8::curve::at(r, 0.25, false), 0.25f), "cleared: a straight line");

	srand(1);  // against a plain list of cells
	for (int n = 0; n < 300; ++n) {
		const float manual = (float)(rand() % 2);
		bool cell[16];
		std::fill(cell, cell + 16, manual > 0.5f);
		Curve g;
		for (int k = 0; k < 12; ++k) {
			const int a = rand() % 16, e = a + 1 + rand() % (16 - a), v = rand() % 2;
			std::fill(cell + a, cell + e, v != 0);
			g = gate(g, a, e, (float)v, manual);
			bool same = true;
			for (int i = 0; i < 16; ++i)
				for (double d : {0.0, 0.5, 0.99})
					same = same && (tape8::curve::at(g, i + d, false, true, manual) > 0.5f) == cell[i];
			for (size_t i = 1; i < g.size(); ++i)
				same = same && g[i - 1].t <= g[i].t;
			check(same, "gates drawn over one another");
		}
	}
}

int main() {
	curves();
	writing();
	copies();
	gates();
	const float lo[] = {0, 0, 0, -5, -1, 0}, hi[] = {10, 5, 1, 5, 1, 10};
	for (int r = 0; r < RANGES; ++r) {
		check(near(volts(r, 0.f), lo[r]) && near(volts(r, 1.f), hi[r]), "ends of the range");
		check(near(volts(r, -1.f), lo[r]) && near(volts(r, 2.f), hi[r]), "never beyond the range");
		check(near(volts(r, home(r)), 0.f), "home is 0 V");
		for (int i = 0; i <= 100 && r != R_GATE; ++i)
			check(near(travel(r, volts(r, i / 100.f)), i / 100.f), "volts and back");
		check(travel(r, -50.f) == 0.f && travel(r, 50.f) == 1.f, "input limited to the range");
	}
	check(volts(R_GATE, 0.4f) == 0.f && volts(R_GATE, 0.6f) == 10.f, "a gate is 0 or 10 V");

	float v = -1.f;
	check(parse(R_BI5V, "-2.5", v) && near(v, 0.25f), "typed value");
	check(parse(R_10V, " 3 V", v) && near(v, 0.3f), "typed value with its unit");
	check(!parse(R_10V, "abc", v) && !parse(R_10V, "", v) && !parse(R_10V, "nan", v), "not a number");
	check(voltText(-0.001f, 2) == "0.00 V" && voltText(-2.5f, 2) == "-2.50 V" && voltText(6.37f, 1) == "6.4 V", "text of a voltage");

	check(shorten("RESONANCE", 5) == "RESON" && shorten("FM AMOUNT", 3) == "FM" && shorten("AB", 9) == "AB" && shorten("AB", -2) == "", "short names");
	check(shorten("\xc3\x89T\xc3\x89", 2) == "\xc3\x89T", "accents are not cut in two");
	check(fromPort("CUTOFF CV") == "CUTOFF" && fromPort("FILTER MOD CV INPUT") == "FILTER" && fromPort("CUTOFF FREQUENCY CV") == "CUTOFF FREQ" && fromPort("CV") == "CV" && fromPort("") == "", "names of inputs");

	for (float sr : {44100.f, 48000.f, 192000.f}) {
		Out o;
		o.aim(3.f, false, 32, sr);
		check(o.next() == 3.f, "the first value is there at once");
		float most = 0.f, last = 3.f, t5 = -1.f;
		for (int i = 0; i < (int)(0.05f * sr); ++i) {
			if (i % 32 == 0)
				o.aim(10.f, false, 32, sr);
			const float x = o.next();
			most = std::max(most, std::fabs(x - last));
			last = x;
			check(x <= 10.0001f, "no overshoot");
			if (t5 < 0.f && x > 9.65f)
				t5 = i / sr;
		}
		check(most < 7.f * 0.03f, "no step when a knob jumps");
		check(t5 > 0.f && t5 < 0.0065f, "there in about 5 ms");
		check(near(last, 10.f, 1e-3f), "and exactly");
		o.aim(0.f, true, 32, sr);
		check(o.next() == 0.f, "a gate falls at once");
	}
	// The two modules may come from two builds: this layout is a contract
	typedef tape8::Link K;
	check(offsetof(K, magic) == 0 && offsetof(K, version) == 4 && offsetof(K, beat) == 8 && offsetof(K, bpm) == 16 && offsetof(K, flags) == 24, "link: layout (audio)");
	check(offsetof(K, asks) == 40 && offsetof(K, title) == 44 && offsetof(K, viewStart) == 112 && offsetof(K, askStart) == 152 && sizeof(K) == 184, "link: layout (GUI)");
	if (fails)
		printf("  link: %d %d %d %d %d\n", (int)offsetof(K, asks), (int)offsetof(K, title), (int)offsetof(K, viewStart), (int)offsetof(K, askStart), (int)sizeof(K));
	printf("%d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
