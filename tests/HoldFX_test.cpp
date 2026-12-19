// Banc de test hors Rack de HoldFX (docs/Specs/HoldFX_Specs.md, § 8).
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/HoldFX_test.cpp -o holdfx_test
//   ./holdfx_test            tests automatiques
//   ./holdfx_test -v         + mesures (sauts, niveaux, temps de calcul)
//   ./holdfx_test render <in.wav|drone|beat> <out.wav> fx=<nom> [p1=0..1 p2=0..1 fade=s on=1 off=5 bpm=120 len=10]
//       noms : freeze roll tape gate drive crush filter delay eq ; l'effet est tenu de `on` à `off` (s) ;
//       p1 / p2 : potard du haut / du bas, de 0 (gauche) à 1 (droite) ; défauts du module sinon.
//       « drone » et « beat » synthétisent une source.
#include "HoldFxDsp.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace holdfx;

static const double kPi = 3.14159265358979323846;
static const float FS = 48000.f;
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
static const char* NAMES[NUM_SLOTS] = {"roll", "tape", "gate", "drive", "crush", "filter", "delay", "eq", "freeze"};

struct Rig {
	std::unique_ptr<Engine> e;
	long n = 0;
	explicit Rig(float fs = FS, float fade = 0.005f) : e(new Engine) {
		e->setSampleRate(fs);
		e->ctl.setFade(fade);
	}
	void pad(int s, bool d) {
		e->ctl.setPad(s, d);
		e->ctl.updateDemand();
	}
	void gate(int s, bool d) {
		e->ctl.setGate(s, d);
		e->ctl.updateDemand();
	}
	void latchClick() {
		e->ctl.setLatchButton(true);
		e->ctl.updateDemand();
		e->ctl.setLatchButton(false);
		e->ctl.updateDemand();
	}
	Frame run(float l, float r) {
		e->process(l, r);
		n++;
		return {l, r};
	}
	float sine(double f, float a = 5.f) const {
		return a * (float)std::sin(2.0 * kPi * f * (double)n / e->fs);
	}
	void silence(int k) {
		for (int i = 0; i < k; i++) run(0.f, 0.f);
	}
};

// ---------------------------------------------------------------------------------- contrôle
static void testControl() {
	{  // pad tenu, gate, latch
		Control c;
		c.setSampleRate(FS);
		c.setFade(0.005f);
		c.setPad(DRIVE, true);
		c.updateDemand();
		for (int i = 0; i < 300; i++) c.step();
		CHECK(c.st[DRIVE].on && c.st[DRIVE].env == 1.f, "hold");
		c.setPad(DRIVE, false);
		c.updateDemand();
		for (int i = 0; i < 300; i++) c.step();
		CHECK(!c.active(DRIVE), "release");
		// allumer LATCH verrouille les pads tenus
		c.setPad(EQ, true);
		c.setLatchButton(true);
		c.updateDemand();
		c.setLatchButton(false);
		c.setPad(EQ, false);
		c.updateDemand();
		c.step();
		CHECK(c.latch && c.st[EQ].latched && c.st[EQ].on, "latch keeps held pads");
		c.setPad(FREEZE, true);
		c.setPad(FREEZE, false);
		c.setPad(FREEZE, true);
		c.setPad(FREEZE, false);
		CHECK(!c.st[FREEZE].latched, "second press unlatches");
		c.setGate(CRUSH, true);
		c.updateDemand();
		c.step();
		CHECK(c.st[CRUSH].on, "gate works in latch mode");
		c.setLatchButton(true);
		c.setLatchButton(false);
		c.updateDemand();
		c.step();
		CHECK(!c.latch && !c.st[EQ].demand && c.st[CRUSH].on, "latch off releases the latched effects, not the gates");
	}
	{  // QUANT : départ sur la double croche, appui court = une double croche
		Control c;
		c.setSampleRate(FS);
		c.setFade(0.005f);
		c.setQuantButton(true);
		c.setQuantButton(false);
		for (int i = 0; i < 1000; i++) c.step();
		c.setPad(GATE, true);
		c.setPad(DRIVE, true);
		c.updateDemand();
		c.step();
		CHECK(c.st[GATE].pending && !c.st[GATE].on && c.st[DRIVE].on, "quant defers gate, not drive");
		c.setPad(GATE, false);
		c.updateDemand();
		int on = -1, off = -1;
		for (int i = 1002; i < 20000; i++) {
			c.step();
			if (on < 0 && c.st[GATE].on) on = i;
			if (on >= 0 && off < 0 && !c.st[GATE].on) off = i;
		}
		CHECK(std::abs(on - 6000) <= 1, "quantized start at %d", on);
		CHECK(std::abs(off - on - 6000) <= 1, "short press lasts %d", off - on);
	}
	{  // TAP
		Control c;
		c.setSampleRate(FS);
		for (int k = 0; k < 5; k++) {
			c.setTapButton(true);
			c.setTapButton(false);
			for (int i = 0; i < 32000; i++) c.step();
		}
		CHECK(std::fabs(c.clock.bpm() - 90.0) < 0.1, "tap tempo %f", c.clock.bpm());
	}
	// CLOCK : période, phase et nombre de doubles croches pour chaque résolution
	const double per[4] = {7000, 14000, 28000, 7000.0 / 6.0};
	for (int res = 0; res < 4; res++) {
		Clock k;
		k.setSampleRate(FS);
		k.resolution = res;
		k.setExternal(true);
		double next = 0.0;
		int ticks = 0;
		const int warm = 7000 * 16, total = warm + 7000 * 160;
		for (int i = 0; i < total; i++) {
			if (i >= next) {
				k.edge();
				next += per[res];
			}
			if (k.step() && i >= warm) ticks++;
		}
		CHECK(std::fabs(k.p16 - 7000.0) < 3.0, "res %d: period %f", res, k.p16);
		CHECK(std::abs(ticks - 160) <= 1, "res %d: %d ticks", res, ticks);
	}
}

