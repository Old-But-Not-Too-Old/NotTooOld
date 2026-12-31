// BassLines - moteur : 8 patterns, variations, edition, lecture et transport. Sans dependance a Rack.
// Specifications : docs/Specs/BassLines_Specs.md
#pragma once
#include "BassLinesBank.hpp"
#include "SeqClock.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace basslines {

static const int SLOTS = 8;  // patterns P1 a P8
static const int STEPS = 64;
static const int USER_LINES = 64;
static const int UNDO_LEVELS = 16;
enum Style { ACID, HOUSE, TECHNO, USER, NUM_STYLES };
enum StepType { REST, NOTE, TIE };
enum ChangeAt { AT_BAR, AT_STEP, AT_LOOP };

static const uint8_t VEL_NORMAL = 90, VEL_ACCENT = 127, VEL_FILL = 70;
static const int NOTE_MIN = -24, NOTE_MAX = 36;

struct Step {
	uint8_t type;
	int8_t note;    // demi-tons depuis la tonique
	uint8_t vel;    // 1..127
	bool accent, slide;  // slide : glisse vers la note suivante
	bool operator==(const Step& o) const {
		if (type != o.type) return false;
		return type != NOTE || (note == o.note && vel == o.vel && accent == o.accent && slide == o.slide);
	}
	bool operator!=(const Step& o) const { return !(*this == o); }
};

inline Step makeRest() { Step s = {REST, 0, VEL_NORMAL, false, false}; return s; }
inline Step makeTie() { Step s = {TIE, 0, VEL_NORMAL, false, false}; return s; }
inline Step makeNote(int n, bool acc = false, bool slide = false) {
	Step s = {NOTE, (int8_t)std::max(NOTE_MIN, std::min(NOTE_MAX, n)), acc ? VEL_ACCENT : VEL_NORMAL, acc, slide};
	return s;
}
inline Step unpack(uint16_t v) {
	int t = v & 3;
	return t == NOTE ? makeNote((v >> 4) - 32, v & 4, v & 8) : t == TIE ? makeTie() : makeRest();
}

// --- Texte : memes signes que lines.txt, plus ":vel" quand la velocite n'est pas celle par defaut ---
inline std::string encode(const Step* s, int n = STEPS) {
	std::string o;
	char b[24];
	for (int i = 0; i < n; i++) {
		if (i) o += ' ';
		if (s[i].type != NOTE) { o += s[i].type == TIE ? '-' : '.'; continue; }
		std::snprintf(b, sizeof b, "%d%s%s", s[i].note, s[i].accent ? "!" : "", s[i].slide ? "~" : "");
		o += b;
		if (s[i].vel != (s[i].accent ? VEL_ACCENT : VEL_NORMAL)) { std::snprintf(b, sizeof b, ":%d", s[i].vel); o += b; }
	}
	return o;
}
// Texte invalide : renvoie false et ne modifie pas la sortie
inline bool decode(const std::string& t, Step* out) {
	Step s[STEPS];
	const char* p = t.c_str();
	for (int i = 0; i < STEPS; i++) {
		while (*p == ' ') p++;
		if (*p == '.') { s[i] = makeRest(); p++; }
		else if (*p == '-' && (p[1] == ' ' || !p[1])) { s[i] = makeTie(); p++; }
		else {
			char* e;
			long n = std::strtol(p, &e, 10);
			if (e == p || n < NOTE_MIN || n > NOTE_MAX) return false;
			p = e;
			s[i] = makeNote((int)n);
			if (*p == '!') { s[i].accent = true; s[i].vel = VEL_ACCENT; p++; }
			if (*p == '~') { s[i].slide = true; p++; }
			if (*p == ':') {
				long v = std::strtol(p + 1, &e, 10);
				if (e == p + 1 || v < 1 || v > 127) return false;
				s[i].vel = (uint8_t)v;
				p = e;
			}
		}
		if (*p && *p != ' ') return false;
	}
	while (*p == ' ') p++;
	if (*p) return false;
	std::copy(s, s + STEPS, out);
	return true;
}

