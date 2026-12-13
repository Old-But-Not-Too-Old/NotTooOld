// Tests for src/RecorderEngine.hpp (outside Rack).
//   g++ -std=c++11 -O2 -I src tests/Recorder_test.cpp -o recorder_test && ./recorder_test
//   ./recorder_test render <out.wav> [seconds=5] [bits=24] [volts=8] [limit=1]
//      writes a sine sweep through the same path as the module (5 V = -3 dBFS, limiter)
#include "RecorderEngine.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

static int failures = 0;
#define CHECK(c)                                                         \
	do {                                                                 \
		if (!(c)) {                                                      \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c);     \
			++failures;                                                  \
		}                                                                \
	} while (0)

static std::string tmpPath(const char* name) {
	const char* t = std::getenv("TMP");
	if (!t) t = std::getenv("TEMP");
	if (!t) t = "/tmp";
	return rec::joinPath(t, name);
}

// Writes a file the way the module does (header, blocks, periodic size patch, final patch).
static bool writeTestFile(const std::string& path, int bits, uint32_t sr, uint32_t frames, float volts, bool limit,
                          float* maxAbs = nullptr) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) return false;
	uint8_t h[rec::WAV_HEADER_BYTES];
	rec::makeWavHeader(h, sr, bits, 0);
	std::fwrite(h, 1, sizeof(h), f);
	rec::Limiter lim;
	lim.setSampleRate((float)sr);
	rec::PcmEncoder enc;
	uint32_t data = 0;
	float mx = 0.f;
	std::vector<uint8_t> buf(16);
	for (uint32_t i = 0; i < frames; ++i) {
		const float ph = 2.f * 3.14159265f * 440.f * (float)i / (float)sr;
		float l = rec::voltsToSample(volts * std::sin(ph), 1.f);
		float r = rec::voltsToSample(volts * 0.5f * std::sin(ph * 1.5f), 1.f);
		if (limit)
			lim.process(l, r, rec::LIMIT_CEIL);
		else {
			l = l > 1.f ? 1.f : (l < -1.f ? -1.f : l);
			r = r > 1.f ? 1.f : (r < -1.f ? -1.f : r);
		}
		mx = std::max(mx, std::max(std::fabs(l), std::fabs(r)));
		int n = enc.encode(l, bits, &buf[0]);
		n += enc.encode(r, bits, &buf[n]);
		std::fwrite(&buf[0], 1, n, f);
		data += n;
		if (i % 48000 == 47999)
			rec::patchWavSizes(f, data);
	}
	rec::patchWavSizes(f, data);
	std::fclose(f);
	if (maxAbs) *maxAbs = mx;
	return true;
}

static void testRing() {
	rec::StereoRing ring;
	ring.init(8);
	CHECK(ring.capacity() == 8);
	for (int i = 0; i < 8; ++i) CHECK(ring.push((float)i, (float)-i));
	CHECK(!ring.push(9.f, 9.f));
	float l = 0.f, r = 0.f;
	for (int i = 0; i < 8; ++i) {
		CHECK(ring.pop(l, r));
		CHECK(l == (float)i && r == (float)-i);
	}
	CHECK(!ring.pop(l, r));
	// wrap-around + discard
	for (int k = 0; k < 100; ++k) {
		ring.push(1.f, 2.f);
		ring.push(3.f, 4.f);
		ring.discard();
		CHECK(ring.size() == 0);
	}
	// threaded: producer / consumer keep order
	rec::StereoRing big;
	big.init(1 << 10);
	const int N = 2000000;
	std::thread prod([&]() {
		for (int i = 0; i < N;) if (big.push((float)i, 0.f)) ++i;
	});
	int expect = 0;
	bool ordered = true;
	while (expect < N) {
		float a, b;
		if (big.pop(a, b)) {
			if (a != (float)expect) ordered = false;
			++expect;
		}
	}
	prod.join();
	CHECK(ordered);
}

static void testLimiter() {
	rec::Limiter lim;
	lim.setSampleRate(48000.f);
	float mx = 0.f, minG = 1.f;
	for (int i = 0; i < 48000; ++i) {
		float l = 3.f * std::sin(2.f * 3.14159265f * 100.f * i / 48000.f), r = 0.2f;
		minG = std::min(minG, lim.process(l, r, rec::LIMIT_CEIL));
		mx = std::max(mx, std::max(std::fabs(l), std::fabs(r)));
	}
	CHECK(mx <= rec::LIMIT_CEIL + 1e-6f);
	CHECK(minG < 0.4f);
	// quiet signal passes unchanged (after the look-ahead delay)
	lim.reset();
	float out[2000];
	for (int i = 0; i < 2000; ++i) {
		float l = 0.5f * std::sin(i * 0.01f), r = l;
		lim.process(l, r, rec::LIMIT_CEIL);
		out[i] = l;
	}
	CHECK(std::fabs(out[1000] - 0.5f * std::sin((1000 - lim.la) * 0.01f)) < 1e-6f);
}

