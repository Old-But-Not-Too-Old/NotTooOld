// Rumble - reglages, groove, lignes de basse, tirages, derive, fills et horloge.
// C++11, sans dependance a Rack, aucune allocation. Spec : docs/Specs/Rumble_Specs.md
// License: GPL-3.0-or-later (see LICENSE)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rumble {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 2463534242u) : s(seed ? seed : 1u) {}
	uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
	float u() { return (float)(next() >> 8) * (1.f / 16777216.f); }              // [0, 1[
	float range(float a, float b) { return a + (b - a) * u(); }
	int below(int n) { return std::min(n - 1, (int)(u() * (float)n)); }
};

// ---------------------------------------------------------------- Reglages (potards)
struct Settings {
	float source = 1.f;      // 0 reverbe, 1 delay, 2 synthe
	float groove = 1.f;      // 0..5, position dans SHAPES
	float gate = 1.f;        // 0.5..1
	float decay = 0.72f;     // gain de boucle de la reverbe, 0.4..0.9
	float repeats = 0.f;     // delay : 0 repetitions egales, 1 de plus en plus faibles et sombres
	float drive = 0.35f;     // 0..1
	float cutoff = 130.f;    // Hz, 80..300
	float color = 0.5f;      // synthe : 0 rond, 1 riche
	float duck = 1.f;        // 0..1
	float release = 0.09f;   // s, 0.05..0.3
	float tune = 49.f;       // Hz
	float trim[4] = {0.f, 0.f, 0.f, 0.f};   // retouche du groove inscrite par une memoire
};

static const int NUM_SHAPES = 6;
inline const float* shape(int i) {
	static const float S[NUM_SHAPES][4] = {
		{1.f, 1.f, 1.f, 1.f},      // plat
		{0.f, .45f, .7f, 1.f},     // montant
		{0.f, 1.f, .2f, 1.f},      // galop
		{0.f, .25f, 1.f, .35f},    // syncope
		{0.f, 0.f, 1.f, 0.f},      // contretemps
		{0.f, 0.f, 1.f, 1.f}};     // fin de temps
	return S[i];
}
inline void grooveLevels(float pos, float g[4]) {
	pos = clampf(pos, 0.f, (float)(NUM_SHAPES - 1));
	int a = std::min((int)pos, NUM_SHAPES - 2);
	float f = pos - (float)a;
	for (int i = 0; i < 4; i++) g[i] = shape(a)[i] + (shape(a + 1)[i] - shape(a)[i]) * f;
}

// Tirage de NEW. DUCK et TUNE sont conserves.
inline Settings drawSettings(const Settings& cur, Rng& r) {
	Settings s = cur;
	for (float& t : s.trim) t = 0.f;
	// Entre 1.25 et 1.7 (delay + synthe) le son est celui d'un fill : jamais tire
	s.source = r.range(.35f, 1.7f);
	if (s.source > 1.25f) s.source = 1.7f + (s.source - 1.25f) * (.3f / .45f);
	s.groove = clampf((float)r.below(NUM_SHAPES) + r.range(-.15f, .15f), 0.f, (float)(NUM_SHAPES - 1));
	s.gate = r.u() < .6f ? 1.f : r.range(.6f, .9f);
	s.decay = r.range(.5f, .85f);
	s.drive = r.range(.15f, .75f);
	s.cutoff = 100.f * std::pow(2.2f, r.u());
	s.color = r.range(.2f, 1.f);
	s.release = r.range(.05f, .2f);
	s.repeats = r.u() < .5f ? 0.f : r.range(.2f, .6f);
	if (s.source > 1.25f) {
		s.gate = std::max(s.gate, .8f);
		s.cutoff = std::max(s.cutoff, 170.f);
		s.drive = std::max(s.drive, .4f);
		s.color = std::max(s.color, .9f);
	}
	return s;
}

// ---------------------------------------------------------------- Lignes de basse
enum Scale { MINOR, PHRYGIAN, PENTA, NUM_SCALES };

struct Line {
	int8_t semi[16];
	float vel[16];
	Line() { for (int i = 0; i < 16; i++) { semi[i] = 0; vel[i] = (i & 3) ? 1.f : 0.f; } }

