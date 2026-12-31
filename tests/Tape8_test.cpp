// Tests for src/Tape8Song.hpp and src/Tape8Engine.hpp (outside Rack).
//   g++ -std=c++11 -O2 -I src tests/Tape8_test.cpp -o tape8_test && ./tape8_test
//   ./tape8_test [-d folder] [group...]     (groups: see main; in parallel, give each its own folder)
//   ./tape8_test soak [minutes=10] [speed=8] [folder=.] [groups=0]
//      8 stereo tracks recorded then read back with a real disk thread, `speed` times faster than real
//      time; writes about 140 MB per minute of audio, deleted at the end.
#include "Tape8Engine.hpp"
#include "Tape8File.hpp"
#include "Tape8Mix.hpp"
#include "Tape8View.hpp"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <random>
#include <thread>

using namespace tape8;

static int failures = 0;
#define CHECK(c)                                                     \
	do {                                                             \
		if (!(c)) {                                                  \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); \
			++failures;                                              \
		}                                                            \
	} while (0)

static std::string gFolder = ".";
static const double SR = 48000.0, PI = 3.14159265358979;

// Engine driven sample by sample; the disk thread runs every `diskEvery` samples (0 = never).
struct Rig {
	std::unique_ptr<Engine> e{new Engine};
	int diskEvery = 64, n = 0;
	float in[TRACKS] = {}, inR[TRACKS] = {};
	uint32_t stereo = 0xff;
	bool keep = false;

	Rig(double bpm = 120.0) {
		e->newFolder = []() { return gFolder; };
		e->wantBpm.store((float)bpm);
		e->setSampleRate(SR);
		idle();
	}
	~Rig() {
		if (keep)
			return;
		std::vector<std::string> files;
		for (int t = 0; t < TRACKS; ++t)
			for (const Clip& c : e->song.tracks[t].clips)
				files.push_back(c.take->file);
		e.reset();
		for (const std::string& f : files) {
			std::remove(rec::joinPath(gFolder, f).c_str());
			std::remove((rec::joinPath(gFolder, f) + ".peaks").c_str());
		}
	}
	void step() {
		e->process(in, inR, stereo);
		if (diskEvery && ++n >= diskEvery) {
			n = 0;
			e->service();
		}
	}
	void idle(int k = 4000) {
		for (int i = 0; i < k; ++i)
			step();
	}
	int state() { return e->stateA.load(); }
	const std::vector<Clip>& clips(int t) { return e->song.tracks[t].clips; }
};

static float valueAt(const Curve& c, double t) { return curve::at(c, t, false); }
static bool ordered(const Curve& c);
static float clampf(float x) { return x < 0.f ? 0.f : x > 1.f ? 1.f : x; }
static float noise(uint32_t& s) {
	s ^= s << 13;
	s ^= s >> 17;
	s ^= s << 5;
	return ((float)(s >> 8) / 16777216.f - 0.5f) * 18.f;  // +-9 V
}

static void testGrid() {
	for (double bpm : {30.0, 97.31, 120.0, 124.0, 173.99, 300.0})
		for (int beats : {3, 4, 7}) {
			const Grid g(44100.0, bpm, beats);
			for (int64_t b = 0; b < 1000; ++b) {
				const double exact = (double)b * beats * 60.0 / bpm * 44100.0;
				if (std::fabs((double)g.bar(b) - exact) > 0.51 || g.barAt(g.bar(b)) != b || g.barAt(g.bar(b + 1) - 1) != b ||
				    g.nextBar(g.bar(b)) != b || g.nextBar(g.bar(b) + 1) != b + 1) {
					CHECK(!"grid");
					return;
				}
			}
		}
	CHECK(roundBpm(123.456) == 123.46);
	CHECK(roundBpm(5) == BPM_MIN);
}

static void testPlace() {
	std::mt19937 rng(7);
	Song s;
	std::vector<int> owner(2000, 0);  // which take is heard at each position, and where in it
	std::vector<int64_t> at(2000, 0);
	std::vector<TakeRef> takes;
	bool ok = true;
	for (int k = 1; k < 3000 && ok; ++k) {
		const int64_t a = rng() % 1900, len = 1 + rng() % 90;
		if (rng() % 4 == 0) {
			s.clearRange(0, a, a + len);
			for (int64_t i = a; i < a + len; ++i)
				owner[(size_t)i] = 0;
		} else {
			Clip c;
			c.take = std::make_shared<Take>();
			takes.push_back(c.take);
			c.start = a;
			c.length = len;
			c.offset = rng() % 50;
			s.place(0, c);
			for (int64_t i = a; i < a + len; ++i) {
				owner[(size_t)i] = (int)takes.size();
				at[(size_t)i] = c.offset + i - a;
			}
		}
		std::vector<int> got(2000, 0);
		int64_t last = 0;
		for (const Clip& c : s.tracks[0].clips) {
			ok = ok && c.start >= last && c.length > 0;
			last = c.end();
			for (int64_t i = c.start; i < c.end(); ++i) {
				got[(size_t)i] = owner[(size_t)i];
				ok = ok && owner[(size_t)i] && takes[(size_t)owner[(size_t)i] - 1] == c.take && at[(size_t)i] == c.offset + i - c.start;
			}
		}
		ok = ok && got == owner;
	}
	CHECK(ok);
}

// Records `bars` bars of noise on the armed tracks; returns what was sent, from the first recorded sample.
static std::vector<float> recordNoise(Rig& r, uint32_t arm, int64_t samples, uint32_t seed) {
	r.e->armed.store(arm);
	r.e->press(CMD_REC);
	std::vector<float> sent;
	uint32_t s = seed;
	bool stopped = false;
	for (int64_t i = 0; i < 10000000; ++i) {
		for (int t = 0; t < ROWS; ++t) {
			r.in[t] = noise(s);
			r.inR[t] = noise(s);
		}
		const int64_t before = (int64_t)sent.size() / (2 * ROWS);
		r.step();
		if (r.e->recMaskA.load()) {
			for (int t = 0; t < ROWS; ++t) {
				sent.push_back(r.in[t]);
				sent.push_back(r.inR[t]);
			}
		} else if (before > 0) {
			break;
		}
		if (!stopped && before >= samples) {
			r.e->press(CMD_STOP);
			stopped = true;
		}
	}
	std::fill(r.in, r.in + ROWS, 0.f);
	std::fill(r.inR, r.inR + ROWS, 0.f);
	r.e->armed.store(0);
	r.idle(20000);
	return sent;
}

// Plays from the head and compares with `sent`; returns the number of wrong samples outside the fades.
static int64_t compare(Rig& r, const std::vector<float>& sent, uint32_t tracks, bool monoRight = false) {
	const int64_t n = (int64_t)sent.size() / (2 * ROWS);
	r.e->press(CMD_PLAY);
	int64_t bad = 0, i = 0;
	for (int64_t guard = 0; i < n && guard < n + 100000; ++guard) {
		const int64_t p0 = r.e->runOut ? 1 : 0;
		r.step();
		if (!p0 || (r.e->resetOut && i == 0) || (i == 0 && !r.e->clockOut))
			continue;
		if (i > 20 && i < n - 100)
			for (int t = 0; t < ROWS; ++t)
				if (tracks >> t & 1) {
					const float l = sent[(size_t)(i * 2 * ROWS + t * 2)], rr = sent[(size_t)(i * 2 * ROWS + t * 2 + 1)];
					if (std::fabs(r.e->outL[t] - l) > 3e-6f || std::fabs(r.e->outR[t] - (monoRight ? l : rr)) > 3e-6f)
						++bad;
				}
		++i;
	}
	r.e->press(CMD_STOP);
	r.idle();
	return i == n ? bad : -1;
}

static void testRoundTrip() {
	Rig r(120.0);
	const std::vector<float> sent = recordNoise(r, 0xff, 100000, 11);
	const int64_t n = (int64_t)sent.size() / (2 * ROWS);
	CHECK(n == 2 * 96000);  // STOP finishes the bar
	for (int t = 0; t < ROWS; ++t) {
		CHECK(r.clips(t).size() == 1);
		CHECK(r.clips(t)[0].start == 0 && r.clips(t)[0].length == n && r.clips(t)[0].take->channels == 2);
		CHECK((int64_t)r.clips(t)[0].take->peaks.fine.size() == (n + 255) / 256);
	}
	CHECK(r.state() == TR_STOPPED && r.e->posA.load() == 0);
	CHECK(compare(r, sent, 0xff) == 0);
	CHECK(r.e->lostPlay.load() == 0 && r.e->lostRec.load() == 0);

	Rig m;  // mono: only the left input is plugged
	m.stereo = 0;
	const std::vector<float> s2 = recordNoise(m, 0x05, 50000, 5);
	CHECK(m.clips(0).size() == 1 && m.clips(1).empty() && m.clips(2).size() == 1);
	CHECK(m.clips(0)[0].take->channels == 1);
	CHECK(compare(m, s2, 0x05, true) == 0);
}

// Track 2 records what track 1 plays: same position, sample for sample.
static void testOverdub() {
	Rig r(133.7);
	recordNoise(r, 1, 100000, 3);
	const Clip a = r.clips(0)[0];
	r.e->armed.store(2);
	r.e->press(CMD_REC);
	for (int i = 0; i < 150000; ++i) {
		r.step();
		r.in[1] = r.inR[1] = 0.f;
		// what the module puts out at sample n is read back by the input at the next one: one cable
		r.in[1] = r.e->outL[0];
		if (i == 110000)
			r.e->press(CMD_STOP);
	}
	r.idle(50000);
	CHECK(r.clips(1).size() == 1);
	FILE* fa = std::fopen(rec::joinPath(gFolder, a.take->file).c_str(), "rb");
	FILE* fb = std::fopen(rec::joinPath(gFolder, r.clips(1)[0].take->file).c_str(), "rb");
	CHECK(fa && fb);
	if (fa && fb) {
		rec::WavInfo ia, ib;
		CHECK(rec::parseWav(fa, ia) == rec::WAV_OK && rec::parseWav(fb, ib) == rec::WAV_OK);
		std::vector<uint8_t> da(60000 * (size_t)ia.blockAlign), db(60000 * (size_t)ib.blockAlign);
		CHECK(std::fread(da.data(), 1, da.size(), fa) == da.size());
		CHECK(std::fread(db.data(), 1, db.size(), fb) == db.size());
		int bad = 0;
		for (size_t i = 100; i < 59000; ++i) {
			float l, rr, l2, r2;
			rec::decodeFrame(&da[i * (size_t)ia.blockAlign], ia, l, rr);
			rec::decodeFrame(&db[(i + 1) * (size_t)ib.blockAlign], ib, l2, r2);
			if (std::fabs(l - l2) > 3e-7f)
				++bad;
		}
		CHECK(bad == 0);
	}
	if (fa)
		std::fclose(fa);
	if (fb)
		std::fclose(fb);
}

static void testClock() {
	for (int bars : {0, 1, 2}) {
		Rig r(127.3);
		const Grid g(SR, 127.3, 4);
		r.e->countIn.store(bars);
		r.e->armed.store(1);
		r.idle();
		r.e->press(CMD_REC);
		int64_t resetAt = -1, runAt = -1, clockAt = -1, recAt = -1, pulses = 0, start = -1;
		int clicks = 0;
		bool clk = false, wrong = false;
		float quiet = 5000.f;
		for (int64_t i = 0; i < g.bar(bars) + 100000; ++i) {
			r.step();
			if (start < 0 && r.state() != TR_STOPPED && r.state() != TR_WAIT)
				start = i;
			if (r.e->resetOut && resetAt < 0)
				resetAt = i;
			if (r.e->runOut && runAt < 0)
				runAt = i;
			if (r.e->recMaskA.load() && recAt < 0)
				recAt = i;
			if (r.e->clockOut && !clk) {
				if (clockAt < 0)
					clockAt = i;
				wrong = wrong || i - clockAt != g.line(pulses, 4);
				++pulses;
			}
			clk = r.e->clockOut;
			const float a = std::fabs(r.e->clickOut);
			if (clockAt < 0 && a > 0.01f && quiet > 2000) {
				++clicks;
				quiet = 0;
			}
			quiet = a > 0.01f ? 0 : quiet + 1;
		}
		CHECK(clockAt - resetAt == 96 && runAt == resetAt && recAt == clockAt && !wrong && pulses > 10);
		CHECK(clicks == bars * 4);
		CHECK(bars == 0 || std::llabs(clockAt - start - g.bar(bars)) < 64);
		r.e->press(CMD_STOP);
		r.e->press(CMD_STOP);
		CHECK(!r.e->runOut);
		r.idle(20000);
	}
}

static void testStop() {
	Rig r(120.0);
	recordNoise(r, 1, 30000, 9);
	r.e->armed.store(2);  // two presses: cut at once
	r.e->press(CMD_REC);
	r.idle(20000);
	r.e->press(CMD_STOP);
	r.idle(100);
	CHECK(r.e->recMaskA.load() == 2 && r.e->recEndingA.load());
	r.e->press(CMD_STOP);
	r.idle(20000);
	CHECK(r.clips(1).size() == 1 && r.clips(1)[0].length < 21000);
	CHECK(r.state() == TR_STOPPED && r.e->posA.load() == 0);

	r.e->armed.store(0);  // nothing armed
	const uint32_t serial = r.e->messageSerial.load();
	r.e->press(CMD_REC);
	r.idle(100);
	CHECK(r.state() == TR_STOPPED && r.e->message.load() == MSG_ARM && r.e->messageSerial.load() == serial + 1);

	// pause then resume: no RESET, the clock goes on where it was
	const Grid g(SR, 120.0, 4);
	r.e->press(CMD_PLAY);
	int pulses = 0, resets = 0;
	bool clk = false, rst = false;
	std::vector<int64_t> at;
	for (int i = 0; i < 60000; ++i) {
		if (i == 20000 || i == 30000)
			r.e->press(CMD_PLAY);
		r.step();
		if (r.e->clockOut && !clk) {
			++pulses;
			at.push_back(i);
		}
		resets += r.e->resetOut && !rst;
		clk = r.e->clockOut;
		rst = r.e->resetOut;
	}
	CHECK(resets == 1);
	CHECK(pulses == (int)((60000 - 10000) / 6000) + 1);
	// STOP after a pause goes back to where playback first started
	r.e->press(CMD_STOP);
	r.idle();
	CHECK(r.e->posA.load() == 0 && r.state() == TR_STOPPED);

	// moving the head while playing: RESET again
	r.e->press(CMD_PLAY);
	r.idle(10000);
	r.e->requestSeek(g.bar(8));
	resets = 0;
	int64_t first = -1;
	for (int i = 0; i < 5000; ++i) {
		r.step();
		resets += r.e->resetOut && !rst;
		rst = r.e->resetOut;
		if (resets && r.e->clockOut && first < 0)
			first = r.e->posA.load();
	}
	CHECK(resets == 1 && first >= g.bar(8) - 32 && first <= g.bar(8) + 32);
	r.e->press(CMD_STOP);
	r.idle();
}

