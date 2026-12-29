// g++ -std=c++11 -O2 -I src tests/ZoneVCO_test.cpp -o zonevco_test && ./zonevco_test [-v] [groupe...]
// Groupes : wave pitch alias click env level robust control random factory, et cpu (seul).
// render <dossier> : WAV à écouter ; factory <dossier> : un WAV par son d'usine.
#include "ZoneVCOFactory.hpp"
#include <chrono>
#include <complex>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace zvco;
static const float SR = 48000.f;
static const float C4 = 261.625565f;
static bool verbose = false;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what, double v, double lim) {
	++checks;
	if (!ok) ++fails;
	if (!ok || verbose) std::printf("%s %-46s %10.4g (limite %.4g)\n", ok ? "  ok " : "ECHEC", what, v, lim);
}
struct Rng {
	uint32_t s = 12345;
	float u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) / 16777216.f; }
	float b() { return 2.f * u() - 1.f; }
	int n(int k) { return (int) (u() * (float) k); }
};
static Sound randomSound(Rng& r) {
	Sound s;
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 2; ++j) {
			Zone& z = s.z[j][i];
			z.src = r.n(NUM_SRC); z.repeat = r.n(8); z.treat = r.n(NUM_TREAT); z.width = r.u(); z.level = r.b(); z.amt = r.u();
		}
		s.mod[i] = r.b(); s.intr[i] = r.b(); s.dest[i] = r.n(NUM_DEST);
	}
	s.morph = r.u(); s.smooth = r.u(); s.fold = r.u(); s.am = r.u(); s.ratio = 6.f * r.u() - 2.f; s.fmLin = 4.f * r.u(); s.fmExp = 2.f * r.u();
	s.attack = 0.001f + 0.02f * r.u(); s.decay = 0.005f + 0.2f * r.u(); s.envFm = r.b(); s.envFold = r.b();
	return s;
}

static const int N = 32768;
static void fft(std::vector<std::complex<double>>& a) {
	const size_t n = a.size();
	for (size_t i = 1, j = 0; i < n; ++i) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		const std::complex<double> wl = std::polar(1., -2. * 3.14159265358979 / (double) len);
		for (size_t i = 0; i < n; i += len) {
			std::complex<double> w(1.);
			for (size_t k = 0; k < len / 2; ++k, w *= wl) {
				const std::complex<double> u = a[i + k], v = a[i + k + len / 2] * w;
				a[i + k] = u + v; a[i + k + len / 2] = u - v;
			}
		}
	}
}
static std::vector<double> spectrum(const Sound& s, int os, int bin) {
	Engine e; e.setOversampling(os); e.set(s); e.reset();
	Inputs in; in.pitch = (float) std::log2(SR * (double) bin / N / C4);
	for (int i = 0; i < 48000; ++i) e.process(in);
	std::vector<std::complex<double>> a(N);
	for (int i = 0; i < N; ++i) { // Blackman-Harris : lobes à -92 dB
		const double t = 2. * 3.14159265358979 * i / N;
		e.process(in);
		a[i] = e.out * (0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t));
	}
	fft(a);
	std::vector<double> p(N / 2);
	for (int i = 0; i < N / 2; ++i) p[i] = std::norm(a[i]);
	return p;
}
static double harm(const std::vector<double>& p, int bin, int k) { double h = 0.; for (int d = -4; d <= 4; ++d) h += p[k * bin + d]; return h; }
static double db(double r) { return 10. * std::log10(r + 1e-20); }
static double aliasDb(const Sound& s, int os, int bin) {
	const std::vector<double> p = spectrum(s, os, bin);
	double h = 0., r = 0.;
	for (int i = 8; i < 12288; ++i) { const int d = i % bin; (d <= 5 || bin - d <= 5 ? h : r) += p[i]; }
	return db(r / h);
}
static Sound foldZone() { Sound s; s.z[0][3].treat = TREAT_FOLD; s.z[0][3].amt = 0.6f; return s; }
static Sound mixed(float smooth) {
	Sound s; s.smooth = smooth;
	s.z[0][0].src = SRC_SAW; s.z[0][1].src = SRC_PULSE; s.z[0][1].level = -0.6f; s.z[0][2].repeat = 3; s.z[0][3].src = SRC_NOISE;
	return s;
}

