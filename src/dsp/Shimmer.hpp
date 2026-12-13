// BREVER - décaleur de hauteur +1 octave (double lecture en dent de scie, fenêtre triangulaire)
#pragma once
#include "DelayLine.hpp"

namespace brever {

class OctaveShifter {
public:
	void init(float sampleRate) {
		W = (float) (uint32_t) (0.060f * sampleRate);
		dl.init((uint32_t) W + 8);
		p = 0.f;
	}
	void reset() {
		dl.clear();
		p = 0.f;
	}
	// À appeler AVANT write() pour chaque échantillon
	inline float tap() {
		p += 1.f / W;
		if (p >= 1.f)
			p -= 1.f;
		float q = p + 0.5f;
		if (q >= 1.f)
			q -= 1.f;
		// Retard qui diminue de 1 échantillon par échantillon => lecture à vitesse x2 => +1 octave
		float d1 = 1.f + W * (1.f - p);
		float d2 = 1.f + W * (1.f - q);
		float g1 = p < 0.5f ? 2.f * p : 2.f - 2.f * p;
		float g2 = q < 0.5f ? 2.f * q : 2.f - 2.f * q;
		return g1 * dl.read(d1) + g2 * dl.read(d2);
	}
	inline void write(float x) {
		dl.write(x);
	}

private:
	DelayLine dl;
	float W = 2880.f;
	float p = 0.f;
};

} // namespace brever