// REC while playing: starts at the next bar, ends at a bar, the old clip goes on around it.
static void testPunch() {
	Rig r(240.0);  // 48000 samples per bar
	const std::vector<float> a = recordNoise(r, 1, 230000, 21);
	CHECK(r.clips(0).size() == 1 && r.clips(0)[0].length == 240000);
	const TakeRef old = r.clips(0)[0].take;
	r.e->armed.store(1);
	r.e->press(CMD_PLAY);
	r.idle(60000);
	r.e->press(CMD_REC);
	r.idle(500);
	CHECK(r.e->recPendingA.load() && !r.e->recMaskA.load());
	r.idle(60000);  // recording bar 3
	CHECK(r.e->recMaskA.load() == 1);
	r.e->press(CMD_REC);
	int64_t bad = 0;
	bool sawEnd = false;
	for (int i = 0; i < 60000; ++i) {
		r.step();
		const int64_t p = r.e->posA.load();
		if (!r.e->recMaskA.load() && p > 144000 + 200 && p < 200000) {
			sawEnd = true;
			// posA is refreshed every 32 samples: look for the value around it
			bool found = false;
			for (int64_t k = p - 2; k < p + 34 && !found; ++k)
				found = std::fabs(r.e->outL[0] - a[(size_t)(k * 2 * ROWS)]) < 3e-6f;
			bad += !found;
		}
	}
	CHECK(sawEnd && bad == 0);
	CHECK(r.state() == TR_ROLL);
	r.e->press(CMD_STOP);
	r.idle(20000);
	const std::vector<Clip>& c = r.clips(0);
	CHECK(c.size() == 3);
	if (c.size() == 3) {
		CHECK(c[0].take == old && c[0].end() == 96000);
		CHECK(c[1].take != old && c[1].start == 96000 && c[1].end() == 144000);
		CHECK(c[2].take == old && c[2].start == 144000 && c[2].offset == 144000 && c[2].end() == 240000);
	}
}

static void testSlowDisk() {
	Rig r(120.0);
	const std::vector<float> a = recordNoise(r, 1, 570000, 33);
	r.e->press(CMD_PLAY);
	int64_t i = 0, bad = 0, silent = 0;
	const int64_t n = (int64_t)a.size() / (2 * ROWS);
	bool started = false;
	while (i < n - 200) {
		r.diskEvery = i > 50000 && i < 250000 ? 0 : 64;  // 4 s without disk
		r.step();
		started = started || r.e->clockOut;
		if (!started)
			continue;
		if (i > 20 && std::fabs(r.e->outL[0] - a[(size_t)(i * 2 * ROWS)]) > 3e-6f) {
			if (r.e->outL[0] == 0.f)
				++silent;
			else
				++bad;
		}
		++i;
	}
	CHECK(bad == 0);
	CHECK(silent > 30000 && silent < 110000);
	CHECK(r.e->message.load() == MSG_DISK_SLOW);
	r.diskEvery = 64;
	r.e->press(CMD_STOP);
	r.idle();

	// recording: the disk stops for 12 s, more than the 10.9 s ring
	Rig q(120.0);
	q.e->armed.store(1);
	q.e->press(CMD_REC);
	std::vector<float> sent;
	uint32_t s = 77;
	for (int64_t k = 0; k < 1100000; ++k) {
		q.in[0] = noise(s);
		q.diskEvery = k > 100000 && k < 700000 ? 0 : 64;
		q.step();
		if (q.e->recMaskA.load())
			sent.push_back(q.in[0]);
		if (k == 950000)
			q.e->press(CMD_STOP);
	}
	q.in[0] = 0.f;
	q.e->armed.store(0);
	q.idle(50000);
	CHECK(q.e->lostRec.load() > 10000);
	CHECK(q.clips(0).size() == 1 && q.clips(0)[0].length == (int64_t)sent.size());
	FILE* f = std::fopen(rec::joinPath(gFolder, q.clips(0)[0].take->file).c_str(), "rb");
	rec::WavInfo wi;
	CHECK(f && rec::parseWav(f, wi) == rec::WAV_OK && wi.frames == sent.size());
	std::vector<uint8_t> d((size_t)wi.frames * (size_t)wi.blockAlign);
	CHECK(std::fread(d.data(), 1, d.size(), f) == d.size());
	std::fclose(f);
	int64_t wrong = 0, holes = 0;
	for (size_t k = 0; k < sent.size(); ++k) {
		float l, rr;
		rec::decodeFrame(&d[k * (size_t)wi.blockAlign], wi, l, rr);
		if (l == 0.f)
			++holes;
		else if (std::fabs(l * 10.f - sent[k]) > 3e-6f)
			++wrong;
	}
	CHECK(wrong == 0 && holes > 10000 && holes < 200000);
}

static void testErrors() {
	{  // the audio folder cannot be created
		Rig r;
		r.e->newFolder = []() { return std::string(); };
		r.e->armed.store(3);
		r.e->press(CMD_REC);
		r.idle(20000);
		CHECK(r.e->message.load() == MSG_OPEN_FAILED);
		CHECK(r.state() == TR_STOPPED && r.clips(0).empty());
		r.e->newFolder = []() { return gFolder; };  // and it works again afterwards
		recordNoise(r, 1, 1000, 2);
		CHECK(r.clips(0).size() == 1);
	}
	{  // missing file: silence, flagged; other sample rate: refused
		Rig r;
		recordNoise(r, 1, 1000, 2);
		const std::string p = rec::joinPath(gFolder, r.clips(0)[0].take->file);
		{
			std::lock_guard<std::mutex> lock(r.e->mx);
			TakeRef k = std::make_shared<Take>();
			k->file = "not_there.wav";
			k->frames = 96000;
			r.e->song.tracks[1].clips = r.e->song.tracks[0].clips;
			r.e->song.tracks[1].clips[0].take = k;
			r.e->songChanged();
		}
		r.idle();
		CHECK(r.clips(1)[0].take->missing && !r.clips(0)[0].take->missing);
		r.e->setSampleRate(44100.0);
		r.e->press(CMD_PLAY);
		r.idle();
		CHECK(r.state() == TR_STOPPED && r.e->message.load() == MSG_RATE);
	}
	{  // waveform computed again without its file, same result
		Rig r;
		recordNoise(r, 1, 100000, 8);
		TakeRef k = r.clips(0)[0].take;
		const std::vector<Peak> before = k->peaks.fine;
		for (int pass = 0; pass < 2; ++pass) {
			if (pass == 0)
				std::remove((rec::joinPath(gFolder, k->file) + ".peaks").c_str());
			{
				std::lock_guard<std::mutex> lock(r.e->mx);
				k->peaks.clear();
				k->peaksReady = false;
				r.e->songChanged();
			}
			r.idle(20000);
			CHECK(k->peaksReady && k->peaks.fine.size() == before.size());
			bool same = k->peaks.fine.size() == before.size();
			for (size_t i = 0; same && i < before.size(); ++i)
				same = std::abs(k->peaks.fine[i].lo - before[i].lo) <= 1 && std::abs(k->peaks.fine[i].hi - before[i].hi) <= 1;
			CHECK(same);
		}
	}
	{  // closing while recording keeps the take
		std::string file;
		{
			Rig r;
			r.keep = true;
			r.e->armed.store(1);
			r.e->press(CMD_REC);
			for (int i = 0; i < 40000; ++i) {
				r.in[0] = 5.f;
				r.step();
			}
			r.e->shutdown();
			CHECK(r.clips(0).size() == 1);
			file = rec::joinPath(gFolder, r.clips(0)[0].take->file);
		}
		FILE* f = std::fopen(file.c_str(), "rb");
		rec::WavInfo wi;
		CHECK(f && rec::parseWav(f, wi) == rec::WAV_OK && wi.frames > 39000);
		if (f)
			std::fclose(f);
		std::remove(file.c_str());
		std::remove((file + ".peaks").c_str());
	}
}

static void testTempo() {
	Rig r(120.0);
	r.e->wantBpm.store(90.f);
	r.idle();
	CHECK(r.e->bpmA.load() == 90.0);
	r.e->requestSeek(Grid(SR, 90.0, 4).bar(4));
	r.idle();
	recordNoise(r, 1, 1000, 2);
	CHECK(r.clips(0)[0].start == Grid(SR, 90.0, 4).bar(4));
	r.e->wantBpm.store(150.f);  // locked
	r.idle();
	CHECK(r.e->bpmA.load() == 90.0);
	CHECK(r.e->changeTempo(180.0));
	r.idle();
	CHECK(r.e->bpmA.load() == 180.0 && r.clips(0)[0].start == Grid(SR, 180.0, 4).bar(4));
	CHECK(r.e->posA.load() == Grid(SR, 180.0, 4).bar(4));
	CHECK(r.e->wantBpm.load() == 180.f);
	{
		std::lock_guard<std::mutex> lock(r.e->mx);
		Song s = r.e->song;
		CHECK(!s.empty());
	}
}

// Input monitoring: armed track heard when stopped and recording, not while only playing.
static void testMonitor() {
	Rig r;
	r.in[0] = r.in[1] = r.in[2] = 1.f;
	r.e->armed.store(1);
	r.e->monitor[1].store(MON_ALWAYS);
	r.e->monitor[2].store(MON_OFF);
	r.idle();
	CHECK(r.e->outL[0] == 1.f && r.e->outL[1] == 1.f && r.e->outL[2] == 0.f);
	r.e->press(CMD_PLAY);
	r.idle();
	CHECK(r.e->outL[0] == 1.f && r.e->outL[1] == 1.f && r.e->outL[2] == 0.f);  // no clip there: still heard
	r.e->press(CMD_STOP);
	r.idle();
	r.e->press(CMD_REC);
	r.idle();
	CHECK(r.e->outL[0] == 1.f);
	r.e->press(CMD_STOP);
	r.e->press(CMD_STOP);
	r.idle();

	// Armed, a clip on bar 2 only: the input is heard before and after it, the clip alone in between
	Rig p(240.0);
	recordNoise(p, 1, 130000, 4);
	{
		std::lock_guard<std::mutex> lock(p.e->mx);
		p.e->song.clearRange(0, 0, 48000);
		p.e->song.clearRange(0, 96000, 1000000);
		p.e->songChanged();
	}
	p.idle();
	p.in[0] = p.inR[0] = 1.f;
	p.e->armed.store(1);
	p.idle();
	p.e->press(CMD_PLAY);
	while (!p.e->clockOut)
		p.step();
	int wrong = 0;
	int64_t apart = 0;
	for (int64_t i = 1; i < 140000; ++i) {
		p.step();
		const bool clip = i >= 48000 && i < 96000, edge = std::llabs(i - 48000) < 200 || std::llabs(i - 96000) < 200;
		if (!clip && !edge)
			wrong += p.e->outL[0] != 1.f;
		if (clip && !edge)
			apart += p.e->outL[0] != 1.f;
	}
	CHECK(wrong == 0 && apart > 47000);
	double mean = 0.0;  // the input (1 V) is not mixed with the clip (noise around 0)
	p.e->press(CMD_STOP);
	p.idle();
	p.e->requestSeek(48000);
	p.idle();
	p.e->press(CMD_PLAY);
	p.idle(8000);
	for (int i = 0; i < 30000; ++i) {
		p.step();
		mean += p.e->outL[0] / 30000.0;
	}
	CHECK(std::fabs(mean) < 0.2);
	p.e->press(CMD_STOP);
	p.idle();
}

// ------------------------------------------------------------------ editing
static void testEdit() {
	std::mt19937 rng(3);
	Song s;
	std::vector<TakeRef> takes;
	for (int i = 0; i < 6; ++i) {
		takes.push_back(std::make_shared<Take>());
		takes.back()->frames = 1000;
	}
	bool ok = true;
	std::vector<Placed> board;
	for (int k = 0; k < 20000 && ok; ++k) {
		if (s.nextId % 97 == 0 || k % 200 == 199)
			s.removeClips();  // keeps the song at a sensible size
		Ids ids;
		for (int t = 0; t < ROWS; ++t)
			for (const Clip& c : s.tracks[t].clips)
				if (rng() % 8 == 0)
					ids.push_back(c.id);
		const Snapshot before = s.snapshot();
		const int64_t at = rng() % 5000;
		switch (rng() % 8) {
			case 0: {
				Clip c;
				c.take = takes[rng() % 6];
				c.offset = rng() % 500;
				c.length = 1 + rng() % 500;
				c.start = at;
				c.fadeIn = rng() % 700;
				c.fadeOut = rng() % 700;
				s.place((int)(rng() % 8), c);
				break;
			}
			case 1: s.move(ids, (int64_t)(rng() % 2000) - 1000, (int)(rng() % 5) - 2, rng() % 2); break;
			case 2: if (!ids.empty()) s.split(ids[0], at); break;
			case 3: if (!ids.empty()) s.trim(ids[0], rng() % 2, at); break;
			case 4: if (rng() % 4 == 0) s.remove(ids); break;
			case 5:
				board = s.get(ids);
				if (board.size() > 12)
					board.resize(12);
				break;
			case 6: s.paste(board, (int64_t)(rng() % 3000)); break;
			default: s.clearRange((int)(rng() % 8), at, at + rng() % 300); break;
		}
		Ids all;
		for (int t = 0; t < ROWS; ++t) {
			int64_t last = 0;
			for (const Clip& c : s.tracks[t].clips) {
				ok = ok && c.start >= last && c.length > 0 && c.offset >= 0 && c.offset + c.length <= 1000 && !has(all, c.id) && c.id &&
				     c.fadeIn >= 0 && c.fadeOut >= 0 && c.fadeIn + c.fadeOut <= c.length;
				all.push_back(c.id);
				last = c.end();
			}
		}
		// undo, then redo
		const Snapshot after = s.snapshot();
		s.restore(before);
		for (int t = 0; t < ROWS; ++t)
			ok = ok && s.tracks[t].clips == before.clips[t];
		s.restore(after);
	}
	CHECK(ok);

	Song q;
	Clip c;
	c.take = takes[0];
	c.start = 100;
	c.length = 1000;
	const uint32_t id = q.place(2, c);
	CHECK(q.split(id, 400) && !q.split(id, 400) && !q.split(id, 100));
	CHECK(q.tracks[2].clips.size() == 2 && q.tracks[2].clips[0].continuedBy(q.tracks[2].clips[1]));
	q.trim(id, false, 5000);  // to the end of the file: covers the second half again
	CHECK(q.tracks[2].clips.size() == 1 && q.tracks[2].clips[0].length == 1000 && q.tracks[2].clips[0].id == id);
	q.trim(id, true, 300);
	q.trim(id, true, 0);
	CHECK(q.tracks[2].clips[0].start == 100 && q.tracks[2].clips[0].offset == 0);
}

// An edit while playing is heard shortly after, without a gap, a shift, or a new RESET.
static void testLiveEdit() {
	Rig r(120.0);
	const std::vector<float> a = recordNoise(r, 3, 570000, 41);
	auto at = [&](int64_t p, int t) { return a[(size_t)(p * 2 * ROWS + t * 2)]; };
	r.e->press(CMD_PLAY);
	while (!r.e->clockOut)
		r.step();
	int64_t p = 1;  // position of the sample to come
	int64_t wrong = 0, resets = 0, swapped = -1;
	const int64_t shift = 24000;
	for (; p < 400000; ++p) {
		if (p == 100000) {  // split (inaudible), then move track 2 one beat later
			std::lock_guard<std::mutex> lock(r.e->mx);
			r.e->song.split(r.clips(0)[0].id, 200000);
			Ids ids(1, r.clips(1)[0].id);
			r.e->song.move(ids, shift, 0, false);
			r.e->songChanged();
		}
		r.step();
		resets += r.e->resetOut && p > 5000;
		if (swapped < 0 && r.e->swaps.load() > 0)
			swapped = p;
		if (p > 20 && std::fabs(r.e->outL[0] - at(p, 0)) > 5e-6f)
			++wrong;
		if (p > 20 && (swapped < 0 || p > swapped + 100) && std::fabs(r.e->outL[1] - at(swapped < 0 ? p : p - shift, 1)) > 5e-6f)
			++wrong;
	}
	CHECK(wrong == 0 && resets == 0 && r.e->lostPlay.load() == 0);
	CHECK(swapped > 100000 && swapped < 100000 + 0.2 * SR);
	r.e->press(CMD_STOP);
	r.idle();
}

