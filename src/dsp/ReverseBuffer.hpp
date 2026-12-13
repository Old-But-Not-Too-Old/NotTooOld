// BREVER - pré-délai + lecture inversée (deux têtes déphasées de 180°, fenêtre triangulaire)
#pragma once
#include "DelayLine.hpp"
#include <cmath>

namespace brever {

class PreDelayReverse {
public:
	void init(float sampleRate, float maxWindowSeconds) {
		maxWin = maxWindowSeconds * sampleRate;
		// La lecture inversée a besoin de 2*N échantillons d'historique (le retard croît de 2 par échantillon)
		rec.init((uint32_t) (2.f * maxWin) + 16);
		xfadeCoef = 1.f - std::exp(-1.f / (0.010f * sampleRate));
		p = 0.f;
		rm = 0.f;
	}
	void reset() {
		rec.clear();
		p = 0.f;
		rm = 0.f;
	}
	float maxWindowSamples() const {
		return maxWin;
	}

	// delaySamples dans [1, maxWin] ; winSamples dans [16, maxWin].
	// wrapped passe à true quand la tête 1 recommence sa fenêtre inversée.
	inline float process(float x, float delaySamples, float winSamples, bool reverse, bool &wrapped) {
		rm += ((reverse ? 1.f : 0.f) - rm) * xfadeCoef;
		if (!reverse && rm < 0.0005f)
			rm = 0.f;
		else if (reverse && rm > 0.9995f)
			rm = 1.f;

		float out = 0.f;
		if (rm < 1.f)
			out = (1.f - rm) * rec.read(delaySamples);
		if (rm > 0.f) {
			p += 1.f / winSamples;
			if (p >= 1.f) {
				p -= 1.f;
				wrapped = true;
			}
			float q = p + 0.5f;
			if (q >= 1.f)
				q -= 1.f;
			// Lecture à rebours : retard qui croît de 2 échantillons par échantillon
			float d1 = 1.f + 2.f * winSamples * p;
			float d2 = 1.f + 2.f * winSamples * q;
			float g1 = p < 0.5f ? 2.f * p : 2.f - 2.f * p;
			float g2 = q < 0.5f ? 2.f * q : 2.f - 2.f * q;
			out += rm * (g1 * rec.read(d1) + g2 * rec.read(d2));
		}
		rec.write(x);
		return out;
	}

private:
	DelayLine rec;
	float maxWin = 1.f;
	float xfadeCoef = 0.01f;
	float p = 0.f;  // phase de la tête 1 (la tête 2 est à p + 0.5)
	float rm = 0.f; // 0 = normal, 1 = reverse (fondu enchaîné ~10 ms)
};

} // namespace brever
