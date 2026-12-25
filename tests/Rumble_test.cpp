// Rumble - banc de test hors Rack.
//   g++ -std=c++11 -O2 -I src tests/Rumble_test.cpp -o rumble_test && ./rumble_test [groupes]
// Groupes (lancables en parallele) : rules hold time duck level draws1 draws2 robust cpu   (defaut : tous)
//   ./rumble_test render <dossier> [numero...]   WAV d'ecoute, numeros 19 a 22
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "KickDsp.hpp"
#include "RumbleDsp.hpp"
using namespace rumble;

static int fails = 0;
#define CHECK(c, ...) do { bool ok_ = (c); std::printf("%s ", ok_ ? "  ok   " : "  ECHEC"); std::printf(__VA_ARGS__); std::printf("\n"); if (!ok_) fails++; } while (0)
static float dB(double x) { return 20.f * (float)std::log10(x + 1e-9); }

// Banc : kick du module Kick 4 a la noire, horloge en doubles croches
struct Rig {
	float sr, bpm, level = 1.f;
	bool useClock = true, useTrig = true, audio = true, kicks = true;
	kick::KickProcessor k;
	Rumble r;
	Settings s;
	VarParams v;
	double pos = 0; int64_t n = -1;
	float lastKick = 0.f;
	Outputs o;
	explicit Rig(float sr_ = 48000.f, float bpm_ = 132.f, uint32_t seed = 1) : sr(sr_), bpm(bpm_), r(seed) {
		kick::KickParams p; p.freq = 49.f; p.length = .32f; p.sustain = .45f; p.attack = .45f; p.tone = .25f; p.model = 2;
		k.setSampleRate(sr); k.setParams(p, .25f, .72f);
		r.init(sr);
		pos = 1e9;
	}
	float step(bool reset = false) {
		double len = sr * 15.0 / bpm;
		bool ck = false;
		if (pos >= len) { pos = pos > 1e8 ? 0 : pos - len; n++; ck = true; }
		pos += 1.0;
		bool kk = ck && (n & 3) == 0 && kicks;
		if (kk) k.trigger();
		float rr; k.process(lastKick, rr);
		lastKick *= level;
		Inputs in;
		in.kick = audio ? lastKick : 0.f; in.trigConnected = useTrig; in.trig = kk;
		in.clockConnected = useClock; in.clock = ck; in.reset = reset;
		o = r.process(s, v, in);
		Settings d; if (r.var.takeNew(d)) s = d;
		return o.rumble;
	}
	int bar() const { return (int)(sr * 240.0 / bpm); }
	std::vector<float> run(double bars) { std::vector<float> x((size_t)(bars * bar())); for (float& y : x) y = step(); return x; }
};
static double rms(const std::vector<float>& x) { double s = 0; for (float v : x) s += (double)v * v; return std::sqrt(s / std::max<size_t>(1, x.size())); }
static double above80(const std::vector<float>& x, float sr) {
	Biquad a, b; a.set(sr, 80.f, .541f, true); b.set(sr, 80.f, 1.306f, true);
	double s = 0; for (float v : x) { float y = b.process(a.process(v)); s += y * y; }
	return std::sqrt(s / x.size());
}