	// Motif d'un temps repete, reponse au 4e temps, parfois une seule note changee au 2e.
	void draw(Rng& r, int scale, float amount) {
		static const int8_t NOTES[NUM_SCALES][7] = {{-4, -2, 0, 2, 3, 5, 7}, {-4, -2, 0, 1, 3, 5, 7}, {-2, 0, 3, 5, 7, 7, 7}};
		scale = std::max(0, std::min((int)NUM_SCALES - 1, scale));
		amount = clampf(amount, 0.f, 1.f);
		const int8_t* sc = NOTES[scale];
		const int n = scale == PENTA ? 5 : 7, root = scale == PENTA ? 1 : 2;
		int m[4] = {root, root, root, root};
		float v[4] = {0.f, 1.f, 1.f, 1.f};
		int cur = root;
		for (int i = 1; i < 4; i++) { cur = m[i] = pick(r, sc, n, root, cur, amount); v[i] = r.range(.7f, 1.f); }
		if (m[1] != root && m[2] != root && m[3] != root) m[3] = root;
		if (r.u() < .55f) v[1 + r.below(2)] = 0.f;
		for (int s = 0; s < 16; s++) { semi[s] = sc[m[s & 3]]; vel[s] = v[s & 3]; }
		if (r.u() < .3f * amount) {
			int i = 1 + r.below(3);
			semi[4 + i] = sc[pick(r, sc, n, root, m[i], amount)];
		}
		for (int i = 1, prev = root; i < 4; i++)
			if (r.u() < .75f) {
				prev = pick(r, sc, n, root, prev, amount);
				semi[12 + i] = sc[prev];
				vel[12 + i] = r.range(.75f, 1.f);
			}
		limitLeaps();
	}

	// Pas de saut de plus d'une quarte entre deux notes voisines (ligne 17.4 du prototype)
	void limitLeaps() {
		int last = 0, at = -1;
		for (int s = 0; s < 16; s++) {
			if (!(s & 3)) { semi[s] = 0; continue; }
			if (vel[s] == 0.f) continue;
			if (std::abs(semi[s] - last) > 5) {
				if (semi[s] == 0 && at >= 0) semi[at] = 5;     // quinte -> fondamentale : la quinte devient quarte
				else semi[s] = last > 5 ? 5 : 0;
			}
			last = semi[s];
			at = s;
		}
	}

private:
	static int pick(Rng& r, const int8_t*, int n, int root, int from, float amount) {
		if (r.u() >= amount) return root;
		int d = (r.u() < .5f ? -1 : 1) * (r.u() < .7f ? 1 : 2);
		return std::max(0, std::min(n - 1, from + d));
	}
};

// ---------------------------------------------------------------- Variation
enum FillType { FILL_OFF, FILL_DENSE, FILL_RISE, FILL_ALTERNATE };

struct VarParams {
	float mutate = 0.f;         // 0..1
	int every = 8;              // mesures entre deux changements
	int fillType = FILL_OFF;    // fill automatique a la fin de chaque cycle de EVERY
	int fillSteps = 16;         // duree du fill automatique : 8, 16 ou 32 doubles croches
	bool fillHeld = false;      // bouton ou gate FILL
	bool hold = false;          // garde la derive en cours
	bool holdFill = false;      // garde le fill en cours
	float fillMutate = 0.f;     // 0 : toujours le meme fill ; 1 : un nouveau a chaque fois
	float notes = .45f;
	int scale = MINOR;
};

// Ce que joue le son pour la double croche en cours
struct Step {
	Settings s;
	Settings base;          // potards au moment du calcul (voir Rumble::live)
	float g = 0.f;          // niveau de la double croche
	float levels[4] = {0.f, 0.f, 0.f, 0.f};   // les 4 niveaux du temps (ecran)
	float comp = 1.f;       // compensation de niveau du groove
	float boost = 1.f;      // surcroit de niveau du fill
	int semi = 0;
	float vel = 1.f;
	int fill = FILL_OFF;    // type du fill en cours
};

// Le fill dense : sa ligne et sa couleur. RISE en prend l'ampleur (riseOct, riseDrive).
struct FillSound {
	Line line;
	float source = 1.5f, drive = .45f, cutoff = 170.f, riseOct = 1.2f, riseDrive = .4f;
	float g[4] = {0.f, .9f, 1.f, .95f};

