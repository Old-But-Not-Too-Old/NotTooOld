// Duet — moteur DSP (docs/Specs/Duet_Specs.md). C++11, sans dépendance à Rack, testable hors Rack
// (tests/Duet_test.cpp). Deux VCO identiques, un algorithme et un paramètre chacun.
//
// Anti-repliement des VCO : BLEP (sauts de valeur) et BLAMP (cassures de pente) polynomiaux à
// 4 points, placés au temps exact de chaque événement (passage de phase, reset de sync, inversion
// de sens). Les corrections touchent deux échantillons passés : les sorties VCO ont donc deux
// échantillons de latence (le bruit aussi, pour garder les deux sections alignées).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace duet {

static const int NUM_VCO = 20;
static const int OCT_MIN = -4, OCT_MAX = 4; // bouton OCT (crans)
static const int CTRL_DIV = 16;       // lecture des sélecteurs toutes les 16 échantillons
static const float C4_HZ = 261.62556f;
static const float OUT_LIMIT = 10.f;

enum VcoAlgo {
	V_SAWTRI, V_SINE, V_PULSE, V_QUAD, V_ADD_ODD, V_ADD_EVEN, V_ADD_ALL, V_UNI_SQR, V_UNI_SAW,
	V_CRUSH_SAW, V_CRUSH_SINE, V_SYNC_SQR, V_SYNC_PULSE, V_SYNC_SAW, V_SYNC_TRI, V_SYNC_SINE,
	V_RING, V_NOISE_LP, V_NOISE_BP, V_NOISE_RESO
};
enum SyncMode { SYNC_OFF = 0, SYNC_HARD = 1, SYNC_SOFT = 2 };
enum FmMode { FM_TZ, FM_LIN, FM_VCA };

inline const char* vcoName(int i) {
	static const char* const n[NUM_VCO] = {
		"Saw/Tri", "Sine", "Square/Pulse", "Quad saw", "Additive odd", "Additive even", "Additive all",
		"Unison square", "Unison saw", "Crush saw", "Crush sine", "Sync square", "Sync pulse", "Sync saw",
		"Sync tri", "Sync sine", "Ring", "Noise LP", "Noise BP", "Noise reso"};
	return (i >= 0 && i < NUM_VCO) ? n[i] : "";
}
// ---------------------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------------------
inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// sin(2πx), erreur < 2e-5 (≈ −94 dB), sans appel de bibliothèque.
inline float sin2pi(double xd) {
	float x = (float)(xd - std::floor(xd + 0.5)); // [-0.5, 0.5)
	if (x > 0.25f)
		x = 0.5f - x;
	else if (x < -0.25f)
		x = -0.5f - x;
	const float t = 6.28318531f * x, t2 = t * t;
	return t * (1.f + t2 * (-0.16666667f + t2 * (0.0083333333f + t2 * (-0.00019841270f + t2 * 2.7557319e-6f))));
}
inline float cos2pi(double x) {
	return sin2pi(x + 0.25);
}

// Générateur pseudo-aléatoire xorshift32.
struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 2463534242u) : s(seed ? seed : 1u) {}
	uint32_t nextU() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float bipolar() { // [-1, 1)
		return (float)(int32_t)nextU() * (1.f / 2147483648.f);
	}
	float unipolar() { // [0, 1)
		return (float)(nextU() >> 8) * (1.f / 16777216.f);
	}
};

// Lissage du premier ordre (constante de temps fixée à la construction / au changement de fs).
struct Smoother {
	float y = 0.f, a = 1.f;
	bool init = false;
	void setTime(float fs, float seconds) { a = 1.f - std::exp(-1.f / (seconds * fs)); }
	float process(float x) {
		if (!init) {
			y = x;
			init = true;
		}
		y += a * (x - y);
		return y;
	}
};

// Limiteur doux : transparent jusqu'à 8 V, plafonne à ±10 V.
inline float softLimit10(float v) {
	const float a = v < 0.f ? -v : v;
	if (a <= 8.f)
		return v;
	const float t = (a - 8.f) * 0.5f;
	const float y = 8.f + 2.f * t / (1.f + t);
	return v < 0.f ? -y : y;
}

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