// ---------------------------------------------------------------------------------- transparence
static void testTransparent() {
	Rig r;
	brever::XorShift rng;
	bool same = true;
	auto go = [&](int k) {
		for (int i = 0; i < k; i++) {
			const float a = 6.9f * rng.next(), b = 6.9f * rng.next();
			const Frame o = r.run(a, b);
			same = same && o.l == a && o.r == b;
		}
	};
	go(50000);
	CHECK(same, "dry path must be bit-exact");
	for (int s = 0; s < NUM_SLOTS; s++) r.pad(s, true);
	for (int i = 0; i < 20000; i++) r.run(5.f * rng.next(), 5.f * rng.next());
	for (int s = 0; s < NUM_SLOTS; s++) r.pad(s, false);
	for (int i = 0; i < 48000 * 12; i++) r.run(0.f, 0.f);
	CHECK(!r.e->tailActive(), "the delay must fall asleep");
	same = true;
	go(50000);
	CHECK(same, "dry path must be bit-exact after every effect has ended");
}

// ---------------------------------------------------------------------------------- clics
// Plus grand saut d'un échantillon à l'autre, rapporté à la pente de la sinusoïde d'entrée.
static void testClicks() {
	const double f = 220.0;
	const float slope = 5.f * (float)(2.0 * kPi * f / FS);
	const int onAt[] = {60000, 75000, 75100, 90000, 90500, 91111}, offAt[] = {74000, 75050, 89000, 90200, 91000, 120000};
	for (int s = 0; s < NUM_SLOTS; s++) {
		if (s == CRUSH) continue;  // les marches sont l'effet
		for (int fade = 0; fade < 2; fade++) {
			Rig r(FS, fade ? 0.2f : 0.005f);
			r.e->p.tapeTime = 0.f;
			r.e->p.tapeSpeed = 1.f;
			r.e->p.rollPitch = fade ? 1.f : 0.f;
			r.e->p.driveTone = 0.3f;
			float prev = 0.f, worst = 0.f;
			long at = 0;
			for (int i = 0; i < 200000; i++) {
				for (int k = 0; k < 6; k++) {
					if (i == onAt[k]) r.pad(s, true);
					if (i == offAt[k]) r.pad(s, false);
				}
				const float x = r.sine(f);
				const float y = r.run(x, x).l;
				if (std::fabs(y - prev) > worst) {
					worst = std::fabs(y - prev);
					at = i;
				}
				prev = y;
			}
			if (verbose) std::printf("  click %-7s fade %d: x%.2f at %ld\n", NAMES[s], fade, worst / slope, at);
			const float lim = s == GATE ? 3.5f : s == DRIVE ? 4.f : 3.f;
			CHECK(worst < lim * slope, "%s (fade %d): step x%.1f of the input slope at %ld", NAMES[s], fade, worst / slope, at);
		}
	}
}