	void draw(Rng& r) {
		line.draw(r, PENTA, .8f);
		source = r.range(1.4f, 1.6f); drive = r.range(.4f, .6f); cutoff = r.range(165.f, 230.f);
		riseOct = r.range(1.f, 1.5f); riseDrive = r.range(.3f, .5f);
		for (int i = 1; i < 4; i++) g[i] = r.range(.75f, 1.f);
	}
	// S'ecarte de `base` : amount = part de la ligne et de la couleur qui change
	void vary(const FillSound& base, Rng& r, float amount) {
		*this = base;
		if (amount <= 0.f) return;
		FillSound n; n.draw(r);
		for (int b = 0; b < 4; b++)
			if (r.u() < amount) for (int i = 4 * b; i < 4 * b + 4; i++) { line.semi[i] = n.line.semi[i]; line.vel[i] = n.line.vel[i]; }
		line.limitLeaps();
		auto mix = [amount](float& x, float y) { x += (y - x) * amount; };
		mix(source, n.source); mix(drive, n.drive); mix(cutoff, n.cutoff); mix(riseOct, n.riseOct); mix(riseDrive, n.riseDrive);
		for (int i = 1; i < 4; i++) mix(g[i], n.g[i]);
	}
};

// Une memoire : tout ce qui fait le son. La derive entendue est inscrite dans `s`.
struct Memory { bool used = false; Settings s; Line line; FillSound fill; };

// Ce que HOLD garde en plus des potards (enregistre avec le patch)
struct Drift { float src = 0.f, cut = 0.f, drive = 0.f, g[4] = {0.f, 0.f, 0.f, 0.f}, amount = 0.f; };

class Variation {
public:
	enum { MEMORIES = 8 };
	Line line;
	FillSound fillBase, fillNow;
	Drift dr;
	Memory memory[MEMORIES];

	explicit Variation(uint32_t seed = 1u) : rng(seed * 2654435761u + 1u) { newFill(); }

	void requestNew() { wantNew = true; }
	void requestLine() { wantLine = true; }
	void requestFill() { wantFill = true; }
	void requestRecall(int i) { if (i >= 0 && i < MEMORIES && memory[i].used) wantMem = i; }
	bool newPending() const { return wantNew; }
	bool linePending() const { return wantLine; }
	bool fillPending() const { return wantFill; }
	int recallPending() const { return wantMem; }
	int lastRecalled() const { return lastMem; }
	bool pending() const { return wantNew || wantLine || wantFill || wantMem >= 0; }
	bool newReady() const { return haveNew; }

	void newFill() { fillBase.draw(rng); fillNow = fillBase; }

	// Tirages et rappels demandes : au debut d'une mesure, ou tout de suite si l'horloge est arretee.
	// Vrai si le rumble lui-meme a change.
	bool applyRequests(const Settings& knobs, const VarParams& v) {
		if (!pending()) return false;
		remember(knobs, wantMem >= 0);
		bool changed = wantNew || wantMem >= 0;
		if (wantMem >= 0) {
			const Memory& m = memory[wantMem];
			drawn = m.s; drawn.tune = knobs.tune;
			line = m.line; fillBase = fillNow = m.fill;
			drawnFull = true; haveNew = true; lastMem = wantMem;
		}
		else if (wantNew) { drawn = drawSettings(knobs, rng); drawnFull = false; haveNew = true; lastMem = -1; }
		if (changed) dr = Drift();       // on entend d'abord exactement ce que montrent les potards
		if (wantLine) { line.draw(rng, v.scale, v.notes); lastMem = -1; }
		if (wantFill) { newFill(); lastMem = -1; }
		wantNew = wantLine = wantFill = false; wantMem = -1;
		return changed;
	}
	// Enregistre ce qu'on entend (hors fill en cours) : la derive est inscrite dans les reglages.
	void store(int i, const Settings& knobs) {
		if (i < 0 || i >= MEMORIES) return;
		Memory& m = memory[i];
		float g[4], shape[4];
		m.s = drifted(knobs, g);
		grooveLevels(knobs.groove, shape);
		for (int k = 0; k < 4; k++) m.s.trim[k] = g[k] - shape[k];
		m.line = line; m.fill = fillNow; m.used = true;
		lastMem = i;
	}
	// BACK : annule le dernier tirage ou rappel. Faux s'il n'y a rien a annuler.
	// full : DUCK aussi est a remettre (seul un rappel le change).
	bool back(Settings& out, bool* full = nullptr) {
		if (!histCount) return false;
		histCount--; histPos = (histPos + HISTORY - 1) % HISTORY;
		const Snapshot& h = hist[histPos];
		out = h.s; line = h.l; fillBase = h.base; fillNow = h.now; dr = h.dr; lastMem = h.mem;
		if (full) *full = h.full;
		wantNew = wantLine = wantFill = haveNew = false; wantMem = -1;
		return true;
	}
	bool canGoBack() const { return histCount > 0; }
	void forget() { histCount = 0; wantNew = wantLine = wantFill = haveNew = false; wantMem = lastMem = -1; }
	// Vrai une fois quand NEW ou un rappel a ete applique : les potards doivent prendre ces valeurs.
	bool takeNew(Settings& out, bool* full = nullptr) {
		if (!haveNew) return false;
		haveNew = false; out = drawn;
		if (full) *full = drawnFull;
		return true;
	}
	void restart(bool hold = false) { if (!hold) dr = Drift(); cycle = 0; fillWas = FILL_OFF; }
	int changes() const { return cycle; }