static void rules() {
	std::printf("[rules] lignes, tirages, groove, derive, fills\n");
	Rng r(5); int bad[6] = {0};
	for (int i = 0; i < 1000; i++) {
		Line l; l.draw(r, i % 3, (float)(i % 11) / 10.f);
		bool root = false; int last = 0;
		for (int s = 0; s < 16; s++) {
			if (!(s & 3)) { if (l.vel[s] != 0.f) bad[0]++; continue; }
			if (l.semi[s] < -4 || l.semi[s] > 7) bad[1]++;
			if (s < 4 && l.semi[s] == 0) root = true;
			if ((s & 3) == 3 && l.vel[s] == 0.f) bad[3]++;
			if (l.vel[s] > 0.f) { if (std::abs(l.semi[s] - last) > 5) bad[4]++; last = l.semi[s]; }
			if (i % 11 == 0 && l.semi[s] != 0) bad[5]++;
		}
		if (!root) bad[2]++;
	}
	CHECK(!bad[0], "1000 lignes : jamais de note sur le kick (%d)", bad[0]);
	CHECK(!bad[1], "notes entre -4 et +7 demi-tons (%d)", bad[1]);
	CHECK(!bad[2], "fondamentale dans chaque motif (%d)", bad[2]);
	CHECK(!bad[3], "pas de silence juste avant le kick (%d)", bad[3]);
	CHECK(!bad[4], "pas de saut de plus de 5 demi-tons (%d)", bad[4]);
	CHECK(!bad[5], "NOTES a 0 : fondamentale seule (%d)", bad[5]);
	int z = 0, syn = 0; Settings base; base.tune = 55.f; base.duck = .8f;
	for (int i = 0; i < 2000; i++) {
		Settings s = drawSettings(base, r);
		if (s.source < .35f || s.source > 2.f || (s.source > 1.25f && s.source < 1.7f) || s.tune != 55.f || s.duck != .8f) z++;
		if (s.source >= 1.7f) { syn++; if (s.gate < .8f || s.cutoff < 170.f || s.drive < .4f) z++; }
	}
	CHECK(!z, "2000 tirages NEW dans les regles (%d hors regles, %d au synthe)", z, syn);

	{
		Variation w(1); Settings q; VarParams u; int silent = 0; q.source = 2.f;
		for (int i = 0; i < 300; i++) {
			w.line.draw(r, i % 3, .5f); q.groove = (float)(i % NUM_SHAPES); float e = 0.f;
			for (int s = 0; s < 64; s++) { Step t = w.step(s, q, u); e += t.g * t.vel; if ((s & 3) == 3) { if (e < .3f) silent++; e = 0.f; } }
		}
		CHECK(!silent, "300 lignes sur les 6 grooves : aucun temps muet (%d)", silent);
	}
	Settings k; VarParams v; Variation a(3); bool same = true;
	float g[4]; grooveLevels(k.groove, g);
	for (int i = 0; i < 16 * 64; i++) { Step s = a.step(i, k, v); same = same && !std::memcmp(&s.s, &k, sizeof k) && s.g == g[i & 3]; }
	CHECK(same, "MUTATE a 0 : exactement les potards");
	const int EV[] = {1, 2, 4, 8, 16, 32};
	for (int ev : EV) {
		Variation b(9); v = VarParams(); v.mutate = 1.f; v.every = ev; int wrong = 0, changes = 0; Step prev;
		for (int i = 0; i < 16 * ev * 12; i++) {
			Step s = b.step(i, k, v);
			bool ch = i && (s.s.cutoff != prev.s.cutoff || s.s.source != prev.s.source);
			if (ch) { changes++; if (i % (16 * ev)) wrong++; }
			prev = s;
		}
		CHECK(!wrong && changes >= 7, "EVERY %2d : changements seulement en debut de cycle (%d sur 11)", ev, changes);
	}
	int enter = 0;
	for (float src : {.6f, 1.f, 1.2f, 1.75f, 2.f}) {
		Variation b(4); v = VarParams(); v.mutate = 1.f; v.every = 1; k.source = src;
		for (int i = 0; i < 16 * 300; i++) { float x = b.step(i, k, v).s.source; if (x > 1.25f && x < 1.7f) enter++; }
	}
	CHECK(!enter, "la derive n'entre pas dans la zone des fills (%d)", enter);
	k = Settings();
	for (int len : {8, 16, 32}) {
		Variation b(4); v = VarParams(); v.every = 4; v.fillType = FILL_ALTERNATE; v.fillSteps = len; int wrong = 0, types = 0;
		for (int i = 0; i < 16 * 4 * 6; i++) {
			Step s = b.step(i, k, v); bool in = i % 64 >= 64 - len;
			if ((s.fill != FILL_OFF) != in) wrong++;
			types |= s.fill;
			if (!in && std::memcmp(&s.s, &k, sizeof k)) wrong++;
		}
		CHECK(!wrong && types == 3, "fill de %2d pas : en fin de cycle seulement, FILL et RISE alternes, retour exact", len);
	}
	Variation h(4); v = VarParams(); bool ok = true;
	for (int i = 0; i < 64; i++) { v.fillHeld = i >= 20 && i < 30; ok = ok && (h.step(i, k, v).fill == FILL_DENSE) == v.fillHeld; }
	CHECK(ok, "bouton FILL : le temps de l'appui");
}

