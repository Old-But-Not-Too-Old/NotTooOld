// Banc de test hors Rack du DSP Duet (docs/Specs/Duet_Specs.md, « Calibrage »).
//   g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Duet_test.cpp -o duet_test
//   ./duet_test                         tests automatiques (critères d'acceptation)
//   ./duet_test -v                      + tableaux (niveaux par algorithme, repliement)
//   ./duet_test render <algo 1..20> <param 0..1> <out.wav> [hz=110 seconds=4 sweep=1]
//       OSC 1 seul ; sweep=1 balaie PARAM de 0 à 1 pendant le rendu (param ignoré).
#include "DuetEngine.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace duet;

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
// FFT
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

static std::vector<double> spectrum(const std::vector<float>& x, size_t from) {
	std::vector<cd> a(NFFT);
	double wsum = 0.0;
	for (int n = 0; n < NFFT; n++) {
		double t = 2.0 * kPi * n / NFFT;
		double w = 0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t);
		a[n] = cd(x[from + n] * w, 0.0);
		wsum += w;
	}
	fft(a);
	std::vector<double> m(NFFT / 2);
	for (int k = 0; k < NFFT / 2; k++)
		m[k] = 2.0 * std::abs(a[k]) / wsum;
	return m;
}

// Plus grande composante non harmonique (20 Hz – 16 kHz) relative au fondamental, en dB.
static double aliasDb(const std::vector<float>& y, double fs, double f0, double* atHz = nullptr) {
	std::vector<double> s = spectrum(y, y.size() - NFFT);
	const double bin = fs / NFFT;
	std::vector<char> mask(NFFT / 2, 0);
	for (int h = 1; h * f0 < fs / 2; h++) {
		int c = (int)std::lround(h * f0 / bin);
		for (int k = c - 10; k <= c + 10; k++)
			if (k >= 0 && k < NFFT / 2) mask[k] = 1;
	}
	int c0 = (int)std::lround(f0 / bin);
	double fund = 0.0;
	for (int k = c0 - 4; k <= c0 + 4; k++) fund = std::max(fund, s[k]);
	double mx = 0.0;
	for (int k = (int)(20.0 / bin); k < NFFT / 2 && k * bin < 16000.0; k++)
		if (!mask[k] && s[k] > mx) {
			mx = s[k];
			if (atHz) *atHz = k * bin;
		}
	return db(mx / fund);
}

static double rms(const std::vector<float>& x, size_t from) {
	double s = 0.0;
	for (size_t i = from; i < x.size(); i++) s += (double)x[i] * x[i];
	return std::sqrt(s / (double)(x.size() - from));
}

// ---------------------------------------------------------------------------
// Rendu
// ---------------------------------------------------------------------------
static float voltsFor(double hz) {
	return (float)std::log2(hz / C4_HZ);
}

// Rend n échantillons de la sortie `which` (0 = OUT1, 1 = OUT2, 2 = SUB, 3 = MIX).
static std::vector<float> render(Engine& e, const Params& p, const Inputs& in, size_t n, int which = 0) {
	std::vector<float> y(n);
	Outputs o;
	for (size_t i = 0; i < n; i++) {
		e.process(p, in, o);
		y[i] = which == 0 ? o.out[0] : which == 1 ? o.out[1] : which == 2 ? o.sub : o.mix;
	}
	return y;
}

static Params oneOsc(int algo, float param) {
	Params p;
	p.s[0].algo = algo;
	p.s[0].param = param;
	return p;
}

static Inputs pitched(double hz) {
	Inputs in;
	in.voctConn[0] = true;
	in.voct[0] = voltsFor(hz);
	return in;
}

