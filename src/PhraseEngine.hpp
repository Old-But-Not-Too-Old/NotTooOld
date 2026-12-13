// PhraseEngine.hpp - melody + rhythm generation, plain C++11, no Rack dependency.
// Melody and rhythm are stored independently (melody per "slot", rhythm as hit masks) so that
// either one can be regenerated without touching the other.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace pe {

static const int MAX_BARS = 8;
static const int SLOTS = 16;     // melody slots per bar: slot = beat*4 + sub (ternary uses sub 0..2)

// ---------------------------------------------------------------- PRNG (xorshift32)
struct Rng {
	uint32_t s;
	Rng() : s(0x9E3779B9u) {}
	void seed(uint32_t v) {
		s = v ? v : 0x9E3779B9u;
		for (int i = 0; i < 4; i++) next();
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return (next() >> 8) * (1.f / 16777216.f); }   // [0,1)
	int range(int n) {
		int r = (int)(uni() * n);
		return r >= n ? n - 1 : r;
	}
	bool chance(float p) { return uni() < p; }
};

inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

// ---------------------------------------------------------------- scales
struct ScaleDef {
	const char* name;
	int n;
	int iv[7];
};

static const int NUM_SCALES = 24;
static const ScaleDef SCALES[NUM_SCALES] = {
	{"Major", 7, {0, 2, 4, 5, 7, 9, 11}},
	{"Minor", 7, {0, 2, 3, 5, 7, 8, 10}},
	{"Harm Min", 7, {0, 2, 3, 5, 7, 8, 11}},
	{"Mel Min", 7, {0, 2, 3, 5, 7, 9, 11}},
	{"Dorian", 7, {0, 2, 3, 5, 7, 9, 10}},
	{"Phrygian", 7, {0, 1, 3, 5, 7, 8, 10}},
	{"Lydian", 7, {0, 2, 4, 6, 7, 9, 11}},
	{"Mixolyd", 7, {0, 2, 4, 5, 7, 9, 10}},
	{"Locrian", 7, {0, 1, 3, 5, 6, 8, 10}},
	{"Pent Maj", 5, {0, 2, 4, 7, 9}},
	{"Pent Min", 5, {0, 3, 5, 7, 10}},
	{"Blues", 6, {0, 3, 5, 6, 7, 10}},
	{"Whole Tone", 6, {0, 2, 4, 6, 8, 10}},
	{"Hungar Min", 7, {0, 2, 3, 6, 7, 8, 11}},
	{"Phryg Dom", 7, {0, 1, 4, 5, 7, 8, 10}},
	{"Dbl Harm", 7, {0, 1, 4, 5, 7, 8, 11}},
	{"Neapol Min", 7, {0, 1, 3, 5, 7, 8, 11}},
	{"Hirajoshi", 5, {0, 2, 3, 7, 8}},
	{"In-Sen", 5, {0, 1, 5, 7, 10}},
	{"Iwato", 5, {0, 1, 5, 6, 10}},
	{"Yo", 5, {0, 2, 5, 7, 9}},
	{"Kumoi", 5, {0, 2, 3, 7, 9}},
	{"Persian", 7, {0, 1, 4, 5, 6, 8, 11}},
	{"Romanian", 7, {0, 2, 3, 6, 7, 9, 10}},
};

static const char* const ROOT_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

// ---------------------------------------------------------------- rhythm banks
// 'x' = hit, '.' = rest.  Binary: 16 steps (sixteenths).  Ternary: 12 steps (triplet eighths).
struct Pattern {
	const char* s;
	int family;   // 0 pulse, 1 syncopated/dotted/clave, 2 driving, 3 sparse
};

static const int BIN_N = 15;
static const Pattern BIN_BANK[BIN_N] = {
	{"x...x...x...x...", 0}, {"x.......x.......", 0}, {"x.x.x.x.x.x.x.x.", 0},
	{"x...x.x.x...x.x.", 0}, {"x.x.x...x.x.x...", 0},
	{"x..x..x.x..x..x.", 1}, {"x.....x.x.....x.", 1}, {"x..x..x...x.x...", 1},
	{"x..x...x..x.x...", 1},
	{"xxxxxxxxxxxxxxxx", 2}, {"x.xxx.xxx.xxx.xx", 2}, {"xxx.xxx.xxx.xxx.", 2},
	{"x...............", 3}, {"x.......x...x...", 3}, {"x...x...x.......", 3},
};

