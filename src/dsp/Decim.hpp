#pragma once
#include <cmath>

#ifndef TWIN_OS
#define TWIN_OS 2 // facteur de surechantillonnage : 1, 2 ou 4
#endif
static_assert(TWIN_OS == 1 || TWIN_OS == 2 || TWIN_OS == 4, "TWIN_OS doit valoir 1, 2 ou 4");

namespace twin {

// Filtre demi-bande FIR (fenetre de Kaiser, environ 80 dB), decimation par 2.
struct HalfBand {
	static const int N = 47;
	float h[N];
	float buf[N];
	int w;

	static double i0(double x) {
		double s = 1.0, t = 1.0;
		for (int k = 1; k < 30; k++) {
			t *= (x / (2.0 * k)) * (x / (2.0 * k));
			s += t;
		}
		return s;
	}

	HalfBand() : w(0) {
		const double beta = 7.86, pi = 3.14159265358979323846;
		const int mid = (N - 1) / 2;
		double sum = 0.0;
		double tmp[N];
		for (int n = 0; n < N; n++) {
			int m = n - mid;
			double sinc = (m == 0) ? 0.5 : std::sin(pi * m * 0.5) / (pi * m);
			double r = (double)m / mid;
			double win = i0(beta * std::sqrt(1.0 - r * r)) / i0(beta);
			tmp[n] = sinc * win;
			sum += tmp[n];
		}
		for (int n = 0; n < N; n++) {
			h[n] = (float)(tmp[n] / sum);
			buf[n] = 0.f;
		}
	}

	void push(float x) {
		buf[w] = x;
		if (++w >= N)
			w = 0;
	}

	// Deux echantillons en entree, un en sortie.
	float process(float a, float b) {
		push(a);
		push(b);
		float acc = 0.f;
		int idx = w - 1;
		for (int i = 0; i < N; i++) {
			if (idx < 0)
				idx += N;
			acc += h[i] * buf[idx];
			idx--;
		}
		return acc;
	}
};

struct Decimator {
	HalfBand a, b;

	// x : TWIN_OS echantillons a fo -> un echantillon a fs.
	float process(const float* x) {
#if TWIN_OS == 1
		return x[0];
#elif TWIN_OS == 2
		return b.process(x[0], x[1]);
#else
		float y0 = a.process(x[0], x[1]);
		float y1 = a.process(x[2], x[3]);
		return b.process(y0, y1);
#endif
	}
};

} // namespace twin
