// Rumble - son : reverbe grave / delay / synthe -> drive -> filtre -> groove -> duck.
// C++11, sans dependance a Rack. Allocations dans init() seulement. Spec : docs/Specs/Rumble_Specs.md
// License: GPL-3.0-or-later (see LICENSE)
//
// Signaux normalises : 1.0 = crete nominale (5 V dans le module).
#pragma once
#include <vector>
#include "RumbleEngine.hpp"
#include "dsp/AulaEngine.hpp"   // a compiler avec src/dsp/AulaEngine.cpp

namespace rumble {

inline float softClip(float x) {
	x = clampf(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, s1 = 0.f, s2 = 0.f;
	void set(float sr, float fc, float q, bool hp) {
		float w = 6.2831853f * fc / sr, c = std::cos(w), al = std::sin(w) / (2.f * q), inv = 1.f / (1.f + al);
		b1 = (hp ? -(1.f + c) : 1.f - c) * inv;
		b0 = b2 = .5f * std::fabs(b1);
		a1 = -2.f * c * inv;
		a2 = (1.f - al) * inv;
	}
	void clear() { s1 = s2 = 0.f; }
	float process(float x) {
		float y = b0 * x + s1;
		s1 = b1 * x - a1 * y + s2;
		s2 = b2 * x - a2 * y;
		return y;
	}
};

// Reverbe mono : la Room d'AULA (qualite Eco, sans pre-delai), choisie a l'ecoute le 2027-01-01.
// Rien n'est garde au-dessus de 300 Hz : elle est calculee vers 12 kHz, quatre fois moins souvent.
struct RoomReverb {
	void init(float sr) {
		down = std::max(1, (int)std::lround(sr / 12000.f));
		c = aula::Controls();
		c.mode = aula::MODE_ROOM; c.quality = aula::QUALITY_ECO; c.mix = 1.f; c.predelayMs = 0.f; c.earlyLate = .8f;
		c.diffusion = .85f; c.modDepth = .1f; c.modRate = .4f; c.lowCut = 20.f; c.highCut = 3500.f; c.highDamp = .85f;
		engine.setControls(c);
		engine.setSampleRate(sr / (float)down);
		sum = y0 = y1 = 0.f; n = 0;
	}
	void set(float decay, float size) {
		if (decay == c.decay && size == c.size) return;
		c.decay = decay; c.size = size;
		engine.setControls(c);
	}
	void clear() { engine.requestClear(); }     // reparti sur quelques blocs, pendant process()
	float process(float x) {
		sum += x;
		if (++n >= down) {
			float l, r;
			x = sum / (float)down;
			engine.process(x, x, l, r);
			y0 = y1; y1 = .5f * (l + r); sum = 0.f; n = 0;
		}
		return y0 + (y1 - y0) * (float)(n + 1) / (float)down;
	}
private:
	aula::Engine engine;
	aula::Controls c;
	int down = 4, n = 0;
	float sum = 0.f, y0 = 0.f, y1 = 0.f;
};

// Kick raccourci a une double croche, rejoue au debut des doubles croches suivantes.
struct KickRepeat {
	std::vector<float> buf[2];
	int rec = 0, recPos = -1, recLen = 0, play = 0, playPos = -1, playLen = 0, fade = 1;
	double energy = 0.0;

	void init(float sr) {
		for (auto& b : buf) b.assign((size_t)(.27f * sr) + 1, 0.f);
		fade = std::max(1, (int)(.03f * sr));
		clear();
	}
	void clear() { recPos = playPos = -1; recLen = playLen = 0; }
	void kick(float stepLen) {
		if (recPos >= 0) finish();
		rec ^= 1; recPos = 0; energy = 0.0;
		recLen = std::min((int)buf[0].size(), std::max(fade * 2, (int)stepLen));
	}
	void start() {
		if (recPos >= 0) finish();      // double croche un peu courte
		play = rec; playPos = 0;
	}
	void stop() { if (playPos >= 0) playLen = std::min(playLen, playPos + fade / 6); }
	// Renvoie vrai quand une capture se termine : lastRms est alors a jour.
	bool process(float in, float& out) {
		out = 0.f;
		if (playPos >= 0) {
			if (playPos < playLen) {
				out = buf[play][playPos] * std::min(1.f, (float)(playLen - playPos) / (float)(fade / 6));
				playPos++;
			}
			else playPos = -1;
		}
		if (recPos >= 0) {
			float w = std::min(1.f, (float)(recLen - recPos) / (float)fade), y = in * w;
			buf[rec][recPos++] = y;
			energy += y * y;
			if (recPos >= recLen) finish();
		}
		const bool done = finished;
		finished = false;
		return done;
	}
	float lastRms = 0.f;

private:
	bool finished = false;
	void finish() {
		lastRms = (float)std::sqrt(energy / std::max(1, recPos));
		// fondu de fin si la capture a ete ecourtee
		int n = std::min(fade, recPos);
		if (recPos < recLen) for (int i = 0; i < n; i++) buf[rec][recPos - 1 - i] *= (float)i / (float)n;
		playLen = recPos;
		recPos = -1;
		finished = true;
	}
};

struct Inputs {
	float kick = 0.f;
	bool clock = false, clockConnected = false, reset = false;
};
// CV : s'ajoutent au son, jamais aux potards (KEEP ne les y inscrit donc pas)
struct CvOffsets { float source = 0.f, cutoffOct = 0.f, tuneOct = 0.f; };
struct Outputs { float rumble = 0.f, duck = 0.f; bool kickHit = false, stepStart = false; };

class Rumble {
public:
	Patterns pat;
	RoomReverb rev;
	Clock clock;
	Step cur;

	explicit Rumble(uint32_t seed = 1u) : pat(seed) {}

	void init(float sampleRate) {
		sr = sampleRate;
		rev.init(sr); rep.init(sr); clock.init(sr);
		pre1.set(sr, 300.f, .707f, false); pre2 = pre1;
		dc.set(sr, 20.f, .707f, true); hp.set(sr, 28.f, .707f, true);
		cGroove = coef(.006f); cDuckDown = coef(.001f); cDuckUp = coef(.002f);
		cEnv = coef(.005f); cGlide = coef(.010f); cParam = 1.f - std::exp(-(float)BLOCK / (.01f * sr));
		cDetFast = coef(.0005f); cDetSlow = coef(.03f);
		reset();
	}
	void reset() {
		rep.clear(); clock.restart(); pat.restart(); revTail = 0;
		pre1.clear(); pre2.clear(); dc.clear(); hp.clear(); lpA.clear(); lpB.clear();
		kickRms = kickLevel = KICK_REF; revGain = REV_START; post = level = 1.f;
		eRev = ePost = 0.0; nBeat = 0; grv = 0.f; duckG = 1.f; synEnv = 0.f;
		repLp1 = repLp2 = repWet = 0.f; repGain = 1.f; repeat = 0;
		oc = 1.f; os = 0.f; detF = detS = 0.f; sinceHit = sinceStep = 1e9f; block = 0; cutLast = 0.f; first = true;
	}

	Outputs process(const PlayParams& v, const Inputs& in, const CvOffsets& cv = CvOffsets()) {
		Outputs o;
		sinceHit += 1.f; sinceStep += 1.f;
		bool hit = detect(in.kick);
		if (in.reset) pat.restart();
		bool start = clock.process(hit, in.clockConnected, in.clock, in.reset);
		o.kickHit = hit; o.stepStart = start;
		if (hit) { sinceHit = 0.f; rep.stop();
			// Le kick est detecte environ 1 ms apres l'horloge : la capture s'arrete quand meme a la
			// double croche suivante
			const bool onBeat = (clock.step() & 3) == 0 && clock.phase() < .5f;
			rep.kick(clock.length() * (onBeat ? 1.f - clock.phase() : 1.f));
			repeat = 0;
		}
		if (!start && pat.pending()) {
			if (pat.applyOrder(clock.step(), clock.step() >= 0 && sinceStep > 2.f * sr)) cur = pat.at(clock.step(), v);
			if (sinceStep > 2.f * sr) pat.applyRequests(clock.step(), v);      // horloge arretee
		}
		if (start) {
			sinceStep = 0.f;
			tuneCv = std::pow(2.f, clampf(cv.tuneOct, -4.f, 4.f));   // lu a chaque double croche
			cur = pat.step(clock.step(), v);
			int q = (int)(clock.step() & 3);
			if (q == 0) beat();
			else if (!hit && sinceHit < 1.5f * sr) { rep.start(); setRepeat(std::min(repeat + 1, 3)); }
		}
		if (block == 0) control(cv);
		if (++block >= BLOCK) block = 0;

		// --- Sources, ramenees au meme niveau
		float d;
		if (rep.process(in.kick, d) && rep.lastRms > 1e-3f) {
			kickRms += (rep.lastRms - kickRms) * (gotKick ? .3f : 1.f);
			gotKick = true;
		}
		// REPEATS : chaque repetition est plus faible et plus sombre que la precedente
		repLp1 += repA * (d - repLp1);
		repLp2 += repA * (repLp1 - repLp2);
		d = repGain * (d + (repLp2 - d) * repWet);
		float x = 0.f;
		bool needRev = gRev > 1e-4f;
		if (needRev) {
			revOn = true;
			float r = rev.process(in.kick);
			eRev += r * r;
			x += gRev * revGain * r;
		}
		else {
			// SOURCE quitte la reverbe : elle se vide, pour repartir propre la fois suivante
			if (revOn) { revOn = false; rev.clear(); revTail = (int)(.05f * sr); }
			if (revTail > 0) { revTail--; rev.process(0.f); }
		}
		x += gDel * DEL_NORM / kickRms * d;

		// Synthe : sinus par rotation, harmoniques 2 et 3 par identites
		w += (wTarget - w) * cGlide;
		float rc = 1.f - .5f * w * w, rs = w * (1.f - w * w * (1.f / 6.f));
		float nc = oc * rc - os * rs, ns = os * rc + oc * rs;
		float k = 1.5f - .5f * (nc * nc + ns * ns);
		oc = nc * k; os = ns * k;
		float t = std::min(1.f, clock.phase());
		bool running = clock.step() >= 0 && sinceHit < 1.5f * sr;     // plus de kick : le rumble se tait
		float e = running ? cur.vel * (1.f - .45f * t) : 0.f;
		synEnv += (e - synEnv) * cEnv;
		x += gSyn * SYN_NORM * synEnv * (os + harm * (.5f * os * oc + .12f * os * (3.f - 4.f * os * os)));

		// --- Drive asymetrique, puis filtre
		x = pre2.process(pre1.process(x));
		x = (softClip(gain * x + bias) - biasOut) * invGain;
		x = hp.process(lpB.process(lpA.process(dc.process(x))));
		ePost += x * x; nBeat++;
		// Son bien plus fort que le precedent (NEW, rappel) : on retient tout de suite
		float over = std::fabs(x) * post * (1.f / GUARD) - 1.f;
		if (over > 0.f) post -= post * cDuckDown * std::min(over, 1.f);

		// --- Groove, duck
		float gt = running && t < gate ? cur.g * cur.comp * cur.boost : 0.f;
		grv += (gt - grv) * cGroove;
		float u = clampf((sinceHit / sr - DUCK_HOLD) * invRel, 0.f, 1.f);      // = duckCurve()
		float dk = 1.f - duck * (1.f - u * u * (3.f - 2.f * u));
		duckG += (dk - duckG) * (dk < duckG ? cDuckDown : cDuckUp);
		o.duck = 1.f - duckG;
		// Corrections de niveau decidees d'un coup, au debut d'un temps : lissees, sinon un clic
		kickLevel += (kickRms - kickLevel) * cGroove;
		level += (post - level) * (post < level ? cDuckDown : cGroove);
		o.rumble = x * level * grv * duckG * (kickLevel * (1.f / KICK_REF));
		return o;
	}

	// Volume laisse au rumble, `t` secondes apres le kick
	static float duckCurve(float t, float amount, float release) {
		const float u = clampf((t - DUCK_HOLD) / release, 0.f, 1.f);
		return 1.f - amount * (1.f - u * u * (3.f - 2.f * u));
	}
	float sourceNow() const { return srcNow; }     // source entendue (potard, CV, derive, fill)

private:
	enum { BLOCK = 32 };
	static constexpr float KICK_REF = .42f;      // niveau efficace d'un kick a 0.9 crete sur une double croche
	static constexpr float DEL_NORM = .3f, SYN_NORM = .52f, REV_START = 3.f, SRC_RMS = .3f;
	static constexpr float POST_RMS = .22f;      // niveau vise avant groove
	static constexpr float GUARD = .75f;         // crete admise avant groove
	static constexpr float DUCK_HOLD = .045f;

	float coef(float tau) const { return 1.f - std::exp(-1.f / (tau * sr)); }

	bool detect(float x) {
		float a = std::fabs(x);
		detF += (a - detF) * (a > detF ? cDetFast : cDetSlow * .5f);
		bool hit = detF > .08f && detF > 1.6f * detS && sinceHit > .12f * sr;
		detS += (detF - detS) * cDetSlow;
		return hit;
	}

	void setRepeat(int n) {
		repeat = n;
		const float a = clampf(cur.s.repeats, 0.f, 1.f), k = a * (float)(n - 1);
		repGain = std::pow(.6f, k);
		repWet = n > 1 ? std::min(1.f, 4.f * a) : 0.f;
		repA = coef(1.f / (6.2831853f * 400.f * std::pow(2.f, -1.35f * k)));
	}

	// Une fois par temps, sous le kick : corrections de niveau
	void beat() {
		if (nBeat < (int)(.15f * sr)) return;
		if (gotKick || gSyn > 0.f) {
			float r = (float)std::sqrt(eRev / nBeat), p = (float)std::sqrt(ePost / nBeat);
			if (revOn && r > 1e-4f) revGain += (clampf(SRC_RMS / r, .75f, 12.f) - revGain) * .4f;
			if (p > 1e-3f) post += (clampf(POST_RMS / p, .25f, 4.f) - post) * .4f;
		}
		eRev = ePost = 0.0; nBeat = 0;
	}

	void control(const CvOffsets& cv) {
		Settings s = pat.heard(cur.fill, cur.u);
		s.source += cv.source;
		s.tune *= tuneCv;
		if (cv.cutoffOct != 0.f) s.cutoff = clampf(s.cutoff * std::pow(2.f, cv.cutoffOct), 80.f, 300.f);
		float c = first ? 1.f : cParam;
		auto go = [c](float& y, float x) { y += (x - y) * c; };
		float src = srcNow = clampf(s.source, 0.f, 2.f), f;
		int a = src >= 1.f ? 1 : 0;
		f = (src - (float)a) * 1.5707963f;
		float lo = std::cos(f), hi = f > 0.f ? std::sin(f) : 0.f;
		go(gRev, a == 0 ? lo : 0.f); go(gDel, a == 0 ? hi : lo); go(gSyn, a == 0 ? 0.f : hi);
		rev.set(clampf(s.decay, .1f, 6.f), clampf(s.size, 0.f, 1.f));
		go(drive, clampf(s.drive, 0.f, 1.f));
		go(harm, 1.f + 3.f * clampf(s.color, 0.f, 1.f));
		go(cut, clampf(s.cutoff, 60.f, 400.f));
		go(duck, clampf(s.duck, 0.f, 1.f));
		gate = s.gate >= .995f ? 2.f : s.gate;
		invRel = 1.f / clampf(s.release, .02f, .5f);
		gain = 1.f + 11.f * drive * drive; invGain = 1.f / std::sqrt(gain);
		bias = .3f * drive; biasOut = softClip(bias);
		if (std::fabs(cut - cutLast) > .05f) {
			cutLast = cut;
			lpA.set(sr, cut, .541f, false); lpB.set(sr, cut, 1.306f, false);
		}
		wTarget = 6.2831853f * clampf(s.tune, 20.f, 200.f) * std::pow(2.f, (float)cur.semi / 12.f) / sr;
		if (first) w = wTarget;
		first = false;
	}

	float sr = 48000.f;
	KickRepeat rep;
	Biquad pre1, pre2, dc, hp, lpA, lpB;
	float cGroove = 0.f, cDuckDown = 0.f, cDuckUp = 0.f, cEnv = 0.f, cGlide = 0.f, cParam = 0.f, cDetFast = 0.f, cDetSlow = 0.f;
	float gRev = 0.f, gDel = 1.f, gSyn = 0.f, drive = 0.f, harm = 2.f, cut = 130.f, cutLast = 0.f, duck = 1.f;
	float gate = 2.f, invRel = 10.f, gain = 1.f, invGain = 1.f, bias = 0.f, biasOut = 0.f;
	float kickRms = KICK_REF, kickLevel = KICK_REF, revGain = REV_START, post = 1.f, level = 1.f, grv = 0.f, duckG = 1.f, synEnv = 0.f, tuneCv = 1.f, srcNow = 1.f;
	float oc = 1.f, os = 0.f, w = 0.f, wTarget = 0.f, detF = 0.f, detS = 0.f, sinceHit = 1e9f, sinceStep = 1e9f;
	double eRev = 0.0, ePost = 0.0;
	float repGain = 1.f, repWet = 0.f, repA = 1.f, repLp1 = 0.f, repLp2 = 0.f;
	int nBeat = 0, block = 0, repeat = 0, revTail = 0;
	bool revOn = false, gotKick = false, first = true;
};

} // namespace rumble
