// Banc de test hors Rack du DSP Ambre (docs/Specs/Ambre_Specs.md, « Critères d'acceptation »).
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Ambre_test.cpp -o ambre_test
//   ./ambre_test [-v] [groupe...]   tests automatiques (-v : mesures ; groupes : voir main())
//   ./ambre_test render <dossier> [son...]   sons à écouter (WAV stéréo 48 kHz)
#include "AmbreEngine.hpp"
#include <algorithm>
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <string>
#include <vector>

using namespace ambre;
static const double kPi = 3.14159265358979323846;
static const float SR = 48000.f;
static int failures = 0;
static bool verbose = false;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL l.%d: ", __LINE__); \
	std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
#define INFO(...) do { if (verbose) std::printf(__VA_ARGS__); } while (0)

typedef std::vector<float> Buf;
typedef std::function<void(double, Params&)> Mod; // temps en secondes -> réglages
enum { OUT = 0, OSC1, OSC2, ENV };

static double db(double x) { return 20. * std::log10(x > 1e-12 ? x : 1e-12); }
static double rms(const Buf& b, size_t from = 0, size_t to = 0) {
	if (!to) to = b.size();
	double s = 0.;
	for (size_t i = from; i < to; ++i) s += (double) b[i] * b[i];
	return std::sqrt(s / (double) (to - from));
}
static double peak(const Buf& b, size_t from = 0) {
	double m = 0.;
	for (size_t i = from; i < b.size(); ++i) m = std::max(m, (double) std::fabs(b[i]));
	return m;
}
static double maxJump(const Buf& b, size_t from, size_t to) { // dérivée seconde : révèle les clics
	double m = 0.;
	for (size_t i = from + 2; i < to; ++i)
		m = std::max(m, (double) std::fabs(b[i] - 2.f * b[i - 1] + b[i - 2]));
	return m;
}
static Buf run(Params p, double s, const Mod& mod = Mod(), int which = OUT, float sr = SR) {
	static Engine e;
	e.setSampleRate(sr);
	e.reset();
	Buf b((size_t) (s * sr));
	for (size_t i = 0; i < b.size(); ++i) {
		if (mod) mod((double) i / sr, p);
		const Output o = e.process(p);
		b[i] = which == OUT ? o.out : (which == OSC1 ? o.osc1 : (which == OSC2 ? o.osc2 : o.env));
	}
	return b;
}
// Réglages neutres : pas de dérive, un seul oscillateur dans le mélange.
static Params plain() {
	Params p;
	p.drift = 0.f;
	p.osc[1].tune = 0.f;
	p.osc[1].level = 0.f;
	return p;
}

typedef std::complex<double> cd;
static std::vector<double> spectrum(const Buf& b, size_t n) { // amplitude, fenêtre de Blackman-Harris
	std::vector<cd> a(n);
	const size_t off = b.size() - n;
	for (size_t i = 0; i < n; ++i) {
		const double t = 2. * kPi * (double) i / (double) n;
		a[i] = b[off + i] * (0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t)) / 0.35875;
	}
	for (size_t i = 1, j = 0; i < n; ++i) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		std::vector<cd> w(len / 2);
		for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar(1., -2. * kPi * (double) k / (double) len);
		for (size_t i = 0; i < n; i += len)
			for (size_t k = 0; k < len / 2; ++k) {
				const cd u = a[i + k], v = a[i + k + len / 2] * w[k];
				a[i + k] = u + v; a[i + k + len / 2] = u - v;
			}
	}
	std::vector<double> m(n / 2);
	for (size_t i = 0; i < n / 2; ++i) m[i] = 2. * std::abs(a[i]) / (double) n;
	return m;
}
// Fréquence par interpolation du pic le plus fort entre lo et hi.
static double findPeak(const Buf& b, double lo, double hi, double* amp = nullptr) {
	size_t n = 1;
	while (n * 2 <= b.size()) n *= 2;
	const std::vector<double> m = spectrum(b, n);
	const double bin = SR / (double) n;
	size_t k = std::max<size_t>(1, (size_t) (lo / bin));
	for (size_t i = k; i < std::min(m.size() - 1, (size_t) (hi / bin) + 1); ++i) if (m[i] > m[k]) k = i;
	const double a = std::log(m[k - 1] + 1e-15), c = std::log(m[k] + 1e-15), d = std::log(m[k + 1] + 1e-15);
	if (amp) *amp = m[k];
	return ((double) k + 0.5 * (a - d) / (a - 2. * c + d)) * bin;
}
static double cents(double f, double want) { return 1200. * std::log2(f / want); }
static double note(double v) { return 261.6255653 * std::pow(2., v); }