// Formes d'onde linéaires par morceaux (+ sinus à distorsion de phase), en fonction de la phase [0, 1).
enum ShapeType { SH_SAW, SH_PULSE, SH_TRI, SH_PDSINE };
struct Shape {
	int type = SH_SAW;
	float w = 0.5f;

	float value(double p) const {
		switch (type) {
			case SH_SAW: return (float)(2.0 * p - 1.0);
			case SH_PULSE: return p < w ? 1.f : -1.f;
			case SH_TRI: return p < w ? (float)(-1.0 + 2.0 * p / w) : (float)(1.0 - 2.0 * (p - w) / (1.0 - w));
			default: return -cos2pi(pdPhase(p));
		}
	}
	// Dérivée par unité de phase.
	float slope(double p) const {
		switch (type) {
			case SH_SAW: return 2.f;
			case SH_PULSE: return 0.f;
			case SH_TRI: return p < w ? 2.f / w : -2.f / (1.f - w);
			default: {
				const float dphi = p < w ? 0.5f / w : 0.5f / (1.f - w);
				return 6.28318531f * dphi * sin2pi(pdPhase(p));
			}
		}
	}
	// Points de cassure : position c, saut de valeur H (droite − gauche), saut de pente S.
	int breaks(float* c, float* H, float* S) const {
		switch (type) {
			case SH_SAW: c[0] = 0.f; H[0] = -2.f; S[0] = 0.f; return 1;
			case SH_PULSE:
				c[0] = 0.f; H[0] = 2.f; S[0] = 0.f;
				c[1] = w; H[1] = -2.f; S[1] = 0.f;
				return 2;
			case SH_TRI: {
				const float a = 2.f / w, b = -2.f / (1.f - w);
				c[0] = 0.f; H[0] = 0.f; S[0] = a - b;
				c[1] = w; H[1] = 0.f; S[1] = b - a;
				return 2;
			}
			default: return 0; // pente continue (extrêmes aux cassures)
		}
	}
	double pdPhase(double p) const {
		return p < w ? 0.5 * p / w : 0.5 + 0.5 * (p - w) / (1.0 - w);
	}
};

// ---------------------------------------------------------------------------
// Paramètres, entrées, sorties
// ---------------------------------------------------------------------------
struct SectionParams {
	int algo;       // position du bouton, 0..19
	float param;    // 0..1
	float paramAtt; // -1..1
	int oct;        // OCT_MIN..OCT_MAX octaves
	float tune;     // -0,5..0,5 octave (continu)
	int sync;       // SyncMode
	SectionParams() : algo(0), param(0.5f), paramAtt(0.f), oct(0), tune(0.f), sync(0) {}
};

struct Params {
	SectionParams s[2];
	float fmAtt;
	int fmMode;
	Params() : fmAtt(0.f), fmMode(FM_TZ) {
		s[0].algo = V_SAWTRI;
		s[1].algo = V_SINE;
		s[1].oct = 1;
	}
};

struct Inputs {
	float voct[2], paramCv[2], algoCv[2];
	bool voctConn[2], paramConn[2];
	float fm, sync;
	bool fmConn, syncConn;
	Inputs() : fm(0.f), sync(0.f), fmConn(false), syncConn(false) {
		for (int i = 0; i < 2; i++) {
			voct[i] = paramCv[i] = algoCv[i] = 0.f;
			voctConn[i] = paramConn[i] = false;
		}
	}
};

struct Outputs {
	float out[2], sub, mix;
	bool syncEvent[2]; // pour les LED SYNC
	int playing[2];    // algorithme joué (bouton + CV)
	Outputs() : sub(0.f), mix(0.f) {
		for (int i = 0; i < 2; i++) {
			out[i] = 0.f;
			syncEvent[i] = false;
			playing[i] = 0;
		}
	}
};

// Constantes de niveau par algorithme : les ondes classiques gardent ±5 V crête (scie 2,9 V RMS,
// sinus 3,5 V RMS) ; les ondes carrées (5 V RMS à ±5 V) sont ramenées à ±3,5 V et le ring relevé,
// pour que tous les algorithmes tiennent dans 3,2 V RMS ± 2 dB à PARAM 50 %.
// Valeurs mesurées par tests/Duet_test.cpp (« -v » affiche le tableau).
static const float TARGET_RMS = 3.2f;
inline float vcoGain(int a) {
	static const float g[NUM_VCO] = {
		1.f, 1.f, 0.7f, 1.f, 1.f, 1.f, 1.f, 0.7f, 1.f, 1.f,  // Saw/Tri … Crush saw
		1.f, 0.7f, 0.7f, 1.f, 1.f, 1.f, 1.25f, 1.f, 1.f, 1.f}; // Crush sine … Noise reso
	return g[a];
}