// ---------------------------------------------------------------------------------- divisions
static void testTiming() {
	// DELAY : une impulsion, échos à T (gauche), 2T (droite), 3T (gauche)
	for (int d = 0; d < NUM_DELAY_DIV; d++) {
		Rig r;
		r.e->p.delayTime = d;
		r.e->p.delayFdbk = 0.5f;
		r.silence(1000);
		r.pad(DELAY, true);
		r.silence(1000);
		double len = 6000.0 * delayDiv(d);
		while (len > 192000.0) len *= 0.5;
		const int T = (int)(len + 0.5);
		r.run(4.f, 4.f);
		float pl = 0.f, pr = 0.f, p3 = 0.f;
		int il = 0, ir = 0, i3 = 0;
		for (int i = 1; i < 3 * T + 100; i++) {
			const Frame o = r.run(0.f, 0.f);
			if (i < T + 50 && std::fabs(o.l) > pl) pl = std::fabs(o.l), il = i;
			if (std::fabs(o.r) > pr) pr = std::fabs(o.r), ir = i;
			if (i > 2 * T + 50 && std::fabs(o.l) > p3) p3 = std::fabs(o.l), i3 = i;
		}
		CHECK(il == T && ir == 2 * T && i3 == 3 * T, "delay div %d: echoes at %d %d %d, T = %d", d, il, ir, i3, T);
		CHECK(std::fabs(pr / pl - 0.5f) < 0.01f && std::fabs(p3 / pl - 0.25f) < 0.01f, "delay feedback %f %f", pr / pl, p3 / pl);
	}
	// ROLL : la sortie est périodique, de période LEN, et l'attaque du fragment est intacte
	for (int d = 0; d < NUM_ROLL_DIV; d++) {
		Rig r;
		r.e->p.rollLen = d;
		brever::XorShift rng;
		std::vector<float> in;
		for (int i = 0; i < 230000; i++) {
			const float x = 5.f * rng.next();
			in.push_back(x);
			r.run(x, x);
		}
		r.pad(ROLL, true);
		const int T = (int)(6000.0 * rollDiv(d));
		std::vector<float> out;
		for (int i = 0; i < 3 * T + 500; i++) out.push_back(r.run(0.f, 0.f).l);
		float err = 0.f, err0 = 0.f;
		for (int i = T + 300; i < 2 * T; i++) err = std::max(err, std::fabs(out[(size_t)i] - out[(size_t)(i + T)]));
		for (int i = 300; i < T - T / 8 - 10; i++) err0 = std::max(err0, std::fabs(out[(size_t)i] - in[in.size() - (size_t)T + (size_t)i]));
		CHECK(err < 1e-3f, "roll div %d: not periodic (%f)", d, err);
		CHECK(err0 < 1e-3f, "roll div %d: fragment altered (%f)", d, err0);
	}
	// GATE : nombre de cycles sur 4 mesures et rapport d'ouverture
	for (int d = 0; d < NUM_GATE_DIV; d++) {
		Rig r;
		r.e->p.gateDiv = d;
		r.e->p.gateShape = 1.f;
		r.pad(GATE, true);
		r.silence(500);
		int rises = 0, open = 0;
		bool hi = true;
		const int total = 64 * 6000;
		for (int i = 0; i < total; i++) {
			const bool h = r.run(5.f, 5.f).l > 2.5f;
			if (h && !hi) rises++;
			hi = h;
			open += h;
		}
		const int want = (int)(64.f / gateDiv(d) + 0.5f);
		CHECK(std::abs(rises - want) <= 1, "gate div %d: %d cycles, expected %d", d, rises, want);
		CHECK(std::fabs(open / (double)total - 0.5) < 0.03, "gate div %d: open %.2f", d, open / (double)total);
	}
	// FADE : durée réelle
	Rig r(FS, 1.f);
	r.e->p.eqLow = 0.f;
	r.pad(EQ, true);
	r.silence(100000);
	r.pad(EQ, false);
	int k = 0;
	while (r.e->ctl.active(EQ) && k < 100000) r.silence(1), k++;
	CHECK(std::abs(k - 48000) < 200, "fade out lasts %d samples", k);
}

