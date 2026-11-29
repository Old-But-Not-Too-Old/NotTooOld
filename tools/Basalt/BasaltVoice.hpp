#pragma once
// BasaltVoice.hpp - coeur DSP de "Basalt" (synthe percussif additif/FM, 6 partiels).
// Aucune dependance a Rack : testable seul. Aucune allocation, aucun std::sin/exp
// dans la boucle audio (Voice::process). Les exp2 sont appeles uniquement au control rate.

#include <cmath>

namespace BasaltDSP {

constexpr int   N         = 6;      // nombre de partiels
constexpr int   LUT_SIZE  = 2048;
constexpr float IDLE_ENV  = 1e-5f;  // en dessous : voix inactive (early-out)
constexpr float TWO_PI_D  = 6.283185307179586;
constexpr float LOG2_1000 = 9.965784f;   // 60 dB = ln(1000)/ln(2)

enum Mode { MODE_ADD = 0, MODE_FM = 1, MODE_METAL = 2 };

// ---------------------------------------------------------------- Sine LUT
inline float sineLUT[LUT_SIZE + 2];
inline bool  lutReady = false;

// A appeler une fois (constructeur du Module), jamais dans process().
inline void initLUT() {
	if (lutReady) return;
	for (int i = 0; i < LUT_SIZE + 2; i++)
		sineLUT[i] = (float) std::sin(TWO_PI_D * i / LUT_SIZE);
	lutReady = true;
}

// Phase en CYCLES (1.0 = un tour). Accepte les phases legerement negatives
// (> -16) grace a l'offset, ce qui evite floorf().
inline float sinCycles(float ph) {
	float x = ph + 16.f;
	x -= (float) (int) x;                 // [0,1)
	float f = x * (float) LUT_SIZE;
	int   i = (int) f;
	float fr = f - (float) i;
	return sineLUT[i] + (sineLUT[i + 1] - sineLUT[i]) * fr;
}

// ------------------------------------------------------- Tables de ratios
constexpr float R_UNISON[N] = {1.f, 1.004f, 0.996f, 1.008f, 0.992f, 1.012f};
constexpr float R_HARM[N]   = {1.f, 2.f, 3.f, 4.f, 5.f, 6.f};
constexpr float R_INH[3][N] = {
	{1.f, 1.593f, 2.136f, 2.296f, 2.653f, 2.918f},   // ADD   : modes de membrane
	{1.f, 1.414f, 2.f,    2.756f, 3.f,    4.2f},     // FM    : "liquide"
	{1.f, 1.447f, 1.935f, 2.600f, 3.157f, 4.093f},   // METAL : cloche/cymbale
};
constexpr float HI_DECAY_RATE[3] = {0.35f, 0.5f, 0.9f}; // les aigus meurent plus vite
constexpr float IDX_SCALE[3]     = {0.12f, 2.0f, 3.0f}; // indice FM max (en cycles)

// ----------------------------------------------------- Reglages utilisateur
struct Settings {            // valeurs deja combinees knob + CV
	float freqHz = 50.f;
	float spread = 0.5f;     // 0..1
	float tone   = 0.5f;     // 0..1
	float shape  = 0.f;      // 0..1
	float punch  = 0.5f;     // 0..1
	float decay  = 0.4f;     // 0..1
	float fold   = 0.f;      // 0..1
	int   mode   = MODE_ADD;
};

// ------------------------------------------------- Valeurs control-rate
struct Control {
	float f0 = 50.f;
	float idx = 0.f;
	float fold = 0.f;                // gain de fold additionnel
	float weight[N] = {};
	float ratio[N] = {1, 2, 3, 4, 5, 6};
	float envCoeff[N] = {};
	float pitchCoeff = 0.f;
	float sweep = 0.f;
	float atkInc = 1.f;
	int   mode = 0;
};

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Appel a ~1.5 kHz (tous les 32 echantillons). Les exp2 ici sont negligeables.
inline void makeControl(const Settings& s, float sr, Control& c) {
	const int m = s.mode;
	c.mode = m;
	c.f0 = s.freqHz;

	// Ratios : unison -> harmonique -> inharmonique (selon le mode)
	for (int i = 0; i < N; i++) {
		c.ratio[i] = (s.spread < 0.5f)
			? lerpf(R_UNISON[i], R_HARM[i], s.spread * 2.f)
			: lerpf(R_HARM[i], R_INH[m][i], (s.spread - 0.5f) * 2.f);
	}

	// Poids des partiels (TONE ouvre progressivement les partiels 2..6)
	const float x = s.tone * 5.f;
	const float nyq = 0.45f * sr;
	const float nyqW = 0.1f * sr;
	float w[N];
	float sumUp = 0.f;
	w[0] = 1.f;
	for (int i = 1; i < N; i++) {
		w[i] = clamp01(x - (float) (i - 1)) / (1.f + 0.35f * (float) i);
		sumUp += w[i];
	}
	const float norm = 1.f / (1.f + 0.8f * sumUp);
	for (int i = 0; i < N; i++) {
		// fade des partiels qui approchent Nyquist (anti-repliement gratuit)
		float fade = clamp01((nyq - c.f0 * c.ratio[i]) / nyqW);
		c.weight[i] = w[i] * norm * fade;
	}

	// Decay : 10 ms .. 3 s (temps a -60 dB), partiels aigus plus courts
	const float t60 = 0.01f * std::exp2(s.decay * 8.228819f);   // 300^x
	for (int i = 0; i < N; i++) {
		float t = t60 / (1.f + HI_DECAY_RATE[m] * (float) i);
		c.envCoeff[i] = std::exp2(-LOG2_1000 / (t * sr));
	}

	// Punch : sweep de pitch (jusqu'a x8 en frequence) + attaque d'amplitude
	c.sweep = s.punch * s.punch * 7.f;
	const float tp = 0.012f + 0.06f * s.punch;
	c.pitchCoeff = std::exp2(-LOG2_1000 / (tp * sr));
	c.atkInc = 1.f / ((0.0003f + (1.f - s.punch) * 0.0025f) * sr);

	// Shape = indice FM, attenue quand la fondamentale monte (anti-aliasing)
	float guard = clamp01((4000.f - c.f0) / 3000.f);
	c.idx = s.shape * s.shape * IDX_SCALE[m] * guard;

	c.fold = s.fold * 8.f;
}

// ------------------------------------------------------------------ Voice
struct Ramp {
	float cur = 0.f, inc = 0.f;
	void set(float target, float invN, bool snap) {
		if (snap) { cur = target; inc = 0.f; }
		else      { inc = (target - cur) * invN; }
	}
	float tick() { cur += inc; return cur; }
};

struct Voice {
	float ph[N]  = {};
	float env[N] = {};
	float pitchEnv = 0.f, atk = 1.f, fb = 0.f;