static bool same(const Settings& a, const Settings& b) { return !std::memcmp(&a, &b, sizeof a); }
static bool sameLine(const Line& a, const Line& b) { return !std::memcmp(a.semi, b.semi, sizeof a.semi) && !std::memcmp(a.vel, b.vel, sizeof a.vel); }
static bool sameStep(const Step& a, const Step& b) { return a.s.source == b.s.source && std::fabs(a.s.cutoff - b.s.cutoff) < .01f && std::fabs(a.s.drive - b.s.drive) < 1e-5f && std::fabs(a.g - b.g) < 1e-5f && a.semi == b.semi && a.fill == b.fill; }

static void hold() {
	std::printf("[hold] HOLD, FILL MUTATE, memoires, BACK\n");
	Settings k; k.source = 2.f; VarParams v; v.mutate = 1.f; v.every = 1; v.fillType = FILL_DENSE; v.fillSteps = 8;
	Variation a(7); int i = 0;
	for (; i < 16 * 6; i++) a.step(i, k, v);
	std::vector<Step> ref; for (; i < 16 * 7; i++) ref.push_back(a.step(i, k, v));
	v.hold = true; v.mutate = 0.f; int diff = 0;
	for (; i < 16 * 40; i++) if (!sameStep(a.step(i, k, v), ref[i & 15])) diff++;
	a.restart(true); for (; i < 16 * 50; i++) if (!sameStep(a.step(i, k, v), ref[i & 15])) diff++;
	CHECK(!diff, "HOLD : 43 mesures identiques, meme en tournant MUTATE ou apres RESET (%d ecarts)", diff);
	v.hold = false; v.mutate = 1.f; for (; i < 16 * 60; i++) if (!sameStep(a.step(i, k, v), ref[i & 15])) diff++;
	CHECK(diff > 0, "HOLD relache : la derive reprend");
	for (float fm : {0.f, .3f, 1.f}) {
		Variation b(3); VarParams w; w.every = 1; w.fillType = FILL_DENSE; w.fillSteps = 16; w.fillMutate = fm;
		int changed = 0, bad = 0, h = 0; Line prev = b.fillNow.line; w.holdFill = false;
		for (int n = 0; n < 200; n++) {
			b.restart(); b.step(0, k, w);
			if (!sameLine(prev, b.fillNow.line)) changed++;
			prev = b.fillNow.line; int last = 0;
			for (int s = 0; s < 16; s++) if (prev.vel[s] > 0.f) { if (std::abs(prev.semi[s] - last) > 5) bad++; last = prev.semi[s]; }
		}
		w.holdFill = true; prev = b.fillNow.line; for (int n = 0; n < 50; n++) { b.restart(); b.step(0, k, w); if (!sameLine(prev, b.fillNow.line)) h++; }
		CHECK((fm == 0.f ? changed == 0 : changed > (fm == 1.f ? 190 : 60)) && !bad && !h, "FILL MUTATE %.0f %% : %d fills sur 200 different du precedent ; HOLD FILL : %d", fm * 100, changed, h);
	}
	{	// ce qu'on entend est ce qui est enregistre
		int wrong = 0;
		for (uint32_t seed = 1; seed <= 60; seed++) {
			Variation b(seed); Rng r(seed * 31); Settings q = drawSettings(Settings(), r); VarParams w; w.mutate = 1.f; w.every = 1; int n = 0;
			b.line.draw(r, MINOR, .8f);
			for (; n < 16 * 5; n++) b.step(n, q, w);
			std::vector<Step> x; for (; n < 16 * 6; n++) x.push_back(b.step(n, q, w));
			b.store(2, q); FillSound f0 = b.fillNow; w.mutate = 0.f;
			b.requestNew(); b.requestLine(); b.requestFill();
			for (; n < 16 * 8; n++) { b.step(n, q, w); b.takeNew(q); }
			Settings before = q; q.tune = 60.f; before.tune = 60.f; Line lb = b.line; b.requestRecall(2);
			for (; n < 16 * 9; n++) { if (!sameStep(b.step(n, q, w), x[n & 15])) wrong++; b.takeNew(q); }
			if (q.tune != 60.f || !sameLine(f0.line, b.fillBase.line)) wrong++;
			bool full = false; if (!b.back(q, &full) || !full || !same(q, before) || !sameLine(lb, b.line)) wrong++;
		}
		CHECK(!wrong, "memoire : rappel identique a ce qu'on entendait, TUNE garde, BACK exact (%d ecarts sur 60)", wrong);
		Variation b(1); b.requestRecall(3); CHECK(!b.pending(), "memoire vide : aucun rappel");
	}
}