// ---------------------------------------------------------------------------------- tenue longue
static void testLongHold() {
	const float sp[5] = {-1.f, -0.4f, 0.f, 0.4f, 1.f};
	for (float s : sp) {
		Rig r;
		r.e->p.tapeSpeed = s;
		r.e->p.tapeTime = 0.2f;
		for (int i = 0; i < 60000; i++) r.run(r.sine(110.0), r.sine(110.0));
		r.pad(TAPE, true);
		float prev = 0.f, worst = 0.f;
		double sum = 0.0, lo = 1e9, sq = 0.0;
		int cnt = 0;
		for (int i = 0; i < 60 * 48000; i++) {
			const float y = r.run(r.sine(110.0), r.sine(110.0)).l;
			if (i > 48000) {
				worst = std::max(worst, std::fabs(y - prev));
				sum += y;
				cnt++;
				sq += y * y;
				if (cnt % 4800 == 0) {
					lo = std::min(lo, std::sqrt(sq / 4800));
					sq = 0.0;
				}
			}
			prev = y;
		}
		const float slope = 5.f * (float)(2.0 * kPi * 110.0 / FS);
		if (verbose) std::printf("  tape %.1f: step x%.2f, mean %.4f V, lowest RMS %.2f V\n", s, worst / slope, sum / cnt, lo);
		CHECK(worst < 1.6f * slope, "tape %.1f: step x%.2f", s, worst / slope);
		CHECK(std::fabs(sum / cnt) < 0.02, "tape %.1f: DC %f", s, sum / cnt);
		if (s == 0.f) CHECK(lo < 1e-6, "tape stop must be silent");
		else CHECK(lo > 2.3, "tape %.1f: hole in a held tone, RMS %.2f V", s, lo);
	}
	// FREEZE : la nappe d'un son tenu garde son niveau, sans clic
	const double fr[3] = {55.0, 220.0, 440.0};
	for (double f : fr) {
		Rig r(FS, 0.005f);
		for (int i = 0; i < 150000; i++) r.run(r.sine(f), r.sine(f));
		r.pad(FREEZE, true);
		double sq = 0.0, lo = 1e9, hi = 0.0;
		float prev = 0.f, worst = 0.f;
		for (int i = 0; i < 60 * 48000; i++) {
			const float y = r.run(0.f, 0.f).l;
			if (i > 24000 * 2) worst = std::max(worst, std::fabs(y - prev));
			prev = y;
			sq += y * y;
			if ((i + 1) % 4800 == 0) {
				if (i > 48000) {
					lo = std::min(lo, std::sqrt(sq / 4800));
					hi = std::max(hi, std::sqrt(sq / 4800));
				}
				sq = 0.0;
			}
		}
		const float slope = 5.f * (float)(2.0 * kPi * f / FS);
		if (verbose) std::printf("  freeze %.0f Hz: RMS %.2f..%.2f V (3.54), step x%.2f\n", f, lo, hi, worst / slope);
		CHECK(lo > 2.8 && hi < 4.4, "freeze %.0f Hz: RMS %.2f..%.2f", f, lo, hi);
		CHECK(worst < 1.5f * slope, "freeze %.0f Hz: step x%.2f", f, worst / slope);
	}
	// FREEZE relancé aussitôt, et juste après le démarrage (mémoire vide)
	Rig r;
	r.pad(FREEZE, true);
	r.pad(ROLL, true);
	bool dry = true;
	for (int i = 0; i < 5000; i++) {
		const float x = r.sine(100.0);
		dry = dry && r.run(x, x).l == x;
	}
	CHECK(dry, "FREEZE and ROLL must wait for recorded audio");
	for (int i = 0; i < 60000; i++) r.run(r.sine(100.0), 0.f);
	CHECK(r.e->ctl.st[FREEZE].on && r.e->ctl.st[ROLL].on, "FREEZE and ROLL start once there is audio");
}

