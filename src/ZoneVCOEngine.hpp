// ZoneVCO : moteur (C++11, sans dépendance à Rack). Spécifications : docs/Specs/ZoneVCO_Specs.md.
// Un cycle = 4 zones. Au repos, la zone i lit son quart [i/4, (i+1)/4] de la source : 4 zones
// identiques redonnent l'onde entière, à la bonne hauteur. REPEAT ajoute des cycles entiers dans
// la zone : ses deux bouts gardent leur phase, donc aucune cassure.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace zvco {

enum Source { SRC_SINE, SRC_TRI, SRC_SAW, SRC_PULSE, SRC_NOISE, NUM_SRC };
enum Treat { TREAT_OFF, TREAT_FOLD, TREAT_CRUSH, TREAT_MIRROR, NUM_TREAT };
enum Dest { DEST_AMT, DEST_WIDTH, DEST_LEVEL, NUM_DEST };
static const int kZones = 4;
static const int kMaxRepeat = 7;
static const float kWidthDefault = 0.590280f; // poids 1

// ---------------------------------------------------------------------------
// Petites fonctions
// ---------------------------------------------------------------------------
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float finite(float x) { return std::isfinite(x) ? x : 0.f; }

inline float exp2f_(float x) { // erreur relative < 2e-6
	x = clampf(x, -60.f, 60.f);
	int32_t i = (int32_t) x;
	i -= x < (float) i;
	const float f = x - (float) i;
	const float p = 1.f + f * (0.693147181f + f * (0.240226507f + f * (0.0555041087f + f * (0.00961812911f + f * (0.00133335581f + f * 0.000154353f)))));
	const uint32_t b = (uint32_t) (i + 127) << 23;
	float s;
	std::memcpy(&s, &b, sizeof(s));
	return p * s;
}

inline float sine01(float x) { // x dans [0, 1)
	const float t = 6.28318531f * (x < 0.25f ? x : (x < 0.75f ? 0.5f - x : x - 1.f)), t2 = t * t;
	return t * (1.f + t2 * (-0.166666667f + t2 * (0.00833333333f + t2 * (-0.000198412698f + t2 * (2.75573192e-6f - t2 * 2.50521084e-8f)))));
}

inline float phase01(uint32_t p) { return (float) (p >> 8) * (1.f / 16777216.f); }

inline float fold(float u) { // triangle de période 4, identité sur [-1, 1]
	if (u >= -1.f && u <= 1.f) return u;
	float m = (u + 3.f) * 0.25f;
	m = 4.f * (m - std::floor(m));
	return std::fabs(m - 2.f) - 1.f;
}

// Repli de l'onde entière : anticrénelage par primitive (ADAA), en plus du suréchantillonnage.
struct Folder {
	float u1 = 0.f, f1 = 0.f;
	static float prim(float u) {
		float r = (u + 1.f) * 0.25f;
		r = 4.f * (r - std::floor(r)) - 1.f; // [-1, 3)
		return r < 1.f ? 0.5f * r * r : 2.f * r - 1.f - 0.5f * r * r;
	}
	float process(float u) {
		const float f = prim(u), d = u - u1;
		const float y = std::fabs(d) > 4e-3f ? (f - f1) / d : fold(0.5f * (u + u1));
		u1 = u;
		f1 = f;
		return y;
	}
};