static const int TER_N = 11;
static const Pattern TER_BANK[TER_N] = {
	{"x..x..x..x..", 0}, {"xxxxxxxxxxxx", 2}, {"x.xx.xx.xx.x", 1}, {"x.....x.....", 3},
	{"x..x.xx..x.x", 1}, {"xxxx..xxxx..", 2}, {"x.xx..x.xx..", 1}, {"x.....x..x.x", 1},
	{"x...........", 3}, {"xx.xx.xx.xx.", 2}, {"x..x..xxx...", 1},
};

inline int patternSteps(bool ternary) { return ternary ? 12 : 16; }

inline int patternCount(const Pattern& p) {
	int c = 0;
	for (const char* q = p.s; *q; q++)
		if (*q == 'x') c++;
	return c;
}

inline float patternDensity(const Pattern& p, bool ternary) {
	return (float)patternCount(p) / (float)patternSteps(ternary);
}

// importance of a step for the "skip" rule: 0 = essential ... 4 = most expendable
inline int stepPriority(bool ternary, int i) {
	if (ternary) {
		if (i == 0) return 0;
		if (i % 6 == 0) return 1;
		if (i % 3 == 0) return 2;
		return (i % 3 == 1) ? 3 : 4;
	}
	if (i == 0) return 0;
	if (i % 8 == 0) return 1;
	if (i % 4 == 0) return 2;
	if (i % 2 == 0) return 3;
	return 4;
}

// ---------------------------------------------------------------- phrase data
struct Phrase {
	// melody (per bar, per slot)
	uint8_t note[MAX_BARS][SLOTS];   // MIDI note
	uint8_t alt[MAX_BARS][SLOTS];    // alternative note used when the note "evolves"
	float evoR[MAX_BARS][SLOTS];     // fixed random threshold: evolves when evoR < probability
	// rhythm (per bar)
	bool ternary[MAX_BARS];
	uint8_t pat[MAX_BARS];
	uint16_t hit[MAX_BARS];          // bit i = hit on grid step i
	float skipR[MAX_BARS][SLOTS];    // fixed random tie-break for the skip rule

	Phrase() {
		memset(note, 60, sizeof(note));
		memset(alt, 60, sizeof(alt));
		memset(evoR, 0, sizeof(evoR));
		memset(ternary, 0, sizeof(ternary));
		memset(pat, 0, sizeof(pat));
		memset(hit, 0, sizeof(hit));
		memset(skipR, 0, sizeof(skipR));
		for (int m = 0; m < MAX_BARS; m++) {
			hit[m] = 1;
			for (int s = 0; s < SLOTS; s++) skipR[m][s] = 0.5f;
		}
	}
};

struct MelodyParams {
	int root;    // 0..11
	int scale;   // 0..23
	int lo, hi;  // MIDI range (inclusive)
	int bars;    // loop length at generation time (cadence goes on the last bar)
	MelodyParams() : root(0), scale(0), lo(48), hi(72), bars(4) {}
};

struct RhythmParams {
	bool ternary;   // base grid
	float cross;    // probability that a bar uses the other grid
	float vary;     // probability that neighbouring bars differ
	RhythmParams() : ternary(false), cross(0.f), vary(0.f) {}
};

// ---------------------------------------------------------------- melody
struct Pool {
	int n;
	uint8_t midi[128];
	bool stable[128];   // root, minor/major third, fifth: good on strong beats
	bool tonic[128];
	bool fifth[128];
};

inline void buildPool(Pool& P, int root, int scale, int lo, int hi) {
	const ScaleDef& sd = SCALES[clampi(scale, 0, NUM_SCALES - 1)];
	bool in[12];
	for (int i = 0; i < 12; i++) in[i] = false;
	for (int k = 0; k < sd.n; k++) in[sd.iv[k]] = true;
	P.n = 0;
	for (int m = clampi(lo, 0, 127); m <= clampi(hi, 0, 127); m++) {
		int pc = ((m - root) % 12 + 12) % 12;
		if (!in[pc]) continue;
		P.midi[P.n] = (uint8_t) m;
		P.stable[P.n] = (pc == 0 || pc == 3 || pc == 4 || pc == 7) && in[pc];
		P.tonic[P.n] = (pc == 0);
		P.fifth[P.n] = (pc == 7);
		P.n++;
	}
	if (P.n == 0) {   // cannot happen with a >= 1 octave range, but stay safe
		P.midi[0] = (uint8_t) clampi(lo, 0, 127);
		P.stable[0] = P.tonic[0] = true;
		P.fifth[0] = false;
		P.n = 1;
	}
}

