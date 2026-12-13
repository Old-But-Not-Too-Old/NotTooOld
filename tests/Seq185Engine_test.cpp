// Tests hors Rack du moteur Seq185.
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Seq185Engine_test.cpp -o seq185_test && ./seq185_test -v
// Horloge simulée : sample rate 1 kHz (1 ms = 1 échantillon), une impulsion toutes les 100 échantillons.
#include "Seq185Engine.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace seq185;

static int failures = 0;
static bool verbose = false;
#define CHECK(cond, ...)                                     \
	do {                                                     \
		if (!(cond)) {                                       \
			++failures;                                      \
			std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
			std::printf(__VA_ARGS__);                        \
			std::printf("\n");                               \
		}                                                    \
	} while (0)

static const int PERIOD = 100;

struct Step {
	int stageA, stageB;
	int rises1, rises2;  // rising edges of GATE 1 / GATE 2 during the pulse
	int high1;           // samples GATE 1 is high during the pulse
	bool eoc;
	float cv1, cv2;      // read 2 ms after the pulse
};

static void initEngine(Engine& e) {
	e = Engine();
	e.setSampleRate(1000.f);
	for (int s = 0; s < NUM_STAGES; ++s)
		e.p.stage[s].pitch = 0.f;
	e.p.scale = 0;  // free: easy CV checks
	e.update();
}

// Runs n clock pulses (external clock) and records each one.
static std::vector<Step> run(Engine& e, int n) {
	std::vector<Step> out;
	bool last1 = e.gate1, last2 = e.gate2;
	for (int i = 0; i < n; ++i) {
		Step st = Step();
		for (int t = 0; t < PERIOD; ++t) {
			e.process(true, t == 0);
			if (t == 0) {
				st.stageA = e.stageA();
				st.stageB = e.stageB();
			}
			if (e.gate1 && !last1)
				++st.rises1;
			if (e.gate2 && !last2)
				++st.rises2;
			if (e.gate1)
				++st.high1;
			if (e.eoc)
				st.eoc = true;
			if (t == 2) {
				st.cv1 = e.cv1;
				st.cv2 = e.cv2;
			}
			last1 = e.gate1;
			last2 = e.gate2;
		}
		out.push_back(st);
	}
	return out;
}

static std::string stagesStr(const std::vector<Step>& v, bool b = false) {
	std::string s;
	for (const Step& st : v) {
		const int x = b ? st.stageB : st.stageA;
		s += x < 0 ? '-' : (char)('1' + x);
	}
	return s;
}
static std::string gatesStr(const std::vector<Step>& v, bool two = false) {
	std::string s;
	for (const Step& st : v) {
		const int r = two ? st.rises2 : st.rises1;
		s += r > 0 ? 'X' : (st.high1 > 0 && !two ? '=' : '.');
	}
	return s;
}
static std::string eocStr(const std::vector<Step>& v) {
	std::string s;
	for (const Step& st : v)
		s += st.eoc ? 'E' : '.';
	return s;
}

static void show(const char* name, const std::vector<Step>& v, bool withB = false) {
	if (!verbose)
		return;
	std::printf("-- %s\n   stage A %s\n   gate  1 %s\n   eoc     %s\n", name, stagesStr(v).c_str(), gatesStr(v).c_str(),
	            eocStr(v).c_str());
	if (withB)
		std::printf("   stage B %s\n   gate  2 %s\n", stagesStr(v, true).c_str(), gatesStr(v, true).c_str());
}

#define CHECK_STR(got, want) CHECK(std::string(got) == std::string(want), "got %s want %s", std::string(got).c_str(), want)

static void testDefault() {
	Engine e;
	initEngine(e);
	auto v = run(e, 17);
	show("default", v);
	CHECK_STR(stagesStr(v), "12345678123456781");
	CHECK_STR(gatesStr(v), "XXXXXXXXXXXXXXXXX");
	CHECK_STR(eocStr(v), "........E.......E");
	CHECK(v[1].high1 == 50, "gate time 50 %% -> 50 samples, got %d", v[1].high1);
}

static void testCounts() {
	Engine e;
	initEngine(e);
	e.p.stages = 3;
	e.p.stage[0].count = 3;
	e.p.stage[1].count = 1;
	e.p.stage[2].count = 2;
	auto v = run(e, 12);
	show("counts 3/1/2", v);
	CHECK_STR(stagesStr(v), "111233111233");
	CHECK_STR(eocStr(v), "......E.....");

	// COUNT CV offset
	initEngine(e);
	e.p.stages = 2;
	e.p.countOffset = 1;
	v = run(e, 6);
	CHECK_STR(stagesStr(v), "112211");
	e.p.countOffset = -20;  // clamped to 1
	v = run(e, 2);
	CHECK(v[0].stageA != v[1].stageA, "count clamped to 1");
}