// Décimation par 2, demi-bande N = 4k + 3 : seuls le centre et les écarts impairs sont non nuls.
template <int N>
struct HalfBand {
	static const int H = (N + 1) / 4;
	float h[H], buf[64];
	int w = 0;
	static double i0(double x) {
		double s = 1., t = 1.;
		for (int k = 1; k < 30; ++k) { t *= (x / (2. * k)) * (x / (2. * k)); s += t; }
		return s;
	}
	HalfBand() {
		const double beta = 7.86, mid = (N - 1) / 2;
		double sum = 0., t[H];
		for (int j = 0; j < H; ++j) {
			const int m = 2 * j + 1;
			t[j] = (j & 1 ? -1. : 1.) / (3.14159265358979 * m) * i0(beta * std::sqrt(1. - m * m / (mid * mid))) / i0(beta);
			sum += 2. * t[j];
		}
		for (int j = 0; j < H; ++j) h[j] = (float) (t[j] * 0.5 / sum);
		reset();
	}
	void reset() { std::memset(buf, 0, sizeof(buf)); }
	float process(float a, float b) {
		buf[w] = a;
		buf[(w + 1) & 63] = b;
		w = (w + 2) & 63;
		const int c = w - 1 - (N - 1) / 2 + 64;
		float y = 0.5f * buf[c & 63];
		for (int j = 0; j < H; ++j) y += h[j] * (buf[(c - 2 * j - 1) & 63] + buf[(c + 2 * j + 1) & 63]);
		return y;
	}
};

// ---------------------------------------------------------------------------
// Réglages d'un son : les 71 valeurs d'un preset
// ---------------------------------------------------------------------------
struct Zone {
	int src = SRC_SINE, repeat = 0, treat = TREAT_OFF;
	float width = kWidthDefault; // 0..1 -> poids 0,05..8 (exponentiel)
	float level = 1.f;           // -1..1
	float amt = 0.f;             // 0..1
};
struct Sound {
	Zone z[2][kZones]; // A, B
	float mod[kZones] = {0.f, 0.f, 0.f, 0.f}; // -1..1
	float intr[kZones] = {0.f, 0.f, 0.f, 0.f}; // -1..1
	int dest[kZones] = {DEST_AMT, DEST_AMT, DEST_AMT, DEST_AMT};
	float morph = 0.f, smooth = 0.1f, fold = 0.f, am = 0.f; // 0..1
	float ratio = 0.f;   // octaves, -2..4
	float fmLin = 0.f;   // indice 0..4
	float fmExp = 0.f;   // octaves 0..2
	float attack = 0.001f, decay = 0.3f; // s
	float envFm = 0.f, envFold = 0.f;    // -1..1
};

struct Inputs { // volts
	float pitch = 0.f; // V/OCT + OCT + TUNE, 0 = 261,63 Hz
	float sync = 0.f, trig = 0.f, mod = 0.f;
	float morph = 0.f, fold = 0.f; // après atténuverteur
	float z[kZones] = {0.f, 0.f, 0.f, 0.f};
	bool modOn = false, zOn[kZones] = {false, false, false, false};
};

struct Trigger {
	bool high = true; // pas de faux front au démarrage
	float x1 = 0.f, frac = 0.f;
	bool process(float x) { // frac : instant du front dans l'échantillon, 0..1
		bool r = false;
		if (!high && x >= 1.f) {
			high = r = true;
			frac = x > x1 ? clampf((1.f - x1) / (x - x1), 0.f, 0.999f) : 0.f;
		}
		else if (high && x <= 0.1f) high = false;
		x1 = x;
		return r;
	}
};

// ---------------------------------------------------------------------------
struct Engine {
	float out = 0.f, modOut = 0.f; // volts
	bool modDc = false;            // entrée MOD en couplage continu
	float env = 0.f;

	Engine() { setSampleRate(48000.f); reset(); }

	void setSampleRate(float s) {
		sr = s;
		kSmooth = 1.f - std::exp(-1.f / (0.005f * sr));
		kGain = 1.f - std::exp(-1.f / (0.05f * sr));
		kDc = 1.f - 6.2831853f * 5.f / sr;
		kAc = 1.f - std::exp(-6.2831853f * 2.f / sr);
		envA = envD = -1.f;
	}
	void setOversampling(int n) { // 1, 2, 4, 8
		n = n >= 8 ? 8 : (n >= 4 ? 4 : (n >= 2 ? 2 : 1));
		if (n == os) return;
		os = n;
		h8.reset(); h4.reset(); h2.reset();
	}
	int oversampling() const { return os; }

