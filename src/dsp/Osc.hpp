#pragma once
#include <cmath>
#include <stdint.h>
#include "Wavetables.hpp"

namespace twin {

enum SyncMode {
	SYNC_HARD = 0, SYNC_SOFT, SYNC_REV, SYNC_HOLD, SYNC_ONESHOT,
	SYNC_BUMP, SYNC_TWO_EQ_ONE, SYNC_ONE_EQ_TWO, SYNC_OFF
};

// Fraction de cycle (any float) -> phase uint32.
inline uint32_t cyc2u32(float x) {
	x -= std::floor(x);
	if (x >= 1.f)
		x = 0.f;
	return (uint32_t)((double)x * 4294967296.0);
}

struct XorShift {
	uint32_t s;
	XorShift() : s(2463534242u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
};

// Phase 32 bits, increment signe (FM through-zero par depassement naturel).
struct Osc {
	uint32_t phase;
	float dir;
	bool hold, running, wrapped;

	Osc() : phase(0), dir(1.f), hold(false), running(true), wrapped(false) {}

	void event(int mode, bool isOsc1) {
		switch (mode) {
			case SYNC_HARD:
			case SYNC_TWO_EQ_ONE:
			case SYNC_ONE_EQ_TWO:
				phase = 0;
				break;
			case SYNC_SOFT:
				if (phase < 0x40000000u)
					phase = 0;
				break;
			case SYNC_REV:
				dir = -dir;
				break;
			case SYNC_HOLD:
				hold = !hold;
				break;
			case SYNC_ONESHOT:
				phase = 0;
				running = true;
				break;
			case SYNC_BUMP:
				phase += isOsc1 ? 0x40000000u : 0x20000000u;
				break;
			default:
				break;
		}
	}

	// A appeler a chaque echantillon fs : remet a zero les etats propres aux autres modes.
	void housekeeping(int mode) {
		if (mode != SYNC_HOLD)
			hold = false;
		if (mode != SYNC_ONESHOT)
			running = true;
		if (mode != SYNC_REV)
			dir = 1.f;
	}

	// inc en cycles par echantillon fo (signe).
	void advance(double inc, bool oneshot) {
		wrapped = false;
		if (hold || !running)
			return;
		double v = inc * dir;
		if (v > 0.49)
			v = 0.49;
		if (v < -0.49)
			v = -0.49;
		int32_t d = (int32_t)(v * 4294967296.0);
		uint32_t old = phase;
		phase += (uint32_t)d;
		wrapped = (d > 0 && phase < old) || (d < 0 && phase > old);
		if (oneshot && wrapped) {
			phase = 0;
			running = false;
		}
	}
};

inline float readWave(const int16_t* w, uint32_t q) {
	uint32_t i = q >> 23;
	float fr = (float)(q & 0x7FFFFFu) * (1.f / 8388608.f);
	float a = (float)w[i], b = (float)w[i + 1];
	return a + (b - a) * fr;
}

// lg = log2(MULTI). shape dans [0,1]. Retourne une valeur a l'echelle int16.
// Le cycle lu est la concatenation de M ondes consecutives ; 4 lectures lineaires.
inline float readOsc(const Wavetables& T, int bank, int lvl, int lg, float shape, uint32_t pos) {
	int M = 1 << lg;
	float s = shape * (float)(8 - M);
	int i = (int)s;
	float fr = s - (float)i;
	uint32_t q = pos * (uint32_t)M;
	int k = lg ? (int)(pos >> (32 - lg)) : 0;
	int w0 = i + k, w1 = i + 1 + k;
	if (w0 > 7)
		w0 = 7;
	if (w1 > 7)
		w1 = 7;
	float a = readWave(T.t[bank][w0][lvl], q);
	float b = readWave(T.t[bank][w1][lvl], q);
	return a + (b - a) * fr;
}

// Niveau de mipmap : cap * M * (f / fo) < 0.45. Le mode LFO force le niveau 0.
inline int pickLevel(float cyc, int M, bool lfo) {
	if (lfo)
		return 0;
	static const float caps[3] = {128.f, 32.f, 8.f};
	cyc = std::fabs(cyc);
	for (int l = 0; l < 3; l++)
		if (caps[l] * (float)M * cyc < 0.45f)
			return l;
	return 3;
}

} // namespace twin
