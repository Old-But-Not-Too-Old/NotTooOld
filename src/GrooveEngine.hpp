// GrooveEngine.hpp - moteur de GrooveDrums (spec : docs/Specs/GrooveDrums_Specs.md).
// Sans dépendance à Rack, aucune allocation : utilisable sur MetaModule et testable hors Rack.
//
//  - Clock  : horloge interne (tempo) ou externe avec division / multiplication.
//  - Engine : pas courant -> mesure de base (Style, Variant, Shift, Len) -> Variation
//             (ghosts, mutations, fills) -> Humanize (retard, accents) -> gates.
//
// La Variation est déterministe pour une mesure donnée (graine = seed, mesure, instrument) et
// toujours calculée à partir du pattern de base : aucune dérive d'une mesure à l'autre.
#pragma once

#include "GrooveBanks.hpp"
#include <cstdint>

namespace groove {

enum Voice { V_KICK = 0, V_SNARE, V_CLAP, V_CH, V_OH, NUM_VOICES };

// ------------------------------------------------------------------ utilitaires

inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16; x *= 0x7feb352dU;
	x ^= x >> 15; x *= 0x846ca68bU;
	x ^= x >> 16;
	return x;
}

inline float toUnit(uint32_t h) { return (float)(h >> 8) * (1.f / 16777216.f); }

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline int popcount16(uint32_t m) {
	int n = 0;
	for (m &= 0xFFFFu; m; m &= m - 1) ++n;
	return n;
}

// Petit générateur déterministe (xorshift32).
struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 0x12345678u) : s(seed ? seed : 0x12345678u) {}
	uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
	float uniform() { return toUnit(next()); }
};

// Renvoie l'indice (0..15) du k-ième bit à 1 de m, k = floor(r * popcount), ou -1 si m == 0.
inline int pickBit(uint32_t m, float r) {
	int n = popcount16(m);
	if (n == 0) return -1;
	int k = (int)(r * n);
	if (k >= n) k = n - 1;
	for (int s = 0; s < 16; ++s)
		if ((m >> s) & 1u) {
			if (k == 0) return s;
			--k;
		}
	return -1;
}

constexpr uint32_t bit(int s) { return 1u << s; }

// ------------------------------------------------------------------ patterns compilés

struct Line {
	uint32_t on = 0, accent = 0, ghost = 0;
};

struct Pattern {
	Line line[2];
	int length = 16;  // 16 ou 32
};

// Compile une chaîne de notation ; renvoie sa longueur (0 si invalide).
inline int compileLine(const char* s, Line& l) {
	l = Line();
	if (!s) return 0;
	int n = 0;
	for (; s[n]; ++n) {
		if (n >= 32) return 0;
		switch (s[n]) {
			case 'X': l.on |= bit(n); l.accent |= bit(n); break;
			case 'x': l.on |= bit(n); break;
			case 'g': l.ghost |= bit(n); break;
			case '.': break;
			default: return 0;
		}
	}
	return n;
}

// Une mesure (16 pas) prête à jouer, pour un instrument. Ligne 1 = OH (hats uniquement).
struct Bar {
	uint32_t on[2] = {0, 0};
	uint32_t acc[2] = {0, 0};
	uint32_t ghost[2] = {0, 0};
};

// ------------------------------------------------------------------ horloge

struct Clock {
	static constexpr int NUM_RATES = 7;
	static const char* rateLabel(int i) {
		static const char* L[NUM_RATES] = {"/4", "/2", "x1", "x2", "x3", "x4", "/6 (24 ppqn)"};
		return L[i];
	}
	static int rateDiv(int i) { static const int D[NUM_RATES] = {4, 2, 1, 1, 1, 1, 6}; return D[i]; }
	static int rateMul(int i) { static const int M[NUM_RATES] = {1, 1, 1, 2, 3, 4, 1}; return M[i]; }

	double stepPeriod = 0.125;  // durée d'un pas (s), pour la longueur des gates
	double internalAcc = 0.0;
	double extPeriod = 0.125;   // période mesurée entre deux impulsions externes
	double sinceEdge = 0.0;
	bool haveEdge = false;
	int pulseCount = 0;
	int subRemaining = 0;
	double subInterval = 0.125, subAcc = 0.0;

	// Après un reset, le prochain pas tombe immédiatement (horloge interne)
	// ou sur la prochaine impulsion externe.
	void reset() {
		pulseCount = 0;
		subRemaining = 0;
		subAcc = 0.0;
		internalAcc = 1e9;
	}