// Raies hors de la grille k·f0, en dB par rapport à la plus forte. f0 est un multiple exact du pas.
static double alias(const Buf& b, size_t n, size_t k0, double top, double* at) {
	const std::vector<double> m = spectrum(b, n);
	double ref = 0., worst = 0.;
	for (size_t i = 8; i < m.size() && (double) i * SR / (double) n < top; ++i) {
		const size_t r = i % k0, d = std::min(r, k0 - r);
		if (d <= 5) ref = std::max(ref, m[i]);
		else if (m[i] > worst) { worst = m[i]; *at = (double) i * SR / (double) n; }
	}
	return db(worst) - db(ref);
}

// ---------------------------------------------------------------------------
static void testPitch() {
	for (int oct = -3; oct <= 4; ++oct) {
		Params p = plain(); p.voct = (float) oct;
		const double c = cents(findPeak(run(p, 2.8, Mod(), OSC1), note(oct) * 0.9, note(oct) * 1.1), note(oct));
		INFO("justesse C%d : %+.4f cent\n", oct + 4, c);
		CHECK(std::fabs(c) < 1., "C%d : %+.2f cents", oct + 4, c);
	}
	Params p = plain(); p.voct = 1.f; p.osc[0].track = false;
	CHECK(std::fabs(cents(findPeak(run(p, 2.8, Mod(), OSC1), 200, 300), note(0))) < 1., "KBT off suit V/OCT");
	static const double ratio[5] = {0, 0.5, 0.25, 0.25, 2. / 3.};
	for (int s = 1; s < 5; ++s) {
		Params q = plain(); q.osc[0].sub = s; q.osc[0].level = 0.f;
		const double want = note(0) * ratio[s], f = findPeak(run(q, 2.8), want * 0.8, want * 1.2);
		INFO("sub %d : rapport %.5f\n", s, f / note(0));
		CHECK(std::fabs(cents(f, want)) < 1., "sub %d : %.2f Hz", s, f);
	}
	// FM dans un sens, dans l'autre, puis croisée : la note ne bouge pas.
	for (int k = 1; k <= 3; ++k) {
		Params q = plain(); q.osc[1].tune = 1.f; q.osc[0].wave = q.osc[1].wave = 0.25f;
		if (k & 1) q.osc[0].fm = 0.4f;
		if (k & 2) q.osc[1].fm = 0.4f;
		for (int i = 0; i < 2; ++i) {
			const double want = note(i), f = findPeak(run(q, 2.8, Mod(), OSC1 + i), want * 0.97, want * 1.03);
			INFO("FM 40 %% %s, OSC %d : %+.3f cent\n", k == 1 ? "2 > 1" : (k == 2 ? "1 > 2" : "croisee"), i + 1, cents(f, want));
			CHECK(std::fabs(cents(f, want)) < 3., "FM %d, OSC %d : %+.2f cents", k, i + 1, cents(f, want));
		}
	}
}