	// A appeler au debut de chaque double croche. `index` compte depuis le debut (RESET).
	Step step(int64_t index, const Settings& knobs, const VarParams& v) {
		Settings base = knobs;
		int inBar = (int)(index & 15);
		int64_t cyc = (int64_t)std::max(1, v.every) * 16;
		int inCycle = (int)(index % cyc);
		if (inBar == 0) {
			bool changed = applyRequests(knobs, v);
			if (inCycle == 0 && index > 0) { cycle++; if (!v.hold && !changed) drift(); }
		}
		// HOLD garde aussi l'ampleur : tourner MUTATE n'agit qu'une fois HOLD relache
		if (!v.hold) dr.amount = clampf(v.mutate, 0.f, 1.f);
		if (haveNew) base = drawn;

		Step o;
		o.base = base;
		float g[4];
		o.s = drifted(base, g);

		// Fill : automatique en fin de cycle, ou tenu a la main
		int len = fillLength(v);
		int left = (int)cyc - inCycle, type = FILL_OFF;
		float u = 0.f;
		if (v.fillHeld) {
			if (fillWas == FILL_OFF) heldFrom = index;
			type = v.fillType == FILL_RISE ? FILL_RISE : FILL_DENSE;
			if (v.fillType == FILL_ALTERNATE && (cycle & 1)) type = FILL_RISE;
			u = std::min(1.f, (float)(index - heldFrom + 1) / 16.f);
		}
		else if (v.fillType != FILL_OFF && left <= len) {
			type = nextFill(v);
			u = (float)(len - left + 1) / (float)len;
		}
		if (type != FILL_OFF && fillWas == FILL_OFF && !v.holdFill) fillNow.vary(fillBase, rng, clampf(v.fillMutate, 0.f, 1.f));
		fillWas = type;
		o.fill = type;

		const Line* ln = &line;
		if (type == FILL_DENSE) {
			ln = &fillNow.line;
			o.s.source = fillNow.source;
			o.s.gate = std::max(o.s.gate, .85f);
			o.s.cutoff = std::max(o.s.cutoff, fillNow.cutoff);
			o.s.drive = std::max(o.s.drive, fillNow.drive);
			for (int i = 0; i < 4; i++) g[i] = fillNow.g[i];
		}
		else if (type == FILL_RISE) {
			// le son de depart s'ouvre peu a peu, le groove se remplit
			o.s.cutoff = clampf(o.s.cutoff * std::pow(2.f, fillNow.riseOct * u), 80.f, 300.f);
			o.s.drive = clampf(o.s.drive + fillNow.riseDrive * u, 0.f, 1.f);
			o.s.gate += (1.f - o.s.gate) * u;
			for (int i = 1; i < 4; i++) g[i] += (1.f - g[i]) * u;
			o.boost = 1.f + .3f * u;       // +2.3 dB a la fin
		}

		int q = inBar & 3;
		o.g = g[q];
		for (int i = 0; i < 4; i++) o.levels[i] = g[i];
		// Un groove a une seule note est joue plus fort qu'un groove plein
		float e = (g[0] * g[0] * .3f + g[1] * g[1] + g[2] * g[2] + g[3] * g[3]) / 3.f * o.s.gate;
		o.comp = clampf(1.f / std::sqrt(std::max(e, .05f)), .8f, 1.8f) * repeatsComp(o.s, g);
		o.semi = ln->semi[inBar];
		o.vel = ln->vel[inBar];
		// Silence de la ligne sur l'appui principal du groove (contretemps...) : il ne resterait
		// presque rien du temps, la note est donc jouee
		if (q > 0 && o.vel <= 0.f && g[q] >= std::max(g[1], std::max(g[2], g[3]))) {
			float sum = 0.f, kept = 0.f;
			for (int i = 1; i < 4; i++) { float x = g[i] * g[i], w = ln->vel[inBar - q + i]; sum += x; kept += x * w * w; }
			if (kept < .35f * sum) o.vel = .85f;
		}
		return o;
	}