// Boucle de n pas : pas de glisse vers un silence, pas de tenue sans note
inline void sanitize(Step* s, int n) {
	bool any = false;
	for (int i = 0; i < n; i++) any = any || s[i].type == NOTE;
	for (int k = 0; k < 2; k++)  // deux tours : une tenue peut dependre de la fin de la boucle
		for (int i = 0; i < n; i++)
			if (s[i].type == TIE && (!any || s[(i + n - 1) % n].type == REST)) s[i] = makeRest();
	for (int i = 0; i < n; i++)
		if (s[i].type == NOTE && s[i].slide && s[(i + 1) % n].type != NOTE) s[i].slide = false;
}

// --- Variations : fonctions pures, tout a zero = ligne d'origine ---
struct Variation {
	float density = 0.f, variation = 0.f, accent = 0.f, slide = 0.f;  // -1..1, 0..1, -1..1, -1..1
	int rotate = 0;
	uint32_t seed = 1;
	bool neutral() const { return density == 0.f && variation == 0.f && accent == 0.f && slide == 0.f && rotate == 0; }
	bool operator==(const Variation& o) const {
		return density == o.density && variation == o.variation && accent == o.accent && slide == o.slide && rotate == o.rotate && seed == o.seed;
	}
};

inline float hash01(uint32_t seed, uint32_t salt, uint32_t a, uint32_t b) {
	uint32_t h = seed * 0x9E3779B1u ^ (salt * 0x85EBCA77u + a * 0xC2B2AE3Du + b * 0x27D4EB2Fu);
	h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
	return (h >> 8) * (1.f / 16777216.f);
}

struct Ranked {
	float score;
	int i;
	bool operator<(const Ranked& o) const { return score != o.score ? score < o.score : i < o.i; }
};

