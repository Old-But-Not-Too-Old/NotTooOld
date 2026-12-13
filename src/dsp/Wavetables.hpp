// TwinShift - tables d'ondes generees par synthese additive (code original).
// 16 banques x 8 ondes x 4 niveaux de mipmap x 512 echantillons (+1 de garde), int16.
#pragma once
#include <cmath>
#include <cstring>
#include <stdint.h>

namespace twin {

static const int TW_BANKS = 16;
static const int TW_WAVES = 8;
static const int TW_LEVELS = 4;
static const int TW_LEN = 512;
static const int TW_MAXH = 128;
static const double TW_PI = 3.14159265358979323846;

struct Wavetables {
	int16_t t[TW_BANKS][TW_WAVES][TW_LEVELS][TW_LEN + 1];

	// Singleton partage entre instances (initialisation thread-safe en C++11).
	static const Wavetables& get() {
		static Wavetables inst;
		return inst;
	}

private:
	Wavetables() { build(); }
	Wavetables(const Wavetables&);
	Wavetables& operator=(const Wavetables&);

	static double bessel(int k, double x) {
		double hx = 0.5 * x;
		double term = std::pow(hx, k);
		for (int i = 1; i <= k; i++)
			term /= i;
		double sum = term;
		for (int m = 1; m < 60; m++) {
			term *= -(hx * hx) / ((double)m * (double)(m + k));
			sum += term;
		}
		return sum;
	}

	// Analyse d'une forme d'onde temporelle (N = 2048 points) en harmoniques c*sin(h*theta + ph).
	static void fromTime(const double* x, double* c, double* ph) {
		static const int N = 2048;
		static double sn[N], cs[N];
		static bool init = false;
		if (!init) {
			for (int i = 0; i < N; i++) {
				sn[i] = std::sin(2.0 * TW_PI * i / N);
				cs[i] = std::cos(2.0 * TW_PI * i / N);
			}
			init = true;
		}
		for (int h = 1; h <= TW_MAXH; h++) {
			double a = 0.0, b = 0.0;
			for (int n = 0; n < N; n++) {
				int idx = (h * n) & (N - 1);
				a += x[n] * cs[idx];
				b += x[n] * sn[idx];
			}
			c[h] = 2.0 / N * std::sqrt(a * a + b * b);
			ph[h] = std::atan2(a, b);
		}
	}

	static void vowel(const double F[5][3], double t, double f0, double* c) {
		double pos = t * 4.0;
		int i = (int)pos;
		if (i > 3)
			i = 3;
		double fr = pos - i;
		double fm[3];
		for (int j = 0; j < 3; j++)
			fm[j] = F[i][j] + (F[i + 1][j] - F[i][j]) * fr;
		static const double g[3] = {1.0, 0.5, 0.25};
		for (int h = 1; h <= TW_MAXH; h++) {
			double fh = h * f0, a = 0.02;
			for (int j = 0; j < 3; j++) {
				double bw = 90.0 + 0.12 * fm[j];
				double d = (fh - fm[j]) / bw;
				a += g[j] * std::exp(-0.5 * d * d);
			}
			c[h] = a / std::pow((double)h, 0.6);
		}
	}

