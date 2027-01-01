// Rumble - reglages, groove, lignes de basse, tirages, patterns, fills et horloge.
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
	float decay = 1.4f;      // reverbe : duree en secondes, 0.4..3
	float size = 0.5f;       // reverbe : taille, 0..1
	float repeats = 0.f;     // delay : 0 repetitions egales, 1 de plus en plus faibles et sombres
	float drive = 0.35f;     // 0..1
	float cutoff = 130.f;    // Hz, 80..300
	float color = 0.5f;      // synthe : 0 rond, 1 riche
	float duck = 1.f;        // 0..1
	float release = 0.09f;   // s, 0.05..0.3
	float tune = 49.f;       // Hz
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
	// Entre 1.25 et 1.7 (delay + synthe) le son est celui d'un fill : jamais tire
	s.source = r.range(.35f, 1.7f);
	if (s.source > 1.25f) s.source = 1.7f + (s.source - 1.25f) * (.3f / .45f);
	s.groove = clampf((float)r.below(NUM_SHAPES) + r.range(-.15f, .15f), 0.f, (float)(NUM_SHAPES - 1));
	s.gate = r.u() < .6f ? 1.f : r.range(.6f, .9f);
	s.decay = .6f * std::pow(4.f, r.u());
	s.size = r.range(.2f, .9f);
	s.drive = r.range(.15f, .75f);
	s.cutoff = 100.f * std::pow(2.2f, r.u());
	if (s.source < .6f) s.cutoff = std::max(s.cutoff, 120.f);      // reverbe presque seule : sinon trop sourde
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

// ---------------------------------------------------------------- Patterns
enum FillType { FILL_OFF, FILL_DENSE, FILL_RISE, FILL_ALTERNATE };

// Commandes communes a tous les patterns
struct PlayParams {
	bool fillHeld = false;      // bouton ou gate FILL
	float notes = .45f;         // prochain tirage de ligne
	int scale = MINOR;
};

// Ce que joue le son pour la double croche en cours
struct Step {
	Settings s;
	float g = 0.f;          // niveau de la double croche
	float levels[4] = {0.f, 0.f, 0.f, 0.f};   // les 4 niveaux du temps (ecran)
	float comp = 1.f;       // compensation de niveau du groove
	float boost = 1.f;      // surcroit de niveau du fill
	int semi = 0;
	float vel = 1.f;
	int fill = FILL_OFF;    // type du fill en cours
	float u = 0.f;          // avancement de RISE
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
};

struct Pattern {
	Settings s;                 // s.tune n'est pas utilise : TUNE est commun
	Line line;
	FillSound fill;
	int fillType = FILL_OFF;    // fill automatique a la fin de chaque cycle de EVERY
	int every = 8;              // mesures
	int fillSteps = 16;         // 8, 16 ou 32 doubles croches
};