static void testLoop() {
	Rig r(240.0);  // 48000 per bar
	const std::vector<float> a = recordNoise(r, 1, 230000, 51);
	auto at = [&](int64_t p) { return a[(size_t)(p * 2 * ROWS)]; };
	r.e->loopFrom.store(1 * 16);
	r.e->loopTo.store(3 * 16);
	r.e->loopOn.store(true);
	r.idle();
	r.e->press(CMD_PLAY);
	while (!r.e->clockOut)
		r.step();
	int64_t wrong = 0, pulses = 0, n = 1;
	bool clk = true;
	auto expected = [](int64_t k) { return k < 144000 ? k : 48000 + (k - 144000) % 96000; };
	for (; n < 500000; ++n) {
		r.step();
		const int64_t p = expected(n);
		pulses += r.e->clockOut && !clk;
		clk = r.e->clockOut;
		if (n > 20 && p > 48020 && p < 143900 && std::fabs(r.e->outL[0] - at(p)) > 5e-6f)
			++wrong;
	}
	CHECK(wrong == 0 && pulses == 499999 / 3000 && r.e->loopingA.load());
	// loop off while playing: goes on past the zone
	const int64_t off = n;
	r.e->loopOn.store(false);
	int64_t p = 0;
	wrong = 0;
	for (; n < off + 120000; ++n) {
		r.step();
		p = expected(off) + (n - off);
		if (p < 143900 || (p > 144200 && p < 239000)) {
			const float v = at(p);
			if (std::fabs(r.e->outL[0] - v) > 5e-6f && n > off + 200)
				++wrong;
		}
	}
	CHECK(wrong < 200 && !r.e->loopingA.load());  // the crossfade is made of the same samples
	r.e->press(CMD_STOP);
	r.idle();

	// LOOP + REC from bar 1: run-up, then the zone only, then stops
	r.e->loopOn.store(true);
	r.e->armed.store(2);
	r.idle();
	r.e->press(CMD_REC);
	int64_t start = -1;
	for (int i = 0; i < 200000; ++i) {
		r.in[1] = 3.f;
		r.step();
		if (r.e->recMaskA.load() && start < 0)
			start = r.e->posA.load();
	}
	CHECK(start >= 48000 - 32 && start < 48000 + 64);
	CHECK(r.state() == TR_STOPPED && r.e->posA.load() == 0);
	CHECK(r.clips(1).size() == 1 && r.clips(1)[0].start == 48000 && r.clips(1)[0].length == 96000);

	// REC while looping: one turn, and playback goes on
	r.e->armed.store(4);
	r.e->press(CMD_PLAY);
	r.idle(100000);
	r.e->press(CMD_REC);
	for (int i = 0; i < 250000; ++i) {
		r.in[2] = 3.f;
		r.step();
	}
	CHECK(r.state() == TR_ROLL);
	CHECK(r.clips(2).size() == 1 && r.clips(2)[0].start == 48000 && r.clips(2)[0].length == 96000);
	CHECK(r.e->recorded.size() == 3 && r.e->recorded[2].before.clips[2].empty() && r.e->recorded[2].after.clips[2].size() == 1);
	r.e->press(CMD_STOP);
	r.idle();
}

// Input that arrives 10 ms late: the clip is back in place and has its full length
// A zone that is not made of whole bars: 5 sixteenths from the 3rd one, played and recorded
static void testLoopFine() {
	Rig r(240.0);  // 3000 per sixteenth
	const std::vector<float> a = recordNoise(r, 1, 100000, 77);
	auto at = [&](int64_t p) { return a[(size_t)(p * 2 * ROWS)]; };
	const int64_t A = 9000, B = 24000;
	r.e->loopFrom.store(3);
	r.e->loopTo.store(8);
	r.e->loopOn.store(true);
	r.idle();
	r.e->press(CMD_PLAY);
	while (!r.e->clockOut)
		r.step();
	int64_t wrong = 0, late = 0, last = 0;
	bool clk = true;
	auto expected = [&](int64_t k) { return k < B ? k : A + (k - B) % (B - A); };
	for (int64_t n = 1; n < 200000; ++n) {
		r.step();
		const int64_t p = expected(n);
		if (r.e->clockOut && !clk) {
			late += n - last != 3000;
			last = n;
		}
		clk = r.e->clockOut;
		wrong += n > 20 && p > A + 20 && p < B - 100 && std::fabs(r.e->outL[0] - at(p)) > 5e-6f;
	}
	CHECK(wrong == 0 && late == 0);
	// REC while it turns: one turn, exactly the zone
	r.e->armed.store(4);
	r.e->press(CMD_REC);
	for (int i = 0; i < 60000; ++i) {
		r.in[2] = 3.f;
		r.step();
	}
	CHECK(r.state() == TR_ROLL && r.clips(2).size() == 1 && r.clips(2)[0].start == A && r.clips(2)[0].length == B - A);
	r.e->press(CMD_STOP);
	r.idle();
	CHECK(r.e->posA.load() == 0);
	// From a stop, head at the start of the zone: no run-up
	r.e->press(CMD_STOP);
	r.idle();
	CHECK(r.e->posA.load() == A);
	r.e->armed.store(8);
	r.e->press(CMD_REC);
	for (int i = 0; i < 60000; ++i) {
		r.in[3] = 3.f;
		r.step();
	}
	CHECK(r.state() == TR_STOPPED && r.clips(3).size() == 1 && r.clips(3)[0].start == A && r.clips(3)[0].length == B - A);
	// STOP while recording a turn: at the end of the zone, which comes before the end of the bar
	r.e->armed.store(16);
	r.e->press(CMD_PLAY);
	r.idle(20000);
	r.e->press(CMD_REC);
	for (int i = 0; i < 40000 && !r.e->recMaskA.load(); ++i)
		r.step();
	r.idle(4000);
	r.e->press(CMD_STOP);
	r.idle(60000);
	CHECK(r.state() == TR_STOPPED && r.clips(4).size() == 1 && r.clips(4)[0].length == B - A);
}

static float songSample(const Song& s, int t, int64_t p, std::vector<float>& b, uint32_t n) {
	ClipReader rd;
	b.assign((size_t)n * 2, 0.f);
	renderClips(rd, s.tracks[t].clips, gFolder, SR, p, n, b.data(), nullptr);
	return b[0];
}
static std::vector<float> trackSound(const Song& s, int t, int64_t from, uint32_t n) {
	std::vector<float> b;
	songSample(s, t, from, b, n);
	return b;
}
static int64_t differ(const std::vector<float>& a, const std::vector<float>& b, float tol, const std::vector<int64_t>& edges) {
	int64_t n = 0;
	for (size_t i = 0; i < a.size(); ++i) {
		bool near = false;
		for (int64_t e : edges)
			near = near || std::llabs((int64_t)(i / 2) - e) < 110;
		n += !near && std::fabs(a[i] - b[i]) > tol;
	}
	return n;
}

static void testGroup() {
	Rig r(120.0);
	recordNoise(r, 1, 180000, 21);
	Song& s = r.e->song;
	const TakeRef k = r.clips(0)[0].take;
	s.removeClips();
	auto add = [&](int64_t start, int64_t offset, int64_t length, float gain, int64_t in, int64_t out, const char* name) {
		Clip c;
		c.take = k;
		c.start = start;
		c.offset = offset;
		c.length = length;
		c.gain = gain;
		c.fadeIn = in;
		c.fadeOut = out;
		c.name = name;
		return s.place(0, c);
	};
	const uint32_t first = add(10000, 500, 20000, 1.f, 0, 0, "ONE");
	add(40000, 30000, 10000, 0.5f, 3000, 0, "TWO");
	const uint32_t last = add(50000, 90000, 25000, 2.f, 0, 4000, "THREE");
	add(90000, 1000, 5000, 1.f, 0, 0, "AFTER");
	const std::vector<float> before = trackSound(s, 0, 0, 100000);
	const Snapshot undo = s.snapshot();

	Ids ends;
	ends.push_back(first);
	int64_t a = 0, b = 0;
	CHECK(!s.groupRange(0, ends, a, b));
	ends.push_back(last);
	CHECK(s.groupRange(0, ends, a, b) && a == 10000 && b == 75000);
	const std::vector<Clip> parts = s.between(0, a, b);
	CHECK(parts.size() == 3);
	int number = 500, channels = 0;
	TakeRef made = std::make_shared<Take>();
	std::atomic<float> progress{0.f};
	std::atomic<bool> cancel{false};
	float gain = 0.f;
	FILE* f = Engine::createTake(gFolder, "ONE_GROUP", number, made->file);
	CHECK(f && renderGroup(parts, gFolder, 48000, f, channels, made->frames, gain, progress, cancel));
	made->channels = channels;
	CHECK(channels == 2 && made->frames == 65000 && gain > 1.5f && gain <= 2.f);  // 0.9 x 2: written lower
	const uint32_t g = s.group(0, parts, made, gain);
	CHECK(s.tracks[0].clips.size() == 2 && s.find(g)->name == "ONE" && s.find(g)->start == 10000 && s.find(g)->length == 65000);
	const std::vector<int64_t> edges = {10000, 75000};
	CHECK(differ(before, trackSound(s, 0, 0, 100000), 2e-6f, edges) == 0);

	// Moved, turned down and cut in two: each half gives its own parts back, where it is
	const Snapshot grouped = s.snapshot();
	s.move(Ids(1, g), 7000, 0, false);
	const uint32_t moved = s.tracks[0].clips[0].id;
	s.find(moved)->gain = gain * 0.5f;
	CHECK(s.split(moved, 52000));  // inside TWO (47000 to 57000)
	const std::vector<float> want = trackSound(s, 0, 0, 100000);
	const uint32_t left = s.tracks[0].clips[0].id, right = s.tracks[0].clips[1].id;
	CHECK(s.ungroup(left).size() == 2 && s.ungroup(right).size() == 2);
	CHECK(s.tracks[0].clips.size() == 5 && s.tracks[0].clips[0].gain == 0.5f && s.tracks[0].clips[1].fadeIn == 3000);
	const std::vector<int64_t> cuts = {17000, 37000, 47000, 52000, 57000, 82000};
	CHECK(differ(want, trackSound(s, 0, 0, 100000), 3e-4f, cuts) == 0);

	s.restore(grouped);
	CHECK(s.ungroup(g).size() == 3);
	bool same = s.tracks[0].clips.size() == undo.clips[0].size();
	for (size_t i = 0; same && i < undo.clips[0].size(); ++i)
		same = s.tracks[0].clips[i] == undo.clips[0][i];
	CHECK(same);
	CHECK(s.ungroup(first).empty());

	// A missing file is refused, and so is a cancelled job
	std::vector<Clip> bad = parts;
	bad[1].take = std::make_shared<Take>();
	bad[1].take->file = "not_there.wav";
	const std::string junk = rec::joinPath(gFolder, "junk.wav");
	CHECK(!renderGroup(bad, gFolder, 48000, std::fopen(junk.c_str(), "wb"), channels, made->frames, gain, progress, cancel));
	cancel.store(true);
	CHECK(!renderGroup(parts, gFolder, 48000, std::fopen(junk.c_str(), "wb"), channels, made->frames, gain, progress, cancel));
	std::remove(junk.c_str());
	std::remove(rec::joinPath(gFolder, made->file).c_str());
	r.e->songChanged();
	r.idle();
}

static double sineLoudness(double rate, double hz, double level, bool both, double seconds, double silence = 0.0) {
	Loudness m(rate);
	std::vector<float> b;
	for (int64_t i = 0; i < (int64_t)(rate * (seconds + silence)); ++i) {
		const float v = i < rate * seconds ? (float)(level * std::sin(2 * PI * hz * (double)i / rate)) : 0.f;
		b.push_back(v);
		b.push_back(both ? v : 0.f);
	}
	m.add(b.data(), (uint32_t)(b.size() / 2));
	return m.value();
}
static void testLoudness() {
	// Values of the standard: 997 Hz at 0 dBFS on one side is -3.01 LUFS
	for (double rate : {44100.0, 48000.0, 96000.0}) {
		CHECK(std::fabs(sineLoudness(rate, 997, 1.0, false, 3) + 3.01) < 0.05);
		CHECK(std::fabs(sineLoudness(rate, 997, 0.1, true, 3) + 20.0) < 0.05);
	}
	CHECK(std::fabs(sineLoudness(48000, 997, 0.1, true, 3, 10) + 20.0) < 0.4);  // silence does not count
	CHECK(std::fabs(sineLoudness(48000, 997, 0.1, true, 0.2) + 20.0) < 0.3);    // shorter than a block
	CHECK(sineLoudness(48000, 40, 0.1, true, 3) < -22.0 && sineLoudness(48000, 4000, 0.1, true, 3) > -18.0);  // as the ear hears
	CHECK(sineLoudness(48000, 997, 0.0, true, 1) < -70.0);

	// Of a clip: a mono take as it is heard, its own volume left out
	Rig r;
	recordNoise(r, 1, 90000, 8);
	Clip c = r.clips(0)[0];
	std::atomic<bool> cancel{false};
	double a = 0.0, b = 0.0;
	CHECK(clipLoudness(c, gFolder, 48000, a, cancel) && a > -5.0 && a < 5.0);
	c.gain = 0.1f;
	CHECK(clipLoudness(c, gFolder, 48000, b, cancel) && a == b);
	c.take = std::make_shared<Take>();
	c.take->file = "not_there.wav";
	CHECK(!clipLoudness(c, gFolder, 48000, b, cancel));
}

// One waveform per channel, kept through the file next to the audio
static void testChannels() {
	Rig r;
	r.e->armed.store(3);
	r.stereo = 1;
	r.in[0] = r.in[1] = r.inR[1] = 5.f;
	r.inR[0] = -2.f;
	r.e->press(CMD_REC);
	r.idle(60000);
	r.e->press(CMD_STOP);
	r.idle(60000);
	CHECK(r.clips(0).size() == 1 && r.clips(1).size() == 1);
	const TakeRef st = r.clips(0)[0].take, mono = r.clips(1)[0].take;
	auto good = [&]() {
		const Peak l = st->peaks.range(1000, 9000), rr = st->right.range(1000, 9000), both = st->range(1000, 9000);
		return st->twoPeaks() && !mono->twoPeaks() && l.hi == 16383 && l.lo == 16383 && rr.hi == -6553 && rr.lo == -6553 && both.lo == -6553 && both.hi == 16383 &&
		       mono->range(1000, 9000).hi == 16383;
	};
	CHECK(good());
	auto again = [&]() {
		std::lock_guard<std::mutex> lock(r.e->mx);
		for (const TakeRef& k : {st, mono}) {
			k->peaks.clear();
			k->right.clear();
			k->peaksReady = false;
		}
		++r.e->song.version;
	};
	again();
	r.idle(30000);
	CHECK(good());
	// written before stereo waveforms existed: computed again
	const std::string p = rec::joinPath(gFolder, st->file) + ".peaks";
	FILE* f = std::fopen(p.c_str(), "r+b");
	CHECK(f);
	if (f) {
		std::fwrite("TPK1", 1, 4, f);
		std::fclose(f);
	}
	again();
	r.idle(60000);
	const Peak l = st->peaks.range(1000, 9000);
	CHECK(st->twoPeaks() && std::abs(l.hi - 16383) <= 1 && st->right.range(1000, 9000).hi < -6500);
}