// Fréquence mesurée par passages par zéro montants (interpolés).
static double measureFreq(const std::vector<float>& y, size_t from, double fs) {
	double first = -1, last = -1;
	int count = 0;
	for (size_t i = from + 1; i < y.size(); i++) {
		if (y[i - 1] < 0.f && y[i] >= 0.f) {
			double t = (double)(i - 1) + (double)(-y[i - 1]) / (double)(y[i] - y[i - 1]);
			if (first < 0) first = t;
			last = t;
			count++;
		}
	}
	if (count < 2) return 0.0;
	return fs * (double)(count - 1) / (last - first);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
static void testTracking() {
	double worst = 0.0;
	for (int sec = 0; sec < 2; sec++) {
		for (double v = -3.7; v <= 4.95; v += 0.25) {
			Engine e;
			Params p;
			p.s[0].algo = V_SINE;
			p.s[1].algo = V_SINE;
			p.s[0].oct = p.s[1].oct = 0;
			Inputs in;
			in.voctConn[sec] = true;
			in.voct[sec] = (float)v;
			const double target = C4_HZ * std::pow(2.0, v);
			std::vector<float> y = render(e, p, in, 96000, sec);
			const double f = measureFreq(y, 4800, 48000.0);
			const double cents = 1200.0 * std::log2(f / target);
			worst = std::max(worst, std::fabs(cents));
			CHECK(std::fabs(cents) <= 1.0, "suivi OSC %d : %.2f Hz attendu, %.3f mesuré (%.2f ct)", sec + 1, target, f, cents);
		}
	}
	std::printf("  suivi V/oct 20 Hz – 8 kHz : pire écart %.3f ct\n", worst);
}

static void testOctTune() {
	// OCT (crans) + TUNE (±½ octave continu), et V/OCT 2 non branché qui suit V/OCT 1
	struct Case { int oct; float tune; };
	const Case cases[] = {{-4, 0.f}, {-1, -0.5f}, {0, 0.25f}, {2, 0.5f}, {4, -0.125f}};
	for (const Case& c : cases) {
		for (int sec = 0; sec < 2; sec++) {
			Engine e;
			Params p;
			p.s[0].algo = p.s[1].algo = V_SINE;
			p.s[sec].oct = c.oct;
			p.s[sec].tune = c.tune;
			p.s[1 - sec].oct = 0;
			Inputs in = pitched(110.0); // V/OCT 1 seul
			const double target = 110.0 * std::pow(2.0, c.oct + c.tune);
			std::vector<float> y = render(e, p, in, 96000, sec);
			const double f = measureFreq(y, 4800, 48000.0);
			const double cents = 1200.0 * std::log2(f / target);
			CHECK(std::fabs(cents) <= 1.0, "OSC %d OCT %+d TUNE %+.3f : %.2f Hz attendu, %.3f mesuré", sec + 1, c.oct,
			      c.tune, target, f);
		}
	}
	std::printf("  OCT / TUNE, V/OCT 2 <- V/OCT 1 : OK si aucune ligne FAIL\n");
}

static void testAliasing() {
	struct Case { int algo; float param; double hz; double limit; const char* name; };
	const Case cases[] = {
		{V_SAWTRI, 1.f, 5000.0, -50.0, "Saw/Tri 100 % (scie) 5 kHz"},
		{V_SAWTRI, 0.f, 5000.0, -50.0, "Saw/Tri 0 % (triangle) 5 kHz"},
		{V_PULSE, 0.f, 5000.0, -50.0, "Square 5 kHz"},
		// rapport 7,5 (un rapport entier exact rendrait la sync inaudible : esclave déjà en phase)
		{V_SYNC_SAW, 0.96896f, 1000.0, -40.0, "Sync saw rapport 7,5, 1 kHz"},
	};
	for (const Case& c : cases) {
		const double f0 = std::round(c.hz / (48000.0 / NFFT)) * (48000.0 / NFFT);
		Engine e;
		Params p = oneOsc(c.algo, c.param);
		Inputs in = pitched(f0);
		std::vector<float> y = render(e, p, in, NFFT + 9600);
		double at = 0.0;
		const double a = aliasDb(y, 48000.0, f0, &at);
		std::printf("  repliement %-30s : %6.1f dB (à %.0f Hz)\n", c.name, a, at);
		CHECK(a < c.limit, "repliement %s : %.1f dB (cible < %.0f)", c.name, a, c.limit);
	}
}

static double levelOf(int algo, float param, double hz = 220.0) {
	Engine e;
	Params p = oneOsc(algo, param);
	Inputs in = pitched(hz);
	std::vector<float> y = render(e, p, in, 96000);
	return rms(y, 9600);
}

static void testLevels() {
	if (verbose) std::printf("  niveau RMS par algorithme (PARAM 0 / 50 / 100 %%, 220 Hz) ; gain correctif proposé :\n");
	for (int a = 0; a < NUM_VCO; a++) {
		const double l0 = levelOf(a, 0.f), l5 = levelOf(a, 0.5f), l1 = levelOf(a, 1.f);
		const double dev = db(l5 / TARGET_RMS);
		if (verbose)
			std::printf("    %2d %-14s %5.2f %5.2f %5.2f V  (%+5.1f dB)  gain %.4f\n", a + 1, vcoName(a), l0, l5, l1, dev,
			            vcoGain(a) * TARGET_RMS / l5);
		CHECK(std::fabs(dev) <= 2.0, "niveau %s : %.2f V RMS (%+.1f dB)", vcoName(a), l5, dev);
	}
}

// Plus grande marche entre deux échantillons.
static double maxStep(const std::vector<float>& y, size_t from, size_t to) {
	double m = 0.0;
	for (size_t i = from + 1; i < to; i++) m = std::max(m, (double)std::fabs(y[i] - y[i - 1]));
	return m;
}

static void testSwitching() {
	// paires d'algorithmes sans saut propre, à 100 Hz : la marche maximale pendant le changement
	// ne doit pas dépasser celle du régime établi de plus de 0,5 V
	struct Sw { int a, b; const char* name; };
	const Sw sw[] = {
		{V_SINE, V_SAWTRI, "Sine -> Tri"},
		{V_SAWTRI, V_ADD_ALL, "Tri -> Additive"},
		{V_ADD_ODD, V_RING, "Additive -> Ring"},
	};
	for (const Sw& s : sw) {
		Engine e;
		Params p = oneOsc(s.a, 0.f);
		Inputs in = pitched(100.0);
		std::vector<float> y = render(e, p, in, 24000);
		p.s[0].algo = s.b;
		std::vector<float> z = render(e, p, in, 24000);
		const double steady = std::max(maxStep(y, 4800, y.size()), maxStep(z, 12000, z.size()));
		const double during = maxStep(z, 0, 2000);
		CHECK(during <= steady + 0.5, "changement %s : marche %.3f V (régime %.3f V)", s.name, during, steady);
		if (verbose) std::printf("    %-22s marche %.3f V, régime %.3f V\n", s.name, during, steady);
	}
	// changement de mode SYNC en régime établi : rien ne doit sauter
	{
		Engine e;
		Params p = oneOsc(V_SINE, 0.5f);
		Inputs in = pitched(100.0);
		std::vector<float> y = render(e, p, in, 24000);
		p.s[0].sync = SYNC_HARD;
		std::vector<float> z = render(e, p, in, 4800);
		CHECK(maxStep(z, 0, z.size()) <= maxStep(y, 4800, y.size()) + 0.5, "changement de SYNC : marche");
	}
	std::printf("  changements d'algorithme / de sync : OK si aucune ligne FAIL\n");
}

static void testAlgoCv() {
	for (int knob : {0, 19}) {
		for (int st = -10; st <= 10; st++) {
			Engine e;
			Params p = oneOsc(knob, 0.5f);
			Inputs in;
			in.algoCv[0] = 0.5f * st;
			Outputs o;
			for (int i = 0; i < 64; i++) e.process(p, in, o);
			const int want = ((knob + st) % NUM_VCO + NUM_VCO) % NUM_VCO;
			CHECK(o.playing[0] == want, "ALGO CV bouton %d, %+.1f V : %d au lieu de %d", knob + 1, 0.5f * st,
			      o.playing[0] + 1, want + 1);
			// bruit de ±0,1 V autour de la tension : aucun changement
			for (int i = 0; i < 4000; i++) {
				in.algoCv[0] = 0.5f * st + ((i & 1) ? 0.1f : -0.1f) * ((i % 7) / 6.f);
				e.process(p, in, o);
				if (o.playing[0] != want) {
					CHECK(false, "ALGO CV : bruit ±0,1 V a changé l'algorithme (%+.1f V)", 0.5f * st);
					break;
				}
			}
		}
	}
	std::printf("  ALGO CV : bouclage et hystérésis vérifiés\n");
}

static void testSafety() {
	Rng r(99);
	bool ok = true;
	double peak = 0.0;
	for (int oct = OCT_MIN; oct <= OCT_MAX; oct += OCT_MAX - OCT_MIN)
		for (int a = 0; a < NUM_VCO; a++)
			for (int sync = 0; sync < 3; sync++)
				for (int fm = 0; fm < 3; fm++) {
					Engine e;
					Params p;
					for (int s = 0; s < 2; s++) {
						p.s[s].algo = (a + s * 7) % NUM_VCO;
						p.s[s].sync = sync;
						p.s[s].paramAtt = 1.f;
						p.s[s].oct = oct;
						p.s[s].tune = s ? 0.5f : -0.5f;
					}
					p.fmAtt = 1.f;
					p.fmMode = fm;
					Inputs in;
					in.fmConn = in.syncConn = true;
					in.voctConn[0] = in.voctConn[1] = true;
					in.paramConn[0] = in.paramConn[1] = true;
					Outputs o;
					for (int i = 0; i < 4800; i++) {
						in.fm = 12.f * r.bipolar();
						in.sync = 12.f * r.bipolar();
						in.voct[0] = 12.f * r.bipolar();
						in.voct[1] = (i % 100 < 50) ? 12.f : -12.f;
						in.paramCv[0] = 12.f * r.bipolar();
						in.paramCv[1] = 12.f * r.bipolar();
						in.algoCv[0] = 12.f * r.bipolar();
						e.process(p, in, o);
						const float v[4] = {o.out[0], o.out[1], o.sub, o.mix};
						for (float x : v) {
							if (!std::isfinite(x) || std::fabs(x) > 10.f) ok = false;
							peak = std::max(peak, (double)std::fabs(x));
						}
					}
				}
	CHECK(ok, "sorties non finies ou au-delà de ±10 V (crête %.2f V)", peak);
	std::printf("  robustesse (entrées ±12 V, FM 100 %%, toutes positions) : crête %.2f V\n", peak);
}

// Composante la plus forte hors des multiples de f (Hz), relative à la plus forte sur ces multiples, en dB.
static double offHarmonicDb(const std::vector<float>& z, double f) {
	std::vector<double> s = spectrum(z, z.size() - NFFT);
	const double bin = 48000.0 / NFFT;
	double fund = 0.0, other = 0.0;
	for (int k = 5; k < NFFT / 2; k++) {
		const double fk = k * bin;
		const double rem = std::fmod(fk + 0.5 * f, f) - 0.5 * f;
		if (std::fabs(rem) < 6 * bin) fund = std::max(fund, s[k]);
		else other = std::max(other, s[k]);
	}
	return db(other / fund);
}

static void testNormalling() {
	// PARAM 1 normalisé à OUT 2 : avec l'atténuverteur ouvert, OSC 1 (pulse) change
	Engine a, b;
	Params p = oneOsc(V_PULSE, 0.5f);
	p.s[1].algo = V_SINE;
	p.s[1].oct = -3;
	Inputs in = pitched(220.0);
	std::vector<float> y0 = render(a, p, in, 48000);
	p.s[0].paramAtt = 1.f;
	std::vector<float> y1 = render(b, p, in, 48000);
	double diff = 0.0;
	for (size_t i = 4800; i < y0.size(); i++) diff = std::max(diff, (double)std::fabs(y0[i] - y1[i]));
	CHECK(diff > 1.0, "normalisation PARAM 1 <- OUT 2 sans effet");

	// SYNC 2 <- OSC 1 : OSC 2 synchronisé reste à la fréquence d'OSC 1, entrée SYNC branchée ou non
	for (int ext = 0; ext < 2; ext++) {
		Engine c;
		Params q = oneOsc(V_SAWTRI, 1.f);
		q.s[1].algo = V_SINE;
		q.s[1].sync = SYNC_HARD;
		q.s[1].oct = 0;
		q.s[1].tune = 0.35f; // ≈ +0,35 oct
		Inputs in2 = pitched(200.0);
		in2.syncConn = ext != 0; // branchée mais SYNC 1 sur Off : sans effet sur OSC 2
		std::vector<float> z(NFFT + 9600);
		Outputs o;
		for (size_t i = 0; i < z.size(); i++) {
			in2.sync = (i % 317) < 20 ? 5.f : 0.f;
			c.process(q, in2, o);
			z[i] = o.out[1];
		}
		const double d = offHarmonicDb(z, 200.0);
		CHECK(d < -40.0, "SYNC 2 <- OSC 1 (entrée SYNC %s) : composantes hors 200 Hz à %.1f dB", ext ? "branchée" : "libre", d);
	}

	// cascade : entrée SYNC 100 Hz -> OSC 1 (hard) -> OSC 2 (hard) : OSC 2 périodique à 100 Hz
	{
		Engine c;
		Params q = oneOsc(V_SAWTRI, 1.f);
		q.s[0].sync = SYNC_HARD;
		q.s[1].algo = V_SINE;
		q.s[1].sync = SYNC_HARD;
		q.s[1].oct = 0;
		q.s[1].tune = 0.35f;
		Inputs in2 = pitched(230.0);
		in2.syncConn = true;
		std::vector<float> z(NFFT + 9600);
		Outputs o;
		for (size_t i = 0; i < z.size(); i++) {
			in2.sync = (i % 480) < 24 ? 5.f : 0.f;
			c.process(q, in2, o);
			z[i] = o.out[1];
		}
		const double d = offHarmonicDb(z, 100.0);
		CHECK(d < -40.0, "sync en cascade SYNC -> OSC 1 -> OSC 2 : composantes hors 100 Hz à %.1f dB", d);
	}
	std::printf("  normalisations PARAM 1 <- OUT 2, SYNC 2 <- OSC 1 (et cascade) : OK si aucune ligne FAIL\n");
}

static void benchCpu() {
	Engine e;
	Params p;
	p.s[0].algo = p.s[1].algo = V_UNI_SAW;
	Inputs in = pitched(110.0);
	Outputs o;
	const int N = 48000 * 10;
	float acc = 0.f;
	auto t0 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < N; i++) {
		e.process(p, in, o);
		acc += o.mix;
	}
	auto t1 = std::chrono::high_resolution_clock::now();
	const double sec = std::chrono::duration<double>(t1 - t0).count();
	std::printf("  CPU pire cas (2 × Unison saw) : %.3f %% d'un cœur (10 s en %.3f s)%s\n", 100.0 * sec / 10.0, sec,
	            acc == 12345.f ? "!" : "");
	CHECK(100.0 * sec / 10.0 < 0.5, "CPU %.3f %% (cible < 0,5 %%)", 100.0 * sec / 10.0);
}