	// Pour l'ecran : duree et type du prochain fill automatique
	static int fillLength(const VarParams& v) { return std::min(std::max(1, v.fillSteps), std::max(1, v.every) * 16); }
	int nextFill(const VarParams& v) const { return v.fillType == FILL_ALTERNATE ? ((cycle & 1) ? FILL_RISE : FILL_DENSE) : v.fillType; }

private:
	enum { HISTORY = 8 };
	struct Snapshot { Settings s; Line l; FillSound base, now; Drift dr; int mem = -1; bool full = false; };
	Snapshot hist[HISTORY];
	int histPos = 0, histCount = 0;
	void remember(const Settings& s, bool full) {
		Snapshot& h = hist[histPos];
		h.s = s; h.l = line; h.base = fillBase; h.now = fillNow; h.dr = dr; h.mem = lastMem; h.full = full;
		histPos = (histPos + 1) % HISTORY;
		histCount = std::min((int)HISTORY, histCount + 1);
	}
	// REPEATS affaiblit les dernieres repetitions : un groove qui ne garde qu'elles est remonte
	static float repeatsComp(const Settings& s, const float g[4]) {
		float share = std::max(0.f, 1.f - std::fabs(s.source - 1.f)), a = clampf(s.repeats, 0.f, 1.f);
		if (a <= 0.f || share <= 0.f) return 1.f;
		float all = 0.f, kept = 0.f, sum = 0.f;
		for (int i = 1; i < 4; i++) {
			float w = 1.f - share + share * std::pow(.45f, a * (float)(i - 1));
			all += w * w; sum += g[i] * g[i]; kept += g[i] * g[i] * w * w;
		}
		return clampf(std::sqrt(all / 3.f * sum / std::max(kept, 1e-3f)), .7f, 2.2f);
	}
	// Reglages et groove avec la derive en cours
	Settings drifted(const Settings& base, float g[4]) const {
		Settings s = base;
		const float a = dr.amount;
		grooveLevels(base.groove, g);
		for (int i = 0; i < 4; i++) g[i] = clampf(g[i] + base.trim[i], 0.f, 1.f);
		if (a <= 0.f) return s;
		s.source = clampf(base.source + a * dr.src, 0.f, 2.f);
		// la derive n'entre pas dans la zone delay + synthe : c'est la couleur des fills
		if (base.source <= 1.25f) s.source = std::min(s.source, 1.25f);
		else if (base.source >= 1.7f) s.source = std::max(s.source, 1.7f);
		else s.source = clampf(s.source, 1.25f, 1.7f);
		s.cutoff = clampf(base.cutoff * std::pow(2.f, a * dr.cut), 80.f, 300.f);
		s.drive = clampf(base.drive + a * dr.drive, 0.f, 1.f);
		for (int i = 1; i < 4; i++) g[i] = clampf(g[i] + a * dr.g[i], 0.f, 1.f);
		float top = std::max(g[1], std::max(g[2], g[3]));
		if (top < .7f) for (int i = 1; i < 4; i++) g[i] *= .7f / std::max(top, .05f);
		return s;
	}
	void drift() {
		dr = Drift();
		if (rng.u() < .2f) return;      // de temps en temps, retour au son de depart
		dr.src = rng.range(-.5f, .5f);
		dr.cut = rng.range(-.4f, .7f);
		dr.drive = rng.range(-.2f, .35f);
		for (int i = 1; i < 4; i++) dr.g[i] = rng.range(-.5f, .5f);
	}
	Rng rng;
	Settings drawn;
	bool wantNew = false, wantLine = false, wantFill = false, haveNew = false, drawnFull = false;
	int wantMem = -1, lastMem = -1;
	int cycle = 0, fillWas = FILL_OFF;
	int64_t heldFrom = 0;
};