static void testSimplify() {
	Curve c;
	uint32_t s = 3;
	for (int i = 0; i <= 400; ++i)
		c.push_back(AutoPoint(i * 0.05, clampf(0.5f + 0.3f * std::sin(i * 0.02f) + noise(s) * 0.002f)));
	const std::vector<char> all;
	CHECK(curve::simplify(c, all, 0.f) == c);
	size_t last = c.size();
	for (float a : {0.1f, 0.3f, 0.6f, 1.f}) {
		const Curve o = curve::simplify(c, all, a);
		CHECK(o.size() <= last && o.size() >= 2 && ordered(o) && o.front() == c.front() && o.back() == c.back());
		last = o.size();
		float worst = 0.f;
		for (const AutoPoint& p : c)
			worst = std::max(worst, std::fabs(valueAt(o, p.t) - p.v));
		CHECK(worst <= 0.0031f + 0.3f * a * a);
	}
	CHECK(last <= 5 && curve::simplify(c, all, 0.3f).size() < 30);
	if (failures)
		std::printf("simplify: %d points -> %d (30%%), %d (100%%)\n", (int)c.size(), (int)curve::simplify(c, all, 0.3f).size(), (int)last);
	std::vector<char> some(c.size(), 0);  // only the chosen passage changes
	for (size_t i = 100; i < 200; ++i)
		some[i] = 1;
	const Curve o = curve::simplify(c, some, 0.5f);
	CHECK(o.size() < c.size() - 80 && std::equal(c.begin(), c.begin() + 101, o.begin()) && std::equal(c.end() - 202, c.end(), o.end() - 202));
	CHECK(curve::simplify(Curve(), all, 1.f).empty());
}

static void testDelay() {
	Rig r(240.0);
	r.e->recDelay[0].store(10.f);
	r.e->armed.store(3);
	r.e->press(CMD_REC);
	int64_t n = -1;
	for (int i = 0; i < 80000; ++i) {
		if (r.e->clockOut && n < 0)
			n = 0;
		r.in[0] = n >= 480 ? (float)((n - 480) % 1000) * 0.005f : 0.f;  // same ramp as track 2, 480 samples late
		r.in[1] = n >= 0 ? (float)(n % 1000) * 0.005f : 0.f;
		r.step();
		if (n >= 0)
			++n;
		if (i == 20000)
			r.e->press(CMD_STOP);
	}
	r.in[0] = r.in[1] = 0.f;
	r.e->armed.store(0);
	r.idle();
	CHECK(r.clips(0).size() == 1 && r.clips(0)[0].offset == 480 && r.clips(0)[0].length == 48000);
	CHECK(r.clips(1).size() == 1 && r.clips(1)[0].offset == 0 && r.clips(1)[0].length == 48000);
	r.e->press(CMD_PLAY);
	int64_t bad = 0, heard = 0;
	for (int i = 0; i < 47000; ++i) {
		r.step();
		if (r.e->outL[1] > 0.1f) {
			++heard;
			bad += std::fabs(r.e->outL[0] - r.e->outL[1]) > 0.006f && std::fabs(r.e->outL[0] - r.e->outL[1]) < 4.9f;
		}
	}
	CHECK(bad == 0 && heard > 30000);
	r.e->press(CMD_STOP);
	r.idle();
}

static void testMix() {
	Mixer m;
	float l[TRACKS] = {}, rr[TRACKS] = {}, ret[2][2] = {};
	auto settle = [&]() {
		for (int i = 0; i < 400; ++i) {
			m.control(48000.f);
			for (int k = 0; k < MIX_BLOCK; ++k)
				m.process(l, rr, ret, 0.f);
		}
	};
	auto near = [](float a, float b) { return std::fabs(a - b) < 1e-3f; };
	l[0] = rr[0] = 1.f;
	l[1] = 2.f;
	settle();
	CHECK(near(m.out[0], 3.f) && near(m.out[1], 1.f) && m.send[0][0] == 0.f);
	m.strip[1].mute = true;
	settle();
	CHECK(near(m.out[0], 1.f));
	m.strip[1].mute = false;
	m.strip[1].solo = true;
	settle();
	CHECK(near(m.out[0], 2.f) && near(m.out[1], 0.f));
	m.strip[1].solo = false;
	m.strip[0].pan = 1.f;
	settle();
	CHECK(near(m.out[0], 2.f) && near(m.out[1], 1.41421f));
	m.strip[0].pan = 0.f;
	m.strip[0].vol = 0.5f;
	m.strip[0].aux[0] = 0.5f;
	settle();
	CHECK(near(m.send[0][0], 0.25f) && near(m.send[1][0], 0.f));
	m.pre[0] = true;
	settle();
	CHECK(near(m.send[0][0], 0.5f));
	m.strip[0].mute = true;
	settle();
	CHECK(near(m.send[0][0], 0.f));
	ret[1][0] = 1.f;
	m.retGain[1] = 2.f;
	m.masterGain = 0.5f;
	settle();
	CHECK(near(m.out[0], (2.f + 2.f) * 0.5f));
	// no step larger than a few percent when a mute is hit
	m.strip[1].mute = true;
	float last = m.out[0], jump = 0.f;
	for (int i = 0; i < 40; ++i) {
		m.control(48000.f);
		for (int k = 0; k < MIX_BLOCK; ++k) {
			m.process(l, rr, ret, 0.f);
			jump = std::max(jump, std::fabs(m.out[0] - last));
			last = m.out[0];
		}
	}
	CHECK(jump < 0.01f);
}

// A track without a cable records the mix: what the mixer makes of the others, returns included
struct BounceRig : Rig {
	Mixer m;
	std::vector<float> echo[2];
	size_t at = 0;
	int64_t pos = -1;  // samples since the start, -1 = not yet
	BounceRig() : Rig(240.0) { echo[0].assign(37, 0.f), echo[1].assign(37, 0.f); }
	void go(uint32_t patched) {
		if (at % MIX_BLOCK == 0)
			m.control((float)SR);
		e->process(in, inR, stereo, patched);
		if (e->clockOut && pos < 0)
			pos = 0;
		else if (pos >= 0)
			++pos;
		const float ret[2][2] = {{echo[0][at % 37], echo[1][at % 37]}, {0.f, 0.f}};  // an effect: 37 samples late
		m.process(e->outL, e->outR, ret, e->clickOut);
		e->setMix(m.bus[0], m.bus[1]);
		for (int c = 0; c < 2; ++c)
			echo[c][at % 37] = m.send[0][c] * 0.7f;
		if (++at % 64 == 0)
			e->service();
	}
	void rest(uint32_t patched) {
		for (int i = 0; i < 6000; ++i)
			go(patched);
		pos = -1;
	}
};
static void testBounce() {
	BounceRig r;
	auto source = [&](int64_t n) {
		for (int t = 0; t < 3; ++t) {
			r.in[t] = n < 0 ? 0.f : 2.f * (float)std::sin(2 * PI * (110.0 + 70 * t) * (double)n / SR);
			r.inR[t] = n < 0 ? 0.f : 1.5f * (float)std::sin(2 * PI * (150.0 + 90 * t) * (double)n / SR);
		}
	};
	// three tracks, all patched
	r.e->armed.store(7);
	r.e->press(CMD_REC);
	for (int i = 0; i < 110000; ++i) {
		source(r.pos < 0 ? -1 : r.pos + 1);
		r.go(0xff);
		if (r.pos == 60000)
			r.e->press(CMD_STOP);
	}
	source(-1);
	r.rest(0xff);
	CHECK(r.clips(0).size() == 1 && r.clips(2).size() == 1 && r.clips(0)[0].length == 96000);
	// the first two, soloed, with volume, pan, effect and MASTER; the metronome is on
	r.m.strip[0].solo = r.m.strip[1].solo = true;
	r.m.strip[0].vol = 0.5f;
	r.m.strip[1].pan = -0.6f;
	r.m.strip[1].aux[0] = 0.8f;
	r.m.masterGain = 0.25f;
	r.e->click.store(true);
	r.e->armed.store(1u << 4);
	std::vector<float> want[2];
	int64_t monitored = 0;
	bool clicked = false;
	auto bounce = [&](int64_t stopAt) {
		want[0].clear();
		want[1].clear();
		r.rest(7);
		r.e->press(CMD_REC);
		bool stopped = false;
		for (int i = 0; i < 160000; ++i) {
			r.go(7);
			if (r.pos >= 0) {
				want[0].push_back(r.m.bus[0]);
				want[1].push_back(r.m.bus[1]);
			}
			monitored += r.e->recMaskA.load() == 1u << 4 && (r.e->outL[4] != 0.f || r.e->outR[4] != 0.f);
			clicked = clicked || r.e->clickOut > 0.5f;
			if (r.pos >= stopAt && !stopped) {
				stopped = true;
				r.e->press(CMD_STOP);
			}
		}
		r.rest(7);
	};
	auto compare = [&]() {  // the take, played alone, is the mix, to the sample
		int64_t bad = 0, heard = 0;
		r.e->armed.store(0);
		r.rest(7);
		r.e->press(CMD_PLAY);
		for (int i = 0; i < 80000; ++i) {
			r.go(7);
			if (r.pos < 500 || r.pos > 70000)
				continue;
			const float l = want[0][(size_t)r.pos], q = want[1][(size_t)r.pos];
			bad += std::fabs(r.e->outL[4] - l) > 2e-5f || std::fabs(r.e->outR[4] - q) > 2e-5f;
			heard += std::fabs(l) > 0.2f;
		}
		r.e->press(CMD_STOP);
		r.rest(7);
		CHECK(bad == 0);
		CHECK(heard > 20000);
	};
	r.go(7);
	bounce(80000);
	CHECK((r.e->fromMixA.load() & 0xff) == 0xf8);
	CHECK(clicked && monitored == 0);
	CHECK(r.clips(4).size() == 1 && r.clips(4)[0].take->channels == 2 && r.clips(4)[0].offset == 1 && r.clips(4)[0].length == 96000 && r.clips(4)[0].start == 0);
	compare();
	// again over the old take, and with that track soloed too: the old take is not in the new one
	r.e->armed.store(1u << 4);
	r.m.strip[4].solo = true;
	r.m.strip[0].vol = 0.9f;
	monitored = 0;
	bounce(80000);
	CHECK(monitored == 0 && r.clips(4).size() == 1);
	compare();
	// a cable plugged in during the take changes nothing until the next one
	r.e->armed.store(1u << 5);
	r.m.strip[4].solo = false;
	r.m.strip[5].solo = true;
	r.rest(7);
	r.e->press(CMD_REC);
	for (int i = 0; i < 120000; ++i) {
		r.in[5] = 9.f;
		r.go(r.pos > 10000 ? 0xff : 7);
		if (r.pos == 40000)
			r.e->press(CMD_STOP);
	}
	r.in[5] = 0.f;
	r.rest(0xff);
	CHECK(r.clips(5).size() == 1 && r.clips(5)[0].take->channels == 2 && r.clips(5)[0].offset == 1);
	const Peak k = r.clips(5)[0].take->range(20000, 30000);
	CHECK(k.hi > 0.2f * 32767.f && k.hi < 0.6f * 32767.f);  // 9 V if the cable were heard
}

static bool readAll(const std::string& path, rec::WavInfo& wi, std::vector<float>& out) {
	FILE* f = std::fopen(path.c_str(), "rb");
	if (!f)
		return false;
	const bool ok = rec::parseWav(f, wi) == rec::WAV_OK;
	if (ok) {
		std::vector<uint8_t> d((size_t)wi.frames * (size_t)wi.blockAlign);
		const size_t got = std::fread(d.data(), 1, d.size(), f);
		out.resize((size_t)wi.frames * 2);
		for (size_t i = 0; i < got / (size_t)wi.blockAlign; ++i)
			rec::decodeFrame(&d[i * (size_t)wi.blockAlign], wi, out[i * 2], out[i * 2 + 1]);
	}
	std::fclose(f);
	return ok;
}

static void testFiles() {
	const std::string src = rec::joinPath(gFolder, "in.wav"), dst = rec::joinPath(gFolder, "out.wav");
	// import at another rate: right length, right pitch, no alias
	for (double from : {44100.0, 48000.0, 96000.0}) {
		WavOut o;
		CHECK(o.open(src, (uint32_t)from, 2));
		const int n = (int)from * 2;
		std::vector<float> b((size_t)n * 2);
		for (int i = 0; i < n; ++i) {
			b[(size_t)i * 2] = 0.5f * (float)std::sin(2 * PI * 1000.0 * i / from);
			b[(size_t)i * 2 + 1] = from > 90000 ? 0.5f * (float)std::sin(2 * PI * 30000.0 * i / from) : 0.f;
		}
		CHECK(o.write(b.data(), (uint32_t)n) && o.close());
		std::atomic<float> progress{0.f};
		std::atomic<bool> stop{false};
		FILE* f = std::fopen(dst.c_str(), "wb");
		int ch = 0;
		int64_t frames = 0;
		CHECK(convertWav(src, f, 48000, ch, frames, progress, stop));
		rec::WavInfo wi;
		std::vector<float> d;
		CHECK(readAll(dst, wi, d) && wi.sampleRate == 48000 && wi.frames == 96000 && frames == 96000 && ch == 2);
		float err = 0.f, alias = 0.f;
		for (size_t i = 200; i + 200 < d.size() / 2; ++i) {
			err = std::max(err, std::fabs(d[i * 2] - 0.5f * (float)std::sin(2 * PI * 1000.0 * (double)i / 48000.0)));
			alias = std::max(alias, std::fabs(d[i * 2 + 1]));
		}
		CHECK(err < 5e-4f && alias < 1e-3f);
	}
	std::remove(src.c_str());

	// stem = what playback gives
	Rig r(240.0);
	const std::vector<float> a = recordNoise(r, 1, 40000, 61);
	{
		std::lock_guard<std::mutex> lock(r.e->mx);
		r.e->song.move(Ids(1, r.clips(0)[0].id), 48000, 0, false);
		r.e->songChanged();
	}
	std::atomic<float> progress{0.f};
	std::atomic<bool> stop{false};
	CHECK(exportStem(r.e->song, 0, 120000, dst, progress, stop));
	rec::WavInfo wi;
	std::vector<float> d;
	CHECK(readAll(dst, wi, d) && wi.frames == 120000);
	int bad = 0;
	for (size_t i = 0; i < d.size() / 2; ++i) {
		const bool in = i > 48020 && i < 48000 + 47900;
		if (i < 48000 || i >= 96000)
			bad += d[i * 2] != 0.f;
		else if (in)
			bad += std::fabs(d[i * 2] * 10.f - a[(i - 48000) * 2 * ROWS]) > 5e-6f;  // written twice in 24 bits
	}
	CHECK(bad == 0);

	// mixdown: from bar 1 to the end, then the tail; not with a loop
	r.e->loopOn.store(true);
	r.idle();
	std::remove(dst.c_str());
	CHECK(r.e->startMix(dst));
	int64_t tail = 0;
	for (int i = 0; i < 400000 && (i < 1000 || r.e->mixingA.load()); ++i) {
		r.step();
		const bool over = r.e->posA.load() > 96000;
		tail += over;
		r.e->pushMix(over && tail < 30000 ? 1.f : r.e->outL[0], r.e->outR[0]);  // a reverb of 30000 samples
	}
	r.idle();
	CHECK(r.e->message.load() == MSG_MIX_DONE && r.state() == TR_STOPPED);
	CHECK(readAll(dst, wi, d) && wi.frames > 96000 + 30000 + 47000 && wi.frames < 96000 + 30000 + 49000);
	bad = 0;
	for (size_t i = 48100; i < 95900; ++i)
		bad += std::fabs(d[i * 2] * 10.f - a[(i - 48000) * 2 * ROWS]) > 5e-6f;
	CHECK(bad == 0);
	std::remove(dst.c_str());
}