static void tWave() {
	const std::vector<double> p = spectrum(Sound(), 4, 149);
	double m = 0.;
	for (int k = 2; k < 60; ++k) m = std::fmax(m, harm(p, 149, k));
	check(db(m / harm(p, 149, 1)) < -90., "sinus au repos : pire harmonique (dB)", db(m / harm(p, 149, 1)), -90.);
	Sound s = foldZone();
	const std::vector<double> q = spectrum(s, 4, 149);
	check(db(harm(q, 149, 2) / harm(q, 149, 1)) > -20. && db(harm(q, 149, 4) / harm(q, 149, 1)) > -20., "fold d'une zone : harmonique 2 (dB)", db(harm(q, 149, 2) / harm(q, 149, 1)), -20.);
	float w[4], sum = 0.f, mn = 1.f;
	s.z[0][0].width = 0.f; s.z[0][1].width = 1.f;
	Engine::widths(s, w);
	for (float x : w) { sum += x; mn = std::fmin(mn, x); }
	check(std::fabs(sum - 1.f) < 1e-5f && mn > 0.0095f, "largeurs : somme 1, minimum", mn, 0.0095);
	// Smooth > 0 : pas de cassure, quels que soient les choix
	for (int hard = 0; hard < 2; ++hard) {
	Rng r; float worst = 0.f;
	for (int k = 0; k < 300; ++k) {
		Sound a = randomSound(r); a.smooth = hard ? 0.f : 0.5f; a.fold = 0.f; a.morph = k & 1 ? 0.f : r.u();
		Engine::widths(a, w);
		float x = 0.f;
		for (int i = 0; i < 3; ++i) { x += w[i]; worst = std::fmax(worst, std::fabs(Engine::preview(a, x + 5e-7f) - Engine::preview(a, x - 5e-7f))); }
	}
	if (hard) check(worst > 0.5f, "SMOOTH 0 : la cassure est bien vue", worst, 0.5);
	else check(worst < 0.05f, "SMOOTH 50 % : pire saut aux jonctions", worst, 0.05);
	}
}

static void tPitch() {
	double worst = 0.;
	for (int o = -4; o <= 4; ++o) { // compte les cycles par la phase moyenne du signal complexe
		Engine e; Inputs in; in.pitch = (float) o;
		const double f = C4 * std::pow(2., o);
		std::complex<double> c[2] = {0., 0.};
		const int L = 48000;
		for (int i = 0; i < 24000; ++i) e.process(in);
		for (int i = 0; i < 2 * L; ++i) { e.process(in); c[i / L] += (double) e.out * std::polar(0.5 - 0.5 * std::cos(6.283185307 * (i % L) / L), -6.283185307179586 * std::fmod(f * i / SR, 1.)); }
		const double df = std::arg(c[1] / c[0]) / 6.283185307 * SR / L;
		worst = std::fmax(worst, std::fabs(1200. * std::log2(1. + df / f)));
	}
	check(worst < 1., "justesse -4..+4 octaves (centiemes)", worst, 1.);
	Rng r; double w = 0.;
	for (int k = 0; k < 60; ++k) { // période inchangée : 64 échantillons exactement (750 Hz)
		Sound s = randomSound(r);
		s.fmLin = s.fmExp = s.am = 0.f; for (float& x : s.intr) x = 0.f;
		Engine e; e.set(s); e.reset();
		Inputs in; in.pitch = (float) std::log2(750. / C4);
		std::vector<float> v(48000 + 64 * 40);
		for (float& x : v) { e.process(in); x = e.out; }
		double d = 0., p = 1e-6;
		for (size_t i = 48000; i + 64 < v.size(); ++i) { d += (v[i + 64] - v[i]) * (v[i + 64] - v[i]); p += v[i] * v[i]; }
		w = std::fmax(w, std::sqrt(d / p));
	}
	check(w < 0.05, "zones au hasard : ecart d'une periode a l'autre", w, 0.05);
	Sound s; s.fmLin = 4.f; s.ratio = 1.f; // TZ, ratio entier : toute l'énergie sur les harmoniques
	const double a = aliasDb(s, 4, 149);
	check(a < -70., "FM thru-zero indice 4 : hors harmoniques (dB)", a, -70.);
}

static void tAlias() {
	Sound g; g.fold = 0.6f;
	Sound c; c.z[0][0].treat = TREAT_CRUSH; c.z[0][0].amt = 0.9f;
	struct { const char* n; Sound s; double l, h; } k[] = {{"fold zone", foldZone(), -78., -45.}, {"mixte smooth 50", mixed(0.5f), -75., -45.}, {"fold global", g, -78., -60.}, {"mixte smooth 0", mixed(0.f), -30., -20.}, {"crush", c, -45., -35.}};
	for (auto& x : k) {
		const double l = aliasDb(x.s, 4, 149), h = aliasDb(x.s, 4, 1201);
		check(l < x.l, (std::string("repliement x4 218 Hz : ") + x.n).c_str(), l, x.l);
		check(h < x.h, (std::string("repliement x4 1760 Hz : ") + x.n).c_str(), h, x.h);
		if (verbose) std::printf("      x2 : %.0f / %.0f   x8 : %.0f / %.0f\n", aliasDb(x.s, 2, 149), aliasDb(x.s, 2, 1201), aliasDb(x.s, 8, 149), aliasDb(x.s, 8, 1201));
	}
}

