// Rumble - banc de test hors Rack.
//   g++ -std=c++11 -O2 -I src tests/Rumble_test.cpp src/dsp/AulaEngine.cpp -o rumble_test && ./rumble_test [groupes]
// Groupes (lancables en parallele) : rules patterns time duck level draws1 draws2 robust cpu   (defaut : tous)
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
	bool useClock = true, kicks = true;
	kick::KickProcessor k;
	Rumble r;
	Settings& s;          // reglages entendus (pattern neutre, sans fill)
	PlayParams v;
	double pos = 0; int64_t n = -1;
	float lastKick = 0.f;
	Outputs o;
	explicit Rig(float sr_ = 48000.f, float bpm_ = 132.f, uint32_t seed = 1) : sr(sr_), bpm(bpm_), r(seed), s(r.pat.live.s) {
		r.pat.live = Pattern();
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
		in.kick = lastKick;
		in.clockConnected = useClock; in.clock = ck; in.reset = reset;
		o = r.process(v, in);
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
		Patterns w(1); PlayParams u; int silent = 0; w.live = Pattern(); w.live.s.source = 2.f;
		for (int i = 0; i < 300; i++) {
			w.live.line.draw(r, i % 3, .5f); w.live.s.groove = (float)(i % NUM_SHAPES); float e = 0.f;
			for (int s = 0; s < 64; s++) { Step t = w.step(s, u); e += t.g * t.vel; if ((s & 3) == 3) { if (e < .3f) silent++; e = 0.f; } }
		}
		CHECK(!silent, "300 lignes sur les 6 grooves : aucun temps muet (%d)", silent);
	}
	PlayParams v; Settings k = Pattern().s;
	for (int len : {8, 16, 32}) {
		Patterns b(4); b.live = Pattern(); b.live.every = 4; b.live.fillType = FILL_ALTERNATE; b.live.fillSteps = len; int wrong = 0, types = 0;
		for (int i = 0; i < 16 * 4 * 6; i++) {
			Step s = b.step(i, v); bool in = i % 64 >= 64 - len;
			if (s.fill != (in ? ((i / 64) & 1 ? FILL_RISE : FILL_DENSE) : FILL_OFF)) wrong++;
			types |= s.fill;
			if (!in && std::memcmp(&s.s, &k, sizeof k)) wrong++;
		}
		CHECK(!wrong && types == 3, "fill de %2d pas : en fin de cycle seulement, FILL et RISE alternes, retour exact", len);
	}
	Patterns h(4); h.live = Pattern(); bool ok = true;
	for (int i = 0; i < 64; i++) { v.fillHeld = i >= 20 && i < 30; ok = ok && (h.step(i, v).fill == FILL_DENSE) == v.fillHeld; }
	CHECK(ok, "bouton FILL : le temps de l'appui, meme avec AUTO sur OFF");
}

static bool same(const Settings& a, const Settings& b) { return !std::memcmp(&a, &b, sizeof a); }
static bool same(const Line& a, const Line& b) { return !std::memcmp(a.semi, b.semi, sizeof a.semi) && !std::memcmp(a.vel, b.vel, sizeof a.vel); }
static bool same(const FillSound& a, const FillSound& b) { return same(a.line, b.line) && a.source == b.source && a.drive == b.drive && a.cutoff == b.cutoff && !std::memcmp(a.g, b.g, sizeof a.g); }
static bool same(const Pattern& a, const Pattern& b) { return same(a.s, b.s) && same(a.line, b.line) && same(a.fill, b.fill) && a.fillType == b.fillType && a.every == b.every && a.fillSteps == b.fillSteps; }