	// Renvoie true si un pas (double croche) doit être joué à cet échantillon.
	bool process(double dt, bool extConnected, bool extEdge, float bpm, int rate) {
		if (rate < 0) rate = 0;
		if (rate >= NUM_RATES) rate = NUM_RATES - 1;
		if (!extConnected) {
			haveEdge = false;
			subRemaining = 0;
			stepPeriod = 60.0 / ((bpm < 1.f ? 1.0 : (double)bpm) * 4.0);
			internalAcc += dt;
			if (internalAcc >= stepPeriod) {
				internalAcc -= stepPeriod;
				if (internalAcc >= stepPeriod) internalAcc = 0.0;
				return true;
			}
			return false;
		}
		// Horloge externe : jamais de repli sur le tempo interne (transport arrêté = silence).
		internalAcc = 1e9;
		if (extEdge) {
			if (haveEdge && sinceEdge > 1e-4 && sinceEdge < 5.0) extPeriod = sinceEdge;
			haveEdge = true;
			sinceEdge = 0.0;
			const int div = rateDiv(rate), mul = rateMul(rate);
			bool tick = false;
			if (pulseCount == 0) {
				subInterval = extPeriod * div / mul;
				stepPeriod = subInterval < 0.002 ? 0.002 : subInterval;
				subRemaining = mul - 1;
				subAcc = 0.0;
				tick = true;
			}
			pulseCount = (pulseCount + 1) % div;
			return tick;
		}
		sinceEdge += dt;
		if (sinceEdge > 3.0) subRemaining = 0;
		if (subRemaining > 0) {
			subAcc += dt;
			if (subAcc >= subInterval) {
				subAcc -= subInterval;
				--subRemaining;
				return true;
			}
		}
		return false;
	}
};

// ------------------------------------------------------------------ moteur

struct TrackParams {
	int variant = 0;          // 0..NUM_VARIANTS-1
	float variation = 0.f;    // 0..1
	int shift = 0;            // -15..+15 pas
	int len = 0;              // 0 = Auto (longueur du pattern), sinon 1..64
	float gate = 0.25f;       // fraction du pas
};

struct Engine {
	Pattern bank[NUM_STYLES][NUM_INSTR][NUM_VARIANTS];

	// Paramètres (écrits par le module)
	int styleParam = 0;       // style demandé, appliqué en début de mesure
	TrackParams track[NUM_INSTR];
	float humanize = 0.f;     // 0..1
	uint32_t seed = 0x6a09e667u;

	// État de séquence
	int style = 0;            // style effectivement joué
	bool started = false;
	uint32_t step = 0;        // pas global courant (16 par mesure)
	int64_t fillBar = -1;     // mesure à laquelle un fill est forcé

	struct VoiceState {
		float pending = -1.f;   // retard restant avant déclenchement (<0 : rien en attente)
		float pendGate = 0.f;
		bool pendAcc = false;
		float gap = 0.f;        // court passage à 0 V pour redéclencher une gate déjà haute
		float gate = 0.f;
		bool acc = false;
		float led = 0.f;
	};
	VoiceState voice[NUM_VOICES];
	Rng human;

	// Retard maximum du Humanize par voix (s), à 100 %.
	static float maxDelay(int v) {
		static const float D[NUM_VOICES] = {0.0015f, 0.005f, 0.005f, 0.008f, 0.008f};
		return D[v];
	}

	Engine() { init(); }

	void init() {
		for (int st = 0; st < NUM_STYLES; ++st)
			for (int i = 0; i < NUM_INSTR; ++i)
				for (int v = 0; v < NUM_VARIANTS; ++v) {
					const PatternDef& d = STYLES[st].pat[i][v];
					Pattern& p = bank[st][i][v];
					int la = compileLine(d.a, p.line[0]);
					int lb = d.b ? compileLine(d.b, p.line[1]) : 0;
					int len = la > lb ? la : lb;
					p.length = (len == 32) ? 32 : 16;
				}
		reset();
	}

	void reset() {
		started = false;
		step = 0;
		fillBar = -1;
		style = styleParam;
		for (int v = 0; v < NUM_VOICES; ++v) voice[v] = VoiceState();
	}

	uint32_t currentBar() const { return started ? (step >> 4) : 0; }

	// Entrée Fill : premier temps de la mesure -> fill à la fin de cette mesure,
	// sinon à la fin de la mesure suivante.
	void triggerFill() {
		if (!started) { fillBar = 0; return; }
		const int pos = (int)(step & 15u);
		fillBar = (int64_t)(step >> 4) + (pos < 8 ? 0 : 1);
	}