// ---------------------------------------------------------------------------------- sécurité
static void testSafety() {
	{  // 100 % de feedback pendant 60 s
		Rig r;
		r.e->p.delayFdbk = 1.f;
		r.pad(DELAY, true);
		float peak = 0.f;
		bool finite = true;
		for (int i = 0; i < 60 * 48000; i++) {
			const float x = r.sine(80.0, 10.f) + 1.f;
			const Frame o = r.run(x, x);
			finite = finite && std::isfinite(o.l) && std::isfinite(o.r);
			peak = std::max(peak, std::max(std::fabs(o.l), std::fabs(o.r)));
		}
		CHECK(finite && peak <= 10.5f, "delay at 100 %%: peak %f", peak);
	}
	const float rates[4] = {44100.f, 48000.f, 96000.f, 192000.f};
	for (float fs : rates) {  // tout au maximum, réglages et appuis au hasard
		Rig r(fs);
		brever::XorShift rng(12345);
		float peak = 0.f;
		bool finite = true;
		auto u = [&]() { return 0.5f + 0.5f * rng.next(); };
		for (int i = 0; i < 30 * 48000; i++) {
			if (i % 997 == 0) r.pad((int)(u() * 8.99f), u() > 0.25f);
			if (i % 5003 == 0) {
				Params& p = r.e->p;
				p.rollLen = (int)(u() * 8.99f);
				p.rollPitch = 4.f * rng.next();
				p.tapeTime = u() * 0.5f;
				p.tapeSpeed = rng.next();
				p.gateDiv = (int)(u() * 11.99f);
				p.gateShape = u();
				p.drive = u();
				p.driveTone = u();
				p.crushRate = u();
				p.crushBits = u();
				p.filterFreq = rng.next();
				p.filterReso = u();
				p.delayTime = (int)(u() * 12.99f);
				p.delayFdbk = u();
				p.eqLow = 15.f * rng.next();
				p.eqHigh = 15.f * rng.next();
				r.e->ctl.setFade(fadeSeconds(u() * 0.7f));
				r.e->ctl.quant = u() > 0.5f;
				r.e->ctl.clock.setBpm(30.0 + 270.0 * u());
			}
			const float x = i % 100 < 50 ? 10.f : -10.f;
			const Frame o = r.run(x, 10.f * rng.next());
			finite = finite && std::isfinite(o.l) && std::isfinite(o.r);
			peak = std::max(peak, std::max(std::fabs(o.l), std::fabs(o.r)));
		}
		CHECK(finite, "NaN at %.0f Hz", fs);
		CHECK(peak <= 10.5f, "peak %f at %.0f Hz", peak, fs);
	}
}

// ---------------------------------------------------------------------------------- effets
static double rmsOf(Rig& r, double f, float a, int skip, int n) {
	double s = 0.0;
	for (int i = 0; i < skip + n; i++) {
		const float x = r.sine(f, a), y = r.run(x, x).l;
		if (i >= skip) s += y * y;
	}
	return std::sqrt(s / n);
}
static void testEffects() {
	auto db = [](double x) { return 20.0 * std::log10(x); };
	{  // FILTER : passe-bas à gauche, passe-haut à droite, neutre au centre
		const float fq[3] = {-0.6f, 0.f, 0.6f};
		double g[3][2];
		for (int i = 0; i < 3; i++)
			for (int k = 0; k < 2; k++) {
				Rig r;
				r.e->p.filterFreq = fq[i];
				r.e->p.filterReso = 0.1f;
				r.pad(FILTER, true);
				g[i][k] = db(rmsOf(r, k ? 8000.0 : 50.0, 1.f, 9600, 48000) * std::sqrt(2.0));
			}
		if (verbose) std::printf("  filter 50 Hz / 8 kHz (dB): LP %.1f %.1f, neutral %.1f %.1f, HP %.1f %.1f\n", g[0][0], g[0][1], g[1][0], g[1][1], g[2][0], g[2][1]);
		CHECK(std::fabs(g[0][0]) < 1.5 && g[0][1] < -35.0, "low-pass %f %f", g[0][0], g[0][1]);
		CHECK(std::fabs(g[1][0]) < 0.01 && std::fabs(g[1][1]) < 0.01, "neutral %f %f", g[1][0], g[1][1]);
		CHECK(g[2][0] < -30.0 && std::fabs(g[2][1]) < 1.5, "high-pass %f %f", g[2][0], g[2][1]);
	}
	{  // EQ
		Rig r;
		r.e->p.eqLow = -15.f;
		r.e->p.eqHigh = 15.f;
		r.pad(EQ, true);
		const double lo = db(rmsOf(r, 30.0, 1.f, 9600, 48000) * std::sqrt(2.0)), hi = db(rmsOf(r, 14000.0, 1.f, 9600, 48000) * std::sqrt(2.0));
		CHECK(std::fabs(lo + 15.0) < 1.0 && std::fabs(hi - 15.0) < 1.0, "eq %f %f", lo, hi);
	}
	// DRIVE : niveau à peu près constant quand on tourne le bouton
	for (int i = 0; i <= 4; i++) {
		Rig r;
		r.e->p.drive = 0.25f * i;
		r.e->p.driveTone = 1.f;
		r.pad(DRIVE, true);
		double g[2];
		for (int k = 0; k < 2; k++) {
			const float a = k ? 5.f : 3.f;
			g[k] = db(rmsOf(r, 200.0, a, 9600, 48000) / (a * std::sqrt(0.5)));
		}
		if (verbose) std::printf("  drive %.2f: level %+.1f dB (3 V), %+.1f dB (5 V)\n", 0.25 * i, g[0], g[1]);
		CHECK(std::fabs(g[0]) < 1.0 && std::fabs(g[1]) < 5.0, "drive level %f %f", g[0], g[1]);
	}
	{  // CRUSH : silence préservé, 2 bits = marches de 5 V
		Rig r;
		r.e->p.crushBits = 1.f;
		r.e->p.crushRate = 0.f;
		r.pad(CRUSH, true);
		r.silence(1000);
		CHECK(r.run(0.1f, 0.1f).l == 0.f, "crush must keep silence");
		const float y = r.run(4.f, 4.f).l;
		CHECK(std::fabs(y - 5.f) < 1e-4f, "crush 2 bits: %f", y);
	}
}