static float maxStep(Engine& e, const Inputs& in, int n) {
	float m = 0.f, l = e.out;
	for (int i = 0; i < n; ++i) { e.process(in); m = std::fmax(m, std::fabs(e.out - l)); l = e.out; }
	return m;
}
static void tClick() {
	Inputs in; in.pitch = -1.f;
	Rng r; float worst = 0.f;
	auto smoothSound = [&](Sound s) { // sources sans saut propre
		s.smooth = 0.6f; s.fold = s.am = s.fmExp = s.fmLin = 0.f; s.ratio = 0.f;
		for (int i = 0; i < 4; ++i) {
			s.mod[i] = s.intr[i] = 0.f;
			for (int j = 0; j < 2; ++j) { Zone& z = s.z[j][i]; z.src = r.n(2); z.repeat = r.n(3); z.treat = r.n(2); z.width = 0.4f + 0.3f * z.width; z.amt *= 0.3f; }
		}
		return s;
	};
	for (int k = 0; k < 200; ++k) {
		const Sound a = smoothSound(randomSound(r)), b = smoothSound(randomSound(r));
		Engine e; e.set(a); e.reset();
		for (int i = 0; i < 9600 + 37 * k; ++i) e.process(in);
		const float s0 = maxStep(e, in, 800);
		if (k & 1) e.recall(b); else { Sound c = a; for (int i = 0; i < 4; ++i) { c.z[0][i].src = b.z[0][i].src; c.z[0][i].treat = b.z[0][i].treat; c.z[0][i].repeat = b.z[0][i].repeat; } e.set(c); }
		const float s1 = maxStep(e, in, 960);
		for (int i = 0; i < 14400; ++i) e.process(in);
		const float s2 = maxStep(e, in, 800);
		worst = std::fmax(worst, s1 / std::fmax(s0, s2));
	}
	check(worst < 1.6f, "changement de son : saut / pente normale", worst, 1.6);
	// Une rafale de changements finit bien sur le dernier son demandé
	Engine e, ref; Sound last;
	for (int k = 0; k < 50; ++k) { last = randomSound(r); last.intr[0] = 0.f; if (k & 1) e.recall(last); else e.set(last); for (int i = 0; i < 100; ++i) e.process(in); }
	for (int i = 0; i < 48000; ++i) e.process(in);
	ref.set(last); ref.reset();
	for (int i = 0; i < 48000; ++i) ref.process(in);
	Inputs sy = in; float d = 0.f;
	for (int i = 0; i < 48000; ++i) { sy.sync = i == 10 ? 10.f : 0.f; e.process(sy); ref.process(sy); if (i > 40000) d = std::fmax(d, std::fabs(e.out - ref.out)); }
	check(d < 0.02f, "rafale de changements : ecart au son final (V)", d, 0.02);
}

static void tEnv() {
	Engine e; Sound s; s.attack = 0.01f; s.decay = 0.2f; e.set(s); e.reset();
	Inputs in; e.process(in);
	check(e.env == 0.f, "enveloppe au repos", e.env, 0.);
	in.trig = 10.f; int up = 0;
	while (e.env < 1.f && up < 48000) { e.process(in); ++up; }
	check(std::abs(up - 480) < 5, "attaque 10 ms (echantillons)", up, 480);
	for (int i = 0; i < 9600; ++i) e.process(in);
	check(std::fabs(e.env - 0.01f) < 0.002f, "declin : valeur au bout de DECAY", e.env, 0.01);
	// L'enveloppe anime la zone ; un cable dans Z la remplace
	Sound z; z.z[0][3].treat = TREAT_FOLD; z.mod[3] = 1.f; z.attack = 2.f;
	auto diff = [&](bool trig, bool cable) {
		Engine a, b; a.set(z); a.reset(); b.set(z); b.reset();
		Inputs x, y; x.zOn[3] = y.zOn[3] = cable; float d = 0.f;
		for (int i = 0; i < 48000; ++i) { x.trig = trig && i > 10 ? 10.f : 0.f; a.process(x); b.process(y); d = std::fmax(d, std::fabs(a.out - b.out)); }
		return d;
	};
	check(diff(true, false) > 0.5f, "TRIG anime la zone (V)", diff(true, false), 0.5);
	check(diff(true, true) == 0.f, "cable dans Z4 : enveloppe debranchee (V)", diff(true, true), 0.);
	// SYNC : esclave calé sur le maître, même période
	Engine c; Inputs q; q.pitch = 0.3f; std::vector<float> v;
	for (int i = 0; i < 24000; ++i) { q.sync = i % 100 < 50 ? 5.f : -5.f; c.process(q); v.push_back(c.out); }
	double d = 0., p = 0.;
	for (int i = 20000; i < 23900; ++i) { d += std::pow(v[i + 100] - v[i], 2); p += v[i] * v[i]; }
	check(std::sqrt(d / p) < 1e-2, "SYNC : ecart entre deux cycles du maitre", std::sqrt(d / p), 1e-2);
	// Un continu dans MOD ne désaccorde pas
	Engine g; Sound f; f.fmLin = 1.f; g.set(f); g.reset(); Inputs m; m.modOn = true; m.mod = 3.f;
	for (int i = 0; i < 48000 * 3; ++i) g.process(m);
	int cr = 0; float l = g.out;
	for (int i = 0; i < 48000; ++i) { g.process(m); cr += l < 0.f && g.out >= 0.f; l = g.out; }
	check(std::abs(cr - 262) <= 1, "continu dans MOD : frequence (Hz)", cr, 262);
}