// Les 8 sons de depart : ceux de la maquette v2, choisis a l'ecoute le 2027-01-01
inline Pattern factoryPattern(int i) {
	// lignes : demi-tons par double croche, b = -2 ; levels : niveau des 4 doubles croches de chaque temps
	struct F { float source, groove, gate, decay, size, repeats, drive, cutoff, color, release; int type, every, steps; const char* line; float levels[4]; const char* fill; };
	static const char A[] = "0035003500350035", B[] = "0030005300300753", ROOT[] = "0000000000000000";
	static const F T[8] = {
		{1.f, 1.f, 1.f, 1.9f, .5f, 0.f, .35f, 130.f, .5f, .09f, FILL_DENSE, 8, 16, ROOT, {0.f, 1.f, 1.f, 1.f}, A},
		{1.f, 2.f, 1.f, 1.9f, .5f, .4f, .4f, 145.f, .5f, .078f, FILL_RISE, 8, 16, ROOT, {0.f, 1.f, 1.f, 1.f}, B},
		{2.f, 1.f, .9f, 1.9f, .5f, 0.f, .5f, 202.f, .9f, .086f, FILL_DENSE, 4, 8, "0003000300030053", {0.f, 1.f, .8f, .9f}, B},
		{2.f, 0.f, .8f, 1.9f, .5f, 0.f, .45f, 216.f, 1.f, .072f, FILL_ALTERNATE, 8, 16, "000000b000000320", {0.f, .9f, 0.f, 1.f}, A},
		{.5f, 3.f, 1.f, 2.4f, .6f, 0.f, .3f, 136.f, .5f, .102f, FILL_RISE, 16, 32, ROOT, {0.f, 1.f, 1.f, 1.f}, A},
		{.35f, 1.f, 1.f, 2.8f, .8f, 0.f, .5f, 155.f, .5f, .112f, FILL_OFF, 8, 16, ROOT, {0.f, 1.f, 1.f, 1.f}, B},
		{1.2f, 5.f, .8f, 1.9f, .5f, .3f, .6f, 155.f, .7f, .072f, FILL_DENSE, 8, 16, ROOT, {0.f, 1.f, 1.f, 1.f}, B},
		{1.f, 4.f, 1.f, 1.9f, .5f, 0.f, .7f, 119.f, .5f, .086f, FILL_ALTERNATE, 2, 8, ROOT, {0.f, 1.f, 1.f, 1.f}, A}};
	const F& f = T[std::max(0, std::min(7, i))];
	Pattern p;
	p.s.source = f.source; p.s.groove = f.groove; p.s.gate = f.gate; p.s.decay = f.decay; p.s.size = f.size; p.s.repeats = f.repeats;
	p.s.drive = f.drive; p.s.cutoff = f.cutoff; p.s.color = f.color; p.s.release = f.release;
	p.fillType = f.type; p.every = f.every; p.fillSteps = f.steps;
	p.fill.drive = .5f; p.fill.cutoff = 216.f;
	for (int k = 0; k < 16; k++) {
		auto semi = [k](const char* t) { return (int8_t)(t[k] == 'b' ? -2 : t[k] - '0'); };
		p.line.semi[k] = semi(f.line); p.line.vel[k] = f.levels[k & 3];
		p.fill.line.semi[k] = semi(f.fill); p.fill.line.vel[k] = (k & 3) ? .9f : 0.f;
	}
	return p;
}

// Les 8 patterns gardes et celui qui joue (`live`). Un potard agit sur `live` ; il est garde tout de
// suite, sauf pendant un essai de NEW : KEEP l'ecrit, revenir au pattern l'abandonne.
class Patterns {
public:
	enum { COUNT = 8 };
	enum Pressed { QUEUED, CANCELLED, REVERTED, NOTHING };
	Pattern kept[COUNT], live;
	int cur = 0;
	bool tryRumble = false, tryFill = false;

	explicit Patterns(uint32_t seed = 1u) : rng(seed * 2654435761u + 1u) { factory(); }

	void factory() {
		for (int i = 0; i < COUNT; i++) kept[i] = factoryPattern(i);
		load(0); origin = 0; ordered = -1;
	}

	// ---- commandes
	void requestNew() { wantNew = true; }
	void requestLine() { wantLine = true; }
	void requestFill() { wantFill = true; }
	// Entree PAT : tout de suite, a la premiere mesure du cycle de fill
	void order(int i) { if (i >= 0 && i < COUNT) ordered = i; }
	// Bouton d'un pattern : a la mesure suivante ; sur celui qui joue, retour a sa version gardee
	Pressed press(int i) {
		if (i < 0 || i >= COUNT) return NOTHING;
		if (i != cur) {
			wantPat = wantPat == i ? -1 : i;
			return wantPat < 0 ? CANCELLED : QUEUED;
		}
		if (wantPat >= 0) { wantPat = -1; return CANCELLED; }
		if (!trying() && !wantNew && !wantLine && !wantFill) return NOTHING;
		load(cur);
		return REVERTED;
	}
	bool keepRumble() {
		if (!tryRumble) return false;
		kept[cur].s = live.s; kept[cur].line = live.line; tryRumble = false;
		return true;
	}
	bool keepFill() {
		if (!tryFill) return false;
		kept[cur].fill = live.fill; tryFill = false;
		return true;
	}
	// Ecrit ce qu'on entend dans le pattern i, sans quitter celui qui joue
	void copyTo(int i) {
		if (i < 0 || i >= COUNT) return;
		kept[i] = live;
		if (i == cur) tryRumble = tryFill = false;
	}
	void copy(int from, int to) {
		if (from < 0 || from >= COUNT || to < 0 || to >= COUNT || from == to) return;
		kept[to] = kept[from];
		if (to == cur) load(cur);
	}
	// Les potards, lus par le module
	void knobs(const Settings& s, int fillType, int every, int fillSteps) {
		live.s = s; live.fillType = fillType; live.every = every; live.fillSteps = fillSteps;
		Pattern& k = kept[cur];
		if (!tryRumble) k.s = s;
		k.fillType = fillType; k.every = every; k.fillSteps = fillSteps;
	}
	// Vrai une fois quand `live` a change sans les potards : ils doivent prendre ses valeurs
	bool takeMoved() { const bool m = moved; moved = false; return m; }

