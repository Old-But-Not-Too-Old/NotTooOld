// KickDsp.hpp — DSP du kick 4 moteurs, indépendant de VCV Rack (C++11, header-only).
// Portable Rack / MetaModule : aucune allocation dynamique dans le chemin audio.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace kick {

constexpr float PI = 3.14159265358979f;
constexpr float TWO_PI = 6.28318530717959f;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float wrap01(float p) { return p - std::floor(p); }
inline float flush(float x) { return std::fabs(x) < 1e-20f ? 0.f : x; }

// tanh rationnelle, exacte à ±1 pour |x| >= 3
inline float fastTanh(float x) {
	x = clampf(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

// Linéaire jusqu'à 0.6, puis compression douce vers 1.0
inline float softLimit(float x) {
	float a = std::fabs(x);
	if (a <= 0.6f)
		return x;
	float o = 0.6f + 0.4f * fastTanh((a - 0.6f) / 0.4f);
	return x < 0.f ? -o : o;
}

// ---------------------------------------------------------------- Tables
struct Tables {
	enum { SIZE = 2048, NUM_WAVES = 8, MAX_HARM = 16 };
	float sine[SIZE + 1];
	float wave[NUM_WAVES][SIZE + 1];

	static float sgn(int n) { return (((n - 1) / 2) & 1) ? -1.f : 1.f; }

	// Poids de l'harmonique n pour la forme d'onde k
	static float weight(int k, int n) {
		bool odd = (n & 1) != 0;
		float tri = odd ? sgn(n) / (float)(n * n) : 0.f;
		switch (k) {
			case 0: return n == 1 ? 1.f : 0.f;                            // sinus
			case 1: return tri;                                           // triangle
			case 2: return 0.7f * tri + (n <= 8 ? 0.15f / (float)n : 0.f); // triangle + un peu de dent de scie
			case 3: return n <= 8 ? 1.f / (float)n : 0.f;                 // dent de scie douce
			case 4: return n <= 12 ? 1.f / (float)n : 0.f;                // dent de scie
			case 5: return (odd && n <= 9) ? 1.f / (float)n : 0.f;        // carré adouci
			case 6: return (odd && n <= 13) ? 1.f / (float)n : 0.f;       // carré
			default: return (odd && n <= 15) ? 1.f / std::pow((float)n, 0.7f) : 0.f; // carré dur
		}
	}

	Tables() {
		for (int i = 0; i <= SIZE; i++)
			sine[i] = (float)std::sin(2.0 * 3.14159265358979323846 * (double)(i % SIZE) / (double)SIZE);
		for (int w = 0; w < NUM_WAVES; w++) {
			float peak = 0.f;
			for (int i = 0; i < SIZE; i++) {
				float s = 0.f;
				for (int n = 1; n <= MAX_HARM; n++) {
					float a = weight(w, n);
					if (a != 0.f)
						s += a * sine[(n * i) & (SIZE - 1)];
				}
				wave[w][i] = s;
				peak = std::max(peak, std::fabs(s));
			}
			float norm = peak > 0.f ? 1.f / peak : 1.f;
			for (int i = 0; i < SIZE; i++)
				wave[w][i] *= norm;
			wave[w][SIZE] = wave[w][0];
		}
	}

	static const Tables& get() {
		static Tables t;
		return t;
	}

	float readSine(float phase) const {
		float p = wrap01(phase) * (float)SIZE;
		int i = (int)p;
		float f = p - (float)i;
		i &= (SIZE - 1);
		return sine[i] + (sine[i + 1] - sine[i]) * f;
	}

	// pos in [0, NUM_WAVES-1]
	float readWave(float phase, float pos) const {
		pos = clampf(pos, 0.f, (float)(NUM_WAVES - 1) - 1e-4f);
		int w = (int)pos;
		float wf = pos - (float)w;
		float p = wrap01(phase) * (float)SIZE;
		int i = (int)p;
		float f = p - (float)i;
		i &= (SIZE - 1);
		const float* a = wave[w];
		const float* b = wave[w + 1];
		float va = a[i] + (a[i + 1] - a[i]) * f;
		float vb = b[i] + (b[i + 1] - b[i]) * f;
		return va + (vb - va) * wf;
	}
};

// ------------------------------------------------------------- Enveloppe
// Décroissance exponentielle : v *= c à chaque échantillon
struct Decay {
	float v = 0.f, c = 0.f;
	void setTau(float tau, float sr) { c = std::exp(-1.f / (std::max(tau, 1e-4f) * sr)); }
	void trigger() { v = 1.f; }
	float tick() {
		float o = v;
		v *= c;
		if (v < 1e-9f)
			v = 0.f;
		return o;
	}
};

// ---------------------------------------------------------------- Moteurs
struct EngineCtx {
	float freq = 50.f;       // fréquence instantanée (avec enveloppe de pitch)
	float finalFreq = 50.f;  // fréquence finale
	float pitchEnv = 0.f;    // 1 -> 0
	float attack = 0.5f;
	float tone = 0.5f;
	float vel = 0.667f;
	float sr = 48000.f;
	float invSr = 1.f / 48000.f;
	float tauMain = 0.036f;
};

struct Engine {
	virtual ~Engine() {}
	virtual void reset() = 0;
	virtual void trigger(float vel, float sr) = 0;
	virtual void updateControl(const EngineCtx&) {}
	virtual float process(const EngineCtx& c) = 0;
};

// 1) FM 2 opérateurs (modulation de phase)
struct FmEngine : Engine {
	float pc = 0.f, pm = 0.f;
	Decay idx;
	void reset() override { pc = pm = 0.f; idx.v = 0.f; }
	void trigger(float, float) override { pc = pm = 0.f; idx.v = 1.f; }
	void updateControl(const EngineCtx& c) override { idx.setTau(c.tauMain * 0.2f, c.sr); }
	float process(const EngineCtx& c) override {
		const Tables& T = Tables::get();
		static const float R[4] = {0.5f, 1.f, 1.5f, 2.f};
		float t4 = clampf(c.tone, 0.f, 1.f) * 3.999f;
		int q = (int)t4;
		float frac = t4 - (float)q;
		float resid = 0.05f + 0.2f * frac;
		float depth = resid + (1.f - resid) * idx.tick();
		float I = (0.5f + 4.f * c.attack) * (0.5f + 0.5f * c.vel) * depth;
		pm += c.freq * R[q] * c.invSr;
		if (pm >= 1.f) pm -= 1.f;
		pc += c.freq * c.invSr;
		if (pc >= 1.f) pc -= 1.f;
		float m = T.readSine(pm);
		return T.readSine(pc + I * m * (1.f / TWO_PI));
	}
};

// 2) Wavetable intégrée (8 formes d'onde générées au chargement)
struct WavetableEngine : Engine {
	float ph = 0.f;
	void reset() override { ph = 0.f; }
	void trigger(float, float) override { ph = 0.f; }
	float process(const EngineCtx& c) override {
		const Tables& T = Tables::get();
		ph += c.freq * c.invSr;
		if (ph >= 1.f) ph -= 1.f;
		float pos = c.tone * 7.f + c.attack * c.pitchEnv * 1.5f;
		return T.readWave(ph, pos);
	}
};

// 3) Résonateur "808" : sinus à rétroaction + saturation interne
struct Res808Engine : Engine {
	float ph = 0.f, prev = 0.f;
	void reset() override { ph = prev = 0.f; }
	void trigger(float, float) override { ph = prev = 0.f; }
	float process(const EngineCtx& c) override {
		const Tables& T = Tables::get();
		ph += c.freq * c.invSr;
		if (ph >= 1.f) ph -= 1.f;
		float y = T.readSine(ph + 0.35f * c.tone * prev);
		prev = y;
		float g = 1.f + 2.f * c.tone;
		return fastTanh(g * y) / fastTanh(g);
	}
};

// 4) Hybride : corps sinusoïdal + transient (bruit passe-bande + burst sinus)
struct HybridEngine : Engine {
	float ph = 0.f, pb = 0.f;
	uint32_t rng = 0x2F6E2B1u;
	float ic1 = 0.f, ic2 = 0.f;
	float k = 0.667f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	Decay tEnv, bEnv;

	void reset() override { ph = pb = 0.f; ic1 = ic2 = 0.f; tEnv.v = bEnv.v = 0.f; }
	void trigger(float, float) override { reset(); rng = 0x2F6E2B1u; tEnv.v = 1.f; bEnv.v = 1.f; }
	void updateControl(const EngineCtx& c) override {
		float fc = std::min(500.f * std::pow(16.f, clampf(c.tone, 0.f, 1.f)), 0.4f * c.sr);
		float g = std::tan(PI * fc * c.invSr);
		k = 1.f / 1.5f;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
		tEnv.setTau(0.008f, c.sr);
		bEnv.setTau(0.005f, c.sr);
	}
	float noise() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (float)(int32_t)rng * (1.f / 2147483648.f);
	}
	float process(const EngineCtx& c) override {
		const Tables& T = Tables::get();
		ph += c.freq * c.invSr;
		if (ph >= 1.f) ph -= 1.f;
		pb += c.freq * 2.5f * c.invSr;
		if (pb >= 1.f) pb -= 1.f;
		float body = T.readSine(ph);
		float burst = T.readSine(pb);
		// SVF TPT (Simper), sortie passe-bande à gain unitaire au centre
		float v3 = noise() - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		float tr = 1.2f * (k * v1) * tEnv.tick() + 0.5f * burst * bEnv.tick();
		return 0.8f * (body + c.attack * tr);
	}
};

// ------------------------------------------------------------------ Voix
struct KickParams {
	float freq = 50.f;      // Hz (déjà avec V/Oct et CV)
	float length = 0.25f;   // secondes
	float sustain = 0.4f;   // 0..1
	float attack = 0.5f;    // 0..1
	float tone = 0.5f;      // 0..1
	float vel = 0.667f;     // 0..1 (Accent)
	float ampScale = 1.f;   // 0.6..1.2
	int model = 0;          // 0..3
};

struct KickVoice {
	FmEngine fm;
	WavetableEngine wt;
	Res808Engine res;
	HybridEngine hyb;
	Engine* engines[4];
	EngineCtx ctx;
	Decay ampFast, ampSlow, pitchEnv;
	int model = 0, prevModel = 0;
	float fade = 1.f, fadeInc = 0.003f;
	float ramp = 1.f, rampInc = 0.02f, carry = 0.f, lastOut = 0.f;
	float sustain = 0.4f, ampScale = 1.f, pitchRatio = 6.f;
	bool active = false;

	KickVoice() {
		engines[0] = &fm;
		engines[1] = &wt;
		engines[2] = &res;
		engines[3] = &hyb;
		Tables::get(); // construit les tables hors du chemin audio
	}
	KickVoice(const KickVoice&) = delete;
	KickVoice& operator=(const KickVoice&) = delete;

	void setSampleRate(float sr) {
		ctx.sr = sr;
		ctx.invSr = 1.f / sr;
		fadeInc = 1.f / (0.007f * sr);   // fondu entre moteurs : 7 ms
		rampInc = 1.f / (0.001f * sr);   // anti-clic au retrigger : 1 ms
	}

	void setParams(const KickParams& p) {
		int m = (int)clampf((float)p.model, 0.f, 3.f);
		if (m != model) {
			if (active) {
				prevModel = model;
				model = m;
				fade = 0.f;
			} else {
				model = m;
				fade = 1.f;
			}
			engines[m]->reset();
		}
		ctx.finalFreq = p.freq;
		ctx.attack = p.attack;
		ctx.tone = p.tone;
		ctx.vel = p.vel;
		float length = std::max(p.length, 0.01f);
		ctx.tauMain = length / 6.9078f;   // -60 dB au bout de "length"
		ampFast.setTau(ctx.tauMain * 0.3f, ctx.sr);
		ampSlow.setTau(ctx.tauMain, ctx.sr);
		pitchEnv.setTau(clampf(length * 0.06f, 0.005f, 0.05f), ctx.sr);
		sustain = p.sustain;
		ampScale = p.ampScale;
		pitchRatio = 4.f + 4.f * p.attack;
		engines[model]->updateControl(ctx);
		if (fade < 1.f)
			engines[prevModel]->updateControl(ctx);
	}

	void trigger() {
		if (active && std::fabs(lastOut) > 1e-3f) {
			carry = lastOut;   // continuité : on fond depuis la valeur courante
			ramp = 0.f;
		} else {
			carry = 0.f;
			ramp = 1.f;
		}
		ampFast.trigger();
		ampSlow.trigger();
		pitchEnv.trigger();
		fade = 1.f;
		engines[model]->trigger(ctx.vel, ctx.sr);
		active = true;
	}

	float process() {
		if (!active)
			return 0.f;
		float amp = lerpf(ampFast.tick(), ampSlow.tick(), sustain);
		float pe = pitchEnv.tick();
		ctx.pitchEnv = pe;
		ctx.freq = ctx.finalFreq * (1.f + (pitchRatio - 1.f) * pe);
		float y;
		if (fade < 1.f) {
			float o = engines[prevModel]->process(ctx);
			float n = engines[model]->process(ctx);
			y = lerpf(o, n, fade);
			fade = std::min(1.f, fade + fadeInc);
		}
		else {
			y = engines[model]->process(ctx);
		}
		y *= amp * ampScale;
		if (ramp < 1.f) {
			ramp = std::min(1.f, ramp + rampInc);
			y = y * ramp + carry * (1.f - ramp);
		}
		lastOut = y;
		if (amp < 1e-4f && ramp >= 1.f) {
			active = false;
			lastOut = 0.f;
		}
		return y;
	}
};

// ------------------------------------------------- Chaîne de sortie complète
// Voix -> Drive -> filtre DC -> largeur stéréo (mono < 120 Hz) -> Level -> limiteur
struct KickProcessor {
	KickVoice voice;
	float sr = 48000.f;
	float drive = 0.f, level = 0.8f;
	float dcR = 0.9987f, dcX1 = 0.f, dcY1 = 0.f;
	float lpA = 0.015f, lp1 = 0.f, lp2 = 0.f;
	float dly[256];
	int wi = 0, dlen = 57;

	KickProcessor() {
		std::fill(dly, dly + 256, 0.f);
		setSampleRate(48000.f);
	}

	void setSampleRate(float s) {
		sr = s;
		voice.setSampleRate(s);
		dcR = 1.f - TWO_PI * 10.f / s;
		lpA = 1.f - std::exp(-TWO_PI * 120.f / s);
		dlen = std::min(255, std::max(1, (int)(0.0012f * s)));
	}

	void setParams(const KickParams& p, float driveAmt, float levelAmt) {
		voice.setParams(p);
		drive = clampf(driveAmt, 0.f, 1.f);
		level = clampf(levelAmt, 0.f, 1.f);
	}

	void trigger() { voice.trigger(); }

	// Sorties normalisées (±1 max). Le module multiplie par 5 V.
	void process(float& outL, float& outR) {
		float x = voice.process();

		if (drive > 0.f) {
			float g = 1.f + 7.f * drive;
			float wet = fastTanh(g * x) / fastTanh(g);
			float m = std::min(1.f, drive * 8.f);
			x = x + (wet - x) * m;
		}

		float y = x - dcX1 + dcR * dcY1;   // bloqueur de continu
		dcX1 = x;
		dcY1 = flush(y);
		x = y;

		lp1 += lpA * (x - lp1);
		lp2 += lpA * (lp1 - lp2);
		lp1 = flush(lp1);
		lp2 = flush(lp2);
		float high = x - lp2;
		dly[wi] = high;
		float dh = dly[(wi - dlen) & 255];
		wi = (wi + 1) & 255;

		float gain = level * 1.25f;
		outL = softLimit(x * gain);
		outR = softLimit((lp2 + dh) * gain);
	}
};

} // namespace kick
