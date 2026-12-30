// Banc de test hors Rack du DSP FM-LAB (docs/Specs/FMLab_Specs.md, « Critères d'acceptation »).
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/FMLab_test.cpp -o fmlab_test
//   ./fmlab_test [-v]            tests automatiques (-v : tableaux de mesures)
//   ./fmlab_test render <dossier>   un drone par algorithme + des drones animés par des LFO (WAV 48 kHz)
#include "FMLabEngine.hpp"
#include <algorithm>
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

using namespace fmlab;
static const double kPi = 3.14159265358979323846;
static const float SR = 48000.f;
static int failures = 0;
static bool verbose = false;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("FAIL l.%d: ", __LINE__); \
	std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
#define INFO(...) do { if (verbose) std::printf(__VA_ARGS__); } while (0)

typedef std::vector<float> Buf;
typedef std::function<void(double, Params&)> Mod; // temps en secondes -> réglages

static double db(double x) { return 20. * std::log10(x > 1e-12 ? x : 1e-12); }
static double rms(const Buf& b, size_t from = 0) {
	double s = 0.;
	for (size_t i = from; i < b.size(); ++i) s += (double) b[i] * b[i];
	return std::sqrt(s / (double) (b.size() - from));
}
static double peak(const Buf& b) {
	double m = 0.;
	for (float v : b) m = std::max(m, (double) std::fabs(v));
	return m;
}
static double maxJump(const Buf& b, size_t from, size_t to) {
	double m = 0.;
	for (size_t i = from + 2; i < to; ++i)
		m = std::max(m, (double) std::fabs(b[i] - 2.f * b[i - 1] + b[i - 2]));
	return m;
}
static Buf run(Params p, double s, const Mod& mod = Mod(), int which = 0) {
	static Engine e;
	e.reset();
	Buf b((size_t) (s * SR));
	for (size_t i = 0; i < b.size(); ++i) {
		if (mod) mod((double) i / SR, p);
		const Output o = e.process(p);
		b[i] = which == 0 ? o.out : (which == 1 ? o.x : o.y);
	}
	return b;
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
	for (size_t len = 2; len <= n; len <<= 1)
		for (size_t i = 0; i < n; i += len)
			for (size_t k = 0; k < len / 2; ++k) {
				const cd w = std::polar(1., -2. * kPi * (double) k / (double) len);
				const cd u = a[i + k], v = a[i + k + len / 2] * w;
				a[i + k] = u + v; a[i + k + len / 2] = u - v;
			}
	std::vector<double> m(n / 2);
	for (size_t i = 0; i < n / 2; ++i) m[i] = 2. * std::abs(a[i]) / (double) n;
	return m;
}

static void testPitch() {
	for (int oct = -3; oct <= 4; ++oct) {
		Params p; p.aLevel = 0.f; p.pitch = (float) oct; p.harm = 0.f;
		const Buf b = run(p, 2.);
		double first = -1, last = -1; int n = 0;
		for (size_t i = 24000; i < b.size(); ++i)
			if (b[i - 1] < 0.f && b[i] >= 0.f) {
				const double t = (double) (i - 1) + b[i - 1] / (b[i - 1] - b[i]);
				if (first < 0) first = t; else ++n;
				last = t;
			}
		const double f = n * SR / (last - first), want = 261.6256 * std::pow(2., oct);
		const double cents = 1200. * std::log2(f / want);
		INFO("justesse C%d : %.3f Hz, %+.4f cent\n", oct + 4, f, cents);
		CHECK(std::fabs(cents) < 1., "C%d : %+.2f cents", oct + 4, cents);
	}
}

static void testLevels() {
	double lo = 1e9, hi = -1e9;
	INFO("\nniveaux (dB RMS, 0 = 5 V)    X       Y    OUT mix=50%%  crete\n");
	for (int a = 0; a < 8; ++a) {
		Params p; p.algo = a; p.pitch = -1.f; p.detune = 0.2f; p.bLevel = 0.35f;
		const double x = db(rms(run(p, 4., Mod(), 1), 9600)), y = db(rms(run(p, 4., Mod(), 2), 9600));
		p.mix = 0.5f;
		const Buf o = run(p, 4.);
		INFO("  algo %d                  %6.2f  %6.2f  %6.2f    %5.2f\n", a + 1, x, y, db(rms(o, 9600)), peak(o));
		lo = std::min(lo, x); hi = std::max(hi, x);
		CHECK(peak(o) < 2.0, "algo %d : crete %.2f", a + 1, peak(o));
	}
	CHECK(hi - lo < 3., "ecart de niveau entre algorithmes : %.2f dB", hi - lo);
	Params d;
	const double v = 5. * peak(run(d, 2.));
	INFO("defaut : %.2f V crete\n", v);
	CHECK(v > 3. && v < 6., "niveau par defaut %.2f V", v);
}

