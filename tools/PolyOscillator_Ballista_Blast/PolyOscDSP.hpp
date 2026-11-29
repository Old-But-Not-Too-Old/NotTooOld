// PolyOscDSP.hpp - DSP "header-only" du Poly-Oscillator (inspiré du Shakmat Ballista Blast)
// Aucune dépendance à Rack : testable seul, aucun malloc/std:: dans le chemin audio.
// C++11 compatible (Rack SDK + MetaModule SDK).
#pragma once
#include <cmath>
#include <cstdint>

namespace poly {

static const float PI_F = 3.14159265358979f;

static inline float fclamp(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float flerp(float a, float b, float t) { return a + (b - a) * t; }

static inline float hash01(uint32_t n) {
	n ^= n >> 16; n *= 0x7feb352dU; n ^= n >> 15; n *= 0x846ca68bU; n ^= n >> 16;
	return (float)(n >> 8) * (1.f / 16777216.f);
}

// Soft-clip cubique rationnel (sature à ±1 pour |x| >= 3)
static inline float softclip(float x) {
	x = fclamp(x, -3.f, 3.f);
	return x * (27.f + x * x) / (27.f + 9.f * x * x);
}
// Limiteur doux (quasi transparent < 1, plafonne à ±2) : protège contre la résonance
static inline float limiter(float x) { return 2.f * softclip(0.5f * x); }

// ---------------------------------------------------------------------------
// Tables : sinus + 16 wavetables x 8 waves x 256 samples (générées au 1er usage)
// ---------------------------------------------------------------------------
struct Tables {
	enum { SINE_N = 2048, WT_N = 256, WT_W = 8, WT_T = 16 };
	float sine[SINE_N + 2];
	float wt[WT_T][WT_W][WT_N];
	float semi[25]; // 2^(n/12)

	Tables();
	static const Tables& get() { static Tables t; return t; }
	static const char* name(int t) {
		static const char* const n[WT_T] = {"BASIC", "DIGI1", "DIGI2", "DIGI3", "CHIP1", "CHIP2", "FORM1", "FORM2",
		                                    "HARM1", "HARM2", "CELLO", "GUITAR", "PLUCK", "RHODE", "SAX", "VOC"};
		return n[t < 0 ? 0 : (t >= WT_T ? WT_T - 1 : t)];
	}
};

namespace detail {

template <class F>
static void additive(const float* sine, float* out, int H, F amp) {
	float a[64];
	for (int k = 1; k <= H; k++) a[k] = amp(k);
	for (int i = 0; i < Tables::WT_N; i++) {
		float s = 0.f;
		for (int k = 1; k <= H; k++) s += a[k] * sine[(k * i * 8) & (Tables::SINE_N - 1)];
		out[i] = s;
	}
}

static void normalizeWave(float* w) {
	float mean = 0.f;
	for (int i = 0; i < Tables::WT_N; i++) mean += w[i];
	mean /= (float)Tables::WT_N;
	float pk = 1e-6f;
	for (int i = 0; i < Tables::WT_N; i++) {
		w[i] -= mean;
		float a = fabsf(w[i]);
		if (a > pk) pk = a;
	}
	for (int i = 0; i < Tables::WT_N; i++) w[i] /= pk;
}

static inline float shapeAmp(int type, int k) {
	switch (type) {
		case 0: return k == 1 ? 1.f : 0.f;                                          // sinus
		case 1: return (k & 1) ? ((((k - 1) >> 1) & 1) ? -1.f : 1.f) * 1.2f / (float)(k * k) : 0.f; // triangle
		case 2: return 1.f / (float)k;                                              // dent de scie
		default: return (k & 1) ? 1.f / (float)k : 0.f;                             // carré
	}
}

static inline float gauss(float k, float c, float bw) {
	float d = (k - c) / bw;
	return expf(-d * d);
}

} // namespace detail

inline Tables::Tables() {
	using namespace detail;
	for (int i = 0; i < SINE_N + 2; i++) sine[i] = sinf(2.f * PI_F * (float)(i % SINE_N) / (float)SINE_N);
	for (int n = 0; n < 25; n++) semi[n] = exp2f((float)n / 12.f);

	static const float VF1[5] = {7.f, 5.f, 3.f, 5.f, 3.f};    // a e i o u : formant 1 (en n° d'harmonique, f0 ~ 100 Hz)
	static const float VF2[5] = {12.f, 18.f, 23.f, 9.f, 8.f}; // formant 2
	static const int VOCORDER[5] = {4, 3, 0, 1, 2};
	static const int DRAW[8] = {1, 2, 3, 4, 6, 8, 12, 16};

	for (int t = 0; t < WT_T; t++) {
		for (int w = 0; w < WT_W; w++) {
			float* o = wt[t][w];
			const float m = (float)w / 7.f;
			switch (t) {
				case 0: { // BASIC : sinus -> triangle -> saw -> carré
					float seg = m * 3.f;
					int s = (int)seg;
					if (s > 2) s = 2;
					float f = seg - (float)s;
					additive(sine, o, 32, [=](int k) { return flerp(shapeAmp(s, k), shapeAmp(s + 1, k), f); });
				} break;
				case 1: // DIGI1 : spectre pseudo-aléatoire riche
					additive(sine, o, 32, [=](int k) {
						return (hash01((uint32_t)(k * 131 + w * 17 + 1)) - 0.5f) * 2.f / sqrtf((float)k);
					});
					break;
				case 2: // DIGI2 : peigne d'harmoniques (multiples de n)
					additive(sine, o, 32, [=](int k) { return ((k % (w + 2)) == 0 ? 1.f : 0.08f) / sqrtf((float)k); });
					break;
				case 3: // DIGI3 : distorsion de phase (PM)
					for (int i = 0; i < WT_N; i++) {
						float x = (float)i / (float)WT_N;
						o[i] = sinf(2.f * PI_F * (x + (0.15f + m * 2.5f) * sinf(4.f * PI_F * x)));
					}
					break;
				case 4: { // CHIP1 : pulse width 50% -> 6%
					float pw = 0.5f - m * 0.44f;
					for (int i = 0; i < WT_N; i++) o[i] = ((float)i / (float)WT_N) < pw ? 1.f : -1.f;
				} break;
				case 5: { // CHIP2 : triangle quantifié (bit-crush) 32 -> 2 niveaux
					float lv = (2.f + 30.f * (1.f - m) * (1.f - m)) * 0.5f;
					for (int i = 0; i < WT_N; i++) {
						float x = (float)i / (float)WT_N;
						float tri = 4.f * fabsf(x - 0.5f) - 1.f;
						o[i] = floorf(tri * lv + 0.5f) / lv;
					}
				} break;
				case 6: { // FORM1 : voyelles a-e-i-o-u
					float pos = m * 4.f;
					int v = (int)pos;
					if (v > 3) v = 3;
					float f = pos - (float)v;
					float f1 = flerp(VF1[v], VF1[v + 1], f), f2 = flerp(VF2[v], VF2[v + 1], f);
					additive(sine, o, 32, [=](int k) {
						return 0.15f / (float)k + gauss((float)k, f1, 1.8f) + 0.7f * gauss((float)k, f2, 1.8f);
					});
				} break;
				case 7: { // FORM2 : pic résonant balayé
					float fc = 2.f + m * 20.f;
					additive(sine, o, 32, [=](int k) { return gauss((float)k, fc, 1.2f) + 0.5f / (float)k; });
				} break;
				case 8: { // HARM1 : harmoniques impaires, de plus en plus nombreuses
					int n = (w + 1) * 4;
					additive(sine, o, 32, [=](int k) { return ((k & 1) && k <= n) ? 1.f / (float)k : 0.f; });
				} break;
				case 9: // HARM2 : tirettes d'orgue cumulées
					additive(sine, o, 32, [=](int k) {
						for (int j = 0; j <= w; j++)
							if (DRAW[j] == k) return 1.f / (1.f + 0.15f * (float)j);
						return 0.f;
					});
					break;
				case 10: { // CELLO : archet, brillance croissante + résonances de corps
					float ex = 1.6f - m;
					additive(sine, o, 32, [=](int k) {
						float b = gauss((float)k, 3.f, 1.2f) + gauss((float)k, 9.f, 2.f);
						return (1.f + 1.5f * b) / powf((float)k, ex);
					});
				} break;
				case 11: { // GUITAR : position de pincement (nulls)
					float pp = 0.5f / (1.f + 0.5f * (float)w);
					additive(sine, o, 32, [=](int k) { return fabsf(sinf(PI_F * (float)k * pp)) / (float)k; });
				} break;
				case 12: { // PLUCK : filtre passe-bas balayé
					float tau = 1.5f + (float)w * 2.5f;
					additive(sine, o, 32, [=](int k) { return powf(1.f / (float)k, 0.7f) * expf(-(float)(k - 1) / tau); });
				} break;
				case 13: // RHODE : tine + "bark"
					additive(sine, o, 32, [=](int k) {
						switch (k) {
							case 1: return 1.f;
							case 2: return 0.05f + 0.55f * m;
							case 3: return 0.25f * m;
							case 4: return 0.1f * m;
							case 5: return 0.05f;
							case 6: return 0.35f * m * m;
							case 7: return 0.1f * m;
							default: return 0.02f / (float)k;
						}
					});
					break;
				case 14: { // SAX : formant mobile + harmoniques paires fortes
					float fc = 4.f + 0.8f * (float)w;
					additive(sine, o, 32, [=](int k) { return (1.f + 2.5f * gauss((float)k, fc, 1.5f)) / (float)k; });
				} break;
				default: { // VOC : voyelles u-o-a-e-i, plus larges
					float pos = m * 4.f;
					int v = (int)pos;
					if (v > 3) v = 3;
					float f = pos - (float)v;
					int a = VOCORDER[v], b = VOCORDER[v + 1];
					float f1 = flerp(VF1[a], VF1[b], f), f2 = flerp(VF2[a], VF2[b], f);
					additive(sine, o, 32, [=](int k) {
						return ((k & 1) ? 0.25f : 0.1f) / (float)k + gauss((float)k, f1, 2.5f) + 0.6f * gauss((float)k, f2, 2.5f);
					});
				} break;
			}
			normalizeWave(o);
		}
	}
}

// ---------------------------------------------------------------------------
// Enveloppe (AR / AD / ASR / LOOP, linéaire ou exponentielle en décroissance)
// ---------------------------------------------------------------------------
struct Envelope {
	enum Stage { IDLE, ATK, SUS, REL };
	int stage = IDLE;
	float v = 0.f;
	int mode = 0;       // 0 AR, 1 AD, 2 ASR, 3 LOOP
	bool expo = false;
	float atkRate = 0.01f, relRate = 0.001f, relCoef = 0.999f;

	void trigger() { stage = ATK; }

	inline float tick(bool gate) {
		switch (stage) {
			case IDLE:
				if (mode == 3) stage = ATK;
				break;
			case ATK:
				if ((mode == 1 || mode == 2) && !gate) { stage = REL; break; } // AD/ASR : le gate coupe l'attaque
				v += atkRate;
				if (v >= 1.f) {
					v = 1.f;
					stage = (mode == 2 && gate) ? SUS : REL;
				}
				break;
			case SUS:
				if (!gate) stage = REL;
				break;
			default: // REL
				if (expo) v *= relCoef;
				else v -= relRate;
				if (v <= 0.001f) {
					v = 0.f;
					stage = (mode == 3) ? ATK : IDLE;
				}
				break;
		}
		return v;
	}
};

// ---------------------------------------------------------------------------
// Paramètres "control-rate" fournis par le module
// ---------------------------------------------------------------------------
struct VoiceCtl {
	int engine = 0;     // 0 CLSSC, 1 WVTBL, 2 FM
	int mode = 0;       // 0..6 (mode classic / algo FM)
	int table = 0;      // 0..15 (wavetable)
	bool alt = false;   // classic: carré ; wt: ensemble ; fm: mode ratio
	float freq = 261.6256f;
	float pitchV = 0.f; // pour le tracking du filtre
	float h = 0.5f, e = 0.f, p = 0.f; // HARMONICS / EMPHASIS / PARAMETER (0..1, mods incluses)
	int filterType = 0; // 0 LP2, 1 BP2, 2 HP2, 3 LP4
	float track = 0.f;  // 0..1
	bool fmAM = false;  // FM/AM : false = FM, true = AM
	bool fmConn = false;
	int distAmt = 0;    // 0..5
	int distType = 0;   // 0 = I, 1 = II
};

class Voice {
public:
	void init(const Tables* t) {
		T = t;
		for (int i = 0; i < 6; i++) ph[i] = 0.17f * (float)i;
		for (int i = 0; i < 6; i++) rr[i] = 1.f;
		wa = wb = T->wt[0][0];
	}

	void setControl(const VoiceCtl& c, float sr) {
		engine = c.engine < 0 ? 0 : (c.engine > 2 ? 2 : c.engine);
		mode = c.mode < 0 ? 0 : (c.mode > 6 ? 6 : c.mode);
		alt = c.alt;
		fmAM = c.fmAM;
		fmConn = c.fmConn;
		h = c.h; e = c.e; p = c.p;
		dt = fclamp(c.freq / sr, 0.f, 0.45f);
		for (int i = 0; i < 4; i++) dts[i] = dt;
		if (engine == 0) setupClassic();
		else if (engine == 1) setupWT(c.table);
		else setupFM();
		if (engine != 2) setupFilter(c, sr);
		distAmt = c.distAmt;
		distType = c.distType;
		dDrive = 1.f + 1.2f * (float)distAmt;
		dcR = 1.f - 2.f * PI_F * 10.f / sr;
	}

	// fm : entrée FM/AM normalisée (V/5), vca : 0..1 ; retourne un signal ~±1
	inline float process(float fm, float vca) {
		float fs = 1.f, am = 1.f;
		if (fmConn) {
			if (fmAM) am = fm;
			else fs = fclamp(1.f + 2.f * fm, 0.f, 2.f);
		}
		float s;
		if (engine == 0) s = oscClassic(fs);
		else if (engine == 1) s = oscWT(fs);
		else s = oscFM(fs);
		s *= am;
		if (engine != 2) {
			s = filterTick(s);
		} else { // bloqueur de DC (la PM à ratio entier peut produire un offset)
			float o = s - dcX + dcR * dcY;
			dcX = s; dcY = o; s = o;
		}
		s *= vca;
		return distort(s);
	}

private:
	const Tables* T = nullptr;
	int engine = 0, mode = 0;
	bool alt = false, fmAM = false, fmConn = false;
	float dt = 0.005f, h = 0.5f, e = 0.f, p = 0.f;
	float dts[4];
	float rr[6];       // ratios par opérateur
	float ph[6];
	int flip = 0;
	uint32_t rng = 0x9E3779B9u;
	// classic
	float r1 = 1.f, pw = 0.5f;
	// wt
	const float *wa, *wb;
	float wf = 0.f;
	// fm
	float fmD = 0.f, foldG = 1.f, hiAmt = 0.f, fb = 0.f, dB = 0.f;
	float amp[4] = {1.f, 0.f, 0.f, 0.f};
	float ampNorm = 1.f;
	float y0 = 0.f, y1 = 0.f, y2 = 0.f;
	// filtre
	int ftype = 0;
	float fg = 0.f, fk = 1.f, fa1 = 1.f, fk2 = 1.4f, fa2 = 1.f;
	float s1a = 0.f, s2a = 0.f, s1b = 0.f, s2b = 0.f;
	// distorsion
	int distAmt = 0, distType = 0;
	float dDrive = 1.f;
	float dcX = 0.f, dcY = 0.f, dcR = 0.999f;

	static inline float blep(float t, float d) {
		if (t < d) { t /= d; return t + t - t * t - 1.f; }
		if (t > 1.f - d) { t = (t - 1.f) / d; return t * t + t + t + 1.f; }
		return 0.f;
	}
	static inline bool adv(float& x, float inc) {
		x += inc;
		if (x >= 1.f) { x -= 1.f; return true; }
		return false;
	}
	static inline void advf(float& x, float inc) {
		x += inc;
		x -= (float)(int)x;
	}
	inline float noise() {
		rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
		return (float)(int32_t)rng * 4.6566129e-10f;
	}
	inline float wv(float t, float d, bool sq, float pwid) const {
		if (d > 0.5f) d = 0.5f;
		if (sq) {
			float v = t < pwid ? 1.f : -1.f;
			v += blep(t, d);
			float u = t - pwid;
			if (u < 0.f) u += 1.f;
			v -= blep(u, d);
			return v;
		}
		return 2.f * t - 1.f - blep(t, d);
	}
	inline float sn(float x) const {
		x -= floorf(x);
		float f = x * (float)Tables::SINE_N;
		int i = (int)f;
		f -= (float)i;
		const float* s = T->sine;
		return s[i] + (s[i + 1] - s[i]) * f;
	}
	inline float readWT(float t) const {
		float x = t * (float)Tables::WT_N;
		int i = (int)x;
		float f = x - (float)i;
		i &= (Tables::WT_N - 1);
		int j = (i + 1) & (Tables::WT_N - 1);
		float va = wa[i] + (wa[j] - wa[i]) * f;
		float vb = wb[i] + (wb[j] - wb[i]) * f;
		return va + (vb - va) * wf;
	}

	static const int* chord(int idx) {
		static const int CH[8][4] = {{0, 4, 7, 12}, {0, 3, 7, 12}, {0, 2, 7, 12}, {0, 5, 7, 12},
		                             {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 4, 7, 10}, {0, 4, 7, 14}};
		return CH[idx];
	}

	// ----- setups (control-rate) -----
	void setupClassic() {
		switch (mode) {
			case 1: r1 = exp2f(p * 2.f - 1.f); dts[1] = fclamp(dt * r1, 0.f, 0.45f); break;
			case 2: {
				static const float o[4] = {-1.f, -0.33f, 0.33f, 1.f};
				float det = p * 0.04f;
				for (int i = 0; i < 4; i++) dts[i] = dt * (1.f + det * o[i]);
			} break;
			case 3: r1 = 1.f + p * 7.f; break;
			case 4: pw = alt ? 0.5f - p * 0.45f : 0.5f + (p - 0.5f) * 0.9f; break;
			case 6: {
				const int* c = chord((int)(p * 7.999f));
				for (int i = 0; i < 4; i++) dts[i] = fclamp(dt * T->semi[c[i]], 0.f, 0.45f);
			} break;
			default: break;
		}
	}

	void setupWT(int table) {
		table = table < 0 ? 0 : (table >= Tables::WT_T ? Tables::WT_T - 1 : table);
		float pos = fclamp(p, 0.f, 1.f) * 7.f;
		int w0 = (int)pos;
		if (w0 > 6) w0 = 6;
		wf = pos - (float)w0;
		wa = T->wt[table][w0];
		wb = T->wt[table][w0 + 1];
	}

	void setupFM() {
		const float r = alt ? floorf(1.f + p * 7.999f) : 0.62f * exp2f(p * 3.7f);
		fmD = h * h * 1.2f;
		for (int i = 0; i < 6; i++) rr[i] = 1.f;
		switch (mode) {
			case 0: rr[1] = r; foldG = 1.f + e * 6.f; break;                                  // FOLD
			case 1: rr[1] = r; rr[2] = r * (alt ? 2.f : 2.76f); rr[3] = alt ? 7.f : 7.13f; hiAmt = e * 0.4f; break; // BRONZE
			case 2: rr[1] = r; rr[2] = alt ? 1.f : fmaxf(0.5f, r * 0.5f); fb = e * 0.6f; break; // SERVO
			case 3: rr[1] = r; rr[2] = alt ? 2.f : 1.51f; rr[3] = alt ? r + 1.f : r * 1.5f; foldG = 1.f + e * 3.f; break; // FERRO
			case 4: { // ADDITIVE
				float s = alt ? floorf(1.f + p * 3.99f) : 0.5f + p * 3.5f;
				for (int i = 0; i < 4; i++) rr[i] = 1.f + (float)i * s;
				amp[0] = 1.f; amp[1] = h; amp[2] = h * h; amp[3] = h * h * h;
				ampNorm = 1.f / (amp[0] + amp[1] + amp[2] + amp[3]);
				rr[4] = alt ? 8.f : 8.3f;
				hiAmt = e * 0.3f;
			} break;
			case 5: rr[1] = r; break; // FLUX
			default: { // CHORDS
				const int* c = chord((int)(p * 7.999f));
				for (int i = 0; i < 4; i++) rr[i] = T->semi[c[i]];
				rr[4] = 1.f;
				rr[5] = alt ? 4.f : 3.51f;
				fmD = h * h * 1.0f;
				dB = e * e * 0.7f;
			} break;
		}
	}

	void setupFilter(const VoiceCtl& c, float sr) {
		ftype = c.filterType < 0 ? 0 : (c.filterType > 3 ? 3 : c.filterType);
		float fc = 20.f * exp2f(9.81f * fclamp(h, 0.f, 1.f) + c.track * c.pitchV);
		fc = fclamp(fc, 20.f, 0.4f * sr);
		fg = tanf(PI_F * fc / sr);
		fk = 2.f * (1.f - 0.97f * fclamp(e, 0.f, 1.f));
		fa1 = 1.f / (1.f + fg * (fg + fk));
		fa2 = 1.f / (1.f + fg * (fg + fk2));
	}

	// ----- audio-rate -----
	inline float oscClassic(float fs) {
		const bool sq = alt;
		float out = 0.f;
		const float d0 = dts[0] * fs;
		switch (mode) {
			case 0: { // SUB (phase-locked)
				float t = ph[0];
				float a = wv(t, d0, sq, 0.5f);
				float sp = 0.5f * t + (flip ? 0.5f : 0.f);
				float b = wv(sp, d0 * 0.5f, sq, 0.5f);
				if (adv(ph[0], d0)) flip ^= 1;
				out = flerp(a, b, p);
			} break;
			case 1: { // DUAL
				float d1 = dts[1] * fs;
				out = 0.5f * (wv(ph[0], d0, sq, 0.5f) + wv(ph[1], d1, sq, 0.5f));
				advf(ph[0], d0); advf(ph[1], d1);
			} break;
			case 2: // UNISON
			case 6: { // CHORD (même structure : 4 voix, incréments dts[])
				float s = 0.f;
				for (int i = 0; i < 4; i++) {
					float d = dts[i] * fs;
					s += wv(ph[i], d, sq, 0.5f);
					advf(ph[i], d);
				}
				out = 0.25f * s;
			} break;
			case 3: { // SYNC (slave resetté par le master)
				float ds = d0 * r1;
				if (adv(ph[0], d0)) {
					ph[1] = ph[0] * r1;
					ph[1] -= (float)(int)ph[1];
				} else {
					advf(ph[1], ds);
				}
				out = wv(ph[1], ds, sq, 0.5f);
			} break;
			case 4: { // WIDTH
				float t = ph[0];
				if (sq) out = wv(t, d0, true, pw);
				else out = t < pw ? (2.f * t / pw - 1.f) : (1.f - 2.f * (t - pw) / (1.f - pw)); // triangle/saw asymétrique
				advf(ph[0], d0);
			} break;
			default: { // 5 NOISE
				float a = wv(ph[0], d0, sq, 0.5f);
				advf(ph[0], d0);
				out = flerp(a, noise(), p);
			} break;
		}
		return out;
	}

	inline float oscWT(float fs) {
		const float d = dts[0] * fs;
		float v = readWT(ph[0]);
		advf(ph[0], d);
		if (alt) { // ensemble 3 voix
			float v2 = readWT(ph[1]);
			float v3 = readWT(ph[2]);
			advf(ph[1], d * 1.006f);
			advf(ph[2], d * 0.994f);
			v = (v + v2 + v3) * 0.5f;
		}
		return v;
	}

	inline float inc(int i, float fs) const { return dt * rr[i] * fs; }

	inline float oscFM(float fs) {
		float out = 0.f;
		const float d = fmD;
		switch (mode) {
			case 0: { // FOLD
				float m = sn(ph[1]);
				float y = sn(ph[0] + d * m);
				out = sn(0.25f * y * foldG);
				advf(ph[0], inc(0, fs)); advf(ph[1], inc(1, fs));
			} break;
			case 1: { // BRONZE : 3 opérateurs en série + modulation aiguë
				float m2 = sn(ph[2]);
				float m1 = sn(ph[1] + d * m2);
				float hi = sn(ph[3]);
				out = sn(ph[0] + d * m1 + hiAmt * hi);
				for (int i = 0; i < 4; i++) advf(ph[i], inc(i, fs));
			} break;
			case 2: { // SERVO : 3 opérateurs en série + feedback
				y2 = sn(ph[2] + fb * y2);
				y1 = sn(ph[1] + d * y2 + fb * y1);
				y0 = sn(ph[0] + d * y1 + fb * y0);
				out = y0;
				for (int i = 0; i < 3; i++) advf(ph[i], inc(i, fs));
			} break;
			case 3: { // FERRO : 2 porteuses, chacune avec son modulateur
				float c0 = sn(ph[0] + d * sn(ph[1]));
				float c1 = sn(ph[2] + d * sn(ph[3]));
				out = 0.5f * (c0 + c1);
				out = flerp(out, sn(0.25f * out * foldG), fclamp(e * 2.f, 0.f, 1.f));
				for (int i = 0; i < 4; i++) advf(ph[i], inc(i, fs));
			} break;
			case 4: { // ADDITIVE : 4 partiels
				float hiv = sn(ph[4]) * hiAmt;
				float s = 0.f;
				for (int i = 0; i < 4; i++) s += amp[i] * sn(ph[i] + hiv);
				out = s * ampNorm;
				for (int i = 0; i < 5; i++) advf(ph[i], inc(i, fs));
			} break;
			case 5: { // FLUX : modulateur bruité
				float mod = flerp(sn(ph[1]), noise(), e);
				out = sn(ph[0] + d * mod);
				advf(ph[0], inc(0, fs)); advf(ph[1], inc(1, fs));
			} break;
			default: { // CHORDS : 4 porteuses, 2 modulateurs communs
				float m1 = sn(ph[4]) * d;
				float m2 = sn(ph[5]) * dB;
				float s = 0.f;
				for (int i = 0; i < 4; i++) s += sn(ph[i] + m1 + m2);
				out = 0.25f * s;
				for (int i = 0; i < 6; i++) advf(ph[i], inc(i, fs));
			} break;
		}
		return out;
	}

	inline float filterTick(float x) {
		// SVF TPT (Zavalishin)
		float hp = (x - (fk + fg) * s1a - s2a) * fa1;
		float v1 = fg * hp;
		float bp = v1 + s1a;
		s1a = bp + v1;
		float v2 = fg * bp;
		float lp = v2 + s2a;
		s2a = lp + v2;
		float y;
		switch (ftype) {
			case 0: y = lp; break;
			case 1: y = bp * fk; break;
			case 2: y = hp; break;
			default: { // LP4 : 2e étage LP
				float hp2 = (lp - (fk2 + fg) * s1b - s2b) * fa2;
				float w1 = fg * hp2;
				float bp2 = w1 + s1b;
				s1b = bp2 + w1;
				float w2 = fg * bp2;
				float lp2 = w2 + s2b;
				s2b = lp2 + w2;
				y = lp2;
			} break;
		}
		return limiter(y);
	}

	inline float distort(float s) const {
		if (distAmt == 0) return s;
		if (distType == 0) return softclip(s * dDrive);
		return softclip(s * dDrive + 0.3f) - softclip(0.3f); // asymétrique : harmoniques paires + impaires
	}
};

} // namespace poly