static void tLevel() {
	Rng r; float lo = 1e9f, hi = 0.f, pk = 0.f; // lo en crete : une impulsion etroite a une faible valeur efficace
	for (int k = 0; k < 400; ++k) {
		Sound s = randomSound(r);
		s.am = s.fmLin = s.fmExp = 0.f; for (int i = 0; i < 4; ++i) { s.mod[i] = s.intr[i] = 0.f; s.z[0][i].level = r.u() < 0.5f ? 1.f : -0.7f; } s.morph = 0.f; s.envFold = 0.f;
		Engine e; e.setOversampling(2); e.set(s); e.reset(); Inputs in;
		for (int i = 0; i < 24000; ++i) e.process(in);
		double p = 0.; float c = 0.f;
		for (int i = 0; i < 4800; ++i) { e.process(in); p += e.out * e.out; c = std::fmax(c, std::fabs(e.out)); }
		pk = std::fmax(pk, c);
		const float v = (float) std::sqrt(p / 4800.); lo = std::fmin(lo, c); hi = std::fmax(hi, v);
	}
	check(lo > 4.5f, "crete du son le plus faible (V)", lo, 4.5);
	check(hi < 4.f, "niveau efficace le plus fort (V)", hi, 4.);
	check(pk < 9.5f, "crete (V)", pk, 9.5);
}

static void tRobust() {
	Rng r; float pk = 0.f; bool fin = true;
	Engine e; e.setOversampling(2); Inputs in;
	const float bad[3] = {NAN, INFINITY, -1e30f};
	for (int k = 0; k < 10000; ++k) {
		const Sound s = randomSound(r);
		if (r.n(3)) e.recall(s); else e.set(s);
		in.pitch = 12.f * r.b(); in.modOn = r.n(4) == 0;
		for (int i = 0; i < 4; ++i) { in.zOn[i] = r.n(2) != 0; in.z[i] = 10.f * r.b(); }
		const bool b = r.n(20) == 0;
		for (int i = 0; i < 300; ++i) {
			in.mod = 10.f * r.b(); in.morph = 5.f * r.b(); in.fold = 5.f * r.b(); in.sync = 5.f * r.b(); in.trig = i & 64 ? 10.f : 0.f;
			if (b && i == 5) { in.pitch = bad[k % 3]; in.mod = in.morph = in.sync = in.z[1] = bad[(k + 1) % 3]; }
			e.process(in);
			if (!std::isfinite(e.out) || !std::isfinite(e.modOut)) fin = false;
			pk = std::fmax(pk, std::fabs(e.out));
		}
	}
	check(fin, "10 000 sons au hasard : valeurs finies", fin, 1);
	check(pk <= 10.f, "10 000 sons au hasard : crete (V)", pk, 10.);
	for (float sr : {44100.f, 96000.f, 192000.f}) {
		Engine x; x.setSampleRate(sr); Inputs q; int cr = 0; for (int i = 0; i < 2000; ++i) x.process(q); float l = x.out; // apres le pre-echo du filtre
		for (int i = 0; i < (int) sr; ++i) { x.process(q); cr += l < 0.f && x.out >= 0.f; l = x.out; }
		check(std::abs(cr - 262) <= 1, "Do4 selon la frequence d'echantillonnage", cr, 262);
	}
}

