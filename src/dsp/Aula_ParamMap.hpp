// AULA - courbes des parametres (valeur normalisee 0..1 <-> unite physique).
// Partage par le module Rack, le build MetaModule et les tests.
#pragma once
#include <cmath>
#include "Aula_DspUtil.hpp"

namespace aula {

enum CurveKind { CURVE_LIN, CURVE_EXP, CURVE_QUAD };

struct Curve {
	CurveKind kind;
	float lo, hi;
	float log2Ratio; // log2(hi / lo) pour CURVE_EXP, 0 sinon

	float map(float v) const {
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		switch (kind) {
			case CURVE_EXP: return lo * fastExp2(v * log2Ratio);
			case CURVE_QUAD: return lo + (hi - lo) * v * v;
			default: return lo + (hi - lo) * v;
		}
	}
	float unmap(float x) const {
		float v;
		switch (kind) {
			case CURVE_EXP: v = std::log(x / lo) / std::log(hi / lo); break;
			case CURVE_QUAD: v = std::sqrt(std::fmax((x - lo) / (hi - lo), 0.f)); break;
			default: v = (x - lo) / (hi - lo); break;
		}
		return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	}
};

// Parametres continus, dans l'ordre des jacks CV du panneau.
enum ContinuousParam {
	P_MIX = 0,
	P_DECAY,
	P_SIZE,
	P_PREDELAY,
	P_EARLY_SIZE,
	P_EARLY_LATE,
	P_DIFFUSION,
	P_MOD_RATE,
	P_MOD_DEPTH,
	P_WIDTH,
	P_LOW_CUT,
	P_HIGH_CUT,
	P_BASS_MULT,
	P_HIGH_DAMP,
	P_CROSSOVER,
	NUM_CONTINUOUS
};

struct ParamSpec {
	const char* name;
	const char* unit;
	Curve curve;
	float displayMul; // ex. 100 pour afficher un pourcentage
	float defaultPhys; // valeur par defaut en unite physique (avant displayMul)
};

static const ParamSpec kParamSpecs[NUM_CONTINUOUS] = {
    {"Mix", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.35f},
    {"Decay", " s", {CURVE_EXP, 0.1f, 30.f, 8.22882f}, 1.f, 1.8f},
    {"Size", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.5f},
    {"Pre-delay", " ms", {CURVE_QUAD, 0.f, 500.f, 0.00000f}, 1.f, 10.f},
    {"Early size", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.5f},
    {"Early / Late", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.5f},
    {"Diffusion", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.7f},
    {"Mod rate", " Hz", {CURVE_EXP, 0.05f, 5.f, 6.64386f}, 1.f, 0.5f},
    {"Mod depth", "%", {CURVE_QUAD, 0.f, 1.f, 0.00000f}, 100.f, 0.25f},
    {"Width", "%", {CURVE_LIN, 0.f, 2.f, 0.00000f}, 100.f, 1.f},
    {"Low cut", " Hz", {CURVE_EXP, 20.f, 1000.f, 5.64386f}, 1.f, 80.f},
    {"High cut", " Hz", {CURVE_EXP, 1000.f, 20000.f, 4.32193f}, 1.f, 12000.f},
    {"Bass mult", "x", {CURVE_EXP, 0.5f, 2.f, 2.00000f}, 1.f, 1.f},
    {"High damp", "%", {CURVE_LIN, 0.f, 1.f, 0.00000f}, 100.f, 0.4f},
    {"Crossover", " Hz", {CURVE_EXP, 100.f, 8000.f, 6.32193f}, 1.f, 800.f},
};

// Divisions d'horloge du pre-delai synchronise, en temps (1 temps = 1 periode d'horloge).
static const int kNumDivisions = 10;
static const float kDivisionBeats[kNumDivisions] = {0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f,
                                                    0.75f, 1.f, 1.5f, 2.f, 4.f};
static const char* const kDivisionNames[kNumDivisions] = {"1/32", "1/16T", "1/16", "1/8T", "1/8",
                                                          "1/8.", "1/4", "1/4.", "1/2", "1/1"};

inline int divisionIndex(float v) {
	int i = (int)std::lround(v * (kNumDivisions - 1));
	return i < 0 ? 0 : (i >= kNumDivisions ? kNumDivisions - 1 : i);
}

} // namespace aula
