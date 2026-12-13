// BREVER - ligne à retard (taille puissance de 2) et filtre passe-tout de Schroeder
#pragma once
#include <vector>
#include <cstdint>
#include <algorithm>

namespace brever {

inline uint32_t nextPow2(uint32_t v) {
	uint32_t p = 8;
	while (p < v)
		p <<= 1;
	return p;
}

inline uint32_t nextPrime(uint32_t n) {
	if (n < 2)
		return 2;
	for (;; ++n) {
		bool ok = true;
		for (uint32_t d = 2; d * d <= n; ++d) {
			if (n % d == 0) {
				ok = false;
				break;
			}
		}
		if (ok)
			return n;
	}
}

// Convention : on LIT avant d'ÉCRIRE. read(d) renvoie l'échantillon écrit il y a d appels
// à write() (d >= 1). Pour read(), d doit être dans [1, size-2] ; pour readHermite(), [2, size-3].
struct DelayLine {
	std::vector<float> buf;
	uint32_t mask = 7;
	uint32_t w = 0;

	void init(uint32_t minSamples) {
		uint32_t size = nextPow2(minSamples);
		buf.assign(size, 0.f);
		mask = size - 1;
		w = 0;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
		w = 0;
	}
	uint32_t size() const {
		return mask + 1;
	}
	inline void write(float x) {
		buf[w] = x;
		w = (w + 1) & mask;
	}
	// Interpolation linéaire (peu coûteuse)
	inline float read(float d) const {
		uint32_t i = (uint32_t) d;
		float f = d - (float) i;
		float a = buf[(w - i) & mask];
		float b = buf[(w - i - 1) & mask];
		return a + (b - a) * f;
	}
	// Interpolation cubique d'Hermite (option, plus chère)
	inline float readHermite(float d) const {
		uint32_t i = (uint32_t) d;
		float f = d - (float) i;
		float ym1 = buf[(w - i + 1) & mask];
		float y0 = buf[(w - i) & mask];
		float y1 = buf[(w - i - 1) & mask];
		float y2 = buf[(w - i - 2) & mask];
		float c1 = 0.5f * (y1 - ym1);
		float c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
		float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
		return ((c3 * f + c2) * f + c1) * f + y0;
	}
};

// Passe-tout de Schroeder à retard entier fixe : v = x - g*z ; y = g*v + z
struct Allpass {
	std::vector<float> buf;
	uint32_t len = 1;
	uint32_t idx = 0;

	void init(uint32_t n) {
		len = n < 1 ? 1 : n;
		buf.assign(len, 0.f);
		idx = 0;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
		idx = 0;
	}
	inline float process(float x, float g) {
		float z = buf[idx];
		float v = x - g * z;
		buf[idx] = v;
		if (++idx >= len)
			idx = 0;
		return g * v + z;
	}
};

} // namespace brever