	bool trying() const { return tryRumble || tryFill; }
	int queued() const { return ordered >= 0 ? ordered : wantPat; }
	bool newPending() const { return wantNew; }
	bool linePending() const { return wantLine; }
	bool fillPending() const { return wantFill; }
	bool pending() const { return wantNew || wantLine || wantFill || wantPat >= 0 || ordered >= 0; }

	void load(int i) {
		const float tune = live.s.tune;
		cur = i; live = kept[i]; live.s.tune = tune;
		tryRumble = tryFill = wantNew = wantLine = wantFill = false; wantPat = -1;
		moved = true;
	}
	// ---- temps
	// RESET : la double croche suivante est la premiere
	void restart() { if (ordered >= 0) { load(ordered); ordered = -1; } origin = 0; fillWas = FILL_OFF; }
	// Un ordre de l'entree PAT au milieu d'un temps : le pattern part du debut de ce temps, le rumble
	// reste cale sur le kick. Sur la derniere double croche, il attend le temps suivant. Vrai si applique.
	bool applyOrder(int64_t index, bool starting) {
		if (ordered < 0) return false;
		const int q = (int)(index & 3);
		if (index >= 0 && !starting && q == 3) return false;
		load(ordered); ordered = -1; fillWas = FILL_OFF;
		origin = index < 0 ? 0 : index - q;
		return true;
	}
	// Demandes en attente : au debut d'une mesure, ou tout de suite si l'horloge est arretee
	void applyRequests(int64_t index, const PlayParams& v) {
		if (wantPat >= 0) { load(wantPat); origin = std::max<int64_t>(0, index); fillWas = FILL_OFF; return; }
		if (wantNew) { live.s = drawSettings(live.s, rng); tryRumble = moved = true; }
		if (wantLine) { live.line.draw(rng, v.scale, v.notes); tryRumble = true; }
		if (wantFill) { live.fill.draw(rng); tryFill = true; }
		wantNew = wantLine = wantFill = false;
	}
	int64_t position(int64_t index) const { return index < 0 ? -1 : std::max<int64_t>(0, index - origin); }

	// Reglages entendus : ceux du pattern, ouverts par le fill en cours
	Settings heard(int type, float u) const {
		Settings s = live.s;
		const FillSound& f = live.fill;
		if (type == FILL_DENSE) {
			s.source = f.source;
			s.gate = std::max(s.gate, .85f);
			s.cutoff = std::max(s.cutoff, f.cutoff);
			s.drive = std::max(s.drive, f.drive);
		}
		else if (type == FILL_RISE) {
			s.cutoff = clampf(s.cutoff * std::pow(2.f, f.riseOct * u), 80.f, 300.f);
			s.drive = clampf(s.drive + f.riseDrive * u, 0.f, 1.f);
			s.gate += (1.f - s.gate) * u;
		}
		return s;
	}