// ---------------------------------------------------------------------------
// Une section (VCO)
// ---------------------------------------------------------------------------
struct Section {
	static const int MAXV = 5;
	enum Kind { K_PWL, K_ADD, K_RING, K_NOISE };

	float fs = 48000.f;
	uint32_t seedBase = 1u;

	// algorithme en cours, algorithme demandé, fondu
	int algo = 0;
	int wantAlgo = 0;
	float fade = 1.f, fadeStep = 0.f;
	int fadeState = 0; // -1 descente, +1 montée
	bool started = false;
	int algoOff = 0;   // décalage par ALGO CV (avec hystérésis)

	// VCO
	double ref = 0.0; // phase de référence (fréquence de la note) : SUB, maître du self-sync, sync d'OSC 2
	float refDir = 1.f;
	bool subHigh = false;
	double ph[MAXV];
	float dir[MAXV];
	float mul[MAXV], add[MAXV], vg[MAXV], offs[MAXV];
	float dts[MAXV];
	Shape shp[MAXV];
	int nv = 1;
	int kind = K_PWL;
	bool selfSync = false, selfSoft = false;
	int softCount = 0;
	float crushLevels = 0.f;
	float postGain = 1.f;
	float amp[14];
	float ringRatio = 1.f;
	float quadTable[33];
	int cAlgo = -1; // cache des réglages de setupVco
	float cP = -1.f, cDtb = 0.f;
	Blep blep, subBlep;
	// bruit (SVF de Simper)
	float ic1 = 0.f, ic2 = 0.f, svfG = 0.f, svfK = 1.f, fcLast = -1.f, noiseNorm = 1.f;
	Rng rng;

	// lissages
	Smoother smParam, smAtt, smPitch;
	float out = 0.f; // dernière sortie, en volts

	Section() {
		for (int i = 0; i < MAXV; i++) {
			ph[i] = 0.0;
			dir[i] = 1.f;
			mul[i] = 1.f;
			add[i] = 0.f;
			vg[i] = 1.f;
			offs[i] = 0.f;
			dts[i] = 0.f;
		}
		for (int i = 0; i < 14; i++)
			amp[i] = 0.f;
		buildQuadTable();
	}

	void setSampleRate(float sr) {
		fs = sr;
		fadeStep = 1.f / (0.0025f * fs);
		smParam.setTime(fs, 0.005f);
		smAtt.setTime(fs, 0.005f);
		smPitch.setTime(fs, 0.005f);
		fcLast = -1.f;
	}

	// Normalisation de Quad saw : RMS de la somme des 4 scies décalées, relatif à une scie seule.
	void buildQuadTable() {
		for (int s = 0; s <= 32; s++) {
			const double spread = s / 32.0;
			double num = 0.0, den = 0.0;
			for (int n = 1; n <= 64; n++) {
				double re = 0.0, im = 0.0;
				for (int k = 0; k < 4; k++) {
					const double a = 2.0 * 3.14159265358979 * n * k * 0.25 * spread;
					re += std::cos(a);
					im += std::sin(a);
				}
				num += (re * re + im * im) / 16.0 / ((double)n * n);
				den += 1.0 / ((double)n * n);
			}
			quadTable[s] = (float)std::sqrt(den / num);
		}
	}

	// Index d'algorithme joué : bouton + décalage CV (0,5 V par pas, hystérésis ±1/8 de pas), bouclé.
	void updateAlgoCv(float cv) {
		const float steps = cv * 2.f;
		const int r = (int)std::floor(steps + 0.5f);
		if (r != algoOff && std::fabs(steps - (float)algoOff) > 0.5f + 0.125f)
			algoOff = r;
	}
	static int wrap(int i, int n) {
		i %= n;
		return i < 0 ? i + n : i;
	}

