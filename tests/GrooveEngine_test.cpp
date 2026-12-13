// Tests hors Rack du moteur GrooveDrums.
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/GrooveEngine_test.cpp -o groove_test && ./groove_test
#include "GrooveEngine.hpp"
#include <cstdio>
#include <cstring>

using namespace groove;

static int failures = 0;
#define CHECK(cond, ...)                                       \
	do {                                                       \
		if (!(cond)) {                                         \
			++failures;                                        \
			std::printf("FAIL %s:%d: ", __FILE__, __LINE__);   \
			std::printf(__VA_ARGS__);                          \
			std::printf("\n");                                 \
		}                                                      \
	} while (0)

static void testBank() {
	for (int st = 0; st < NUM_STYLES; ++st)
		for (int i = 0; i < NUM_INSTR; ++i)
			for (int v = 0; v < NUM_VARIANTS; ++v) {
				const PatternDef& d = STYLES[st].pat[i][v];
				Line l;
				int la = compileLine(d.a, l);
				CHECK(la == 16 || la == 32, "%s/%s/%s: line a length %d", STYLES[st].name, d.name, d.a, la);
				if (i == I_HATS) {
					int lb = compileLine(d.b, l);
					CHECK(lb == la, "%s/%s: OH length %d != CH length %d", STYLES[st].name, d.name, lb, la);
				} else {
					CHECK(d.b == nullptr, "%s/%s: unexpected second line", STYLES[st].name, d.name);
				}
				if (i == I_KICK) {
					Line k;
					compileLine(d.a, k);
					CHECK(k.on & 1u, "%s/%s: kick without step 0", STYLES[st].name, d.name);
				}
			}
}

// Variation 0, Shift 0, Len auto : la mesure jouée est exactement le pattern (X et x).
static void testVariationZeroIsExact() {
	Engine e;
	for (int st = 0; st < NUM_STYLES; ++st)
		for (int i = 0; i < NUM_INSTR; ++i)
			for (int v = 0; v < NUM_VARIANTS; ++v) {
				e.style = st;
				e.track[i] = TrackParams();
				e.track[i].variant = v;
				const Pattern& p = e.bank[st][i][v];
				for (uint32_t bar = 0; bar < 8; ++bar) {
					Bar b = e.buildBar(i, bar);
					const int off = (int)((bar * 16u) % (uint32_t)p.length);
					uint32_t want0 = (p.line[0].on >> off) & 0xFFFFu;
					uint32_t want1 = (p.line[1].on >> off) & 0xFFFFu;
					if (i == I_HATS) want0 &= ~want1;
					CHECK(b.on[0] == want0 && b.on[1] == want1, "%s/%d/%d bar %u differs", STYLES[st].name, i, v, bar);
				}
			}
}

static void testDeterministicAndKickStepZero() {
	Engine e;
	e.seed = 1234;
	for (int st = 0; st < NUM_STYLES; ++st)
		for (int v = 0; v < NUM_VARIANTS; ++v) {
			e.style = st;
			for (int i = 0; i < NUM_INSTR; ++i) {
				e.track[i].variant = v;
				e.track[i].variation = 1.f;
			}
			for (uint32_t bar = 0; bar < 64; ++bar) {
				Bar a = e.buildBar(I_KICK, bar), b = e.buildBar(I_KICK, bar);
				CHECK(a.on[0] == b.on[0] && a.acc[0] == b.acc[0], "non deterministic");
				CHECK(a.on[0] & 1u, "kick step 0 dropped (style %d variant %d bar %u)", st, v, bar);
				Bar h = e.buildBar(I_HATS, bar);
				CHECK((h.on[0] & h.on[1]) == 0, "CH and OH on the same step");
				CHECK((h.acc[0] & ~h.on[0]) == 0 && (h.acc[1] & ~h.on[1]) == 0, "accent without hit");
			}
		}
}

// Les ghosts apparaissent de façon monotone avec Variation (zone 0..1/3, sans mutation).
static void testGhostMonotonic() {
	Engine e;
	e.style = 0;
	e.track[I_HATS].variant = 2;  // Deep House / Shuffle : beaucoup de 'g'
	for (uint32_t bar = 0; bar < 32; ++bar) {
		uint32_t prev = 0;
		for (int k = 0; k <= 10; ++k) {
			e.track[I_HATS].variation = 0.033f * k;
			Bar b = e.buildBar(I_HATS, bar);
			CHECK((b.on[0] & prev) == prev, "ghost disappeared when raising variation");
			prev = b.on[0];
		}
	}
}

static void testFill() {
	Engine e;
	e.track[I_SNARE].variation = 0.f;
	Bar plain = e.buildBar(I_SNARE, 5);
	e.fillBar = 5;
	Bar filled = e.buildBar(I_SNARE, 5);
	CHECK(popcount16(filled.on[0]) > popcount16(plain.on[0]), "forced fill adds nothing");
	// Variation max : fill garanti sur la 8e mesure
	e.fillBar = -1;
	e.track[I_SNARE].variation = 1.f;
	int fills = 0;
	for (uint32_t bar = 7; bar < 800; bar += 8) fills += e.fillLevel(I_SNARE, bar, 1.f) == 2;
	CHECK(fills == 100, "expected a big fill on every 8th bar at variation 100%% (got %d/100)", fills);
}