static void testWave() {
	INFO("niveau (dB RMS) WAVE x SHAPE ; ref. scie simple\n  SHAPE ");
	for (int j = -4; j <= 4; ++j) INFO("%7d", j * 25);
	INFO("\n");
	Params p = plain(); p.voct = -1.f;
	const double ref = db(rms(run(p, 0.6, Mod(), OSC1), 9600));
	double lo0 = 1e9, hi0 = -1e9, lo = 1e9, hi = -1e9, pk = 0.;
	for (int i = 0; i <= 16; ++i) {
		INFO("  %3d %% ", i * 100 / 16);
		for (int j = -4; j <= 4; ++j) {
			p.osc[0].wave = (float) i / 16.f; p.osc[0].shape = 0.25f * (float) j;
			const Buf b = run(p, 0.6, Mod(), OSC1);
			const double d = db(rms(b, 9600)) - ref;
			INFO("%7.2f", d);
			lo = std::min(lo, d); hi = std::max(hi, d); pk = std::max(pk, peak(b, 9600));
			if (j == 0) { lo0 = std::min(lo0, d); hi0 = std::max(hi0, d); }
		}
		INFO("\n");
	}
	INFO("ecart SHAPE 0 : %.2f dB ; ecart total : %.2f dB ; crete max %.2f\n", hi0 - lo0, hi - lo, pk);
	CHECK(hi0 - lo0 < 2., "WAVE : ecart %.2f dB", hi0 - lo0);
	CHECK(hi - lo < 6., "WAVE x SHAPE : ecart %.2f dB", hi - lo);

	// Symétries connues : carré et triangle sans harmoniques paires, scie doublée = une octave plus haut.
	p = plain();
	{
		p.osc[0].wave = 0.f;
		const Buf b = run(p, 1.6, Mod(), OSC1);
		double a1, worst = 0.;
		findPeak(b, note(0) * 0.9, note(0) * 1.1, &a1);
		for (int h = 2; h <= 12; ++h) { double a; findPeak(b, note(0) * (h - 0.1), note(0) * (h + 0.1), &a); worst = std::max(worst, a); }
		INFO("sinus : harmonique la plus forte %.1f dB\n", db(worst / a1));
		CHECK(db(worst / a1) < -80., "sinus impur : %.1f dB", db(worst / a1));
	}
	const float w[3] = {0.25f, 1.f, 0.5f};
	for (int i = 0; i < 3; ++i) {
		p.osc[0].wave = w[i]; p.osc[0].shape = i == 2 ? 0.5f : 0.f;
		const Buf b = run(p, 1.6, Mod(), OSC1);
		double a1, a2;
		findPeak(b, note(0) * 0.9, note(0) * 1.1, &a1);
		findPeak(b, note(0) * 1.9, note(0) * 2.1, &a2);
		INFO("%s : H2/H1 = %+.1f dB\n", i == 0 ? "triangle" : (i == 1 ? "carre" : "scie doublee"), db(a2 / a1));
		CHECK(i == 2 ? db(a2 / a1) > 60. : db(a2 / a1) < -60., "harmonique 2 de l'onde %d : %.1f dB", i, db(a2 / a1));
	}
	// Triangle dont la forme est balayée : aucune discontinuité.
	p = plain(); p.osc[0].wave = 0.25f; p.voct = -2.f;
	const double tri = maxJump(run(p, 0.5, Mod(), OSC1), 4800, 24000);
	const Buf sweep = run(p, 2., [](double t, Params& q) { q.osc[0].shape = (float) (0.8 * std::sin(2. * kPi * t)); }, OSC1);
	INFO("rupture max : triangle %.4f, triangle balaye %.4f\n", tri, maxJump(sweep, 4800, sweep.size()));
	CHECK(maxJump(sweep, 4800, sweep.size()) < 0.2, "balayage du triangle : clic");
}

// Note dont la période tombe juste sur la grille d'analyse : tout le reste est du repliement.
static void testAlias() {
	const size_t n = 65536, k0 = 1429; // C6 = 1046.6 Hz
	const double f0 = (double) k0 * SR / (double) n;
	INFO("repliement a %.1f Hz (dB sous la raie la plus forte, 0-18 kHz)\n", f0);
	struct Case { const char* name; float wave, shape; int mode; bool hq; double limit; };
	static const Case c[] = {
		{"sinus", 0.f, 0.f, 0, true, -70}, {"sinus deforme", 0.f, 0.9f, 0, true, -70},
		{"triangle", 0.25f, 0.f, 0, true, -70}, {"scie", 0.5f, 0.f, 0, true, -70}, {"scie doublee", 0.5f, 0.3f, 0, true, -70},
		{"transistor", 0.75f, 0.4f, 0, true, -70}, {"pulse", 1.f, 0.4f, 0, true, -70}, {"mi-chemin", 0.625f, -0.3f, 0, true, -70},
		{"scie, Eco", 0.5f, 0.f, 0, false, -50}, {"pulse, Eco", 1.f, 0.4f, 0, false, -50},
		{"FM 50 %, sinus", 0.f, 0.f, 2, true, -50}, {"FM 50 %, triangle", 0.25f, 0.f, 2, true, -50}, {"FM 50 %, scie", 0.5f, 0.f, 2, true, -50},
		{"FM croisee 30 %, sinus", 0.f, 0.f, 3, true, -50},
		{"DRIVE +50 %", 0.5f, 0.f, 4, true, -50}, {"DRIVE -100 %", 0.5f, 0.f, 5, true, -50}};
	for (const Case& k : c) {
		Params p = plain(); p.hq = k.hq;
		p.osc[0].wave = k.wave; p.osc[0].shape = k.shape;
		p.osc[0].tune = p.osc[1].tune = (float) std::log2(f0 / 261.6256);
		p.osc[1].wave = k.wave; p.osc[1].shape = k.shape;
		int which = OSC1;
		if (k.mode == 2) { p.osc[0].fm = 0.5f; p.osc[1].wave = 0.25f; }
		if (k.mode == 3) p.osc[0].fm = p.osc[1].fm = 0.3f;
		if (k.mode >= 4) { p.drive = k.mode == 4 ? 0.5f : -1.f; which = OUT; }
		double at = 0.;
		const double a = alias(run(p, 1.6, Mod(), which), n, k0, 18000., &at);
		INFO("  %-24s %7.1f dB (a %.0f Hz)\n", k.name, a, at);
		CHECK(a < k.limit, "repliement %s : %.1f dB", k.name, a);
	}
}