// ---- contrôleur simulé
struct Lc {
	Control c;
	void cc(int n, int v) { const uint8_t b[3] = {0xB8, (uint8_t) n, (uint8_t) v}; c.midiIn(b, 3); }
	void knob(int k, int v) { cc(k < 8 ? 21 + k : 41 + k - 8, v); }
	void pad(int p, bool on) { const uint8_t b[3] = {(uint8_t) (on ? 0x98 : 0x88), (uint8_t) (p < 4 ? 9 + p : 21 + p), (uint8_t) (on ? 127 : 0)}; c.midiIn(b, 3); }
	void tap(int p) { pad(p, true); wait(0.05f); pad(p, false); }
	void arrow(int a, bool on) { cc(114 + a, on ? 127 : 0); }
	void wait(float t) { for (float x = 0.f; x < t; x += 0.001f) c.tick(0.001f); }
};
static bool eq(const Sound& a, const Sound& b) { return std::memcmp(&a, &b, sizeof(Sound)) == 0; }
#define T(x) check(x, #x, 0, 0)
static void tControl() {
	{ // aller-retour de chaque réglage, sur toute la course
		Rng r; float worst = 0.f;
		for (int k = 0; k < 20000; ++k) {
			Sound s; float rnd = 0.3f; const int ab = r.n(2); const bool fr = r.n(2) != 0;
			const Id id = idAt(r.n(3), r.n(16));
			setNorm(s, rnd, ab, id, r.u(), fr);
			const float n = getNorm(s, rnd, ab, id, fr);
			Sound q = s; setNorm(q, rnd, ab, id, n, fr);
			worst = std::fmax(worst, std::fabs(getNorm(q, rnd, ab, id, fr) - n));
			char b[16]; float w[4]; Engine::widths(s, w); valueText(s, rnd, ab, id, w, b, sizeof(b));
			if (std::strlen(b) > 5) check(false, (std::string("texte trop long : ") + b).c_str(), 0, 5);
			sanitize(q); if (!eq(q, s)) { Sound z = s; sanitize(z); worst = eq(z, s) ? worst : 1.f; }
		}
		check(worst < 1e-4f, "reglages : aller-retour potard / valeur", worst, 1e-4);
	}
	{ // un potard : première valeur ignorée, puis pas de saut, butées atteintes, étape d'annulation unique
		Lc l; l.knob(4, 100); T(l.c.s.z[0][0].level == 1.f); // FORM, LEVEL zone 1
		l.knob(4, 90); T(l.c.s.z[0][0].level < 1.f && l.c.s.z[0][0].level > 0.7f);
		for (int v = 89; v >= 0; --v) l.knob(4, v);
		T(l.c.s.z[0][0].level == -1.f); T(l.c.nPast == 1);
		for (int v = 0; v <= 127; ++v) l.knob(4, v);
		T(l.c.s.z[0][0].level == 1.f);
		l.tap(PAD_UNDO); T(l.c.s.z[0][0].level == 1.f); T(l.c.nPast == 0);
		l.pad(PAD_UNDO, true); l.wait(0.7f); l.pad(PAD_UNDO, false); T(l.c.nPast == 1);
	}
	{ // choix : chaque valeur est atteinte en tournant lentement
		Lc l; bool seen[NUM_SRC] = {false}; l.knob(0, 0);
		for (int v = 1; v <= 127; ++v) { l.knob(0, v); seen[l.c.s.z[0][0].src] = true; }
		bool all = true; for (bool x : seen) all = all && x;
		T(all); T(l.c.s.z[0][0].src == SRC_NOISE);
		l.tap(1); T(l.c.page == PG_TREAT); // MOD zone 1 : le zéro central se retrouve
		int zeros = 0; l.knob(4, 64);
		for (int v = 63; v >= 0; --v) l.knob(4, v);
		for (int v = 1; v <= 127; ++v) { l.knob(4, v); zeros += l.c.s.mod[0] == 0.f; }
		T(zeros >= 1); T(l.c.s.mod[0] == 1.f);
		l.arrow(AR_UP, true); l.knob(4, 100); l.arrow(AR_UP, false); T(l.c.s.mod[0] == 0.f);
	}
	{ // pages, A/B, verrous, hasard
		Lc l; l.tap(2); T(l.c.page == PG_GLOBAL); l.tap(0); T(l.c.page == PG_FORM);
		l.tap(PAD_AB); T(l.c.ab == 1); l.knob(4, 100); l.knob(4, 0); T(l.c.s.z[1][0].level == -1.f && l.c.s.z[0][0].level == 1.f);
		l.tap(PAD_COPY); T(l.c.s.z[0][0].level == -1.f);
		const Sound s = l.c.s;
		l.pad(PAD_RND, true); l.tap(0); l.pad(PAD_RND, false); T(l.c.lock[0]); T(eq(l.c.s, s)); T(l.c.page == PG_FORM);
		l.tap(PAD_RND); T(!eq(l.c.s, s)); T(l.c.change == Control::REPLACED);
		l.tap(PAD_UNDO); T(eq(l.c.s, s));
	}
	{ // presets
		Lc l; l.tap(PAD_PRESETS); T(l.c.presetView); T(!l.c.bank.p[7].used);
		l.c.s.fold = 0.5f; const Sound a = l.c.s;
		l.arrow(AR_RIGHT, true); l.tap(2); T(l.c.bank.p[2].used); // case vide : tout de suite
		l.c.s.fold = 0.9f; l.pad(2, true); l.wait(0.5f); l.pad(2, false); T(l.c.bank.p[2].s.fold == 0.5f); // trop court
		l.pad(3, true); l.pad(3, false); T(l.c.bank.p[3].s.fold == 0.9f);
		l.pad(3, true); l.c.s.fold = 0.1f; l.wait(1.1f); l.pad(3, false); T(l.c.bank.p[3].s.fold == 0.1f); // tenu : remplace
		l.arrow(AR_RIGHT, false); l.tap(2); T(eq(l.c.s, a)); T(l.c.preset == 2 && !l.c.edited);
		l.arrow(AR_UP, true); l.arrow(AR_UP, false); T(l.c.bankNo == 1); l.tap(0); T(eq(l.c.s, a)); // vide : rien
		l.arrow(AR_DOWN, true); l.arrow(AR_DOWN, false); T(l.c.bankNo == 0);
		l.arrow(AR_LEFT, true); l.arrow(AR_LEFT, false); T(!l.c.presetView);
		l.arrow(AR_RIGHT, true); l.arrow(AR_RIGHT, false); T(l.c.preset == 3); // preset suivant
		l.arrow(AR_RIGHT, true); l.arrow(AR_RIGHT, false); T(l.c.preset == 2);
		l.knob(4, 100); l.knob(4, 50); T(l.c.edited); // PRESETS puis relâchement du pad 8 : pas de rappel
	}
	{ // autres canaux ignorés ; LED : tout est envoyé puis plus rien ne change
		Lc l; const uint8_t b[3] = {0x90, 9 + 1, 127}; l.c.midiIn(b, 3); T(l.c.page == PG_FORM && !l.c.received);
		l.c.tick(0.001f); Out o; int n = 0; while (l.c.nextOut(o)) ++n; check(n == 1 + kLeds, "LED envoyees au demarrage", n, 1 + kLeds);
		l.c.tick(0.001f); T(!l.c.nextOut(o));
		l.tap(1); int green = -1; while (l.c.nextOut(o)) if (o.b[0] == 0x98 && o.b[2] == L_GREEN) green = o.b[1];
		check(green == 10, "LED de la page TREAT", green, 10);
	}
	{ // souris : chaque zone de l'écran répond au bon endroit
		using namespace scr; bool ok = true;
		for (int k = 0; k < 16; ++k) { const Hit h = hit((k % 8 + 0.5f) * CELL_W, CELL_Y + (k / 8 + 0.5f) * CELL_H, false); ok = ok && h.what == CELL && h.i == k; }
		for (int k = 0; k < 8; ++k) { const Hit h = hit((k % 4 + 0.5f) * 60.f, CELL_Y + (k / 4 + 0.5f) * CELL_H, true); ok = ok && h.what == SLOT && h.i == k; }
		for (int k = 0; k < NUM_FOOT; ++k) { const Hit h = hit((k + 0.5f) * 48.f, 165.f, false); ok = ok && h.what == FOOT && h.i == k; }
		for (int k = 0; k < 3; ++k) { const Hit h = hit(TAB_X[k] + 5.f, 5.f, false); ok = ok && h.what == TAB && h.i == k; }
		T(ok); T(hit(120.f, 50.f, false).what == NONE); T(hit(-1.f, 5.f, false).what == NONE); T(hit(239.9f, 169.9f, false).i == F_PRESETS);
	}
}

