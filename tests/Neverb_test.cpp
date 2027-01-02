// Neverb - tests and listening renders.
//   g++ -std=c++11 -O2 -I src tests/Neverb_test.cpp -o neverb_test && ./neverb_test [group...]
//   groups: decay filter stereo density ring level screen freeze change robust ; cpu alone ; render <folder>
//   sound <folder> <name> <bass|chord|perc|drone> [lowCut= ... mix=] : one WAV (tools/Neverb/make_presets.py)
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include "NeverbView.hpp"
using namespace neverb;

static const int FS = 48000;
static const double PI_D = 3.14159265358979;
static int fails = 0, checks = 0;
static void check(bool ok, const std::string& what) {
	checks++;
	if (!ok) {
		fails++;
		printf("  FAIL %s\n", what.c_str());
	}
}
typedef std::vector<float> Buf;
static std::string num(double v) {
	char b[40];
	snprintf(b, sizeof b, "%.4g", v);
	return b;
}
static Params pure() { // tail only, no input filter
	Params p;
	p.lowCut = LOWCUT_MIN;
	p.highCut = HIGHCUT_MAX;
	p.preDelay = 0.f;
	p.late = p.mix = 1.f;
	return p;
}
static void impulse(const Params& p, int n, Buf& L, Buf& R, bool left = false) {
	Engine e;
	e.p = p;
	e.setSampleRate(FS);
	L.assign(n, 0.f);
	R.assign(n, 0.f);
	for (int i = 0; i < n; i++) {
		float x = i == 0 ? 1.f : 0.f;
		e.process(x, left ? 0.f : x, L[i], R[i]);
	}
}
static double energy(const Buf& b, int from, int to) {
	double s = 0;
	for (int i = from; i < to; i++)
		s += (double) b[i] * b[i];
	return s;
}
static double dB(double e) { return 10 * std::log10(e + 1e-30); }
// Decay time in a band around hz: slope of the backward integral between -5 and -35 dB
static double rt60(const Buf& b, float hz) {
	Buf y(b.size());
	Svf f[4];
	Svf::Coef a, c;
	a.set(hz * 0.8f, FS);
	c.set(hz * 1.25f, FS);
	for (size_t i = 0; i < b.size(); i++) {
		float lp, hp, x = b[i];
		for (int k = 0; k < 2; k++) {
			f[2 * k].tick(x, a, lp, hp);
			f[2 * k + 1].tick(hp, c, x, hp);
		}
		y[i] = x;
	}
	std::vector<double> s(b.size() + 1, 0.0);
	for (size_t i = b.size(); i-- > 0;)
		s[i] = s[i + 1] + (double) y[i] * y[i];
	size_t t5 = 0, t35 = 0;
	while (t5 < b.size() && s[t5] > s[0] * 0.31623) t5++;
	while (t35 < b.size() && s[t35] > s[0] * 3.1623e-4) t35++;
	return 2.0 * (double) (t35 - t5) / FS;
}

