// ZoneVCO : réglages du son, pages, presets, hasard, verrous, annulation, Launch Control, zones
// cliquables de l'écran. Sans dépendance à Rack (tests/ZoneVCO_test.cpp). Spécifications :
// docs/Specs/ZoneVCO_Specs.md § 6 à 9.
//   Launch Control (1re génération, template d'usine 1), canal 9 : potards CC 21-28 / 41-48,
//   pads notes 9-12 / 25-28, flèches CC 114-117. Les autres canaux sont ignorés.
#pragma once
#include "ZoneVCOEngine.hpp"
#include <cstdio>

namespace zvco {

enum Kind : uint8_t {
	K_SRC, K_WIDTH, K_LEVEL, K_REPEAT, K_TREAT, K_AMT, K_MOD, K_INT, K_DEST, // par zone
	K_MORPH, K_SMOOTH, K_FOLD, K_AM, K_RATIO, K_FMLIN, K_FMEXP, K_RND, K_ATTACK, K_DECAY, K_ENVFM, K_ENVFOLD,
	NUM_KIND
};
struct Id {
	uint8_t kind, zone;
	bool operator==(const Id& o) const { return kind == o.kind && zone == o.zone; }
};
enum Page { PG_FORM, PG_TREAT, PG_GLOBAL, NUM_PAGE };
static const int kKnobs = 16, kPads = 8, kArrows = 4, kLeds = kPads + kArrows;
static const int kBanks = 8, kSlots = 8, kPresets = kBanks * kSlots;
static const int kUndo = 16;
enum { AR_UP, AR_DOWN, AR_LEFT, AR_RIGHT };
enum { PAD_AB = 3, PAD_RND, PAD_COPY, PAD_UNDO, PAD_PRESETS };

inline const char* pageName(int p) { static const char* t[NUM_PAGE] = {"FORM", "TREAT", "GLOBAL"}; return t[p]; }

inline Id idAt(int page, int k) { // k : 0-7 rangée du haut, 8-15 rangée du bas
	static const uint8_t half[2][2][2] = {{{K_SRC, K_LEVEL}, {K_WIDTH, K_REPEAT}}, {{K_TREAT, K_MOD}, {K_AMT, K_INT}}};
	static const Id glob[kKnobs] = {{K_MORPH, 0}, {K_SMOOTH, 0}, {K_FOLD, 0}, {K_AM, 0}, {K_RATIO, 0}, {K_FMLIN, 0}, {K_FMEXP, 0}, {K_RND, 0},
		{K_DEST, 0}, {K_DEST, 1}, {K_DEST, 2}, {K_DEST, 3}, {K_ATTACK, 0}, {K_DECAY, 0}, {K_ENVFM, 0}, {K_ENVFOLD, 0}};
	if (page == PG_GLOBAL) return glob[k];
	return Id{half[page][k / 8][(k % 8) / 4], (uint8_t) (k % 4)};
}
inline bool isBipolar(int kind) { return kind == K_LEVEL || kind == K_MOD || kind == K_INT || kind == K_ENVFM || kind == K_ENVFOLD; }

// Rapports simples du modulant
static const int kRatios = 25;
inline float ratioValue(int i) {
	static const float t[kRatios] = {0.25f, 1.f / 3.f, 0.5f, 2.f / 3.f, 0.75f, 1.f, 1.25f, 4.f / 3.f, 1.5f, 5.f / 3.f, 2.f, 2.5f, 3.f, 3.5f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 12.f, 14.f, 16.f};
	return t[i];
}
inline int nearestRatio(float oct) {
	int b = 0;
	float d = 1e9f;
	for (int i = 0; i < kRatios; ++i) {
		const float e = std::fabs(std::log2(ratioValue(i)) - oct);
		if (e < d) { d = e; b = i; }
	}
	return b;
}

// ---------------------------------------------------------------------------
// Valeur d'un réglage <-> course de potard 0..1
// ---------------------------------------------------------------------------
inline int choices(int kind, bool ratioFree) { // 0 = continu
	switch (kind) {
		case K_SRC: return NUM_SRC;
		case K_REPEAT: return kMaxRepeat + 1;
		case K_TREAT: return NUM_TREAT;
		case K_DEST: return NUM_DEST;
		case K_RATIO: return ratioFree ? 0 : kRatios;
		default: return 0;
	}
}
inline float logLaw(float n, float lo, float hi) { return lo * std::pow(hi / lo, n); }
inline float logPos(float v, float lo, float hi) { return clampf(std::log(v / lo) / std::log(hi / lo), 0.f, 1.f); }

inline float getNorm(const Sound& s, float rnd, int ab, Id id, bool ratioFree) {
	const Zone& z = s.z[ab][id.zone];
	switch (id.kind) {
		case K_SRC: return (float) z.src / (NUM_SRC - 1);
		case K_WIDTH: return z.width;
		case K_LEVEL: return 0.5f + 0.5f * z.level;
		case K_REPEAT: return (float) z.repeat / kMaxRepeat;
		case K_TREAT: return (float) z.treat / (NUM_TREAT - 1);
		case K_AMT: return z.amt;
		case K_MOD: return 0.5f + 0.5f * s.mod[id.zone];
		case K_INT: return 0.5f + 0.5f * s.intr[id.zone];
		case K_DEST: return (float) s.dest[id.zone] / (NUM_DEST - 1);
		case K_MORPH: return s.morph;
		case K_SMOOTH: return s.smooth;
		case K_FOLD: return s.fold;
		case K_AM: return s.am;
		case K_RATIO: return ratioFree ? (s.ratio + 2.f) / 6.f : (float) nearestRatio(s.ratio) / (kRatios - 1);
		case K_FMLIN: return std::sqrt(s.fmLin * 0.25f);
		case K_FMEXP: return std::sqrt(s.fmExp * 0.5f);
		case K_RND: return rnd;
		case K_ATTACK: return logPos(s.attack, 0.001f, 2.f);
		case K_DECAY: return logPos(s.decay, 0.005f, 10.f);
		case K_ENVFM: return 0.5f + 0.5f * s.envFm;
		default: return 0.5f + 0.5f * s.envFold;
	}
}
inline void setNorm(Sound& s, float& rnd, int ab, Id id, float n, bool ratioFree) {
	n = clampf(finite(n), 0.f, 1.f);
	if (isBipolar(id.kind) && std::fabs(n - 0.5f) < 0.012f) n = 0.5f; // vrai zéro au centre
	const int c = choices(id.kind, ratioFree), i = c ? (int) (n * (float) (c - 1) + 0.5f) : 0;
	Zone& z = s.z[ab][id.zone];
	switch (id.kind) {
		case K_SRC: z.src = i; break;
		case K_WIDTH: z.width = n; break;
		case K_LEVEL: z.level = 2.f * n - 1.f; break;
		case K_REPEAT: z.repeat = i; break;
		case K_TREAT: z.treat = i; break;
		case K_AMT: z.amt = n; break;
		case K_MOD: s.mod[id.zone] = 2.f * n - 1.f; break;
		case K_INT: s.intr[id.zone] = 2.f * n - 1.f; break;
		case K_DEST: s.dest[id.zone] = i; break;
		case K_MORPH: s.morph = n; break;
		case K_SMOOTH: s.smooth = n; break;
		case K_FOLD: s.fold = n; break;
		case K_AM: s.am = n; break;
		case K_RATIO: s.ratio = ratioFree ? 6.f * n - 2.f : std::log2(ratioValue(i)); break;
		case K_FMLIN: s.fmLin = 4.f * n * n; break;
		case K_FMEXP: s.fmExp = 2.f * n * n; break;
		case K_RND: rnd = n; break;
		case K_ATTACK: s.attack = logLaw(n, 0.001f, 2.f); break;
		case K_DECAY: s.decay = logLaw(n, 0.005f, 10.f); break;
		case K_ENVFM: s.envFm = 2.f * n - 1.f; break;
		default: s.envFold = 2.f * n - 1.f; break;
	}
}

inline const char* srcName(int i) { static const char* t[NUM_SRC] = {"Sine", "Tri", "Saw", "Pulse", "Noise"}; return t[i]; }
inline const char* treatName(int i) { static const char* t[NUM_TREAT] = {"Off", "Fold", "Crush", "Mirr"}; return t[i]; }
inline const char* destName(int i) { static const char* t[NUM_DEST] = {"Amt", "Width", "Level"}; return t[i]; }
inline const char* shortName(int kind) {
	static const char* t[NUM_KIND] = {"SRC", "WIDTH", "LEVEL", "REP", "TREAT", "AMT", "MOD", "INT", "DEST",
		"MORPH", "SMTH", "FOLD", "AM", "RATIO", "FMLIN", "FMEXP", "RND", "ATT", "DEC", "E>FM", "E>FLD"};
	return t[kind];
}
inline const char* longName(int kind) {
	static const char* t[NUM_KIND] = {"SOURCE", "WIDTH", "LEVEL", "REPEAT", "TREATMENT", "AMOUNT", "CV/ENV DEPTH", "INT MOD DEPTH", "MOD DEST",
		"MORPH A>B", "SMOOTH", "GLOBAL FOLD", "AM > RING", "MOD RATIO", "FM LINEAR", "FM EXP", "RANDOM AMOUNT", "ENV ATTACK", "ENV DECAY", "ENV > FM", "ENV > FOLD"};
	return t[kind];
}
// 5 caractères au plus. widths : largeurs réelles de la forme éditée.
inline void valueText(const Sound& s, float rnd, int ab, Id id, const float* widths, char* b, size_t n) {
	const Zone& z = s.z[ab][id.zone];
	auto pc = [&](float v) { std::snprintf(b, n, "%d", (int) std::floor(100.f * v + 0.5f)); };
	auto time = [&](float t) {
		if (t < 0.01f) std::snprintf(b, n, "%.1fm", 1000.f * t);
		else if (t < 1.f) std::snprintf(b, n, "%dm", (int) (1000.f * t + 0.5f));
		else std::snprintf(b, n, "%.1fs", t);
	};
	switch (id.kind) {
		case K_SRC: std::snprintf(b, n, "%s", srcName(z.src)); break;
		case K_WIDTH: std::snprintf(b, n, "%d%%", (int) (100.f * widths[id.zone] + 0.5f)); break;
		case K_LEVEL: pc(z.level); break;
		case K_REPEAT: std::snprintf(b, n, "%d", z.repeat); break;
		case K_TREAT: std::snprintf(b, n, "%s", treatName(z.treat)); break;
		case K_AMT: pc(z.amt); break;
		case K_MOD: pc(s.mod[id.zone]); break;
		case K_INT: pc(s.intr[id.zone]); break;
		case K_DEST: std::snprintf(b, n, "%s", destName(s.dest[id.zone])); break;
		case K_MORPH: pc(s.morph); break;
		case K_SMOOTH: pc(s.smooth); break;
		case K_FOLD: pc(s.fold); break;
		case K_AM: pc(s.am); break;
		case K_RATIO: { const float r = exp2f_(s.ratio); std::snprintf(b, n, r < 9.95f ? "%.2f" : "%.1f", r); break; }
		case K_FMLIN: std::snprintf(b, n, "%.2f", s.fmLin); break;
		case K_FMEXP: std::snprintf(b, n, "%.2f", s.fmExp); break;
		case K_RND: pc(rnd); break;
		case K_ATTACK: time(s.attack); break;
		case K_DECAY: time(s.decay); break;
		case K_ENVFM: pc(s.envFm); break;
		default: pc(s.envFold); break;
	}
}
// MOD et INT sans effet : DEST sur AMT et aucun traitement dans la zone.
inline bool inactive(const Sound& s, Id id) {
	const int i = id.zone;
	const bool off = s.z[0][i].treat == TREAT_OFF && s.z[1][i].treat == TREAT_OFF;
	return (id.kind == K_MOD || id.kind == K_INT) && s.dest[i] == DEST_AMT && off;
}

// Remet toute valeur lue dans un fichier dans ses bornes.
inline void sanitize(Sound& s) {
	auto f = [](float& x, float lo, float hi, float def) { x = std::isfinite(x) ? clampf(x, lo, hi) : def; };
	auto i = [](int& x, int n) { x = x < 0 ? 0 : (x >= n ? n - 1 : x); };
	for (int k = 0; k < kZones; ++k) {
		for (int j = 0; j < 2; ++j) {
			Zone& z = s.z[j][k];
			i(z.src, NUM_SRC); i(z.repeat, kMaxRepeat + 1); i(z.treat, NUM_TREAT);
			f(z.width, 0.f, 1.f, kWidthDefault); f(z.level, -1.f, 1.f, 1.f); f(z.amt, 0.f, 1.f, 0.f);
		}
		f(s.mod[k], -1.f, 1.f, 0.f); f(s.intr[k], -1.f, 1.f, 0.f); i(s.dest[k], NUM_DEST);
	}
	f(s.morph, 0.f, 1.f, 0.f); f(s.smooth, 0.f, 1.f, 0.1f); f(s.fold, 0.f, 1.f, 0.f); f(s.am, 0.f, 1.f, 0.f);
	f(s.ratio, -2.f, 4.f, 0.f); f(s.fmLin, 0.f, 4.f, 0.f); f(s.fmExp, 0.f, 2.f, 0.f);
	f(s.attack, 0.001f, 2.f, 0.001f); f(s.decay, 0.005f, 10.f, 0.3f); f(s.envFm, -1.f, 1.f, 0.f); f(s.envFold, -1.f, 1.f, 0.f);
}

struct Preset {
	bool used = false;
	char name[11] = "";
	Sound s;
};
struct Bank { Preset p[kPresets]; };

// ---------------------------------------------------------------------------
// Messages MIDI vers le contrôleur
// ---------------------------------------------------------------------------
struct Out { uint8_t n; uint8_t b[9]; };
static const uint8_t kChannel = 8; // canal MIDI 9
inline Out msg3(uint8_t a, uint8_t b, uint8_t c) { Out o; std::memset(&o, 0, sizeof(o)); o.n = 3; o.b[0] = a; o.b[1] = b; o.b[2] = c; return o; }
inline Out templateSysex() { // template d'usine 1
	static const uint8_t sx[9] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x0A, 0x77, 0x08, 0xF7};
	Out o; o.n = 9; std::memcpy(o.b, sx, 9); return o;
}
inline Out darkMessage() { return msg3(0xB0 | kChannel, 0, 0); }
constexpr uint8_t led(int green, int red) { return (uint8_t) (16 * green + red + 12); }
static const uint8_t L_OFF = led(0, 0), L_RED_LOW = led(0, 1), L_RED = led(0, 3), L_GREEN_LOW = led(1, 0), L_GREEN = led(3, 0), L_AMBER_LOW = led(1, 1), L_AMBER = led(3, 3);

