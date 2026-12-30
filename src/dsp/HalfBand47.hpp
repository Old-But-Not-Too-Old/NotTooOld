// Decimation by 2 (C++11, no Rack dependency). Used by FM-LAB and Ambre.
#pragma once

#include <cmath>

namespace nto {

// 47-tap half-band decimator (Kaiser window).
struct Decimator {
	static constexpr int N = 47;
	static constexpr int PAIRS = 12;
	float buf[2 * 48];
	int pos;
	Decimator() { reset(); }
	void reset() {
		pos = 0;
		for (int i = 0; i < 96; ++i) buf[i] = 0.f;
	}
	static const float* coefs() {
		struct C {
			float c[PAIRS];
			static double bessel(double x) {
				double s = 1., t = 1.;
				for (int k = 1; k < 30; ++k) { t *= (x / (2. * k)) * (x / (2. * k)); s += t; }
				return s;
			}
			C() {
				double sum = 0.;
				for (int p = 0; p < PAIRS; ++p) {
					const double n = 2. * p + 1.; // distance to the centre tap
					const double r = n / 24.;
					c[p] = (float) (std::sin(1.5707963267949 * n) / (3.14159265358979 * n)
						* bessel(6. * std::sqrt(1. - r * r)) / bessel(6.));
					sum += c[p];
				}
				for (int p = 0; p < PAIRS; ++p) c[p] = (float) (c[p] * 0.25 / sum); // DC gain 1
			}
		};
		static const C c;
		return c.c;
	}
	inline void push(float x) {
		pos = pos ? pos - 1 : 47;
		buf[pos] = buf[pos + 48] = x;
	}
	inline float read(const float* c) const {
		const float* b = buf + pos + 23;
		float y = 0.5f * b[0];
		for (int p = 0; p < PAIRS; ++p)
			y += c[p] * (b[2 * p + 1] + b[-(2 * p + 1)]);
		return y;
	}
};

// Same filter for a PC processor (same result but for the rounding), two input samples per call.
// One half-band phase is a plain delay, the other a 24-tap FIR on contiguous memory. The newest
// sample is taken from its register: reading it back at once in a block of four would make the
// processor wait for the memory at every sample.
struct PairDecimator {
	static constexpr int TAPS = 24;
	float a[2 * TAPS], b[2 * TAPS]; // first and second samples of the pairs, newest at pos
	int pos;
	PairDecimator() { reset(); }
	void reset() {
		pos = 0;
		for (int i = 0; i < 2 * TAPS; ++i) a[i] = b[i] = 0.f;
	}
	static const float* coefs() { // of the pairs 1 .. 24 back (the last is 0), then of the newest
		struct C {
			float c[TAPS + 1];
			C() {
				const float* h = Decimator::coefs();
				for (int k = 1; k < TAPS; ++k) c[k - 1] = h[k < 12 ? 11 - k : k - 12];
				c[TAPS - 1] = 0.f;
				c[TAPS] = h[11];
			}
		};
		static const C c;
		return c.c;
	}
	inline float process(float x0, float x1, const float* c) {
		const float* q = b + pos;
		float y = 0.f;
		for (int k = 0; k < TAPS; ++k) y += c[k] * q[k];
		y += c[TAPS] * x1 + 0.5f * a[pos + 10]; // 11 pairs back, the newest one not stored yet
		pos = pos ? pos - 1 : TAPS - 1;
		a[pos] = a[pos + TAPS] = x0;
		b[pos] = b[pos + TAPS] = x1;
		return y;
	}
};

} // namespace nto