static void tDecay() {
	for (float size : {0.f, 0.5f, 1.f})
		for (float rt : {0.5f, 2.f, 8.f}) {
			Params p = pure();
			p.size = size;
			p.decay = rt;
			p.damp = 0.f;
			Buf L, R;
			impulse(p, (int) (rt * 1.6f * FS), L, R);
			double a = rt60(L, 1000), b = rt60(R, 1000);
			printf("  size %.1f decay %.1f: %.2f / %.2f s\n", size, rt, a, b);
			check(std::fabs(0.5 * (a + b) / rt - 1) < (rt < 1.f ? 0.15 : 0.1), "decay " + num(rt) + " size " + num(size) + " -> " + num(0.5 * (a + b)));
		}
	Buf L, R;
	double last = 1e9;
	for (float damp : {0.f, 0.5f, 1.f}) {
		Params p = pure();
		p.damp = damp;
		impulse(p, 4 * FS, L, R);
		double h = rt60(L, 8000), m = rt60(L, 800);
		printf("  damp %.1f: 800 Hz %.2f s, 8 kHz %.2f s\n", damp, m, h);
		check(h < last * 0.8, "DAMP shortens the highs");
		last = h;
	}
	for (float bass : {0.5f, 1.f, 2.f}) {
		Params p = pure();
		p.bass = bass;
		p.damp = 0.f;
		impulse(p, 7 * FS, L, R);
		double l = rt60(L, 80), m = rt60(L, 2000);
		printf("  bass %.1f: 80 Hz %.2f s, 2 kHz %.2f s\n", bass, l, m);
		check(std::fabs(l / (2 * bass) - 1) < 0.25, "BASS " + num(bass) + " -> " + num(l));
	}
}
static double sineLevel(Params p, double hz) { // held sine, wet level in dB, averaged over close frequencies
	double s = 0;
	for (int k = 0; k < 6; k++) {
		Engine e;
		e.p = p;
		e.setSampleRate(FS);
		for (int i = 0; i < 2 * FS; i++) {
			float x = (float) std::sin(2 * PI_D * hz * (1 + 0.013 * k) * i / FS), l, r;
			e.process(x, x, l, r);
			if (i >= FS) s += l * l + r * r;
		}
	}
	return dB(s / (12 * FS));
}
static void tFilter() {
	Params p = pure();
	p.damp = 0.f;
	p.decay = 1.f;
	Params q = p;
	q.lowCut = 1000.f;
	double a = sineLevel(q, 125) - sineLevel(p, 125), b = sineLevel(q, 5000) - sineLevel(p, 5000);
	printf("  LOW CUT 1 kHz: 125 Hz %.1f dB, 5 kHz %.1f dB\n", a, b);
	check(a < -30 && std::fabs(b) < 1, "LOW CUT");
	q = p;
	q.highCut = 1000.f;
	a = sineLevel(q, 8000) - sineLevel(p, 8000), b = sineLevel(q, 200) - sineLevel(p, 200);
	printf("  HIGH CUT 1 kHz: 8 kHz %.1f dB, 200 Hz %.1f dB\n", a, b);
	check(a < -30 && std::fabs(b) < 1, "HIGH CUT");
	Engine e;
	e.p.mix = 0.f;
	e.p.lowCut = 2000.f;
	e.p.highCut = 300.f;
	e.setSampleRate(FS);
	float worst = 0;
	for (int i = 0; i < FS; i++) {
		float x = (float) std::sin(i * 0.01), l, r;
		e.process(x, -x, l, r);
		worst = std::max(worst, std::max(std::fabs(l - x), std::fabs(r + x)));
	}
	check(worst < 1e-6f, "dry sound untouched by the filters");
}
static void tStereo() {
	for (float size : {0.f, 0.5f, 1.f}) {
		Params p = pure();
		p.size = size;
		Buf L, R;
		impulse(p, 2 * FS, L, R);
		double l = energy(L, 0, 2 * FS), r = energy(R, 0, 2 * FS), x = 0;
		for (int i = 0; i < 2 * FS; i++) x += (double) L[i] * R[i];
		printf("  size %.1f: L - R %.2f dB, correlation %.2f\n", size, dB(l) - dB(r), x / std::sqrt(l * r));
		check(std::fabs(dB(l) - dB(r)) < 1.5, "balance");
		check(std::fabs(x / std::sqrt(l * r)) < 0.3, "L and R decorrelated");
		impulse(p, 2 * FS, L, R, true);
		printf("           input on the left only: L - R %.2f dB\n", dB(energy(L, 0, 2 * FS)) - dB(energy(R, 0, 2 * FS)));
	}
	Params p = pure();
	p.width = 0.f;
	p.late = 0.5f;
	Buf L, R;
	impulse(p, FS, L, R);
	float d = 0;
	for (int i = 0; i < FS; i++) d = std::max(d, std::fabs(L[i] - R[i]));
	check(d < 1e-6f, "WIDTH 0 = mono");
	p = pure();
	p.late = 0.5f;
	p.preDelay = 0.1f;
	impulse(p, FS, L, R);
	int first = 0;
	while (first < FS && std::fabs(L[first]) < 1e-4f) first++;
	printf("  pre-delay 100 ms: first sound at %.1f ms\n", first * 1000.0 / FS);
	check(first >= FS / 10 && first < FS / 10 + FS / 50, "PRE-DELAY");
}
// Normalized echo density (share of samples above one standard deviation, 1 = Gaussian noise)
static double density(const Buf& b, int at) {
	int n = FS / 50, c = 0;
	double s = std::sqrt(energy(b, at, at + n) / n);
	for (int i = at; i < at + n; i++) c += std::fabs(b[i]) > s;
	return (double) c / n / 0.3173;
}
static void tDensity() {
	for (float size : {0.f, 0.5f, 1.f}) {
		Params p = pure();
		p.size = size;
		p.damp = 0.f;
		Buf L, R;
		impulse(p, FS, L, R);
		printf("  size %.1f: density", size);
		for (int ms : {30, 60, 100, 200, 400}) printf("  %d ms %.2f", ms, density(L, ms * FS / 1000));
		printf("\n");
		check(density(L, 2 * FS / 5) > 0.8, "dense tail at size " + num(size));
	}
}
// Metallic ringing: late in the tail, a few resonances stand out. Mean of P^2 / mean(P)^2 over
// narrow bands: 2 for noise, 5 to 13 for the first prototype, heard as metallic
static void tRing() {
	struct { const char* n; float size, rt, diff; } t[] = {{"room", 0.1f, 0.5f, 0.8f}, {"chamber", 0.4f, 1.6f, 0.85f}, {"plate", 0.35f, 2.2f, 1.f}, {"hall", 0.65f, 3.f, 0.75f}};
	for (auto& c : t) {
		Params p = pure();
		p.size = c.size;
		p.decay = c.rt;
		p.diffusion = c.diff;
		const int n = 16384, at = (int) (0.6f * c.rt * FS);
		Buf L, R;
		impulse(p, at + n, L, R);
		double sum = 0;
		int bands = 0;
		for (double f0 = 200; f0 < 3000; f0 *= 1.5, bands++) {
			double m = 0, q = 0;
			const int N = 48; // neighbouring bins
			for (int k = 0; k < N; k++) {
				double w = 2 * PI_D * ((int) (f0 * n / FS) + k) / n, c2 = 2 * cos(w), y1 = 0, y2 = 0;
				for (int i = 0; i < n; i++) {
					double y = L[at + i] * (0.5 - 0.5 * cos(2 * PI_D * i / n)) + c2 * y1 - y2;
					y2 = y1;
					y1 = y;
				}
				double P = y1 * y1 + y2 * y2 - c2 * y1 * y2;
				m += P / N;
				q += P * P / N;
			}
			sum += q / m / m;
		}
		printf("  %-8s %.2f (noise = 2)\n", c.n, sum / bands);
		check(sum / bands < 3.2, std::string("metallic tail: ") + c.n);
	}
}
static uint32_t seed = 1;
static float rnd() {
	seed = seed * 1664525u + 1013904223u;
	return (float) (int32_t) seed / 2147483648.f;
}
static void tLevel() {
	for (float size : {0.f, 1.f})
		for (float rt : {0.2f, 2.f, 20.f}) {
			Engine e;
			e.p.mix = 1.f;
			e.p.late = 1.f;
			e.p.size = size;
			e.p.decay = rt;
			e.setSampleRate(FS);
			double s = 0, x2 = 0;
			for (int i = 0; i < 24 * FS; i++) {
				float x = 0.5f * rnd(), l, r;
				e.process(x, x, l, r);
				if (i >= 20 * FS) { s += 0.5 * (l * l + r * r); x2 += x * x; }
			}
			printf("  size %.0f decay %4.1f s: held noise %+.1f dB\n", size, rt, dB(s / x2));
			check(dB(s / x2) < 8 && dB(s / x2) > -16, "level size " + num(size) + " decay " + num(rt));
		}
}
static void tFreeze() {
	Engine e;
	e.p = pure();
	e.p.mod = 1.f;
	e.setSampleRate(FS);
	double ref = 0, end = 0;
	float worst = 0, l, r;
	for (int i = 0; i < 64 * FS; i++) {
		if (i == FS) e.p.freeze = true;
		if (i == 30 * FS) { e.p.size = 1.f; e.p.diffusion = 0.f; e.p.decay = 0.2f; } // held
		float x = i < FS || i > 40 * FS ? 0.3f * rnd() : 0.f;
		e.process(x, x, l, r);
		if (i >= 6 * FS && i < 10 * FS) ref += l * l + r * r;
		if (i >= 60 * FS) end += l * l + r * r;
		worst = std::max(worst, std::fabs(l));
	}
	printf("  from 8 s to 62 s, frozen: %+.2f dB, peak %.1f V\n", dB(end) - dB(ref), worst * 5);
	check(std::fabs(dB(end) - dB(ref)) < 0.05, "FREEZE holds");
	e.p.freeze = false;
	for (int i = 0; i < 3 * FS; i++) e.process(0, 0, l, r);
	check(std::fabs(l) < 1e-4f, "the tail dies after FREEZE");
}
static void tChange() { // second difference of a 200 Hz sine: a click stands out
	struct { const char* n; std::function<void(Params&, bool)> f; } t[] = {
	    {"size", [](Params& p, bool b) { p.size = b ? 1.f : 0.f; }},
	    {"decay", [](Params& p, bool b) { p.decay = b ? 20.f : 0.2f; }},
	    {"pre-delay", [](Params& p, bool b) { p.preDelay = b ? 0.5f : 0.f; }},
	    {"diffusion", [](Params& p, bool b) { p.diffusion = b ? 1.f : 0.f; }},
	    {"damp bass mod", [](Params& p, bool b) { p.damp = p.mod = b; p.bass = b ? 2.f : 0.5f; }},
	    {"late width mix", [](Params& p, bool b) { p.late = p.mix = b; p.width = b ? 2.f : 0.f; }},
	    {"freeze", [](Params& p, bool b) { p.freeze = b; }}};
	for (auto& c : t) {
		Engine e;
		e.p.mix = 1.f;
		c.f(e.p, false);
		e.setSampleRate(FS);
		float a = 0, b = 0, worst = 0, pk = 0;
		for (int i = 0; i < 6 * FS; i++) {
			if (i >= 2 * FS && i % (FS / 2) == 0) c.f(e.p, (i / (FS / 2)) & 1);
			float x = (float) std::sin(2 * PI_D * 200 * i / FS), l, r;
			e.process(x, x, l, r);
			if (i >= 2 * FS) { worst = std::max(worst, std::fabs(l - 2 * b + a)); pk = std::max(pk, std::fabs(l)); }
			a = b;
			b = l;
		}
		printf("  %-16s curvature %.5f, peak %.2f\n", c.n, worst, pk);
		check(worst < 0.006f * std::max(1.f, pk), std::string("click: ") + c.n);
	}
}
static void tRobust() {
	for (int sr : {44100, 48000, 96000}) {
		Engine e;
		e.setSampleRate((float) sr);
		float pk = 0;
		bool ok = true;
		for (int i = 0; i < 60 * sr; i++) {
			if (i % (sr / 7) == 0) {
				float v[12];
				for (float& q : v) q = clampf(0.5f + 0.8f * rnd(), 0.f, 1.f);
				Params& p = e.p;
				p.lowCut = 20 * std::pow(100.f, v[0]);
				p.highCut = 300 * std::pow(60.f, v[1]);
				p.preDelay = 0.5f * v[2];
				p.size = v[3];
				p.decay = 0.2f * std::pow(100.f, v[4]);
				p.diffusion = v[5];
				p.damp = v[6];
				p.bass = 0.5f + 1.5f * v[7];
				p.mod = v[8];
				p.late = v[9];
				p.width = 2 * v[10];
				p.mix = v[11];
				p.freeze = rnd() > 0.7f;
			}
			float l, r, x = 2.f * rnd();
			e.process(x, -x, l, r);
			ok = ok && std::isfinite(l) && std::isfinite(r);
			pk = std::max(pk, std::max(std::fabs(l), std::fabs(r)));
		}
		printf("  %d Hz, 10 V noise, random settings: peak %.0f V\n", sr, pk * 5);
		check(ok && pk < 12, // 60 V: 10 V out of phase, WIDTH 200 %, long decays
		       "bounded");
	}
}
static void tCpu() {
	Engine e;
	e.setSampleRate(FS);
	std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now();
	float s = 0;
	for (int i = 0; i < 60 * FS; i++) {
		float l, r;
		e.process((float) (i & 255) / 256.f, 0.f, l, r);
		s += l;
	}
	double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
	printf("  %.2f %% of one PC core (%g)\n", dt / 60 * 100, s * 0);
}