static void testGateModes() {
	struct Case {
		int mode;
		const char* want;
	};
	const Case cases[] = {
		{GATE_OFF, "........"},    {GATE_SINGLE, "X......."}, {GATE_MULTI, "XXXXXXXX"},
		{GATE_DIV2, "X.X.X.X."},   {GATE_DIV3, "X..X..X."},  {GATE_DIV4, "X...X..."},
		{GATE_LONG, "X======="},
	};
	for (const Case& c : cases) {
		Engine e;
		initEngine(e);
		e.p.stages = 1;
		e.p.stage[0].count = 8;
		e.p.stage[0].gate = c.mode;
		auto v = run(e, 8);
		CHECK_STR(gatesStr(v), c.want);
	}
	// Long: released at gate time of the last pulse, low before the next stage
	{
		Engine e;
		initEngine(e);
		e.p.stages = 2;
		e.p.stage[0].count = 3;
		e.p.stage[0].gate = GATE_LONG;
		auto v = run(e, 4);
		show("long 3 + multi", v);
		CHECK_STR(gatesStr(v), "X==X");
		CHECK(v[0].high1 == 100 && v[1].high1 == 100 && v[2].high1 == 50, "long gate length %d %d %d", v[0].high1,
		      v[1].high1, v[2].high1);
	}
	// Long + slur: tied into the next stage (no new edge), and glide on it
	{
		Engine e;
		initEngine(e);
		e.p.stages = 2;
		e.p.slur = true;
		e.p.stage[0].count = 2;
		e.p.stage[0].gate = GATE_LONG;
		e.p.stage[1].gate = GATE_SINGLE;
		auto v = run(e, 4);
		show("long slur", v);
		CHECK(v[0].rises1 == 1 && v[1].rises1 == 0 && v[2].rises1 == 0, "slur: tied, got rises %d %d %d", v[0].rises1,
		      v[1].rises1, v[2].rises1);
		CHECK(v[1].high1 == 100 && v[2].high1 == 50, "slur: continuous gate %d %d", v[1].high1, v[2].high1);
		CHECK(v[3].rises1 == 1, "slur: new note after the single gate");
	}
	// Long + slur followed by an Off stage: gate falls at the next pulse
	{
		Engine e;
		initEngine(e);
		e.p.stages = 2;
		e.p.slur = true;
		e.p.stage[0].gate = GATE_LONG;
		e.p.stage[1].gate = GATE_OFF;
		auto v = run(e, 2);
		CHECK(v[0].high1 == 100 && v[1].high1 == 0, "slur then off: %d %d", v[0].high1, v[1].high1);
	}
	// Pattern
	{
		Engine e;
		initEngine(e);
		e.p.stages = 1;
		e.p.stage[0].count = 8;
		e.p.stage[0].gate = GATE_RANDOM;
		e.p.patternMode = true;
		auto v = run(e, 8);
		CHECK_STR(gatesStr(v), "X..XX...");
	}
	// Random: prob 0 / 1 / 0.5
	{
		Engine e;
		initEngine(e);
		e.p.stages = 1;
		e.p.stage[0].count = 8;
		e.p.stage[0].gate = GATE_RANDOM;
		e.p.prob = 0.f;
		CHECK_STR(gatesStr(run(e, 8)), "........");
		e.p.prob = 1.f;
		CHECK_STR(gatesStr(run(e, 8)), "XXXXXXXX");
		e.p.prob = 0.5f;
		int n = 0;
		for (const Step& st : run(e, 1000))
			n += st.rises1 > 0;
		CHECK(n > 400 && n < 600, "random 50 %%: %d / 1000", n);
	}
	// Multi with GATE TIME 95 %: still a new edge on every pulse
	{
		Engine e;
		initEngine(e);
		e.p.stages = 1;
		e.p.stage[0].count = 4;
		e.p.gateTime = 0.95f;
		auto v = run(e, 4);
		CHECK_STR(gatesStr(v), "XXXX");
		CHECK(v[2].high1 == 95, "gate 95 %%: %d", v[2].high1);
	}
}

