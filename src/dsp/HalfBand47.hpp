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

} // namespace nto