	const Pattern& pattern(int instr) const {
		return bank[style][instr][track[instr].variant];
	}

	// ---------------------------------------------------------------- construction d'une mesure

	// Pas du pattern joué au pas global g (Len et Shift appliqués).
	int patternStep(int instr, uint32_t g) const {
		const Pattern& p = pattern(instr);
		const int len = track[instr].len > 0 ? track[instr].len : p.length;
		int pos = (int)(g % (uint32_t)len) - track[instr].shift;
		pos %= len;
		if (pos < 0) pos += len;
		return pos % p.length;
	}

	Bar buildBase(int instr, uint32_t barIdx) const {
		Bar b;
		const Pattern& p = pattern(instr);
		for (int k = 0; k < 16; ++k) {
			const int ps = patternStep(instr, barIdx * 16u + (uint32_t)k);
			for (int l = 0; l < 2; ++l) {
				const Line& ln = p.line[l];
				if ((ln.on >> ps) & 1u) b.on[l] |= bit(k);
				if ((ln.accent >> ps) & 1u) b.acc[l] |= bit(k);
				if ((ln.ghost >> ps) & 1u) b.ghost[l] |= bit(k);
			}
		}
		return b;
	}

	// Niveau de fill pour cette mesure : 0 aucun, 1 petit, 2 grand.
	int fillLevel(int instr, uint32_t barIdx, float v) const {
		int level = 0;
		if (v > 2.f / 3.f) {
			const float t3 = clampf((v - 2.f / 3.f) * 3.f, 0.f, 1.f);
			const float r = toUnit(hash32(seed ^ hash32(barIdx * 0x9E3779B9u + 0x51ED27u + (uint32_t)instr)));
			if ((barIdx & 7u) == 7u) {
				if (r < 0.4f + 0.6f * t3) level = t3 > 0.5f ? 2 : 1;
			} else if ((barIdx & 3u) == 3u) {
				if (r < 0.3f + 0.5f * t3) level = 1;
			}
		}
		if (fillBar >= 0 && (int64_t)barIdx == fillBar) level = 2;
		return level;
	}

	static void add(Bar& b, int l, int s, bool accent = false) {
		if (s < 0 || s > 15) return;
		b.on[l] |= bit(s);
		if (accent) b.acc[l] |= bit(s);
	}
	static void remove(Bar& b, int l, int s) {
		if (s < 0 || s > 15) return;
		b.on[l] &= ~bit(s);
		b.acc[l] &= ~bit(s);
	}
	static uint32_t occupied(const Bar& b) { return (b.on[0] | b.on[1]) & 0xFFFFu; }

