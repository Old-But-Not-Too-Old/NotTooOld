// Twin Echo - tests and listening renders.
//   g++ -std=c++11 -O2 -I src tests/TwinEcho_test.cpp -o twinecho_test && ./twinecho_test [group...]
//   sound <folder> <name> <bass|chord|perc> [tl= tr= heads=12 cross= ... mix=]: one WAV, seconds and real units
//   groups: time cross clean loop stereo change clock screen flutter ; cpu alone ; render <folder>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <functional>
#include <string>
#include "TwinEchoDsp.hpp"
using namespace twinecho;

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
static Params pure() { // transparent loop, wet only
	Params p;
	p.drive = p.flutter = 0.f;
	p.lowCut = LOWCUT_MIN;
	p.highCut = HIGHCUT_MAX;
	p.mix = 1.f;
	return p;
}
static void impulse(const Params& p, int n, Buf& L, Buf& R, bool stereo = false) {
	Engine e;
	e.p = p;
	e.setSampleRate(FS);
	L.assign(n, 0.f);
	R.assign(n, 0.f);
	for (int i = 0; i < n; i++) {
		float x = i == 0 ? 1.f : 0.f;
		e.process(x, stereo ? 0.f : x, L[i], R[i]);
	}
}
// Echo positions: local maxima above thr (output latency of 1 sample removed)
static std::vector<int> peaks(const Buf& b, float thr) {
	std::vector<int> r;
	for (int i = 1; i + 1 < (int) b.size(); i++)
		if (std::fabs(b[i]) > thr && std::fabs(b[i]) >= std::fabs(b[i - 1]) && std::fabs(b[i]) > std::fabs(b[i + 1]))
			r.push_back(i - 1);
	return r;
}
static int samples(float s) { return (int) std::floor(s * FS + 0.5f); }