static void testDirections() {
	Engine e;
	initEngine(e);
	e.p.stages = 4;
	e.p.mode = PLAY_REVERSE;
	auto v = run(e, 9);
	CHECK_STR(stagesStr(v), "432143214");
	CHECK_STR(eocStr(v), "....E...E");

	initEngine(e);
	e.p.stages = 4;
	e.p.mode = PLAY_PINGPONG;
	v = run(e, 13);
	show("ping-pong", v);
	CHECK_STR(stagesStr(v), "1234321234321");
	CHECK_STR(eocStr(v), "......E.....E");

	initEngine(e);
	e.p.stages = 4;
	e.p.mode = PLAY_PINGPONG;
	e.p.pingPongRepeat = true;
	v = run(e, 9);
	CHECK_STR(stagesStr(v), "123443211");

	initEngine(e);
	e.p.stages = 1;
	e.p.mode = PLAY_PINGPONG;
	CHECK_STR(stagesStr(run(e, 3)), "111");

	initEngine(e);
	e.p.stages = 5;
	e.p.mode = PLAY_RANDOM;
	v = run(e, 500);
	int hist[8] = {0};
	for (const Step& st : v)
		++hist[st.stageA];
	CHECK(hist[5] == 0 && hist[6] == 0 && hist[7] == 0, "random stays in 1..STAGES");
	for (int s = 0; s < 5; ++s)
		CHECK(hist[s] > 60, "random: stage %d played %d times", s + 1, hist[s]);
}

static void testFixed() {
	Engine e;
	initEngine(e);
	e.p.fixed = true;
	e.p.stages = 2;  // loop of 8 pulses whatever the counts
	e.p.stage[0].count = 3;
	e.p.stage[1].count = 2;
	e.p.stage[2].count = 4;
	auto v = run(e, 17);
	show("fixed 2x4", v);
	CHECK_STR(stagesStr(v), "11122333111223331");
	CHECK_STR(eocStr(v), "........E.......E");
}

static void testSplit() {
	// Series AAAB (manual example: split at 5, A x3, B x1)
	Engine e;
	initEngine(e);
	e.p.split = SPLIT_SERIES;
	e.p.splitAt = 5;
	e.p.aRep = 3;
	e.p.bRep = 1;
	auto v = run(e, 20);
	show("series AAAB", v);
	CHECK_STR(stagesStr(v), "12341234123456781234");
	CHECK_STR(eocStr(v), "................E...");

	// Series with STAGES < SPLIT AT: A only, clamped to STAGES
	initEngine(e);
	e.p.split = SPLIT_SERIES;
	e.p.splitAt = 5;
	e.p.stages = 3;
	CHECK_STR(stagesStr(run(e, 7)), "1231231");

	// Parallel: B REP multiplies B's counts
	initEngine(e);
	e.p.split = SPLIT_PARALLEL;
	e.p.splitAt = 5;
	e.p.bRep = 2;
	for (int s = 0; s < NUM_STAGES; ++s)
		e.p.stage[s].pitch = 0.1f * (float)s;  // range 2 V -> stage s = 0.2*s V
	e.update();
	v = run(e, 9);
	show("parallel, B x2", v, true);
	CHECK_STR(stagesStr(v), "123412341");
	CHECK_STR(stagesStr(v, true), "556677885");
	CHECK_STR(gatesStr(v, true), "XXXXXXXXX");
	CHECK(std::fabs(v[2].cv2 - 1.0f) < 1e-4f && std::fabs(v[2].cv1 - 0.4f) < 1e-4f, "parallel CVs %f %f", v[2].cv1,
	      v[2].cv2);

	// B transposes A
	e.p.bTransposesA = true;
	initEngine(e);
	e.p.split = SPLIT_PARALLEL;
	e.p.bTransposesA = true;
	e.p.stage[0].pitch = 0.25f;  // 0.5 V
	e.p.stage[4].pitch = 0.5f;   // 1 V
	e.update();
	v = run(e, 1);
	CHECK(std::fabs(v[0].cv1 - 1.5f) < 1e-4f, "B transposes A: %f", v[0].cv1);

	// B gate resets A: B = stage 5 only (count 3, single), A restarts with each B note
	initEngine(e);
	e.p.split = SPLIT_PARALLEL;
	e.p.splitAt = 5;
	e.p.stages = 5;
	e.p.bResetsA = true;
	e.p.stage[4].count = 3;
	e.p.stage[4].gate = GATE_SINGLE;
	v = run(e, 9);
	show("B gate resets A", v, true);
	CHECK_STR(stagesStr(v), "123123123");

	// not parallel: CV2 = AUX, GATE2 = accent (AUX >= 50 %)
	initEngine(e);
	e.p.stages = 2;
	e.p.stage[0].aux = 0.8f;
	e.p.stage[1].aux = 0.2f;
	e.update();
	v = run(e, 2);
	CHECK(std::fabs(v[0].cv2 - 8.f) < 1e-4f && std::fabs(v[1].cv2 - 2.f) < 1e-4f, "aux on CV2 %f %f", v[0].cv2, v[1].cv2);
	CHECK(v[0].rises2 == 1 && v[1].rises2 == 0, "accent gate");
}