	static void mutate(int instr, Bar& b, Rng& r) {
		const float type = r.uniform(), r1 = r.uniform(), r2 = r.uniform();
		const uint32_t free = ~occupied(b) & 0xFFFFu;
		switch (instr) {
			case I_KICK: {
				int kind = type < 0.4f ? 0 : (type < 0.7f ? 1 : 2);
				if (kind == 2) {  // suppression d'un coup normal hors temps (jamais le pas 0)
					int s = pickBit(b.on[0] & ~b.acc[0] & ~0x1111u, r1);
					if (s >= 0) { remove(b, 0, s); break; }
					kind = 0;
				}
				if (kind == 1) {  // double kick
					uint32_t cand = 0;
					for (int s = 0; s < 15; ++s)
						if (((b.on[0] >> s) & 1u) && ((free >> (s + 1)) & 1u)) cand |= bit(s);
					int s = pickBit(cand, r1);
					if (s >= 0) { add(b, 0, s + 1); break; }
					kind = 0;
				}
				// anticipation du temps suivant
				int s = r1 < 0.5f ? 15 : 14;
				if (!((free >> s) & 1u)) s = (s == 15) ? 14 : 15;
				if ((free >> s) & 1u) add(b, 0, s);
				break;
			}
			case I_SNARE:
			case I_CLAP: {
				// clap : surtout des flams ; snare : surtout des ghosts ; roulement rare
				const float pFlam = instr == I_CLAP ? 0.5f : 0.35f;
				const float pNear = instr == I_CLAP ? 0.85f : 0.8f;
				if (type < pFlam) {  // flam avant un backbeat
					uint32_t src = b.acc[0] ? b.acc[0] : b.on[0];
					uint32_t cand = 0;
					for (int s = 1; s < 16; ++s)
						if (((src >> s) & 1u) && ((free >> (s - 1)) & 1u)) cand |= bit(s);
					int s = pickBit(cand, r1);
					if (s >= 0) add(b, 0, s - 1);
				} else if (type < pNear) {  // ghost voisin d'un coup
					int s = pickBit(b.on[0], r1);
					if (s >= 0) {
						static const int OFF[3] = {2, -2, 3};
						int first = (int)(r2 * 3.f) % 3;
						for (int k = 0; k < 3; ++k) {
							int t = s + OFF[(first + k) % 3];
							if (t >= 0 && t < 16 && ((free >> t) & 1u)) { add(b, 0, t); break; }
						}
					}
				} else {  // mini roulement en fin de mesure
					if (r2 < 0.5f) add(b, 0, 14);
					add(b, 0, 15);
				}
				break;
			}
			case I_HATS: {
				if (type < 0.25f) {  // déplacement d'un OH
					int s = pickBit(b.on[1], r1);
					if (s >= 0) {
						int t = s + (r2 < 0.5f ? 1 : -1);
						if (t < 0 || t > 15 || !((free >> t) & 1u)) t = s + (r2 < 0.5f ? -1 : 1);
						if (t >= 0 && t <= 15 && ((free >> t) & 1u)) {
							bool a = (b.acc[1] >> s) & 1u;
							remove(b, 1, s);
							add(b, 1, t, a);
						}
					}
				} else if (type < 0.6f) {  // paire de CH en doubles croches
					uint32_t cand = 0;
					for (int s = 0; s < 15; ++s)
						if (((b.on[0] >> s) & 1u) && ((free >> (s + 1)) & 1u)) cand |= bit(s);
					int s = pickBit(cand, r1);
					if (s >= 0) add(b, 0, s + 1);
				} else if (type < 0.8f) {  // suppression d'un CH normal
					int s = pickBit(b.on[0] & ~b.acc[0], r1);
					if (s >= 0) remove(b, 0, s);
				} else {  // accent déplacé
					int from = pickBit(b.acc[0], r1);
					int to = pickBit(b.on[0] & ~b.acc[0], r2);
					if (from >= 0 && to >= 0) {
						b.acc[0] &= ~bit(from);
						b.acc[0] |= bit(to);
					}
				}
				break;
			}
		}
	}

	static void applyFill(int instr, Bar& b, int level) {
		switch (instr) {
			case I_KICK:
				if (level == 1) add(b, 0, 15);
				else { add(b, 0, 10); add(b, 0, 14); add(b, 0, 15); }
				break;
			case I_SNARE:
				if (level == 1) { add(b, 0, 13); add(b, 0, 14); add(b, 0, 15, true); }
				else for (int s = 8; s < 16; ++s) add(b, 0, s, s == 12 || s == 15);
				break;
			case I_CLAP:
				if (level == 1) add(b, 0, 15);
				else { add(b, 0, 11); add(b, 0, 14); add(b, 0, 15, true); }
				break;
			case I_HATS:
				if (level == 1) {  // ouverture sur le dernier pas, vers la mesure suivante
					remove(b, 0, 15);
					add(b, 1, 15);
				} else {           // montée de CH puis OH accentué
					for (int s = 8; s < 14; ++s) { remove(b, 1, s); add(b, 0, s, s == 12); }
					remove(b, 0, 14); remove(b, 0, 15); remove(b, 1, 15);
					add(b, 1, 14, true);
				}
				break;
		}
	}

	// Mesure jouée par un instrument : base + Variation (ghosts, accents, mutations, fill).
	Bar buildBar(int instr, uint32_t barIdx) const {
		Bar b = buildBase(instr, barIdx);
		const float v = track[instr].variation;
		const uint32_t barSeed = hash32(seed ^ hash32(barIdx * 0x9E3779B9u + (uint32_t)instr * 0x85EBCA6Bu));

		if (v > 0.f) {
			// 1) ghosts et accents légers (décisions indépendantes par pas : monotone en v)
			const float low = clampf(v * 3.f, 0.f, 1.f);
			const float gp = 0.75f * low;
			for (int l = 0; l < 2; ++l)
				for (int s = 0; s < 16; ++s) {
					const float h = toUnit(hash32(barSeed + (uint32_t)(s * 2 + l) * 0x27D4EB2Fu));
					if (((b.ghost[l] >> s) & 1u) && h < gp) b.on[l] |= bit(s);
					else if ((s & 3) == 2 && ((b.on[l] & ~b.acc[l]) >> s & 1u) && h > 1.f - 0.12f * low)
						b.acc[l] |= bit(s);
				}
			// 2) mutations, tirages dans un ordre fixe
			Rng r(barSeed ^ 0xA511E9B3u);
			const float t2 = clampf((v - 1.f / 3.f) * 3.f, 0.f, 1.f);
			const float m1 = r.uniform(), m2 = r.uniform();
			Rng r1(r.next()), r2(r.next());
			if (m1 < 0.6f * t2) mutate(instr, b, r1);
			if (m2 < 0.25f * t2) mutate(instr, b, r2);
		}
		// 3) fill de fin de phrase (ou forcé par l'entrée Fill)
		const int fl = fillLevel(instr, barIdx, v);
		if (fl > 0) applyFill(instr, b, fl);

		// OH l'emporte sur CH au même pas ; un accent n'existe que sur un coup joué
		if (instr == I_HATS) b.on[0] &= ~b.on[1];
		for (int l = 0; l < 2; ++l) b.acc[l] &= b.on[l];
		return b;
	}

