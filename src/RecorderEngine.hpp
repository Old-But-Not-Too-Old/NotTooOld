// RecorderEngine - Rack-independent building blocks of the Recorder module:
// lock-free stereo ring buffer, look-ahead peak limiter, peak meter, WAV writer / reader,
// date-based file naming. C++11, no allocation outside init(), usable on 4ms MetaModule.
// Tested by tests/Recorder_test.cpp.
// License: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

namespace rec {

// ------------------------------------------------------------------ levels
// A 5 V peak signal (typical modular audio) is written at -3 dBFS with GAIN at 0 dB,
// so files come out at a usual "computer" level. Playback uses the inverse scale:
// a recorded file plays back at the voltage it was recorded at (GAIN aside).
static const float VOLT_REF = 5.f;
static const float REF_LEVEL = 0.70794578f;   // -3 dBFS
static const float LIMIT_CEIL = 0.96605088f;  // -0.3 dBFS
static const float GAIN_MIN_DB = -12.f, GAIN_MAX_DB = 12.f;

inline float voltsToSample(float v, float gain) { return v * (REF_LEVEL / VOLT_REF) * gain; }
inline float sampleToVolts(float s) { return s * (VOLT_REF / REF_LEVEL); }
inline float dbToGain(float db) { return std::pow(10.f, db * 0.05f); }
inline float gainToDb(float g) { return g > 1e-6f ? 20.f * std::log10(g) : -120.f; }

// ------------------------------------------------------------------ SPSC stereo ring
// One producer thread, one consumer thread. Indices run freely (uint32 wrap is fine
// because the capacity is a power of two).
struct StereoRing {
	std::vector<float> buf;
	uint32_t mask = 0;
	std::atomic<uint32_t> w{0}, r{0};

	void init(uint32_t framesPow2) {
		buf.assign((size_t)framesPow2 * 2, 0.f);
		mask = framesPow2 - 1;
		w.store(0);
		r.store(0);
	}
	uint32_t capacity() const { return mask + 1; }
	uint32_t size() const { return w.load(std::memory_order_acquire) - r.load(std::memory_order_acquire); }
	uint32_t space() const { return capacity() - size(); }

	// producer
	bool push(float l, float rr) {
		const uint32_t wi = w.load(std::memory_order_relaxed);
		if (wi - r.load(std::memory_order_acquire) >= capacity())
			return false;
		float* p = &buf[(size_t)(wi & mask) * 2];
		p[0] = l;
		p[1] = rr;
		w.store(wi + 1, std::memory_order_release);
		return true;
	}
	// consumer
	bool pop(float& l, float& rr) {
		const uint32_t ri = r.load(std::memory_order_relaxed);
		if (w.load(std::memory_order_acquire) == ri)
			return false;
		const float* p = &buf[(size_t)(ri & mask) * 2];
		l = p[0];
		rr = p[1];
		r.store(ri + 1, std::memory_order_release);
		return true;
	}
	// consumer: drop everything currently in the ring
	void discard() { r.store(w.load(std::memory_order_acquire), std::memory_order_release); }
	// only when neither side is active
	void reset() {
		w.store(0);
		r.store(0);
	}
};

// ------------------------------------------------------------------ look-ahead limiter
// Stereo-linked peak limiter. The gain needed by a peak is held for the look-ahead time
// and reached before the (delayed) peak leaves the delay line; a final clamp catches
// the residual overshoot. Latency = look-ahead (1.5 ms).
struct Limiter {
	static const int LA_MAX = 512;
	float dl[LA_MAX * 2];
	int la = 64, pos = 0, holdCnt = 0;
	float hold = 1.f, g = 1.f, att = 0.1f, rel = 0.0001f;

	Limiter() { reset(); }
	void setSampleRate(float sr) {
		la = (int)(sr * 0.0015f);
		if (la < 8) la = 8;
		if (la > LA_MAX) la = LA_MAX;
		att = 1.f - std::exp(-5.f / (float)la);
		rel = 1.f - std::exp(-1.f / (0.15f * sr));
		reset();
	}
	void reset() {
		std::memset(dl, 0, sizeof(dl));
		pos = 0;
		holdCnt = 0;
		hold = g = 1.f;
	}
	// returns the gain applied (for the gain-reduction display)
	float process(float& l, float& r, float ceil) {
		const float al = std::fabs(l), ar = std::fabs(r);
		const float pk = al > ar ? al : ar;
		const float req = pk > ceil ? ceil / pk : 1.f;
		if (req <= hold || holdCnt <= 0) {
			hold = req;
			holdCnt = la;
		} else {
			--holdCnt;
		}
		g += (hold - g) * (hold < g ? att : rel);
		float* p = &dl[pos * 2];
		const float dL = p[0], dR = p[1];
		p[0] = l;
		p[1] = r;
		if (++pos >= la) pos = 0;
		l = clampAbs(dL * g, ceil);
		r = clampAbs(dR * g, ceil);
		return g;
	}
	static float clampAbs(float x, float c) { return x > c ? c : (x < -c ? -c : x); }
};

// ------------------------------------------------------------------ peak meter
// Fed with the peak of each control block; falls at ~20 dB/s, with a 1.5 s peak hold.
struct PeakMeter {
	float level = 0.f, peak = 0.f;
	int holdLeft = 0;
	float decay = 0.99f;
	int holdBlocks = 1000;