// ---------------------------------------------------------------------------
// Écran : toile de 240 x 170. Partagé par le dessin, la souris et les tests.
// ---------------------------------------------------------------------------
namespace scr {
static const float W = 240.f, H = 170.f;
static const float WAVE_Y = 14.f, WAVE_H = 80.f, CELL_Y = 97.f, CELL_H = 28.f, CELL_W = 30.f, FOOT_Y = 155.f;
enum { NONE, TAB, CELL, FOOT, SLOT, BANK_PREV, BANK_NEXT, BACK };
enum { F_AB, F_RND, F_COPY, F_UNDO, F_PRESETS, NUM_FOOT };
static const float TAB_X[4] = {0.f, 29.f, 64.f, 104.f};
struct Hit { int what, i; };
inline Hit hit(float x, float y, bool presets) {
	if (x < 0.f || y < 0.f || x >= W || y >= H) return Hit{NONE, 0};
	if (y < 13.f) {
		for (int i = 0; i < 3; ++i) if (x >= TAB_X[i] && x < TAB_X[i + 1]) return Hit{TAB, i};
		return Hit{NONE, 0};
	}
	if (y >= CELL_Y && y < CELL_Y + 2.f * CELL_H) {
		const int r = (int) ((y - CELL_Y) / CELL_H);
		if (presets) return Hit{SLOT, 4 * r + (int) (x / 60.f)};
		return Hit{CELL, 8 * r + (int) (x / CELL_W)};
	}
	if (y >= FOOT_Y) {
		if (presets) return Hit{x < 80.f ? BANK_PREV : (x < 160.f ? BANK_NEXT : BACK), 0};
		return Hit{FOOT, (int) (x / 48.f)};
	}
	return Hit{NONE, 0};
}
}

