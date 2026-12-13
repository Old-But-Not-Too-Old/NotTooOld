// BREVER - biquads RBJ (shelving) pour l'égaliseur Tilt. Forme transposée directe II.
#pragma once
#include <cmath>

namespace brever {

struct BiquadCoef {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;

	// Shelving de pente S = 1 (formules RBJ). Coûteux (pow/sin/cos) : à n'appeler qu'au changement.
	void setLowShelf(float sampleRate, float freq, float gainDb) {
		float A = std::pow(10.f, gainDb / 40.f);
		float w0 = 6.28318531f * freq / sampleRate;
		float cw = std::cos(w0), sw = std::sin(w0);
		float alpha = sw * 0.70710678f;
		float sA = std::sqrt(A);
		float a0 = (A + 1.f) + (A - 1.f) * cw + 2.f * sA * alpha;
		float inv = 1.f / a0;
		b0 = A * ((A + 1.f) - (A - 1.f) * cw + 2.f * sA * alpha) * inv;
		b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * cw) * inv;
		b2 = A * ((A + 1.f) - (A - 1.f) * cw - 2.f * sA * alpha) * inv;
		a1 = -2.f * ((A - 1.f) + (A + 1.f) * cw) * inv;
		a2 = ((A + 1.f) + (A - 1.f) * cw - 2.f * sA * alpha) * inv;
	}
	void setHighShelf(float sampleRate, float freq, float gainDb) {
		float A = std::pow(10.f, gainDb / 40.f);
		float w0 = 6.28318531f * freq / sampleRate;
		float cw = std::cos(w0), sw = std::sin(w0);
		float alpha = sw * 0.70710678f;
		float sA = std::sqrt(A);
		float a0 = (A + 1.f) - (A - 1.f) * cw + 2.f * sA * alpha;
		float inv = 1.f / a0;
		b0 = A * ((A + 1.f) + (A - 1.f) * cw + 2.f * sA * alpha) * inv;
		b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cw) * inv;
		b2 = A * ((A + 1.f) + (A - 1.f) * cw - 2.f * sA * alpha) * inv;
		a1 = 2.f * ((A - 1.f) - (A + 1.f) * cw) * inv;
		a2 = ((A + 1.f) - (A - 1.f) * cw - 2.f * sA * alpha) * inv;
	}
};

struct BiquadState {
	float s1 = 0.f, s2 = 0.f;
	inline float process(const BiquadCoef &c, float x) {
		float y = c.b0 * x + s1;
		s1 = c.b1 * x - c.a1 * y + s2;
		s2 = c.b2 * x - c.a2 * y;
		return y;
	}
	void clear() {
		s1 = s2 = 0.f;
	}
};

} // namespace brever