inline void vary(const Step* src, int n, const Variation& v, Step* out) {
	std::copy(src, src + n, out);
	if (!v.neutral()) {
		const int bars = (n + 15) / 16;  // la derniere mesure peut etre incomplete
		// Deux mesures identiques recoivent les memes changements : la forme A B A C reste lisible
		int id[4];
		for (int b = 0; b < bars; b++) {
			id[b] = b;
			for (int a = b - 1; a >= 0; a--)
				if (b * 16 + 16 <= n && std::equal(src + a * 16, src + a * 16 + 16, src + b * 16)) id[b] = a;
		}
		auto h = [&](uint32_t salt, int i) { return hash01(v.seed, salt, (uint32_t)id[i / 16], (uint32_t)(i % 16)); };
		Ranked r[STEPS];
		int c = 0;

		if (v.variation > 0.f) {
			// Hauteurs de la ligne, repetees selon leur frequence ; une ligne sur une seule note recoit aussi son octave
			int pool[STEPS + 1], np = 0;
			bool single = true;
			for (int i = 0; i < n; i++) if (src[i].type == NOTE) { pool[np++] = src[i].note; single = single && src[i].note == pool[0]; }
			if (single && np) { pool[np] = pool[0] + (pool[0] > 6 ? -12 : 12); np++; }
			for (int b = 0; b < bars; b++) {
				// Nombre de changements proportionnel au reglage, au moins un par mesure ; la premiere note de la boucle ne bouge pas
				c = 0;
				for (int i = b * 16; i < std::min(n, b * 16 + 16); i++)
					if (src[i].type == NOTE && !(i % 16 == 0 && id[b] == 0)) { r[c].score = h(1, i); r[c++].i = i; }
				std::sort(r, r + c);
				int k = std::min(c, std::max(1, (int)(v.variation * .6f * c + .5f)));
				for (int j = 0; j < k; j++) {
					int i = r[j].i;
					if (i % 16 != 15 && i + 1 < n && h(2, i) < .35f && src[i + 1].type == REST && out[i + 1].type == REST) {
						out[i + 1] = out[i];  // retarde la note d'un pas
						out[i + 1].slide = false;
						out[i] = makeRest();
						continue;
					}
					int q = std::min(np - 1, (int)(h(3, i) * np));
					for (int t = 0; t < np && pool[q] == src[i].note; t++) q = (q + 1) % np;
					out[i].note = (int8_t)pool[q];
				}
			}
		}
		if (v.density < 0.f) {
			c = 0;
			for (int i = 0; i < n; i++) {
				if (out[i].type != NOTE || i == 0) continue;
				bool into = out[i - 1].type == NOTE && out[i - 1].slide;
				float s = (i % 16 == 0 ? 8.f : 0.f) + (out[i].accent ? 4.f : 0.f) + (out[i].slide || into ? 2.f : 0.f) + h(4, i);
				r[c].score = s; r[c++].i = i;
			}
			std::sort(r, r + c);
			int keep = out[0].type == NOTE ? 0 : 1;  // il reste toujours une note
			int k = std::min((int)(-v.density * c + .5f), c - keep);
			for (int j = 0; j < k; j++) {
				int i = r[j].i;
				out[i] = makeRest();
				for (int t = i + 1; t < n && out[t].type == TIE; t++) out[t] = makeRest();
			}
		}
		else if (v.density > 0.f) {
			c = 0;
			for (int i = 0; i < n; i++)
				if (out[i].type == REST) { r[c].score = h(5, i) + (i % 4 == 0 ? 1.f : 0.f); r[c++].i = i; }  // le temps (kick) en dernier
			std::sort(r, r + c);
			int k = (int)(v.density * c + .5f);
			bool fill[STEPS] = {};
			for (int j = 0; j < k; j++) fill[r[j].i] = true;
			int prev = 0;
			for (int i = 0; i < n; i++) {
				if (out[i].type == NOTE) prev = out[i].note;
				if (!fill[i]) continue;
				float x = h(6, i);
				out[i] = makeNote(x < .5f ? 0 : x < .7f ? 12 : prev);
				out[i].vel = VEL_FILL;
			}
		}
		if (v.accent != 0.f) {
			c = 0;
			for (int i = 0; i < n; i++)
				if (out[i].type == NOTE && out[i].accent == (v.accent < 0.f)) { r[c].score = h(7, i); r[c++].i = i; }
			std::sort(r, r + c);
			int k = (int)(std::fabs(v.accent) * c * (v.accent > 0.f ? .75f : 1.f) + .5f);
			for (int j = 0; j < k; j++) {
				Step& s = out[r[j].i];
				s.accent = v.accent > 0.f;
				s.vel = s.accent ? VEL_ACCENT : VEL_NORMAL;
			}
		}
		if (v.slide != 0.f) {
			c = 0;
			for (int i = 0; i < n; i++) {
				if (out[i].type != NOTE || out[i].slide != (v.slide < 0.f)) continue;
				const Step& nx = out[(i + 1) % n];
				if (v.slide > 0.f && nx.type != NOTE) continue;
				r[c].score = h(8, i) + (v.slide > 0.f && nx.note == out[i].note ? 1.f : 0.f);  // d'abord entre deux hauteurs
				r[c++].i = i;
			}
			std::sort(r, r + c);
			int k = (int)(std::fabs(v.slide) * c * (v.slide > 0.f ? .75f : 1.f) + .5f);
			for (int j = 0; j < k; j++) out[r[j].i].slide = v.slide > 0.f;
		}
		int rot = ((v.rotate % n) + n) % n;
		if (rot) { sanitize(out, n); std::rotate(out, out + n - rot, out + n); }  // positif : plus tard
	}
	sanitize(out, n);
}

// --- Reglages lus par le moteur ---
struct Settings {
	int length[SLOTS] = {64, 64, 64, 64, 64, 64, 64, 64};   // boucle, en pas : 1 a 64
	int changeAt = AT_BAR;
	float tempo = 126.f;
	int root = 9;        // 0 = C ; La1 par defaut
	int octave = 0;
	float gate = 0.f;    // -1..1, 0 = duree conseillee de la ligne
	float swing = .5f;   // .5 .. .75
	bool glide = false;  // glisse faite par la sortie V/OCT
	Variation var;
};

struct Input {
	bool external = false;               // CLOCK branchee
	bool clock = false, reset = false;   // fronts montants
	float transpose = 0.f;               // V
};

struct Output {
	float voct = 0.f, velocity = 0.f;    // V ; 0..1
	bool gate = false, accent = false, slide = false, eoc = false;
};

struct UserLine {
	bool used = false;
	char name[20] = "";
	uint8_t gate = 60;
	Step s[STEPS];
	UserLine() { std::fill(s, s + STEPS, makeRest()); }
};

