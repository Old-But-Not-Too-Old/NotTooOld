// Banc de test du moteur AULA, hors VCV Rack.
// Compilation (depuis la racine) : g++ -O2 -std=c++17 -I src/dsp tests/AulaEngine_test.cpp src/dsp/AulaEngine.cpp -o aula_test
#include "AulaEngine.hpp"
#include <chrono>
#include <cstdio>
#include <random>

using namespace aula;

static const char* kModeNames[NUM_MODES] = {"Room", "Chamber", "Hall", "PlateBright", "PlateDark", "Ambient"};
static const char* kQualNames[NUM_QUALITIES] = {"Eco", "Standard", "High"};
static int failures = 0;

static void check(bool ok, const char* what) {
	std::printf("  [%s] %s\n", ok ? " OK " : "FAIL", what);
	if (!ok)
		failures++;
}

static Controls flatControls(int mode, int quality, float decay) {
	Controls c;
	c.mode = mode;
	c.quality = quality;
	c.mix = 1.f;
	c.earlyLate = 1.f;
	c.predelayMs = 0.f;
	c.decay = decay;
	c.lowCut = 20.f;
	c.highCut = 20000.f;
	c.bassMult = 1.f;
	c.highDamp = 0.f;
	c.modDepth = 0.f;
	c.size = 0.5f;
	return c;
}

// RT60 par integration de Schroeder (pente entre -5 et -25 dB, extrapolee).
static float measureRt60(int mode, int quality, float decay, float fs) {
	Engine e;
	Controls c = flatControls(mode, quality, decay);
	e.setControls(c);
	e.setSampleRate(fs);
	int n = (int)(fs * std::min(decay * 2.5f + 1.f, 40.f));
	std::vector<double> energy(n);
	// Mesure aux frequences moyennes : bande autour de 700 Hz (deux SVF en cascade).
	Svf bpL1, bpL2, bpR1, bpR2;
	bpL1.setCutoff(500.f, fs);
	bpL2.setCutoff(1000.f, fs);
	bpR1 = bpL1;
	bpR2 = bpL2;
	for (int i = 0; i < n; i++) {
		float x = (i == 64) ? 5.f : 0.f;
		float l, r;
		e.process(x, x, l, r);
		l = bpL2.lowpass(bpL1.highpass(l));
		r = bpR2.lowpass(bpR1.highpass(r));
		energy[i] = (double)l * l + (double)r * r;
	}
	std::vector<double> edc(n);
	double acc = 0.0;
	for (int i = n - 1; i >= 0; i--) {
		acc += energy[i];
		edc[i] = acc;
	}
	double e0 = edc[0];
	int i5 = -1, i25 = -1;
	for (int i = 0; i < n; i++) {
		double db = 10.0 * std::log10(edc[i] / e0 + 1e-30);
		if (i5 < 0 && db <= -5.0)
			i5 = i;
		if (i25 < 0 && db <= -25.0) {
			i25 = i;
			break;
		}
	}
	if (i5 < 0 || i25 < 0)
		return -1.f;
	return 3.f * (float)(i25 - i5) / fs;
}

static double rms(const std::vector<float>& v, size_t from, size_t to) {
	double a = 0.0;
	for (size_t i = from; i < to; i++)
		a += (double)v[i] * v[i];
	return std::sqrt(a / (double)(to - from));
}