static void testInteract() {
	// À zéro, les deux oscillateurs sont strictement indépendants.
	Params p; p.drift = 0.f;
	Params q = p; q.osc[1].tune = 0.37f; q.osc[1].wave = 0.9f; q.osc[1].shape = 0.4f;
	CHECK(run(p, 0.5, Mod(), OSC1) == run(q, 0.5, Mod(), OSC1), "OSC 1 depend d'OSC 2 sans interaction");
	// Chaque FM n'agit que sur son oscillateur.
	for (int i = 0; i < 2; ++i) {
		Params f = p; f.osc[i].fm = 0.5f;
		CHECK(run(f, 0.5, Mod(), OSC1 + i) != run(p, 0.5, Mod(), OSC1 + i), "FM %d sans effet", i + 1);
		CHECK(run(f, 0.5, Mod(), OSC2 - i) == run(p, 0.5, Mod(), OSC2 - i), "FM %d agit sur l'autre oscillateur", i + 1);
	}
	// FM croisée : jamais muette, jamais bloquée. Partie non harmonique pour deux oscillateurs à l'octave exacte.
	for (int w = 0; w <= 2; ++w)
		for (int i = 1; i <= 4; ++i) {
			Params f = plain(); f.voct = -2.f; f.osc[0].wave = f.osc[1].wave = 0.25f * (float) w; f.osc[1].tune = 1.f;
			f.osc[0].fm = f.osc[1].fm = 0.25f * (float) i;
			const Buf b = run(f, 2., Mod(), OSC1);
			INFO("FM croisee, WAVE %d %%, %3d %% : %.2f dB, crete %.2f\n", w * 25, i * 25, db(rms(b, 9600)), peak(b));
			CHECK(db(rms(b, 9600)) > -12. && peak(b) < 2.3, "FM croisee %d %%", i * 25);
		}
}

static void testFilter() {
	static const char* const names[NUM_TYPES] = {"LP24", "LP12", "LP6", "BP", "HP6", "HP12", "NOTCH", "PEAK"};
	INFO("filtre a 1 kHz (dB) :     250 Hz   1 kHz   4 kHz  | RES 70 %% : 1 kHz\n");
	for (int t = 0; t < NUM_TYPES; ++t) {
		double g[4];
		for (int k = 0; k < 4; ++k) {
			const double f = k == 0 ? 250. : (k == 2 ? 4000. : 1000.);
			Params p = plain(); p.type = t; p.osc[0].wave = 0.f; p.osc[0].level = 0.2f; p.osc[0].tune = (float) std::log2(f / 261.6256);
			p.cutoff = (float) std::log2(1000.); p.res = k == 3 ? 0.7f : 0.f;
			Params ref = p; ref.cutoff = 20.f; ref.type = LP24; ref.res = 0.f;
			const Buf b = run(p, 0.5), b0 = run(ref, 0.5);
			g[k] = db(rms(b, 12000) / rms(b0, 12000));
		}
		INFO("  %-6s              %8.1f%8.1f%8.1f  |  %8.1f\n", names[t], g[0], g[1], g[2], g[3]);
		if (t <= LP6) CHECK(g[0] > -3. && g[2] < (t == LP24 ? -35. : (t == LP12 ? -20. : -10.)), "%s", names[t]);
		if (t == HP6 || t == HP12) CHECK(g[2] > -3. && g[0] < (t == HP12 ? -20. : -10.), "%s", names[t]);
		if (t == NOTCH) CHECK(g[1] < -30., "NOTCH %.1f", g[1]);
		else CHECK(g[3] > g[1] + 3., "%s : resonance sans effet", names[t]);
	}
	// Transparence : CUTOFF au maximum, OUT = oscillateur.
	for (int t = 0; t <= LP6; ++t) {
		Params p = plain(); p.type = t; p.osc[0].wave = 0.25f;
		const double d = db(rms(run(p, 0.6), 9600) / (cal::MIX_GAIN * rms(run(p, 0.6, Mod(), OSC1), 9600)));
		INFO("filtre ouvert, %s : %+.2f dB\n", names[t], d);
		CHECK(std::fabs(d) < 0.3, "filtre ouvert %s : %+.2f dB", names[t], d);
	}
	// Auto-oscillation du ladder, accordée.
	for (int oct = -2; oct <= 2; ++oct) {
		Params p = plain(); p.osc[0].level = 0.f; p.res = 1.f; p.key = 1.f; p.voct = (float) oct;
		p.cutoff = (float) std::log2(261.6256);
		const Buf b = run(p, 4., [](double s, Params& q) { q.noise = s < 0.01 ? 1.f : 0.f; });
		double amp = 0.;
		const double c = cents(findPeak(b, note(oct) * 0.8, note(oct) * 1.25, &amp), note(oct));
		INFO("auto-oscillation C%d : %+.2f cents, %.1f V\n", oct + 4, c, 5. * amp);
		CHECK(std::fabs(c) < 10. && 5. * amp > 0.5 && 5. * amp < 10., "auto-oscillation C%d : %+.1f cents, %.2f V", oct + 4, c, 5. * amp);
	}
	// DRIVE : niveau compensé.
	Params p; p.drift = 0.f; p.voct = -1.f;
	const double ref = db(rms(run(p, 4.), 9600));
	double worst = 0.;
	for (int i = -5; i <= 5; ++i) {
		p.drive = 0.2f * (float) i;
		const double d = db(rms(run(p, 4.), 9600)) - ref;
		INFO("drive %+4d %% : %+.2f dB\n", i * 20, d);
		worst = std::max(worst, std::fabs(d));
	}
	CHECK(worst < 3., "DRIVE : ecart %.2f dB", worst);
}