static void testResetAndRun() {
	Engine e;
	initEngine(e);
	run(e, 3);
	e.reset();
	auto v = run(e, 2);
	CHECK_STR(stagesStr(v), "12");

	// reset + clock on the same sample -> stage 1
	initEngine(e);
	run(e, 5);
	e.reset();
	e.process(true, true);
	CHECK(e.stageA() == 0, "reset + clock: stage %d", e.stageA() + 1);

	// stopped: clocks ignored, gates low
	initEngine(e);
	run(e, 2);
	e.setRunning(false);
	auto s = run(e, 3);
	CHECK(s[0].high1 == 0 && s[2].stageA == 1, "stopped");
	e.setRunning(true);
	CHECK_STR(stagesStr(run(e, 1)), "3");
}

static void testInternalClockAndX2() {
	Engine e;
	initEngine(e);
	e.setSampleRate(48000.f);
	e.p.tempo = 120.f;  // 8 pulses / s
	int clocks = 0;
	bool last = false;
	for (int i = 0; i < 48000; ++i) {
		e.process(false, false);
		if (e.clockOut && !last)
			++clocks;
		last = e.clockOut;
	}
	CHECK(clocks == 8, "internal clock 120 BPM: %d pulses / s", clocks);

	initEngine(e);
	e.p.clockX2 = true;
	auto v = run(e, 4);  // 4 external pulses -> 8 steps (stage advances twice per pulse after the 1st)
	CHECK(e.stageA() >= 6, "clock x2: stage %d", e.stageA() + 1);
	(void)v;
}

static void testQuantizer() {
	CHECK(std::fabs(quantize(0.37f, 0, 0) - 0.37f) < 1e-6f, "off");
	CHECK(std::fabs(quantize(1.f / 12.f, 2, 0) - 0.f) < 1e-6f, "major: C# -> C (tie lower)");
	CHECK(std::fabs(quantize(3.f / 12.f, 2, 0) - 2.f / 12.f) < 1e-6f, "major: D# -> D");
	CHECK(std::fabs(quantize(6.4f / 12.f, 2, 0) - 7.f / 12.f) < 1e-6f, "major: ~F#+ -> G");
	CHECK(std::fabs(quantize(1.f / 12.f, 2, 1) - 1.f / 12.f) < 1e-6f, "C# major: C# kept");
	CHECK(std::fabs(quantize(-0.1f, 11, 0) - (-2.f / 12.f)) < 1e-6f, "penta minor below 0: Bb");
	for (int sc = 1; sc < NUM_SCALES; ++sc)
		for (int root = 0; root < 12; ++root)
			for (int n = -24; n < 60; ++n) {
				const float q = quantize(n / 12.f + 0.013f, sc, root);
				const int qn = (int)std::lround(q * 12.f);
				const int deg = ((qn - root) % 12 + 12) % 12;
				CHECK((SCALE_MASKS[sc] >> deg) & 1u, "scale %d root %d note %d -> out of scale", sc, root, n);
				CHECK(std::abs(qn - n) <= 3, "scale %d: too far", sc);
			}

	// transpose after (chromatic) / before (stays in scale)
	Engine e;
	initEngine(e);
	e.p.scale = 2;               // major
	e.p.stage[0].pitch = 0.5f;   // 1 V = C
	e.p.transpose = 1.f / 12.f;  // +1 semitone
	e.update();
	auto v = run(e, 1);
	CHECK(std::fabs(v[0].cv1 - 13.f / 12.f) < 1e-4f, "transpose after: %f", v[0].cv1);
	e.p.transposeBeforeQuant = true;
	e.update();
	e.process(true, false);
	CHECK(std::fabs(e.cv1 - 1.f) < 1e-4f, "transpose before: %f", e.cv1);
}

static void testGlide() {
	Engine e;
	initEngine(e);
	e.p.stages = 2;
	e.p.stage[1].pitch = 0.5f;  // 1 V
	e.p.stage[1].glide = true;
	e.p.porta = 0.3f;
	e.update();
	auto v = run(e, 2);
	CHECK(v[1].cv1 > 0.f && v[1].cv1 < 0.1f, "glide starts slowly: %f", v[1].cv1);
	for (int i = 0; i < 400; ++i)
		e.process(true, false);
	CHECK(std::fabs(e.cv1 - 1.f) < 0.01f, "glide reaches target: %f", e.cv1);
	v = run(e, 1);  // stage 1 without glide: jump
	CHECK(std::fabs(v[0].cv1) < 1e-6f, "no glide -> jump: %f", v[0].cv1);
}

int main(int argc, char** argv) {
	verbose = argc > 1 && std::strcmp(argv[1], "-v") == 0;
	testDefault();
	testCounts();
	testGateModes();
	testDirections();
	testFixed();
	testSplit();
	testResetAndRun();
	testInternalClockAndX2();
	testQuantizer();
	testGlide();
	if (failures)
		std::printf("%d FAILURE(S)\n", failures);
	else
		std::printf("all Seq185 engine tests passed\n");
	return failures ? 1 : 0;
}