// ------------------------------------------------------------------ joining and leaving a recording
// The same signal goes to every track (later on some, as through a sound card): wherever two tracks have
// a clip, they must hold the same samples.
struct PunchRig : Rig {
	uint32_t seed = 77;
	std::vector<float> past = std::vector<float>(48000, 0.f);
	int64_t k = 0;
	PunchRig(double bpm) : Rig(bpm) { stereo = 0; }
	void run(int n) {
		for (int i = 0; i < n; ++i, ++k) {
			past[(size_t)(k % 48000)] = noise(seed);
			for (int t = 0; t < ROWS; ++t) {
				const int64_t d = (int64_t)(e->recDelay[t].load() * 0.001 * SR + 0.5);
				in[t] = inR[t] = k >= d ? past[(size_t)((k - d) % 48000)] : 0.f;
			}
			step();
		}
	}
	std::vector<float> render(int t, int64_t n) {
		std::vector<float> v((size_t)n * 2, 0.f);
		ClipReader rd;
		renderClips(rd, clips(t), e->song.folder, SR, 0, (uint32_t)n, v.data(), nullptr);
		return v;
	}
	// compares track t with track 0, away from the edges of its clips
	int64_t wrong(int t) {
		const int64_t n = e->song.length();
		const std::vector<float> a = render(0, n), b = render(t, n);
		int64_t bad = 0;
		for (const Clip& c : clips(t))
			for (int64_t i = c.start + 200; i < c.end() - 200; ++i)
				bad += std::fabs(a[(size_t)i * 2] - b[(size_t)i * 2]) > 1e-6f;
		return bad;
	}
};

static void testArm() {
	{
		PunchRig r(240.0);  // 48000 samples per bar
		r.e->armed.store(1);
		r.e->press(CMD_REC);
		r.run(60000);  // in bar 2
		CHECK(r.e->recMaskA.load() == 1 && r.e->recOnA.load());
		r.e->armed.store(3);
		r.run(200);
		CHECK(r.e->recMaskA.load() == 1 && r.e->punchMaskA.load() == 2);  // waits for the bar
		CHECK(std::fabs(r.e->outL[1] - r.in[1]) < 1e-6f && r.in[1] != 0.f);  // but is heard: no clip there
		r.e->armed.store(1);
		r.run(50000);
		CHECK(r.e->recMaskA.load() == 1 && !r.e->punchMaskA.load());  // changed its mind
		r.e->armed.store(3);
		r.run(48000);
		CHECK(r.e->recMaskA.load() == 3);
		r.e->armed.store(2);
		r.run(100);
		CHECK(r.e->recMaskA.load() == 3 && r.e->punchMaskA.load() == 1);
		CHECK(r.e->outL[0] == r.in[0]);  // still heard: it is still being recorded
		r.run(48000);
		CHECK(r.e->recMaskA.load() == 2 && r.clips(0).size() == 1);  // its clip is there, the other goes on
		r.e->armed.store(0);
		r.run(60000);
		CHECK(!r.e->recMaskA.load() && r.e->recOnA.load() && r.state() == TR_ROLL);  // REC stays ready
		r.e->armed.store(1);
		r.run(100000);
		CHECK(r.e->recMaskA.load() == 1);
		r.e->press(CMD_STOP);
		r.e->armed.store(5);  // too late for this one
		r.run(60000);
		CHECK(r.state() == TR_STOPPED && !r.e->recOnA.load());
		CHECK(r.clips(0).size() == 2 && r.clips(1).size() == 1 && r.clips(2).empty());
		for (int t = 0; t < 2; ++t)
			for (const Clip& c : r.clips(t))
				CHECK(c.start % 48000 == 0 && c.end() % 48000 == 0);
		CHECK(r.e->recorded.size() == 3);  // one undo per take
		r.e->armed.store(1);
		r.e->press(CMD_REC);
		r.run(30000);
		r.e->armed.store(0);
		r.run(40000);
		r.e->press(CMD_STOP);  // no track left in it: at once
		r.run(300);
		CHECK(r.state() == TR_STOPPED);
		r.run(3000);
	}
	// anything at any time
	const char* const names[] = {"4 bars", "bar", "beat", "16th", "off"};
	for (int mode = 0; mode < 5; ++mode) {
		PunchRig r(mode == 0 ? 300.0 : 173.21);
		const Grid g(SR, mode == 0 ? 300.0 : 173.21, 4);
		std::mt19937 rnd(100 + mode);
		r.e->snap.store(mode);
		r.e->recDelay[2].store(12.f);
		r.e->recDelay[3].store(90.f);
		uint32_t arm = 1;  // track 1 stays: the others are compared with it
		r.e->armed.store(arm);
		r.e->press(CMD_REC);
		r.run(5000);
		for (int i = 0; i < 60; ++i) {
			arm ^= 2u << (rnd() % 7);
			r.e->armed.store(arm);
			r.run((int)(rnd() % (mode < 2 ? 60000 : 16000)));
		}
		r.e->press(CMD_STOP);
		r.run(200000);
		CHECK(r.state() == TR_STOPPED && r.e->lostRec.load() == 0 && r.clips(0).size() == 1);
		size_t n = 0;
		int64_t bad = 0, off = 0;
		for (int t = 1; t < ROWS; ++t) {
			n += r.clips(t).size();
			bad += r.wrong(t);
			for (const Clip& c : r.clips(t))
				for (int64_t p : {c.start, c.end()}) {
					const int64_t beat = g.nextLine(p, 1);
					if (mode < 3)
						off += g.line(beat, 1) != p || (mode == 1 && beat % 4) || (mode == 0 && p != r.clips(0)[0].end() && beat % 16);
					else if (mode == 3)
						off += g.line(g.nextLine(p, 4), 4) != p;
				}
		}
		std::printf("arm, snap %s: %d takes, %d wrong samples, %d edges off the grid\n", names[mode], (int)n, (int)bad, (int)off);
		CHECK(n > (mode == 0 ? 5u : 15u) && bad == 0 && off == 0);
	}
}

static void testGainHome() {
	Rig r(240.0);
	recordNoise(r, 1, 90000, 5);
	const std::vector<Clip> v = r.clips(0);
	CHECK(v.size() == 1);
	ClipReader rd;
	std::vector<float> a(20000, 0.f), b(20000, 0.f);
	renderClips(rd, v, r.e->song.folder, SR, 0, 10000, a.data(), nullptr);
	std::vector<Clip> w = v;
	w[0].gain = 0.5f;
	renderClips(rd, w, r.e->song.folder, SR, 0, 10000, b.data(), nullptr);
	bool same = true;
	for (size_t i = 0; i < a.size(); ++i)
		same = same && std::fabs(b[i] - a[i] * 0.5f) < 1e-7f;
	CHECK(same && !(w[0] == v[0]));
	Song& s = r.e->song;  // the halves of a split go on without a fade, unless their volumes differ
	s.split(s.tracks[0].clips[0].id, 24000);
	CHECK(s.tracks[0].clips[0].continuedBy(s.tracks[0].clips[1]));
	s.tracks[0].clips[1].gain = 0.5f;
	CHECK(!s.tracks[0].clips[0].continuedBy(s.tracks[0].clips[1]));

	// STOP when stopped: beginning of the song, or of the loop
	const Grid g(SR, 240.0, 4);
	r.e->requestSeek(g.bar(6));
	r.idle(1000);
	r.e->press(CMD_PLAY);
	r.idle(20000);
	r.e->press(CMD_STOP);
	r.idle(1000);
	CHECK(r.state() == TR_STOPPED && r.e->posA.load() == g.bar(6));
	r.e->press(CMD_STOP);
	r.idle(1000);
	CHECK(r.e->posA.load() == 0);
	r.e->loopFrom.store(3 * 16);
	r.e->loopTo.store(5 * 16);
	r.e->loopOn.store(true);
	r.idle(1000);
	r.e->press(CMD_STOP);
	r.idle(1000);
	CHECK(r.e->posA.load() == g.bar(3));
	r.e->press(CMD_PLAY);
	r.idle(20000);
	CHECK(r.state() == TR_ROLL);
	r.e->press(CMD_STOP);  // two quick presses
	r.idle(20);
	r.e->press(CMD_STOP);
	r.idle(1000);
	CHECK(r.state() == TR_STOPPED && r.e->posA.load() == g.bar(3));
}

// ------------------------------------------------------------------ automation
static bool ordered(const Curve& c) {
	for (size_t i = 0; i + 1 < c.size(); ++i)
		if (c[i].t > c[i + 1].t)
			return false;
	return true;
}

static void testCurves() {
	Curve c{{4, 0.2f}, {8, 0.6f}, {8, 0.9f}, {12, 0.1f}};
	CHECK(valueAt(c, 0) == 0.2f && std::fabs(valueAt(c, 6) - 0.4f) < 1e-6f && valueAt(c, 99) == 0.1f);
	CHECK(curve::at(c, 8, false, false) == 0.6f && curve::at(c, 8, false, true) == 0.9f);
	const Curve m{{0, 0.f}, {4, 1.f}, {8, 0.f}};
	CHECK(curve::at(m, 3.9, true) == 0.f && curve::at(m, 4, true) == 1.f && curve::at(m, 4, true, false) == 0.f && curve::at(m, 9, true) == 0.f);

	// random edits: nothing moves outside [a, b], what is put inside is there
	std::mt19937 rnd(3);
	auto u = [&]() { return (float)(rnd() % 1001) / 1000.f; };
	int64_t bad = 0;
	for (int k = 0; k < 3000; ++k) {
		const bool mute = k % 3 == 0;
		Curve a;
		const int n = (int)(rnd() % 8);
		double t = 0.0;
		for (int i = 0; i < n; ++i) {
			a.push_back(AutoPoint(t, mute ? (float)(i & 1) : u()));
			t += (mute ? 1 : 0) + rnd() % 5;
		}
		const float manual = mute ? (float)(rnd() & 1) : u();
		const double x = rnd() % 16, y = x + 1 + rnd() % 8;
		Curve seg;
		if (mute || rnd() % 4) {
			seg.push_back(AutoPoint(x, mute ? (float)(rnd() & 1) : u()));
			if (mute)
				seg.push_back(AutoPoint((x + y) / 2, 1.f - seg[0].v));
			else
				seg.push_back(AutoPoint(y, u()));
		}
		const Curve b = curve::replace(a, x, y, seg, mute, manual);
		bad += !ordered(b);
		for (double q = 0.013; q < 40; q += 0.217) {
			const float was = curve::at(a, q, mute, true, manual), is = curve::at(b, q, mute, true, manual);
			if (q < x - 1e-6 || q > y + 1e-6)
				bad += std::fabs(was - is) > 1e-4f;
			else if (!seg.empty())
				bad += std::fabs(is - curve::at(seg, q, mute)) > 1e-4f;
		}
		// cut and put back: the same curve
		if (!a.empty()) {
			const AutoSeg s = curve::extract(a, x, y, mute);
			const Curve d = curve::replace(a, x, y, curve::shifted(s.c, x), mute, manual);
			for (double q = 0.013; q < 40; q += 0.217)
				bad += std::fabs(curve::at(a, q, mute) - curve::at(d, q, mute, true, manual)) > 1e-4f;
		}
	}
	CHECK(bad == 0);

	// thinning: within 0.5 %, few points
	Curve g;
	for (int i = 0; i < 4000; ++i)
		g.push_back(AutoPoint(i * 0.001, 0.5f + 0.4f * std::sin(i * 0.004f)));
	const Curve th = curve::thin(g, 0.005f);
	float worst = 0.f;
	for (const AutoPoint& p : g)
		worst = std::max(worst, std::fabs(valueAt(th, p.t) - p.v));
	std::printf("curves: %d points thinned to %d, worst error %.4f\n", (int)g.size(), (int)th.size(), worst);
	CHECK(worst <= 0.0051f && th.size() < 80);

	// clips take their automation along; the rest does not move
	for (int round = 0; round < 300; ++round) {
		Song s;
		s.beat = 1000.0;
		TakeRef k = std::make_shared<Take>();
		k->frames = 100000;
		for (int t = 0; t < 3; ++t) {
			for (int p = 0; p < AUTOS; ++p) {
				s.manual[t][p] = p == AUTO_MUTE ? 0.f : u();
				double at = 0.0;
				if (rnd() % 3)
					for (int i = 0; i < 6; ++i, at += 1 + rnd() % 5)
						s.tracks[t].autos[p].push_back(AutoPoint(at, p == AUTO_MUTE ? (float)(i & 1) : u()));
			}
			for (int i = 0; i < 2; ++i) {
				Clip cl;
				cl.take = k;
				cl.start = i * 8000;
				cl.length = 4000;
				s.place(t, cl);
			}
		}
		const Song was = s;
		const int from = (int)(rnd() % 3), dTrack = (int)(rnd() % 3) - from;
		const bool copy = rnd() & 1;
		const uint32_t id = s.tracks[from].clips[1].id;
		const int64_t dt = ((int64_t)(rnd() % 20) - 4) * 1000;
		s.move(Ids(1, id), dt, dTrack, copy);
		const double a0 = 8.0, a1 = 12.0, b0 = 8.0 + dt / 1000.0, b1 = b0 + 4.0;
		for (int t = 0; t < 3; ++t)
			for (int p = 0; p < AUTOS; ++p)
				for (double q = 0.05; q < 40; q += 0.31) {
					const Curve& src = was.tracks[from].autos[p];
					const float is = curve::at(s.tracks[t].autos[p], q, p == AUTO_MUTE, true, s.manual[t][p]);
					if (t == from + dTrack && q > b0 && q < b1 && !src.empty())
						bad += std::fabs(is - curve::at(src, q - b0 + a0, p == AUTO_MUTE)) > 1e-4f;
					else if (!(t == from && !copy && q > a0 && q < a1))
						bad += std::fabs(is - curve::at(was.tracks[t].autos[p], q, p == AUTO_MUTE, true, s.manual[t][p])) > 1e-4f;
				}
	}
	CHECK(bad == 0);
}

// A knob, as Rack and its GUI would present it to the engine every 32 samples
struct AutoRig : Rig {
	AutoInput a[TRACKS][AUTOS];
	float o[TRACKS][AUTOS] = {};
	bool write = false;
	int64_t clicks = 0;
	float last = 0.f, jump = 0.f;
	std::function<void()> each;  // before every step of the knobs
	AutoRig() : Rig(120.0) {
		for (int t = 0; t < TRACKS; ++t)
			for (int p = 0; p < 4; ++p)
				a[t][p].param = 0.7f;
		run(320);
	}
	void run(int n) {
		for (int i = 0; i < n; ++i) {
			if (i % 32 == 0) {
				if (each)
					each();
				e->runAutos(a, o, write, 32);
				jump = std::max(jump, std::fabs(o[0][0] - last));
				last = o[0][0];
			}
			step();
		}
	}
	double beat() { return e->posA.load() / 24000.0; }
	const Curve& c(int t, int p) { return e->song.tracks[t].autos[p]; }
	void set(int t, int p, const Curve& v) {
		e->song.tracks[t].autos[p] = v;
		++e->song.version;
		run(640);
	}
};

// Cost of reading all the curves, 200 points each, in % of one core at 48 kHz
static void autoCost(int tracks) {
	std::unique_ptr<AutoSet> s(new AutoSet);
	std::unique_ptr<AutoPlayer> p(new AutoPlayer);
	for (auto& t : s->c)
		for (Curve& c : t)
			for (int i = 0; i < 200; ++i)
				c.push_back(AutoPoint(i, (float)(i & 1)));
	static AutoInput in[TRACKS][AUTOS];
	static float out[TRACKS][AUTOS];
	AutoPlayer::Clock k;
	k.roll = true;
	k.step = 32 / 24000.0;
	k.seconds = 32 / 48000.0;
	const auto t0 = std::chrono::steady_clock::now();
	for (int i = 0; i < 150000; ++i, k.beat += k.step)  // 100 s of music
		p->run(*s, k, in, out, tracks);
	const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
	std::printf("automation: %.3f %% of a core for %d curves\n", ms / 1000.0, tracks * AUTOS);
	CHECK(ms / 1000.0 < 0.5 * tracks / ROWS);
}