static void testDrive() {
	Params p; p.algo = 0; p.pitch = -1.f; p.bLevel = 0.3f; p.detune = 0.1f;
	const double ref = db(rms(run(p, 4.), 9600));
	double worst = 0.;
	for (int i = 1; i <= 10; ++i) {
		p.drive = 0.1f * (float) i;
		const double d = db(rms(run(p, 4.), 9600)) - ref;
		INFO("drive %3d %% : %+.2f dB\n", i * 10, d);
		worst = std::max(worst, std::fabs(d));
	}
	CHECK(worst < 3., "DRIVE : ecart %.2f dB", worst);
	// DRIVE 0 + filtre ouvert : OUT = X
	p.drive = 0.f;
	const Buf o = run(p, 2.), x = run(p, 2., Mod(), 1);
	double e = 0.;
	for (size_t i = 48000; i < o.size(); ++i) e = std::max(e, (double) std::fabs(o[i] - x[i]));
	INFO("transparence : ecart max %.1f dB\n", db(e));
	CHECK(db(e) < -80., "DRIVE 0 / filtre ouvert non transparent : %.4f", e);
}

static void testFilter() {
	// Réponse du LP24 et du LP12 mesurée avec un sinus à 2 octaves au-dessus de la coupure
	for (int t = 0; t < 3; ++t) {
		Params p; p.aLevel = 0.f; p.keytrack = 0.f; p.type = t; p.pitch = 2.f; // 1046.5 Hz
		p.cutoff = std::log2(1046.5f) + (t == HP12 ? 2.f : -2.f);
		const double g = db(rms(run(p, 1.), 24000) * std::sqrt(2.));
		INFO("filtre type %d a 2 octaves : %.1f dB\n", t, g);
		const double want = t == LP24 ? -48. : -24.;
		CHECK(std::fabs(g - want) < 2., "pente du filtre %d : %.1f dB", t, g);
	}
	for (int t = 0; t < 3; ++t)
		for (int c = 5; c <= 14; ++c) {
			Params p; p.type = t; p.res = 1.f; p.cutoff = (float) c; p.pitch = -2.f; p.harm = -0.25f; p.drive = 1.f;
			const double k = peak(run(p, 1.));
			CHECK(k <= 2.21 && k == k, "resonance type %d : crete %.2f", t, k);
		}
}

static void testAlias() {
	for (int k = 0; k < 12; ++k) {
		const int hq = k % 2 == 0, hard = k / 2 % 3; const bool c4 = k >= 6; // 0 : spec ; 1 : LEVEL 100 % ; 2 : + HARM, FEEDBACK, DRIVE
		Params p; p.pitch = c4 ? 0.f : 2.f; p.aLevel = hard ? 1.f : 0.5f; p.hq = hq;
		if (hard == 2) { p.harm = 0.5f; p.feedback = 0.4f; p.drive = 0.6f; }
		const size_t n = 65536;
		const std::vector<double> m = spectrum(run(p, 2.), n);
		const double f0 = c4 ? 261.62558 : 1046.5023, bin = SR / (double) n;
		double al = 0., sig = 0.;
		for (size_t i = 20; i < (size_t) (20000. / bin); ++i) {
			const double r = (double) i * bin / f0;
			if (std::fabs(r - std::round(r)) * f0 < 12. * bin) sig = std::max(sig, m[i]);
			else al = std::max(al, m[i]);
		}
		INFO("repliement %s, cas %d, %s : %.1f dB\n", c4 ? "C4" : "C6", hard, hq ? "HQ" : "Eco", db(al / sig));
		if (hq) CHECK(db(al / sig) < (hard < 2 ? -60. : -40.), "repliement %.1f dB", db(al / sig));
	}
}