// ------------------------------------------------------------------ renders
static float noise() {
	static uint32_t s = 12345;
	s = s * 1664525u + 1013904223u;
	return (float) (int32_t) s / 2147483648.f;
}
static const int STEP = FS / 8; // sixteenth note at 120 BPM
enum { BASSLINE, CHORD, PERC, DRONE };
struct Source {
	int kind;
	Svf f;
	double ph[6];
	explicit Source(int k) : kind(k) { memset(ph, 0, sizeof ph); }
	float saw(int i, double hz) {
		ph[i] += hz / FS;
		ph[i] -= floor(ph[i]);
		double t = ph[i], d = hz / FS, y = 2 * t - 1;
		if (t < d) { t /= d; y -= t + t - t * t - 1; }
		else if (t > 1 - d) { t = (t - 1) / d; y -= t * t + t + t + 1; }
		return (float) y;
	}
	float next(int n) {
		int st = n / STEP, k = st % 16;
		float t = (float) (n % STEP) / FS, lp, hp;
		Svf::Coef c;
		if (kind == BASSLINE) {
			static const int note[16] = {33, -1, -1, 33, -1, -1, 45, -1, 33, -1, 36, -1, -1, 40, -1, -1};
			if (note[k] < 0) return 0.f;
			c.set(150.f + 2200.f * std::exp(-t * 30.f), FS);
			f.tick(saw(0, 440 * pow(2, (note[k] - 69) / 12.0)), c, lp, hp);
			return lp * std::min(1.f, t * 500.f) * std::min(1.f, std::max(0.f, (0.11f - t) * 100.f));
		}
		if (kind == CHORD) {
			static const int hit[16] = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
			static const int ch[2][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}};
			if (!hit[k]) return 0.f;
			float x = 0;
			for (int i = 0; i < 4; i++)
				x += 0.3f * saw(i, 440 * pow(2, (ch[st / 32 % 2][i] - 69) / 12.0));
			c.set(500.f + 3000.f * std::exp(-t * 25.f), FS);
			f.tick(x, c, lp, hp);
			return lp * std::min(1.f, t * 500.f) * std::exp(-t * 18.f) * std::min(1.f, std::max(0.f, (0.124f - t) * 200.f));
		}
		if (kind == DRONE) {
			static const double dn[4] = {110, 164.8, 220.6, 277.9};
			float x = 0, s = (float) n / FS;
			for (int i = 0; i < 4; i++)
				x += 0.16f * saw(i, dn[i]);
			c.set(700.f + 400.f * std::sin(0.8f * s), FS);
			f.tick(x, c, lp, hp);
			return lp * std::min(1.f, s);
		}
		static const int drum[16] = {1, 0, 0, 2, 0, 0, 3, 0, 0, 0, 2, 0, 1, 0, 0, 3};
		float e = std::min(1.f, t * 2000.f) * std::min(1.f, std::max(0.f, (0.124f - t) * 200.f));
		if (drum[k] == 1) return 0.8f * e * std::exp(-t * 60.f) * (float) (sin(2 * PI_D * 1700 * t) + 0.4 * sin(2 * PI_D * 640 * t));
		if (drum[k] == 2) return 0.8f * e * std::exp(-t * 25.f) * (float) sin(2 * PI_D * (330 * t + 2.0 * (1 - exp(-t * 60))));
		if (drum[k] == 3) {
			c.set(6000, FS);
			f.tick(noise(), c, lp, hp);
			return 0.4f * e * std::exp(-t * 50.f) * hp;
		}
		return 0.f;
	}
};
static void put(FILE* f, uint32_t v, int n) {
	for (int i = 0; i < n; i++)
		fputc((v >> (8 * i)) & 255, f);
}
typedef std::function<void(Params&, float)> Auto; // settings against the time in bars
static void render(const std::string& dir, const char* name, int kind, int bars, int play, Params p, Auto a = Auto()) {
	Engine e;
	if (a) a(p, 0.f);
	e.p = p;
	e.setSampleRate(FS);
	Source src(kind);
	int n = bars * 16 * STEP;
	FILE* f = fopen((dir + "/" + name + ".wav").c_str(), "wb");
	if (!f) { printf("cannot write %s\n", name); fails++; return; }
	fwrite("RIFF", 1, 4, f); put(f, 36 + n * 4, 4); fwrite("WAVEfmt ", 1, 8, f);
	put(f, 16, 4); put(f, 1, 2); put(f, 2, 2); put(f, FS, 4); put(f, FS * 4, 4); put(f, 4, 2); put(f, 16, 2);
	fwrite("data", 1, 4, f); put(f, n * 4, 4);
	float pk = 0;
	for (int i = 0; i < n; i++) {
		if (a && i % 64 == 0) a(e.p, (float) i / (16 * STEP));
		// The held drone stops in 20 ms: cut dead, the source itself would click
		float x = i < play * 16 * STEP ? src.next(i) : 0.f, l, r;
		if (kind == DRONE)
			x *= clampf((float) (play * 16 * STEP - i) / (0.02f * FS), 0.f, 1.f);
		e.process(x, x, l, r);
		pk = std::max(pk, std::max(std::fabs(l), std::fabs(r)));
		float v[2] = {l, r};
		for (int c = 0; c < 2; c++)
			put(f, (uint16_t) (int16_t) (32000 * std::min(1.f, std::max(-1.f, v[c] * 0.4f))), 2);
	}
	fclose(f);
	printf("  %-34s %4.1f s  peak %.1f V%s\n", name, (float) n / FS, pk * 5, pk > 2.5f ? "  CLIPPED" : "");
}
static void renders(const std::string& d) {
	struct Scene { const char* n; float lc, hc, pre, size, rt, diff, damp, bass, mod, late; };
	static const Scene sc[8] = {
	    {"SmallRoom", 150, 12000, 0.002f, 0.10f, 0.5f, 0.80f, 0.35f, 0.9f, 0.10f, 0.45f},
	    {"DrumRoom", 200, 14000, 0.005f, 0.25f, 0.9f, 0.90f, 0.30f, 0.7f, 0.10f, 0.50f},
	    {"Chamber", 120, 10000, 0.012f, 0.40f, 1.6f, 0.85f, 0.45f, 1.0f, 0.20f, 0.65f},
	    {"Plate", 180, 18000, 0.f, 0.35f, 2.2f, 1.00f, 0.15f, 0.8f, 0.25f, 0.95f},
	    {"Hall", 90, 11000, 0.025f, 0.65f, 3.0f, 0.75f, 0.45f, 1.1f, 0.30f, 0.75f},
	    {"Cathedral", 80, 9000, 0.045f, 1.00f, 7.0f, 0.75f, 0.50f, 1.2f, 0.35f, 0.85f},
	    {"DarkDrone", 40, 3000, 0.030f, 0.90f, 14.f, 0.90f, 0.70f, 1.3f, 0.55f, 1.00f},
	    {"Air", 2000, 18000, 0.020f, 0.70f, 4.0f, 0.90f, 0.10f, 0.5f, 0.50f, 0.90f}};
	Params s[8];
	for (int i = 0; i < 8; i++) {
		const Scene& k = sc[i];
		Params& p = s[i];
		p.lowCut = k.lc; p.highCut = k.hc; p.preDelay = k.pre; p.size = k.size; p.decay = k.rt; p.diffusion = k.diff;
		p.damp = k.damp; p.bass = k.bass; p.mod = k.mod; p.late = k.late; p.mix = 0.4f;
		render(d, ("0" + std::to_string(i + 1) + "_percus_" + k.n).c_str(), PERC, k.rt > 5 ? 6 : 4, 2, p);
	}
	render(d, "09_accords_Chamber", CHORD, 5, 4, s[2]);
	render(d, "10_accords_Hall", CHORD, 6, 4, s[4]);
	render(d, "11_accords_Cathedral", CHORD, 8, 4, s[5]);
	render(d, "12_basse_Plate", BASSLINE, 5, 4, s[3]);
	render(d, "13_basse_Hall_lowcut_20_puis_600", BASSLINE, 9, 8, s[4], [](Params& p, float t) { p.lowCut = t < 4 ? 20.f : 600.f; });
	Params q = s[6];
	q.mix = 0.6f;
	render(d, "14_drone_DarkDrone", DRONE, 16, 8, q);
	render(d, "15_drone_Cathedral", DRONE, 12, 8, s[5]);
	q = s[4];
	q.mix = 1.f;
	render(d, "16_accords_size_0_a_100_reverbe_seule", CHORD, 9, 8, q, [](Params& p, float t) { p.size = clampf(t / 8, 0, 1); });
	render(d, "17_accords_mod_0-50-100", CHORD, 13, 12, q, [](Params& p, float t) { p.decay = 5; p.mod = t < 4 ? 0.f : t < 8 ? 0.5f : 1.f; });
	render(d, "18_percus_diffusion_0-50-100", PERC, 7, 6, q, [](Params& p, float t) { p.diffusion = t < 2 ? 0.f : t < 4 ? 0.5f : 1.f; });
	q = s[4];
	q.mix = 0.5f;
	render(d, "19_accords_freeze_mesures_3_a_8", CHORD, 10, 5, q, [](Params& p, float t) { p.freeze = t >= 2.3f && t < 8; });
	std::vector<Params> all(s, s + 8);
	render(d, "20_accords_8_scenes_une_par_mesure", CHORD, 10, 8, s[0], [all](Params& p, float t) { p = all[std::min(7, (int) t)]; });
}