// random walk: mostly conjunct (|step| <= 3 degrees), arch contour, stable degrees on strong beats
inline void genBar(const Pool& P, Rng& r, int* out, int start, int dir, bool keepStart) {
	int N = P.n, cur = clampi(start, 0, N - 1);
	for (int s = 0; s < SLOTS; s++) {
		if (!(s == 0 && keepStart)) {
			float u = r.uni();
			int d = (u < 0.12f) ? 0 : (u < 0.70f ? 1 : (u < 0.92f ? 2 : 3));
			int bias = (s < 8) ? dir : -dir;   // rise in the first half, fall in the second
			if (d) d *= r.chance(0.62f) ? bias : -bias;
			cur = clampi(cur + d, 0, N - 1);
			if (s % 4 == 0 && !P.stable[cur]) {
				int c1 = cur + bias, c2 = cur - bias;
				if (c1 >= 0 && c1 < N && P.stable[c1]) cur = c1;
				else if (c2 >= 0 && c2 < N && P.stable[c2]) cur = c2;
			}
		}
		out[s] = cur;
	}
}

inline int nearestFlag(const Pool& P, int from, bool wantFifth) {
	int best = -1, bd = 1 << 20;
	for (int i = 0; i < P.n; i++) {
		bool ok = wantFifth ? P.fifth[i] : P.tonic[i];
		if (!ok) continue;
		int d = from > i ? from - i : i - from;
		if (d < bd) { bd = d; best = i; }
	}
	return best;
}

inline int nearestIndex(const Pool& P, int midi) {
	int best = 0, bd = 1 << 20;
	for (int i = 0; i < P.n; i++) {
		int d = P.midi[i] > midi ? P.midi[i] - midi : midi - P.midi[i];
		if (d < bd) { bd = d; best = i; }
	}
	return best;
}

// starting note: a tonic as close as possible to the middle of the range
inline int startIndex(const Pool& P) {
	int centre = P.n / 2, start = centre, best = 1 << 20;
	for (int i = 0; i < P.n; i++) {
		if (!P.tonic[i]) continue;
		int d = i > centre ? i - centre : centre - i;
		if (d < best) { best = d; start = i; }
	}
	return start;
}

// cadence: the bar ends on the tonic (70%) or the fifth, approached by a stable degree
inline void applyCadence(const Pool& P, Rng& r, int* B) {
	const int N = P.n;
	int prev = B[11];
	int target = nearestFlag(P, prev, !r.chance(0.7f));
	if (target < 0) target = nearestFlag(P, prev, false);
	if (target < 0) target = prev;
	int app = prev, bd = 1 << 20;
	for (int i = 0; i < N; i++) {
		int d = i > prev ? i - prev : prev - i;
		if (P.stable[i] && d < bd) { bd = d; app = i; }
	}
	B[12] = B[13] = app;
	B[14] = B[15] = target;   // ternary bars end on slot 14, binary bars on slot 15
}

// stores one bar: MIDI notes, alternative notes (evolution) and fixed evolution thresholds
inline void storeBar(Phrase& ph, const Pool& P, Rng& r, int m, const int* bar) {
	const int N = P.n;
	for (int s = 0; s < SLOTS; s++) {
		int idx = bar[s];
		int d = r.chance(0.6f) ? 1 : 2;
		int sg = r.chance(0.5f) ? 1 : -1;
		int a = clampi(idx + d * sg, 0, N - 1);
		if (a == idx) a = clampi(idx - d * sg, 0, N - 1);
		ph.note[m][s] = P.midi[idx];
		ph.alt[m][s] = P.midi[a];
		ph.evoR[m][s] = r.uni();
	}
}