static void testMix() {
	brever::XorShift rng;
	{  // aucun effet : identique à l'entrée quel que soit MIX
		Rig r;
		r.e->p.mix = 0.37f;
		bool same = true;
		for (int i = 0; i < 20000; i++) {
			const float x = 6.9f * rng.next();
			same = same && r.run(x, -x).l == x;
		}
		CHECK(same, "mix must be transparent without effects");
	}
	{  // MIX à 0 : son direct exact, même avec les effets ; à 50 % : moyenne exacte
		Rig wet, dry, half;
		Rig* rigs[3] = {&wet, &dry, &half};
		const float m[3] = {1.f, 0.f, 0.5f};
		for (int k = 0; k < 3; k++) {
			rigs[k]->e->p.mix = m[k];
			rigs[k]->silence(4800);
			rigs[k]->pad(DRIVE, true);
			rigs[k]->pad(DELAY, true);
		}
		bool same = true;
		float err = 0.f;
		for (int i = 0; i < 48000; i++) {
			const float x = 6.f * rng.next();
			const float w = wet.run(x, x).l, d = dry.run(x, x).l, h = half.run(x, x).l;
			same = same && d == x;
			err = std::max(err, std::fabs(h - 0.5f * (w + x)));
		}
		CHECK(same, "mix 0 must give the input");
		CHECK(err < 1e-4f, "mix 50 %%: error %f", err);
	}
	{  // tour de bouton brusque : pas de clic
		Rig r;
		r.e->p.eqLow = -15.f;
		r.pad(EQ, true);
		float prev = 0.f, worst = 0.f;
		for (int i = 0; i < 96000; i++) {
			if (i % 4800 == 0) r.e->p.mix = i % 9600 ? 1.f : 0.f;
			const float y = r.run(r.sine(110.0), 0.f).l;
			worst = std::max(worst, std::fabs(y - prev));
			prev = y;
		}
		CHECK(worst < 3.f * 5.f * (float)(2.0 * kPi * 110.0 / FS), "mix step %f", worst);
	}
}

static void bench() {
	std::printf("  CPU (this computer, %% of real time at 48 kHz):\n");
	for (int s = -1; s <= NUM_SLOTS; s++) {
		Rig r;
		for (int i = 0; i < 200000; i++) r.run(r.sine(200.0), r.sine(301.0));
		for (int k = 0; k < NUM_SLOTS; k++)
			if (s == k || s == NUM_SLOTS) r.pad(k, true);
		std::vector<float> in(48000);
		for (int i = 0; i < 48000; i++) in[(size_t)i] = r.sine(200.0) * std::cos(0.01f * i);
		const auto t0 = std::chrono::steady_clock::now();
		float acc = 0.f;
		for (int k = 0; k < 20; k++)
			for (int i = 0; i < 48000; i++) acc += r.run(in[(size_t)i], in[(size_t)(47999 - i)]).l;
		const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 20.0;
		std::printf("    %-7s %.3f%s\n", s < 0 ? "idle" : s == NUM_SLOTS ? "all" : NAMES[s], 100.0 * t, acc == 12345.f ? " " : "");
	}
}