static void testDrone() {
	// RELEASE infini : niveau tenu 60 s après la fin du gate, puis extinction quand on baisse RELEASE
	Params p; p.drone = false; p.relInf = true; p.pitch = -1.f;
	const Buf b = run(p, 66., [](double t, Params& q) {
		q.gate = t > 0.1 && t < 0.6;
		if (t > 62.) { q.relInf = false; q.ampRel = 1.f; }
	});
	const Buf a(b.begin() + 48000, b.begin() + 96000), z(b.begin() + 60 * 48000, b.begin() + 61 * 48000);
	const Buf end(b.begin() + 64 * 48000, b.end());
	INFO("release infini : %.3f dB apres 60 s, fin %.1f dB\n", db(rms(z) / rms(a)), db(peak(end)));
	CHECK(std::fabs(db(rms(z) / rms(a))) < 0.1, "release infini : niveau derive");
	CHECK(peak(end) < 1e-3, "le drone ne s'eteint pas");
	CHECK(peak(Buf(b.begin(), b.begin() + 4700)) == 0., "son avant le premier gate");

	// Nouvelle note tenue, changement d'algorithme : pas de clic (dérivée seconde comparée au son stable)
	Params q; q.drone = false; q.relInf = true; q.pitch = -2.f; q.aLevel = 0.4f; q.bLevel = 0.4f; q.aEnd = q.bEnd = 0.5f; q.aDec = q.bDec = 0.3f; q.aAtk = q.bAtk = 0.1f; q.ratioB2 = 4;
	const Buf c = run(q, 4., [](double t, Params& r) {
		r.gate = (t > 0.1 && t < 0.5) || (t > 1.5 && t < 2.);
		r.pitch = t > 1.5 ? -2.f + 5.f / 12.f : -2.f;
		r.algo = t > 3. ? 3 : 0;
	});
	const double ref = maxJump(c, 5000, 15000); // son établi juste après la première attaque
	const double retrig = maxJump(c, 71000, 74000), alg = maxJump(c, 143500, 146000);
	INFO("clic : stable %.5f, nouvelle note %.5f, ALGO %.5f\n", ref, retrig, alg);
	CHECK(retrig < 3. * ref, "clic a la nouvelle note");
	CHECK(alg < 4. * ref, "clic au changement d'algorithme");

	// Battement de DETUNE : même vitesse à C2 et C5
	Params s; s.aLevel = 0.3f; s.detune = 0.25f;
	for (int o = -2; o <= 1; o += 3) {
		s.pitch = (float) o;
		const Buf w = run(s, 6.);
		Buf env;
		for (size_t i = 48000; i + 480 < w.size(); i += 480) env.push_back((float) peak(Buf(w.begin() + (long) i, w.begin() + (long) i + 480)));
		double bestF = 0., best = 0.;
		for (double f = 0.5; f < 6.; f += 0.05) {
			cd acc(0., 0.);
			double mean = 0.;
			for (float v : env) mean += v / (double) env.size();
			for (size_t i = 0; i < env.size(); ++i) acc += (env[i] - mean) * std::polar(1., -2. * kPi * f * 0.01 * (double) i);
			if (std::abs(acc) > best) { best = std::abs(acc); bestF = f; }
		}
		INFO("battement C%d : %.2f Hz\n", o + 4, bestF);
	}
}

// FEEDBACK 60 % doit changer nettement le spectre de X dans chaque algorithme, même avec LEVEL B à 0
static void testFeedback() {
	for (int a = 0; a < 8; ++a) {
		double c[2];
		for (int k = 0; k < 2; ++k) {
			Params p; p.algo = a; p.pitch = -1.f; p.feedback = 0.6f * (float) k;
			const std::vector<double> m = spectrum(run(p, 1.), 32768);
			double n = 0., d = 0.;
			for (size_t i = 20; i < m.size(); ++i) { n += m[i] * m[i] * (double) i; d += m[i] * m[i]; }
			c[k] = n / d * SR / 32768.;
		}
		INFO("FEEDBACK algo %d : centroide %.0f -> %.0f Hz\n", a + 1, c[0], c[1]);
		CHECK(c[1] > 1.15 * c[0], "FEEDBACK inaudible dans l'algorithme %d", a + 1);
	}
}

static void testRobust() {
	Engine e;
	Params p;
	uint32_t r = 12345;
	auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float) (r >> 8) / 16777216.f; };
	double m = 0.;
	bool bad = false;
	for (int i = 0; i < 6000000; ++i) {
		if (i % 50 == 0) {
			p.pitch = rnd() * 20.f - 10.f; p.algo = (int) (rnd() * 10.f) - 1; p.ratioC = (int) (rnd() * 19); p.ratioA = (int) (rnd() * 36);
			p.ratioB1 = (int) (rnd() * 19); p.ratioB2 = (int) (rnd() * 19); p.harm = rnd() * 4.f - 2.f; p.detune = rnd() * 2.f; p.feedback = rnd() * 2.f;
			p.mix = rnd() * 2.f - 0.5f; p.aLevel = rnd() * 2.f; p.bLevel = rnd() * 2.f; p.drive = rnd() * 1.5f; p.cutoff = rnd() * 30.f - 5.f; p.res = rnd() * 2.f;
			p.type = (int) (rnd() * 3); p.fEnv = rnd() * 2.f - 1.f; p.bright = rnd() * 3.f; p.drone = rnd() < 0.1f; p.gate = rnd() < 0.7f; p.relInf = rnd() < 0.5f;
			p.hq = i / 1000000 % 2 == 0;
			if (rnd() < 0.01f) p.pitch = p.cutoff = p.harm = p.bright = NAN;
		}
		const Output o = e.process(p);
		if (!(std::fabs(o.out) < 2.21f && std::fabs(o.x) < 4.f && std::fabs(o.y) < 4.f)) bad = true;
		m = std::max(m, (double) std::fabs(o.out));
	}
	INFO("reglages aleatoires : crete %.2f\n", m);
	CHECK(!bad, "valeur hors bornes ou NaN");
}