// ---------------------------------------------------------------------------
// Rendu WAV
// ---------------------------------------------------------------------------
static bool writeWav(const char* path, const std::vector<float>& L, int fs) {
	FILE* f = std::fopen(path, "wb");
	if (!f) return false;
	auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	uint32_t n = (uint32_t)L.size(), dataLen = n * 4;
	std::fwrite("RIFF", 1, 4, f); w32(36 + dataLen); std::fwrite("WAVE", 1, 4, f);
	std::fwrite("fmt ", 1, 4, f); w32(16); w16(3); w16(1); w32((uint32_t)fs); w32((uint32_t)fs * 4); w16(4); w16(32);
	std::fwrite("data", 1, 4, f); w32(dataLen);
	for (uint32_t i = 0; i < n; i++) {
		float v = L[i] * 0.1f; // ±10 V -> ±1
		std::fwrite(&v, 4, 1, f);
	}
	std::fclose(f);
	return true;
}

static int renderCmd(int argc, char** argv) {
	if (argc < 5) {
		std::printf("usage : duet_test render <algo 1..20> <param 0..1> <out.wav> [hz=110 seconds=4 sweep=1]\n");
		return 1;
	}
	const int algo = std::atoi(argv[2]) - 1;
	float param = (float)std::atof(argv[3]);
	bool sweep = true;
	double hz = 110.0, seconds = 4.0;
	for (int i = 5; i < argc; i++) {
		std::string a = argv[i];
		size_t eq = a.find('=');
		if (eq == std::string::npos) continue;
		std::string k = a.substr(0, eq);
		double v = std::atof(a.c_str() + eq + 1);
		if (k == "hz") hz = v;
		else if (k == "seconds") seconds = v;
		else if (k == "sweep") sweep = v != 0.0;
	}
	Engine e;
	Params p = oneOsc(algo, param);
	Inputs in = pitched(hz);
	Outputs o;
	const size_t n = (size_t)(seconds * 48000.0);
	std::vector<float> y(n);
	for (size_t i = 0; i < n; i++) {
		if (sweep) p.s[0].param = (float)i / (float)n;
		e.process(p, in, o);
		y[i] = o.out[0];
	}
	if (!writeWav(argv[4], y, 48000)) {
		std::printf("impossible d'écrire %s\n", argv[4]);
		return 1;
	}
	std::printf("%s : %s, %.1f s\n", argv[4], vcoName(algo), seconds);
	return 0;
}

int main(int argc, char** argv) {
	if (argc > 1 && std::strcmp(argv[1], "render") == 0) return renderCmd(argc, argv);
	verbose = argc > 1 && std::strcmp(argv[1], "-v") == 0;
	std::printf("Duet — banc de test\n");
	testTracking();
	testOctTune();
	testAliasing();
	testLevels();
	testSwitching();
	testAlgoCv();
	testNormalling();
	testSafety();
	benchCpu();
	std::printf(failures ? "\n%d ECHEC(S)\n" : "\nTOUS LES TESTS PASSENT\n", failures);
	return failures ? 1 : 0;
}