struct Slot {
	int style = ACID, line = 0;
	// Copie retouchee : remplace la ligne tant que l'emplacement est sur (editStyle, editLine)
	bool edited = false;
	int editStyle = 0, editLine = 0;
	Step edit[STEPS];
	uint32_t version = 1;
	Slot() { std::fill(edit, edit + STEPS, makeRest()); }
	bool usesEdit() const { return edited && editStyle == style && editLine == line; }
};

struct Engine {
	Settings set;
	Slot slots[SLOTS];
	UserLine user[USER_LINES];
	Output out;

	Engine() { setSampleRate(48000.f); for (int i = 0; i < SLOTS; i++) slots[i].line = i; load(); }

	void setSampleRate(float s) { sr = s; ms = std::max(1, (int)(sr * .001f)); glideK = 1.f - std::exp(-1.f / (.06f * sr)); period = sr * 15.f / 126.f; }

	// --- Banque ---
	static int count(int style) { return style == ACID ? NUM_ACID : style == HOUSE ? NUM_HOUSE : style == TECHNO ? NUM_TECHNO : USER_LINES; }
	static const BankLine* bank(int style, int line) {
		return &(style == ACID ? BANK_ACID : style == HOUSE ? BANK_HOUSE : BANK_TECHNO)[line];
	}
	const char* lineName(int style, int line) const {
		if (style != USER) return bank(style, line)->name;
		return user[line].used ? user[line].name : "(empty)";
	}
	int lineGate(int style, int line) const { return style == USER ? user[line].gate : bank(style, line)->gate; }
	void source(int slot, Step* o) const {
		const Slot& s = slots[slot];
		if (s.usesEdit()) std::copy(s.edit, s.edit + STEPS, o);
		else if (s.style == USER) std::copy(user[s.line].s, user[s.line].s + STEPS, o);
		else for (int i = 0; i < STEPS; i++) o[i] = unpack(bank(s.style, s.line)->steps[i]);
	}
	void select(int slot, int style, int line) {
		Slot& s = slots[slot];
		style = std::max(0, std::min(NUM_STYLES - 1, style));
		line = std::max(0, std::min(count(style) - 1, line));
		if (s.style == style && s.line == line) return;
		s.style = style; s.line = line; s.version++;
	}

	// --- Emplacements ---
	int current() const { return cur; }
	int pending() const { return want; }
	void request(int slot) { want = slot == cur && !lineWaiting() ? -1 : slot; }
	bool lineWaiting() const { return slots[cur].version != loaded; }
	int position() const { return started ? pos % length() : -1; }  // pas joue, -1 a l'arret
	int length() const { return std::max(1, std::min(STEPS, set.length[cur])); }  // pas
	uint32_t playedVersion() const { return loaded; }
	uint32_t slotVersion(int slot) const { return slots[slot].version; }
	bool canUndo() const { return undoCount > 0; }
	bool isExternal() const { return ext; }
	// Pour l'ecran (autre thread) : meme resultat que playing(), sans toucher au cache du moteur
	void heard(Step* o) const { vary(play, length(), set.var, o); }
	const Step* playing() { render(); return shown; }  // ligne avec ses variations, length() pas