static void timing() {
	std::printf("[time] horloge, detection, RESET\n");
	for (float bpm : {60.f, 90.f, 132.f, 175.f}) for (int mode = 0; mode < 3; mode++) {
		Rig g(48000.f, bpm); g.useClock = mode == 0; g.useTrig = mode != 2;
		g.run(2); int64_t i0 = g.r.clock.step(); int hits = 0, late = 0, wrong = 0;
		int64_t n0 = g.n;
		for (int i = 0; i < 8 * g.bar(); i++) {
			g.step();
			if (g.o.kickHit) { hits++; late = std::max(late, (int)g.pos); }
			if ((int)g.pos == 1000 && ((g.r.clock.step() - g.n) & 3) != 0) wrong++;
		}
		int adv = (int)(g.r.clock.step() - i0), exp = (int)(g.n - n0);
		CHECK(std::abs(hits - 32) <= 1 && std::abs(adv - exp) <= 1 && !wrong && late < 480, "%3.0f BPM, %-28s : %d kicks, %d pas sur %d, retard max %.1f ms", bpm,
			mode == 0 ? "CLOCK + TRIG" : mode == 1 ? "TRIG seul" : "audio du kick seul", hits, adv, exp, late / 48.f);
	}
	for (int mode = 0; mode < ClockScaler::NUM_MODES; mode++) {
		ClockScaler c; c.mode = mode; const int per[4] = {6000, 12000, 24000, 1000}; int wrong = 0, ticks = 0, last = 0;
		for (int i = 0; i < 24000 * 10; i++) {
			if (c.process(i % per[mode] == 0, false) && i >= 48000) { ticks++; if (last && std::abs(i - last - 6000) > 2) wrong++; last = i; }
		}
		CHECK(ticks == 32 && !wrong, "division d'horloge %d : %d doubles croches regulieres sur 32", mode, ticks);
		c = ClockScaler(); c.mode = mode; ticks = 0; double t = 0, next = 0; int pulses = 0;
		for (int i = 0; i < 48000 * 20; i++) { bool e = t >= next; if (e) { next += per[mode] * (pulses < 40 ? 1.0 : .6); pulses++; } t += 1; ticks += c.process(e, false); }
		double exp = mode == 3 ? pulses / 6.0 : pulses * (per[mode] / 6000.0);
		CHECK(std::fabs(ticks - exp) <= 4, "division d'horloge %d, tempo accelere : %d pas pour %.0f attendus", mode, ticks, exp);
	}
	{
		Rig n; n.r.var.requestNew(); Settings before = n.s, d; Inputs none; bool got = false;
		n.r.init(48000.f);
		for (int i = 0; i < 100 && !got; i++) { n.r.process(n.s, n.v, none); got = n.r.var.takeNew(d); }
		bool changed = d.cutoff != before.cutoff, b = n.r.var.back(d);
		CHECK(got && changed && b && !std::memcmp(&d, &before, sizeof d) && !n.r.var.canGoBack(), "NEW sans horloge : immediat ; BACK : retour exact");
		Rig m; m.run(2.5); m.r.var.requestNew(); int64_t at = -1; float c0 = m.s.cutoff;
		for (int i = 0; i < m.bar() && at < 0; i++) { m.step(); if (m.s.cutoff != c0) at = m.r.clock.step(); }
		CHECK(at > 0 && at % 16 == 0, "NEW en marche : au debut d'une mesure (pas %d)", (int)at);
	}
	Rig g; g.run(1.3); g.step(true); while (!g.o.stepStart) g.step();
	CHECK(g.r.clock.step() == 0, "RESET : la double croche suivante est la premiere");
	Rig q; while (q.n < 5) q.step(); q.step(true);
	CHECK(q.r.clock.step() == 0, "RESET juste apres CLOCK : meme double croche");
	Rig t; t.useClock = false; t.run(2); t.bpm = 100.f; t.run(2);
	CHECK(std::fabs(t.r.clock.length() / (48000.f * .15f) - 1.f) < .01f, "TRIG seul : le tempo suit un changement 132 -> 100");
}