	// Réglage tourné à la main : lissé ; un changement de SRC, TREAT, REPEAT ou DEST part en fondu.
	void set(const Sound& s) { target = s; settle = (int) (0.06f * sr); dirty = true; }
	// Rappel de preset, hasard, annulation : fondu entre l'ancien et le nouveau son, phase conservée.
	void recall(const Sound& s) { set(s); jump = true; }
	const Sound& sound() const { return target; }

	void reset() {
		ph = mph = 0;
		cur = old = target;
		fade = 0.f;
		jump = false;
		settle = 0;
		env = 0.f;
		attack = false;
		x1 = y1 = ac = mod1 = 0.f;
		gain = gainT = 1.f;
		dirty = true;
		calc = -1;
		h8.reset(); h4.reset(); h2.reset();
	}

	void process(const Inputs& in) {
		glide();
		gainStep();
		envelope(in);

		const float base = std::fmin(261.625565f * exp2f_(clampf(finite(in.pitch), -14.f, 7.f)), 0.45f * sr);
		const float k = 4294967296.f / (sr * (float) os);
		const float mInc = clampf(base * exp2f_(cur.ratio) * k, 0.f, 2.1e9f);

		const float morphCv = finite(in.morph) * 0.2f;
		float zcv[kZones];
		for (int i = 0; i < kZones; ++i) zcv[i] = in.zOn[i] ? clampf(finite(in.z[i]) * 0.2f, -1.f, 1.f) : env;
		View v, vo;
		v.init(cur, clampf(cur.morph + morphCv, 0.f, 1.f), zcv);
		if (fade > 0.f) vo.init(old, clampf(old.morph + morphCv, 0.f, 1.f), zcv);

		const float fmLin = clampf(cur.fmLin + 4.f * cur.envFm * env, 0.f, 4.f);
		const float g = 1.f + 7.f * clampf(cur.fold + finite(in.fold) * 0.2f + cur.envFold * env, 0.f, 1.f);
		const float am1 = std::fmin(2.f * cur.am, 1.f), am2 = std::fmax(2.f * cur.am - 1.f, 0.f);

		float ext = 0.f;
		if (in.modOn) {
			const float x = clampf(finite(in.mod) * 0.2f, -2.f, 2.f);
			ac += kAc * (x - ac);
			ext = modDc ? x : x - ac;
		}
		const float ext0 = mod1, step = (ext - ext0) / (float) os;
		mod1 = ext;

		const bool sync = sTrig.process(finite(in.sync));
		const int syncAt = sync ? (int) (sTrig.frac * (float) os) : -1;

		float b[8] = {0.f}, m = 0.f;
		for (int s = 0; s < os; ++s) {
			float part = 1.f; // part du sous-échantillon écoulée depuis le front de SYNC
			if (s == syncAt) {
				part = (float) (s + 1) - sTrig.frac * (float) os;
				ph = mph = 0;
			}
			mph += (uint32_t) (mInc * part);
			m = in.modOn ? ext0 + step * (float) (s + 1) : sine01(phase01(mph));
			float f = base;
			if (cur.fmExp > 1e-5f) f *= exp2f_(cur.fmExp * m);
			f += base * fmLin * m; // peut devenir négative : la phase recule (thru-zero)
			const float inc = clampf(f * k, -2.1e9f, 2.1e9f);
			ph += (uint32_t) (int32_t) (inc * part);
			const float x = phase01(ph);
			float y = v.eval(x, m);
			if (fade > 0.f) y += (vo.eval(x, m) - y) * fade;
			y = folder.process(y * g);
			if (am1 > 0.f) {
				const float a = 1.f - am1 * 0.5f * (1.f - m);
				y *= a + (m - a) * am2;
			}
			b[s] = y;
		}
		if (fade > 0.f) fade = std::fmax(fade - fadeStep, 0.f);

		if (os == 8) for (int i = 0; i < 4; ++i) b[i] = h8.process(b[2 * i], b[2 * i + 1]);
		if (os >= 4) for (int i = 0; i < 2; ++i) b[i] = h4.process(b[2 * i], b[2 * i + 1]);
		if (os >= 2) b[0] = h2.process(b[0], b[1]);

		const float y = b[0] - x1 + kDc * y1; // zones asymétriques : coupe le continu
		x1 = b[0];
		y1 = std::fabs(y) > 1e-15f ? y : 0.f;
		gain += kGain * (gainT - gain);
		out = limit(5.f * gain * y1);
		modOut = 5.f * m;
	}

