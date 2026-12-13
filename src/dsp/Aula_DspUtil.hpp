// AULA - utilitaires DSP sans dependance a VCV Rack.
// Tout est en float 32 bits (cible Cortex-A7 du MetaModule).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace aula {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline float lerpf(float a, float b, float t) {
	return a + (b - a) * t;
}

// 2^x rapide (erreur relative < 1e-4), sans appel a la libm.
inline float fastExp2(float x) {
	x = clampf(x, -126.f, 126.f);
	float fi = std::floor(x);
	float f = x - fi;
	float p = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
	int32_t e = (int32_t)fi + 127;
	uint32_t bits = (uint32_t)e << 23;
	float scale;
	std::memcpy(&scale, &bits, sizeof(scale));
	return p * scale;
}

// Gain par passage pour obtenir un RT60 donne : 10^(-3 * len / (T * fs)).
inline float rt60Gain(float lenSamples, float t60, float fs) {
	return fastExp2(-9.96578428f * lenSamples / (std::max(t60, 0.01f) * fs));
}

// tanh rationnel (exact a +/-3 pres, sature au-dela).
inline float tanhApprox(float x) {
	x = clampf(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

// Lineaire jusqu'a +/-1, puis saturation douce vers +/-2.
inline float softClip(float x) {
	float a = std::fabs(x);
	if (a <= 1.f)
		return x;
	float y = 1.f + tanhApprox(a - 1.f);
	return x < 0.f ? -y : y;
}

// Ligne a retard circulaire de taille puissance de 2 (masque, pas de modulo).
// Convention : lire AVANT d'ecrire ; read(d) rend l'echantillon ecrit il y a d pas.
struct DelayLine {
	std::vector<float> buf;
	uint32_t mask = 0;
	uint32_t w = 0;

	void allocate(size_t maxDelay) {
		size_t n = 1;
		while (n < maxDelay + 8)
			n <<= 1;
		buf.assign(n, 0.f);
		mask = (uint32_t)(n - 1);
		w = 0;
	}
	size_t size() const {
		return buf.size();
	}
	float maxDelay() const {
		return (float)buf.size() - 6.f;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
	}
	inline void write(float x) {
		buf[w] = x;
		w = (w + 1) & mask;
	}
	inline float readInt(uint32_t d) const {
		return buf[(w - d) & mask];
	}
	inline float readLin(float d) const {
		uint32_t i = (uint32_t)d;
		float f = d - (float)i;
		float a = buf[(w - i) & mask];
		float b = buf[(w - i - 1) & mask];
		return a + (b - a) * f;
	}
	// Hermite 4 points ; d doit etre >= 2.
	inline float readHermite(float d) const {
		uint32_t i = (uint32_t)d;
		float f = d - (float)i;
		float x0 = buf[(w - i + 1) & mask];
		float x1 = buf[(w - i) & mask];
		float x2 = buf[(w - i - 1) & mask];
		float x3 = buf[(w - i - 2) & mask];
		float c1 = 0.5f * (x2 - x0);
		float c2 = x0 - 2.5f * x1 + 2.f * x2 - 0.5f * x3;
		float c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
		return ((c3 * f + c2) * f + c1) * f + x1;
	}
};

// Passe-tout de Schroeder (forme treillis) : H = (z^-D - g) / (1 - g z^-D).
struct Allpass {
	DelayLine d;

	inline float processInt(float x, uint32_t len, float g) {
		float v = d.readInt(len);
		float w = x + g * v;
		d.write(w);
		return v - g * w;
	}
	inline float processLin(float x, float len, float g) {
		float v = d.readLin(len);
		float w = x + g * v;
		d.write(w);
		return v - g * w;
	}
	inline float processHermite(float x, float len, float g) {
		float v = d.readHermite(len);
		float w = x + g * v;
		d.write(w);
		return v - g * w;
	}
};

// Filtre d'etat TPT (Cytomic), 12 dB/oct, Q = 0,707.
struct Svf {
	float a1 = 1.f, a2 = 0.f, a3 = 0.f;
	float ic1 = 0.f, ic2 = 0.f;
	static constexpr float k = 1.41421356f;

	void setCutoff(float fc, float fs) {
		fc = clampf(fc, 5.f, 0.45f * fs);
		float g = std::tan(kPi * fc / fs);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void reset() {
		ic1 = ic2 = 0.f;
	}
	inline void tick(float v0, float& low, float& high) {
		float v3 = v0 - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		low = v2;
		high = v0 - k * v1 - v2;
	}
	inline float lowpass(float x) {
		float l, h;
		tick(x, l, h);
		return l;
	}
	inline float highpass(float x) {
		float l, h;
		tick(x, l, h);
		return h;
	}
};

// Bloqueur de DC du premier ordre.
struct DcBlock {
	float r = 0.999f, x1 = 0.f, y1 = 0.f;
	void setCutoff(float fc, float fs) {
		r = 1.f - 2.f * kPi * fc / fs;
	}
	void reset() {
		x1 = y1 = 0.f;
	}
	inline float process(float x) {
		float y = x - x1 + r * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

// Generateur pseudo-aleatoire xorshift32 (deterministe, sans allocation).
struct Rng {
	uint32_t s = 0x12345678u;
	inline uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	// Uniforme dans [-1, 1).
	inline float bipolar() {
		return (float)(next() >> 8) * (2.f / 16777216.f) - 1.f;
	}
};

// Rampe lineaire par echantillon vers une cible fixee a chaque bloc.
struct Ramp {
	float value = 0.f, inc = 0.f;
	void setTarget(float target, int blockSize) {
		// Cible atteinte : on se cale exactement dessus (longueurs entieres
		// en freeze = boucle sans perte).
		if (std::fabs(target - value) < 1e-3f) {
			value = target;
			inc = 0.f;
			return;
		}
		inc = (target - value) / (float)blockSize;
	}
	void snap(float v) {
		value = v;
		inc = 0.f;
	}
	inline float tick() {
		value += inc;
		return value;
	}
};

} // namespace aula