static void duckTest() {
	std::printf("[duck]\n");
	for (float src : {0.f, .5f, 1.f, 1.5f, 2.f}) for (int det = 0; det < 2; det++) {
		Rig g; g.s.source = src; g.s.groove = 0.f; g.useTrig = !det; g.useClock = !det; g.run(3);
		double e = 0, all = 0; int n = 0, m = 0;
		for (int i = 0; i < 4 * g.bar(); i++) {
			float y = g.step(); double t = ((g.n & 3) * g.sr * 15.0 / g.bpm + g.pos) / g.sr;
			if (t > .010 && t < .040) { e += y * y; n++; } all += y * y; m++;
		}
		float d = dB(std::sqrt(e / n)) , a = dB(std::sqrt(all / m));
		CHECK(d < -55.f, "source %.1f, %-13s : %6.1f dB sous le kick (rumble %5.1f dB)", src, det ? "kick detecte" : "CLOCK + TRIG", d, a);
	}
}

static void level() {
	std::printf("[level] egalisation en direct\n");
	float lo = 99, hi = -99;
	for (float src : {0.f, .5f, 1.f, 1.5f, 2.f}) {
		Rig g; g.s.source = src; g.s.groove = 0.f; g.run(4); float a = dB(rms(g.run(4)));
		lo = std::min(lo, a); hi = std::max(hi, a); std::printf("         source %.1f : %5.1f dB\n", src, a);
	}
	CHECK(hi - lo < 3.f, "ecart entre sources : %.1f dB (cible < 3)", hi - lo);
	CHECK(lo > -19.4f && hi < -11.4f, "niveau proche du prototype (-15.4 dB) : %.1f a %.1f", lo, hi);
	lo = 99; hi = -99;
	for (int i = 0; i < NUM_SHAPES; i++) { Rig g; g.s.groove = (float)i; g.run(4); float a = dB(rms(g.run(4))); lo = std::min(lo, a); hi = std::max(hi, a); std::printf("         groove %d : %5.1f dB\n", i, a); }
	CHECK(hi - lo < 5.f, "ecart entre grooves : %.1f dB (cible < 5)", hi - lo);
	{
		float mn = 99, mx = -99;
		for (int i = 0; i < NUM_SHAPES; i++) for (float rp : {.3f, .6f}) { Rig g; g.s.groove = (float)i; g.s.repeats = rp; g.run(4); float a = dB(rms(g.run(4))); mn = std::min(mn, a); mx = std::max(mx, a); }
		CHECK(mx - mn < 5.f, "REPEATS 30 et 60 %% : ecart entre grooves %.1f dB (cible < 5)", mx - mn);
	}
	{	// REPEATS
		float flat = 0;
		for (float rp : {0.f, .5f, 1.f}) {
			Rig g; g.s.groove = 0.f; g.s.repeats = rp; g.run(5);
			std::vector<float> st[4], all; for (int i = 0; i < 4 * g.bar(); i++) { float y = g.step(); st[g.n & 3].push_back(y); all.push_back(y); }
			float l1 = dB(rms(st[1])), l2 = dB(rms(st[2])), l3 = dB(rms(st[3])), b1 = dB(above80(st[1], 48000.f)) - l1, b3 = dB(above80(st[3], 48000.f)) - l3, a = dB(rms(all));
			if (rp == 0.f) { flat = a; CHECK(std::fabs(l1 - l2) < 1.f && std::fabs(l2 - l3) < 1.f, "REPEATS 0 %% : repetitions egales (%.1f %.1f %.1f dB)", l1, l2, l3); }
			else CHECK(l2 < l1 - .8f && l3 < l2 - .8f && b3 < b1 - .3f && std::fabs(a - flat) < 2.f, "REPEATS %.0f %% : %.1f %.1f %.1f dB, aigu de la 3e %+.1f dB, niveau global %+.1f dB", rp * 100, l1, l2, l3, b3 - b1, a - flat);
		}
	}
	for (float src : {0.f, 1.f}) {
		float ref = 0;
		for (float lv : {1.f, .5f, .25f}) {
			Rig g; g.level = lv; g.s.source = src; g.run(6); float a = dB(rms(g.run(4)) / lv);
			if (lv == 1.f) ref = a;
			else CHECK(std::fabs(a - ref) < 1.f, "source %.0f, kick a %.0f %% : rapport rumble / kick a %.2f dB pres", src, lv * 100, a - ref);
		}
	}
	for (float src : {0.f, 1.f, 2.f}) {
		Rig g; g.s.source = src; std::vector<float> a = g.run(1); g.run(5); float d = dB(rms(a) / rms(g.run(1)));
		CHECK(std::fabs(d) < 4.f, "source %.0f : 1re mesure a %.1f dB du regime etabli", src, d);
	}
	for (float sr : {44100.f, 96000.f}) for (float src : {0.f, 1.f, 2.f}) {
		Rig a, b(sr); a.s.source = b.s.source = src; a.run(4); b.run(4); float d = dB(rms(b.run(4)) / rms(a.run(4)));
		CHECK(std::fabs(d) < 1.5f, "source %.0f a %.0f Hz : %.2f dB par rapport a 48 kHz", src, sr, d);
	}
}