	void setRate(float blocksPerSecond) {
		decay = std::pow(10.f, -20.f / 20.f / blocksPerSecond);
		holdBlocks = (int)(1.5f * blocksPerSecond);
	}
	void update(float blockPeak) {
		level = blockPeak > level * decay ? blockPeak : level * decay;
		if (blockPeak >= peak) {
			peak = blockPeak;
			holdLeft = holdBlocks;
		} else if (holdLeft > 0) {
			--holdLeft;
		} else {
			peak *= decay;
		}
	}
	void reset() { level = peak = 0.f; holdLeft = 0; }
};

// ------------------------------------------------------------------ WAV writing
inline void putLE16(uint8_t* p, uint32_t v) {
	p[0] = (uint8_t)v;
	p[1] = (uint8_t)(v >> 8);
}
inline void putLE32(uint8_t* p, uint32_t v) {
	p[0] = (uint8_t)v;
	p[1] = (uint8_t)(v >> 8);
	p[2] = (uint8_t)(v >> 16);
	p[3] = (uint8_t)(v >> 24);
}
inline uint32_t getLE16(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
inline uint32_t getLE32(const uint8_t* p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static const int WAV_HEADER_BYTES = 44;
static const int REC_CHANNELS = 2;

// Canonical 44-byte PCM header (stereo unless told otherwise, 16 or 24 bit).
inline void makeWavHeader(uint8_t* h, uint32_t sampleRate, int bits, uint32_t dataBytes, int channels = REC_CHANNELS) {
	const uint32_t blockAlign = (uint32_t)channels * (uint32_t)bits / 8;
	std::memcpy(h, "RIFF", 4);
	putLE32(h + 4, 36 + dataBytes);
	std::memcpy(h + 8, "WAVEfmt ", 8);
	putLE32(h + 16, 16);
	putLE16(h + 20, 1);  // PCM
	putLE16(h + 22, (uint32_t)channels);
	putLE32(h + 24, sampleRate);
	putLE32(h + 28, sampleRate * blockAlign);
	putLE16(h + 32, blockAlign);
	putLE16(h + 34, (uint32_t)bits);
	std::memcpy(h + 36, "data", 4);
	putLE32(h + 40, dataBytes);
}

// Rewrites the two size fields, then goes back to the end of the audio data
// (explicit offset rather than SEEK_END: the write position stays exact even after
// a failed write left the file longer than what was counted).
inline bool patchWavSizes(FILE* f, uint32_t dataBytes) {
	uint8_t b[4];
	bool ok = true;
	putLE32(b, 36 + dataBytes);
	if (std::fseek(f, 4, SEEK_SET) != 0 || std::fwrite(b, 1, 4, f) != 4)
		ok = false;
	putLE32(b, dataBytes);
	if (ok && (std::fseek(f, 40, SEEK_SET) != 0 || std::fwrite(b, 1, 4, f) != 4))
		ok = false;
	if (!ok)
		std::clearerr(f);
	if (std::fseek(f, (long)WAV_HEADER_BYTES + (long)dataBytes, SEEK_SET) != 0)
		return false;
	return ok && std::fflush(f) == 0;
}

// Float sample (-1..1) -> PCM bytes. 16 bit gets TPDF dither.
struct PcmEncoder {
	uint32_t rng = 0x12345678u;
	float rnd() {  // uniform 0..1
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (float)(rng >> 8) * (1.f / 16777216.f);
	}
	// returns the number of bytes written
	int encode(float x, int bits, uint8_t* p) {
		if (bits == 16) {
			float v = x * 32767.f + (rnd() - rnd());
			v = v > 32767.f ? 32767.f : (v < -32768.f ? -32768.f : v);
			const int32_t i = (int32_t)std::lrintf(v);
			putLE16(p, (uint32_t)i);
			return 2;
		}
		float v = x * 8388607.f;
		v = v > 8388607.f ? 8388607.f : (v < -8388608.f ? -8388608.f : v);
		const int32_t i = (int32_t)std::lrintf(v);
		p[0] = (uint8_t)i;
		p[1] = (uint8_t)(i >> 8);
		p[2] = (uint8_t)(i >> 16);
		return 3;
	}
};

// ------------------------------------------------------------------ WAV reading
struct WavInfo {
	int format = 0;  // 1 = integer PCM, 3 = IEEE float
	int channels = 0;
	uint32_t sampleRate = 0;
	int bits = 0;
	int blockAlign = 0;
	long dataOffset = 0;
	uint32_t frames = 0;
};

enum WavError { WAV_OK = 0, WAV_NOT_RIFF, WAV_NO_FMT, WAV_NO_DATA, WAV_UNSUPPORTED };

inline const char* wavErrorText(int e) {
	switch (e) {
		case WAV_NOT_RIFF: return "not a WAV file";
		case WAV_NO_FMT: return "WAV: no format chunk";
		case WAV_NO_DATA: return "WAV: no audio data";
		case WAV_UNSUPPORTED: return "WAV format not supported";
		default: return "";
	}
}

// Leaves the file positioned at the start of the audio data.
// A data size of 0 or beyond the end of the file (recording interrupted before its
// header was updated) means "up to the end of the file".
inline int parseWav(FILE* f, WavInfo& wi) {
	wi = WavInfo();
	uint8_t h[12];
	if (std::fseek(f, 0, SEEK_END) != 0)
		return WAV_NOT_RIFF;
	const long fileSize = std::ftell(f);
	std::rewind(f);
	if (std::fread(h, 1, 12, f) != 12 || std::memcmp(h, "RIFF", 4) != 0 || std::memcmp(h + 8, "WAVE", 4) != 0)
		return WAV_NOT_RIFF;
	bool haveFmt = false;
	for (;;) {
		uint8_t ck[8];
		if (std::fread(ck, 1, 8, f) != 8)
			return haveFmt ? WAV_NO_DATA : WAV_NO_FMT;
		const uint32_t size = getLE32(ck + 4);
		if (std::memcmp(ck, "fmt ", 4) == 0) {
			uint8_t fm[40];
			std::memset(fm, 0, sizeof(fm));
			const uint32_t n = size < 40 ? size : 40;
			if (n < 16 || std::fread(fm, 1, n, f) != n)
				return WAV_NO_FMT;
			if (size > n && std::fseek(f, (long)(size - n), SEEK_CUR) != 0)
				return WAV_NO_FMT;
			if (size & 1)
				std::fseek(f, 1, SEEK_CUR);
			int tag = (int)getLE16(fm);
			if (tag == 0xFFFE && n >= 26)  // WAVE_FORMAT_EXTENSIBLE: sub-format GUID starts with the tag
				tag = (int)getLE16(fm + 24);
			wi.format = tag;
			wi.channels = (int)getLE16(fm + 2);
			wi.sampleRate = getLE32(fm + 4);
			wi.blockAlign = (int)getLE16(fm + 12);
			wi.bits = (int)getLE16(fm + 14);
			haveFmt = true;
		} else if (std::memcmp(ck, "data", 4) == 0) {
			if (!haveFmt)
				return WAV_NO_FMT;
			const bool okFormat = (wi.format == 1 && (wi.bits == 8 || wi.bits == 16 || wi.bits == 24 || wi.bits == 32)) ||
			                      (wi.format == 3 && (wi.bits == 32 || wi.bits == 64));
			if (!okFormat || wi.channels < 1 || wi.sampleRate < 1000 || wi.sampleRate > 768000 ||
			    wi.blockAlign != wi.channels * wi.bits / 8)
				return WAV_UNSUPPORTED;
			wi.dataOffset = std::ftell(f);
			long avail = fileSize - wi.dataOffset;
			if (avail < 0)
				avail = 0;
			uint64_t bytes = size;
			if (bytes == 0 || bytes > (uint64_t)avail)
				bytes = (uint64_t)avail;
			wi.frames = (uint32_t)(bytes / (uint64_t)wi.blockAlign);
			if (wi.frames == 0)
				return WAV_NO_DATA;
			return WAV_OK;
		} else {
			if (std::fseek(f, (long)size + (long)(size & 1), SEEK_CUR) != 0)
				return haveFmt ? WAV_NO_DATA : WAV_NO_FMT;
		}
	}
}

// One sample of channel data -> float (-1..1)
inline float decodeSample(const uint8_t* p, const WavInfo& wi) {
	if (wi.format == 3) {
		if (wi.bits == 32) {
			float v;
			std::memcpy(&v, p, 4);
			return v;
		}
		double d;
		std::memcpy(&d, p, 8);
		return (float)d;
	}
	switch (wi.bits) {
		case 8: return ((float)p[0] - 128.f) * (1.f / 128.f);
		case 16: return (float)(int16_t)getLE16(p) * (1.f / 32768.f);
		case 24: {
			const int32_t v = (int32_t)(((uint32_t)p[0] << 8) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 24)) >> 8;
			return (float)v * (1.f / 8388608.f);
		}
		default: return (float)(int32_t)getLE32(p) * (1.f / 2147483648.f);
	}
}

// One frame -> stereo (mono is copied to both sides, extra channels are ignored)
inline void decodeFrame(const uint8_t* p, const WavInfo& wi, float& l, float& r) {
	l = decodeSample(p, wi);
	r = wi.channels > 1 ? decodeSample(p + wi.bits / 8, wi) : l;
}

// ------------------------------------------------------------------ file names
// "2026-12-10_14-32-05". Returns false if the clock looks unset (year outside 2025..2199;
// the MetaModule has no set clock and reports year 3900), the caller then numbers the files.
inline bool formatDateName(std::time_t t, bool localTime, char* out, size_t n) {
	std::tm tmv;
	std::memset(&tmv, 0, sizeof(tmv));
#if defined(_WIN32)
	if (localTime ? localtime_s(&tmv, &t) != 0 : gmtime_s(&tmv, &t) != 0)
		return false;
#else
	if (!(localTime ? localtime_r(&t, &tmv) : gmtime_r(&t, &tmv)))
		return false;
#endif
	if (tmv.tm_year + 1900 < 2025 || tmv.tm_year + 1900 > 2199)
		return false;
	return std::strftime(out, n, "%Y-%m-%d_%H-%M-%S", &tmv) > 0;
}

// "REC_012.wav" -> 12 (any number of digits, .wav in any case), anything else -> 0
inline int parseRecNumber(const char* name) {
	if (std::strncmp(name, "REC_", 4) != 0)
		return 0;
	const char* p = name + 4;
	int n = 0, digits = 0;
	while (*p >= '0' && *p <= '9' && digits < 6) {
		n = n * 10 + (*p - '0');
		++p;
		++digits;
	}
	if (digits == 0 || p[0] != '.')
		return 0;
	const char e1 = (char)(p[1] | 0x20), e2 = (char)(p[2] | 0x20), e3 = (char)(p[3] | 0x20);
	return (e1 == 'w' && e2 == 'a' && e3 == 'v' && p[4] == 0) ? n : 0;
}

inline std::string joinPath(const std::string& dir, const std::string& name) {
	if (dir.empty())
		return name;
	const char last = dir[dir.size() - 1];
	return (last == '/' || last == '\\') ? dir + name : dir + "/" + name;
}

inline std::string baseName(const std::string& path) {
	const size_t p = path.find_last_of("/\\");
	return p == std::string::npos ? path : path.substr(p + 1);
}

inline std::string dirName(const std::string& path) {
	const size_t p = path.find_last_of("/\\");
	return p == std::string::npos ? std::string() : path.substr(0, p + 1);
}

// "hh:mm:ss" (or "mm:ss" below one hour)
inline void formatTime(double seconds, char* out, size_t n) {
	if (seconds < 0.0)
		seconds = 0.0;
	const unsigned s = (unsigned)seconds;
	if (s >= 3600)
		std::snprintf(out, n, "%u:%02u:%02u", s / 3600, (s / 60) % 60, s % 60);
	else
		std::snprintf(out, n, "%02u:%02u", s / 60, s % 60);
}

// ------------------------------------------------------------------ shared text
inline void copyText(char* dst, const char* src, size_t n) {
	size_t i = 0;
	for (; i + 1 < n && src[i]; ++i)
		dst[i] = src[i];
	dst[i] = 0;
}

// Single writer / any readers, without lock (seqlock). Used to publish file names
// from the disk thread to the GUI.
template <size_t N>
struct SharedText {
	char buf[N];
	std::atomic<uint32_t> seq{0};
	SharedText() { buf[0] = 0; }
	void set(const char* s) {
		seq.fetch_add(1, std::memory_order_acq_rel);
		copyText(buf, s, N);
		seq.fetch_add(1, std::memory_order_acq_rel);
	}
	void get(char* out, size_t n) const {
		for (int tries = 0; tries < 8; ++tries) {
			const uint32_t s0 = seq.load(std::memory_order_acquire);
			if (s0 & 1)
				continue;
			copyText(out, buf, n);
			if (seq.load(std::memory_order_acquire) == s0)
				return;
		}
		out[0] = 0;
	}
};

// GUI -> disk thread mailbox for a path (last value wins).
template <size_t N>
struct PathBox {
	SharedText<N> text;
	std::atomic<bool> fresh{false};
	void post(const char* s) {
		text.set(s);
		fresh.store(true, std::memory_order_release);
	}
	bool take(std::string& out) {
		if (!fresh.exchange(false, std::memory_order_acq_rel))
			return false;
		char tmp[N];
		text.get(tmp, N);
		out = tmp;
		return true;
	}
};

}  // namespace rec