	// valeurs "en escalier" (mises a jour au control rate)
	float ratio[N] = {1, 2, 3, 4, 5, 6};
	float envCoeff[N] = {};
	float pitchCoeff = 0.f, sweep = 0.f, atkInc = 1.f;
	int   mode = 0;

	// valeurs interpolees lineairement entre deux control updates
	Ramp f0, idx, fold, weight[N];

	bool idle() const { return env[0] < IDLE_ENV; }

	void setControl(const Control& c, int controlDiv, bool snap) {
		const float invN = 1.f / (float) controlDiv;
		f0.set(c.f0, invN, snap);
		idx.set(c.idx, invN, snap);
		fold.set(c.fold, invN, snap);
		for (int i = 0; i < N; i++) {
			weight[i].set(c.weight[i], invN, snap);
			ratio[i] = c.ratio[i];
			envCoeff[i] = c.envCoeff[i];
		}
		pitchCoeff = c.pitchCoeff;
		sweep = c.sweep;
		atkInc = c.atkInc;
		mode = c.mode;
	}

	void trigger() {
		if (env[0] < 1e-3f) {          // voix silencieuse : reset propre des phases
			for (int i = 0; i < N; i++) ph[i] = 0.f;
			atk = 0.f;
			fb = 0.f;
		}                              // sinon retrigger sans discontinuite de phase
		for (int i = 0; i < N; i++) env[i] = 1.f;
		pitchEnv = 1.f;
	}

	// Retourne un signal borne a ~[-1, 1].
	float process(float dt) {
		if (env[0] < IDLE_ENV) return 0.f;     // early-out : tres gros gain CPU

		pitchEnv *= pitchCoeff;
		if (pitchEnv < 1e-6f) pitchEnv = 0.f;  // evite les denormaux
		if (atk < 1.f) { atk += atkInc; if (atk > 1.f) atk = 1.f; }

		const float fdt = f0.tick() * (1.f + sweep * pitchEnv) * dt;
		const float I   = idx.tick();

		// Cascade de modulation de phase : partiel 6 -> 5 -> ... -> 1.
		// Mode METAL : le partiel 1 (echantillon precedent) module le 6 (boucle).
		// En mode ADD, I est quasi nul : somme additive pure.
		float m = (mode == MODE_METAL) ? fb : 0.f;
		float sum = 0.f;
		for (int i = N - 1; i >= 0; --i) {
			float e = env[i] * envCoeff[i];
			if (e < 1e-10f) e = 0.f;
			env[i] = e;

			float inc = fdt * ratio[i];
			if (inc > 0.45f) inc = 0.45f;
			float p = ph[i] + inc;
			if (p >= 1.f) p -= 1.f;
			ph[i] = p;

			float s = sinCycles(p + I * m);
			sum += s * e * weight[i].tick();
			m = s * e;                 // profondeur de FM suit l'enveloppe du modulateur
		}
		fb = m;
		sum *= atk;

		// Wavefolder triangulaire arithmetique (pente 1 autour de 0, replis a +-1)
		float x = sum * (1.f + fold.tick());
		x = x > 24.f ? 24.f : (x < -24.f ? -24.f : x);
		float t = x * 0.25f + 0.25f + 8.f;          // +8 : reste positif pour (int)
		t -= (float) (int) (t + 0.5f);              // t - round(t)  -> [-0.5, 0.5]
		float y = 4.f * std::fabs(t) - 1.f;         // [-1, 1]

		// Soft-clip rationnel (approx. tanh), borne pour |z| <= 3
		float z = y * 1.5f;
		float o = z * (27.f + z * z) / (27.f + 9.f * z * z);
		return o * 1.077f;                          // ~ +-1 en crete
	}
};

} // namespace BasaltDSP