	// ---- changement d'algorithme (fondu de 2 × 2,5 ms)
	void requestAlgo(int knob) {
		wantAlgo = wrap(knob + algoOff, NUM_VCO);
		if (started) {
			if (wantAlgo != algo && fadeState >= 0)
				fadeState = -1;
		}
		else { // premier échantillon : pas de fondu, on démarre directement sur l'algorithme demandé
			started = true;
			switchAlgo();
		}
	}
	void stepFade() {
		if (fadeState < 0) {
			fade -= fadeStep;
			if (fade <= 0.f) {
				fade = 0.f;
				switchAlgo();
				fadeState = 1;
			}
		}
		else if (fadeState > 0) {
			fade += fadeStep;
			if (fade >= 1.f) {
				fade = 1.f;
				fadeState = 0;
			}
			if (wantAlgo != algo)
				fadeState = -1;
		}
	}
	void switchAlgo() {
		algo = wantAlgo;
		cAlgo = -1;
		blep.reset();
		ic1 = ic2 = 0.f;
		softCount = 0;
		for (int k = 0; k < MAXV; k++) {
			dir[k] = 1.f;
			add[k] = 0.f;
			ph[k] = 0.0;
		}
		if (algo == V_UNI_SQR || algo == V_UNI_SAW)
			for (int k = 0; k < MAXV; k++)
				ph[k] = rng.unipolar();
		if (algo == V_QUAD)
			for (int k = 0; k < 4; k++)
				ph[k] = offs[k];
		refDir = 1.f;
	}

	// =====================================================================
	// VCO
	// =====================================================================

