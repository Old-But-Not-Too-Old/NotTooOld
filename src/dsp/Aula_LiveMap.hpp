// AULA Live - traduction des 6 reglages de facade en aula::Controls.
// Le parametre Color regroupe les reglages de couleur retires de la facade.
// Independant de VCV Rack (partage par le module et les tests).
#pragma once
#include "AulaEngine.hpp"
#include "Aula_ParamMap.hpp"

namespace aula {

enum LiveMode { LIVE_ROOM = 0, LIVE_HALL, LIVE_PLATE, LIVE_AMBIENT, NUM_LIVE_MODES };

static const int kLiveToEngineMode[NUM_LIVE_MODES] = {MODE_ROOM, MODE_HALL, MODE_PLATE_BRIGHT, MODE_AMBIENT};
static const char* const kLiveModeNames[NUM_LIVE_MODES] = {"Room", "Hall", "Plate", "Ambient"};

// Reglages fixes par mode (non exposes en facade).
struct LiveModeVoicing {
	float earlySize, earlyLate, modRate, crossover;
};
static const LiveModeVoicing kLiveVoicing[NUM_LIVE_MODES] = {
    {0.45f, 0.40f, 0.60f, 900.f},  // Room : precoces marquees
    {0.60f, 0.60f, 0.45f, 700.f},  // Hall
    {0.50f, 0.85f, 0.70f, 1200.f}, // Plate : presque pas de precoces
    {0.70f, 0.80f, 0.25f, 600.f},  // Ambient : modulation lente
};

// Valeurs de Color : -1 (chaud), 0 (neutre = defauts d'AULA), +1 (clair).
struct ColorPoint {
	float warm, neutral, bright;
	bool logScale; // interpolation logarithmique (frequences, multiplicateurs)
};
static const ColorPoint kColorHighCut = {3500.f, 12000.f, 20000.f, true};
static const ColorPoint kColorHighDamp = {0.85f, 0.40f, 0.05f, false};
static const ColorPoint kColorBassMult = {1.65f, 1.0f, 0.7f, true};
static const ColorPoint kColorLowCut = {30.f, 80.f, 220.f, true};
static const ColorPoint kColorDiffusion = {0.85f, 0.70f, 0.60f, false};
static const ColorPoint kColorModDepth = {0.15f, 0.25f, 0.40f, false};
static const ColorPoint kColorWidth = {0.80f, 1.00f, 1.40f, false};
static const float kColorTrimWarmDb = 4.4f;
static const float kColorTrimBrightDb = 2.2f;

inline float colorValue(const ColorPoint& p, float color) {
	color = clampf(color, -1.f, 1.f);
	float a = p.neutral;
	float b = (color < 0.f) ? p.warm : p.bright;
	float t = std::fabs(color);
	if (p.logScale)
		return a * fastExp2(t * std::log2(b / a));
	return a + (b - a) * t;
}

struct LiveFront {
	int mode = LIVE_ROOM;
	float mix = 0.35f;        // 0..1
	float decay = 1.8f;       // s
	float size = 0.5f;        // 0..1
	float predelayMs = 10.f;  // ms
	float color = 0.f;        // -1..1
	bool freeze = false;
	int quality = QUALITY_ECO;
};

inline Controls liveToControls(const LiveFront& f) {
	int m = f.mode < 0 ? 0 : (f.mode >= NUM_LIVE_MODES ? NUM_LIVE_MODES - 1 : f.mode);
	const LiveModeVoicing& v = kLiveVoicing[m];
	Controls c;
	c.mode = kLiveToEngineMode[m];
	c.quality = f.quality;
	c.mix = f.mix;
	c.decay = f.decay;
	c.size = f.size;
	c.predelayMs = f.predelayMs;
	c.freeze = f.freeze;
	c.earlySize = v.earlySize;
	c.earlyLate = v.earlyLate;
	c.modRate = v.modRate;
	c.crossover = v.crossover;
	c.highCut = colorValue(kColorHighCut, f.color);
	c.highDamp = colorValue(kColorHighDamp, f.color);
	c.bassMult = colorValue(kColorBassMult, f.color);
	c.lowCut = colorValue(kColorLowCut, f.color);
	c.diffusion = colorValue(kColorDiffusion, f.color);
	c.modDepth = colorValue(kColorModDepth, f.color);
	c.width = colorValue(kColorWidth, f.color);
	// Compensation de niveau : sans elle, le reglage chaud sonne ~4.5 dB plus bas
	// et le reglage clair ~2 dB plus haut. Valeurs reajustees (x1.17 / x1.05) quand
	// les extremes de Color ont ete elargis, d apres la variation mesuree bruit blanc + rose.
	float col = clampf(f.color, -1.f, 1.f);
	float trimDb = (col < 0.f) ? -col * kColorTrimWarmDb : -col * kColorTrimBrightDb;
	c.wetTrim = fastExp2(trimDb * 0.16609640f); // 10^(dB/20)
	return c;
}

} // namespace aula
