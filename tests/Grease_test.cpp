// Banc de test hors Rack du DSP Grease (docs/Specs/Grease_Specs.md, « Calibrage »).
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Grease_test.cpp -o grease_test
//   ./grease_test            tests automatiques (critères d'acceptation)
//   ./grease_test -v         + tableaux de mesures (balayage DRIVE, CHARACTER, BODY)
//   ./grease_test render <in.wav|acid> <out.wav> [drive=0.35 tone=0.5 body=0.5 xover=0.525
//                        character=0.3 color=.. mix=1 level=0.7071 ref=5 dry=0]
//       (color= règle CHARACTER, BODY et XOVER ensemble, comme le bouton COLOR du module)
//       traite un WAV (PCM 16/24/32 bits ou float 32, mono ou stéréo) ; « acid » synthétise
//       une ligne de basse acide de 8 s comme source ; dry=1 écrit la source non traitée.
#include "GreaseDsp.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace grease;

static const double kPi = 3.14159265358979323846;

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

static double db(double x) {
	return 20.0 * std::log10(x > 1e-30 ? x : 1e-30);
}

// ---------------------------------------------------------------------------
// FFT et analyse harmonique
// ---------------------------------------------------------------------------
typedef std::complex<double> cd;
static void fft(std::vector<cd>& a) {
	const size_t n = a.size();
	for (size_t i = 1, j = 0; i < n; i++) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		double ang = -2.0 * kPi / (double)len;
		cd wl(std::cos(ang), std::sin(ang));
		for (size_t i = 0; i < n; i += len) {
			cd w(1.0);
			for (size_t k = 0; k < len / 2; k++) {
				cd u = a[i + k], v = a[i + k + len / 2] * w;
				a[i + k] = u + v;
				a[i + k + len / 2] = u - v;
				w *= wl;
			}
		}
	}
}

static const int NFFT = 65536;

struct Spectrum {
	std::vector<double> mag; // amplitude par bin (fenêtre compensée)
	double fs;
	double binHz() const { return fs / NFFT; }
};

static Spectrum spectrum(const std::vector<float>& x, double fs) {
	// Blackman-Harris 4 termes (lobes secondaires -92 dB)
	std::vector<cd> a(NFFT);
	double wsum = 0.0;
	for (int n = 0; n < NFFT; n++) {
		double t = 2.0 * kPi * n / NFFT;
		double w = 0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t);
		a[n] = cd(x[n] * w, 0.0);
		wsum += w;
	}
	fft(a);
	Spectrum s;
	s.fs = fs;
	s.mag.resize(NFFT / 2);
	for (int k = 0; k < NFFT / 2; k++)
		s.mag[k] = 2.0 * std::abs(a[k]) / wsum;
	return s;
}

// Amplitude d'une composante : racine de la somme des puissances sur ±4 bins.
// (Pour Blackman-Harris, l'énergie d'une raie est répartie sur ~4 bins : facteur de correction.)
static double peakAmp(const Spectrum& s, double hz) {
	int c = (int)std::lround(hz / s.binHz());
	double p = 0.0;
	for (int k = c - 4; k <= c + 4; k++)
		if (k > 0 && k < NFFT / 2) p += s.mag[k] * s.mag[k];
	// énergie de la fenêtre BH normalisée : sum(w²)/(sum(w))² * N = 2.0044
	return std::sqrt(p / 2.0044);
}

struct Measure {
	double fund = 0, thd = 0, h2 = -200, h3 = -200, alias = -200, aliasHz = 0, gainDb = 0;
};

// Fréquence arrondie au bin le plus proche (raie centrée, pas de fuite).
static double binFreq(double hz, double fs) {
	double b = fs / NFFT;
	return std::round(hz / b) * b;
}