inline void generateMelody(Phrase& ph, const MelodyParams& mp, uint32_t seed) {
	Rng r;
	r.seed(seed);
	Pool P;
	buildPool(P, mp.root, mp.scale, mp.lo, mp.hi);
	const int N = P.n;
	const int start = startIndex(P);

	int bar[MAX_BARS][SLOTS];
	int A[SLOTS];
	int dirA = r.chance(0.5f) ? 1 : -1;
	genBar(P, r, A, start, dirA, true);

	// form A A' B A (repeated for longer loops)
	for (int m = 0; m < MAX_BARS; m++) {
		int g = m % 4;
		if (g == 0 || g == 3) {
			memcpy(bar[m], A, sizeof(A));
		}
		else if (g == 1) {
			memcpy(bar[m], A, sizeof(A));
			for (int k = 0; k < 3; k++) {
				int s = 1 + r.range(SLOTS - 1);
				bar[m][s] = clampi(bar[m][s] + (r.chance(0.5f) ? 1 : -1), 0, N - 1);
			}
		}
		else {
			genBar(P, r, bar[m], bar[m - 1][SLOTS - 1], -dirA, false);
		}
	}

	applyCadence(P, r, bar[clampi(mp.bars, 1, MAX_BARS) - 1]);
	for (int m = 0; m < MAX_BARS; m++) storeBar(ph, P, r, m, bar[m]);
}

// Regenerates the melody of ONE bar (Freeze mode). It uses the parameters the phrase was generated
// with, so the other bars stay consistent; live root / scale / range changes are applied at playback.
inline void regenMelodyBar(Phrase& ph, const MelodyParams& mp, uint32_t seed, int m) {
	m = clampi(m, 0, MAX_BARS - 1);
	Rng r;
	r.seed(seed);
	Pool P;
	buildPool(P, mp.root, mp.scale, mp.lo, mp.hi);
	int bar[SLOTS];
	int dir = r.chance(0.5f) ? 1 : -1;
	if (m == 0) genBar(P, r, bar, startIndex(P), dir, true);
	else genBar(P, r, bar, nearestIndex(P, ph.note[m - 1][SLOTS - 1]), dir, false);
	if (m == clampi(mp.bars, 1, MAX_BARS) - 1) applyCadence(P, r, bar);
	storeBar(ph, P, r, m, bar);
}

// ---------------------------------------------------------------- rhythm
inline int pickNeighbour(const Pattern* bank, int n, bool ter, int prev, float vary, Rng& r) {
	if (vary <= 0.f || !r.chance(vary)) return prev;       // 0 % -> every bar identical
	int cand[16], c = 0;
	int pd = patternCount(bank[prev]);
	for (int j = 0; j < n; j++) {
		if (j == prev) continue;
		if (vary <= 0.5f) {                                  // up to 50 %: stay in the same family
			int dd = patternCount(bank[j]) - pd;
			if (bank[j].family == bank[prev].family || (dd >= -3 && dd <= 3)) cand[c++] = j;
		}
		else {
			cand[c++] = j;                                   // beyond 50 %: anything goes
		}
	}
	(void) ter;
	return c ? cand[r.range(c)] : prev;
}

inline int pickByDensity(const Pattern* bank, int n, bool ter, float dens, Rng& r) {
	int b1 = 0, b2 = 0;
	float d1 = 1e9f, d2 = 1e9f;
	for (int j = 0; j < n; j++) {
		float d = patternDensity(bank[j], ter) - dens;
		if (d < 0) d = -d;
		if (d < d1) { d2 = d1; b2 = b1; d1 = d; b1 = j; }
		else if (d < d2) { d2 = d; b2 = j; }
	}
	return r.chance(0.5f) ? b1 : b2;
}

inline void generateRhythm(Phrase& ph, const RhythmParams& rp, uint32_t seed) {
	Rng r;
	r.seed(seed);
	bool prevTer = rp.ternary;
	int prev = 0;
	for (int m = 0; m < MAX_BARS; m++) {
		bool ter = rp.ternary;
		if (r.chance(rp.cross)) ter = !ter;
		const Pattern* bank = ter ? TER_BANK : BIN_BANK;
		const int n = ter ? TER_N : BIN_N;
		int p;
		if (m == 0) {
			int tries = 0;
			do { p = r.range(n); } while (patternCount(bank[p]) <= 2 && tries++ < 6);
		}
		else if (ter != prevTer) {
			const Pattern* pb = prevTer ? TER_BANK : BIN_BANK;
			p = pickByDensity(bank, n, ter, patternDensity(pb[prev], prevTer), r);
		}
		else {
			p = pickNeighbour(bank, n, ter, prev, rp.vary, r);
		}
		uint16_t mask = 0;
		const char* s = bank[p].s;
		for (int i = 0; s[i]; i++)
			if (s[i] == 'x') mask |= (uint16_t)(1u << i);
		ph.ternary[m] = ter;
		ph.pat[m] = (uint8_t) p;
		ph.hit[m] = mask;
		for (int i = 0; i < SLOTS; i++) ph.skipR[m][i] = r.uni();
		prev = p;
		prevTer = ter;
	}
}