// Decimator of the PC version, and main output alone: same signal as the plain versions.
static void testFast() {
	nto::Decimator d;
	nto::PairDecimator q;
	double worst = 0.;
	unsigned r = 1;
	for (int i = 0; i < 2000; ++i) {
		float x[2];
		for (int k = 0; k < 2; ++k) { r = r * 1664525u + 1013904223u; x[k] = (float) (r >> 8) / 8388608.f - 1.f; d.push(x[k]); }
		worst = std::max(worst, (double) std::fabs(d.read(nto::Decimator::coefs()) - q.process(x[0], x[1], nto::PairDecimator::coefs())));
	}
	CHECK(worst < 1e-6, "PairDecimator : ecart %g", worst);

	fmlab::Engine a, b;
	fmlab::Params p;
	p.drone = false; p.mix = 0.5f; p.drive = 0.4f; p.harm = 0.3f; p.bLevel = 0.4f;
	worst = 0.;
	for (int i = 0; i < 96000; ++i) {
		p.hq = i < 48000;
		p.gate = i % 24000 < 16000;
		p.cutoff = 8.f + 4.f * (float) (i % 30000) / 30000.f;
		worst = std::max(worst, (double) std::fabs(a.process(p).out - b.processOut(p)));
	}
	CHECK(worst < 1e-6, "processOut : ecart %g", worst);
}

static void testCpu() {
	for (int hq = 1; hq >= 0; --hq) {
		double worst = 0.;
		for (int a = 0; a < 8; ++a) {
			Params p; p.algo = a; p.harm = 0.5f; p.drive = 0.5f; p.cutoff = 10.f; p.mix = 0.5f; p.hq = hq; p.feedback = 0.3f;
			Engine e;
			volatile float sink = 0.f;
			const auto t0 = std::chrono::steady_clock::now();
			for (int i = 0; i < 480000; ++i) sink = e.process(p).out;
			(void) sink;
			worst = std::max(worst, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 10.);
		}
		INFO("CPU %s, pire algorithme : %.2f %% d'un coeur\n", hq ? "HQ" : "Eco", 100. * worst);
		if (hq) CHECK(worst < 0.02, "CPU %.2f %%", 100. * worst);
	}
}

// ---------------------------------------------------------------------------
// Rendus
// ---------------------------------------------------------------------------
static void writeWav(const std::string& path, const Buf& b) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) { std::printf("impossible d'ecrire %s\n", path.c_str()); std::exit(1); }
	auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	const uint32_t n = (uint32_t) b.size() * 2;
	std::fwrite("RIFF", 1, 4, f); w32(36 + n); std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(1);
	w32(48000); w32(96000); w16(2); w16(16); std::fwrite("data", 1, 4, f); w32(n);
	for (size_t i = 0; i < b.size(); ++i) {
		const float fadeOut = std::min(1.f, (float) (b.size() - i) / 24000.f);
		w16((uint16_t) (int16_t) std::lrint(clampf(b[i] * fadeOut * 0.5f, -1.f, 1.f) * 32767.f));
	}
	std::fclose(f);
	std::printf("%-28s %5.1f s  %6.1f dB RMS\n", path.substr(path.find_last_of("/\\") + 1).c_str(), b.size() / SR, db(rms(b)));
}
static float lfo(double t, double period, double ph = 0.) { return (float) std::sin(2. * kPi * (t / period + ph)); }