static void patterns() {
	std::printf("[patterns] rappel, NEW / KEEP, entree PAT\n");
	PlayParams v;
	{
		int bad = 0, equal = 0; Patterns a(1);
		for (int i = 0; i < 8; i++) { for (int j = 0; j < i; j++) equal += same(a.kept[i], a.kept[j]); for (int k = 0; k < 16; k += 4) bad += a.kept[i].line.vel[k] != 0.f || a.kept[i].fill.line.vel[k] != 0.f; }
		CHECK(!bad && !equal && same(a.live, a.kept[0]), "8 sons de depart, tous differents, rien sur le kick");
	}
	int wrong = 0;
	for (uint32_t seed = 1; seed <= 50; seed++) {
		Patterns a(seed); const Pattern p0 = a.kept[0]; int i = 0;
		auto run = [&](int n) { for (; n > 0; n--) a.step(i++, v); };
		run(5); a.requestNew(); run(11); if (!same(a.live, p0)) wrong++;              // pas avant la mesure
		run(1); if (!a.tryRumble || same(a.live.s, p0.s) || !same(a.kept[0], p0) || !a.takeMoved()) wrong++;
		Settings t = a.live.s; t.drive = .123f; a.knobs(t, FILL_RISE, 4, 8);           // potard pendant l'essai
		if (a.kept[0].s.drive != p0.s.drive || a.kept[0].every != 4) wrong++;
		if (a.press(0) != Patterns::REVERTED || !same(a.live.s, p0.s) || a.trying()) wrong++;
		a.requestNew(); a.requestLine(); a.requestFill(); run(16);
		if (!a.keepRumble() || a.tryRumble || !a.tryFill || !same(a.kept[0].s, a.live.s) || !same(a.kept[0].line, a.live.line) || same(a.kept[0].fill, a.live.fill)) wrong++;
		if (!a.keepFill() || !same(a.kept[0], a.live) || a.keepFill() || a.keepRumble()) wrong++;
		const Pattern kept = a.kept[0]; a.requestNew(); run(16); a.copyTo(5);          // appui long : l'essai va en P6
		if (!a.tryRumble || !same(a.kept[5], a.live) || !same(a.kept[0], kept)) wrong++;
		if (a.press(3) != Patterns::QUEUED || a.queued() != 3) wrong++;
		const Pattern p3 = a.kept[3]; const int from = i; while (a.cur == 0 && i < from + 20) run(1);
		if (((i - 1) & 15) || !same(a.live, p3) || a.trying()) wrong++;                // a la mesure, essai abandonne
		a.press(0); run(16); if (!same(a.live, kept)) wrong++;
		if (a.press(2) != Patterns::QUEUED || a.press(2) != Patterns::CANCELLED) wrong++;
		t = a.live.s; t.drive = .77f; a.knobs(t, 0, 2, 32); a.press(1); run(16); a.press(0); run(16);
		if (a.live.s.drive != .77f || a.live.every != 2 || a.live.fillSteps != 32) wrong++;      // potard garde sans KEEP
		a.copy(0, 7); if (!same(a.kept[7], a.kept[0])) wrong++;
	}
	CHECK(!wrong, "NEW, KEEP, retour, rappel a la mesure, copie, potards gardes (%d ecarts sur 50)", wrong);
	wrong = 0;
	for (int at = 0; at < 40; at++) {          // PAT a n'importe quel moment : cycle au debut, toujours cale sur le kick
		Patterns a(1); a.kept[1].every = 1; a.kept[1].fillType = FILL_DENSE; a.kept[1].fillSteps = 8; int i = 0;
		for (; i <= at; i++) a.step(i, v);
		a.order(1); const bool now = a.applyOrder(at, false); if (now != ((at & 3) != 3)) wrong++;
		if (!now) a.step(i, v), i++;
		const int start = now ? at - (at & 3) : at + 1;
		if (a.cur != 1) wrong++;
		for (; i < start + 48; i++) if ((a.step(i, v).fill != FILL_OFF) != (((i - start) & 15) >= 8)) wrong++;
	}
	CHECK(!wrong, "PAT : tout de suite, mesure et cycle de fill au debut, cale sur le temps (%d ecarts)", wrong);
	{
		Patterns a(1); a.step(0, v); a.requestNew(); a.step(16, v); a.order(0); a.applyOrder(17, false);
		CHECK(!a.trying() && same(a.live.s, a.kept[0].s), "PAT vers le pattern en cours : version gardee");
		a.live.s.tune = 60.f; a.press(4); a.step(32, v); CHECK(a.live.s.tune == 60.f && a.cur == 4, "TUNE ne change pas avec le pattern");
		a.order(2); a.restart(); CHECK(a.cur == 2 && a.position(5) == 5, "PAT puis RESET ensemble");
	}
	{	// dans le moteur : l'entree PAT au moment exact du CLOCK
		Rig g; g.run(2.37); while (g.n % 16 || g.pos > 1.5) g.step(); while (g.n % 16 != 15) g.step(); while (g.pos + 1 < g.sr * 15.0 / g.bpm - 1) g.step();
		g.r.pat.order(6); g.step(); g.step(); g.step();
		CHECK(g.r.pat.cur == 6 && g.r.pat.position(g.r.clock.step()) == 0, "PAT juste avant le CLOCK : 1re double croche du nouveau pattern");
	}
}

