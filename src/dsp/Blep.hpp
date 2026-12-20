// Anticrénelage des ondes linéaires par morceaux (C++11, sans dépendance à Rack).
// Utilisé par Duet et Ambre.
#pragma once

namespace nto {

// ---------------------------------------------------------------------------
// BLEP / BLAMP à 4 points (noyau B-spline cubique), deux échantillons de latence.
// Un événement à x échantillons avant l'échantillon courant n (x ∈ [0, 1)) corrige
// n−2, n−1, n et n+1 (τ = temps de l'échantillon − temps de l'événement ∈ [x−2, x+1]).
// Atténuation des repliements ≈ sinc⁴ (contre sinc² pour le PolyBLEP à 2 points).
// ---------------------------------------------------------------------------
struct Blep {
	// I(τ) = ∫ B-spline de −2 à τ, pour τ ≤ 0
	static float integ(float t) {
		if (t <= -2.f)
			return 0.f;
		if (t <= -1.f) {
			const float u = t + 2.f, u2 = u * u;
			return u2 * u2 * (1.f / 24.f);
		}
		const float t2 = t * t;
		return 1.f / 24.f + (4.f * t - 2.f * t2 * t - 0.75f * t2 * t2 + 2.75f) * (1.f / 6.f);
	}
	// J(τ) = ∫ I de −2 à τ, pour τ ≤ 0 (résidu de rampe, pair)
	static float integ2(float t) {
		if (t <= -2.f)
			return 0.f;
		if (t <= -1.f) {
			const float u = t + 2.f, u2 = u * u;
			return u2 * u2 * u * (1.f / 120.f);
		}
		const float t2 = t * t, t4 = t2 * t2;
		return 1.f / 120.f + 0.225f + t * (1.f / 24.f) + (2.f * t2 - 0.5f * t4 - 0.15f * t4 * t + 2.75f * t) * (1.f / 6.f);
	}
	static float stepRes(float t) { return t < 0.f ? integ(t) : -integ(-t); }
	static float rampRes(float t) { return integ2(t < 0.f ? t : -t); }

	float c[4] = {0.f, 0.f, 0.f, 0.f}; // corrections de n−2, n−1, n, n+1
	float y1 = 0.f, y2 = 0.f;          // valeurs naïves de n−1, n−2

	void step(float h, float x) { // saut de valeur h
		c[0] += h * stepRes(x - 2.f);
		c[1] += h * stepRes(x - 1.f);
		c[2] += h * stepRes(x);
		c[3] += h * stepRes(x + 1.f);
	}
	void ramp(float d, float x) { // saut de pente d (unités par échantillon)
		c[0] += d * rampRes(x - 2.f);
		c[1] += d * rampRes(x - 1.f);
		c[2] += d * rampRes(x);
		c[3] += d * rampRes(x + 1.f);
	}
	// y = valeur naïve de l'échantillon courant ; renvoie l'échantillon n−2 corrigé.
	float tick(float y) {
		const float o = y2 + c[0];
		y2 = y1;
		y1 = y;
		c[0] = c[1];
		c[1] = c[2];
		c[2] = c[3];
		c[3] = 0.f;
		return o;
	}
	void reset() {
		c[0] = c[1] = c[2] = c[3] = 0.f;
		y1 = y2 = 0.f;
	}
};

} // namespace nto