static void testAutomation() {
	autoCost(ROWS);
	autoCost(TRACKS);
	{  // reading: exact all along, also stopped, after a jump, in a loop
		AutoRig r;
		CHECK(r.o[0][0] == 0.7f);
		const Curve c{{1, 0.f}, {3, 1.f}, {5, 0.5f}};
		r.set(0, AUTO_VOL, c);
		CHECK(r.o[0][0] == 0.f && r.o[1][0] == 0.7f);
		r.e->requestSeek(48000);
		r.run(640);
		CHECK(std::fabs(r.o[0][0] - 0.5f) < 1e-4f);
		r.e->requestSeek(0);
		r.e->loopFrom.store(0 * 16);
		r.e->loopTo.store(1 * 16);
		r.e->loopOn.store(true);
		r.run(3200);
		r.e->press(CMD_PLAY);
		float worst = 0.f;
		int64_t seen = 0;
		r.each = [&]() {
			worst = std::max(worst, std::fabs(r.o[0][0] - valueAt(c, r.beat())));
			++seen;
		};
		r.run(300000);
		std::printf("automation: read within %.4f\n", worst);
		CHECK(worst < 0.002f && seen > 9000 && r.a[0][0].param == 0.7f);
	}
	{  // mouse, no curve yet: written, the last value stays; one undo
		AutoRig r;
		r.write = true;
		r.e->press(CMD_PLAY);
		r.run(24000 * 2);
		r.a[0][0].held = true;
		std::vector<std::pair<double, float>> heard;
		r.each = [&]() {
			if (r.a[0][0].held && r.a[0][0].param > 0.2f)
				r.a[0][0].param -= 0.0005f;
			heard.push_back(std::make_pair(r.beat(), r.o[0][0]));
		};
		r.jump = 0.f;
		r.run(24000 * 2);
		r.a[0][0].held = false;
		r.run(32);
		r.a[0][0].param = 0.7f;  // the GUI puts the knob back where it was
		++r.a[0][0].moves;
		r.run(24000);
		CHECK(r.jump < 0.002f);  // no jump at the release either
		const Curve c = r.c(0, 0);
		CHECK(!c.empty() && c.size() < 8 && r.e->recorded.size() == 1);
		CHECK(std::fabs(valueAt(c, 1.0) - 0.7f) < 1e-4f && std::fabs(valueAt(c, 50) - 0.2f) < 2e-3f && std::fabs(r.o[0][0] - 0.2f) < 2e-3f);
		float worst = 0.f;
		for (size_t i = 1; i < heard.size(); ++i)
			worst = std::max(worst, std::fabs(heard[i].second - valueAt(c, heard[i].first)));
		std::printf("automation: written with %d points, within %.4f of what was heard\n", (int)c.size(), worst);
		CHECK(worst < 0.009f);
		r.e->song.restore(r.e->recorded[0].before);  // undo while playing: the knob decides again
		r.run(3200);
		CHECK(r.c(0, 0).empty() && r.o[0][0] == 0.7f);
	}
	{  // MIDI-Map rewrites the knob all the time: nothing without a movement, no jump at the first one
		AutoRig r;
		r.set(0, AUTO_VOL, Curve{{0, 0.3f}, {4, 0.3f}, {40, 0.9f}});
		r.write = true;
		r.e->press(CMD_PLAY);
		float cc = 0.7f;
		r.each = [&]() { r.a[0][0].param = cc; };
		r.run(24000 * 2);
		CHECK(r.e->recorded.empty() && std::fabs(r.o[0][0] - 0.3f) < 1e-4f);
		r.jump = 0.f;
		int k = 0;
		r.each = [&]() {
			if (++k <= 300)
				cc = 0.7f + 0.001f * k;  // up to the end of the knob
			r.a[0][0].param = std::min(1.f, cc);
		};
		r.run(300 * 32 + 320);
		CHECK(r.jump < 0.004f && r.o[0][0] == 1.f);  // both reach the end together
		r.run(30000);  // more than 0.5 s later: over, the old curve is back
		CHECK(r.e->recorded.size() == 1 && r.o[0][0] < 0.35f);
		const Curve c = r.c(0, 0);
		CHECK(std::fabs(valueAt(c, 1.9) - 0.3f) < 1e-3f && std::fabs(valueAt(c, 2.5) - 1.f) < 6e-3f && std::fabs(valueAt(c, 22) - 0.6f) < 1e-3f);
		// AUTO off: heard, not written
		r.write = false;
		r.each = nullptr;
		r.a[0][0].param = 0.2f;
		r.run(640);
		CHECK(r.o[0][0] < 0.3f);
		r.run(40000);
		CHECK(r.e->recorded.size() == 1 && r.c(0, 0) == c && std::fabs(r.o[0][0] - valueAt(c, r.beat())) < 2e-3f);
		// until STOP
		r.write = true;
		r.e->autos.untilStop.store(true);
		r.a[0][0].param = 0.5f;
		r.run(100000);
		CHECK(r.e->recorded.size() == 1);
		r.e->press(CMD_STOP);
		r.run(4000);
		CHECK(r.e->recorded.size() == 2);
	}
	{  // a gesture across the end of the loop is written in two parts
		AutoRig r;
		r.e->loopFrom.store(0 * 16);
		r.e->loopTo.store(1 * 16);
		r.e->loopOn.store(true);
		r.run(3200);
		r.write = true;
		r.e->press(CMD_PLAY);
		r.run(24000 * 3);
		r.a[2][1].held = true;
		r.each = [&]() { r.a[2][1].param = std::max(0.f, r.a[2][1].param - 0.0003f); };
		r.run(24000 * 2);
		r.each = nullptr;
		r.a[2][1].held = false;
		r.run(3200);
		const Curve c = r.c(2, 1);
		CHECK(r.e->recorded.size() == 2 && ordered(c));
		CHECK(valueAt(c, 0.0) < 0.52f && valueAt(c, 0.9) < 0.3f && std::fabs(valueAt(c, 2.0) - 0.7f) < 1e-3f && curve::at(c, 4.0, false, false) < 0.5f);
	}
	{  // mute: each press writes a change, up to the next one already there
		AutoRig r;
		r.set(1, AUTO_MUTE, Curve{{0, 0.f}, {8, 1.f}, {12, 0.f}});
		r.write = true;
		r.e->press(CMD_PLAY);
		r.run(24000 * 2);
		++r.a[1][AUTO_MUTE].presses;
		r.run(64);
		CHECK(r.o[1][AUTO_MUTE] == 1.f);
		r.run(24000);
		++r.a[1][AUTO_MUTE].presses;
		r.run(24000);
		CHECK(r.o[1][AUTO_MUTE] == 0.f && r.e->recorded.size() == 2);
		const Curve c = r.c(1, AUTO_MUTE);
		CHECK(c.size() == 5 && curve::at(c, 2.5, true) == 1.f && curve::at(c, 5, true) == 0.f && curve::at(c, 9, true) == 1.f && curve::at(c, 13, true) == 0.f);
		r.write = false;  // AUTO off: until the curve changes
		++r.a[1][AUTO_MUTE].presses;
		r.run(24000);
		CHECK(r.o[1][AUTO_MUTE] == 1.f && r.c(1, AUTO_MUTE) == c);
		r.run(24000 * 8);
		CHECK(r.o[1][AUTO_MUTE] == 0.f);
	}
}

// ------------------------------------------------------------------ pitch
static double sineAt(const Audio& a, double hz, double rate) {  // level of one frequency, away from the ends
	const int64_t A = a.size() / 6, B = a.size() - A;
	double c = 0, s = 0, g = 0;
	for (int64_t i = A; i < B; ++i) {
		const double w = 0.5 - 0.5 * std::cos(2 * PI * (double)(i - A) / (double)(B - A));
		c += w * a.ch[0][(size_t)i] * std::cos(2 * PI * hz * (double)i / rate);
		s += w * a.ch[0][(size_t)i] * std::sin(2 * PI * hz * (double)i / rate);
		g += w;
	}
	return 2 * std::hypot(c, s) / g;
}
static void testPitch() {
	const double rate = 48000;
	Audio sine, hits;
	sine.resize(2, 96000);
	hits.resize(1, 96000);
	for (int i = 0; i < 96000; ++i) {
		sine.ch[0][(size_t)i] = 0.3f * (float)std::sin(2 * PI * 220.0 * i / rate);
		sine.ch[1][(size_t)i] = 0.5f * sine.ch[0][(size_t)i];
	}
	for (int k = 0; k < 7; ++k)
		for (int i = 0; i < 6000; ++i)
			hits.ch[0][(size_t)(6000 + k * 12000 + i)] = 0.5f * (float)(std::exp(-i / 900.0) * std::cos(0.04 * i));
	for (int mode = 0; mode < PITCH_MODES; ++mode)
		for (double st : {-12.0, -4.5, 7.0, 12.0}) {
			const double r = pitchRatio(st);
			const Audio y = transpose(sine, rate, st, mode);
			CHECK(y.size() == (mode == PITCH_TAPE ? (int64_t)std::floor(96000 / r + 0.5) : 96000) && y.ch.size() == 2);
			CHECK(std::fabs(sineAt(y, 220.0 * r, rate) - 0.3) < 0.01);
			float image = 0.f;
			for (int64_t i = 0; i < y.size(); ++i)
				image = std::max(image, std::fabs(y.ch[1][(size_t)i] - 0.5f * y.ch[0][(size_t)i]));
			CHECK(image < 1e-4f);
			if (mode != PITCH_BALANCED && mode != PITCH_HITS)
				continue;
			const Audio h = transpose(hits, rate, st, mode);
			int late = 0;
			for (int k = 0; k < 7; ++k) {
				int i = 6000 + k * 12000 - 1500;
				while (i < 95999 && std::fabs(h.ch[0][(size_t)i]) < 0.2f)
					++i;
				late = std::max(late, std::abs(i - (6000 + k * 12000)));
			}
			CHECK(late < 96);  // 2 ms
		}

	{  // clips: what they play stays the same, whatever the order of the changes
		Song s;
		TakeRef src = std::make_shared<Take>();
		src->frames = 1000000;
		auto made = [&](int64_t from, int64_t to, float st, int mode) {
			TakeRef k = std::make_shared<Take>();
			k->frames = (int64_t)std::floor((double)(to - from) / pitchSpeed(st, mode) + 0.5);
			return k;
		};
		Clip c;
		c.take = src;
		c.start = 5000;
		c.offset = 300000;
		c.length = 100000;
		const uint32_t id = s.place(0, c);
		s.transpose(id, made(200000, 500000, 5.f, PITCH_BALANCED), 200000, 5.f, PITCH_BALANCED);
		const Clip a = *s.find(id);
		CHECK(a.offset == 100000 && a.length == 100000 && a.origin == src && a.start == 5000);
		s.trim(id, true, 15000);  // 10000 further
		s.split(id, 55000);
		CHECK(s.tracks[0].clips.size() == 2 && s.tracks[0].clips[1].origin == src);
		s.transpose(id, made(200000, 500000, -12.f, PITCH_TAPE), 200000, -12.f, PITCH_TAPE);
		CHECK(s.find(id)->offset == 220000 && s.find(id)->length == 40000);  // twice as long, but the next clip is there
		s.remove(Ids(1, s.tracks[0].clips[1].id));
		s.transpose(id, made(200000, 500000, 12.f, PITCH_TAPE), 200000, 12.f, PITCH_TAPE);
		CHECK(s.find(id)->offset == 55000 && s.find(id)->length == 10000);
		s.transpose(id, nullptr, 0, 0.f, PITCH_TAPE);
		const Clip b = *s.find(id);
		CHECK(b.take == src && !b.origin && b.offset == 310000 && b.length == 20000 && b.pitch == 0.f);
	}
	{  // from a file, a part only; stopped on request
		const std::string src = rec::joinPath(gFolder, "p_in.wav"), dst = rec::joinPath(gFolder, "p_out.wav");
		WavOut w;
		CHECK(w.open(src, 48000, 1));
		std::vector<float> d(96000 * 2);
		for (size_t i = 0; i < 96000; ++i)
			d[i * 2] = d[i * 2 + 1] = sine.ch[0][i];
		w.write(d.data(), 96000);
		w.close();
		std::atomic<float> progress{0.f};
		std::atomic<bool> stop{false};
		int ch = 0;
		int64_t frames = 0;
		CHECK(renderPitch(src, 24000, 200000, 7.f, PITCH_BALANCED, std::fopen(dst.c_str(), "wb"), ch, frames, progress, stop) && ch == 1 && frames == 72000);
		rec::WavInfo wi;
		CHECK(readAll(dst, wi, d) && wi.frames == 72000 && wi.channels == 1 && progress.load() > 0.8f);
		stop.store(true);
		CHECK(!renderPitch(src, 0, 96000, 7.f, PITCH_BALANCED, std::fopen(dst.c_str(), "wb"), ch, frames, progress, stop));
		CHECK(!renderPitch(rec::joinPath(gFolder, "absent.wav"), 0, 10, 7.f, PITCH_HITS, std::fopen(dst.c_str(), "wb"), ch, frames, progress, stop));
		std::remove(src.c_str());
		std::remove(dst.c_str());
	}
}