	// --- Edition (sur la ligne sans ses variations) : begin() une fois par geste, puis les changements ---
	void begin(int slot) {
		Undo& u = undos[undoPos % UNDO_LEVELS];
		const Slot& s = slots[slot];
		u.slot = slot; u.edited = s.edited; u.style = s.editStyle; u.line = s.editLine; u.whole = false;
		std::copy(s.edit, s.edit + STEPS, u.steps);
		undoPos++;
		undoCount = std::min(undoCount + 1, UNDO_LEVELS);
		source(slot, gesture);
	}
	// Pendant un geste : revient a la ligne telle qu'elle etait au dernier begin(), puis pose une note de len pas.
	// Les notes recouvertes en allongeant reviennent donc quand on raccourcit.
	void setNote(int slot, int i, const Step& st, int len) {
		if (i < 0 || i >= STEPS) return;
		bool ready = editable(slot);
		Step* o = slots[slot].edit;
		std::copy(gesture, gesture + STEPS, o);
		len = std::max(1, std::min(len, STEPS - i));
		for (int k = i + 1; k < STEPS && o[k].type == TIE; k++) o[k] = makeRest();
		o[i] = st;
		for (int k = 1; k < len; k++) o[i + k] = makeTie();
		for (int k = i + len; k < STEPS && o[k].type == TIE; k++) o[k] = makeRest();
		if (len > 1) o[i].slide = false;
		touched(slot, ready);
	}
	// Efface la note qui sonne au pas i, avec ses tenues
	void erase(int slot, int i) {
		Step t[STEPS];
		source(slot, t);
		i = headOf(t, i);
		if (i < 0) return;
		bool ready = editable(slot);
		Step* o = slots[slot].edit;
		o[i] = makeRest();
		for (int k = i + 1; k < STEPS && o[k].type == TIE; k++) o[k] = makeRest();
		touched(slot, ready);
	}
	static int headOf(const Step* s, int i) {  // note qui sonne au pas i, -1 = silence
		while (i > 0 && s[i].type == TIE) i--;
		return s[i].type == NOTE ? i : -1;
	}
	void copy(int from, int to) {
		if (from == to) return;
		begin(to);
		Undo& u = undos[(undoPos + UNDO_LEVELS - 1) % UNDO_LEVELS];
		u.whole = true; u.slotStyle = slots[to].style; u.slotLine = slots[to].line; u.length = set.length[to];
		uint32_t v = slots[to].version;
		slots[to] = slots[from];
		slots[to].version = v + 1;
		set.length[to] = set.length[from];
	}
	void setStep(int slot, int i, const Step& st) {
		if (i < 0 || i >= STEPS) return;
		bool ready = editable(slot);
		slots[slot].edit[i] = st;
		touched(slot, ready);
	}
	Step getStep(int slot, int i) const { Step t[STEPS]; source(slot, t); return t[i]; }
	int undone = 0;  // pattern touche par le dernier undo()
	bool undo() {
		if (!undoCount) return false;
		undoCount--; undoPos--;
		const Undo& u = undos[undoPos % UNDO_LEVELS];
		Slot& s = slots[u.slot];
		bool ready = u.slot == cur && !lineWaiting();
		s.edited = u.edited; s.editStyle = u.style; s.editLine = u.line;
		std::copy(u.steps, u.steps + STEPS, s.edit);
		if (u.whole) { s.style = u.slotStyle; s.line = u.slotLine; set.length[u.slot] = u.length; ready = false; }
		touched(u.slot, ready);
		undone = u.slot;
		return true;
	}
	// Ecrit la variation entendue dans l'emplacement joue ; l'appelant remet ensuite les reglages de variation a zero
	void keep() {
		if (lineWaiting()) return;
		Step t[STEPS];
		int n = length();
		vary(play, n, set.var, t);
		begin(cur);
		bool ready = editable(cur);
		std::copy(t, t + n, slots[cur].edit);
		touched(cur, ready);
	}
	void saveUser(int slot, int to, const char* name) {
		if (to < 0 || to >= USER_LINES) return;
		Step t[STEPS];
		source(slot, t);
		UserLine& u = user[to];
		u.gate = (uint8_t)lineGate(slots[slot].style, slots[slot].line);
		std::copy(t, t + STEPS, u.s);
		std::snprintf(u.name, sizeof u.name, "%s", name);
		u.used = true;
		userChanged(to);
	}
	void userChanged(int line) {
		for (int i = 0; i < SLOTS; i++)
			if (slots[i].style == USER && slots[i].line == line) slots[i].version++;
	}
	void clearUndo() { undoCount = 0; }
	void startAt(int slot) { cur = slot; want = -1; load(); }  // apres reset(), patch relu
	void newVariation() { rng = rng * 1664525u + 1013904223u; set.var.seed = rng | 1u; }