static int render(const std::string& dir) {
	// Un drone par algorithme, réglages identiques : BRIGHT s'ouvre puis se ferme, MIX va de X à Y et revient.
	for (int a = 0; a < 8; ++a) {
		Params p; p.algo = a; p.pitch = -2.f; p.ratioA = 7; p.ratioB2 = 4; p.detune = 0.12f;
		p.aLevel = 0.5f; p.bLevel = 0.45f; p.feedback = 0.2f; p.ampAtk = 1.f;
		writeWav(dir + "/algo" + std::to_string(a + 1) + ".wav", run(p, 20., [](double t, Params& q) {
			q.bright = 0.75f - 0.75f * lfo(t, 20., 0.25);
			q.mix = 0.5f + 0.5f * lfo(t, 20., 0.);
		}));
	}
	{ // Sombre et lent
		Params p; p.algo = 0; p.pitch = -3.f; p.ratioC = 3; p.ratioA = 3; p.ratioB1 = 4; p.ratioB2 = 3; p.detune = 0.1f; p.drive = 0.35f; p.res = 0.25f; p.keytrack = 0.f;
		writeWav(dir + "/drone1_sombre.wav", run(p, 40., [](double t, Params& q) {
			q.aLevel = 0.4f + 0.2f * lfo(t, 17.); q.bLevel = 0.35f + 0.2f * lfo(t, 23., 0.3); q.mix = 0.3f + 0.25f * lfo(t, 29.); q.cutoff = 9.3f + 1.2f * lfo(t, 37., 0.75); }));
	}
	{ // Choral : porteuses additives, faible modulation
		Params p; p.algo = 6; p.pitch = -1.f; p.ratioC = 3; p.ratioA = 7; p.ratioB1 = 2; p.ratioB2 = 5; p.detune = 0.2f; p.mix = 0.5f;
		writeWav(dir + "/drone2_choral.wav", run(p, 40., [](double t, Params& q) {
			q.aLevel = 0.3f + 0.15f * lfo(t, 13.); q.bLevel = 0.3f + 0.15f * lfo(t, 19., 0.5); q.harm = -0.15f - 0.15f * lfo(t, 31.); }));
	}
	{ // Métallique
		Params p; p.algo = 5; p.pitch = -2.f; p.ratioA = 13; p.ratioB2 = 8; p.ratioB1 = 4; p.detune = 0.62f; p.feedback = 0.3f; p.cutoff = 12.f;
		writeWav(dir + "/drone3_metal.wav", run(p, 40., [](double t, Params& q) {
			q.aLevel = 0.35f + 0.2f * lfo(t, 11.); q.bLevel = 0.3f + 0.2f * lfo(t, 16., 0.6); q.mix = 0.5f + 0.4f * lfo(t, 27.); }));
	}
	{ // Grondement : pile de 4, feedback et drive
		Params p; p.algo = 3; p.pitch = -3.f; p.ratioA = 1; p.ratioB1 = 3; p.ratioB2 = 4; p.detune = 0.08f; p.drive = 0.7f; p.res = 0.4f; p.keytrack = 0.f;
		writeWav(dir + "/drone4_grondement.wav", run(p, 40., [](double t, Params& q) {
			q.aLevel = 0.45f + 0.2f * lfo(t, 21.); q.bLevel = 0.35f + 0.15f * lfo(t, 14., 0.4); q.feedback = 0.45f + 0.35f * lfo(t, 33., 0.75); q.cutoff = 8.8f + 1.5f * lfo(t, 26., 0.75); }));
	}
	{ // Notes liées : RELEASE infini, modulations relancées à chaque note
		Params p; p.algo = 1; p.drone = false; p.relInf = true; p.ampAtk = 2.f; p.aAtk = 2.5f; p.aDec = 5.f; p.aEnd = 0.3f; p.aLevel = 0.5f;
		p.bAtk = 0.8f; p.bDec = 3.f; p.bEnd = 0.2f; p.bLevel = 0.4f; p.mix = 0.45f; p.detune = 0.15f; p.ratioB1 = 2; p.cutoff = 10.5f; p.fEnv = 0.25f; p.fAtk = 2.f; p.fDec = 5.f;
		writeWav(dir + "/drone5_notes_liees.wav", run(p, 40., [](double t, Params& q) {
			static const float notes[5] = {-24.f, -19.f, -21.f, -17.f, -24.f};
			const int n = std::min(4, (int) (t / 8.)); q.pitch = notes[n] / 12.f; q.gate = t - n * 8. < 1.; }));
	}
	return 0;
}

int main(int argc, char** argv) {
	if (argc == 3 && !std::strcmp(argv[1], "render")) return render(argv[2]);
	verbose = argc > 1 && !std::strcmp(argv[1], "-v");
	testPitch(); testLevels(); testDrive(); testFilter(); testAlias(); testDrone(); testFeedback(); testRobust(); testFast(); testCpu();
	std::printf(failures ? "\n%d ECHEC(S)\n" : "\nOK\n", failures);
	return failures ? 1 : 0;
}