	// Réglage de l'algorithme pour le paramètre p (0..1) ; dtb = incrément de la note (cycles/échantillon, signé).
	void setupVco(float p, float dtb) {
		if (algo == cAlgo && p == cP && dtb == cDtb) {
			// réglages inchangés : seul l'incrément des voix est à refaire
			if (algo == V_QUAD)
				for (int k = 0; k < 4; k++)
					add[k] = 0.f;
			setDts(dtb);
			return;
		}
		cAlgo = algo;
		cP = p;
		cDtb = dtb;
		selfSync = selfSoft = false;
		crushLevels = 0.f;
		postGain = 1.f;
		const float adtb = std::fabs(dtb);
		switch (algo) {
			case V_SAWTRI: {
				kind = K_PWL;
				nv = 1;
				const float fw = 0.5f * (1.f - p); // largeur de la descente
				if (fw < 2.f * adtb || fw < 1e-4f)
					shp[0].type = SH_SAW;
				else {
					shp[0].type = SH_TRI;
					shp[0].w = 1.f - fw;
				}
				mul[0] = 1.f;
				vg[0] = 1.f;
				break;
			}
			case V_SINE:
			case V_CRUSH_SINE:
				kind = K_PWL;
				nv = 1;
				shp[0].type = SH_PDSINE;
				shp[0].w = algo == V_SINE ? 0.5f + 0.45f * (1.f - 2.f * p) : 0.5f;
				mul[0] = 1.f;
				vg[0] = 1.f;
				if (algo == V_CRUSH_SINE)
					crushLevels = std::floor(24.f - 21.f * p + 0.5f);
				break;
			case V_PULSE:
				kind = K_PWL;
				nv = 1;
				shp[0].type = SH_PULSE;
				shp[0].w = 0.5f - 0.45f * p;
				mul[0] = 1.f;
				vg[0] = 1.f;
				break;
			case V_CRUSH_SAW:
				kind = K_PWL;
				nv = 1;
				shp[0].type = SH_SAW;
				mul[0] = 1.f;
				vg[0] = 1.f;
				crushLevels = std::floor(24.f - 21.f * p + 0.5f);
				break;
			case V_QUAD: {
				kind = K_PWL;
				nv = 4;
				const float qi = p * 32.f;
				const int i0 = qi >= 32.f ? 31 : (int)qi;
				const float fr = qi - (float)i0;
				const float norm = quadTable[i0] + (quadTable[i0 + 1] - quadTable[i0]) * fr;
				for (int k = 0; k < 4; k++) {
					shp[k].type = SH_SAW;
					mul[k] = 1.f;
					vg[k] = 0.25f * norm;
					const float o = (float)k * 0.25f * p;
					add[k] = o - offs[k]; // glissement de phase vers le nouveau décalage
					offs[k] = o;
				}
				break;
			}
			case V_UNI_SQR:
			case V_UNI_SAW: {
				kind = K_PWL;
				const bool sq = algo == V_UNI_SQR;
				nv = sq ? 3 : 5;
				const float cents = 30.f * p * p;
				for (int k = 0; k < nv; k++) {
					const float pos = sq ? (float)(k - 1) : 0.5f * (float)(k - 2);
					shp[k].type = sq ? SH_PULSE : SH_SAW;
					shp[k].w = 0.5f;
					mul[k] = std::exp2(cents * pos / 1200.f);
					vg[k] = 1.f / std::sqrt((float)nv);
				}
				break;
			}
			case V_SYNC_SQR:
			case V_SYNC_PULSE:
			case V_SYNC_SAW:
			case V_SYNC_TRI:
			case V_SYNC_SINE: {
				kind = K_PWL;
				nv = 1;
				selfSync = true;
				selfSoft = algo == V_SYNC_TRI || algo == V_SYNC_SINE;
				static const int types[5] = {SH_PULSE, SH_PULSE, SH_SAW, SH_TRI, SH_PDSINE};
				shp[0].type = types[algo - V_SYNC_SQR];
				shp[0].w = algo == V_SYNC_PULSE ? 0.25f : 0.5f;
				mul[0] = std::exp2(3.f * p);
				vg[0] = 1.f;
				break;
			}
			case V_ADD_ODD:
			case V_ADD_EVEN:
			case V_ADD_ALL: {
				kind = K_ADD;
				for (int i = 0; i < 14; i++)
					amp[i] = 0.f;
				float sum2 = 0.f;
				for (int k = 0; k < 7; k++) {
					int n;
					if (algo == V_ADD_ODD)
						n = 2 * k + 1;
					else if (algo == V_ADD_EVEN)
						n = k == 0 ? 1 : 2 * k;
					else
						n = k + 1;
					float a = k == 0 ? 1.f : clampf(p * 6.f - (float)(k - 1), 0.f, 1.f);
					a /= (float)n;
					const float fn = (float)n * adtb; // anti-repliement : fondu entre 0,318 et 0,45 fs
					a *= clampf((0.45f - fn) / (0.45f - 0.318f), 0.f, 1.f);
					amp[n] = a;
					sum2 += a * a;
				}
				postGain = sum2 > 1e-12f ? 1.f / std::sqrt(sum2) : 0.f;
				break;
			}
			case V_RING:
				kind = K_RING;
				ringRatio = 0.5f * std::exp2(4.f * p);
				mul[0] = 1.f;
				mul[1] = ringRatio;
				break;
			default: { // bruits
				kind = K_NOISE;
				float fc = clampf(adtb * fs, 20.f, 0.45f * fs);
				float q;
				if (algo == V_NOISE_LP)
					q = 0.5f * std::exp2(6.6f * p);
				else if (algo == V_NOISE_BP) {
					const float bw = 4.f * std::pow(1.f / 48.f, p); // octaves
					q = 1.f / (2.f * std::sinh(0.34657359f * bw));
				}
				else
					q = 2.f * std::pow(250.f, p);
				svfK = 1.f / q;
				if (std::fabs(fc - fcLast) > 1e-3f * fc) {
					svfG = std::tan(3.14159265f * fc / fs);
					fcLast = fc;
				}
				// bande équivalente de bruit du SVF : LP ≈ π fc Q / 2, BP (gain crête 1) ≈ π fc / (2 Q)
				const float bwn = algo == V_NOISE_LP ? 3.14159265f * fc * q * 0.5f : 3.14159265f * fc / (2.f * q);
				const float rms = std::sqrt((1.f / 3.f) * bwn / (0.5f * fs)); // bruit uniforme : σ² = 1/3
				noiseNorm = 0.70710678f / std::max(rms, 0.001f);
				break;
			}
		}
		setDts(dtb);
	}

	void setDts(float dtb) {
		for (int k = 0; k < nv; k++)
			dts[k] = dtb * mul[k] * dir[k] + add[k];
		if (kind == K_RING || kind == K_ADD) {
			dts[0] = dtb * dir[0];
			dts[1] = dtb * mul[1] * dir[1];
		}
	}

	float voiceValue(int k) const { return shp[k].value(ph[k]); }