static void timing() {
	std::printf("[time] horloge, detection, RESET\n");
	for (float bpm : {60.f, 90.f, 132.f, 175.f}) for (int mode = 0; mode < 2; mode++) {
		Rig g(48000.f, bpm); g.useClock = mode == 0;
		g.run(2); int64_t i0 = g.r.clock.step(); int hits = 0, late = 0, wrong = 0;
		int64_t n0 = g.n;
		for (int i = 0; i < 8 * g.bar(); i++) {
			g.step();
			if (g.o.kickHit) { hits++; late = std::max(late, (int)g.pos); }
			if ((int)g.pos == 1000 && ((g.r.clock.step() - g.n) & 3) != 0) wrong++;
		}
		int adv = (int)(g.r.clock.step() - i0), exp = (int)(g.n - n0);
		CHECK(std::abs(hits - 32) <= 1 && std::abs(adv - exp) <= 1 && !wrong && late < 480, "%3.0f BPM, %-28s : %d kicks, %d pas sur %d, retard max %.1f ms", bpm,
			mode == 0 ? "CLOCK" : "kick seul", hits, adv, exp, late / 48.f);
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
		Rig n; n.r.pat.requestNew(); const float c1 = n.s.cutoff; Inputs none; bool got = false;
		n.r.init(48000.f);
		for (int i = 0; i < 100 && !got; i++) { n.r.process(n.v, none); got = n.r.pat.takeMoved() && n.r.pat.tryRumble; }
		CHECK(got && n.s.cutoff != c1, "NEW sans horloge : immediat");
		Rig m; m.run(2.5); m.r.pat.requestNew(); int64_t at = -1; float c0 = m.s.cutoff;
		for (int i = 0; i < m.bar() && at < 0; i++) { m.step(); if (m.s.cutoff != c0) at = m.r.clock.step(); }
		CHECK(at > 0 && at % 16 == 0, "NEW en marche : au debut d'une mesure (pas %d)", (int)at);
	}
	Rig g; g.run(1.3); g.step(true); while (!g.o.stepStart) g.step();
	CHECK(g.r.clock.step() == 0, "RESET : la double croche suivante est la premiere");
	Rig q; while (q.n < 5) q.step(); q.step(true);
	CHECK(q.r.clock.step() == 0, "RESET juste apres CLOCK : meme double croche");
	Rig t; t.useClock = false; t.run(2); t.bpm = 100.f; t.run(2);
	CHECK(std::fabs(t.r.clock.length() / (48000.f * .15f) - 1.f) < .01f, "kick seul : le tempo suit un changement 132 -> 100");
}