static void tRandom() {
	Rng r; int silent = 0, bad = 0, harsh = 0, lockFail = 0; float change[2] = {0.f, 0.f}; double lo = 1e9;
	for (int m = 0; m < 2; ++m) {
		Control c; c.seed(77 + m); c.rnd = m ? 1.f : 0.15f; c.ab = 0;
		for (int k = 0; k < 10000; ++k) {
			if (!m) { c.s = foldZone(); c.nPast = 0; }
			const Sound b = c.s; const int l = k % 4; for (int p = 0; p < 3; ++p) c.lock[p] = l == p + 1;
			c.random();
			Sound z = c.s; sanitize(z); if (!eq(z, c.s)) ++bad;
			if (l == 1) for (int i = 0; i < 4; ++i) if (c.s.z[0][i].src != b.z[0][i].src || c.s.z[0][i].width != b.z[0][i].width) { ++lockFail; break; }
			if (l == 3 && (c.s.ratio != b.ratio || c.s.dest[0] != b.dest[0])) ++lockFail;
			if (std::memcmp(c.s.z[1], b.z[1], sizeof(b.z[1])) || c.s.morph != b.morph) ++lockFail;
			for (int i = 0; i < 4; ++i) change[m] += std::fabs(c.s.z[0][i].width - b.z[0][i].width);
			if (!l) { int h = 0; for (int i = 0; i < 4; ++i) h += c.s.z[0][i].src == SRC_NOISE || c.s.z[0][i].treat == TREAT_CRUSH; harsh += h > 2; }
			if (k % 25 == 0) {
				Engine e; e.setOversampling(2); e.set(c.s); e.reset(); Inputs in; double p = 0.;
				for (int i = 0; i < 9600; ++i) { e.process(in); if (i >= 4800) p += e.out * e.out; }
				lo = std::fmin(lo, std::sqrt(p / 4800.)); if (p / 4800. < 0.25) ++silent;
			}
		}
	}
	check(bad == 0, "hasard : valeurs hors bornes", bad, 0);
	check(lockFail == 0, "hasard : page verrouillee, forme B ou MORPH touches", lockFail, 0);
	check(harsh == 0, "hasard : plus de deux zones Noise / Crush", harsh, 0);
	check(silent == 0, "hasard : sons muets (moins de 0,5 V)", silent, 0);
	check(change[0] < 0.2f * change[1], "hasard dose : variation a 15 % / a 100 %", change[0] / change[1], 0.2);
	if (verbose) std::printf("      niveau le plus faible : %.2f V\n", lo);
}