	float addValue(double p) const {
		const float s1 = sin2pi(p), c2 = 2.f * cos2pi(p);
		float sm = 0.f, s = s1, sum = 0.f;
		for (int n = 1; n <= 13; n++) {
			sum += amp[n] * s;
			const float sn = c2 * s - sm;
			sm = s;
			s = sn;
		}
		return sum * postGain;
	}
	float ringValue(double a, double b) const { return sin2pi(a) * sin2pi(b); }

	// Valeur naïve courante de l'algorithme (hors bruit).
	float naive() const {
		if (kind == K_ADD)
			return addValue(ph[0]);
		if (kind == K_RING)
			return ringValue(ph[0], ph[1]);
		float y = 0.f;
		for (int k = 0; k < nv; k++)
			y += vg[k] * voiceValue(k);
		return y;
	}

	// Avance la voix k de tFrom à tTo (temps restant avant la fin de l'échantillon), BLEP aux cassures.
	void advanceVoice(int k, float tFrom, float tTo) {
		const double dt = dts[k];
		const double d = dt * (double)(tFrom - tTo);
		const double p0 = ph[k], p1 = p0 + d;
		if (kind == K_PWL && d != 0.0) {
			float c[2], H[2], S[2];
			const int nb = shp[k].breaks(c, H, S);
			for (int b = 0; b < nb; b++) {
				// |d| < 0,5 : au plus un passage par cassure, en c ou c ± 1
				const double cb = (double)c[b];
				const double cc = d > 0.0 ? (cb > p0 ? cb : cb + 1.0) : (cb < p0 ? cb : cb - 1.0);
				const bool hit = d > 0.0 ? cc <= p1 : cc >= p1;
				if (hit) {
					const float x = tTo + (float)((p1 - cc) / dt);
					if (H[b] != 0.f)
						blep.step(vg[k] * H[b] * (d > 0.0 ? 1.f : -1.f), x);
					if (S[b] != 0.f)
						blep.ramp(vg[k] * S[b] * (float)dt, x);
				}
			}
		}
		ph[k] = wrap01(p1);
	}
	static double wrap01(double p) { // p ∈ (−1, 2)
		return p >= 1.0 ? p - 1.0 : (p < 0.0 ? p + 1.0 : p);
	}

	// Saut de la voix k vers la phase np et le sens nd, à x échantillons de la fin.
	void jumpVoice(int k, double np, float nd, float x, float dtb) {
		const float dtBefore = dts[k];
		const float dtAfter = (kind == K_PWL ? dtb * mul[k] * nd + add[k] : dtb * mul[k] * nd);
		if (kind == K_PWL) {
			const float h = shp[k].value(np) - shp[k].value(ph[k]);
			const float ds = shp[k].slope(np) * dtAfter - shp[k].slope(ph[k]) * dtBefore;
			blep.step(vg[k] * h, x);
			blep.ramp(vg[k] * ds, x);
		}
		ph[k] = np;
		dir[k] = nd;
		dts[k] = dtAfter;
	}

	// Sync : entrée SYNC pour OSC 1, cycle d'OSC 1 pour OSC 2.
	void extSync(int mode, float x, float dtb) {
		if (kind == K_NOISE)
			return;
		if (kind == K_ADD || kind == K_RING) {
			const float before = naive();
			if (mode == SYNC_HARD) {
				ph[0] = ph[1] = 0.0;
				ref = 0.0;
				blep.step(naive() - before, x);
			}
			else {
				dir[0] = -dir[0];
				dir[1] = -dir[1];
				dts[0] = -dts[0];
				dts[1] = -dts[1];
				refDir = -refDir;
			}
			return;
		}
		if (mode == SYNC_HARD) {
			ref = 0.0;
			softCount = 0;
			for (int k = 0; k < nv; k++)
				jumpVoice(k, algo == V_QUAD ? (double)offs[k] : 0.0, selfSync ? 1.f : dir[k], x, dtb);
		}
		else {
			refDir = -refDir;
			for (int k = 0; k < nv; k++)
				jumpVoice(k, ph[k], -dir[k], x, dtb);
		}
	}

	// Événement du maître caché (self-sync).
	void selfEvent(float x, float dtb) {
		if (!selfSoft)
			jumpVoice(0, 0.0, 1.f, x, dtb);
		else {
			softCount ^= 1;
			if (softCount)
				jumpVoice(0, ph[0], -dir[0], x, dtb);
			else
				jumpVoice(0, 0.0, 1.f, x, dtb);
		}
	}