static void testLevels() {
	CHECK(std::fabs(rec::gainToDb(rec::voltsToSample(5.f, 1.f)) + 3.f) < 0.01f);
	CHECK(std::fabs(rec::sampleToVolts(rec::voltsToSample(3.3f, 1.f)) - 3.3f) < 1e-5f);
	CHECK(std::fabs(rec::gainToDb(rec::LIMIT_CEIL) + 0.3f) < 0.01f);
}

static void testRoundTrip(int bits) {
	const std::string p = tmpPath(bits == 16 ? "rec_test16.wav" : "rec_test24.wav");
	CHECK(writeTestFile(p, bits, 48000, 96000, 4.f, true));
	FILE* f = std::fopen(p.c_str(), "rb");
	CHECK(f != nullptr);
	if (!f) return;
	rec::WavInfo wi;
	CHECK(rec::parseWav(f, wi) == rec::WAV_OK);
	CHECK(wi.format == 1 && wi.channels == 2 && wi.bits == bits && wi.sampleRate == 48000);
	CHECK(wi.frames == 96000);
	CHECK(wi.dataOffset == 44);
	std::fseek(f, wi.dataOffset, SEEK_SET);
	std::vector<uint8_t> b(wi.blockAlign);
	double err = 0.0;
	for (uint32_t i = 0; i < wi.frames; ++i) {
		std::fread(&b[0], 1, b.size(), f);
		float l, r;
		rec::decodeFrame(&b[0], wi, l, r);
		const float ph = 2.f * 3.14159265f * 440.f * (float)i / 48000.f;
		const float el = rec::voltsToSample(4.f * std::sin(ph), 1.f);
		if (i > 200)  // after the limiter delay
			err = std::max(err, (double)std::fabs(l - rec::voltsToSample(4.f * std::sin(2.f * 3.14159265f * 440.f * (float)(i - 72) / 48000.f), 1.f)));
		(void)el;
	}
	std::fclose(f);
	CHECK(err < (bits == 16 ? 2e-4 : 1e-5));
	std::remove(p.c_str());
}

static void putTestHeader(FILE* f, int tag, int ch, uint32_t sr, int bits, uint32_t dataBytes, bool extraChunk) {
	uint8_t h[64];
	std::memcpy(h, "RIFF", 4);
	rec::putLE32(h + 4, 0);
	std::memcpy(h + 8, "WAVE", 4);
	std::fwrite(h, 1, 12, f);
	if (extraChunk) {  // LIST chunk with odd size (pad byte)
		std::memcpy(h, "LIST", 4);
		rec::putLE32(h + 4, 3);
		std::fwrite(h, 1, 8, f);
		std::fwrite("abc\0", 1, 4, f);
	}
	std::memcpy(h, "fmt ", 4);
	rec::putLE32(h + 4, tag == 0xFFFE ? 40 : 16);
	rec::putLE16(h + 8, (uint32_t)tag);
	rec::putLE16(h + 10, (uint32_t)ch);
	rec::putLE32(h + 12, sr);
	rec::putLE32(h + 16, sr * ch * bits / 8);
	rec::putLE16(h + 20, (uint32_t)(ch * bits / 8));
	rec::putLE16(h + 22, (uint32_t)bits);
	size_t n = 24;
	if (tag == 0xFFFE) {
		std::memset(h + 24, 0, 24);
		rec::putLE16(h + 24, 22);
		rec::putLE16(h + 26, (uint32_t)bits);
		rec::putLE16(h + 32, 3);  // sub-format: float
		n = 48;
	}
	std::fwrite(h, 1, n, f);
	std::memcpy(h, "data", 4);
	rec::putLE32(h + 4, dataBytes);
	std::fwrite(h, 1, 8, f);
}