	// A appeler au debut de chaque double croche. `index` compte depuis le debut (RESET).
	Step step(int64_t index, const PlayParams& v) {
		index = std::max<int64_t>(0, index);
		if (!applyOrder(index, true) && (position(index) & 15) == 0) applyRequests(index, v);
		return at(index, v);
	}
	// La meme double croche, sans rien appliquer
	Step at(int64_t index, const PlayParams& v) {
		const int64_t p = position(index), cyc = cycleSteps();
		const int inBar = (int)(p & 15), inCycle = (int)(p % cyc);
		const int len = fillLength(), left = (int)cyc - inCycle;
		Step o;
		int type = FILL_OFF;
		if (v.fillHeld) {
			if (fillWas == FILL_OFF) heldFrom = index;
			type = live.fillType == FILL_OFF ? FILL_DENSE : nextFill(index);
			o.u = clampf((float)(index - heldFrom + 1) / 16.f, 0.f, 1.f);
		}
		else if (live.fillType != FILL_OFF && left <= len) {
			type = nextFill(index);
			o.u = (float)(len - left + 1) / (float)len;
		}
		fillWas = o.fill = type;
		o.s = heard(type, o.u);

		float g[4];
		grooveLevels(live.s.groove, g);
		if (type == FILL_DENSE) for (int i = 0; i < 4; i++) g[i] = live.fill.g[i];
		else if (type == FILL_RISE) {
			// le son de depart s'ouvre peu a peu, le groove se remplit
			for (int i = 1; i < 4; i++) g[i] += (1.f - g[i]) * o.u;
			o.boost = 1.f + .3f * o.u;       // +2.3 dB a la fin
		}
		const Line& ln = type == FILL_DENSE ? live.fill.line : live.line;
		int q = inBar & 3;
		o.g = g[q];
		for (int i = 0; i < 4; i++) o.levels[i] = g[i];
		// Un groove a une seule note est joue plus fort qu'un groove plein
		float e = (g[0] * g[0] * .3f + g[1] * g[1] + g[2] * g[2] + g[3] * g[3]) / 3.f * o.s.gate;
		o.comp = clampf(1.f / std::sqrt(std::max(e, .05f)), .8f, 1.8f) * repeatsComp(o.s, g);
		o.semi = ln.semi[inBar];
		o.vel = ln.vel[inBar];
		// Silence de la ligne sur l'appui principal du groove (contretemps...) : il ne resterait
		// presque rien du temps, la note est donc jouee
		if (q > 0 && o.vel <= 0.f && g[q] >= std::max(g[1], std::max(g[2], g[3]))) {
			float sum = 0.f, kept_ = 0.f;
			for (int i = 1; i < 4; i++) { float x = g[i] * g[i], w = ln.vel[inBar - q + i]; sum += x; kept_ += x * w * w; }
			if (kept_ < .35f * sum) o.vel = .85f;
		}
		return o;
	}

	int cycleSteps() const { return std::max(1, live.every) * 16; }
	int fillLength() const { return std::min(std::max(1, live.fillSteps), cycleSteps()); }
	int nextFill(int64_t index) const {
		return live.fillType == FILL_ALTERNATE ? (((position(index) / cycleSteps()) & 1) ? FILL_RISE : FILL_DENSE) : live.fillType;
	}

private:
	// REPEATS affaiblit les dernieres repetitions : un groove qui ne garde qu'elles est remonte
	static float repeatsComp(const Settings& s, const float g[4]) {
		float share = std::max(0.f, 1.f - std::fabs(s.source - 1.f)), a = clampf(s.repeats, 0.f, 1.f);
		if (a <= 0.f || share <= 0.f) return 1.f;
		float all = 0.f, left = 0.f, sum = 0.f;
		for (int i = 1; i < 4; i++) {
			float w = 1.f - share + share * std::pow(.45f, a * (float)(i - 1));
			all += w * w; sum += g[i] * g[i]; left += g[i] * g[i] * w * w;
		}
		return clampf(std::sqrt(all / 3.f * sum / std::max(left, 1e-3f)), .7f, 2.2f);
	}
	Rng rng;
	bool wantNew = false, wantLine = false, wantFill = false, moved = false;
	int wantPat = -1, ordered = -1, fillWas = FILL_OFF;
	int64_t origin = 0, heldFrom = 0;     // double croche ou le pattern a commence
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