// ---------------------------------------------------------------------------------- WAV
static bool readWav(const char* path, std::vector<float>& L, std::vector<float>& R, int& fs, int& chans) {
	FILE* f = std::fopen(path, "rb");
	if (!f) return false;
	std::vector<unsigned char> d;
	unsigned char buf[65536];
	size_t k;
	while ((k = std::fread(buf, 1, sizeof buf, f)) > 0) d.insert(d.end(), buf, buf + k);
	std::fclose(f);
	if (d.size() < 12 || std::memcmp(&d[0], "RIFF", 4) || std::memcmp(&d[8], "WAVE", 4)) return false;
	auto u16 = [&](size_t o) { return (unsigned)d[o] | ((unsigned)d[o + 1] << 8); };
	auto u32 = [&](size_t o) { return u16(o) | (u16(o + 2) << 16); };
	int fmt = 0, bits = 0;
	chans = 0;
	size_t pos = 12;
	while (pos + 8 <= d.size()) {
		size_t len = u32(pos + 4);
		if (!std::memcmp(&d[pos], "fmt ", 4)) {
			fmt = (int)u16(pos + 8);
			chans = (int)u16(pos + 10);
			fs = (int)u32(pos + 12);
			bits = (int)u16(pos + 22);
			if (fmt == 0xFFFE) fmt = (int)u16(pos + 32);
		} else if (!std::memcmp(&d[pos], "data", 4)) {
			if (chans < 1) return false;
			int bps = bits / 8;
			size_t frames = std::min(len, d.size() - pos - 8) / (size_t)(bps * chans);
			L.resize(frames);
			R.resize(frames);
			const unsigned char* p = &d[pos + 8];
			for (size_t i = 0; i < frames; i++)
				for (int c = 0; c < chans && c < 2; c++) {
					const unsigned char* q = p + (i * chans + c) * bps;
					float v = 0.f;
					if (fmt == 3 && bits == 32) std::memcpy(&v, q, 4);
					else if (bits == 16) v = (int16_t)(q[0] | (q[1] << 8)) / 32768.f;
					else if (bits == 24) v = (int32_t)(((uint32_t)q[0] << 8) | ((uint32_t)q[1] << 16) | ((uint32_t)q[2] << 24)) / 2147483648.f;
					else if (bits == 32) v = (int32_t)(q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24)) / 2147483648.f;
					(c == 0 ? L : R)[i] = v;
				}
			if (chans == 1) R = L;
			return true;
		}
		pos += 8 + len + (len & 1);
	}
	return false;
}

static bool writeWav(const char* path, const std::vector<float>& L, const std::vector<float>& R, int fs) {
	FILE* f = std::fopen(path, "wb");
	if (!f) return false;
	auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	uint32_t n = (uint32_t)L.size(), dataLen = n * 2 * 4;
	std::fwrite("RIFF", 1, 4, f); w32(36 + dataLen); std::fwrite("WAVE", 1, 4, f);
	std::fwrite("fmt ", 1, 4, f); w32(16); w16(3); w16(2); w32((uint32_t)fs); w32((uint32_t)fs * 8); w16(8); w16(32);
	std::fwrite("data", 1, 4, f); w32(dataLen);
	for (uint32_t i = 0; i < n; i++) {
		std::fwrite(&L[i], 4, 1, f);
		std::fwrite(&R[i], 4, 1, f);
	}
	std::fclose(f);
	return true;
}