static void tTime() {
	Buf L, R;
	for (int d = 0; d < NUM_DIVS; d++)
		for (int r = 0; r < NUM_RATIOS; r++) {
			Params p = pure();
			p.timeL = divSeconds(d, 120.f);
			p.timeR = fitTime(p.timeL * ratioValue(r));
			p.feedback = 0.f;
			impulse(p, samples(std::max(p.timeL, p.timeR)) + 100, L, R);
			std::vector<int> a = peaks(L, 0.3f), b = peaks(R, 0.3f);
			check(a.size() == 1 && a[0] == samples(p.timeL), std::string("time L ") + divName(d));
			check(b.size() == 1 && b[0] == samples(p.timeR), std::string("time R ") + divName(d) + " " + ratioName(r));
		}
	for (int m = 1; m < 8; m++) {
		Params p = pure();
		p.timeL = p.timeR = 0.1f;
		p.feedback = 0.f;
		std::vector<int> want;
		for (int h = 0; h < 3; h++) {
			p.head[h] = (m >> h) & 1;
			if (p.head[h])
				want.push_back(4800 * (h + 1));
		}
		impulse(p, 16000, L, R);
		check(peaks(L, 0.2f) == want, "heads " + num(m));
	}
	check(divSeconds(13, 30.f) == 4.f && divSeconds(13, 20.f) == 3.f, "halved when too long");
}
static void tCross() {
	Buf L, R;
	for (int st = 0; st < 2; st++) {
		Params p = pure();
		p.timeL = 0.1f;
		p.timeR = st ? 0.075f : 0.1f;
		p.cross = 1.f;
		p.feedback = 0.8f;
		impulse(p, 48000, L, R);
		int a = samples(p.timeL), c = samples(p.timeL + p.timeR);
		for (int k = 0; k < 4; k++) {
			float l1 = std::fabs(L[a + k * c + 1]), r1 = std::fabs(R[a + k * c + 1]);
			float l2 = std::fabs(L[(k + 1) * c + 1]), r2 = std::fabs(R[(k + 1) * c + 1]);
			check(l1 > 0.1f && r1 < 0.01f * l1, "ping left " + num(k));
			check(r2 > 0.1f && l2 < 0.01f * r2, "pong right " + num(k));
		}
	}
}
static double magAt(const Buf& b, int from, int n, double hz) {
	double re = 0, im = 0;
	for (int i = 0; i < n; i++) {
		double a = 2 * PI_D * hz * i / FS;
		re += b[from + i] * cos(a);
		im -= b[from + i] * sin(a);
	}
	return std::sqrt(re * re + im * im);
}
static void tClean() { // ping-pong: the 8th echo is still a copy of the first
	Params p = pure();
	p.timeL = p.timeR = 60.f / 127.f / 2.f; // not a whole number of samples
	p.cross = 1.f;
	p.feedback = 0.9f;
	Buf L, R;
	impulse(p, 3 * FS, L, R);
	int t = samples(p.timeL);
	double f[6] = {100, 300, 1000, 4000, 10000, 15000};
	for (int i = 0; i < 6; i++) {
		double a = magAt(L, t - 8, 4000, f[i]), b = magAt(R, 8 * t - 8, 4000, f[i]);
		double dB = 20 * log10(b / a / pow(0.9, 7));
		printf("  clean ping-pong, echo 8 / echo 1 at %5.0f Hz: %+.3f dB\n", f[i], dB);
		check(std::fabs(dB) < 0.3, "clean copy at " + num(f[i]));
	}
	// Linear at full nominal level: 5 V sine, one repeat, residue
	Engine e;
	e.p = p;
	e.p.cross = 0.f;
	e.p.feedback = 0.f;
	e.setSampleRate(FS);
	double err = 0, sig = 0;
	for (int i = 0; i < FS; i++) {
		float l, r, x = (float) sin(2 * PI_D * 1000 * i / FS);
		e.process(x, x, l, r);
		if (i > FS / 2) {
			double a = 2 * PI_D * 1000 * (i - t - 1) / FS;
			err = std::max(err, std::fabs(l - sin(a)));
			sig = std::max(sig, (double) std::fabs(l));
		}
	}
	printf("  5 V sine, one clean echo: level %.4f, error %.4f\n", sig, err);
	check(err < 0.04, "clean echo of a sine");
}
static void tLoop() {
	// Bounded and without DC at 110 %, 60 s
	for (int v = 0; v < 3; v++) {
		Engine e;
		e.p.feedback = 1.1f;
		e.p.mix = 1.f;
		e.p.drive = v * 0.5f;
		e.p.cross = v * 0.5f;
		e.p.head[2] = v == 2;
		e.p.timeL = 0.11f;
		e.p.timeR = 0.083f;
		e.setSampleRate(FS);
		float pk = 0;
		double dc = 0;
		bool nan = false;
		for (int i = 0; i < 60 * FS; i++) {
			float l, r, x = i < FS ? 2.f * (float) sin(i * 0.03) : 0.f;
			e.process(x, x, l, r);
			if (!(l == l) || !(r == r))
				nan = true;
			if (i > 30 * FS) {
				pk = std::max(pk, std::max(std::fabs(l), std::fabs(r)));
				dc += l;
			}
		}
		dc /= 30.0 * FS;
		printf("  110 %%, drive %.1f: peak after 30 s %.2f V, DC %.4f V\n", v * 0.5, pk * 5, dc * 5);
		check(!nan && pk < 4.f && pk > 0.05f && std::fabs(dc) < 0.02, "bounded loop");
	}
	// Threshold: decays at 97 %, for every head set and drive
	for (int m = 1; m < 8; m++)
		for (int d = 0; d < 3; d++) {
			Engine e;
			e.p = pure();
			for (int h = 0; h < 3; h++)
				e.p.head[h] = (m >> h) & 1;
			e.p.drive = d * 0.5f;
			e.p.feedback = 0.97f;
			e.p.timeL = e.p.timeR = 0.02f;
			e.setSampleRate(FS);
			double a = 0, b = 0;
			for (int i = 0; i < 8 * FS; i++) {
				float l, r, x = i < 4800 ? 0.1f * (float) sin(i * 0.05) : 0.f;
				e.process(x, x, l, r);
				if (i > FS / 4 && i < FS / 2)
					a += l * l;
				if (i >= 7 * FS + FS * 3 / 4)
					b += l * l;
			}
			check(b < a * 0.01, "decays at 97 %, heads " + num(m) + " drive " + num(d * 0.5));
		}
	// Level of the first echo against DRIVE (3.5 V sine)
	for (int d = 0; d <= 4; d++) {
		Engine e;
		e.p = pure();
		e.p.drive = d * 0.25f;
		e.p.feedback = 0.f;
		e.setSampleRate(FS);
		double s = 0;
		for (int i = 0; i < FS; i++) {
			float l, r, x = 0.7f * (float) sin(2 * PI_D * 220 * i / FS);
			e.process(x, x, l, r);
			if (i >= FS / 2)
				s += l * l;
		}
		double dB = 10 * log10(s / (FS / 2) / (0.49 / 2));
		printf("  drive %3d %%: echo level %+.2f dB\n", d * 25, dB);
		check(std::fabs(dB) < 0.5, "drive level");
	}
}
static void tStereo() {
	Engine a, b, c, d;
	Engine* es[4] = {&a, &b, &c, &d};
	for (int i = 0; i < 4; i++) {
		es[i]->p.mix = 1.f;
		es[i]->p.timeR = 0.25f;
	}
	a.p.width = 0.f;
	c.p.width = 2.f;
	d.p.offset = 0.02f;
	for (int i = 0; i < 4; i++)
		es[i]->setSampleRate(FS);
	Buf bl, br, dl, dr;
	float mono = 0, mid = 0;
	for (int i = 0; i < 2 * FS; i++) {
		float x = (float) sin(i * 0.02) * (i % 12000 < 3000), y = (float) sin(i * 0.031) * (i % 9000 < 2000);
		float l, r, l1, r1, l2, r2, l3, r3;
		a.process(x, y, l, r);
		b.process(x, y, l1, r1);
		c.process(x, y, l2, r2);
		d.process(x, y, l3, r3);
		mono = std::max(mono, std::fabs(l - r));
		mid = std::max(mid, std::fabs((l1 + r1) - (l2 + r2)));
		bl.push_back(l1);
		br.push_back(r1);
		dl.push_back(l3);
		dr.push_back(r3);
	}
	check(mono < 1e-5f, "width 0 is mono");
	check(mid < 1e-4f, "width keeps the mid");
	float e1 = 0, e2 = 0;
	for (int i = 960; i < 2 * FS; i++) {
		e1 = std::max(e1, std::fabs(dl[i] - bl[i]));
		e2 = std::max(e2, std::fabs(dr[i] - br[i - 960]));
	}
	check(e1 < 1e-5f && e2 < 1e-5f, "offset: R 20 ms later, loop unchanged");
}
static void tChange() { // no jump on a 200 Hz sine when settings change
	for (int k = 0; k < 4; k++) {
		Engine e;
		e.p = pure();
		e.p.feedback = 0.3f;
		e.p.clean = k == 1;
		e.setSampleRate(FS);
		float last = 0, slope = 0;
		for (int i = 0; i < 6 * FS; i++) {
			if (i > FS && i % 24000 == 0) {
				int n = i / 24000;
				if (k < 2)
					e.p.timeL = e.p.timeR = n & 1 ? 0.25f : 0.375f;
				else if (k == 2)
					e.p.head[1] = n & 1;
				else {
					e.p.cross = n & 1;
					e.p.drive = 0.5f * (n & 1);
				}
			}
			float l, r, x = 0.5f * (float) sin(2 * PI_D * 200 * i / FS);
			e.process(x, x, l, r);
			if (i > FS / 2 + 24000)
				slope = std::max(slope, std::fabs(l - last));
			last = l;
		}
		static const char* const nm[] = {"tape glide", "clean change", "head on/off", "cross + drive"};
		printf("  %-14s largest step %.4f\n", nm[k], slope);
		check(slope < (k == 0 ? 0.2f : 0.05f), std::string("click: ") + nm[k]);
	}
}
static uint32_t rnd() {
	static uint32_t s = 777;
	s = s * 1664525u + 1013904223u;
	return s >> 8;
}
static void tClock() {
	for (int res = 0; res < ClockIn::NUM_RESOLUTIONS; res++) {
		static const int ppq[4] = {4, 2, 1, 24};
		ClockIn c;
		c.resolution = res;
		c.setSampleRate(FS);
		int changes = 0;
		double t = 0;
		auto run = [&](double bpm, int beats, int jitter) {
			for (int i = 0; i < beats * ppq[res]; i++) {
				int n = (int) floor(t + 60.0 * FS / bpm / ppq[res]) - (int) floor(t) + (jitter ? (int) (rnd() % (2 * jitter + 1)) - jitter : 0);
				t += 60.0 * FS / bpm / ppq[res];
				float b = c.bpm;
				for (int k = 0; k < n; k++)
					c.step();
				c.edge();
				changes += c.bpm != b;
			}
		};
		run(133, 8, 0);
		check(std::fabs(c.bpm - 133) < 0.2, "tempo, resolution " + num(res) + ": " + num(c.bpm));
		changes = 0;
		run(133, 40, 2);
		check(std::fabs(c.bpm - 133) < 0.3 && changes < 8, "jitter, resolution " + num(res) + ": " + num(changes));
		for (int i = 0; i < 20 * FS; i++)
			c.step();
		check(std::fabs(c.bpm - 133) < 0.3, "stopped clock keeps its tempo");
		run(90, 6, 0);
		check(std::fabs(c.bpm - 90) < 0.2, "restart at another tempo");
	}
	check(divIndex(7.f / 13, -1) == 7 && divIndex(7.52f / 13, 7) == 7 && divIndex(7.6f / 13, 7) == 8 && divIndex(2.f, 0) == 13 && divIndex(-1.f, 5) == 0,
	      "division of the knob");
}
// The echoes drawn are the echoes heard
static void tScreen() {
	static EchoMap m;
	float largest = 0;
	for (int k = 0; k < 40; k++) {
		Params p = pure();
		p.timeL = 0.05f + 0.001f * (rnd() % 300);
		p.timeR = k % 3 ? 0.05f + 0.001f * (rnd() % 300) : 0.001f * std::floor(1000.f * p.timeL * ratioValue(k % NUM_RATIOS) + 0.5f);
		int heads = 1 + rnd() % 7;
		for (int h = 0; h < 3; h++)
			p.head[h] = (heads >> h) & 1;
		p.cross = (k % 5) * 0.25f;
		p.feedback = 0.3f + 0.01f * (rnd() % 50);
		p.width = (k % 4) * 0.6f;
		p.offset = k % 2 ? 0.001f * ((int) (rnd() % 61) - 30) : 0.f;
		const float win = 1.2f;
		EchoMap::Setup s = {p.timeL, p.timeR, p.cross, p.feedback, p.width, p.offset, {p.head[0], p.head[1], p.head[2]}};
		m.compute(s, win);
		Buf L, R;
		impulse(p, (int) (win * FS), L, R);
		Buf want[2] = {Buf(L.size(), 0.f), Buf(L.size(), 0.f)};
		for (int i = 0; i < m.count; i++)
			for (int c = 0; c < 2; c++) {
				int at = samples(m.echo[i].t) + 1;
				if (at < (int) L.size())
					want[c][at] += m.echo[i].a[c];
			}
		// Sample by sample, missing and extra echoes alike. The tolerance covers the tail of the
		// 20 Hz low cut and the echoes under -40 dB, left out of the screen
		float worst = 0;
		for (size_t i = 0; i + 2 < L.size(); i++)
			worst = std::max(worst, std::max(std::fabs(L[i] - want[0][i]), std::fabs(R[i] - want[1][i])));
		check(worst < 0.04f && m.count > 0, "screen = sound, case " + num(k) + ": " + num(worst));
		largest = std::max(largest, worst);
	}
	printf("  screen against sound, 40 random settings: largest difference %.3f\n", largest);
	// Exact places and levels, one echo at a time
	EchoMap::Setup s = {0.3f, 0.2f, 1.f, 0.5f, 1.f, 0.f, {true, false, false}};
	m.compute(s, 1.1f);
	check(m.count == 4, "limping ping-pong: 4 echoes, got " + num(m.count));
	static const float t[4] = {0.3f, 0.5f, 0.8f, 1.0f};
	for (int i = 0; i < 4 && i < m.count; i++) {
		check(std::fabs(m.echo[i].t - t[i]) < 1e-4f, "echo time " + num(i));
		check(std::fabs(m.echo[i].a[i & 1] - pow(0.5, i)) < 1e-4f && m.echo[i].a[!(i & 1)] == 0.f, "echo level " + num(i));
		check(m.echo[i].pass[i & 1] == i + 1, "echo passes " + num(i));
	}
	// Longest case: bounded, sorted
	EchoMap::Setup z = {0.02f, 0.0231f, 0.5f, 1.1f, 2.f, 0.03f, {true, true, true}};
	std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
	m.compute(z, 16.f);
	printf("  worst case: %d echoes, %.2f ms\n", m.count, 1e3 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
	bool sorted = m.count <= EchoMap::MAX;
	for (int i = 1; i < m.count; i++)
		sorted = sorted && m.echo[i].t >= m.echo[i - 1].t;
	check(sorted, "sorted");
	// clear(): silence at once
	Engine e;
	e.p = pure();
	e.p.feedback = 1.f;
	e.setSampleRate(FS);
	float l, r, pk = 0;
	for (int i = 0; i < FS; i++)
		e.process(0.5f * (float) sin(i * 0.1), 0.f, l, r);
	e.reset();
	for (int i = 0; i < 15 * FS; i++) {
		e.process(0.f, 0.f, l, r);
		pk = std::max(pk, std::fabs(l));
	}
	check(pk == 0.f, "cleared tape is silent");
}
// FLUTTER: pitch of the echo of a 1 kHz sine, from the time between zero crossings
static void tFlutter() {
	static const float knob[3] = {0.f, 0.1f, 1.f}, low[3] = {0.f, 0.0003f, 0.025f}, high[3] = {0.00002f, 0.002f, 0.036f};
	for (int k = 0; k < 3; k++) {
		Engine e;
		e.p = pure();
		e.p.feedback = 0.f;
		e.p.timeL = e.p.timeR = 0.02f; // shortest time: the tape must not catch up with the head
		e.p.flutter = knob[k];
		e.setSampleRate(FS);
		float prev = 0, l, r;
		double last = 0, dev = 0;
		int n = 0;
		for (int i = 0; i < 5 * FS; i++) {
			float x = 0.5f * (float) sin(2 * PI_D * 1000 * i / FS);
			e.process(x, x, l, r);
			if (i > FS / 2 && prev < 0 && l >= 0 && ++n % 10 == 0) { // ten periods: 10 ms
				double at = i - l / (l - prev);
				if (last > 0)
					dev = std::max(dev, std::fabs(480.0 / (at - last) - 1));
				last = at;
			}
			prev = l;
		}
		printf("  flutter %3.0f %%: pitch within %.2f %% (%.1f cents)\n", knob[k] * 100, dev * 100, 1731 * dev);
		check(dev >= low[k] && dev <= high[k], "flutter depth");
	}
}
static void tCpu() {
	for (int k = 0; k < 2; k++) {
		Engine e;
		for (int h = 0; h < 3; h++)
			e.p.head[h] = h == 0 || k;
		e.setSampleRate(FS);
		std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now();
		float s = 0;
		for (int i = 0; i < 60 * FS; i++) {
			float l, r;
			e.process((float) (i & 255) / 256.f, 0.f, l, r);
			s += l;
		}
		double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
		printf("  %d head(s): %.2f %% of one PC core (%g)\n", k ? 3 : 1, dt / 60 * 100, s * 0);
	}
}

// ------------------------------------------------------------------ renders
static float noise() {
	static uint32_t s = 12345;
	s = s * 1664525u + 1013904223u;
	return (float) (int32_t) s / 2147483648.f;
}
static const int STEP = FS / 8; // sixteenth note at 120 BPM
enum { BASS, CHORD, PERC };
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
		if (kind == BASS) {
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
		float x = i < play * 16 * STEP ? src.next(i) : 0.f, l, r;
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
	const float S8 = 0.25f, D8 = 0.375f, Q = 0.5f;
	Params p;
	p.timeL = p.timeR = D8;
	render(d, "01_basse_reglage_de_depart", BASS, 6, 4, p);
	Params pp = p;
	pp.timeL = pp.timeR = S8; pp.cross = 1; pp.feedback = 0.6f; pp.mix = 0.5f;
	Params cl = pp;
	cl.drive = cl.flutter = 0; cl.lowCut = LOWCUT_MIN; cl.highCut = HIGHCUT_MAX;
	render(d, "02_accords_pingpong_propre", CHORD, 6, 4, cl);
	pp.drive = 0.5f; pp.lowCut = 200; pp.highCut = 3000; pp.flutter = 0.35f;
	render(d, "03_accords_pingpong_bande", CHORD, 6, 4, pp);
	Params b = pp;
	b.timeL = Q; b.timeR = D8; b.drive = 0.25f; b.highCut = 6000;
	render(d, "04_accords_pingpong_boiteux_3-4", CHORD, 6, 4, b);
	Params h = p;
	h.timeL = 0.1875f; h.timeR = 0.125f; h.head[1] = true; h.mix = 0.45f; h.lowCut = 150;
	render(d, "05_percus_tetes_1-2", PERC, 6, 4, h);
	h.head[2] = true; h.cross = 0.5f; h.feedback = 0.55f;
	render(d, "06_percus_tetes_1-2-3_cross50", PERC, 6, 4, h);
	Params dr = p;
	dr.mix = 0.5f; dr.feedback = 0.5f;
	render(d, "07_basse_drive_0-25-50-100", BASS, 9, 8, dr, [](Params& q, float t) {
		q.drive = t < 2 ? 0.f : t < 4 ? 0.25f : t < 6 ? 0.5f : 1.f; });
	Params fl = pp;
	fl.feedback = 0.75f; fl.drive = 0.2f; fl.flutter = 0.1f;
	render(d, "08_accords_filtres_ouverts_a_serres", CHORD, 9, 8, fl, [](Params& q, float t) {
		float k = std::min(1.f, t / 8.f);
		q.lowCut = 20.f * std::pow(25.f, k); q.highCut = 18000.f * std::pow(1500.f / 18000.f, k); });
	Params cr = b;
	render(d, "09_percus_cross_0-50-100", PERC, 7, 6, cr, [](Params& q, float t) {
		q.cross = t < 2 ? 0.f : t < 4 ? 0.5f : 1.f; });
	Params ch = p;
	ch.mix = 0.5f; ch.feedback = 0.55f;
	for (int k = 0; k < 3; k++) {
		ch.clean = k == 2;
		ch.glide = k == 1 ? 0.5f : 0.15f;
		static const char* const nm[] = {"10_changement_temps_bande_150ms", "11_changement_temps_bande_500ms", "12_changement_temps_clean"};
		render(d, nm[k], CHORD, 9, 8, ch, [](Params& q, float t) {
			static const float tm[4] = {0.375f, 0.25f, 0.5f, 0.1875f};
			q.timeL = q.timeR = tm[((int) t) % 4]; });
	}
	Params w = b;
	render(d, "13_accords_width_0-100-200", CHORD, 7, 6, w, [](Params& q, float t) {
		q.width = t < 2 ? 0.f : t < 4 ? 1.f : 2.f; });
	Params os = pp;
	os.timeL = os.timeR = D8; os.drive = 0.4f;
	render(d, "14_accords_feedback_110_puis_retour", CHORD, 10, 3, os, [](Params& q, float t) {
		q.feedback = t < 2 ? 0.6f : t < 7 ? 1.1f : 0.5f; });
}

static void sound(int c, char** v) {
	Params p;
	p.mix = 0.5f;
	for (int i = 5; i < c; i++) {
		char* eq = strchr(v[i], '=');
		if (!eq)
			continue;
		const std::string k(v[i], eq - v[i]);
		const float x = (float) atof(eq + 1);
		struct { const char* n; float* f; } f[] = {{"tl", &p.timeL}, {"tr", &p.timeR}, {"offset", &p.offset}, {"cross", &p.cross},
			{"width", &p.width}, {"feedback", &p.feedback}, {"drive", &p.drive}, {"lowCut", &p.lowCut}, {"highCut", &p.highCut},
			{"flutter", &p.flutter}, {"mix", &p.mix}};
		for (auto& e : f)
			if (k == e.n)
				*e.f = x;
		if (k == "heads")
			for (int h = 0; h < 3; h++)
				p.head[h] = strchr(eq + 1, '1' + h) != NULL;
	}
	render(v[2], v[3], !strcmp(v[4], "bass") ? BASS : !strcmp(v[4], "perc") ? PERC : CHORD, 6, 4, p);
}

int main(int c, char** v) {
	if (c > 4 && !strcmp(v[1], "sound")) {
		sound(c, v);
		return fails != 0;
	}
	if (c > 2 && !strcmp(v[1], "render")) {
		renders(v[2]);
		return fails != 0;
	}
	struct { const char* n; void (*f)(); } g[] = {{"time", tTime}, {"cross", tCross}, {"clean", tClean}, {"loop", tLoop},
	                                              {"stereo", tStereo}, {"change", tChange}, {"clock", tClock}, {"flutter", tFlutter}, {"screen", tScreen}, {"cpu", tCpu}};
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