	// Avance la phase de référence ; renvoie le temps (x) du passage maître, ou -1.
	// Gère SUB (bascule à chaque tour) et note le début de cycle dans cycleX (sync d'OSC 2).
	float advanceRef(float tFrom, float tTo, float dtb, float& cycleX) {
		const double dt = (double)dtb * refDir;
		const double d = dt * (double)(tFrom - tTo);
		const double p0 = ref, p1 = p0 + d;
		float masterX = -1.f;
		if (d != 0.0) {
			for (int h = 0; h < 2; h++) {
				const double cb = 0.5 * h;
				const double cc = d > 0.0 ? (cb > p0 ? cb : cb + 1.0) : (cb < p0 ? cb : cb - 1.0);
				const bool hit = d > 0.0 ? cc <= p1 : cc >= p1;
				if (hit) {
					const float x = tTo + (float)((p1 - cc) / dt);
					if (h == 0) {
						subHigh = !subHigh;
						subBlep.step(subHigh ? 2.f : -2.f, x);
						cycleX = x;
						if (selfSync)
							masterX = x;
					}
					else if (selfSoft)
						masterX = x;
				}
			}
		}
		ref = wrap01(p1);
		return masterX;
	}

	void runSegment(float tFrom, float tTo, float dtb, float& cycleX) {
		const float mx = advanceRef(tFrom, tTo, dtb, cycleX);
		if (kind == K_NOISE)
			return;
		const int n = (kind == K_PWL) ? nv : 2;
		if (mx >= 0.f && selfSync) {
			for (int k = 0; k < n; k++)
				advanceVoice(k, tFrom, mx);
			selfEvent(mx, dtb);
			for (int k = 0; k < n; k++)
				advanceVoice(k, mx, tTo);
		}
		else {
			for (int k = 0; k < n; k++)
				advanceVoice(k, tFrom, tTo);
		}
	}

	// Un échantillon de VCO. Renvoie la sortie normalisée (±1 environ, avant gain d'algorithme).
	// cycleX : temps du dernier début de cycle dans l'échantillon (passage de phase ou reset de
	// hard sync, pour qu'OSC 2 suive OSC 1 synchronisé en cascade), ou -1.
	float processVco(float p, float dtb, int syncMode, float evX, float& cycleX, float& subOut) {
		setupVco(p, dtb);
		cycleX = -1.f;
		if (evX >= 0.f && syncMode != SYNC_OFF) {
			runSegment(1.f, evX, dtb, cycleX);
			extSync(syncMode, evX, dtb);
			if (syncMode == SYNC_HARD)
				cycleX = evX;
			runSegment(evX, 0.f, dtb, cycleX);
		}
		else
			runSegment(1.f, 0.f, dtb, cycleX);

		float y;
		if (kind == K_NOISE) {
			const float x = rng.bipolar();
			const float a1 = 1.f / (1.f + svfG * (svfG + svfK));
			const float a2 = svfG * a1, a3 = svfG * a2;
			const float v3 = x - ic2;
			const float v1 = a1 * ic1 + a2 * v3;
			const float v2 = ic2 + a2 * ic1 + a3 * v3;
			ic1 = 2.f * v1 - ic1;
			ic2 = 2.f * v2 - ic2;
			y = (algo == V_NOISE_LP ? v2 : svfK * v1) * noiseNorm;
		}
		else
			y = naive();
		y = blep.tick(y);
		if (crushLevels >= 2.f) {
			const float q = 2.f / (crushLevels - 1.f);
			y = -1.f + q * std::floor((clampf(y, -1.f, 1.f) + 1.f) / q + 0.5f);
		}
		subOut = subBlep.tick(subHigh ? 1.f : -1.f);
		return y;
	}
};

// ---------------------------------------------------------------------------
// Moteur complet
// ---------------------------------------------------------------------------
struct Engine {
	Section sec[2];
	float fs = 48000.f;
	int ctrl = 0;
	bool syncHigh = false;
	float syncPrev = 0.f;
	float prevOut[2] = {0.f, 0.f};
	float lastVolts[2] = {1e9f, 1e9f}, lastHz[2] = {0.f, 0.f};
	Smoother smFmAtt;