static void testOtherFormats() {
	// mono 16-bit with a LIST chunk before fmt, data size 0 (interrupted recording)
	{
		const std::string p = tmpPath("rec_mono16.wav");
		FILE* f = std::fopen(p.c_str(), "wb");
		putTestHeader(f, 1, 1, 44100, 16, 0, true);
		for (int i = 0; i < 1000; ++i) {
			uint8_t b[8] = {0};
			rec::putLE16(b, (uint32_t)(int16_t)(i * 10));
			std::fwrite(b, 1, 2, f);
		}
		std::fclose(f);
		f = std::fopen(p.c_str(), "rb");
		rec::WavInfo wi;
		CHECK(rec::parseWav(f, wi) == rec::WAV_OK);
		CHECK(wi.channels == 1 && wi.frames == 1000 && wi.sampleRate == 44100);
		std::fseek(f, wi.dataOffset + 2 * 500, SEEK_SET);
		uint8_t b[8] = {0};
		std::fread(b, 1, 2, f);
		float l, r;
		rec::decodeFrame(b, wi, l, r);
		CHECK(std::fabs(l - 5000.f / 32768.f) < 1e-6f && l == r);
		std::fclose(f);
		std::remove(p.c_str());
	}
	// stereo float32, WAVE_FORMAT_EXTENSIBLE
	{
		const std::string p = tmpPath("rec_float.wav");
		FILE* f = std::fopen(p.c_str(), "wb");
		putTestHeader(f, 0xFFFE, 2, 96000, 32, 8 * 10, false);
		for (int i = 0; i < 10; ++i) {
			float v[2] = {0.25f, -0.5f};
			std::fwrite(v, 4, 2, f);
		}
		std::fclose(f);
		f = std::fopen(p.c_str(), "rb");
		rec::WavInfo wi;
		CHECK(rec::parseWav(f, wi) == rec::WAV_OK);
		CHECK(wi.format == 3 && wi.frames == 10 && wi.sampleRate == 96000);
		uint8_t b[8];
		std::fread(b, 1, 8, f);
		float l, r;
		rec::decodeFrame(b, wi, l, r);
		CHECK(l == 0.25f && r == -0.5f);
		std::fclose(f);
		std::remove(p.c_str());
	}
	// 24-bit negative values
	{
		rec::WavInfo wi;
		wi.format = 1;
		wi.bits = 24;
		wi.channels = 2;
		const uint8_t b[6] = {0x00, 0x00, 0x80, 0xFF, 0xFF, 0x7F};
		float l, r;
		rec::decodeFrame(b, wi, l, r);
		CHECK(l == -1.f);
		CHECK(std::fabs(r - 8388607.f / 8388608.f) < 1e-7f);
	}
	// not a wav
	{
		const std::string p = tmpPath("rec_text.wav");
		FILE* f = std::fopen(p.c_str(), "wb");
		std::fputs("hello world, not a riff file", f);
		std::fclose(f);
		f = std::fopen(p.c_str(), "rb");
		rec::WavInfo wi;
		CHECK(rec::parseWav(f, wi) == rec::WAV_NOT_RIFF);
		std::fclose(f);
		std::remove(p.c_str());
	}
}

static void testNames() {
	char n[64];
	CHECK(!rec::formatDateName((std::time_t)0, false, n, sizeof(n)));  // 1970: clock not set
	CHECK(rec::formatDateName((std::time_t)1796909600, false, n, sizeof(n)));  // 2026-12-10 13:33:20 UTC
	CHECK(std::string(n) == "2026-12-10_13-33-20");
	CHECK(!rec::formatDateName((std::time_t)60198134400LL, false, n, sizeof(n)));  // year 3877: MetaModule clock
	CHECK(rec::parseRecNumber("REC_001.wav") == 1);
	CHECK(rec::parseRecNumber("REC_042.WAV") == 42);
	CHECK(rec::parseRecNumber("REC_1000.wav") == 1000);
	CHECK(rec::parseRecNumber("REC_0007.wav") == 7);
	CHECK(rec::parseRecNumber("REC_12.wav.bak") == 0);
	CHECK(rec::parseRecNumber("REC_.wav") == 0);
	CHECK(rec::parseRecNumber("rec_001.wav") == 0);
	CHECK(rec::parseRecNumber("2026-12-10_13-33-20.wav") == 0);
	CHECK(rec::joinPath("sdc:/", "a.wav") == "sdc:/a.wav");
	CHECK(rec::joinPath("sdc:/Recordings", "a.wav") == "sdc:/Recordings/a.wav");
	CHECK(rec::baseName("sdc:/Recordings/a.wav") == "a.wav");
	CHECK(rec::dirName("C:\\x\\a.wav") == "C:\\x\\");
	rec::formatTime(3725.4, n, sizeof(n));
	CHECK(std::string(n) == "1:02:05");
	rec::formatTime(65.0, n, sizeof(n));
	CHECK(std::string(n) == "01:05");
}

int main(int argc, char** argv) {
	if (argc >= 3 && std::string(argv[1]) == "render") {
		const float secs = argc > 3 ? (float)std::atof(argv[3]) : 5.f;
		const int bits = argc > 4 ? std::atoi(argv[4]) : 24;
		const float volts = argc > 5 ? (float)std::atof(argv[5]) : 8.f;
		const bool limit = argc > 6 ? std::atoi(argv[6]) != 0 : true;
		float mx = 0.f;
		if (!writeTestFile(argv[2], bits, 48000, (uint32_t)(secs * 48000), volts, limit, &mx)) {
			std::printf("cannot write %s\n", argv[2]);
			return 1;
		}
		std::printf("wrote %s: %.1f s, %d-bit, %.1f V peak, peak %.2f dBFS\n", argv[2], secs, bits, volts,
		            rec::gainToDb(mx));
		return 0;
	}
	testRing();
	testLimiter();
	testLevels();
	testRoundTrip(16);
	testRoundTrip(24);
	testOtherFormats();
	testNames();
	std::printf(failures ? "%d FAILURE(S)\n" : "all Recorder tests passed\n", failures);
	return failures ? 1 : 0;
}