static void testEnv() {
	const Buf d = run(Params(), 4.);
	INFO("defaut : %.2f V crete, %.2f V RMS\n", 5. * peak(d), 5. * rms(d, 9600));
	CHECK(5. * peak(d) > 3. && 5. * peak(d) < 8., "niveau par defaut %.2f V", 5. * peak(d));
	// Temps des segments, aux deux extrêmes de CURVE.
	for (int c = 0; c <= 1; ++c) {
		Params p = plain(); p.drone = false; p.fAtk = 0.1f; p.fDec = 0.4f; p.fSus = 0.f; p.curve = (float) c;
		const Buf e = run(p, 1., [](double, Params& q) { q.gate = true; }, ENV);
		size_t top = 0, end = 0;
		for (size_t i = 0; i < e.size(); ++i) { if (e[i] >= 1.f && !top) top = i; if (top && e[i] < 0.005f && !end) end = i; }
		INFO("CURVE %d : montee %.3f s, descente %.3f s, a mi-descente %.3f\n", c, top / SR, (end - top) / SR, e[top + 9600]);
		CHECK(std::fabs(top / SR - 0.1) < 0.005 && end > top, "montee %.3f s", top / SR);
		CHECK(std::fabs((end - top) / SR - 0.4) < 0.12, "descente %.3f s", (end - top) / SR);
	}
	// RELEASE infini, puis relâché.
	Params p = plain(); p.drone = false; p.relInf = true;
	const Buf inf = run(p, 62., [](double t, Params& q) { q.gate = t < 0.5; });
	const double a = db(rms(inf, 48000, 96000)), b = db(rms(inf, inf.size() - 48000));
	INFO("RELEASE infini : %.3f dB apres 60 s\n", b - a);
	CHECK(std::fabs(b - a) < 0.1, "RELEASE infini : %.2f dB", b - a);
	p.relInf = false; p.aRel = 0.2f;
	const Buf rel = run(p, 1.5, [](double t, Params& q) { q.gate = t < 0.5; });
	CHECK(peak(rel, 48000) == 0., "RELEASE : reste %.6f", peak(rel, 48000));
	// Clics : triangle grave, attaques courtes, redéclenchement, changement de TYPE, changement de SUB.
	Params k = plain(); k.osc[0].wave = 0.25f; k.voct = -2.f;
	const double base = maxJump(run(k, 1.), 9600, 48000);
	struct Click { const char* name; Mod m; bool drone, zero; };
	const Click cl[] = {
		{"redeclenchement", [](double t, Params& q) { q.gate = std::fmod(t, 0.25) < 0.2; }, false, false},
		{"redeclenchement de zero", [](double t, Params& q) { q.gate = std::fmod(t, 0.25) < 0.2; }, false, true},
		{"TYPE", [](double t, Params& q) { q.type = (int) (t * 8.) % NUM_TYPES; q.cutoff = 9.f; }, true, false}};
	for (const Click& c : cl) {
		Params q = k; q.drone = c.drone; q.envFromZero = c.zero; q.aAtk = 0.001f; q.aRel = 0.02f;
		const double j = maxJump(run(q, 1., c.m), 2400, 48000);
		INFO("rupture max, %s : %.4f (triangle tenu : %.4f)\n", c.name, j, base);
		CHECK(j < 0.03, "clic, %s : %.4f", c.name, j);
	}
	// SUB est un carré : changer de type ne doit pas faire de rupture plus forte que ses propres fronts.
	Params u = plain(); u.osc[0].level = 0.f; u.voct = -2.f; u.osc[0].sub = Sub::OCT1;
	const double held = maxJump(run(u, 1.), 9600, 48000);
	const double moved = maxJump(run(u, 1., [](double t, Params& q) { q.osc[0].sub = (int) (t * 23.) % 5; }), 2400, 48000);
	INFO("rupture max, SUB tenu %.3f, SUB change %.3f\n", held, moved);
	CHECK(moved < 1.25 * held, "clic, SUB : %.3f contre %.3f", moved, held);
	// Niveau du bruit selon COLOR.
	for (int c = -2; c <= 2; ++c) {
		Params n = plain(); n.noise = 1.f; n.osc[0].level = 0.f; n.color = 0.5f * (float) c;
		INFO("bruit, COLOR %+4d %% : %.2f V RMS\n", c * 50, 5. * rms(run(n, 4.), 9600));
		const double v = 5. * rms(run(n, 4.), 9600);
		CHECK(v > 1.8 && v < 3.5, "bruit, COLOR %d : %.2f V", c * 50, v);
	}
}