static int render(int argc, char** argv) {
	if (argc < 5) {
		std::printf("usage: %s render <in.wav|drone|beat> <out.wav> fx=<name> [key=value...]\n", argv[0]);
		return 2;
	}
	int fx = -1;
	float p1 = -1.f, p2 = -1.f, fade = 0.005f, on = 1.f, off = 5.f, bpm = 120.f, len = 10.f;
	for (int i = 4; i < argc; i++) {
		const std::string a = argv[i];
		const size_t eq = a.find('=');
		if (eq == std::string::npos) continue;
		const std::string k = a.substr(0, eq), v = a.substr(eq + 1);
		const float x = (float)std::atof(v.c_str());
		if (k == "fx") {
			for (int s = 0; s < NUM_SLOTS; s++)
				if (v == NAMES[s]) fx = s;
		} else if (k == "p1") p1 = x;
		else if (k == "p2") p2 = x;
		else if (k == "fade") fade = x;
		else if (k == "on") on = x;
		else if (k == "off") off = x;
		else if (k == "bpm") bpm = x;
		else if (k == "len") len = x;
		else std::printf("unknown parameter %s\n", k.c_str());
	}
	if (fx < 0) {
		std::printf("unknown effect\n");
		return 2;
	}
	std::vector<float> L, R;
	int fs = 48000, chans = 2;
	const std::string src = argv[2];
	if (src == "drone" || src == "beat") {
		L.assign((size_t)(len * fs), 0.f);
		R = L;
		brever::XorShift rng;
		float lp = 0.f;
		for (size_t i = 0; i < L.size(); i++) {
			const double t = (double)i / fs;
			if (src == "drone") {
				const double fr[5] = {55.0, 110.3, 164.6, 220.9, 329.4};
				for (int k = 0; k < 5; k++)
					for (int h = 1; h <= 6; h++) {
						const double s = std::sin(2 * kPi * fr[k] * h * t) * (0.6 + 0.4 * std::sin(2 * kPi * (0.07 + 0.03 * k) * t + h)) / (h * h);
						L[i] += (float)(s * (1.0 - 0.15 * k));
						R[i] += (float)(s * (0.4 + 0.15 * k));
					}
			} else {
				const double b = std::fmod(t * bpm / 60.0, 1.0) * 60.0 / bpm, e = std::fmod(t * bpm / 15.0, 1.0) * 15.0 / bpm;
				const float nz = rng.next();
				lp += 0.5f * (nz - lp);
				const float kick = (float)(5.0 * std::exp(-b * 9.0) * std::sin(2 * kPi * (50.0 * b + 6.0 * (1.0 - std::exp(-b * 30.0)))));
				const float hat = 1.5f * (nz - lp) * (float)std::exp(-e * 60.0);
				L[i] = kick + hat;
				R[i] = kick + 0.6f * hat;
			}
		}
	} else {
		if (!readWav(argv[2], L, R, fs, chans)) {
			std::printf("cannot read %s\n", argv[2]);
			return 1;
		}
		for (size_t i = 0; i < L.size(); i++) L[i] *= 5.f, R[i] *= 5.f;
	}
	Rig r((float)fs, fade);
	r.e->ctl.clock.setBpm(bpm);
	Params& p = r.e->p;
	auto idx = [](float x, int n) { return (int)(x * (n - 1) + 0.5f); };
	auto bi = [](float x) { return 2.f * x - 1.f; };
	if (p1 >= 0.f) {
		if (fx == ROLL) p.rollLen = idx(p1, NUM_ROLL_DIV);
		if (fx == TAPE) p.tapeTime = p1;
		if (fx == GATE) p.gateDiv = idx(p1, NUM_GATE_DIV);
		if (fx == DRIVE) p.drive = p1;
		if (fx == CRUSH) p.crushRate = p1;
		if (fx == FILTER) p.filterFreq = bi(p1);
		if (fx == DELAY) p.delayTime = idx(p1, NUM_DELAY_DIV);
		if (fx == EQ) p.eqLow = 15.f * bi(p1);
	}
	if (p2 >= 0.f) {
		if (fx == ROLL) p.rollPitch = 4.f * bi(p2);
		if (fx == TAPE) p.tapeSpeed = bi(p2);
		if (fx == GATE) p.gateShape = p2;
		if (fx == DRIVE) p.driveTone = p2;
		if (fx == CRUSH) p.crushBits = p2;
		if (fx == FILTER) p.filterReso = p2;
		if (fx == DELAY) p.delayFdbk = p2;
		if (fx == EQ) p.eqHigh = 15.f * bi(p2);
	}
	for (size_t i = 0; i < L.size(); i++) {
		if (i == (size_t)(on * fs)) r.pad(fx, true);
		if (i == (size_t)(off * fs)) r.pad(fx, false);
		const Frame o = r.run(L[i], R[i]);
		L[i] = o.l / 10.5f;
		R[i] = o.r / 10.5f;
	}
	if (!writeWav(argv[3], L, R, fs)) {
		std::printf("cannot write %s\n", argv[3]);
		return 1;
	}
	std::printf("wrote %s (%d Hz, %.1f s)\n", argv[3], fs, L.size() / (double)fs);
	return 0;
}

int main(int argc, char** argv) {
	if (argc >= 2 && !std::strcmp(argv[1], "render")) return render(argc, argv);
	verbose = argc >= 2 && !std::strcmp(argv[1], "-v");
	testControl();
	testTransparent();
	testClicks();
	testTiming();
	testEffects();
	testMix();
	testLongHold();
	testSafety();
	if (verbose) bench();
	std::printf(failures ? "%d FAILURE(S)\n" : "All HoldFX tests passed\n", failures);
	return failures ? 1 : 0;
}