// Ordres de l'interface (souris, menu), exécutés par le fil audio.
enum Op : uint8_t { OP_SET, OP_DEFAULT, OP_PAGE, OP_LOCK, OP_AB, OP_RANDOM, OP_COPY, OP_UNDO, OP_REDO, OP_VIEW, OP_BANK, OP_RECALL, OP_SAVE, OP_INIT };
struct Cmd { Op op; uint8_t kind, zone; int a; float v; };

// ---------------------------------------------------------------------------
struct Control {
	Sound s;
	float rnd = 0.3f;
	int ab = 0, page = PG_FORM, bankNo = 0, preset = -1;
	bool lock[NUM_PAGE] = {false, false, false};
	bool presetView = false, ratioFree = false, edited = false; // edited : preset modifié depuis son rappel
	Bank bank;
	enum Change { SAME, MOVED, REPLACED };
	int change = REPLACED; // à transmettre au moteur

	// affichage
	Id lastId{K_MORPH, 0};
	float lastAge = 9.f, msgAge = 9.f;
	char msg[32] = "";
	bool received = false;

	// ---- outils
	uint32_t seed_ = 2463534242u;
	void seed(uint32_t x) { seed_ = x ? x : 1u; }
	float u() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return (float) (seed_ >> 8) * (1.f / 16777216.f); }
	float bip() { return 2.f * u() - 1.f; }
	void message(const char* m) { std::snprintf(msg, sizeof(msg), "%s", m); msgAge = 0.f; lastAge = 9.f; }

	// ---- annulation
	Sound past[kUndo], future[kUndo];
	int nPast = 0, nFuture = 0;
	int gesture = -1; // réglage en cours : un geste = une étape
	float gestureAge = 9.f;
	static void push(Sound* a, int& n, const Sound& x) {
		if (n == kUndo) { for (int i = 1; i < kUndo; ++i) a[i - 1] = a[i]; --n; }
		a[n++] = x;
	}
	void remember() { push(past, nPast, s); nFuture = 0; gesture = -1; }
	void undo() {
		if (!nPast) { message("NOTHING TO UNDO"); return; }
		push(future, nFuture, s);
		s = past[--nPast];
		replaced("UNDO");
	}
	void redo() {
		if (!nFuture) { message("NOTHING TO REDO"); return; }
		push(past, nPast, s);
		s = future[--nFuture];
		replaced("REDO");
	}
	void replaced(const char* m) {
		change = REPLACED;
		preset = -1;
		gesture = -1;
		for (float& f : frac) f = 0.f;
		message(m);
	}

	// ---- réglages
	float norm(Id id) const { return getNorm(s, rnd, ab, id, ratioFree); }
	void set(Id id, float n) {
		const int g = id.kind * 4 + id.zone + (ab ? 1000 : 0);
		const Sound before = s;
		setNorm(s, rnd, ab, id, n, ratioFree);
		lastId = id;
		lastAge = 0.f;
		msgAge = 9.f;
		if (id.kind == K_RND) return;
		if (std::memcmp(&before, &s, sizeof(Sound)) == 0) return;
		if (g != gesture || gestureAge > 1.f) { push(past, nPast, before); nFuture = 0; }
		gesture = g;
		edited = true;
		gestureAge = 0.f;
		if (change == SAME) change = MOVED;
	}
	void toDefault(Id id) {
		const Sound d;
		gesture = -1;
		set(id, getNorm(d, 0.3f, ab, id, ratioFree));
		gesture = -1;
	}
	void copyShape() {
		remember();
		for (int i = 0; i < kZones; ++i) s.z[1 - ab][i] = s.z[ab][i];
		const int p = preset;
		replaced(ab ? "COPY B > A" : "COPY A > B");
		preset = p;
		edited = true;
	}
	void toggleAB() { ab = 1 - ab; for (float& f : frac) f = 0.f; gesture = -1; message(ab ? "EDIT SHAPE B" : "EDIT SHAPE A"); }
	void setPage(int p) { page = p; presetView = false; for (float& f : frac) f = 0.f; }
	void toggleLock(int p) {
		lock[p] = !lock[p];
		char b[32];
		std::snprintf(b, sizeof(b), "%s %s", pageName(p), lock[p] ? "LOCKED" : "UNLOCKED");
		message(b);
	}
	void init() {
		s = Sound();
		rnd = 0.3f;
		ab = 0; page = PG_FORM; preset = -1; bankNo = 0;
		presetView = false;
		for (bool& l : lock) l = false;
		nPast = nFuture = 0;
		replaced("");
		msgAge = 9.f;
	}

	// ---- presets
	void recall(int i) {
		if (i < 0 || i >= kPresets) return;
		char b[32];
		if (!bank.p[i].used) { std::snprintf(b, sizeof(b), "PRESET %d-%d EMPTY", i / 8 + 1, i % 8 + 1); message(b); return; }
		remember();
		s = bank.p[i].s;
		std::snprintf(b, sizeof(b), "%d-%d %s", i / 8 + 1, i % 8 + 1, bank.p[i].name);
		replaced(b);
		preset = i;
		edited = false;
		bankNo = i / kSlots;
	}
	void save(int i) {
		if (i < 0 || i >= kPresets) return;
		Preset& p = bank.p[i];
		p.used = true;
		p.name[0] = 0;
		p.s = s;
		preset = i;
		edited = false;
		char b[32];
		std::snprintf(b, sizeof(b), "SAVED TO %d-%d", i / 8 + 1, i % 8 + 1);
		message(b);
	}
	void step(int dir) { // preset rempli précédent / suivant
		int i = preset >= 0 ? preset : bankNo * kSlots + (dir > 0 ? -1 : 0);
		for (int k = 0; k < kPresets; ++k) {
			i = (i + dir + kPresets) % kPresets;
			if (bank.p[i].used) { recall(i); return; }
		}
		message("NO PRESET");
	}

	// ---- hasard
	float drawNorm(int kind) { // tirage neuf d'un réglage, en course de potard
		const float x = u();
		switch (kind) {
			case K_SRC: return (x < .35f ? 0.f : x < .55f ? 1.f : x < .73f ? 2.f : x < .90f ? 3.f : 4.f) / 4.f;
			case K_WIDTH: return 0.25f + 0.65f * x;
			case K_LEVEL: { const float v = 0.4f + 0.6f * u(); return 0.5f + 0.5f * (x < .3f ? -v : v); }
			case K_REPEAT: return x < .5f ? 0.f : std::floor(1.f + 6.99f * u() * u()) / 7.f;
			case K_TREAT: return (x < .35f ? 0.f : x < .72f ? 1.f : x < .82f ? 2.f : 3.f) / 3.f;
			case K_AMT: return x;
			case K_MOD: return x < .4f ? 0.5f : 0.5f + 0.5f * bip();
			case K_INT: return x < .6f ? 0.5f : 0.5f + 0.35f * bip();
			case K_DEST: return (x < .6f ? 0.f : x < .85f ? 1.f : 2.f) / 2.f;
			case K_SMOOTH: return 0.05f + 0.65f * x;
			case K_FOLD: return x < .5f ? 0.f : 0.7f * u();
			case K_AM: return x < .65f ? 0.f : u();
			case K_RATIO: {
				static const float simple[7] = {0.5f, 1.f, 1.f, 2.f, 3.f, 4.f, 1.5f};
				const float o = std::log2(x < .8f ? simple[(int) (u() * 6.99f)] : ratioValue((int) (u() * (kRatios - 0.01f))));
				return ratioFree ? (x < .8f ? (o + 2.f) / 6.f : u()) : (float) nearestRatio(o) / (kRatios - 1);
			}
			case K_FMLIN: return x < .4f ? 0.f : 0.8f * u();
			case K_FMEXP: return x < .8f ? 0.f : 0.4f * u();
			case K_ATTACK: return x < .7f ? 0.f : 0.8f * u();
			case K_DECAY: return 0.3f + 0.6f * x;
			case K_ENVFM: case K_ENVFOLD: return x < .5f ? 0.5f : 0.5f + 0.5f * (u() < .25f ? -u() : u());
			default: return x;
		}
	}
	void vary(Id id) {
		const bool choice = choices(id.kind, ratioFree) > 0 || id.kind == K_FMEXP;
		const float fresh = drawNorm(id.kind);
		if (choice) { if (u() < rnd * rnd) set_(id, fresh); return; }
		if (u() > 0.3f + 0.7f * rnd) return;
		const float n = getNorm(s, rnd, ab, id, ratioFree);
		set_(id, rnd >= 0.995f ? fresh : n + (fresh - n) * rnd * (0.3f + 0.7f * u()));
	}
	void set_(Id id, float n) { float r = rnd; setNorm(s, r, ab, id, n, ratioFree); }
	void random() {
		if (lock[0] && lock[1] && lock[2]) { message("ALL PAGES LOCKED"); return; }
		remember();
		const Sound base = s;
		for (int t = 0; t < 8; ++t) { // écarte les sons presque muets
			s = base;
			for (int pg = 0; pg < NUM_PAGE; ++pg) {
				if (lock[pg]) continue;
				for (int k = 0; k < kKnobs; ++k) {
					const Id id = idAt(pg, k);
					if (id.kind != K_MORPH && id.kind != K_RND) vary(id);
				}
			}
			rules();
			if (audible()) break;
		}
		replaced("RANDOM");
	}
	void rules() {
		if (!lock[PG_GLOBAL]) s.smooth = std::fmax(s.smooth, 0.05f);
		if (!lock[PG_FORM]) {
			int best = 0;
			for (int i = 1; i < kZones; ++i) if (std::fabs(s.z[ab][i].level) > std::fabs(s.z[ab][best].level)) best = i;
			float& l = s.z[ab][best].level;
			if (std::fabs(l) < 0.5f) l = l < 0.f ? -0.5f : 0.5f;
		}
		int harsh = 0; // au plus deux zones en Noise ou Crush
		for (int i = 0; i < kZones; ++i) {
			Zone& z = s.z[ab][i];
			if (z.src != SRC_NOISE && z.treat != TREAT_CRUSH) continue;
			if (++harsh <= 2) continue;
			if (z.src == SRC_NOISE && !lock[PG_FORM]) z.src = SRC_SINE;
			if (z.treat == TREAT_CRUSH && !lock[PG_TREAT]) z.treat = TREAT_FOLD;
		}
	}
	bool audible() const {
		static const float zero[kZones] = {0.f, 0.f, 0.f, 0.f};
		float y[48], w[kZones], m = 0.f, e = 0.f;
		Engine::previewWave(s, s.morph, s.fold, zero, y, 48, w);
		for (float x : y) m += x / 48.f;
		for (float x : y) e += (x - m) * (x - m) / 48.f;
		return e > 0.03f;
	}

	// ---- ordres de l'interface
	void run(const Cmd& c) {
		const Id id{c.kind, c.zone};
		switch (c.op) {
			case OP_SET: set(id, c.v); break;
			case OP_DEFAULT: toDefault(id); break;
			case OP_PAGE: setPage(c.a); break;
			case OP_LOCK: toggleLock(c.a); break;
			case OP_AB: toggleAB(); break;
			case OP_RANDOM: random(); break;
			case OP_COPY: copyShape(); break;
			case OP_UNDO: undo(); break;
			case OP_REDO: redo(); break;
			case OP_VIEW: presetView = c.a != 0; break;
			case OP_BANK: bankNo = (bankNo + c.a + kBanks) % kBanks; break;
			case OP_RECALL: recall(c.a); break;
			case OP_SAVE: save(c.a); break;
			case OP_INIT: remember(); s = Sound(); replaced("INIT SOUND"); break;
		}
	}

	// ---- Launch Control
	int raw[kKnobs];
	float frac[kKnobs]; // écart entre la course voulue et la valeur retenue (choix, centre, rapports)
	bool pad[kPads], arrow[kArrows];
	bool comboUsed = false, undoDone = false;
	float undoHeld = 0.f, saveHeld = 0.f;
	int savePad = -1;

	Control() {
		for (int& r : raw) r = -1;
		for (float& f : frac) f = 0.f;
		for (bool& p : pad) p = false;
		for (bool& a : arrow) a = false;
		std::memset(sent, 0xFF, sizeof(sent));
		std::memset(want, L_OFF, sizeof(want));
	}

	// Ce qui reste à la valeur est réparti sur ce qui reste au potard : jamais de saut (cf. Seq*).
	static float scaled(float v, int r0, int r1) {
		if (r1 > r0) return v + (1.f - v) * (float) (r1 - r0) / (float) (127 - r0);
		return v - v * (float) (r0 - r1) / (float) r0;
	}
	void knob(int k, int r0, int r1) {
		if (r0 == r1) return;
		const Id id = idAt(page, k);
		if (arrow[AR_UP] && !presetView) { toDefault(id); frac[k] = 0.f; return; }
		const float want = clampf(scaled(norm(id) + frac[k], r0, r1), 0.f, 1.f);
		set(id, want);
		frac[k] = want - norm(id);
	}
	void midiIn(const uint8_t* b, int n) {
		if (n < 3 || (b[0] & 0x0F) != kChannel || b[0] >= 0xF0) return;
		const int type = b[0] & 0xF0, d1 = b[1] & 0x7F, d2 = b[2] & 0x7F;
		received = true;
		if (type == 0xB0) {
			const int k = d1 >= 21 && d1 <= 28 ? d1 - 21 : (d1 >= 41 && d1 <= 48 ? 8 + d1 - 41 : -1);
			if (k >= 0) {
				if (raw[k] >= 0) knob(k, raw[k], d2);
				raw[k] = d2;
			}
			else if (d1 >= 114 && d1 <= 117) arrowIn(d1 - 114, d2 > 0);
			return;
		}
		if (type != 0x90 && type != 0x80) return;
		const int p = d1 >= 9 && d1 <= 12 ? d1 - 9 : (d1 >= 25 && d1 <= 28 ? 4 + d1 - 25 : -1);
		if (p >= 0) padIn(p, type == 0x90 && d2 > 0);
	}
	void arrowIn(int a, bool on) {
		arrow[a] = on;
		if (!on) { if (a == AR_RIGHT) savePad = -1; return; }
		if (presetView) {
			if (a == AR_UP || a == AR_DOWN) bankNo = (bankNo + (a == AR_UP ? 1 : kBanks - 1)) % kBanks;
			else if (a == AR_LEFT) presetView = false;
			else message("SAVE: PRESS A PAD");
		}
		else if (a == AR_LEFT) step(-1);
		else if (a == AR_RIGHT) step(1);
	}
	void padIn(int p, bool on) {
		const bool was = pad[p];
		pad[p] = on;
		if (presetView) {
			if (!on) {
				if (p == savePad) { savePad = -1; message("HOLD 1 S TO REPLACE"); }
				return;
			}
			const int i = bankNo * kSlots + p;
			if (!arrow[AR_RIGHT]) recall(i);
			else if (!bank.p[i].used) save(i);
			else { savePad = p; saveHeld = 0.f; }
			return;
		}
		if (on) {
			if (p <= PG_GLOBAL) {
				if (pad[PAD_RND]) { toggleLock(p); comboUsed = true; }
				else setPage(p);
			}
			else if (p == PAD_AB) toggleAB();
			else if (p == PAD_RND) comboUsed = false;
			else if (p == PAD_COPY) copyShape();
			else if (p == PAD_UNDO) { undoHeld = 0.f; undoDone = false; }
			else { presetView = true; comboUsed = undoDone = true; }
			return;
		}
		if (!was) return;
		if (p == PAD_RND && !comboUsed) random();
		if (p == PAD_UNDO && !undoDone) undo();
	}

	void tick(float dt) {
		lastAge = std::fmin(lastAge + dt, 9.f);
		msgAge = std::fmin(msgAge + dt, 9.f);
		gestureAge = std::fmin(gestureAge + dt, 9.f);
		if (pad[PAD_UNDO] && !undoDone && !presetView) {
			undoHeld += dt;
			if (undoHeld >= 0.6f) { redo(); undoDone = true; }
		}
		if (savePad >= 0) {
			saveHeld += dt;
			if (saveHeld >= 1.f) { save(bankNo * kSlots + savePad); savePad = -1; }
		}
		leds();
		refresh += dt;
		if (refresh >= 0.25f) { // rafraîchissement lent : une LED à la fois
			refresh = 0.f;
			sent[cursor] = 0xFF;
			cursor = (cursor + 1) % kLeds;
		}
	}

	// ---- LED
	uint8_t want[kLeds], sent[kLeds];
	float refresh = 0.f;
	int cursor = 0;
	bool sendTemplate = false, sendClear = true;
	void resync(bool tpl) { std::memset(sent, 0xFF, sizeof(sent)); sendTemplate = sendTemplate || tpl; sendClear = true; }
	void leds() {
		if (presetView) {
			for (int p = 0; p < kPads; ++p) {
				const int i = bankNo * kSlots + p;
				want[p] = !bank.p[i].used ? L_OFF : (i == preset ? L_AMBER : L_GREEN);
				if (p == savePad) want[p] = L_RED;
			}
			for (int a = 0; a < kArrows; ++a) want[kPads + a] = arrow[a] ? L_RED : L_RED_LOW;
			return;
		}
		for (int p = 0; p < NUM_PAGE; ++p) want[p] = lock[p] ? (p == page ? L_RED : L_RED_LOW) : (p == page ? L_GREEN : L_GREEN_LOW);
		want[PAD_AB] = ab ? L_AMBER : L_GREEN;
		want[PAD_RND] = pad[PAD_RND] ? L_AMBER : L_AMBER_LOW;
		want[PAD_COPY] = pad[PAD_COPY] ? L_AMBER : L_AMBER_LOW;
		want[PAD_UNDO] = pad[PAD_UNDO] ? L_AMBER : (nPast ? L_GREEN : (nFuture ? L_GREEN_LOW : L_OFF));
		want[PAD_PRESETS] = L_GREEN_LOW;
		for (int a = 0; a < kArrows; ++a) want[kPads + a] = arrow[a] ? L_RED : L_OFF;
	}
	bool nextOut(Out& o) {
		if (sendTemplate) { sendTemplate = false; o = templateSysex(); return true; }
		if (sendClear) { sendClear = false; o = darkMessage(); return true; }
		for (int i = 0; i < kLeds; ++i) {
			if (sent[i] == want[i]) continue;
			sent[i] = want[i];
			if (i < kPads) o = msg3(0x90 | kChannel, (uint8_t) (i < 4 ? 9 + i : 21 + i), want[i]);
			else o = msg3(0xB0 | kChannel, (uint8_t) (114 + i - kPads), want[i]);
			return true;
		}
		return false;
	}
};

} // namespace zvco