	// ---------------------------------------------------------------- lecture

	// Avance d'un pas et programme les déclenchements. stepPeriod sert à la longueur des gates.
	void tick(double stepPeriod) {
		if (!started) { started = true; step = 0; }
		else ++step;
		const int pos = (int)(step & 15u);
		const uint32_t barIdx = step >> 4;
		if (pos == 0) style = styleParam;
		if (fillBar >= 0 && (int64_t)barIdx > fillBar) fillBar = -1;

		for (int i = 0; i < NUM_INSTR; ++i) {
			const Bar b = buildBar(i, barIdx);
			const int lines = (i == I_HATS) ? 2 : 1;
			for (int l = 0; l < lines; ++l) {
				if (!((b.on[l] >> pos) & 1u)) continue;
				const int v = (i == I_HATS) ? (l == 0 ? V_CH : V_OH) : i;
				bool acc = (b.acc[l] >> pos) & 1u;
				float gateDur = (float)(stepPeriod * track[i].gate);
				if (gateDur < 0.002f) gateDur = 0.002f;
				schedule(v, acc, gateDur, pos);
			}
		}
	}

	void schedule(int v, bool acc, float gateDur, int pos) {
		float delay = 0.f;
		if (humanize > 0.f) {
			const float u1 = human.uniform(), u2 = human.uniform();
			// accents : un X peut perdre son accent, un x sur contretemps peut en gagner un
			const bool structural = (v == V_KICK && pos == 0);
			if (acc && !structural && u1 < 0.1f * humanize) acc = false;
			else if (!acc && (pos & 3) == 2 && u1 > 1.f - 0.1f * humanize) acc = true;
			// retard : snare et clap légèrement « en arrière »
			const float shape = (v == V_SNARE || v == V_CLAP) ? 0.35f + 0.65f * u2 : u2;
			delay = humanize * maxDelay(v) * shape;
		}
		VoiceState& vs = voice[v];
		if (vs.pending >= 0.f) fire(v, vs.pendAcc, vs.pendGate);
		if (delay <= 1e-5f) {
			vs.pending = -1.f;
			fire(v, acc, gateDur);
		} else {
			vs.pending = delay;
			vs.pendAcc = acc;
			vs.pendGate = gateDur;
		}
	}

	void fire(int v, bool acc, float gateDur) {
		VoiceState& vs = voice[v];
		vs.pending = -1.f;
		if (v == V_CH) {  // choke : CH coupe l'OH en cours
			voice[V_OH].gate = 0.f;
			voice[V_OH].gap = 0.f;
		}
		vs.gap = (vs.gate > 0.f) ? 0.001f : 0.f;
		vs.gate = gateDur;
		vs.acc = acc;
		vs.led = 0.05f;
	}

	// Avance les timers (déclenchements retardés, gates, LEDs).
	void process(float dt) {
		for (int v = 0; v < NUM_VOICES; ++v) {
			VoiceState& vs = voice[v];
			if (vs.pending >= 0.f) {
				vs.pending -= dt;
				if (vs.pending < 0.f) fire(v, vs.pendAcc, vs.pendGate);
			}
			if (vs.gap > 0.f) vs.gap -= dt;
			else if (vs.gate > 0.f) vs.gate -= dt;
			if (vs.led > 0.f) vs.led -= dt;
		}
	}

	bool gateOut(int v) const { return voice[v].gap <= 0.f && voice[v].gate > 0.f; }
	bool accentOut(int v) const { return gateOut(v) && voice[v].acc; }
	bool ledOn(int v) const { return voice[v].led > 0.f; }
};

}  // namespace groove
