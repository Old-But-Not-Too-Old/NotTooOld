#pragma once
#include <stdint.h>

namespace twin {

struct ComboState {
	uint16_t glitch;
	bool bit14;
	ComboState() : glitch(0), bit14(false) {}
};

static inline int16_t toI16(float x) {
	if (x > 32767.f)
		x = 32767.f;
	if (x < -32768.f)
		x = -32768.f;
	return (int16_t)(x >= 0.f ? x + 0.5f : x - 0.5f);
}

// Modes : 0 osc1, 1 ring, 2 min, 3 pong, 4 inlv, 5 and, 6 xor, 7 glitch.
// Le calcul glitch tourne en permanence (la source PULSE "glitch" l'utilise).
// bump = front montant du bit 14 de la sortie glitch.
static inline int16_t comboApply(int mode, int16_t a, int16_t b, ComboState& s, bool& bump) {
	uint16_t ua = (uint16_t)a, ub = (uint16_t)b;
	uint16_t g = (uint16_t)((ua & ub) | (s.glitch & (ua ^ ub)));
	bool b14 = (g & 0x4000u) != 0;
	bump = b14 && !s.bit14;
	s.bit14 = b14;
	s.glitch = g;
	switch (mode) {
		case 1: return (int16_t)(((int32_t)a * (int32_t)b) >> 15);
		case 2: return a < b ? a : b;
		case 3: return a > 0 ? a : (b < 0 ? b : (int16_t)0);
		case 4: return (int16_t)((uint16_t)((ua & 0xAAAAu) | (ub & 0x5555u)));
		case 5: return (int16_t)(ua & ub);
		case 6: return (int16_t)(ua ^ ub);
		case 7: return (int16_t)g;
		default: return a;
	}
}

} // namespace twin