	Engine() {
		setSampleRate(48000.f);
		seed(0x1234567u);
	}
	void setSampleRate(float sr) {
		fs = sr;
		sec[0].setSampleRate(sr);
		sec[1].setSampleRate(sr);
		smFmAtt.setTime(sr, 0.005f);
	}
	void seed(uint32_t s) {
		sec[0].rng = Rng(s * 2654435761u + 1u);
		sec[1].rng = Rng(s * 2246822519u + 7u);
	}

	void process(const Params& P, const Inputs& in, Outputs& o) {
		// ---- contrôle (toutes les CTRL_DIV échantillons)
		if (ctrl == 0) {
			for (int i = 0; i < 2; i++) {
				sec[i].updateAlgoCv(in.algoCv[i]);
				sec[i].requestAlgo(P.s[i].algo);
			}
		}
		if (++ctrl >= CTRL_DIV)
			ctrl = 0;

		// ---- entrée SYNC (Schmitt 0,1 / 1,5 V), temps fractionnaire du front
		float extX = -1.f;
		if (in.syncConn) {
			const float v = in.sync;
			if (!syncHigh && v >= 1.5f) {
				syncHigh = true;
				extX = v > syncPrev ? clampf((v - 1.5f) / (v - syncPrev), 0.f, 0.999f) : 0.f;
			}
			else if (syncHigh && v <= 0.1f)
				syncHigh = false;
			syncPrev = v;
		}
		else {
			syncHigh = false;
			syncPrev = 0.f;
		}

		// V/OCT 2 non branché : suit V/OCT 1
		float vo[2];
		vo[0] = in.voctConn[0] ? in.voct[0] : 0.f;
		vo[1] = in.voctConn[1] ? in.voct[1] : vo[0];
		const float fmAtt = smFmAtt.process(P.fmAtt);
		const float fmV = in.fmConn ? in.fm : 0.f;

		float sub = 0.f, cycle1X = -1.f;
		for (int i = 0; i < 2; i++) {
			Section& S = sec[i];
			const SectionParams& sp = P.s[i];
			S.stepFade();
			o.playing[i] = S.wantAlgo;
			o.syncEvent[i] = false;

			// PARAM : bouton + atténuverteur × (entrée ou sortie de l'autre section)
			const float cv = in.paramConn[i] ? in.paramCv[i] : prevOut[1 - i];
			const float p = clampf(S.smParam.process(sp.param) + S.smAtt.process(sp.paramAtt) * cv * 0.1f, 0.f, 1.f);
			const float pitch = S.smPitch.process((float)sp.oct + sp.tune);

			// sync : OSC 1 ← entrée SYNC ; OSC 2 ← début de cycle d'OSC 1 (calculé juste avant)
			const float evX = i == 0 ? extX : cycle1X;

			float volts = vo[i] + pitch;
			if (i == 0 && P.fmMode == FM_LIN)
				volts += fmAtt * fmV * 0.2f;
			if (volts != lastVolts[i]) { // exp2 seulement quand la hauteur change
				lastVolts[i] = volts;
				lastHz[i] = C4_HZ * std::exp2(volts);
			}
			const float f = clampf(lastHz[i], 1.f, 0.45f * fs);
			float dtb = f / fs;
			if (i == 0 && P.fmMode == FM_TZ)
				dtb = clampf(dtb * (1.f + 4.f * fmAtt * fmV * 0.2f), -0.45f, 0.45f);
			if (evX >= 0.f && sp.sync != SYNC_OFF)
				o.syncEvent[i] = true;
			float subOut = 0.f, cyc = -1.f;
			float y = S.processVco(p, dtb, sp.sync, evX, cyc, subOut);
			float g = vcoGain(S.algo) * 5.f * S.fade;
			if (i == 0 && P.fmMode == FM_VCA && in.fmConn)
				g *= clampf(fmAtt * fmV * 0.2f, 0.f, 1.f);
			y *= g;
			if (i == 0) {
				sub = 5.f * subOut;
				cycle1X = cyc;
			}
			y = softLimit10(y);
			S.out = y;
			o.out[i] = y;
		}
		prevOut[0] = o.out[0];
		prevOut[1] = o.out[1];
		o.sub = sub;
		o.mix = 0.5f * (o.out[0] + o.out[1]);
	}
};

} // namespace duet