static Measure analyze(const std::vector<float>& y, double fs, double f0, double inAmp) {
	Spectrum s = spectrum(y, fs);
	Measure m;
	m.fund = peakAmp(s, f0);
	double hp = 0.0;
	std::vector<char> mask(NFFT / 2, 0);
	for (int k = 0; k < 8; k++) mask[k] = 1; // DC
	for (int h = 1; h * f0 < fs / 2; h++) {
		double a = peakAmp(s, h * f0);
		if (h >= 2) hp += a * a;
		if (h == 2) m.h2 = db(a / m.fund);
		if (h == 3) m.h3 = db(a / m.fund);
		int c = (int)std::lround(h * f0 / s.binHz());
		for (int k = c - 8; k <= c + 8; k++)
			if (k >= 0 && k < NFFT / 2) mask[k] = 1;
	}
	m.thd = std::sqrt(hp) / m.fund;
	// plus grande composante non harmonique entre 20 Hz et 16 kHz (au-delà : bande de transition
	// du demi-bande, où le repliement retombe forcément, vers 0,4..0,5 fs)
	double mx = 0.0;
	for (int k = (int)(20.0 / s.binHz()); k < NFFT / 2 && k * s.binHz() < 16000.0; k++)
		if (!mask[k] && s.mag[k] > mx) {
			mx = s.mag[k];
			m.aliasHz = k * s.binHz();
		}
	m.alias = db(mx / m.fund);
	m.gainDb = db(m.fund / inAmp);
	return m;
}

// ---------------------------------------------------------------------------
// Rendu
// ---------------------------------------------------------------------------
static Params defaults() {
	return Params();
}

static void runEngine(Engine& e, const std::vector<float>& in, std::vector<float>& out) {
	out.resize(in.size());
	for (size_t n = 0; n < in.size(); n++) {
		float r;
		e.process(in[n], 0.f, false, out[n], r);
	}
}

static int g_os = 4; // suréchantillonnage des moteurs créés par makeEngine

static Engine* makeEngine(const Params& p, float fs) {
	Engine* e = new Engine();
	e->setSampleRate(fs);
	e->setOversampling(g_os);
	e->setParams(p);
	e->snapSmoothing();
	return e;
}

// Sinus (volts) : 0,3 s de préchauffage puis NFFT échantillons analysés.
static Measure sineTest(const Params& p, double hz, double volts, double fs = 48000.0, std::vector<float>* outp = nullptr) {
	double f0 = binFreq(hz, fs);
	int pre = (int)(0.3 * fs);
	std::vector<float> in(pre + NFFT), out;
	for (size_t n = 0; n < in.size(); n++)
		in[n] = (float)(volts * std::sin(2.0 * kPi * f0 * n / fs));
	Engine* e = makeEngine(p, (float)fs);
	runEngine(*e, in, out);
	delete e;
	std::vector<float> y(out.begin() + pre, out.end());
	if (outp) *outp = y;
	return analyze(y, fs, f0, volts);
}

static double rms(const std::vector<float>& x, size_t from = 0) {
	double s = 0.0;
	for (size_t n = from; n < x.size(); n++) s += (double)x[n] * x[n];
	return std::sqrt(s / (double)(x.size() - from));
}