	// --- Transport (SeqClock.hpp) : regles communes aux modules Seq*. La pause gele la lecture sur place, la reprise
	// continue la note en cours ; start() et reset() reviennent au pas 1. A appeler avant process().
	bool running = true, paused = false;
	void start() { running = true; paused = false; rewind = true; }
	void stop() { running = paused = false; reset(); }
	void pause() { running = false; paused = true; }
	void resume() { running = true; paused = false; }
	void allTo(int slot) { cur = slot; want = -1; load(); }  // entree PATTERN, suivi de start() ou reset()
	void rewindNow() { rewind = true; }

	void reset() {
		started = false; wait = -1.f; slideArm = false; sounding = false; gateLeft = 0.f; acc = 0.f;
	}

	// --- Un echantillon ---
	const Output& process(const Input& in) {
		out.eoc = false;
		if (in.external != ext) { ext = in.external; acc = 0.f; since = 1e9f; if (!ext) idle = false; }
		if (in.clock) age = 0.f;
		else age += 1.f;
		if (in.reset || rewind) {
			rewind = false;
			reset();
			if (running && ext && age < 2 * ms && !in.clock) tick();  // horloge arrivee juste avant le depart
		}
		if (!running) {
			if (in.clock) skipped = true;
			out.gate = false;
			return out;
		}
		since += 1.f;
		if (ext) {
			if (in.clock) {
				if (since < sr * 2.f && since > ms && !skipped) period = since;
				skipped = false;
				since = 0.f; idle = false;
				tick();
			}
			else if (!idle && since > period * 2.5f) { idle = true; sounding = false; gateLeft = 0.f; slideArm = false; }  // horloge arretee
		}
		else {
			period = sr * 15.f / std::max(20.f, std::min(300.f, set.tempo));
			if (!started && acc == 0.f) tick();
			else if (acc >= period) { acc -= period; tick(); }
			acc += 1.f;
		}
		if (wait >= 0.f) { wait -= 1.f; if (wait < 0.f) startStep(); }
		if (gateLeft > 0.f) gateLeft -= 1.f;
		bool g = sounding && gateLeft > 0.f;
		if (low > 0) { low--; g = false; }
		out.gate = g;
		float target = pitch + (set.root - 36) / 12.f + set.octave + trans;
		if (justStarted) { trans = in.transpose; target = pitch + (set.root - 36) / 12.f + set.octave + trans; justStarted = false; }
		if (set.glide && out.slide) out.voct += (target - out.voct) * glideK;
		else out.voct = target;
		return out;
	}

private:
	struct Undo { int slot, style, line, slotStyle, slotLine, length; bool edited, whole; Step steps[STEPS]; };
	Step gesture[STEPS];
	float age = 1e9f;                      // depuis la derniere impulsion, meme en pause
	bool rewind = false, skipped = false;  // skipped : impulsion recue pendant la pause
	float sr, period = 6000.f, acc = 0.f, since = 1e9f, wait = -1.f, gateLeft = 0.f, glideK = 1.f;
	float pitch = 0.f, trans = 0.f;
	int ms = 48, low = 0;
	bool ext = false, idle = false, started = false, sounding = false, slideArm = false, justStarted = false;
	int cur = 0, want = -1;
	int pos = 0;      // pas de la boucle
	int barPos = 0;   // pas de la mesure : une boucle de 7 pas tourne contre elle, le swing et les changements la suivent
	uint32_t loaded = 0, rng = 0x5EED1234u;
	Step play[STEPS], shown[STEPS];
	int playGate = 60;
	Variation shownVar;
	int shownLen = 0;
	Undo undos[UNDO_LEVELS];
	int undoPos = 0, undoCount = 0;

	// Copie de travail prete a etre modifiee ; renvoie true si l'emplacement est celui qu'on entend
	bool editable(int slot) {
		Slot& s = slots[slot];
		bool ready = slot == cur && !lineWaiting();
		if (!s.usesEdit()) {
			Step t[STEPS];
			source(slot, t);
			std::copy(t, t + STEPS, s.edit);
			s.edited = true; s.editStyle = s.style; s.editLine = s.line;
		}
		return ready;
	}
	void touched(int slot, bool ready) { slots[slot].version++; if (ready) load(); }  // une retouche s'entend tout de suite

	void load() {
		source(cur, play);
		playGate = lineGate(slots[cur].style, slots[cur].line);
		loaded = slots[cur].version;
		shownLen = 0;
	}
	void render() {
		int n = length();
		if (shownLen == n && shownVar == set.var) return;
		vary(play, n, set.var, shown);
		shownLen = n; shownVar = set.var;
	}