static void draws(int part) {
	std::printf("[draws%d] 100 tirages NEW, 4 mesures mesurees chacun\n", part);
	Rng r(100 + part); float worstA = 99, lo = 99, hi = -99, pk = 0; Settings wa;
	for (int i = 0; i < 100; i++) {
		Rig g(48000.f, 132.f, i + 1); g.s = drawSettings(Settings(), r); g.r.var.line.draw(r, i % 3, .5f);
		g.run(3); std::vector<float> x = g.run(4);
		float a = dB(rms(x)), h = dB(above80(x, 48000.f) / rms(x)) - 15.4f;
		if (h < worstA) { worstA = h; wa = g.s; }
		lo = std::min(lo, a); hi = std::max(hi, a); for (float y : x) pk = std::max(pk, std::fabs(y));
	}
	CHECK(worstA > -22.f, "le moins audible au-dessus de 80 Hz : %.1f dB (source %.2f groove %.1f cutoff %.0f color %.2f)", worstA, wa.source, wa.groove, wa.cutoff, wa.color);
	CHECK(hi - lo < 8.f, "niveaux de %.1f a %.1f dB, crete %.2f", lo, hi, pk);
}

static void robust() {
	std::printf("[robust]\n");
	Rng r(77); bool nan = false; float pk = 0, jump = 0, prev = 0;
	Rig g; g.v.mutate = 1.f; g.v.every = 1; g.v.fillType = FILL_ALTERNATE; g.v.fillSteps = 8;
	for (int i = 0; i < 40 * g.bar(); i++) {
		if (i % 30011 == 0) { g.r.var.requestNew(); g.r.var.requestLine(); }
		if (i % 170003 == 0) g.bpm = r.range(70.f, 190.f);
		float y = g.step(i % 250007 == 0);
		if (!(std::fabs(y) < 100.f)) nan = true;
		pk = std::max(pk, std::fabs(y)); jump = std::max(jump, std::fabs(y - prev)); prev = y;
	}
	CHECK(!nan && pk < 2.f, "NEW, NEW LINE, RESET et tempo changes sans arret : crete %.2f", pk);
	CHECK(jump < .06f, "pas de clic : plus grand ecart entre echantillons %.4f", jump);
	Rumble q; q.init(48000.f); Settings s; VarParams v; nan = false; pk = 0;
	for (int i = 0; i < 48000 * 20; i++) {
		s.source = r.range(-1, 3); s.cutoff = r.range(0, 1000); s.decay = r.range(-1, 2); s.drive = r.range(-1, 2); s.release = r.range(-1, 1); s.tune = r.range(0, 2000); s.gate = r.range(0, 2); s.groove = r.range(-2, 9);
		Inputs in; in.kick = r.range(-3, 3); in.trigConnected = i & 1; in.trig = r.u() < .001f; in.clockConnected = (i / 5000) & 1; in.clock = r.u() < .001f; in.reset = r.u() < .0001f;
		float y = q.process(s, v, in).rumble; if (!(std::fabs(y) < 100.f)) nan = true; pk = std::max(pk, std::fabs(y));
	}
	CHECK(!nan, "entrees et reglages extremes : pas de valeur invalide (crete %.1f)", pk);
	Rig z; for (float src : {0.f, 2.f}) { z.s.source = src; z.kicks = true; z.run(2); z.kicks = false; z.run(4); float a = dB(rms(z.run(1))); CHECK(a < -80.f, "source %.0f, kick arrete : silence (%.0f dB)", src, a); }
	Rig t; t.audio = false; t.s.source = 2.f; t.run(2); float a = dB(rms(t.run(2)));
	CHECK(a > -22.f, "TRIG sans audio : le synthe joue (%.1f dB)", a);
}