	// Onde affichée (zones, MORPH, SMOOTH, FOLD), réglages seuls. x dans [0, 1).
	static float preview(const Sound& s, float x) {
		static const float zero[kZones] = {0.f, 0.f, 0.f, 0.f};
		View v;
		v.init(s, s.morph, zero);
		return zvco::fold(v.eval(x, 0.f) * (1.f + 7.f * s.fold));
	}
	// Onde entière en n points, avec les modulations du moment : morph et fold résolus (0..1), zcv (-1..1).
	static void previewWave(const Sound& s, float morph, float foldAmt, const float* zcv, float* y, int n, float* w) {
		View v;
		v.init(s, clampf(morph, 0.f, 1.f), zcv);
		if (v.fast) v.weights(0.f);
		v.fast = false;
		for (int i = 0; i < n; ++i) y[i] = zvco::fold(v.eval(((float) i + 0.5f) / (float) n, 0.f) * (1.f + 7.f * clampf(foldAmt, 0.f, 1.f)));
		for (int i = 0; i < kZones; ++i) w[i] = v.w[i];
	}
	// Largeurs réelles des zones, en fraction du cycle.
	static void widths(const Sound& s, float* w) {
		static const float zero[kZones] = {0.f, 0.f, 0.f, 0.f};
		View v;
		v.init(s, s.morph, zero);
		if (v.fast) v.weights(0.f);
		for (int i = 0; i < kZones; ++i) w[i] = v.w[i];
	}

private:
	// Un son prêt à être lu pour un échantillon.
	struct View {
		const Sound* s;
		const float* cv;
		float morph, w[kZones], n[kZones], join;
		bool fast; // une largeur est modulée à vitesse audio