int main() {
	const float fs = 48000.f;

	std::printf("1. RT60 mesure (bande 500 Hz - 1 kHz) vs Decay (late seul, filtres a plat)\n");
	const float decays[3] = {0.5f, 2.f, 8.f};
	for (int q = 0; q < NUM_QUALITIES; q++) {
		for (int m = 0; m < NUM_MODES; m++) {
			for (float d : decays) {
				float t = measureRt60(m, q, d, fs);
				float err = (t - d) / d * 100.f;
				char buf[160];
				std::snprintf(buf, sizeof(buf), "%-8s %-11s Decay %.1f s -> RT60 %.2f s (%+.0f %%)", kQualNames[q],
				              kModeNames[m], d, t, err);
				check(t > 0.f && std::fabs(err) <= 10.f, buf);
			}
		}
	}

	std::printf("2. Niveau wet (bruit blanc, Decay 1,8 s, mix 100 %%)\n");
	std::mt19937 gen(1);
	std::normal_distribution<float> nd(0.f, 1.f);
	for (int q = 0; q < NUM_QUALITIES; q++) {
		for (int m = 0; m < NUM_MODES; m++) {
			Engine e;
			Controls c;
			c.mode = m;
			c.quality = q;
			c.mix = 1.f;
			e.setControls(c);
			e.setSampleRate(fs);
			int n = (int)(fs * 4);
			std::vector<float> in(n), out(n);
			for (int i = 0; i < n; i++) {
				float x = nd(gen);
				in[i] = x;
				float l, r;
				e.process(x, x, l, r);
				out[i] = l;
			}
			double ratio = rms(out, n / 2, n) / rms(in, n / 2, n);
			std::printf("  %-8s %-11s wet/dry = %.2f (%.1f dB)\n", kQualNames[q], kModeNames[m], ratio,
			            20.0 * std::log10(ratio));
		}
	}

	std::printf("3. Stabilite : controles aleatoires, entrees extremes, 120 s par qualite\n");
	for (int q = 0; q < NUM_QUALITIES; q++) {
		Engine e;
		Controls c;
		c.quality = q;
		e.setControls(c);
		e.setSampleRate(fs);
		std::mt19937 g(42 + q);
		std::uniform_real_distribution<float> u(0.f, 1.f);
		bool nanSeen = false;
		float maxAbs = 0.f;
		int n = (int)(fs * 120);
		for (int i = 0; i < n; i++) {
			if ((i & 15) == 0) {
				c.mix = u(g);
				c.predelayMs = 500.f * u(g) * u(g);
				c.decay = 0.1f * std::pow(300.f, u(g));
				c.size = u(g);
				c.earlySize = u(g);
				c.earlyLate = u(g);
				c.diffusion = u(g);
				c.modRate = 0.05f * std::pow(100.f, u(g));
				c.modDepth = u(g);
				c.lowCut = 20.f * std::pow(50.f, u(g));
				c.highCut = 1000.f * std::pow(20.f, u(g));
				c.bassMult = 0.5f * std::pow(4.f, u(g));
				c.highDamp = u(g);
				c.crossover = 100.f * std::pow(80.f, u(g));
				c.width = 2.f * u(g);
				if ((i % 48000) == 0) {
					c.mode = (int)(u(g) * NUM_MODES) % NUM_MODES;
					c.freeze = u(g) < 0.3f;
				}
				if ((i % 96000) == 0)
					e.requestClear();
				e.setControls(c);
			}
			float x = (u(g) * 2.f - 1.f) * 12.f;
			float l, r;
			e.process(x, -x, l, r);
			if (!std::isfinite(l) || !std::isfinite(r))
				nanSeen = true;
			maxAbs = std::max(maxAbs, std::max(std::fabs(l), std::fabs(r)));
		}
		char buf[128];
		std::snprintf(buf, sizeof(buf), "%-8s aucun NaN, |sortie| max = %.2f V (<= 10 V)", kQualNames[q], maxAbs);
		check(!nanSeen && maxAbs <= 10.0001f, buf);
	}

	std::printf("4. Freeze : niveau de la queue entre 5 s et 120 s\n");
	for (int q = 0; q < NUM_QUALITIES; q++) {
		for (int m : {MODE_HALL, MODE_PLATE_BRIGHT}) {
			Engine e;
			Controls c;
			c.mode = m;
			c.quality = q;
			c.mix = 1.f;
			c.decay = 3.f;
			c.modDepth = 0.5f;
			e.setControls(c);
			e.setSampleRate(fs);
			int n = (int)(fs * 120);
			std::vector<float> out(n);
			for (int i = 0; i < n; i++) {
				if (i == (int)fs) {
					c.freeze = true;
					e.setControls(c);
				}
				float x = (i < (int)fs) ? nd(gen) : 0.f;
				float l, r;
				e.process(x, x, l, r);
				out[i] = l;
			}
			size_t sec = (size_t)fs;
			double a = rms(out, 5 * sec, 7 * sec), b = rms(out, 118 * sec, 120 * sec);
			double db = 20.0 * std::log10(b / a);
			char buf[128];
			std::snprintf(buf, sizeof(buf), "%-8s %-11s derive %+.2f dB (|x| < 1 dB)", kQualNames[q], kModeNames[m],
			              db);
			check(std::fabs(db) < 1.0, buf);
		}
	}

	std::printf("5. Continuite au changement de mode et au Clear (sinus 220 Hz, mix 50 %%)\n");
	{
		Engine e;
		Controls c;
		c.mix = 0.5f;
		e.setControls(c);
		e.setSampleRate(fs);
		float prev = 0.f, maxJump = 0.f;
		int n = (int)(fs * 6);
		for (int i = 0; i < n; i++) {
			if (i == (int)fs * 1) {
				c.mode = MODE_HALL;
				e.setControls(c);
			}
			if (i == (int)fs * 2) {
				c.mode = MODE_PLATE_DARK;
				e.setControls(c);
			}
			if (i == (int)fs * 3) {
				c.quality = QUALITY_ECO;
				e.setControls(c);
			}
			if (i == (int)fs * 4)
				e.requestClear();
			float x = 1.f * std::sin(2.f * kPi * 220.f * i / fs);
			float l, r;
			e.process(x, x, l, r);
			if (i > (int)fs / 2)
				maxJump = std::max(maxJump, std::fabs(l - prev));
			prev = l;
		}
		// Sinus 220 Hz de 1 V : la pente propre est de ~0,03 V par echantillon.
		char buf[128];
		std::snprintf(buf, sizeof(buf), "saut max entre echantillons = %.3f V (< 0,06 V)", maxJump);
		check(maxJump < 0.06f, buf);
	}

	std::printf("6. Cout CPU sur cette machine (indicatif, x86)\n");
	for (int q = 0; q < NUM_QUALITIES; q++) {
		for (int m : {MODE_HALL, MODE_PLATE_BRIGHT}) {
			Engine e;
			Controls c;
			c.mode = m;
			c.quality = q;
			c.modDepth = 0.5f;
			e.setControls(c);
			e.setSampleRate(fs);
			int n = (int)(fs * 20);
			float sink = 0.f;
			auto t0 = std::chrono::steady_clock::now();
			for (int i = 0; i < n; i++) {
				float x = (float)((i * 2654435761u) >> 16) * 1e-5f - 0.3f;
				float l, r;
				e.process(x, x, l, r);
				sink += l + r;
			}
			auto t1 = std::chrono::steady_clock::now();
			double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / n;
			std::printf("  %-8s %-11s %.0f ns/echantillon = %.2f %% d'un coeur a 48 kHz (sink %g)\n", kQualNames[q],
			            kModeNames[m], ns, ns * fs / 1e7, sink * 0.f);
		}
	}

	std::printf("\n%s (%d echec(s))\n", failures ? "ECHECS" : "TOUS LES TESTS PASSENT", failures);
	return failures ? 1 : 0;
}
