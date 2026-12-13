#pragma once
#include <cmath>

namespace twin {

// Pliage triangulaire (periode 4, identite sur [-1, 1]) avec ADAA du premier ordre.
struct Folder {
	float uPrev, fPrev;
	Folder() : uPrev(0.f), fPrev(0.f) {}

	static float fold(float u) {
		float m = std::fmod(u + 3.f, 4.f);
		if (m < 0.f)
			m += 4.f;
		return std::fabs(m - 2.f) - 1.f;
	}
	// Primitive de fold (periodique car la moyenne est nulle).
	static float fold1(float u) {
		float w = u + 1.f;
		float r = w - 4.f * std::floor(w * 0.25f) - 1.f; // [-1, 3)
		if (r < 1.f)
			return 0.5f * r * r;
		return 0.5f + 2.f * (r - 1.f) - 0.5f * (r * r - 1.f);
	}

	// x en volts (+-5), gain G. Retourne des volts (+-5).
	float process(float x, float G) {
		float u = (x * 0.2f) * G;
		float F = fold1(u);
		float y;
		float du = u - uPrev;
		if (std::fabs(du) > 1e-4f)
			y = (F - fPrev) / du;
		else
			y = fold(0.5f * (u + uPrev));
		uPrev = u;
		fPrev = F;
		return 5.f * y;
	}
};

} // namespace twin