static void tFactory() {
	Bank b; factoryBank(b); int n = 0;
	for (int i = 0; i < kPresets; ++i) {
		if (!b.p[i].used) continue;
		++n;
		double lv[3], pk = 0.;
		for (int v = 0; v < 3; ++v) { // forme A, forme B, A avec TRIG
			Engine e; Sound s = b.p[i].s; if (v == 1) s.morph = 1.f; e.set(s); e.reset(); Inputs in; in.pitch = -1.f; double p = 0.;
			for (int k = 0; k < 14400; ++k) { in.trig = v == 2 && k > 4800 ? 10.f : 0.f; e.process(in); if (k >= 4800) { p += e.out * e.out; pk = std::fmax(pk, std::fabs(e.out)); } }
			lv[v] = std::sqrt(p / 9600.);
		}
		if (verbose) std::printf("      %d-%d %-11s A %.2f V  B %.2f V  TRIG %.2f V  crete %.1f V\n", i / 8 + 1, i % 8 + 1, b.p[i].name, lv[0], lv[1], lv[2], pk);
		if (lv[0] < 1. || lv[1] < 1. || pk > 9.5) check(false, b.p[i].name, lv[0], 1.);
	}
	check(n == 32, "sons d'usine", n, 32);
}

static void tCpu() {
	Rng r;
	Sound h = mixed(0.5f); for (int i = 0; i < 4; ++i) { h.z[1][i] = foldZone().z[0][3]; h.intr[i] = 0.4f; h.mod[i] = 0.3f; }
	h.dest[0] = DEST_WIDTH; h.dest[1] = DEST_LEVEL; h.morph = 0.5f; h.fold = 0.3f; h.am = 0.5f; h.fmLin = 1.5f; h.fmExp = 0.2f;
	struct { const char* n; Sound s; } k[] = {{"sinus", Sound()}, {"fold d'une zone", foldZone()}, {"tout actif, morph 50 %", h}};
	std::printf("Temps de calcul, %% d'un coeur a 48 kHz      x1    x2    x4    x8\n");
	for (auto& x : k) {
		std::printf("  %-38s", x.n);
		for (int os : {1, 2, 4, 8}) {
			double best = 1e9;
			for (int t = 0; t < 5; ++t) {
				Engine e; e.setOversampling(os); e.set(x.s); e.reset(); Inputs in; volatile float s = 0.f;
				for (int i = 0; i < 5000; ++i) e.process(in);
				const auto a = std::chrono::steady_clock::now();
				for (int i = 0; i < 96000; ++i) { e.process(in); s = s + e.out; }
				best = std::fmin(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count() / 2. * 100.);
			}
			std::printf("%6.2f", best);
			if (os == 4 && x.n[0] == 't') check(best < 2.5, "CPU x4 tout actif (%)", best, 2.5);
		}
		std::printf("\n");
	}
}