// ------------------------------------------------------------------ real threads
static int soak(double minutes, double speed, int groups) {
	typedef std::chrono::steady_clock Clk;
	Rig r(124.0);
	uint32_t what = 0xff;  // tracks recorded: the rows, and the 8 tracks of the rows that hold a group
	for (int g = 0; g < groups; ++g) {
		std::lock_guard<std::mutex> lock(r.e->mx);
		CHECK(r.e->song.makeGroup(g));
		r.e->songChanged();
		what = (what & ~(1u << g)) | 0xffu << firstOf(g);
	}
	r.stereo = what;
	r.idle();
	r.diskEvery = 0;
	std::atomic<bool> run{true};
	std::thread disk([&]() {
		while (run.load())
			if (!r.e->service())
				std::this_thread::sleep_for(std::chrono::milliseconds(2));
	});
	const int64_t total = (int64_t)(minutes * 60 * SR);
	double busy = 0;
	auto pass = [&](bool recording) {
		int64_t bad = 0;
		r.e->armed.store(recording ? what : 0);
		r.e->press(recording ? CMD_REC : CMD_PLAY);
		const Clk::time_point t0 = Clk::now();
		int64_t p = 0, k = 0;
		while (p < total) {
			const Clk::time_point b0 = Clk::now();
			for (int i = 0; i < 256; ++i) {
				for (int t = 0; t < TRACKS; ++t) {  // a ramp that tells position and track
					r.in[t] = recording ? (float)((p * 7 + t * 1000) % 20000) * 0.0009f - 9.f : 0.f;
					r.inR[t] = -r.in[t];
				}
				r.e->process(r.in, r.inR, what, what);
				const bool rolling = p > 0 || r.e->clockOut;
				if (rolling && !recording && p > 100 && p < total - 100)  // outside the fades
					for (int t = 0; t < TRACKS; ++t)
						if (what >> t & 1)
							bad += std::fabs(r.e->outL[t] - ((float)((p * 7 + t * 1000) % 20000) * 0.0009f - 9.f)) > 1e-5f;
				if (rolling)
					++p;
			}
			busy += std::chrono::duration<double>(Clk::now() - b0).count();
			++k;
			std::this_thread::sleep_until(t0 + std::chrono::duration_cast<Clk::duration>(std::chrono::duration<double>(k * 256 / SR / speed)));
		}
		r.e->press(CMD_STOP);
		if (recording)
			r.e->press(CMD_STOP);
		for (int i = 0; i < 400; ++i) {
			for (int j = 0; j < 256; ++j)
				r.e->process(r.in, r.inR, what, what);
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		std::printf("%s: %.0f s, lost rec %u, lost play %u, wrong %lld\n", recording ? "record" : "play",
		            std::chrono::duration<double>(Clk::now() - t0).count(), r.e->lostRec.load(), r.e->lostPlay.load(), (long long)bad);
		return bad;
	};
	int64_t bad = pass(true);
	bad += pass(false);
	run.store(false);
	disk.join();
	std::printf("audio thread: %.2f %% of real time (tests included)\n", 100.0 * busy / (2 * minutes * 60));
	return bad || r.e->lostRec.load() || r.e->lostPlay.load() ? 1 : 0;
}

// Pattern markers: PATTERN output, 2 ms before the clock of the marker, like RESET
static void testPatterns() {
	Song s;
	s.setMark(32, 2);
	s.setMark(0, 1);
	s.setMark(64, 12);
	CHECK(s.marks.size() == 3 && s.marks[0] == Mark(0, 1) && s.marks[1] == Mark(32, 2) && s.marks[2] == Mark(64, 8));
	CHECK(s.markAt(31)->pattern == 1 && s.markAt(32)->pattern == 2 && s.markAt(999)->pattern == 8);
	const Snapshot before = s.snapshot();
	s.moveMark(0, 48);
	CHECK(!s.markAt(10) && s.marks.size() == 3 && s.marks[1] == Mark(48, 1));
	CHECK(!before.same(s.snapshot()) && before.sameClips(s.snapshot()));
	s.moveMark(48, 32);  // onto another one: replaces it
	CHECK(s.marks.size() == 2 && s.marks[0] == Mark(32, 1));
	s.moveMark(33, 5);
	s.removeMark(33);
	CHECK(s.marks.size() == 2);
	s.restore(before);
	CHECK(s.marks.size() == 3 && s.marks[0].at == 0);

	for (bool reset : {false, true}) {
		Rig r(127.3);
		Grid g(SR, 127.3, 4);
		auto mark = [&](int at, int p) {
			std::lock_guard<std::mutex> lock(r.e->mx);
			r.e->song.setMark(at, p);
		};
		CHECK(r.e->patternOut == 0);
		mark(4, 1);
		mark(9, 5);
		mark(16, 2);
		r.idle();
		CHECK(r.e->patternOut == 0);  // nothing before the first
		// (sixteenth where it is heard, pattern) for each change while it rolls
		int64_t from = -1;
		std::vector<std::pair<int64_t, int>> seen;
		int last = 0;
		auto run = [&](int64_t n) {
			for (int64_t i = 0; i < n; ++i) {
				r.step();
				if (from < 0 && r.e->clockOut)
					from = i;
				if (r.e->patternOut != last)
					seen.push_back(std::make_pair(i, last = r.e->patternOut));
			}
		};
		r.e->press(CMD_PLAY);
		run(g.line(20, 4));
		CHECK(seen.size() == 3);
		const int at[3] = {4, 9, 16}, pat[3] = {1, 5, 2};
		for (size_t i = 0; i < seen.size() && i < 3; ++i)
			CHECK(seen[i].second == pat[i] && seen[i].first + 96 - from == g.line(at[i], 4));
		// a pause changes nothing; a jump gives what is in force there
		r.e->press(CMD_PLAY);
		r.idle(6000);
		CHECK(r.state() == TR_STOPPED && r.e->patternOut == 2);
		r.e->requestSeek(g.line(10, 4));
		r.idle();
		CHECK(r.e->patternOut == 5);
		r.e->requestSeek(g.line(16, 4));  // exactly there
		r.idle();
		CHECK(r.e->patternOut == 2);
		r.e->requestSeek(0);
		r.idle();
		CHECK(r.e->patternOut == 0);
		// loop 4..18: back to P1 when it turns, 2 ms before
		r.e->loopFrom.store(4);
		r.e->loopTo.store(18);
		r.e->loopOn.store(true);
		r.e->loopReset.store(reset);
		r.e->requestSeek(g.line(4, 4));
		r.idle();
		CHECK(r.e->patternOut == 1);
		seen.clear();
		from = -1;
		last = 1;
		r.e->press(CMD_PLAY);
		run(g.line(18, 4) * 2);
		const int64_t len = g.line(18, 4) - g.line(4, 4);
		CHECK(seen.size() >= 6);
		for (size_t i = 0; i < seen.size() && i < 6; ++i) {
			const int64_t turn = (int64_t)(i / 3) * len - g.line(4, 4);
			const int a[3] = {9, 16, 18}, p[3] = {5, 2, 1};
			CHECK(seen[i].second == p[i % 3] && seen[i].first + 96 - from == turn + g.line(a[i % 3], 4));
		}
		// moved while it plays, then the tempo: a marker keeps its place in bars
		r.e->press(CMD_STOP);
		r.idle(6000);
		r.e->loopOn.store(false);
		r.e->wantBpm.store(90.f);
		r.e->requestSeek(0);
		r.idle();
		g = Grid(SR, 90.0, 4);
		seen.clear();
		from = -1;
		last = 0;
		r.e->press(CMD_PLAY);
		run(g.line(2, 4));
		mark(4, 7);
		int64_t n = 0;
		while (r.e->patternOut != 7 && n < 200000) {
			r.step();
			++n;
		}
		CHECK(std::llabs(r.e->posA.load() + 96 - g.line(4, 4)) <= 32);
	}
}

// Rows that hold 8 tracks
// Editing in a closed group: the clips of its eight tracks as one
static void testBlocks() {
	typedef Song::Span P;
	auto take = [](int64_t frames) {
		TakeRef k = std::make_shared<Take>();
		k->frames = frames;
		return k;
	};
	auto put = [](Song& s, int t, const TakeRef& k, int64_t start, int64_t length, int64_t offset) {
		Clip c;
		c.take = k;
		c.start = start;
		c.length = length;
		c.offset = offset;
		return s.place(t, c);
	};
	const TakeRef k = take(100000);
	const int A = firstOf(0), B = firstOf(1);
	// A 10000-20000, C 10000-18000, H 12000-20000, then a second block 20000-30000 on A and B
	auto song = [&]() {
		Song s;
		s.beat = 1000.0;
		s.makeGroup(2);
		s.makeGroup(5);
		put(s, A, k, 10000, 10000, 5000);
		put(s, A + 2, k, 10000, 8000, 1000);
		put(s, A + 7, k, 12000, 8000, 5000);
		put(s, A, k, 20000, 10000, 40000);
		put(s, A + 1, k, 20000, 10000, 40000);
		return s;
	};
	const P one(10000, 20000), two(20000, 30000);
	auto at = [](const Song& s, int t) {
		std::vector<P> v;
		for (const Clip& c : s.tracks[t].clips)
			v.push_back(P(c.start, c.end()));
		return v;
	};
	typedef std::vector<P> V;
	{  // selection
		Song s = song();
		const Ids first = s.blockIds(0, one);
		CHECK(first.size() == 3 && s.blockIds(0, two).size() == 2 && s.blocks(0) == (V{one, two}));
		CHECK(s.wholeBlocks(0, first) == V{one} && s.wholeBlocks(0, Ids{first[0], first[1]}).empty());
		CHECK(s.byBlocks(Ids{first[1]}, true).size() == 3 && s.byBlocks(Ids{first[1]}, false).empty() && s.byBlocks(first, false).size() == 3);
		const uint32_t n = put(s, 0, k, 0, 100, 0);
		CHECK(s.byBlocks(Ids{n, first[0]}, false) == Ids{n} && s.byBlocks(Ids{n, first[0]}, true).size() == 4);
		const std::vector<Placed> v = s.get(first, true, true);
		CHECK(v.size() == 4 && v[0].block() && v[0].track == 2 && v[0].clip.start == 10000 && v[0].clip.length == 10000 && !v[1].block());
		CHECK(s.get(first, true).size() == 3 && s.get(Ids{first[0]}, true, true).size() == 1);
	}
	{  // moved: the gaps between tracks stay; what is covered goes, on every track
		Song s = song();
		std::vector<Placed> v = s.get(s.blockIds(0, one), true, true);
		const Snapshot before = s.snapshot();
		s.move(v, v, 15000, false);
		CHECK(at(s, A) == (V{P(20000, 25000), P(25000, 35000)}) && at(s, A + 2) == V{P(25000, 33000)} && at(s, A + 7) == V{P(27000, 35000)});
		CHECK(at(s, A + 1) == V{P(20000, 25000)});  // cut by the block, though it has nothing on B
		s.restore(before);
		CHECK(s.snapshot().same(before) && s.blocks(0) == (V{one, two}));
		// copied to another group: A on A, C on C
		std::vector<Placed> w = v;
		for (Placed& p : w)
			p.track = p.block() ? 5 : p.track - A + B;
		const Ids ids = s.move(v, w, 1000, true);
		CHECK(ids.size() == 3 && s.blocks(0) == (V{one, two}) && s.blocks(1) == V{P(11000, 21000)});
		CHECK(at(s, B + 2) == V{P(11000, 19000)} && at(s, B + 7) == V{P(13000, 21000)} && s.wholeBlocks(1, ids).size() == 1);
		w[0].track = 1;  // a normal row: nothing is cleared there
		put(s, 1, k, 0, 50000, 0);
		s.paste(std::vector<Placed>(1, w[0]), 0);
		CHECK(at(s, 1) == V{P(0, 50000)});
	}
	{  // automation: that of the row and that of the tracks
		for (bool follow : {true, false}) {
			Song s = song();
			s.follow = follow;
			s.tracks[2].autos[AUTO_VOL] = Curve{AutoPoint(10.0, 0.2f), AutoPoint(20.0, 0.8f)};
			s.tracks[A + 2].autos[AUTO_PAN] = Curve{AutoPoint(10.0, 0.1f), AutoPoint(18.0, 0.9f)};
			const std::vector<Placed> v = s.get(s.blockIds(0, one), true, true);
			s.move(v, v, 30000, false);
			const double by = follow ? 30.0 : 0.0;
			CHECK(std::fabs(curve::at(s.tracks[2].autos[AUTO_VOL], 15.0 + by, false) - 0.5f) < 1e-4f);
			CHECK(std::fabs(curve::at(s.tracks[A + 2].autos[AUTO_PAN], 14.0 + by, false) - 0.5f) < 1e-4f);
		}
	}
	{  // edges
		Song s = song();
		s.trimBlock(0, one, true, 13000);  // inwards: all of them, on the same audio
		CHECK(at(s, A)[0] == P(13000, 20000) && at(s, A + 2) == V{P(13000, 18000)} && at(s, A + 7) == V{P(13000, 20000)});
		CHECK(s.tracks[A].clips[0].offset == 8000 && s.tracks[A + 7].clips[0].offset == 6000);
		s = song();
		s.trimBlock(0, one, false, 11000);  // the clip of H starts later: it goes
		CHECK(s.blocks(0)[0] == P(10000, 11000) && s.tracks[A + 7].clips.empty() && at(s, A)[1] == two);
		s = song();
		s.trimBlock(0, one, true, 4000);  // outwards: C has 1000 samples more only, H does not reach the edge
		CHECK(at(s, A)[0] == P(5000, 20000) && at(s, A + 2) == V{P(9000, 18000)} && at(s, A + 7) == V{P(12000, 20000)});
		s = song();
		s.trimBlock(0, one, false, 24000);  // over the next block: B is cut too, C stays
		CHECK(at(s, A) == (V{P(10000, 24000), P(24000, 30000)}) && at(s, A + 1) == V{P(24000, 30000)} && at(s, A + 7) == V{P(12000, 24000)} && at(s, A + 2) == V{P(10000, 18000)});
		s = song();
		s.trimBlock(0, one, true, 90000);
		CHECK(s.blocks(0)[0] == P(19999, 20000));  // never nothing
		s = song();
		s.trimBlock(0, two, true, 15000);  // to the left, over the first one
		CHECK(s.blocks(0) == (V{P(10000, 15000), P(15000, 30000)}) && at(s, A + 2) == V{P(10000, 15000)});
	}
	{  // fades: the clips at the edge only
		Song s = song();
		s.fadeBlock(0, one, true, 9000);
		CHECK(s.tracks[A].clips[0].fadeIn == 9000 && s.tracks[A + 2].clips[0].fadeIn == 8000 && s.tracks[A + 7].clips[0].fadeIn == 0);
		s.fadeBlock(0, one, false, 3000);
		CHECK(s.tracks[A].clips[0].fadeOut == 3000 && s.tracks[A].clips[0].fadeIn == 7000 && s.tracks[A + 2].clips[0].fadeOut == 0 && s.tracks[A + 7].clips[0].fadeOut == 3000);
		CHECK(s.blockClip(0, one).fadeIn == 8000 && s.blockClip(0, one).fadeOut == 3000 && s.blockClip(0, two).fadeIn == 0);
	}
	{  // cut in two, two blocks
		Song s = song();
		for (uint32_t id : s.blockIds(0, one))
			s.split(id, 15000);
		CHECK(s.blocks(0) == (V{P(10000, 15000), P(15000, 20000), two}) && s.blockIds(0, P(15000, 20000)).size() == 3);
	}
	{  // many random gestures: nothing overlaps, everything stays within its recording
		uint32_t seed = 7;
		auto rnd = [&](int64_t n) { return (int64_t)((seed = seed * 1664525u + 1013904223u) >> 8) % n; };
		Song s = song();
		int bad = 0;
		for (int i = 0; i < 20000; ++i) {
			const int g = (int)rnd(2);
			const std::vector<P> v = s.blocks(g);
			if (v.empty() || v.size() > 12) {
				s = song();
				continue;
			}
			const P b = v[(size_t)rnd((int64_t)v.size())];
			const int64_t x = rnd(60000);
			switch (rnd(4)) {
				case 0: s.trimBlock(g, b, rnd(2) != 0, x); break;
				case 1: s.fadeBlock(g, b, rnd(2) != 0, x); break;
				case 2:
					for (uint32_t id : s.blockIds(g, b))
						s.split(id, x);
					break;
				default: {
					std::vector<Placed> from = s.get(s.blockIds(g, b), true, true), to = from;
					const int h = (int)rnd(2);
					for (Placed& p : to)
						p.track = p.block() ? s.rowOfGroup(h) : p.track - firstOf(g) + firstOf(h);
					const bool copy = rnd(2) != 0;
					const Ids ids = s.move(from, to, x - b.first, copy);
					bad += s.byBlocks(ids, false).size() != ids.size();
				}
			}
			for (int t = 0; t < TRACKS; ++t) {
				int64_t last = 0;
				for (const Clip& c : s.tracks[t].clips) {
					bad += c.start < last || c.length < 1 || c.offset < 0 || c.offset + c.length > c.take->frames || c.fadeIn + c.fadeOut > c.length;
					last = c.end();
				}
			}
		}
		CHECK(bad == 0);
	}
}
static void testBundles() {
	{  // the song alone
		Song s;
		CHECK(TRACKS == 32 && firstOf(2) == 24 && groupOfTrack(23) == 1 && groupOfTrack(7) == -1);
		CHECK(s.makeGroup(2) && s.makeGroup(5) && !s.makeGroup(5) && s.makeGroup(0) && !s.makeGroup(1));
		CHECK(s.groupAt[2] == 0 && s.groupAt[5] == 1 && s.rowOf(firstOf(1) + 7) == 5 && s.rowOf(3) == 3);
		CHECK(!s.used(2) && s.used(1) && s.used(firstOf(0)) && s.label(firstOf(0) + 2) == "TRACK 3_C");
		Clip c;
		c.take = std::make_shared<Take>();
		c.take->frames = 100000;
		c.length = 1000;
		s.place(firstOf(1), c);
		c.start = 500;
		c.length = 1500;
		s.place(firstOf(1) + 3, c);
		c.start = 2000;  // end to end with the longest: another block
		s.place(firstOf(1), c);
		c.start = 9000;
		s.place(firstOf(1) + 7, c);
		typedef std::pair<int64_t, int64_t> P;
		CHECK(s.blocks(1) == (std::vector<P>{P(0, 2000), P(2000, 3500), P(9000, 10500)}));
		CHECK(s.blocks(0).empty() && s.length() == 10500 && !s.empty());
		CHECK(!s.dropGroup(5) && s.dropGroup(2) && s.used(2) && s.freeGroup() == 0);
		Placed p;  // nothing lands in a row that holds a group
		p.track = 5;
		p.clip = c;
		CHECK(s.paste(std::vector<Placed>(1, p), 0).empty() && s.tracks[5].clips.empty());
		// undo: clips that come back find their row
		const Snapshot full = s.snapshot();
		s.removeClips();
		const Snapshot none = s.snapshot();
		CHECK(s.dropGroup(5) && s.makeGroup(6) && s.groupAt[6] == 0 && s.dropGroup(6));
		CHECK(s.dropGroup(0) && s.makeGroup(4) && s.makeGroup(6) && s.groupAt[6] == 1);
		s.restore(full);
		CHECK(s.groupAt[5] == 1 && s.groupAt[6] == -1 && s.groupAt[4] == 0 && s.blocks(1).size() == 3);
		s.restore(none);
		CHECK(s.groupAt[5] == 1 && s.blocks(1).empty());
	}
	testBlocks();
	{  // three groups and five tracks, some of them silent, recorded then read back to the sample
		Rig r;
		{
			std::lock_guard<std::mutex> lock(r.e->mx);
			for (int row : {1, 4, 6})
				CHECK(r.e->song.makeGroup(row));
			r.e->song.tracks[4].name = "SEQFM";
			r.e->songChanged();
		}
		r.idle();
		const uint32_t rows = 0xffu & ~(1u << 1 | 1u << 4 | 1u << 6), quiet = 1u << firstOf(0) | 1u << (firstOf(1) + 5), all = 0xffffff00u | rows;
		r.stereo = 0xffffffffu;
		r.e->armed.store(0xffffffffu);
		uint32_t seed = 5;
		std::vector<float> sent;
		const int64_t N = 150000;
		auto play = [&](bool rec, uint32_t what) {  // what: tracks compared
			int64_t bad = 0, i = 0;
			while (i < N) {
				const bool roll = i > 0;
				for (int t = 0; t < TRACKS; ++t) {
					r.in[t] = rec && !(quiet >> t & 1) ? noise(seed) : 0.f;
					r.inR[t] = rec && !(quiet >> t & 1) ? noise(seed) : 0.0004f * rec;
				}
				r.e->process(r.in, r.inR, r.stereo, all);
				if (++r.n % 64 == 0)
					r.e->service();
				if (!roll && !r.e->clockOut)
					continue;
				for (int t = 0; t < TRACKS; ++t) {
					if (rec) {
						sent.push_back(r.in[t]);
						sent.push_back(quiet >> t & 1 ? 0.f : r.inR[t]);
					} else if (i > 200 && i < N - 200 && (what >> t & 1)) {
						bad += std::fabs(r.e->outL[t] - sent[(size_t)(i * 2 * TRACKS + t * 2)]) > 3e-6f || std::fabs(r.e->outR[t] - sent[(size_t)(i * 2 * TRACKS + t * 2 + 1)]) > 3e-6f;
					}
				}
				++i;
			}
			r.e->press(CMD_STOP);
			r.e->press(CMD_STOP);
			std::fill(r.in, r.in + TRACKS, 0.f);
			std::fill(r.inR, r.inR + TRACKS, 0.f);
			r.idle(40000);
			return bad;
		};
		r.e->press(CMD_REC);
		play(true, 0);
		CHECK(r.e->lostRec.load() == 0 && r.e->song.rate == 48000);
		int clips = 0;
		for (int t = 0; t < TRACKS; ++t) {
			clips += (int)r.clips(t).size();
			CHECK(r.clips(t).size() == (size_t)((all & ~quiet) >> t & 1));
		}
		CHECK(clips == 27);
		const std::string file = r.clips(firstOf(1) + 2)[0].take->file;
		CHECK(file.find("_SEQFM_C.wav") == 3 && r.clips(firstOf(1) + 2)[0].name == "SEQFM C " + file.substr(0, 3));
		int silent = 0;  // the files of the silent tracks are gone
		for (int n = 1; n < 60; ++n)
			for (const char* name : {"TRACK_2_A", "SEQFM_F"}) {
				char b[64];
				std::snprintf(b, sizeof(b), "%03d_%s.wav", n, name);
				if (FILE* f = std::fopen(rec::joinPath(gFolder, b).c_str(), "rb")) {
					++silent;
					std::fclose(f);
				}
			}
		CHECK(silent == 0);
		CHECK(r.e->recorded.size() == 1);
		r.e->armed.store(0);
		r.e->press(CMD_PLAY);
		CHECK(play(false, all) == 0 && r.e->lostPlay.load() == 0);
		// one group alone, silent all along: what it had there goes, the other tracks stay
		r.e->armed.store(0xffu << firstOf(2));
		r.e->press(CMD_REC);
		const uint32_t serial = r.e->messageSerial.load();
		for (int i = 0; i < 60000; ++i)
			r.step();
		r.e->press(CMD_STOP);
		r.e->press(CMD_STOP);
		r.idle(40000);
		CHECK(r.e->messageSerial.load() == serial + 1 && r.e->message.load() == MSG_SILENT);
		for (int t = firstOf(2); t < TRACKS; ++t)
			CHECK(r.clips(t).size() == 1 && r.clips(t)[0].start > 50000);
		CHECK(r.clips(0)[0].start == 0 && r.e->recorded.size() == 2);
		r.e->song.restore(r.e->recorded[1].before);  // undone
		r.e->songChanged();
		r.idle();
		r.e->armed.store(0);
		r.e->press(CMD_PLAY);
		CHECK(play(false, all) == 0 && r.e->lostPlay.load() == 0);
	}
	{  // a group made while the song plays: nothing is lost, and it can record at once
		Rig r;
		r.e->armed.store(1);
		r.e->press(CMD_REC);
		for (int i = 0; i < 100000; ++i) {
			r.in[0] = 1.f;
			r.step();
		}
		r.e->press(CMD_STOP);
		r.e->press(CMD_STOP);
		r.idle(30000);
		r.in[0] = 0.f;
		r.e->armed.store(0);
		r.e->press(CMD_PLAY);
		for (int i = 0; i < 20000; ++i)
			r.step();
		{
			std::lock_guard<std::mutex> lock(r.e->mx);
			CHECK(r.e->song.makeGroup(3));
			r.e->songChanged();
		}
		r.e->monitor[3].store(MON_ALWAYS);
		r.in[firstOf(0) + 1] = 2.f;
		float out = 0.f;
		for (int i = 0; i < 20000; ++i) {
			r.step();
			out = r.e->outL[firstOf(0) + 1];
		}
		CHECK(r.e->lostPlay.load() == 0 && std::fabs(out - 2.f) < 1e-3f && std::fabs(r.e->outL[0] - 1.f) < 1e-3f && r.e->outL[3] == 0.f);
		r.e->armed.store(0xffu << firstOf(0));
		r.e->press(CMD_REC);
		for (int i = 0; i < 120000; ++i)
			r.step();
		r.e->press(CMD_STOP);
		r.e->press(CMD_STOP);
		r.idle(30000);
		CHECK(r.clips(firstOf(0) + 1).size() == 1 && r.clips(firstOf(0)).empty() && r.clips(3).empty());
	}
	{  // the mixer: tracks, then row
		Mixer m;
		m.group[2] = 1;
		const int a = firstOf(1), b = a + 1;
		m.strip[a].vol = 0.5f;
		m.strip[b].aux[0] = 0.5f;
		m.strip[2].vol = 0.5f;
		m.strip[2].aux[1] = 1.f;
		float ret[2][2] = {};
		auto run = [&](float& bus, float& row, float& s1, float& s2) {
			for (int i = 0; i < 9600; ++i) {
				float l[TRACKS] = {}, rr[TRACKS] = {};
				l[a] = rr[a] = 2.f;
				l[b] = rr[b] = 4.f;
				l[0] = rr[0] = 1.f;
				if (i % MIX_BLOCK == 0)
					m.control(48000.f, i == 0);
				m.sum(l, rr);
				m.process(l, rr, ret, 0.f);
				row = l[2];
				bus = m.out[0];
				s1 = m.send[0][0];
				s2 = m.send[1][0];
			}
		};
		float bus, row, s1, s2;
		auto is = [&](float x, float y, float z, float w) {
			run(bus, row, s1, s2);
			return std::fabs(bus - x) < 1e-3f && std::fabs(row - y) < 1e-3f && std::fabs(s1 - z) < 1e-3f && std::fabs(s2 - w) < 1e-3f;
		};
		CHECK(is(3.5f, 5.f, 1.f, 2.5f));   // 2 x 0.5 + 4 = 5; the send of b: 4 x 0.5, then x 0.5 with the row
		m.pre[0] = true;
		CHECK(is(3.5f, 5.f, 2.f, 2.5f));
		m.strip[a].solo = true;            // among the 8 only
		CHECK(is(1.5f, 1.f, 0.f, 0.5f));
		m.strip[a].solo = false;
		m.strip[2].mute = true;
		CHECK(is(1.f, 5.f, 0.f, 0.f));
		m.strip[2].mute = false;
		m.strip[0].solo = true;            // another row: the group is silent, its sends too
		CHECK(is(1.f, 5.f, 0.f, 0.f));
		m.strip[0].solo = false;
		m.strip[2].solo = true;
		CHECK(is(2.5f, 5.f, 2.f, 2.5f));
	}
}

// Knobs and buttons of the rows, that follow the open group
static void testView() {
	{
		RowKnob k;
		k.start(0.7f, 0);
		CHECK(!k.step(0.3f, false, 0, false, nullptr) && !k.loose && k.value(0.3f) == 0.3f);  // a plain knob
		// a group opens: nothing moves until the knob does, and the row keeps its value
		float track = 0.8f;
		for (int i = 0; i < 10; ++i)  // MIDI-Map writes the same value over and over
			CHECK(!k.step(0.3f, false, 0, false, &track));
		CHECK(track == 0.8f && !k.loose);
		CHECK(k.step(0.4f, false, 0, false, &track));
		CHECK(std::fabs(track - (0.8f + 0.1f * 0.2f / 0.7f)) < 1e-5f && k.loose && k.value(0.4f) == 0.3f);
		float was = track;
		for (float p = 0.41f; p < 1.f; p += 0.01f) {  // no jump, and both reach the end together
			k.step(p, false, 0, false, &track);
			CHECK(track >= was && track - was < 0.012f);
			was = track;
		}
		k.step(1.f, false, 0, false, &track);
		CHECK(track == 1.f && k.value(1.f) == 0.3f);
		// another group: its track starts from where it is
		float other = 0.5f;
		CHECK(!k.step(1.f, false, 0, false, &other) && other == 0.5f);
		k.step(0.5f, false, 0, false, &other);
		CHECK(std::fabs(other - 0.25f) < 1e-5f && k.value(0.5f) == 0.3f);
		// closed: same rule for the row, then the two are one again
		CHECK(!k.step(0.5f, false, 0, false, nullptr) && k.value(0.5f) == 0.3f);
		k.step(0.25f, false, 0, false, nullptr);
		CHECK(std::fabs(k.value(0.25f) - 0.15f) < 1e-5f && k.loose);
		k.step(0.f, false, 0, false, nullptr);
		CHECK(!k.loose && k.value(0.f) == 0.f);
	}
	{  // the mouse on a row whose knob is elsewhere: put where the value is, dragged, put back
		RowKnob k;
		k.start(0.9f, 0);
		k.keep(0.2f);
		k.step(0.2f, false, 1, false, nullptr);  // moved by the GUI
		CHECK(k.loose && k.kept == 0.2f);
		for (float p = 0.21f; p < 0.6f; p += 0.01f) {
			k.step(p, false, 1, true, nullptr);
			CHECK(std::fabs(k.kept - p) < 1e-3f && k.loose);
		}
		const float end = k.kept;
		k.step(0.9f, false, 2, false, nullptr);
		CHECK(k.value(0.9f) == end);
		k.step(0.9f, true, 2, false, nullptr);
		CHECK(k.value(0.9f) == end);
	}
	{
		RowButton b;
		CHECK(!b.on(false) && b.step(true, false) && b.on(true));
		CHECK(!b.step(true, true) && b.step(false, true) && b.on(false));  // pressed for a track: the row stays on
		CHECK(b.step(true, false) && !b.on(true));                        // pressed for the row: off
		b.set(true, true);
		CHECK(b.on(true) && !b.flip);
	}
	{  // the player, with 32 tracks: a curve of the group and one of its track, a gesture on a track
		AutoSet s;
		std::unique_ptr<AutoPlayer> pl(new AutoPlayer);
		s.c[2][AUTO_VOL] = Curve{{0, 0.2f}, {4, 0.2f}};
		s.c[firstOf(1) + 5][AUTO_VOL] = Curve{{0, 0.6f}, {4, 0.6f}};
		static AutoInput in[TRACKS][AUTOS];
		static float out[TRACKS][AUTOS];
		AutoPlayer::Clock k;
		k.roll = k.write = true;
		k.step = k.seconds = 0.001;
		for (int i = 0; i < 100; ++i, k.beat += k.step)
			pl->run(s, k, in, out);
		CHECK(out[2][AUTO_VOL] == 0.2f && out[firstOf(1) + 5][AUTO_VOL] == 0.6f && out[firstOf(2) + 7][AUTO_VOL] == 0.f);
		for (int i = 0; i < 100; ++i, k.beat += k.step) {
			in[firstOf(2) + 7][AUTO_PAN].param = i * 0.005f;
			pl->run(s, k, in, out);
		}
		CHECK(pl->writing(firstOf(2) + 7, AUTO_PAN) && !pl->writing(2, AUTO_PAN) && std::fabs(out[firstOf(2) + 7][AUTO_PAN] - 0.495f) < 1e-3f);
		AutoEvent e;
		bool ok = false;
		while (pl->events.pop(e))
			ok = e.track == firstOf(2) + 7;
		CHECK(ok);
	}
}

int main(int argc, char** argv) {
	if (argc > 1 && std::string(argv[1]) == "soak") {
		if (argc > 4)
			gFolder = argv[4];
		return soak(argc > 2 ? std::atof(argv[2]) : 10.0, argc > 3 ? std::atof(argv[3]) : 8.0, argc > 5 ? std::min(3, std::atoi(argv[5])) : 0);
	}
	// ./tape8_test [-d folder] [group...]: several groups may run at the same time, each in its own folder
	const struct { const char* name; void (*run)(); } groups[] = {
	    {"grid", testGrid}, {"place", testPlace}, {"trip", testRoundTrip}, {"overdub", testOverdub}, {"clock", testClock},
	    {"stop", testStop}, {"punch", testPunch}, {"slow", testSlowDisk}, {"errors", testErrors}, {"tempo", testTempo},
	    {"monitor", testMonitor}, {"edit", testEdit}, {"live", testLiveEdit}, {"loop", testLoop}, {"delay", testDelay},
	    {"mix", testMix}, {"files", testFiles}, {"arm", testArm}, {"gain", testGainHome}, {"curves", testCurves}, {"auto", testAutomation}, {"pitch", testPitch},
	    {"fine", testLoopFine}, {"group", testGroup}, {"loud", testLoudness}, {"channels", testChannels}, {"simplify", testSimplify}, {"bounce", testBounce},
	    {"patterns", testPatterns}, {"bundles", testBundles}, {"view", testView}};
	int first = 1;
	if (argc > 2 && std::string(argv[1]) == "-d") {
		gFolder = argv[2];
		first = 3;
	}
	for (const auto& g : groups) {
		bool run = first >= argc;
		for (int a = first; a < argc; ++a)
			run = run || std::string(argv[a]) == g.name;
		if (run)
			g.run();
	}
	std::printf(failures ? "%d failure(s)\n" : "all tests passed\n", failures);
	return failures ? 1 : 0;
}