static void cpu() {
	std::printf("[cpu]\n");
	for (float src : {0.f, .5f, 1.f, 1.5f, 2.f}) {
		Rumble q; q.init(48000.f); Settings s; s.source = src; VarParams v; Inputs in; in.clockConnected = in.trigConnected = true;
		double sum = 0; const int N = 48000 * 30;
		auto t0 = std::chrono::steady_clock::now();
		for (int i = 0; i < N; i++) { in.clock = i % 5454 == 0; in.trig = i % 21816 == 0; in.kick = (float)((i % 1000) * 7919 % 1000) * .001f - .5f; sum += q.process(s, v, in).rumble; }
		double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
		CHECK(t / 30 < .02 && sum == sum, "source %.1f : %.2f %% d'un coeur", src, t / 30 * 100);
	}
}

static bool wav(const std::string& path, const std::vector<float>& x) {
	FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false;
	auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	uint32_t len = (uint32_t)x.size() * 4;
	std::fwrite("RIFF", 1, 4, f); w32(36 + len); std::fwrite("WAVEfmt ", 1, 8, f);
	w32(16); w16(1); w16(2); w32(48000); w32(192000); w16(4); w16(16); std::fwrite("data", 1, 4, f); w32(len);
	for (float v : x) { uint16_t s = (uint16_t)(int16_t)std::lround(32767.f * clampf(v, -1.f, 1.f)); w16(s); w16(s); }
	return std::fclose(f) == 0;
}
static void render(const std::string& dir, int num) {
	Rig g(48000.f, 132.f, 11); std::vector<float> out; const char* name = "";
	auto play = [&](int bars) { for (int i = 0; i < bars * g.bar(); i++) { float y = g.step(); out.push_back(.75f * (g.lastKick + y)); } };
	Rng r(4242);
	if (num == 19) { name = "19_moteur_FILL"; g.v.every = 8; g.v.fillType = FILL_DENSE; g.s.cutoff = 120; play(24); }
	else if (num == 20) { name = "20_moteur_RISE"; g.v.every = 8; g.v.fillType = FILL_RISE; g.v.fillSteps = 32; g.s.groove = 2.f; play(24); }
	else if (num == 21) { name = "21_moteur_ligne_derive_fills"; g.s.source = 2.f; g.s.cutoff = 170; g.s.drive = .45f; g.v.mutate = .6f; g.v.every = 8; g.v.fillType = FILL_ALTERNATE; g.r.var.line.draw(r, MINOR, .5f); play(40); }
	else if (num == 22) { name = "22_moteur_rond_a_riche"; g.s.source = 2.f; g.s.cutoff = 170; g.s.groove = 0.f; g.r.var.line.draw(r, PHRYGIAN, .5f); for (float c : {0.f, .5f, 1.f}) { g.s.color = c; play(4); } }
	else return;
	float pk = 0; for (float y : out) pk = std::max(pk, std::fabs(y));
	for (size_t i = 0; i < 960 && i < out.size(); i++) out[out.size() - 1 - i] *= i / 960.f;
	CHECK(pk <= 1.f && wav(dir + "/" + name + ".wav", out), "%s : crete %.2f", name, pk);
}

int main(int argc, char** argv) {
	if (argc > 2 && !std::strcmp(argv[1], "render")) {
		if (argc == 3) for (int i = 19; i <= 22; i++) render(argv[2], i);
		for (int i = 3; i < argc; i++) render(argv[2], std::atoi(argv[i]));
		return fails != 0;
	}
	int ran = 0;
	auto want = [&](const char* n) { bool y = argc < 2; for (int i = 1; i < argc; i++) y = y || !std::strcmp(argv[i], n); ran += y; return y; };
	if (want("rules")) rules();
	if (want("hold")) hold();
	if (want("time")) timing();
	if (want("duck")) duckTest();
	if (want("level")) level();
	if (want("draws1")) draws(1);
	if (want("draws2")) draws(2);
	if (want("robust")) robust();
	if (want("cpu")) cpu();
	if (!ran) { std::printf("groupe inconnu\n"); return 2; }
	std::printf(fails ? "%d ECHEC(S)\n" : "OK\n", fails);
	return fails != 0;
}