// ---------------------------------------------------------------- Horloge
// Compte les doubles croches, a partir de CLOCK ou, a defaut, des kicks (un par noire).
class Clock {
public:
	void init(float sampleRate) { sr = sampleRate; stepLen = sr * .125f; restart(); }
	void restart() { index = -1; pos = 0.f; sinceKick = 1e9f; sinceClock = 1e9f; offBeat = 0; armed = true; }
	int64_t step() const { return index; }
	float length() const { return stepLen; }
	float phase() const { return pos / stepLen; }

	// Renvoie vrai au debut d'une double croche.
	bool process(bool kick, bool clocked, bool clock, bool reset) {
		pos += 1.f; sinceKick += 1.f; sinceClock += 1.f;
		bool start = false;
		if (reset) {
			// un CLOCK arrive juste avant le RESET appartient a la nouvelle mesure
			if (clocked && sinceClock < .002f * sr) { index = 0; pos = 0.f; start = true; armed = false; }
			else { index = -1; armed = true; }
		}
		if (clocked) {
			if (clock) {
				if (sinceClock > .03f * sr && sinceClock < .5f * sr) stepLen = sinceClock;
				sinceClock = 0.f;
				index++; pos = 0.f; start = true; armed = false;
			}
		}
		else {
			if (kick) {
				if (sinceKick >= .25f * sr && sinceKick <= 1.02f * sr) stepLen = sinceKick * .25f;
				int q = (int)(index & 3);
				if (armed) { index = 0; start = true; armed = false; pos = 0.f; }
				else if (q == 3) { index++; start = true; pos = 0.f; offBeat = 0; }
				else if (q == 0) { pos = 0.f; offBeat = 0; }
				else if (++offBeat >= 2) { index += 4 - q; start = true; pos = 0.f; offBeat = 0; }
			}
			else if (!armed && pos >= stepLen) { pos -= stepLen; index++; start = true; }
		}
		if (kick) sinceKick = 0.f;
		return start;
	}

private:
	float sr = 48000.f, stepLen = 6000.f, pos = 0.f, sinceKick = 1e9f, sinceClock = 1e9f;
	int64_t index = -1;
	int offBeat = 0;
	bool armed = true;
};

// Ramene une horloge d'une autre division a la double croche.
class ClockScaler {
public:
	enum Mode { SIXTEENTH, EIGHTH, QUARTER, PPQN24, NUM_MODES };
	int mode = SIXTEENTH;
	void reset() { count = 0; owed = 0; }
	bool process(bool edge, bool resetEdge) {
		if (resetEdge) reset();
		since += 1.f;
		if (mode == SIXTEENTH) { if (edge) since = 0.f; return edge; }
		if (mode == PPQN24) {
			if (!edge) return false;
			since = 0.f;
			bool out = count == 0;
			count = (count + 1) % 6;
			return out;
		}
		const int mult = mode == EIGHTH ? 2 : 4;
		if (edge) {
			// tempo accelere : les pas manquants sortent d'abord, un par echantillon
			owed = count > 0 ? owed + mult - count : owed;
			period = since; since = 0.f; count = 1; owed++;
		}
		else if (count > 0 && count < mult && period < 1e6f && since >= period * (float)count / (float)mult) { count++; owed++; }
		if (owed > 0) { owed--; return true; }
		return false;
	}
private:
	float since = 1e9f, period = 1e9f;
	int count = 0, owed = 0;
};

} // namespace rumble