static void testRobust() {
	Rng r(12345u);
	const float nan = std::numeric_limits<float>::quiet_NaN();
	double top = 0.;
	for (int pass = 0; pass < 40; ++pass) {
		Engine e;
		e.setSampleRate(pass % 4 == 0 ? 44100.f : (pass % 4 == 1 ? 96000.f : 48000.f));
		Params p;
		bool ok = true;
		for (int i = 0; i < 24000; ++i) {
			if (i % 2400 == 0) {
				for (int k = 0; k < 2; ++k) {
					OscParams& o = p.osc[k];
					o.tune = 4.f * r.next(); o.wave = r.next(); o.shape = r.next(); o.fm = r.next() + 0.5f;
					o.sub = (int) (2.5f + 2.5f * r.next()); o.level = 1.f;
				}
				p.voct = 5.f * r.next(); p.noise = r.next(); p.color = r.next(); p.cutoff = 10.f + 6.f * r.next(); p.res = 1.f;
				p.type = (int) (4.f + 4.f * r.next()); p.drive = r.next(); p.key = 2.f; p.fEnv = r.next();
				p.envWave = r.next(); p.envShape = r.next(); p.drone = r.next() > 0.f;
				p.hq = r.next() > -0.5f; p.volume = 1.f; p.aAtk = p.fAtk = 0.0005f; p.aRel = 0.0005f;
				p.oscOuts = r.next() > 0.f;
			}
			p.gate = (i / 600) % 2 == 0;
			p.osc[0].waveCv = r.next(); p.osc[1].shape = r.next();
			if (pass == 39 && i % 1000 == 0) {
				p.osc[0].waveCv = nan; p.osc[1].shape = nan; p.voct = nan; p.cutoff = nan; p.osc[0].fm = nan; p.color = nan;
				p.osc[1].tune = nan; p.fEnv = nan;
			}
			const Output o = e.process(p);
			ok = ok && std::isfinite(o.out) && std::isfinite(o.osc1) && std::isfinite(o.osc2) && std::isfinite(o.env);
			top = std::max(top, (double) std::max(std::fabs(o.out), std::max(std::fabs(o.osc1), std::fabs(o.osc2))));
		}
		CHECK(ok, "valeur non finie, passe %d", pass);
	}
	INFO("reglages au hasard : crete %.1f V\n", 5. * top);
	CHECK(top < 2.3, "crete %.2f", top);
}

static void testCpu() { // à lancer seul : les mesures de temps n'aiment pas la compagnie
	struct Cpu { const char* name; int kind; };
	static const Cpu c[] = {{"defaut", 0}, {"tout ouvert, LP24", 1}, {"tout ouvert, LP12", 2}, {"au repos, sorties OSC libres", 3}};
	for (int hq = 1; hq >= 0; --hq)
		for (const Cpu& k : c) {
			Params p; p.hq = hq != 0;
			if (k.kind == 1 || k.kind == 2) {
				for (int i = 0; i < 2; ++i) { p.osc[i].wave = 0.12f; p.osc[i].shape = 0.3f; p.osc[i].fm = 0.3f; p.osc[i].sub = 1; }
				p.noise = 0.4f; p.color = -0.5f; p.drive = 0.5f; p.cutoff = 10.f; p.type = k.kind == 1 ? LP24 : LP12;
			}
			if (k.kind == 3) { p.drone = false; p.oscOuts = false; }
			static Engine e;
			e.reset();
			double best = 1e9;
			float acc = 0.f;
			for (int rep = 0; rep < 5; ++rep) {
				const auto t0 = std::chrono::steady_clock::now();
				for (int i = 0; i < 96000; ++i) acc += e.process(p).out;
				best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 2.);
			}
			INFO("CPU %s, %-30s %.2f %% d'un coeur%s\n", hq ? "HQ " : "Eco", k.name, 100. * best, acc == 1e9f ? "!" : "");
			CHECK(best < 0.02, "CPU %s : %.2f %%", k.name, 100. * best);
		}
}