// The tail drawn against the tail measured, on the eight scenes; divisions of PRE-DELAY
static void tScreen() {
	for (int s = 0; s < 8; s++) {
		auto k = [s](int i) { return factoryScene(s, i); };
		Params p = pure();
		p.size = k(SIZE);
		p.decay = expOf(k(DECAY), DECAY_MIN, DECAY_RATIO);
		p.damp = k(DAMP);
		p.bass = expOf(k(BASS), 0.5f, 4.f);
		p.diffusion = k(DIFFUSION);
		p.mod = k(MOD);
		TailMap m;
		m.compute(p);
		Buf L, R;
		impulse(p, (int) (p.decay * 2.2f * FS), L, R);
		printf("  %-10s window %4.1f s, drawn / heard:", sceneName(s), m.window);
		for (int i : {2, 7, 11, 13}) {
			const double heard = 0.5 * (rt60(L, TailMap::hz(i)) + rt60(R, TailMap::hz(i))), drawn = 60.0 / m.rate[i];
			printf("  %.0f Hz %.2f / %.2f", TailMap::hz(i), drawn, heard);
			// The measuring band also lets some of the next lower one through
			const double below = 60.0 / m.rate[i - 1];
			check(heard > 0.9 * std::min(drawn, below) && heard < 1.1 * std::max(drawn, below), std::string(sceneName(s)) + ": band " + num(TailMap::hz(i)) + " Hz");
		}
		printf("\n");
		check(m.level(7, m.start, 0.f) > 0.9f && m.level(7, 1000.f, 0.f) == 0.f && m.level(7, 1000.f, 1.f) > 0.9f, "level of a band");
	}
	// Input filters: level drawn against the gain of the engine
	Params p = pure();
	p.lowCut = 400.f;
	p.highCut = 3000.f;
	TailMap m;
	m.compute(p);
	for (int i : {3, 6, 13}) {
		Svf lo, hi;
		Svf::Coef a, b;
		a.set(p.lowCut, FS);
		b.set(p.highCut, FS);
		double e = 0;
		for (int n = 0; n < FS; n++) {
			float lp, hp, y, x;
			lo.tick((float) std::sin(2 * PI_D * TailMap::hz(i) * n / FS), a, lp, hp);
			hi.tick(hp, b, y, x);
			e += n > FS / 2 ? y * y : 0;
		}
		const double g = dB(e / (FS / 4));
		printf("  input filter %.0f Hz: drawn %.1f dB, heard %.1f dB\n", TailMap::hz(i), m.in[i], g);
		check(std::fabs(g - m.in[i]) < 1.5, "input filter drawn");
	}
	for (float bpm : {40.f, 60.f, 120.f, 174.f, 300.f})
		for (int i = 0; i < NUM_PRE; i++) {
			const float t = preDivSeconds(i, bpm);
			check(t >= 0.f && t <= PREDELAY_MAX && preIndex(i / (NUM_PRE - 1.f)) == i, "division " + std::string(preName(i)));
		}
	check(std::fabs(preDivSeconds(5, 120.f) - 0.125f) < 1e-6f && std::fabs(preDivSeconds(8, 40.f) - 0.375f) < 1e-6f, "divisions in rhythm");
	check(std::fabs(preSeconds(preKnob(0.015f)) - 0.015f) < 1e-5f, "PRE-DELAY law");
}