	// c[h] : amplitude signee (base sinus), ph[h] : phase en radians.
	static void spectrum(int bank, double t, double* c, double* ph) {
		static double x[2048];
		const int N = 2048;
		switch (bank) {
			case 0: // sinus -> scie
				c[1] = 1.0;
				for (int h = 2; h <= TW_MAXH; h++)
					c[h] = t / h;
				break;
			case 1: // sinus -> carre
				c[1] = 1.0;
				for (int h = 3; h <= TW_MAXH; h += 2)
					c[h] = t / h;
				break;
			case 2: // triangle -> scie
				for (int h = 1; h <= TW_MAXH; h++) {
					double tri = (h & 1) ? (((h - 1) / 2) % 2 == 0 ? 1.0 : -1.0) / ((double)h * h) : 0.0;
					c[h] = (1.0 - t) * tri + t / h;
				}
				break;
			case 3: { // PWM 50 % -> 5 %
				double d = 0.5 - 0.45 * t;
				for (int h = 1; h <= TW_MAXH; h++) {
					c[h] = 2.0 / (TW_PI * h) * std::sin(TW_PI * h * d);
					ph[h] = TW_PI * 0.5 - TW_PI * h * d;
				}
				break;
			}
			case 4: { // formants de voyelles (voix grave)
				static const double F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
				vowel(F, t, 110.0, c);
				break;
			}
			case 5: { // orgue (tirettes ajoutees progressivement)
				static const int idx[6] = {1, 2, 3, 4, 6, 8};
				for (int i = 0; i < 6; i++) {
					double a = (i == 0) ? 1.0 : t * 5.0 - (i - 1);
					if (a < 0.0)
						a = 0.0;
					if (a > 1.0)
						a = 1.0;
					c[idx[i]] = a * (1.0 - 0.1 * i);
				}
				break;
			}
			case 6: { // cloche (spectre FM, porteuse 1, modulante 3)
				double I = 0.5 + 7.5 * t;
				for (int k = -20; k <= 20; k++) {
					int n = 1 + 3 * k;
					if (n == 0)
						continue;
					double J = (k >= 0) ? bessel(k, I) : (((-k) & 1) ? -1.0 : 1.0) * bessel(-k, I);
					int h = n < 0 ? -n : n;
					if (h <= TW_MAXH)
						c[h] += (n < 0 ? -1.0 : 1.0) * J;
				}
				break;
			}
			case 7: { // sync dure (balayage)
				double r = 1.0 + 6.0 * t;
				for (int n = 0; n < N; n++) {
					double u = r * n / N;
					x[n] = 2.0 * (u - std::floor(u)) - 1.0;
				}
				fromTime(x, c, ph);
				break;
			}
			case 8: { // sinus replie
				double a = 0.5 + 7.0 * t;
				for (int n = 0; n < N; n++)
					x[n] = std::sin(a * std::sin(2.0 * TW_PI * n / N));
				fromTime(x, c, ph);
				break;
			}
			case 9: // pairs / impairs
				c[1] = 1.0;
				for (int h = 2; h <= TW_MAXH; h++)
					c[h] = ((h & 1) ? (1.0 - t) : t) / h;
				break;
			case 10: { // peigne
				int k = 1 + (int)std::floor(t * 7.0 + 0.5);
				for (int h = 1; h <= TW_MAXH; h++)
					if (h % k == 0)
						c[h] = 1.0 / std::sqrt((double)h);
				break;
			}
			case 11: { // voix aigue
				static const double F[5][3] = {{850, 1220, 2810}, {610, 1900, 2850}, {240, 2400, 3050}, {360, 640, 2780}, {250, 595, 2700}};
				vowel(F, t, 220.0, c);
				break;
			}
			case 12: // cuivre (brillance croissante)
				for (int h = 1; h <= TW_MAXH; h++)
					c[h] = std::pow((double)h, -0.8) / (1.0 + std::pow(h / (1.5 + 20.0 * t), 4.0));
				break;
			case 13: { // pente spectrale 1/n^p
				double p = 3.0 - 2.7 * t;
				for (int h = 1; h <= TW_MAXH; h++)
					c[h] = std::pow((double)h, -p);
				break;
			}
			case 14: { // escalier (bit-crush)
				double L = 2.0 + std::floor((1.0 - t) * 30.0);
				for (int n = 0; n < N; n++) {
					double s = std::sin(2.0 * TW_PI * n / N);
					x[n] = std::floor(s * L * 0.5 + 0.5) / (L * 0.5);
				}
				fromTime(x, c, ph);
				break;
			}
			default: { // 15 : phases aleatoires (spectre de scie)
				uint32_t seed = 12345u;
				for (int h = 1; h <= TW_MAXH; h++) {
					seed = seed * 1664525u + 1013904223u;
					double r = (double)(seed >> 8) / 16777216.0 - 0.5;
					c[h] = 1.0 / h;
					ph[h] = t * r * 2.0 * TW_PI;
				}
				break;
			}
		}
	}

	void build() {
		static float sinTab[TW_LEN];
		for (int i = 0; i < TW_LEN; i++)
			sinTab[i] = (float)std::sin(2.0 * TW_PI * i / TW_LEN);
		static const int caps[TW_LEVELS] = {128, 32, 8, 2};

		for (int b = 0; b < TW_BANKS; b++) {
			for (int w = 0; w < TW_WAVES; w++) {
				double c[TW_MAXH + 1], ph[TW_MAXH + 1];
				int pi[TW_MAXH + 1];
				for (int h = 0; h <= TW_MAXH; h++) {
					c[h] = 0.0;
					ph[h] = 0.0;
					pi[h] = 0;
				}
				spectrum(b, w / 7.0, c, ph);
				for (int h = 1; h <= TW_MAXH; h++) {
					long q = std::lround(ph[h] / (2.0 * TW_PI) * TW_LEN) % TW_LEN;
					if (q < 0)
						q += TW_LEN;
					pi[h] = (int)q;
				}
				float tmp[TW_LEN];
				double scale = 0.0;
				for (int l = 0; l < TW_LEVELS; l++) {
					float peak = 0.f;
					for (int n = 0; n < TW_LEN; n++) {
						float s = 0.f;
						for (int h = 1; h <= caps[l]; h++)
							if (c[h] != 0.0)
								s += (float)c[h] * sinTab[(h * n + pi[h]) & (TW_LEN - 1)];
						tmp[n] = s;
						if (std::fabs(s) > peak)
							peak = std::fabs(s);
					}
					if (l == 0)
						scale = (peak > 1e-9f) ? 32000.0 / peak : 0.0; // meme echelle pour tous les niveaux
					for (int n = 0; n < TW_LEN; n++) {
						double v = tmp[n] * scale;
						if (v > 32767.0)
							v = 32767.0;
						if (v < -32767.0)
							v = -32767.0;
						t[b][w][l][n] = (int16_t)std::lround(v);
					}
					t[b][w][l][TW_LEN] = t[b][w][l][0];
				}
			}
		}
	}
};

} // namespace twin