static void testShiftLen() {
	Engine e;
	e.style = 0;
	e.track[I_CLAP].variant = 0;  // ....X.......X...
	e.track[I_CLAP].shift = 1;
	Bar b = e.buildBar(I_CLAP, 0);
	CHECK(b.on[0] == (bit(5) | bit(13)), "shift +1 should move clap to 5 and 13 (got %04x)", b.on[0]);
	e.track[I_CLAP].shift = 0;
	e.track[I_CLAP].len = 8;  // ....X... répété
	b = e.buildBar(I_CLAP, 0);
	CHECK(b.on[0] == (bit(4) | bit(12)), "len 8 (got %04x)", b.on[0]);
	e.track[I_CLAP].len = 6;  // ....X. répété : 4, 10
	b = e.buildBar(I_CLAP, 0);
	CHECK(b.on[0] == (bit(4) | bit(10)), "len 6 (got %04x)", b.on[0]);
}

// Simulation complète : horloge interne, gates, humanize, choke.
static void testPlayback() {
	Engine e;
	Clock c;
	e.style = e.styleParam = 1;            // Classic House
	e.track[I_HATS].variant = 0;           // 909 16ths + OH offbeats
	e.humanize = 1.f;
	c.reset();
	const double sr = 48000.0, dt = 1.0 / sr;
	int ticks = 0, kickEdges = 0, ohWhileCh = 0;
	bool prevKick = false;
	double lastTickT = 0.0, maxKickLag = 0.0;
	for (int n = 0; n < (int)(sr * 4.0); ++n) {  // 4 s à 124 BPM ≈ 2 mesures
		if (c.process(dt, false, false, 124.f, 2)) {
			e.tick(c.stepPeriod);
			++ticks;
			lastTickT = n * dt;
		}
		e.process((float)dt);
		bool k = e.gateOut(V_KICK);
		if (k && !prevKick) {
			++kickEdges;
			double lag = n * dt - lastTickT;
			if (lag > maxKickLag) maxKickLag = lag;
		}
		prevKick = k;
		if (e.gateOut(V_OH) && e.gateOut(V_CH)) ++ohWhileCh;
	}
	const int expectedTicks = (int)(4.0 / (60.0 / (124.0 * 4.0))) + 1;
	CHECK(ticks == expectedTicks || ticks == expectedTicks - 1, "ticks %d, expected ~%d", ticks, expectedTicks);
	CHECK(kickEdges == (ticks + 3) / 4, "four on the floor: %d kicks for %d steps", kickEdges, ticks);
	CHECK(maxKickLag <= 0.0015 + 2 * dt, "kick humanize lag %.4f s > 1.5 ms", maxKickLag);
	CHECK(ohWhileCh == 0, "OH gate still high while CH plays (choke)");
}

static void testExternalClock() {
	Clock c;
	c.reset();
	const double dt = 1.0 / 48000.0;
	const int period = 4800;  // 10 impulsions / s
	// x2 : 2 pas par impulsion
	int ticks = 0;
	for (int n = 0; n < period * 20; ++n) ticks += c.process(dt, true, n % period == 0, 120.f, 3);
	CHECK(ticks == 40 || ticks == 39, "x2: %d ticks for 20 pulses", ticks);
	// /6 (24 ppqn) : 1 pas toutes les 6 impulsions
	c.reset();
	ticks = 0;
	for (int n = 0; n < period * 24; ++n) ticks += c.process(dt, true, n % period == 0, 120.f, 6);
	CHECK(ticks == 4, "/6: %d ticks for 24 pulses", ticks);
	// horloge patchée mais arrêtée : aucun pas
	c.reset();
	ticks = 0;
	for (int n = 0; n < 48000 * 5; ++n) ticks += c.process(dt, true, false, 120.f, 2);
	CHECK(ticks == 0, "stopped external clock produced %d ticks", ticks);
}

static void printStyle(int st) {
	Engine e;
	e.style = st;
	e.seed = 42;
	std::printf("\n== %s, variation 70%%, 8 bars (variant 1) ==\n", STYLES[st].name);
	const char* names[5] = {"KICK ", "SNARE", "CLAP ", "CH   ", "OH   "};
	for (int i = 0; i < NUM_INSTR; ++i) e.track[i].variation = 0.7f;
	for (int vce = 0; vce < 5; ++vce) {
		std::printf("%s ", names[vce]);
		const int instr = vce < 3 ? vce : I_HATS, l = vce == V_OH ? 1 : 0;
		for (uint32_t bar = 0; bar < 8; ++bar) {
			Bar b = e.buildBar(instr, bar);
			for (int s = 0; s < 16; ++s)
				std::putchar(((b.acc[l] >> s) & 1u) ? 'X' : ((b.on[l] >> s) & 1u) ? 'x' : '.');
			std::putchar('|');
		}
		std::putchar('\n');
	}
}

int main(int argc, char** argv) {
	testBank();
	testVariationZeroIsExact();
	testDeterministicAndKickStepZero();
	testGhostMonotonic();
	testFill();
	testShiftLen();
	testPlayback();
	testExternalClock();
	if (argc > 1 && std::strcmp(argv[1], "-v") == 0)
		for (int st = 0; st < NUM_STYLES; ++st) printStyle(st);
	std::printf("%s (%d failure(s))\n", failures ? "FAILED" : "OK", failures);
	return failures ? 1 : 0;
}