// Ligne de basse acide synthétique : dent de scie -> passe-bas résonant 2 pôles, enveloppe,
// accents (niveau et ouverture du filtre plus élevés). Volts, crête ≈ 5 V.
static std::vector<float> acidLine(double fs, double seconds) {
	static const int notes[16] = {36, 36, 48, 36, 39, 36, 43, 46, 36, 36, 48, 51, 36, 41, 43, 36};
	static const int accent[16] = {1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0};
	const double bpm = 130.0, step = 60.0 / bpm / 4.0;
	std::vector<float> out((size_t)(seconds * fs));
	double ph = 0.0, env = 0.0, ic1 = 0.0, ic2 = 0.0;
	int lastStep = -1;
	bool acc = false;
	double freq = 65.0;
	for (size_t n = 0; n < out.size(); n++) {
		double t = n / fs;
		int st = (int)(t / step);
		if (st != lastStep) {
			lastStep = st;
			int i = st % 16;
			freq = 440.0 * std::pow(2.0, (notes[i] - 69) / 12.0);
			acc = accent[i] != 0;
			env = 1.0;
		}
		env *= std::exp(-1.0 / ((acc ? 0.12 : 0.25) * fs));
		ph += freq / fs;
		if (ph >= 1.0) ph -= 1.0;
		double saw = 2.0 * ph - 1.0;
		double fc = 250.0 + (acc ? 3500.0 : 1800.0) * env;
		double g = std::tan(kPi * std::min(fc / fs, 0.45)), k = 0.25; // résonance forte
		double a1 = 1.0 / (1.0 + g * (g + k)), a2 = g * a1, a3 = g * a2;
		double v3 = saw - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2 * v1 - ic1;
		ic2 = 2 * v2 - ic2;
		double gate = (t - st * step) < 0.75 * step ? 1.0 : 0.0;
		double vca = (acc ? 1.0 : 0.6) * (0.3 + 0.7 * env) * gate;
		out[n] = (float)(2.2 * v2 * vca);
	}
	return out;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
template <int K>
static void testHalfBandK() {
	HalfBandCoefs<K> hb;
	double s = 0.0;
	for (int i = 0; i < K; i++) s += 2.0 * hb.c[i];
	CHECK(std::fabs(s - 0.5) < 1e-6, "half-band K=%d odd taps sum %.7f", K, s);
	// Aller-retour suréchantillonnage sans écrêtage = retard pur de 2K-1 échantillons.
	Upsampler2<K> up;
	Decimator2<K> dn;
	std::vector<float> y;
	for (int n = 0; n < 200; n++) {
		float a, b;
		up.process(hb, n == 10 ? 1.f : 0.f, a, b);
		y.push_back(dn.process(hb, a, b));
	}
	int arg = 0;
	for (int n = 0; n < 200; n++)
		if (std::fabs(y[n]) > std::fabs(y[arg])) arg = n;
	CHECK(arg == 10 + 2 * K - 1, "K=%d: round trip peak at %d, expected %d", K, arg, 10 + 2 * K - 1);
	double sum = 0.0;
	for (float v : y) sum += v;
	CHECK(std::fabs(sum - 1.0) < 1e-3, "K=%d: DC gain %.5f", K, sum);
}
static void testHalfBand() {
	testHalfBandK<HB1_K>();
	testHalfBandK<HB2_K>();
}

// DRIVE 0 : réponse plate (crossover + allpass sur le dry) et MIX sans filtrage en peigne.
// COLOR 0,5 = réglages par défaut ; extrémités = tight / fat.
static void testColor() {
	Params d, p;
	applyColor(p, COLOR_DEFAULT);
	CHECK(std::fabs(p.character - d.character) < 0.005f && std::fabs(p.body - d.body) < 1e-6f && std::fabs(xoverHz(p.xover) - 100.f) < 0.5f,
	      "COLOR 0.5: character %.3f body %.3f xover %.1f Hz (expected defaults)", p.character, p.body, xoverHz(p.xover));
	applyColor(p, 0.f);
	CHECK(p.character == 0.f && p.body == 0.f && std::fabs(xoverHz(p.xover) - 250.f) < 0.5f, "COLOR 0: wrong end values");
	applyColor(p, 1.f);
	CHECK(std::fabs(p.character - 1.f) < 1e-6f && p.body == 1.f && std::fabs(xoverHz(p.xover) - 40.f) < 0.5f, "COLOR 1: wrong end values");
}

static void testFlatness() {
	const double fs = 48000.0;
	const float mixes[3] = {1.f, 0.5f, 0.f};
	for (float mix : mixes) {
		Params p = defaults();
		p.drive = 0.f;
		p.mix = mix;
		p.xover = xoverKnob(100.f);
		double worst = 0.0, worstHz = 0.0;
		const double freqs[] = {20, 40, 70, 100, 150, 250, 500, 1000, 2000, 4000, 7000, 10000};
		for (double hz : freqs) {
			Measure m = sineTest(p, hz, 1.0, fs);
			if (std::fabs(m.gainDb) > std::fabs(worst)) {
				worst = m.gainDb;
				worstHz = hz;
			}
		}
		if (verbose) std::printf("  x%d flatness DRIVE 0, MIX %.1f: worst %+.2f dB @ %.0f Hz\n", g_os, mix, worst, worstHz);
		CHECK(std::fabs(worst) < 0.5, "DRIVE 0 MIX %.1f: response %+.2f dB at %.0f Hz (> 0.5 dB)", mix, worst, worstHz);
	}
}

static void testLatency() {
	Params p = defaults();
	p.drive = 0.f;
	p.xover = 0.f;
	Engine* e = makeEngine(p, 48000.f);
	const int lat = e->latencySamples();
	std::vector<float> in(256, 0.f), out;
	in[20] = 1.f;
	runEngine(*e, in, out);
	delete e;
	int arg = 0;
	for (int n = 0; n < 256; n++)
		if (std::fabs(out[n]) > std::fabs(out[arg])) arg = n;
	CHECK(arg == 20 + lat, "x%d: impulse peak at %d, expected %d", g_os, arg, 20 + lat);
}

static void testDistortion() {
	Params p = defaults();

	p.drive = 0.f;
	Measure m0 = sineTest(p, 1000, 5.0);
	CHECK(m0.thd < 0.005, "DRIVE 0: THD %.2f %% (> 0.5 %%)", 100 * m0.thd);

	p = defaults();
	Measure mi = sineTest(p, 1000, 5.0);
	CHECK(mi.thd > 0.07 && mi.thd < 0.12, "Init: THD %.2f %% (expected 7..12 %%)", 100 * mi.thd);
	CHECK(mi.h2 > -40.0, "Init: H2 %.1f dB (expected audible, > -40 dB)", mi.h2);

	p.drive = 1.f;
	Measure mx = sineTest(p, 1000, 5.0);
	CHECK(mx.thd > 0.25 && mx.thd < 0.45, "DRIVE 100 %%: THD %.2f %% (expected 25..45 %%, dirty)", 100 * mx.thd);
	p.drive = 0.75f;
	Measure m75 = sineTest(p, 1000, 5.0);
	CHECK(m75.thd > 0.18, "DRIVE 75 %%: THD %.2f %% (expected > 18 %%)", 100 * m75.thd);

	// Dynamique : la saturation suit le niveau.
	p = defaults();
	Measure mh = sineTest(p, 1000, 2.5);
	CHECK(mi.thd > 1.2 * mh.thd, "dynamics: THD 5 V %.2f %% vs 2.5 V %.2f %% (expected x1.2)", 100 * mi.thd, 100 * mh.thd);

	// Grave préservé par le crossover.
	p = defaults();
	p.drive = 1.f;
	p.body = 0.f;
	p.xover = xoverKnob(100.f);
	Measure mb = sineTest(p, 55, 5.0);
	CHECK(mb.thd < 0.01, "bass 55 Hz, XOVER 100 Hz, DRIVE 100 %%: THD %.2f %% (> 1 %%)", 100 * mb.thd);

	if (verbose)
		std::printf("  1 kHz 5 V: DRIVE 0 THD %.3f %% | Init THD %.2f %% H2 %.1f H3 %.1f dB | 2.5 V THD %.2f %% | "
		            "DRIVE 100 THD %.2f %% | 55 Hz THD %.3f %%\n",
		            100 * m0.thd, 100 * mi.thd, mi.h2, mi.h3, 100 * mh.thd, 100 * mx.thd, 100 * mb.thd);
}

static void testAliasing() {
	const double fss[2] = {48000.0, 44100.0};
	for (double fs : fss) {
		Params p = defaults();
		p.drive = 1.f;
		p.tone = 0.5f;
		Measure m = sineTest(p, 5000, 5.0, fs);
		if (verbose) std::printf("  x%d aliasing 5 kHz, DRIVE 100 %%, %.1f kHz: %.1f dB @ %.0f Hz\n", g_os, fs / 1000, m.alias, m.aliasHz);
		const double lim = g_os == 4 ? -54.0 : -38.0; // x2 = mode éco, critère relâché
		CHECK(m.alias < lim, "x%d: aliasing 5 kHz DRIVE 100 %% at %.0f Hz: %.1f dB (> %.0f dB)", g_os, fs, m.alias, lim);
	}
}

static void testLevel() {
	const double fs = 48000.0;
	// Sinus 1 kHz 5 V et ligne acide : niveau RMS sur toute la course de DRIVE.
	std::vector<float> acid = acidLine(fs, 4.0);
	double refSine = 0.0, refAcid = 0.0, devSine = 0.0, devAcid = 0.0, devAcid80 = 0.0;
	if (verbose) std::printf("  level vs DRIVE (dB re DRIVE 0):  drive  sine1k  acid\n");
	for (int i = 0; i <= 10; i++) {
		Params p = defaults();
		p.drive = i / 10.f;
		std::vector<float> y;
		sineTest(p, 1000, 5.0, fs, &y);
		double rs = db(rms(y));
		Engine* e = makeEngine(p, (float)fs);
		std::vector<float> ya;
		runEngine(*e, acid, ya);
		delete e;
		double ra = db(rms(ya, (size_t)(0.1 * fs)));
		if (i == 0) {
			refSine = rs;
			refAcid = ra;
		}
		if (std::fabs(rs - refSine) > std::fabs(devSine)) devSine = rs - refSine;
		if (std::fabs(ra - refAcid) > std::fabs(devAcid)) devAcid = ra - refAcid;
		if (i <= 8 && std::fabs(ra - refAcid) > std::fabs(devAcid80)) devAcid80 = ra - refAcid;
		if (verbose) std::printf("                                   %4.1f  %+6.2f  %+6.2f\n", p.drive, rs - refSine, ra - refAcid);
	}
	// sinus 1 kHz : inclut la bosse de médium (700 Hz, jusqu à +2,5 dB), voulue
	CHECK(std::fabs(devSine) <= 2.0, "level vs DRIVE, sine: %+.2f dB (> 2 dB)", devSine);
	// Ligne acide : la compression naturelle de l overdrive remonte les fins de notes à fort DRIVE.
	CHECK(std::fabs(devAcid80) <= 1.5, "level vs DRIVE 0..80 %%, acid line: %+.2f dB (> 1.5 dB)", devAcid80);
	CHECK(std::fabs(devAcid) <= 3.0, "level vs DRIVE 0..100 %%, acid line: %+.2f dB (> 3 dB)", devAcid);
}

// Bascule bypass : pas de discontinuité. On compare la plus grande différence entre
// échantillons consécutifs pendant les bascules à celle du régime établi.
static void testBypass() {
	const double fs = 48000.0;
	Params p = defaults();
	Engine* e = makeEngine(p, (float)fs);
	const int N = (int)fs;
	double steady = 0.0, during = 0.0;
	float prev = 0.f;
	for (int n = 0; n < N; n++) {
		if (n == N / 4) e->setActive(false);
		if (n == N / 2) e->setActive(true);
		float x = (float)(5.0 * std::sin(2.0 * kPi * 1000.0 * n / fs)), l, r;
		e->process(x, 0.f, false, l, r);
		double d = std::fabs(l - prev);
		prev = l;
		bool trans = (n >= N / 4 && n < N / 4 + 600) || (n >= N / 2 && n < N / 2 + 600);
		if (n > 2000 && !trans && d > steady) steady = d;
		if (trans && d > during) during = d;
	}
	delete e;
	CHECK(during <= 1.1 * steady, "bypass: max step %.4f V during fades vs %.4f V steady", during, steady);
}

static void testStereoAndSafety() {
	Params p = defaults();
	Engine* e = makeEngine(p, 48000.f);
	bool same = true, rSilent = true, finite = true;
	for (int n = 0; n < 48000; n++) {
		float x = (float)(4.0 * std::sin(2.0 * kPi * 220.0 * n / 48000.0)), l, r;
		e->process(x, 0.f, false, l, r);
		if (l != r) same = false;
	}
	for (int n = 0; n < 48000; n++) {
		float x = (float)(4.0 * std::sin(2.0 * kPi * 220.0 * n / 48000.0)), l, r;
		e->process(x, 0.f, true, l, r);
		if (n > 2000 && std::fabs(r) > 1e-4f) rSilent = false;
	}
	// silence prolongé, puis entrée extrême
	float l = 0, r = 0;
	for (int n = 0; n < 48000 * 3; n++) e->process(0.f, 0.f, true, l, r);
	CHECK(std::fabs(l) < 1e-6f && std::fabs(r) < 1e-6f, "silence: output %g %g", l, r);
	for (int n = 0; n < 48000; n++) {
		float x = (n & 64) ? 12.f : -12.f;
		e->process(x, -x, true, l, r);
		if (!std::isfinite(l) || !std::isfinite(r) || std::fabs(l) > 30.f) finite = false;
	}
	delete e;
	CHECK(same, "mono: outR != outL");
	CHECK(rSilent, "stereo: right channel not independent");
	CHECK(finite, "extreme input: non finite or runaway output");
}

static void testSampleRates() {
	Params p = defaults();
	Measure a = sineTest(p, 1000, 5.0, 48000.0);
	Measure b = sineTest(p, 1000, 5.0, 96000.0);
	Measure c = sineTest(p, 1000, 5.0, 44100.0);
	CHECK(std::fabs(a.thd - b.thd) < 0.01 && std::fabs(a.thd - c.thd) < 0.01,
	      "THD depends on sample rate: 44.1k %.2f %% / 48k %.2f %% / 96k %.2f %%", 100 * c.thd, 100 * a.thd, 100 * b.thd);
}

static void benchCpu() {
	Params p = defaults();
	Engine* e = makeEngine(p, 48000.f);
	const int N = 48000 * 4;
	std::vector<float> in(N);
	for (int n = 0; n < N; n++) in[n] = (float)(4.0 * std::sin(n * 0.0287) + 0.5 * std::sin(n * 0.31));
	float l, r, acc = 0.f;
	for (int stereo = 0; stereo < 2; stereo++) {
		auto t0 = std::chrono::high_resolution_clock::now();
		for (int n = 0; n < N; n++) {
			if ((n & 15) == 0) e->setParams(p);
			e->process(in[n], in[N - 1 - n], stereo != 0, l, r);
			acc += l + r;
		}
		auto t1 = std::chrono::high_resolution_clock::now();
		double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / N;
		std::printf("  CPU x%d %s: %.1f ns/sample = %.2f %% of one core at 48 kHz\n", g_os, stereo ? "stereo" : "mono  ", ns, ns * 48000.0 * 1e-7);
	}
	delete e;
	if (acc == 12345.f) std::printf(" ");
}

static void sweeps() {
	std::printf("\nDRIVE sweep, sine 1 kHz 5 V (Init otherwise)\n  drive   G(dB)   THD%%     H2      H3    gain(dB)  | 150 Hz gain  | THD 2.5 V\n");
	for (int i = 0; i <= 10; i++) {
		Params p = defaults();
		p.drive = i / 10.f;
		Measure m = sineTest(p, 1000, 5.0);
		Measure l = sineTest(p, 150, 5.0);
		Measure h = sineTest(p, 1000, 2.5);
		std::printf("  %4.1f   %6.1f  %6.2f  %6.1f  %6.1f   %+6.2f    |   %+6.2f     | %6.2f\n", p.drive,
		            db(driveGain(p.drive) + 1e-9), 100 * m.thd, m.h2, m.h3, m.gainDb, l.gainDb, 100 * h.thd);
	}
	std::printf("\nCHARACTER sweep, sine 1 kHz 5 V, DRIVE Init\n  char    THD%%     H2      H3\n");
	for (int i = 0; i <= 4; i++) {
		Params p = defaults();
		p.character = i / 4.f;
		Measure m = sineTest(p, 1000, 5.0);
		std::printf("  %4.2f  %6.2f  %6.1f  %6.1f\n", p.character, 100 * m.thd, m.h2, m.h3);
	}
	std::printf("\nCOLOR sweep, DRIVE Init, sine 5 V\n  color  char  body  xover(Hz) | 1 kHz THD%%  H2     H3  | 110 Hz THD%%\n");
	for (int i = 0; i <= 4; i++) {
		Params p = defaults();
		applyColor(p, i / 4.f);
		Measure m = sineTest(p, 1000, 5.0);
		Measure b = sineTest(p, 110, 5.0);
		std::printf("  %4.2f   %4.2f  %4.2f   %5.0f    |   %6.2f  %6.1f %6.1f |  %6.2f\n", i / 4.f, p.character, p.body,
		            xoverHz(p.xover), 100 * m.thd, m.h2, m.h3, 100 * b.thd);
	}
	std::printf("\nBODY / XOVER, sine 110 Hz 5 V, DRIVE 70 %%\n  body  xover(Hz)  THD%%   gain(dB)\n");
	const float bodies[3] = {0.f, 0.5f, 1.f};
	const float xovers[3] = {0.f, 0.525f, 1.f};
	for (float b : bodies)
		for (float x : xovers) {
			Params p = defaults();
			p.drive = 0.7f;
			p.body = b;
			p.xover = x;
			Measure m = sineTest(p, 110, 5.0);
			std::printf("  %3.1f   %6.0f   %6.2f  %+6.2f\n", b, xoverHz(x), 100 * m.thd, m.gainDb);
		}
}

// ---------------------------------------------------------------------------
// WAV
// ---------------------------------------------------------------------------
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
	if (argc < 4) {
		std::printf("usage: %s render <in.wav|acid> <out.wav> [key=value...]\n", argv[0]);
		return 2;
	}
	Params p = defaults();
	float levelKnob = 0.70710678f;
	bool dry = false;
	for (int i = 4; i < argc; i++) {
		std::string a = argv[i];
		size_t eq = a.find('=');
		if (eq == std::string::npos) continue;
		std::string k = a.substr(0, eq);
		float v = (float)std::atof(a.c_str() + eq + 1);
		if (k == "drive") p.drive = v;
		else if (k == "tone") p.tone = v;
		else if (k == "body") p.body = v;
		else if (k == "xover") p.xover = v;
		else if (k == "character") p.character = v;
		else if (k == "color") applyColor(p, v);
		else if (k == "mix") p.mix = v;
		else if (k == "level") levelKnob = v;
		else if (k == "ref") p.inputRef = v;
		else if (k == "dry") dry = v != 0.f;
		else std::printf("unknown parameter %s\n", k.c_str());
	}
	p.level = levelGain(levelKnob);
	std::vector<float> L, R;
	int fs = 48000, chans = 1;
	if (std::string(argv[2]) == "acid") {
		L = acidLine(fs, 8.0);
		R = L;
	} else {
		if (!readWav(argv[2], L, R, fs, chans)) {
			std::printf("cannot read %s\n", argv[2]);
			return 1;
		}
		// WAV pleine échelle (±1) -> ±5 V
		for (size_t i = 0; i < L.size(); i++) {
			L[i] *= 5.f;
			R[i] *= 5.f;
		}
	}
	if (!dry) {
		Engine* e = makeEngine(p, (float)fs);
		bool stereo = chans > 1;
		for (size_t i = 0; i < L.size(); i++) {
			if ((i & 15) == 0) e->setParams(p);
			float l, r;
			e->process(L[i], R[i], stereo, l, r);
			L[i] = l;
			R[i] = r;
		}
		delete e;
	}
	for (size_t i = 0; i < L.size(); i++) {
		L[i] *= 0.2f;
		R[i] *= 0.2f;
	}
	if (!writeWav(argv[3], L, R, fs)) {
		std::printf("cannot write %s\n", argv[3]);
		return 1;
	}
	std::printf("wrote %s (%d Hz, %.1f s)\n", argv[3], fs, L.size() / (double)fs);
	return 0;
}