static void wav(const std::string& f, const std::vector<float>& b) {
	FILE* o = std::fopen(f.c_str(), "wb");
	if (!o) { std::printf("ecriture impossible : %s\n", f.c_str()); return; }
	const uint32_t n = (uint32_t) b.size() * 2, h[] = {0x46464952u, 36 + n, 0x45564157u, 0x20746d66u, 16, 0x00010001u, 48000, 96000, 0x00100002u, 0x61746164u, n};
	std::fwrite(h, 4, 11, o);
	for (float x : b) { const int16_t v = (int16_t) (32767.f * clampf(x, -1.f, 1.f)); std::fwrite(&v, 2, 1, o); }
	std::fclose(o);
}
static void render(const std::string& dir) {
	typedef std::function<void(float, Sound&, Inputs&)> Fn;
	struct Snd { const char* n; Sound s; Fn f; };
	auto tri = [](float t, float p) { const float x = std::fmod(t / p, 1.f); return x < 0.5f ? 2.f * x : 2.f - 2.f * x; };
	Sound cr; cr.z[0][0].treat = TREAT_CRUSH; Sound mi; mi.z[0][2].treat = TREAT_MIRROR; mi.z[0][2].repeat = 1;
	Sound en = foldZone(); en.z[0][3].amt = 0.f; en.mod[3] = 1.f; en.decay = 0.4f;
	Sound in4 = foldZone(); in4.intr[3] = 0.8f; in4.ratio = 1.f;
	std::vector<Snd> l = {
		{"11_crush_zone1", cr, [&](float t, Sound& s, Inputs&) { s.z[0][0].amt = tri(t, 4.f); }},
		{"12_miroir_zone3", mi, [&](float t, Sound& s, Inputs&) { s.z[0][2].amt = tri(t, 4.f); }},
		{"13_enveloppe_sur_fold_zone4", en, [](float t, Sound&, Inputs& in) { in.trig = std::fmod(t, 0.5f) < 0.1f ? 10.f : 0.f; }},
		{"14_modulant_audio_sur_zone4", in4, [&](float t, Sound& s, Inputs&) { s.intr[3] = tri(t, 8.f); }},
		{"15_changement_de_son_sans_clic", mixed(0.4f), [](float t, Sound& s, Inputs&) {
			static const Sound k[4] = {mixed(0.4f), foldZone(), mixed(0.1f), Sound()}; s = k[(int) (t * 2.f) & 3]; }}};
	for (auto& x : l) {
		Engine e; e.setOversampling(8); e.set(x.s); e.reset(); Inputs in; in.pitch = -1.25f;
		std::vector<float> b(8 * 48000); Sound s = x.s; int last = -1;
		for (size_t i = 0; i < b.size(); ++i) {
			const float t = (float) i / SR;
			if (i % 32 == 0) { x.f(t, s, in); const int st = (int) (t * 2.f); if (x.n[1] == '5' && st != last) e.recall(s); else if (x.n[1] != '5') e.set(s); last = st; }
			e.process(in);
			b[i] = 0.09f * e.out * std::fmin(1.f, std::fmin(t, 8.f - t) * 50.f);
		}
		wav(dir + "/" + x.n + ".wav", b);
		std::printf("%s.wav\n", x.n);
	}
}

static void renderFactory(const std::string& dir) {
	Bank b; factoryBank(b);
	for (int i = 0; i < kPresets; ++i) {
		if (!b.p[i].used) continue;
		Engine e; Sound s = b.p[i].s; e.setOversampling(8); e.set(s); e.reset(); Inputs in;
		static const float n[8] = {0, 0, 7, 3, 12, 0, 10, 5};
		std::vector<float> y(6 * 48000);
		for (size_t k = 0; k < y.size(); ++k) { // 4 s de notes, puis 2 s tenues en allant de A à B
			const float t = (float) k / SR; const int st = (int) (t * 3.f);
			in.pitch = (i < 8 ? -2.f : -1.f) + (t < 4.f ? n[st & 7] / 12.f : 0.f);
			in.trig = std::fmod(t * 3.f, 1.f) < 0.3f && t < 4.1f ? 10.f : 0.f;
			in.morph = t > 4.f ? 5.f * std::fmin((t - 4.f) / 1.6f, 1.f) : 0.f;
			e.process(in);
			y[k] = 0.09f * e.out * std::fmin(1.f, std::fmin(t, 6.f - t) * 50.f);
		}
		char f[64]; std::snprintf(f, sizeof(f), "/usine_%d-%d_%s.wav", i / 8 + 1, i % 8 + 1, b.p[i].name);
		for (char* q = f; *q; ++q) if (*q == ' ') *q = '_';
		wav(dir + f, y);
	}
}

int main(int argc, char** argv) {
	std::vector<std::string> g;
	for (int i = 1; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "-v") verbose = true;
		else if (a == "render" && i + 1 < argc) { render(argv[i + 1]); return 0; }
		else if (a == "factory" && i + 1 < argc && argv[i + 1][0] != '-') { renderFactory(argv[i + 1]); return 0; }
		else g.push_back(a);
	}
	struct { const char* n; void (*f)(); } t[] = {{"wave", tWave}, {"pitch", tPitch}, {"alias", tAlias}, {"click", tClick}, {"env", tEnv}, {"level", tLevel}, {"robust", tRobust}, {"control", tControl}, {"random", tRandom}, {"factory", tFactory}, {"cpu", tCpu}};
	for (auto& x : t) {
		bool run = g.empty();
		for (auto& a : g) run = run || a == x.n;
		if (run) x.f();
	}
	std::printf("%d controles, %d echec(s)\n", checks, fails);
	return fails ? 1 : 0;
}
