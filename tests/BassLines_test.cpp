// Test hors Rack du module BassLines : banque, variations, lecture, chaine, edition.
// g++ -std=c++11 -O2 -I src tests/BassLines_test.cpp -o basslines_test && ./basslines_test   (-v : lignes et variations)
#include "BassLinesEngine.hpp"
#include "BassLinesMidi.hpp"
#include <chrono>
#include <memory>
#include <vector>
using namespace basslines;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("ECHEC l.%d : ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool sane(const Step* s, int n) { Step t[STEPS]; std::copy(s, s + n, t); sanitize(t, n); return std::equal(s, s + n, t); }
static int notes(const Step* s, int n) { int c = 0; for (int i = 0; i < n; i++) c += s[i].type == NOTE; return c; }

struct Ev { long t; int slot, pos; float voct; bool legato, accent; float vel; };
// Joue le moteur et releve les notes (front du gate, ou changement de hauteur glisse)
struct Rig {
	std::unique_ptr<Engine> e{new Engine};
	Input in;
	long t = 0;
	bool g = false; float v = 0;
	std::vector<Ev> ev;
	std::vector<int> barSlots;  // emplacement joue a chaque debut de mesure
	std::vector<long> eoc;
	int lastPos = -1, lastSlot = -1;
	long high = 0;
	void step(bool ck = false, bool rs = false) {
		in.clock = ck; in.reset = rs;
		const Output& o = e->process(in);
		if (o.gate && !g) ev.push_back({t, e->current(), e->position(), o.voct, false, o.accent, o.velocity});
		else if (o.gate && o.slide && std::fabs(o.voct - v) > 1e-6f) ev.push_back({t, e->current(), e->position(), o.voct, true, o.accent, o.velocity});
		if (o.eoc) eoc.push_back(t);
		int p = e->position();
		if (p % 16 == 0 && p >= 0 && (p != lastPos || e->current() != lastSlot)) barSlots.push_back(e->current());
		lastPos = p; lastSlot = e->current();
		g = o.gate; v = o.voct; high += g; t++;
	}
	void run(double bars) { long n = (long)(bars * 16 * 48000 * 15 / e->set.tempo); while (n-- > 0) step(); }
	void clocks(int n, int per) { in.external = true; for (int i = 0; i < n; i++) { step(true); for (int k = 1; k < per; k++) step(); } }
	std::string bars() const { std::string s; for (int b : barSlots) s += "ABCD"[b]; return s; }
};

static void bankAndText() {
	int total = 0;
	std::unique_ptr<Engine> e(new Engine);
	for (int st = 0; st < USER; st++) for (int l = 0; l < Engine::count(st); l++, total++) {
		e->select(0, st, l);
		Step s[STEPS], d[STEPS];
		e->source(0, s);
		for (int n : {16, 32, 64}) {
			CHECK(sane(s, n), "%s : glisse ou tenue dans le vide en %d pas", e->lineName(st, l), n);
			Step o[STEPS]; Variation v; v.seed = 99;
			vary(s, n, v, o);
			CHECK(std::equal(s, s + n, o), "%s : modifiee sans variation", e->lineName(st, l));
		}
		CHECK(notes(s, 16) > 0, "mesure vide");
		CHECK(decode(encode(s), d) && std::equal(s, s + STEPS, d), "texte aller-retour");
	}
	CHECK(total == 81, "81 lignes (%d)", total);
	Step d[STEPS], ref[STEPS];
	std::fill(d, d + STEPS, makeNote(3)); std::copy(d, d + STEPS, ref);
	for (const char* bad : {"", "0 0", "x", "99 .", "0!~:200 .", "0:", "- - 0a"}) CHECK(!decode(bad, d) && std::equal(d, d + STEPS, ref), "texte invalide accepte : %s", bad);
	std::string many; for (int i = 0; i < 65; i++) many += ". ";
	CHECK(!decode(many, d), "65 pas acceptes");
	Step q = makeNote(-5, true, true); q.vel = 33; std::fill(ref, ref + STEPS, makeRest()); ref[0] = q; ref[1] = makeNote(2);
	CHECK(decode(encode(ref), d) && d[0] == q, "velocite conservee");
}

static void variations() {
	std::unique_ptr<Engine> e(new Engine);
	uint32_t rng = 7;
	auto rnd = [&] { rng = rng * 1664525u + 1013904223u; return (rng >> 8) / 16777216.f; };
	int changed = 0, tot = 0;
	for (int st = 0; st < USER; st++) for (int l = 0; l < Engine::count(st); l++) {
		e->select(0, st, l);
		Step s[STEPS], o[STEPS], p[STEPS];
		e->source(0, s);
		for (int n : {16, 32, 64}) {
			for (int k = 0; k < 60; k++) {
				Variation v; v.density = rnd() * 2 - 1; v.variation = rnd(); v.accent = rnd() * 2 - 1; v.slide = rnd() * 2 - 1; v.rotate = (int)(rnd() * 17) - 8; v.seed = 1 + (uint32_t)(rnd() * 1e6f);
				vary(s, n, v, o); vary(s, n, v, p);
				CHECK(std::equal(o, o + n, p), "tirage non reproductible");
				CHECK(sane(o, n), "variation incoherente");
				CHECK(notes(o, n) > 0, "ligne videe");
			}
			Variation v; int prev = 1000;
			for (int k = 0; k <= 10; k++) { v.density = -k * .1f; vary(s, n, v, o); int c = notes(o, n); CHECK(c <= prev, "DENSITY a gauche ajoute des notes"); prev = c; if (s[0].type == NOTE) CHECK(o[0].type == NOTE, "premier pas retire"); }
			CHECK(prev == 1, "DENSITY au minimum : une seule note (%d)", prev);
			prev = 0;
			for (int k = 0; k <= 10; k++) { v.density = k * .1f; vary(s, n, v, o); int c = notes(o, n); CHECK(c >= prev, "DENSITY a droite retire des notes"); prev = c; for (int i = 0; i < n; i++) if (s[i].type == NOTE) CHECK(o[i] == s[i], "DENSITY a droite modifie la ligne"); }
			v = Variation(); v.accent = -1; vary(s, n, v, o); for (int i = 0; i < n; i++) CHECK(!o[i].accent, "ACCENT au minimum");
			v = Variation(); v.slide = -1; vary(s, n, v, o); for (int i = 0; i < n; i++) CHECK(!o[i].slide, "SLIDE au minimum");
			// Hauteurs prises dans la ligne, quel que soit le tirage
			v = Variation(); v.variation = 1; v.seed = 5 + l; vary(s, n, v, o);
			for (int i = 0; i < n; i++) if (o[i].type == NOTE) { bool f = false; for (int j = 0; j < n; j++) f = f || (s[j].type == NOTE && (s[j].note - o[i].note) % 12 == 0); CHECK(f, "hauteur etrangere"); }
			// Des le minimum du potard on entend quelque chose, et de plus en plus en montant
			prev = 0; for (float x : {.01f, .4f, 1.f}) { int d = 0; for (int q = 1; q <= 20; q++) { v.variation = x; v.seed = (uint32_t)q; vary(s, n, v, o); int diff = 0; for (int i = 0; i < n; i++) diff += o[i] != s[i]; if (notes(s, 16) > 1) CHECK(diff > 0, "%s : VARIATION a %.2f sans effet", e->lineName(st, l), x); d += diff; } CHECK(d >= prev, "VARIATION non croissante"); prev = d; }
			v.variation = 1; v.seed = 5 + l; vary(s, n, v, o);
			tot++; changed += !std::equal(s, s + n, o);
			if (n == 64) for (int a = 0; a < 4; a++) for (int b = a + 1; b < 4; b++) if (std::equal(s + a * 16, s + a * 16 + 16, s + b * 16) && a > 0) {
				v = Variation(); v.variation = .5f; vary(s, n, v, o);
				CHECK(std::equal(o + a * 16 + 1, o + a * 16 + 15, o + b * 16 + 1), "mesures identiques devenues differentes");
			}
		}
	}
	CHECK(changed > tot * 9 / 10, "VARIATION a fond change la ligne (%d / %d)", changed, tot);
	Step s[STEPS], o[STEPS], back[STEPS]; e->select(0, ACID, 5); e->source(0, s);
	Variation v; v.rotate = 3; vary(s, 32, v, o); v.rotate = -3; vary(o, 32, v, back);
	CHECK(o[3] == s[0], "ROTATE positif : plus tard"); CHECK(std::equal(s, s + 32, back), "ROTATE aller-retour");
}

static void playback() {
	// Toutes les lignes, chaque longueur, comparees pas a pas
	for (int st = 0; st < USER; st++) for (int l = 0; l < Engine::count(st); l++) for (int len : {1, 2, 4}) {
		Rig r; Engine& e = *r.e;
		e.setSampleRate(12000); e.set.tempo = 240;  // 750 echantillons par pas
		e.select(0, st, l); e.set.length[0] = len;
		Step s[STEPS]; e.source(0, s);
		int n = len * 16; size_t k = 0; bool snd = false;
		for (int i = 0; i < n; i++) {
			for (int j = 0; j < 750; j++) r.step();
			if (s[i].type == REST) snd = false;
			if (s[i].type != NOTE) { CHECK(r.ev.size() == k, "%s pas %d : note en trop", e.lineName(st, l), i); if (s[i].type == TIE) CHECK(snd, "tenue"); continue; }
			bool leg = i > 0 && s[i - 1].type == NOTE && s[i - 1].slide;
			snd = true;
			if (leg && s[i].note == s[i - 1].note) { CHECK(r.ev.size() == k, "glisse sur la meme note : pas de nouveau front"); continue; }
			CHECK(r.ev.size() == k + 1, "%s (%d mes.) pas %d : %d notes au lieu d'une", e.lineName(st, l), len, i, (int)(r.ev.size() - k));
			if (r.ev.size() != k + 1) return;
			const Ev& v = r.ev[k++];
			CHECK(v.legato == leg, "%s pas %d : front %d", e.lineName(st, l), i, v.legato);
			CHECK(std::fabs(v.voct - (s[i].note + 33 - 60) / 12.f) < 1e-5f, "hauteur"); CHECK(v.accent == s[i].accent, "accent au front du gate");
			CHECK(std::fabs(v.vel - s[i].vel / 127.f) < 1e-5f, "velocite"); CHECK(v.t - i * 750L <= 13, "retard %ld", v.t - i * 750L);
		}
	}
	// Fin de boucle, transposition, tonique
	Rig r; r.e->set.length[0] = 2; r.run(8.01);
	CHECK(r.eoc.size() == 4, "EOC toutes les 2 mesures (%d)", (int)r.eoc.size());
	Rig a; a.e->set.root = 0; a.e->set.octave = 1; a.in.transpose = .25f; a.run(.05);
	CHECK(std::fabs(a.ev[0].voct - (-2.f + .25f)) < 1e-5f, "C, octave +1, transposition : %.3f", a.ev[0].voct);
	// GATE : plus court a gauche, plus long a droite, toujours un trou entre deux notes
	long h[3]; size_t c[3]; for (int k = 0; k < 3; k++) { Rig g; g.e->set.gate = (float)(k - 1); g.e->select(0, TECHNO, 2); g.run(4); h[k] = g.high; c[k] = g.ev.size(); }
	CHECK(h[0] < h[1] && h[1] < h[2] && c[0] == c[1] && c[1] == c[2], "GATE : %ld %ld %ld, notes %d %d %d", h[0], h[1], h[2], (int)c[0], (int)c[1], (int)c[2]);
	// SWING : pas impairs retardes, pas pairs a l'heure
	for (int extc = 0; extc < 2; extc++) {
		Rig w; w.e->select(0, TECHNO, 2); w.e->set.swing = .625f; w.e->set.tempo = 120;
		if (extc) w.clocks(32, 6000); else w.run(2);
		for (const Ev& x : w.ev) { long q = x.t % 12000; if (extc && x.t < 12000) continue; CHECK(q <= 60 || std::labs(q - 7500) <= 60, "swing %s : %ld", extc ? "externe" : "interne", q); }
	}
	// Glisse faite par V/OCT
	Rig p; p.e->set.glide = true; p.e->select(0, ACID, 0); p.e->set.tempo = 120; p.run(5.02 / 16);
	CHECK(p.v < (12 - 27) / 12.f && p.v > -27 / 12.f, "V/OCT glisse progressivement (%.3f)", p.v);
}

static void clocking() {
	Rig r; r.in.external = true;
	for (int i = 0; i < 5000; i++) r.step();
	CHECK(r.ev.empty(), "horloge branchee mais muette : rien ne joue");
	r.clocks(16, 5000); size_t n = r.ev.size();
	for (int i = 0; i < 48000; i++) r.step();
	CHECK(!r.g && r.ev.size() == n, "horloge arretee : gate a zero");
	// Tenue interrompue par l'arret de l'horloge
	Rig h; h.e->select(0, HOUSE, 10); Step s[STEPS]; h.e->source(0, s); CHECK(s[1].type == TIE, "Velvet commence par une tenue");
	h.clocks(1, 5000); h.clocks(1, 5000); CHECK(h.g, "tenue"); for (int i = 0; i < 48000; i++) h.step(); CHECK(!h.g, "tenue coupee quand l'horloge s'arrete");
	// RESET avant, avec et juste apres l'horloge : le premier pas est joue une seule fois
	for (int d = -30; d <= 30; d += 10) {
		Rig q; q.clocks(7, 5000);
		q.ev.clear(); long t0 = q.t;
		for (int i = -30; i < 4970; i++) q.step(i == 0, i == d);
		CHECK(q.e->position() == 0, "reset a %d echantillons : pas %d", d, q.e->position());
		int fr = 0; for (const Ev& x : q.ev) fr += x.pos == 0 && x.t >= t0;
		CHECK(fr == 1, "reset a %d : premier pas joue %d fois", d, fr);
		q.step(true); CHECK(q.e->position() == 1, "puis pas 1");
	}
	// Horloge irreguliere avec swing : un pas par impulsion
	Rig j; j.e->set.swing = .75f; uint32_t g = 3; for (int i = 0; i < 400; i++) { g = g * 1664525u + 1013904223u; j.clocks(1, 1500 + (g >> 16) % 6000); CHECK(j.e->position() == i % 64, "pas %d au lieu de %d", j.e->position(), i % 64); }
	// Autres frequences d'echantillonnage
	for (float sr : {8000.f, 44100.f, 192000.f}) { Rig z; z.e->setSampleRate(sr); z.e->select(0, TECHNO, 2); for (long i = 0; i < (long)(sr * 15 / 126 * 16) - 2; i++) z.step(); CHECK(z.ev.size() == 16, "%.0f Hz : %d notes", sr, (int)z.ev.size()); }
}

static void chaining() {
	auto play = [](int a, int b, int c, int d, int order, double bars) { Rig r; Engine& e = *r.e; e.set.tempo = 240; e.set.chain = true; e.set.order = order; int x[4] = {a, b, c, d}; for (int i = 0; i < 4; i++) { e.set.bars[i] = x[i]; e.set.length[i] = 1 << (i % 3); } r.run(bars - .1); return r.bars(); };
	std::string s;
	CHECK((s = play(8, 4, 0, 4, 0, 20)) == "AAAAAAAABBBBDDDDAAAA", "chaine 8 4 OFF 4 : %s", s.c_str());
	CHECK((s = play(1, 1, 1, 1, 1, 12)) == "ABACADABACAD", "A B A C A D : %s", s.c_str());
	CHECK((s = play(2, 1, 0, 1, 1, 12)) == "AABAADAABAAD", "A revient, C OFF : %s", s.c_str());
	CHECK((s = play(0, 2, 1, 0, 1, 6)) == "BBCBBC", "A OFF : comme A B C D : %s", s.c_str());
	CHECK((s = play(0, 0, 1, 0, 2, 4)) == "CCCC", "un seul actif : %s", s.c_str());
	CHECK((s = play(0, 0, 0, 0, 0, 4)) == "AAAA", "tout OFF : %s", s.c_str());
	s = play(1, 1, 1, 1, 2, 400); int cnt[4] = {}, rep = 0; for (size_t i = 0; i < s.size(); i++) { cnt[s[i] - 'A']++; rep += i && s[i] == s[i - 1]; }
	CHECK(!rep, "RANDOM : jamais deux fois le meme"); for (int c : cnt) CHECK(c > 70 && c < 130, "RANDOM equilibre (%d)", c);
	// BARS plus court que LENGTH : la ligne est coupee et repart de sa premiere mesure
	{ Rig r; Engine& e = *r.e; e.set.tempo = 240; e.set.chain = true; e.set.bars[0] = 2; e.set.bars[1] = 1; e.set.bars[2] = e.set.bars[3] = 0; r.run(4.02); CHECK(r.bars() == "AABAA" && e.position() / 16 == 1, "coupee : %s, pas %d", r.bars().c_str(), e.position()); }
	// Appui pendant la chaine, y compris sur un emplacement OFF
	{ Rig r; Engine& e = *r.e; e.set.tempo = 240; e.set.chain = true; int b[4] = {4, 2, 0, 1}; for (int i = 0; i < 4; i++) { e.set.bars[i] = b[i]; e.set.length[i] = 2; } r.run(.5); e.request(2); CHECK(e.pending() == 2, "en attente"); r.run(8.4); CHECK(r.bars() == "ACCDAAAAB", "saut vers C (OFF) puis suite : %s", r.bars().c_str()); }
	// RESET reprend au premier actif
	{ Rig r; Engine& e = *r.e; e.set.tempo = 240; e.set.chain = true; e.set.bars[0] = e.set.bars[2] = 0; e.set.bars[1] = 1; e.set.bars[3] = 1; r.run(1.5); CHECK(e.current() == 3, "D"); r.step(false, true); CHECK(e.current() == 1 && e.position() == 0, "reset : B"); }
	// Hors chaine : au pas, a la mesure, a la boucle
	for (int m = 0; m < 3; m++) { Rig r; Engine& e = *r.e; e.set.tempo = 240; e.set.changeAt = m; e.set.length[0] = 2; r.run(.5); e.request(1); r.run(.1);
		CHECK((e.current() == 1) == (m == AT_STEP), "changement, mode %d", m); if (m == AT_STEP) CHECK(e.position() % 16 > 7, "place dans la mesure gardee");
		r.run(.5); CHECK((e.current() == 1) == (m != AT_LOOP), "mesure suivante, mode %d", m); r.run(1); CHECK(e.current() == 1, "fin de boucle, mode %d", m); }
	// Changer de ligne attend la mesure
	{ Rig r; Engine& e = *r.e; e.set.tempo = 240; r.run(1.5); Step a[STEPS]; std::copy(e.playing(), e.playing() + 64, a); e.select(0, TECHNO, 3); r.run(.2); CHECK(std::equal(a, a + 64, e.playing()), "ligne en attente"); CHECK(e.lineWaiting(), "signalee"); r.run(.4); Step b[STEPS]; e.source(0, b); CHECK(std::equal(b, b + 64, e.playing()) && e.position() < 16, "nouvelle ligne depuis son debut"); }
}

static void editing() {
	Rig r; Engine& e = *r.e; Step orig[STEPS], s[STEPS];
	e.source(0, orig); r.run(.1);
	e.begin(0); e.setStep(0, 1, makeNote(7, true));
	CHECK(e.getStep(0, 1) == makeNote(7, true) && e.playing()[1] == makeNote(7, true) && !e.lineWaiting(), "retouche entendue tout de suite");
	CHECK(e.slots[0].usesEdit() && !e.slots[1].usesEdit(), "seul A est retouche");
	e.select(1, ACID, 0); CHECK(e.getStep(1, 1) != e.getStep(0, 1), "meme ligne en B : intacte");
	e.select(0, HOUSE, 2); CHECK(!e.slots[0].usesEdit(), "autre ligne"); e.select(0, ACID, 0); CHECK(e.getStep(0, 1) == makeNote(7, true), "retour : retouche gardee");
	CHECK(e.undo(), "annuler"); e.source(0, s); CHECK(std::equal(s, s + STEPS, orig) && !e.slots[0].edited, "annule : ligne d'origine");
	CHECK(!e.undo(), "plus rien a annuler");
	for (int i = 0; i < 20; i++) { e.begin(0); e.setStep(0, i, makeNote(i)); }
	int u = 0; while (e.undo()) u++; CHECK(u == UNDO_LEVELS, "%d annulations", u); CHECK(e.getStep(0, 3) == makeNote(3) && e.getStep(0, 4) == orig[4], "les 4 premieres restent");
	// KEEP
	Rig k; Engine& f = *k.e; k.run(.1); f.set.var.variation = .8f; f.set.var.density = .3f; f.set.var.rotate = 2; f.set.length[0] = 2;
	Step heard[STEPS], full[STEPS]; f.source(0, full); std::copy(f.playing(), f.playing() + 32, heard);
	f.keep(); f.set.var = Variation(); CHECK(std::equal(heard, heard + 32, f.playing()), "KEEP : identique a ce qu'on entendait");
	CHECK(f.getStep(0, 40) == full[40], "mesures 3 et 4 intactes"); for (int n : {1, 2, 4}) { f.set.length[0] = n; CHECK(sane(f.playing(), n * 16), "KEEP puis %d mesures", n); }
	f.undo(); f.source(0, s); CHECK(std::equal(s, s + STEPS, full), "KEEP annule");
	uint32_t sd = f.set.var.seed; f.newVariation(); CHECK(f.set.var.seed != sd, "NEW");
	// USER
	f.begin(0); f.setStep(0, 0, makeNote(5)); f.saveUser(0, 63, "A name that is far too long"); f.select(2, USER, 63);
	CHECK(f.getStep(2, 0) == makeNote(5) && std::strlen(f.lineName(USER, 63)) == 19 && f.lineGate(USER, 63) == 55, "ligne USER"); f.select(3, USER, 5); CHECK(!std::strcmp(f.lineName(USER, 5), "(empty)"), "vide");
	Rig z; z.e->select(0, USER, 1); z.run(5); CHECK(z.ev.empty(), "ligne vide : silence");
}

// Petit fichier MIDI : {tick, note, velocite (0 = fin), canal}
struct M { int t, n, v, ch; };
static std::vector<uint8_t> smf(std::vector<std::vector<M>> tracks, int div = 96, bool running = false) {
	std::vector<uint8_t> f = {'M','T','h','d',0,0,0,6,0,1,0,(uint8_t)tracks.size(),(uint8_t)(div >> 8),(uint8_t)div};
	for (auto& tr : tracks) {
		std::stable_sort(tr.begin(), tr.end(), [](const M& a, const M& b) { return a.t < b.t; });
		std::vector<uint8_t> d = {0, 0xff, 3, 2, 'a', 'b'}; int t = 0, st = -1;
		for (const M& m : tr) { int dt = m.t - t; t = m.t; if (dt > 16383) d.push_back(0x80 | (dt >> 14)); if (dt > 127) d.push_back(0x80 | ((dt >> 7) & 127)); d.push_back(dt & 127); int s = 0x90 | m.ch; if (!running || s != st) d.push_back(s); st = s; d.push_back(m.n); d.push_back(m.v); }
		d.insert(d.end(), {0, 0xff, 0x2f, 0});
		f.insert(f.end(), {'M','T','r','k', 0, 0, (uint8_t)(d.size() >> 8), (uint8_t)d.size()}); f.insert(f.end(), d.begin(), d.end());
	}
	return f;
}
static std::string mid(const std::vector<uint8_t>& f, int n, UserLine* out = nullptr) { UserLine u; if (!midiToLine(f.data(), f.size(), u)) return "non"; for (int k : {16, 32, 64}) { Step t[STEPS]; std::copy(u.s, u.s + 64, t); if (k == n) CHECK(sane(t, k), "ligne MIDI incoherente"); } if (out) *out = u; return encode(u.s, n); }
static void midi() {
	std::string s; UserLine u;
	// 24 ticks par pas : accents, silence, tenue de 3 pas, glisse par chevauchement
	std::vector<M> a = {{0,36,120,0},{12,36,0,0},{24,39,80,0},{38,39,0,0},{72,36,80,0},{144,36,0,0},{144,43,90,0},{174,43,0,0},{168,48,90,0},{180,48,0,0}};
	for (bool run : {false, true}) { s = mid(smf({a}, 96, run), 16, &u); CHECK(s == "0!:120 3:80 . 0:80 - - 7~ 12 . . . . . . . .", "lecture : %s", s.c_str()); }
	CHECK(u.gate >= 50 && u.gate <= 60, "gate %d", u.gate); CHECK(std::equal(u.s, u.s + 16, u.s + 48), "une mesure repetee");
	s = mid(smf({{{0,40,100,0},{24,40,0,0},{24,47,100,0},{48,47,0,0}}}), 4); CHECK(s == "0 7 . .", "velocite constante : pas d'accent : %s", s.c_str());
	s = mid(smf({{{0,48,90,0},{0,36,90,0},{0,43,90,0},{20,48,0,0},{20,36,0,0},{20,43,0,0}}}), 2); CHECK(s == "0 .", "accord : note la plus grave : %s", s.c_str());
	s = mid(smf({{{0,72,90,0},{20,72,0,0}}, {{0,30,90,9},{20,30,0,9}}, {{24,33,90,1},{44,33,0,1}}}), 3); CHECK(s == ". 0 .", "piste de basse, sans la batterie : %s", s.c_str());
	s = mid(smf({{{384 * 3 + 48,36,90,0},{384 * 3 + 60,36,0,0},{384 * 4,38,90,0},{384 * 4 + 12,38,0,0}}}), 32); CHECK(s.substr(0, 9) == ". . 0 . ." && s.size() > 32 && s[32] == '2', "demarre a la mesure de la premiere note : %s", s.c_str());
	s = mid(smf({{{0,36,90,0},{96,36,0,0},{60,41,90,0},{70,41,0,0}}}), 4); CHECK(s == "0~ 0~ 0~ 5" || s == "0~ 0~ 5 ." , "note tenue puis glissee : %s", s.c_str());
	s = mid(smf({{{0,20,90,0},{10,20,0,0},{24,120,90,0},{34,120,0,0}}}), 2); CHECK(s == "0 28", "grand saut ramene : %s", s.c_str());
	// Fichiers abimes : ni plantage ni boucle
	std::vector<uint8_t> f = smf({a, a}); CHECK(mid({}, 16) == "non" && mid({'M','T','h','d'}, 16) == "non", "vide"); CHECK(mid(smf({{}}), 16) == "non", "aucune note");
	for (size_t n = 0; n < f.size(); n++) mid(std::vector<uint8_t>(f.begin(), f.begin() + n), 64);
	uint32_t g = 5; for (int k = 0; k < 30000; k++) { std::vector<uint8_t> x = f; for (int q = 0; q < 1 + k % 6; q++) { g = g * 1664525u + 1013904223u; x[(g >> 8) % x.size()] = (uint8_t)(g >> 24); } mid(x, 64); }
	char n[20]; lineNameFromPath("C:\\a.b\\My_Bass Line long name.mid", n, sizeof n); CHECK(!std::strcmp(n, "My Bass Line l"), "nom : %s", n); lineNameFromPath("/x/\xc3\xa9.mid", n, sizeof n); CHECK(!std::strcmp(n, "MIDI"), "nom sans lettre ASCII");
}

static void robust() {
	uint32_t g = 11; auto rnd = [&](int n) { g = g * 1664525u + 1013904223u; return (int)((g >> 12) % (uint32_t)n); };
	Rig r; Engine& e = *r.e; e.setSampleRate(8000); long lows = 0;
	for (int i = 0; i < 3000000; i++) {
		if (rnd(200) == 0) switch (rnd(14)) {
			case 0: e.select(rnd(4), rnd(5) - 1 + 1, rnd(90)); break; case 1: e.request(rnd(4)); break; case 2: e.set.length[rnd(4)] = 1 << rnd(3); break;
			case 3: e.set.bars[rnd(4)] = rnd(5); break; case 4: e.set.chain = rnd(2); break; case 5: e.set.order = rnd(3); break; case 6: e.set.changeAt = rnd(3); break;
			case 7: e.set.var.density = rnd(21) * .1f - 1; e.set.var.variation = rnd(11) * .1f; e.set.var.slide = rnd(21) * .1f - 1; e.set.var.rotate = rnd(17) - 8; break;
			case 8: e.begin(rnd(4)); e.setStep(rnd(4), rnd(70) - 3, rnd(3) ? makeNote(rnd(60) - 30, rnd(2), rnd(2)) : rnd(2) ? makeTie() : makeRest()); break;
			case 9: e.undo(); break; case 10: e.keep(); break; case 11: e.set.swing = .5f + rnd(26) * .01f; e.set.gate = rnd(21) * .1f - 1; break;
			case 12: r.in.external = rnd(2); break; case 13: e.saveUser(rnd(4), rnd(64), "x"); e.newVariation(); break; }
		r.step(rnd(300) == 0, rnd(5000) == 0);
		if (!(r.v > -8 && r.v < 8)) lows++;
		if (r.ev.size() > 1000) { r.ev.clear(); r.barSlots.clear(); r.eoc.clear(); }
	}
	CHECK(!lows, "tension hors plage"); CHECK(sane(e.playing(), e.length() * 16), "etat final coherent");
}

int main(int c, char** a) {
	if (c > 1 && !std::strcmp(a[1], "-v")) {
		std::unique_ptr<Engine> e(new Engine);
		for (int st = 0; st < USER; st++) for (int l = 0; l < Engine::count(st); l++) { Step s[STEPS], o[STEPS]; e->select(0, st, l); e->source(0, s); Variation v; v.variation = .4f; vary(s, 16, v, o); std::printf("%-16s %s\n%-16s %s\n", e->lineName(st, l), encode(s, 16).c_str(), "  variation 40%", encode(o, 16).c_str()); }
	}
	bankAndText(); variations(); playback(); clocking(); chaining(); editing(); midi(); robust();
	Rig r; r.e->set.var.variation = .5f; auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 48000 * 20; i++) r.e->process(r.in);
	double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); std::printf("CPU PC : %.3f %% d'un coeur, moteur %d octets\n", s / 20 * 100, (int)sizeof(Engine));
	std::printf("%d controles, %d echecs\n", checks, fails);
	return fails ? 1 : 0;
}