		void init(const Sound& snd, float mo, const float* zcv) {
			s = &snd;
			cv = zcv;
			morph = mo;
			join = 0.5f * snd.smooth;
			fast = false;
			for (int i = 0; i < kZones; ++i) {
				n[i] = snd.z[0][i].width + (snd.z[1][i].width - snd.z[0][i].width) * mo;
				if (snd.dest[i] == DEST_WIDTH) {
					n[i] += snd.mod[i] * zcv[i];
					fast = fast || snd.intr[i] != 0.f;
				}
			}
			if (!fast) weights(0.f);
		}
		void weights(float m) {
			float sum = 0.f;
			for (int i = 0; i < kZones; ++i) {
				float x = n[i];
				if (s->dest[i] == DEST_WIDTH) x += s->intr[i] * m;
				sum += w[i] = exp2f_(-4.32192809f + 7.32192809f * clampf(x, 0.f, 1.f));
			}
			const float lo = 0.01f * sum;
			sum = 0.f;
			for (int i = 0; i < kZones; ++i) sum += w[i] = std::fmax(w[i], lo);
			const float r = 1.f / sum;
			for (int i = 0; i < kZones; ++i) w[i] *= r;
		}
		static float source(int src, float x) {
			static const float tab[17] = {0.f, .7f, -.4f, .9f, .2f, -.8f, .5f, -.1f, -.9f, .3f, .8f, -.6f, .1f, -.7f, .6f, -.3f, 0.f};
			x -= (float) (int) x; // x >= 0
			switch (src) {
				case SRC_SINE: return sine01(x);
				case SRC_TRI: return x < 0.25f ? 4.f * x : (x < 0.75f ? 2.f - 4.f * x : 4.f * x - 4.f);
				case SRC_SAW: return x < 0.5f ? 2.f * x : 2.f * x - 2.f;
				case SRC_PULSE: return x < 0.5f ? 1.f : -1.f;
				default: {
					const float p = x * 16.f;
					const int i = (int) p;
					return tab[i] + (tab[i + 1] - tab[i]) * (p - (float) i);
				}
			}
		}
		static float one(const Zone& z, int i, float u, float dAmt, float dLev) {
			const float a = clampf(z.amt + dAmt, 0.f, 1.f);
			if (z.treat == TREAT_MIRROR) u += a * (1.f - 2.f * u);
			// Le bout d'une zone reste du bon côté du saut de SAW / PULSE.
			u = std::fmin(u, 0.99999f);
			float y = source(z.src, 0.25f * (float) i + u * (0.25f + (float) z.repeat));
			if (z.treat == TREAT_FOLD) y = zvco::fold(y * (1.f + 7.f * a));
			else if (z.treat == TREAT_CRUSH) {
				const float q = 16.f - 14.5f * a;
				y += a * (clampf(std::floor(y * q + 0.5f) / q, -1.f, 1.f) - y);
			}
			return y * clampf(z.level + dLev, -1.f, 1.f);
		}
		float at(int i, float u, float m) const {
			const float d = s->mod[i] * cv[i] + s->intr[i] * m;
			const float dA = s->dest[i] == DEST_AMT ? d : 0.f, dL = s->dest[i] == DEST_LEVEL ? d : 0.f;
			if (morph <= 0.f) return one(s->z[0][i], i, u, dA, dL);
			const float b = one(s->z[1][i], i, u, dA, dL);
			if (morph >= 1.f) return b;
			const float a = one(s->z[0][i], i, u, dA, dL);
			return a + (b - a) * morph;
		}
		float eval(float x, float m) {
			if (fast) weights(m);
			int i = 0;
			while (i < kZones - 1 && x >= w[i]) x -= w[i++];
			const float u = clampf(x / w[i], 0.f, 1.f);
			float y = at(i, u, m);
			// Jonction : chaque côté rejoint la moyenne des deux bouts, courbe en S.
			if (u < join) {
				const float t = 1.f - u / join;
				y += t * t * (3.f - 2.f * t) * 0.5f * (at((i + 3) & 3, 1.f, m) - at(i, 0.f, m));
			}
			else if (1.f - u < join) {
				const float t = 1.f - (1.f - u) / join;
				y += t * t * (3.f - 2.f * t) * 0.5f * (at((i + 1) & 3, 0.f, m) - at(i, 1.f, m));
			}
			return y;
		}
	};

	static float limit(float v) { // intact jusqu'à 8 V, jamais au-delà de 10 V
		const float a = std::fabs(v);
		if (a <= 8.f) return v;
		const float d = a - 8.f, r = 8.f + 2.f * d / (2.f + d);
		return v < 0.f ? -r : r;
	}

	static bool sameChoices(const Sound& a, const Sound& b) {
		for (int i = 0; i < kZones; ++i) {
			if (a.dest[i] != b.dest[i]) return false;
			for (int j = 0; j < 2; ++j) {
				const Zone &p = a.z[j][i], &q = b.z[j][i];
				if (p.src != q.src || p.repeat != q.repeat || p.treat != q.treat) return false;
			}
		}
		return true;
	}