static int sound(int c, char** v) {
	const std::string k = v[4];
	Params p;
	p.mix = 0.4f;
	struct { const char* n; float* x; } f[] = {{"lowCut", &p.lowCut}, {"highCut", &p.highCut}, {"preDelay", &p.preDelay}, {"size", &p.size},
	    {"decay", &p.decay}, {"diffusion", &p.diffusion}, {"damp", &p.damp}, {"bass", &p.bass}, {"mod", &p.mod}, {"late", &p.late},
	    {"width", &p.width}, {"mix", &p.mix}};
	for (int i = 5; i < c; i++)
		for (auto& e : f) {
			const size_t n = strlen(e.n);
			if (!strncmp(v[i], e.n, n) && v[i][n] == '=')
				*e.x = (float) atof(v[i] + n + 1);
		}
	const int kind = k == "bass" ? BASSLINE : k == "chord" ? CHORD : k == "drone" ? DRONE : PERC;
	const int play = kind == PERC ? 2 : 4;
	render(v[2], v[3], kind, play + 1 + (int) (p.decay / 2), play, p);
	return fails != 0;
}

int main(int c, char** v) {
	if (c > 4 && !strcmp(v[1], "sound"))
		return sound(c, v);
	if (c > 2 && !strcmp(v[1], "render")) {
		renders(v[2]);
		return fails != 0;
	}
	struct { const char* n; void (*f)(); } g[] = {{"decay", tDecay}, {"filter", tFilter}, {"stereo", tStereo}, {"density", tDensity}, {"ring", tRing},
	                                              {"level", tLevel}, {"screen", tScreen}, {"freeze", tFreeze}, {"change", tChange}, {"robust", tRobust}, {"cpu", tCpu}};
	for (auto& t : g) {
		bool run = c < 2 && strcmp(t.n, "cpu");
		for (int i = 1; i < c; i++)
			run = run || !strcmp(v[i], t.n);
		if (run) {
			printf("[%s]\n", t.n);
			t.f();
		}
	}
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