static void duckTest() {
	std::printf("[duck]\n");
	for (float src : {0.f, .5f, 1.f, 1.5f, 2.f}) for (int det = 0; det < 2; det++) {
		Rig g; g.s.source = src; g.s.groove = 0.f; g.useClock = !det; g.run(3);
		double e = 0, all = 0; int n = 0, m = 0;
		for (int i = 0; i < 4 * g.bar(); i++) {
			float y = g.step(); double t = ((g.n & 3) * g.sr * 15.0 / g.bpm + g.pos) / g.sr;
			if (t > .010 && t < .040) { e += y * y; n++; } all += y * y; m++;
		}
		float d = dB(std::sqrt(e / n)) , a = dB(std::sqrt(all / m));
		CHECK(d < -55.f, "source %.1f, %-13s : %6.1f dB sous le kick (rumble %5.1f dB)", src, det ? "kick seul" : "CLOCK", d, a);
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
		Rig g(48000.f, 132.f, i + 1); g.s = drawSettings(Settings(), r); g.r.pat.live.line.draw(r, i % 3, .5f);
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
	Rig g; auto& L = g.r.pat; L.live.every = 1; L.live.fillType = FILL_ALTERNATE; L.live.fillSteps = 8;
	for (int i = 0; i < 40 * g.bar(); i++) {
		if (i % 30011 == 0) { L.requestNew(); L.requestLine(); }
		if (i % 90001 == 50) L.press(r.below(8));
		if (i % 130003 == 70) L.order(r.below(8));
		if (i % 170003 == 0) g.bpm = r.range(70.f, 190.f);
		float y = g.step(i % 250007 == 0);
		if (!(std::fabs(y) < 100.f)) nan = true;
		pk = std::max(pk, std::fabs(y)); jump = std::max(jump, std::fabs(y - prev)); prev = y;
	}
	CHECK(!nan && pk < 2.f, "NEW, NEW LINE, patterns, PAT, RESET et tempo changes sans arret : crete %.2f", pk);
	CHECK(jump < .06f, "pas de clic : plus grand ecart entre echantillons %.4f", jump);
	jump = 0;
	for (int p = 0; p < 8; p++) { Rig w; w.r.pat.load(p); prev = 0; for (int i = 0; i < 18 * w.bar(); i++) { float y = w.step(); jump = std::max(jump, std::fabs(y - prev)); prev = y; } }
	CHECK(jump < .035f, "les 8 sons de depart, du premier kick au fill : plus grand ecart %.4f", jump);
	Rumble q; q.init(48000.f); Settings& s = q.pat.live.s; PlayParams v; nan = false; pk = 0;
	for (int i = 0; i < 48000 * 20; i++) {
		s.source = r.range(-1, 3); s.cutoff = r.range(0, 1000); s.decay = r.range(-1, 9); s.size = r.range(-1, 2); s.drive = r.range(-1, 2); s.release = r.range(-1, 1); s.tune = r.range(0, 2000); s.gate = r.range(0, 2); s.groove = r.range(-2, 9);
		Inputs in; in.kick = r.range(-3, 3); in.clockConnected = (i / 5000) & 1; in.clock = r.u() < .001f; in.reset = r.u() < .0001f;
		float y = q.process(v, in).rumble; if (!(std::fabs(y) < 100.f)) nan = true; pk = std::max(pk, std::fabs(y));
	}
	CHECK(!nan, "entrees et reglages extremes : pas de valeur invalide (crete %.1f)", pk);
	Rig z; for (float src : {0.f, 2.f}) { z.s.source = src; z.kicks = true; z.run(2); z.kicks = false; z.run(4); float a = dB(rms(z.run(1))); CHECK(a < -80.f, "source %.0f, kick arrete : silence (%.0f dB)", src, a); }
	{	// la reverbe se vide quand SOURCE la quitte
		Rig e; e.s.source = 0.f; e.s.decay = 3.f; float in = dB(rms(e.run(3))); e.s.source = 1.f; e.run(1); RoomReverb& w = e.r.rev; double x = 0;
		for (int i = 0; i < 24000; i++) { float y = w.process(0.f); x += y * y; }
		x = dB(std::sqrt(x / 24000.)) - in; CHECK(x < -35.f, "SOURCE quitte la reverbe : elle se vide (%.0f dB)", x);
	}
}

static void cpu() {
	std::printf("[cpu]\n");
	for (float src : {0.f, .5f, 1.f, 1.5f, 2.f}) {
		Rumble q; q.init(48000.f); q.pat.live = Pattern(); q.pat.live.s.source = src; PlayParams v; Inputs in; in.clockConnected = true;
		double sum = 0; const int N = 48000 * 30;
		auto t0 = std::chrono::steady_clock::now();
		for (int i = 0; i < N; i++) { in.clock = i % 5454 == 0; in.kick = i % 21816 < 9000 ? (float)((i % 1000) * 7919 % 1000) * .001f - .5f : 0.f; sum += q.process(v, in).rumble; }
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
	Pattern& p = g.r.pat.live;
	if (num == 19) { name = "19_moteur_FILL"; p.fillType = FILL_DENSE; g.s.cutoff = 120; play(24); }
	else if (num == 20) { name = "20_moteur_RISE"; p.fillType = FILL_RISE; p.fillSteps = 32; g.s.groove = 2.f; play(24); }
	else if (num == 21) { name = "21_huit_patterns"; g.r.pat.load(0); for (int i = 0; i < 8; i++) { if (i) g.r.pat.press(i); play(i ? 8 : 7); } }
	else if (num == 22) { name = "22_moteur_rond_a_riche"; g.s.source = 2.f; g.s.cutoff = 170; g.s.groove = 0.f; p.line.draw(r, PHRYGIAN, .5f); for (float c : {0.f, .5f, 1.f}) { g.s.color = c; play(4); } }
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
	if (want("patterns")) patterns();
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