// ---------------------------------------------------------------------------
// Rendus à écouter
// ---------------------------------------------------------------------------
static void writeWav(const std::string& path, const Buf& l, const Buf& r) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) { std::printf("ecriture impossible : %s\n", path.c_str()); std::exit(1); }
	const uint32_t n = (uint32_t) l.size() * 4, rate = 48000;
	auto u32 = [f](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto u16 = [f](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	std::fwrite("RIFF", 1, 4, f); u32(36 + n); std::fwrite("WAVEfmt ", 1, 8, f);
	u32(16); u16(1); u16(2); u32(rate); u32(rate * 4); u16(4); u16(16);
	std::fwrite("data", 1, 4, f); u32(n);
	for (size_t i = 0; i < l.size(); ++i) {
		u16((uint16_t) (int16_t) (clampf(l[i] * 0.45f, -1.f, 1.f) * 32767.f));
		u16((uint16_t) (int16_t) (clampf(r[i] * 0.45f, -1.f, 1.f) * 32767.f));
	}
	std::fclose(f);
}
static float lin(double t, double a, double b) { return clampf((float) ((t - a) / (b - a)), 0.f, 1.f); }
static float slow(double t, double period) { return (float) std::sin(2. * kPi * t / period); }

struct Sound { const char* name; double len; bool stereo; std::function<void(Params&)> init; Mod mod; };
static std::vector<Sound> sounds() {
	std::vector<Sound> s;
	auto solo = [](Params& p) { p.voct = -2.f; p.osc[1].level = 0.f; };
	s.push_back({"01_wave_balayage_avec_sinus", 16., false, solo, [](double t, Params& p) {
		p.osc[0].wave = t < 8. ? lin(t, 0.5, 7.5) : 1.f - lin(t, 8.5, 15.5); }});
	s.push_back({"02_shape_sur_chaque_onde", 30., false, solo, [](double t, Params& p) {
		p.osc[0].wave = 0.25f * (float) (int) (t / 6.);
		p.osc[0].shape = slow(std::fmod(t, 6.), 6.); }});
	s.push_back({"03_fm_2_vers_1", 16., false, [](Params& p) { p.voct = -2.f; p.osc[0].wave = p.osc[1].wave = 0.25f; p.osc[1].level = 0.f; },
		[](double t, Params& p) { p.osc[0].fm = t < 8. ? 0.8f * lin(t, 0.5, 7.) : 0.5f; p.osc[1].tune = 1.f + lin(t, 8., 15.); }});
	auto cross = [](float wave) { return [wave](Params& p) { p.voct = -2.f; p.osc[0].wave = p.osc[1].wave = wave; p.osc[1].tune = 7.f / 12; }; };
	auto crossMove = [](double t, Params& p) { p.osc[0].fm = 0.6f * lin(t, 0.5, 6.); p.osc[1].fm = t < 15. ? 0.5f * lin(t, 7., 14.) : 0.5f - 0.5f * lin(t, 15., 19.); };
	s.push_back({"04_fm_croisee_sinus", 20., false, cross(0.f), crossMove});
	s.push_back({"05_fm_croisee_triangle", 20., false, cross(0.25f), crossMove});
	s.push_back({"06_bruit_color", 16., false, [](Params& p) { p.osc[0].level = p.osc[1].level = 0.f; p.noise = 0.8f; },
		[](double t, Params& p) { p.color = -1.f + 2.f * lin(t, 1., 15.); }});
	s.push_back({"08_filtre_ladder", 16., false, [](Params& p) { p.voct = -2.f; p.osc[0].sub = Sub::OCT1; },
		[](double t, Params& p) { p.res = t < 8. ? 0.3f : 0.9f; p.cutoff = 9.5f + 3.f * slow(t - 2., 8.); }});
	s.push_back({"09_drive_negatif_puis_positif", 16., false, [](Params& p) { p.voct = -2.f; p.cutoff = 9.5f; p.res = 0.4f; },
		[](double t, Params& p) { p.drive = t < 8. ? -lin(t, 1., 7.) : lin(t, 9., 15.); }});
	s.push_back({"10_basse_acide", 12., false, [](Params& p) {
		p.drone = false; p.osc[0].wave = 0.75f; p.osc[1].level = 0.f; p.res = 0.8f; p.fEnv = 0.4f; p.fDec = 0.25f;
		p.drive = 0.3f; p.aRel = 0.05f; p.aSus = 0.7f; },
		[](double t, Params& p) {
			static const int n[8] = {0, 0, 12, 3, 0, 10, -2, 5};
			static const bool tie[8] = {false, true, false, false, true, false, false, false};
			const double st = t / 0.14; const int i = (int) st % 8;
			p.voct = -2.f + (float) n[i] / 12.f; p.gate = tie[i] || st - std::floor(st) < 0.6;
			p.cutoff = 7.f + 2.5f * lin(t, 1., 11.); }});
	s.push_back({"11_accord_mineur", 16., false, [](Params& p) {
		p.voct = -1.f; p.osc[0].tune = 7.f / 12; p.osc[0].sub = Sub::FIFTH; p.osc[0].subLevel = 0.9f; p.osc[1].tune = 3.f / 12;
		p.cutoff = 10.f; p.type = LP12; p.res = 0.2f; },
		[](double t, Params& p) { p.osc[0].waveCv = 0.2f * slow(t, 5.); p.osc[1].shape = 0.5f * slow(t, 7.); }});
	// Drones : les modulations lentes viennent de LFO externes, sur les CV.
	s.push_back({"20_drone_morphing", 60., false, [](Params& p) {
		p.voct = -2.f; p.osc[0].sub = Sub::OCT1; p.osc[1].tune = 1.002f; p.osc[1].sub = Sub::FIFTH;
		p.drive = -0.3f; p.res = 0.35f; },
		[](double t, Params& p) {
			p.cutoff = 9.8f + 1.6f * slow(t, 27.); p.osc[0].waveCv = 0.4f * slow(t, 20.); p.osc[1].waveCv = 0.4f * slow(t, 32.);
			p.osc[0].shape = 0.4f * slow(t, 13.); p.osc[1].shape = 0.6f * slow(t, 17.); }});
	s.push_back({"21_drone_fm_croisee", 60., false, [](Params& p) {
		p.voct = -2.f; p.osc[0].wave = 0.f; p.osc[1].wave = 0.1f; p.osc[1].tune = 7.02f / 12;
		p.osc[0].sub = Sub::OCT1; p.osc[0].subLevel = 0.5f; p.type = LP12; p.res = 0.2f; },
		[](double t, Params& p) {
			p.osc[0].fm = 0.28f + 0.22f * slow(t, 31.); p.osc[1].fm = 0.18f + 0.18f * slow(t - 5., 43.);
			p.cutoff = 10.f + 1.f * slow(t, 19.); }});
	return s;
}
static int render(const std::string& dir, int n, char** names) {
	for (const Sound& s : sounds()) {
		bool want = n == 0;
		for (int i = 0; i < n; ++i) want = want || std::strstr(s.name, names[i]);
		if (!want) continue;
		Params p;
		s.init(p);
		Engine e;
		const size_t len = (size_t) (s.len * SR);
		Buf l(len), r(len);
		for (size_t i = 0; i < len; ++i) {
			const double t = (double) i / SR;
			if (s.mod) s.mod(t, p);
			const Output o = e.process(p);
			const float fade = lin(t, 0., s.len > 50. ? 3. : 0.01) * (1.f - lin(t, s.len - (s.len > 50. ? 4. : 0.05), s.len));
			l[i] = fade * (s.stereo ? 0.8f * o.out + 0.22f * o.osc1 : o.out);
			r[i] = fade * (s.stereo ? 0.8f * o.out + 0.22f * o.osc2 : o.out);
		}
		writeWav(dir + "/" + s.name + ".wav", l, r);
		std::printf("%-32s %4.0f s  crete %.1f V  RMS %.1f V\n", s.name, s.len, 5. * peak(l), 5. * rms(l));
	}
	return 0;
}

int main(int argc, char** argv) {
	if (argc >= 3 && !std::strcmp(argv[1], "render")) return render(argv[2], argc - 3, argv + 3);
	struct Group { const char* name; void (*run)(); };
	static const Group groups[] = {{"pitch", testPitch}, {"wave", testWave}, {"alias", testAlias}, {"interact", testInteract},
		{"filter", testFilter}, {"env", testEnv}, {"robust", testRobust}, {"cpu", testCpu}};
	bool any = false;
	for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "-v")) verbose = true; else any = true; }
	for (const Group& g : groups) {
		bool want = !any;
		for (int i = 1; i < argc; ++i) want = want || !std::strcmp(argv[i], g.name);
		if (want) g.run();
	}
	if (failures) std::printf("%d ECHEC(S)\n", failures);
	else std::printf("OK\n");
	return failures ? 1 : 0;
}