	void glide() {
		if (settle <= 0) return;
		if (fade <= 0.f && (jump || !sameChoices(cur, target))) {
			old = cur;
			fade = 1.f;
			fadeStep = 1.f / ((jump ? 0.010f : 0.005f) * sr);
			if (jump) {
				// Tout ce que lit View passe par le fondu ; le reste glisse.
				const Sound c = cur;
				cur = target;
				cur.fold = c.fold; cur.am = c.am; cur.ratio = c.ratio; cur.fmLin = c.fmLin; cur.fmExp = c.fmExp;
				cur.envFm = c.envFm; cur.envFold = c.envFold;
			}
			else {
				for (int i = 0; i < kZones; ++i) {
					cur.dest[i] = target.dest[i];
					for (int j = 0; j < 2; ++j) {
						cur.z[j][i].src = target.z[j][i].src;
						cur.z[j][i].repeat = target.z[j][i].repeat;
						cur.z[j][i].treat = target.z[j][i].treat;
					}
				}
			}
			jump = false;
			settle = (int) (0.06f * sr);
		}
		cur.attack = target.attack;
		cur.decay = target.decay;
		if (--settle == 0) {
			if (jump || !sameChoices(cur, target)) settle = 1; // attend la fin du fondu
			else cur = target;
			return;
		}
		const float k = kSmooth;
#define ZV_GLIDE(x) cur.x += k * (target.x - cur.x)
		for (int i = 0; i < kZones; ++i) {
			for (int j = 0; j < 2; ++j) { ZV_GLIDE(z[j][i].width); ZV_GLIDE(z[j][i].level); ZV_GLIDE(z[j][i].amt); }
			ZV_GLIDE(mod[i]); ZV_GLIDE(intr[i]);
		}
		ZV_GLIDE(morph); ZV_GLIDE(smooth); ZV_GLIDE(fold); ZV_GLIDE(am); ZV_GLIDE(ratio);
		ZV_GLIDE(fmLin); ZV_GLIDE(fmExp); ZV_GLIDE(envFm); ZV_GLIDE(envFold);
#undef ZV_GLIDE
	}

	// Compensation de niveau : 256 points de l'onde réglée (sans modulation), 4 par échantillon.
	void gainStep() {
		if (calc < 0) {
			if (!dirty) return;
			dirty = false;
			calcSnd = target;
			calc = 0;
			sum = sum2 = 0.f;
			lo = 1.f;
			hi = -1.f;
		}
		for (int e = calc + 4; calc < e; ++calc) {
			const float y = preview(calcSnd, ((float) calc + 0.5f) * (1.f / 256.f));
			sum += y;
			sum2 += y * y;
			lo = std::fmin(lo, y);
			hi = std::fmax(hi, y);
		}
		if (calc < 256) return;
		calc = -1;
		const float mean = sum * (1.f / 256.f);
		const float rms = std::sqrt(std::fmax(sum2 * (1.f / 256.f) - mean * mean, 1e-8f));
		const float peak = std::fmax(hi - mean, mean - lo) + 1e-4f;
		gainT = clampf(std::fmin(0.70710678f / rms, 1.6f / peak), 0.5f, 2.f);
	}

	void envelope(const Inputs& in) {
		if (cur.attack != envA || cur.decay != envD) {
			envA = cur.attack;
			envD = cur.decay;
			up = 1.f / std::fmax(envA * sr, 1.f);
			down = std::exp(-4.6f / std::fmax(envD * sr, 1.f)); // 1 % au bout de DECAY
		}
		if (tTrig.process(finite(in.trig))) attack = true;
		if (attack) {
			env += up;
			if (env >= 1.f) { env = 1.f; attack = false; }
		}
		else env = env > 1e-5f ? env * down : 0.f;
	}

	float sr = 48000.f, kSmooth = 0.f, kGain = 0.f, kDc = 0.f, kAc = 0.f;
	int os = 4;
	uint32_t ph = 0, mph = 0;
	Sound target, cur, old, calcSnd;
	float fade = 0.f, fadeStep = 0.f;
	bool jump = false, dirty = true, attack = false;
	int settle = 0, calc = -1;
	float sum = 0.f, sum2 = 0.f, lo = 0.f, hi = 0.f;
	float gain = 1.f, gainT = 1.f, x1 = 0.f, y1 = 0.f, ac = 0.f, mod1 = 0.f;
	float envA = -1.f, envD = -1.f, up = 1.f, down = 0.f;
	Folder folder;
	Trigger sTrig, tTrig;
	HalfBand<15> h8;
	HalfBand<19> h4;
	HalfBand<47> h2;
};

} // namespace zvco