	bool loopEnds() const { return pos + 1 >= length(); }
	// La fin de ce pas coupe-t-elle la ligne ? Alors rien n'est lie par-dessus
	bool leaving() const { return (want >= 0 || lineWaiting()) && (set.changeAt == AT_LOOP ? loopEnds() : barPos == 15); }

	void go(int s) {
		cur = s; want = -1; pos = 0;
		load();
	}
	void tick() {
		if (wait >= 0.f) { wait = -1.f; startStep(); }  // horloge plus rapide que prevu : ne perd pas le pas retarde
		if (!started) {
			started = true; barPos = 0;
			go(want >= 0 ? want : cur);
		}
		else {
			pos %= length();  // boucle raccourcie entre-temps
			const bool bar = barPos == 15, loop = loopEnds();
			out.eoc = loop;
			barPos = (barPos + 1) % 16;
			if ((want >= 0 || lineWaiting()) && (set.changeAt == AT_STEP || (set.changeAt == AT_LOOP ? loop : bar))) {
				if (set.changeAt == AT_LOOP) barPos = 0;
				go(want >= 0 ? want : cur);
				pos = barPos % length();
			}
			else pos = loop ? 0 : pos + 1;
			// Retour a des mesures entieres apres une boucle impaire : le pas 1 retombe sur le temps
			if (length() % 16 == 0 && pos % 16 != barPos) pos = (pos / 16 * 16 + barPos) % length();
		}
		float d = barPos & 1 ? late() : 0.f;
		if (d >= 1.f) wait = d;
		else startStep();
	}
	float late() const { return period * (2.f * std::max(.5f, std::min(.75f, set.swing)) - 1.f); }

	void startStep() {
		render();
		const int n = length(), i = pos % n;
		const Step& s = shown[i];
		const Step& nx = shown[(i + 1) % n];
		const bool leave = leaving();
		const float dur = period + (barPos & 1 ? -late() : late());
		if (s.type == REST || (s.type == TIE && !sounding)) {
			sounding = false; slideArm = false; gateLeft = 0.f; out.slide = false;
			return;
		}
		bool hold = !leave && nx.type == TIE;
		if (s.type == NOTE) {
			bool legato = slideArm && sounding && out.gate;
			if (out.gate && !legato) low = ms;  // la voix doit voir un nouveau front
			out.slide = legato;
			out.accent = s.accent;
			out.velocity = s.vel / 127.f;
			pitch = s.note / 12.f;
			justStarted = true;
			sounding = true;
			slideArm = !leave && s.slide && nx.type == NOTE;
			hold = hold || slideArm;
		}
		float g = playGate * .01f, k = std::max(-1.f, std::min(1.f, set.gate));
		g += k < 0.f ? (g - .1f) * k : (.97f - g) * k;
		gateLeft = hold ? 1e9f : std::max((float)(low + 2 * ms), std::min(g * dur, dur - ms));
	}
};

// Relie les entrees du module (regles de SeqClock.hpp) au moteur. ticks() : impulsions converties en doubles croches.
struct Player {
	Engine& e;
	seqclock::Transport transport;
	bool pulse = false, rewound = false;
	bool& running;
	bool& paused;
	explicit Player(Engine& en) : e(en), running(en.running), paused(en.paused) {}
	void setExternal(bool) {}
	void start() { e.start(); }
	void stop() { e.stop(); }
	void pause() { e.pause(); }
	void resume() { e.resume(); }
	void reset() { e.rewindNow(); }
	void allTo(int p) { e.allTo(p); }
	void clockIn() { pulse = true; }
	// Un appel par echantillon, avant Engine::process(). RUN debranche : le module joue toujours.
	void process(bool runOn, float run, bool rstOn, float rst, bool clkOn, float clk, bool patOn, float pat) {
		pulse = false;
		rewound = transport.process(*this, false, runOn, run, rstOn, rst, clkOn, clk, patOn, pat);
		if (!runOn && !running) { if (paused) resume(); else { start(); rewound = true; } }
	}
};

}  // namespace basslines