// Regenerates the rhythm of ONE bar (Freeze mode). The new pattern always differs from the current
// one: a neighbour (same family / similar density) up to 50 % "vary", anything beyond.
inline void regenRhythmBar(Phrase& ph, const RhythmParams& rp, uint32_t seed, int m) {
	m = clampi(m, 0, MAX_BARS - 1);
	Rng r;
	r.seed(seed);
	const bool curTer = ph.ternary[m];
	const int cur = ph.pat[m];
	bool ter = rp.ternary;
	if (r.chance(rp.cross)) ter = !ter;
	const Pattern* bank = ter ? TER_BANK : BIN_BANK;
	const int n = ter ? TER_N : BIN_N;
	const Pattern* cb = curTer ? TER_BANK : BIN_BANK;
	int p;
	if (ter != curTer) {
		p = pickByDensity(bank, n, ter, patternDensity(cb[cur], curTer), r);
	}
	else {
		int cand[16], c = 0;
		const int pd = patternCount(bank[cur]);
		for (int j = 0; j < n; j++) {
			if (j == cur) continue;
			int dd = patternCount(bank[j]) - pd;
			if (rp.vary > 0.5f || bank[j].family == bank[cur].family || (dd >= -3 && dd <= 3)) cand[c++] = j;
		}
		if (!c)
			for (int j = 0; j < n; j++)
				if (j != cur) cand[c++] = j;
		p = c ? cand[r.range(c)] : cur;
	}
	uint16_t mask = 0;
	const char* sp = bank[p].s;
	for (int i = 0; sp[i]; i++)
		if (sp[i] == 'x') mask |= (uint16_t)(1u << i);
	ph.ternary[m] = ter;
	ph.pat[m] = (uint8_t) p;
	ph.hit[m] = mask;
	for (int i = 0; i < SLOTS; i++) ph.skipR[m][i] = r.uni();
}

// ---------------------------------------------------------------- live adaptation (playback time)
// The stored phrase is never modified. Each played note is derived from the "source" note and the
// parameters it was generated with (gen) and the parameters currently applied (cur), so going back
// to the original settings gives back the original melody exactly.
inline bool inScale(int midi, int root, int scale) {
	const ScaleDef& sd = SCALES[clampi(scale, 0, NUM_SCALES - 1)];
	int pc = ((midi - root) % 12 + 12) % 12;
	for (int k = 0; k < sd.n; k++)
		if (sd.iv[k] == pc) return true;
	return false;
}

// nearest note of the scale (any octave); on a tie the lower note wins
inline int snapToScale(int midi, int root, int scale) {
	for (int k = 0; k <= 6; k++) {
		if (inScale(midi - k, root, scale)) return midi - k;
		if (k && inScale(midi + k, root, scale)) return midi + k;
	}
	return midi;
}

// 1) remap the generation range onto the current MIN/MAX range, 2) transpose by the root change
// (shortest way, -5..+6 semitones), 3) snap on the current scale, 4) fold back into the range by
// octaves, 5) external transpose (semitones) then snap again so that it stays in the scale.
inline int adaptNote(int note, const MelodyParams& gen, const MelodyParams& cur, int transposeSemis) {
	int span0 = gen.hi - gen.lo, span1 = cur.hi - cur.lo;
	int n = note;
	if (gen.lo != cur.lo || span0 != span1) {
		float f = (span0 > 0) ? (float)(note - gen.lo) * (float) span1 / (float) span0 : 0.f;
		n = cur.lo + (int)(f + (f >= 0.f ? 0.5f : -0.5f));
	}
	int diff = cur.root - gen.root;
	int d = (((diff + 5) % 12) + 12) % 12 - 5;
	n = snapToScale(n + d, cur.root, cur.scale);
	while (n > cur.hi && n - 12 >= 0) n -= 12;
	while (n < cur.lo && n + 12 <= 127) n += 12;
	if (transposeSemis != 0)
		n = snapToScale(n + transposeSemis, cur.root, cur.scale);
	return clampi(n, 0, 127);
}

}   // namespace pe