// Repliement : tableau informatif (x2 / x4, plusieurs fréquences et DRIVE).
static void aliasTable() {
	std::printf("\nAliasing (largest non-harmonic component, dB re fundamental), 5 V sine, 48 kHz\n  os  freq   drive 0.35  drive 0.7  drive 1.0\n");
	const int oss[2] = {2, 4};
	const double fr[3] = {1000, 3000, 5000};
	for (int os : oss)
		for (double hz : fr) {
			g_os = os;
			std::printf("  x%d  %4.0f ", os, hz);
			const float drives[3] = {0.35f, 0.7f, 1.f};
			for (float d : drives) {
				Params p = defaults();
				p.drive = d;
				Measure m = sineTest(p, hz, 5.0);
				std::printf("  %6.1f @%5.0f", m.alias, m.aliasHz);
			}
			std::printf("\n");
		}
	g_os = 4;
}

int main(int argc, char** argv) {
	if (argc >= 2 && !std::strcmp(argv[1], "render")) return render(argc, argv);
	verbose = argc >= 2 && !std::strcmp(argv[1], "-v");
	testHalfBand();
	testColor();
	const int oss[2] = {2, 4};
	for (int os : oss) {
		g_os = os;
		testLatency();
		testFlatness();
		testAliasing();
	}
	g_os = 4;
	testDistortion();
	testLevel();
	testBypass();
	testStereoAndSafety();
	testSampleRates();
	for (int os : oss) {
		g_os = os;
		benchCpu();
	}
	g_os = 4;
	if (verbose) {
		sweeps();
		aliasTable();
	}
	std::printf(failures ? "\n%d FAILURE(S)\n" : "\nAll Grease tests passed\n", failures);
	return failures ? 1 : 0;
}
