// BREVER - petites fonctions mathématiques rapides (C++11, sans dépendance à Rack)
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

namespace brever {

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// 2^x, erreur relative < 2e-4 : largement suffisant pour une longueur de délai.
// Évite std::pow() par échantillon (SIZE peut être modulé en audio-rate).
inline float fastExp2(float x) {
	x = clampf(x, -100.f, 100.f);
	int32_t i = (int32_t) x;
	i -= (x < (float) i); // floor sans appel de fonction
	float f = x - (float) i;
	float p = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
	uint32_t bits = (uint32_t) (i + 127) << 23;
	float s;
	std::memcpy(&s, &bits, sizeof(s));
	return p * s;
}

// Saturation cubique : gain 1 près de 0, plateau à ±1 pour |x| >= 1.5. Pas de division.
inline float satCubic(float x) {
	if (x > 1.5f) return 1.f;
	if (x < -1.5f) return -1.f;
	return x - 0.14814815f * x * x * x;
}

// Limiteur d'entrée : transparent jusqu'à |x| = 1 (= 5 V), puis compression douce vers ±1.5.
inline float softLimit(float x) {
	float a = x < 0.f ? -x : x;
	if (a <= 1.f) return x;
	float t = a - 1.f;
	float y = 1.f + t / (1.f + 2.f * t);
	return x < 0.f ? -y : y;
}

// Gains à puissance constante pour t dans [0,1] : wet = sin(t*pi/2), dry = cos(t*pi/2)
inline void equalPowerGains(float t, float &wet, float &dry) {
	float x = t * 1.57079633f;
	float x2 = x * x;
	wet = x * (1.f + x2 * (-0.16666667f + x2 * (0.00833333f + x2 * (-0.00019841f + x2 * 0.0000027557f))));
	dry = 1.f + x2 * (-0.5f + x2 * (0.04166667f + x2 * (-0.00138889f + x2 * 0.0000248016f)));
}

// Générateur pseudo-aléatoire xorshift32, résultat dans [-1, 1)
struct XorShift {
	uint32_t s;
	explicit XorShift(uint32_t seed = 2463534242u) : s(seed) {}
	inline float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (float) (int32_t) s * (1.f / 2147483648.f);
	}
};

} // namespace brever
