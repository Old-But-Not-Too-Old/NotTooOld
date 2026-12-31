// Tape8File - WAV import (with sample rate conversion) and export of single tracks. Runs in a worker
// thread of the module, away from the audio and disk threads. No dependency on Rack.
// Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
#pragma once
#include "Tape8Engine.hpp"

namespace tape8 {

// 24-bit WAV, up to 2 GB
struct WavOut {
	FILE* f = nullptr;
	int channels = 2;
	int64_t frames = 0;
	rec::PcmEncoder encoder;
	std::vector<uint8_t> bytes;

	bool open(const std::string& path, uint32_t rate, int ch) { return start(std::fopen(path.c_str(), "wb"), rate, ch); }
	bool start(FILE* file, uint32_t rate, int ch) {
		f = file;
		channels = ch;
		frames = 0;
		uint8_t h[rec::WAV_HEADER_BYTES];
		rec::makeWavHeader(h, rate, 24, 0, ch);
		return f && std::fwrite(h, 1, sizeof(h), f) == sizeof(h);
	}
	bool write(const float* stereo, uint32_t n) {
		if (frames + n > MAX_TAKE_FRAMES)
			return false;
		bytes.resize((size_t)n * 6);
		uint8_t* p = bytes.data();
		for (uint32_t i = 0; i < n; ++i)
			for (int c = 0; c < channels; ++c)
				p += encoder.encode(stereo[i * 2 + (uint32_t)c], 24, p);
		const size_t len = (size_t)(p - bytes.data());
		frames += n;
		return std::fwrite(bytes.data(), 1, len, f) == len;
	}
	bool close() {
		if (!f)
			return false;
		const bool ok = rec::patchWavSizes(f, (uint32_t)(frames * channels * 3));
		const bool closed = std::fclose(f) == 0;
		f = nullptr;
		return ok && closed;
	}
	~WavOut() { close(); }
};

// Copies a WAV file to `to` (opened, closed here) as 24 bits at `rate`. Windowed sinc, 32 zero crossings on
// each side: transparent, and only as slow as a file copy that thinks a little.
inline bool convertWav(const std::string& path, FILE* to, uint32_t rate, int& channels, int64_t& frames,
                       std::atomic<float>& progress, const std::atomic<bool>& cancel) {
	WavOut out;
	out.f = to;
	FILE* f = std::fopen(path.c_str(), "rb");
	rec::WavInfo wi;
	if (!f || rec::parseWav(f, wi) != rec::WAV_OK) {
		if (f)
			std::fclose(f);
		return false;
	}
	channels = wi.channels == 1 ? 1 : 2;
	bool ok = out.start(to, rate, channels);
	const double ratio = (double)wi.sampleRate / rate;  // source frames per output frame
	const double cut = std::min(1.0, 1.0 / ratio) * (ratio == 1.0 ? 1.0 : 0.96);
	const int half = ratio == 1.0 ? 0 : (int)std::ceil(32.0 / cut);
	const int PH = 256;
	std::vector<float> kernel;
	if (half) {
		kernel.resize((size_t)(half * PH + 2));
		for (size_t i = 0; i < kernel.size(); ++i) {
			const double x = (double)i / PH, w = std::min(1.0, x / half), y = 3.14159265358979 * x * cut;
			// Blackman-Harris window
			const double win = 0.35875 + 0.48829 * std::cos(3.14159265358979 * w) + 0.14128 * std::cos(2 * 3.14159265358979 * w) +
			                   0.01168 * std::cos(3 * 3.14159265358979 * w);
			kernel[i] = (float)(cut * win * (y < 1e-9 ? 1.0 : std::sin(y) / y));
		}
	}
	const int64_t total = (int64_t)((double)wi.frames / ratio + 0.5);
	std::vector<float> src, dst(8192 * 2);  // src holds the source frames from `base`
	int64_t base = -(int64_t)half, read = 0;
	src.assign((size_t)half * 2, 0.f);
	std::vector<uint8_t> raw;
	for (int64_t k = 0; ok && k < total && !cancel.load();) {
		const uint32_t n = (uint32_t)std::min<int64_t>(8192, total - k);
		const int64_t need = (int64_t)((double)(k + n - 1) * ratio) + half + 2;  // last source frame wanted
		const int64_t keep = std::max(base, (int64_t)((double)k * ratio) - half - 1);
		src.erase(src.begin(), src.begin() + (std::ptrdiff_t)((keep - base) * 2));
		base = keep;
		const int64_t have = base + (int64_t)src.size() / 2;
		if (need > have) {
			const size_t old = src.size(), want = (size_t)(need - have);
			src.resize(old + want * 2, 0.f);  // silence past the end
			const size_t m = (size_t)std::min<int64_t>((int64_t)want, (int64_t)wi.frames - read);
			raw.resize(m * (size_t)wi.blockAlign);
			const size_t got = m ? std::fread(raw.data(), (size_t)wi.blockAlign, m, f) : 0;
			for (size_t i = 0; i < got; ++i)
				rec::decodeFrame(&raw[i * (size_t)wi.blockAlign], wi, src[old + i * 2], src[old + i * 2 + 1]);
			read += (int64_t)got;
			if (got < m)
				read = wi.frames;
		}
		for (uint32_t i = 0; i < n; ++i) {
			if (!half) {
				const size_t s = (size_t)(k + i - base) * 2;
				dst[i * 2] = src[s];
				dst[i * 2 + 1] = src[s + 1];
				continue;
			}
			const double c = (double)(k + i) * ratio;
			const int64_t ci = (int64_t)c;
			const double fr = c - (double)ci;
			float l = 0.f, r = 0.f;
			for (int j = -half + 1; j <= half; ++j) {
				const double x = std::fabs((double)j - fr) * PH;
				const size_t xi = (size_t)x;
				if (xi + 1 >= kernel.size() || ci + j < base)
					continue;
				const float w = kernel[xi] + (kernel[xi + 1] - kernel[xi]) * (float)(x - (double)xi);
				const size_t s = (size_t)(ci + j - base) * 2;
				l += src[s] * w;
				r += src[s + 1] * w;
			}
			dst[i * 2] = l;
			dst[i * 2 + 1] = r;
		}
		ok = out.write(dst.data(), n);
		k += n;
		progress.store((float)((double)k / (double)total));
	}
	std::fclose(f);
	frames = out.frames;
	return out.close() && ok && !cancel.load() && frames > 0;
}

// 64-bit fseek from the start of the file (fseeko64 does not exist on macOS)
inline bool seekTo(FILE* f, int64_t at) {
#if defined(_WIN32)
	return fseeko64(f, at, SEEK_SET) == 0;
#else
	return fseeko(f, (off_t)at, SEEK_SET) == 0;
#endif
}

// Frames [from, to) of a WAV file, transposed, to `out` (opened, closed here)
inline bool renderPitch(const std::string& path, int64_t from, int64_t to, float semitones, int mode, FILE* out, int& channels, int64_t& frames,
                        std::atomic<float>& progress, const std::atomic<bool>& cancel) {
	WavOut w;
	w.f = out;
	FILE* f = std::fopen(path.c_str(), "rb");
	rec::WavInfo wi;
	if (!f || rec::parseWav(f, wi) != rec::WAV_OK) {
		if (f)
			std::fclose(f);
		return false;
	}
	channels = wi.channels == 1 ? 1 : 2;
	from = std::max<int64_t>(0, from);
	to = std::min(to, (int64_t)wi.frames);
	Audio x;
	x.resize((size_t)channels, to - from);
	bool ok = to > from && seekTo(f, (int64_t)wi.dataOffset + from * wi.blockAlign);
	std::vector<uint8_t> raw((size_t)wi.blockAlign * 8192);
	for (int64_t i = 0; ok && i < to - from && !cancel.load();) {
		const size_t n = (size_t)std::min<int64_t>(8192, to - from - i);
		ok = std::fread(raw.data(), (size_t)wi.blockAlign, n, f) == n;
		for (size_t k = 0; ok && k < n; ++k, ++i) {
			float l, r;
			rec::decodeFrame(&raw[k * (size_t)wi.blockAlign], wi, l, r);
			x.ch[0][(size_t)i] = l;
			if (channels == 2)
				x.ch[1][(size_t)i] = r;
		}
	}
	std::fclose(f);
	Watch watch;
	watch.progress = &progress;
	watch.cancel = &cancel;
	Audio y;
	if (ok && !cancel.load())
		y = transpose(x, wi.sampleRate, semitones, mode, watch);
	x = Audio();
	if (!ok || cancel.load() || !y.size())
		return false;
	float top = 0.f;  // the peaks move: rather a little lower than clipped
	for (const std::vector<float>& c : y.ch)
		for (float v : c)
			top = std::max(top, std::fabs(v));
	const float g = top > 0.999f ? 0.999f / top : 1.f;
	ok = w.start(out, wi.sampleRate, channels);
	std::vector<float> block(8192 * 2);
	for (int64_t i = 0; ok && i < y.size();) {
		const uint32_t n = (uint32_t)std::min<int64_t>(8192, y.size() - i);
		for (uint32_t k = 0; k < n; ++k) {
			block[k * 2] = y.ch[0][(size_t)(i + k)] * g;
			block[k * 2 + 1] = y.ch.back()[(size_t)(i + k)] * g;
		}
		ok = w.write(block.data(), n);
		i += n;
	}
	frames = w.frames;
	return w.close() && ok;
}

// Clips of one track, from the first one to the last, as one file: gaps are silence, volumes and fades are
// in. Louder than full scale, it is written lower: `gain` gives back the difference.
inline bool renderGroup(const std::vector<Clip>& v, const std::string& folder, uint32_t rate, FILE* out, int& channels, int64_t& frames, float& gain,
                        std::atomic<float>& progress, const std::atomic<bool>& cancel) {
	WavOut w;
	w.f = out;
	const int64_t from = v.front().start, length = v.back().end() - from;
	channels = 1;
	gain = 1.f;
	bool loud = false;
	for (const Clip& c : v) {
		channels = std::max(channels, c.take->channels);
		loud = loud || c.gain > 1.f;
	}
	if (length > MAX_TAKE_FRAMES)
		return false;
	std::vector<float> b((size_t)CHUNK * 2);
	ClipReader reader;
	const int passes = loud ? 2 : 1;
	bool ok = w.start(out, rate, channels);
	for (const Clip& c : v) {  // a missing file would leave a silence nobody asked for
		FILE* f = std::fopen(rec::joinPath(folder, c.take->file).c_str(), "rb");
		ok = ok && f;
		if (f)
			std::fclose(f);
	}
	for (int pass = 0; ok && pass < passes; ++pass) {
		const bool writing = pass == passes - 1;
		for (int64_t p = 0; ok && p < length; p += CHUNK) {
			if (cancel.load())
				return false;
			const uint32_t n = (uint32_t)std::min<int64_t>(CHUNK, length - p);
			std::fill(b.begin(), b.end(), 0.f);
			renderClips(reader, v, folder, rate, from + p, n, b.data(), nullptr);
			if (writing) {
				if (gain != 1.f)
					for (float& x : b)
						x /= gain;
				ok = w.write(b.data(), n);
			} else {
				for (float x : b)
					gain = std::max(gain, std::fabs(x));
			}
			progress.store((float)(((double)pass + (double)p / (double)length) / passes));
		}
	}
	frames = w.frames;
	return w.close() && ok;
}

// ------------------------------------------------------------------ perceived loudness, ITU-R BS.1770-4
// K weighting, 400 ms blocks every 100 ms, silences left out. A mono take counts as it is heard: on both sides.
struct Loudness {
	struct Filter {
		double b[3], a[2], z[2][2] = {};
		double run(double x, int c) {
			const double y = b[0] * x + z[c][0];
			z[c][0] = b[1] * x - a[0] * y + z[c][1];
			z[c][1] = b[2] * x - a[1] * y;
			return y;
		}
	} shelf, high;
	std::vector<double> steps;  // energy of each 100 ms
	double sum = 0.0, all = 0.0;
	int64_t step, n = 0, total = 0;

	explicit Loudness(double rate) : step((int64_t)(rate * 0.1 + 0.5)) {
		const double pi = 3.14159265358979;
		double k = std::tan(pi * 1681.974450955533 / rate), q = 0.7071752369554196;
		const double vh = std::pow(10.0, 3.999843853973347 / 20.0), vb = std::pow(vh, 0.4996667741545416);
		double d = 1.0 + k / q + k * k;
		shelf.b[0] = (vh + vb * k / q + k * k) / d;
		shelf.b[1] = 2.0 * (k * k - vh) / d;
		shelf.b[2] = (vh - vb * k / q + k * k) / d;
		shelf.a[0] = 2.0 * (k * k - 1.0) / d;
		shelf.a[1] = (1.0 - k / q + k * k) / d;
		k = std::tan(pi * 38.13547087602444 / rate);
		q = 0.5003270373238773;
		d = 1.0 + k / q + k * k;
		high.b[0] = 1.0;
		high.b[1] = -2.0;
		high.b[2] = 1.0;
		high.a[0] = 2.0 * (k * k - 1.0) / d;
		high.a[1] = (1.0 - k / q + k * k) / d;
	}
	void add(const float* stereo, uint32_t frames) {
		for (uint32_t i = 0; i < frames; ++i) {
			for (int c = 0; c < 2; ++c) {
				const double y = high.run(shelf.run(stereo[i * 2 + (uint32_t)c], c), c);
				sum += y * y;
			}
			++total;
			if (++n == step) {
				steps.push_back(sum);
				all += sum;
				sum = 0.0;
				n = 0;
			}
		}
	}
	static double lufs(double power) { return power > 0.0 ? -0.691 + 10.0 * std::log10(power) : -200.0; }
	// LUFS; under -70: silence
	double value() const {
		std::vector<double> blocks;
		for (size_t i = 0; i + 4 <= steps.size(); ++i)
			blocks.push_back((steps[i] + steps[i + 1] + steps[i + 2] + steps[i + 3]) / (4.0 * (double)step));
		if (blocks.empty())  // shorter than one block
			return total ? lufs((all + sum) / (double)total) : -200.0;
		double gate = -70.0;
		for (int pass = 0;; ++pass) {
			double s = 0.0;
			int k = 0;
			for (double p : blocks)
				if (lufs(p) > gate) {
					s += p;
					++k;
				}
			if (!k)
				return -200.0;
			if (pass)
				return lufs(s / k);
			gate = std::max(gate, lufs(s / k) - 10.0);
		}
	}
};

// Of a clip as it is heard, fades included, before its volume. False: file missing, or cancelled
inline bool clipLoudness(Clip c, const std::string& folder, uint32_t rate, double& lufs, const std::atomic<bool>& cancel) {
	c.start = 0;
	c.gain = 1.f;
	ClipReader reader;
	const std::vector<Clip> v(1, c);
	std::vector<float> b((size_t)CHUNK * 2);
	Loudness meter(rate);
	for (int64_t p = 0; p < c.length; p += CHUNK) {
		const uint32_t n = (uint32_t)std::min<int64_t>(CHUNK, c.length - p);
		std::fill(b.begin(), b.end(), 0.f);
		renderClips(reader, v, folder, rate, p, n, b.data(), nullptr);
		if (!reader.f || cancel.load())
			return false;
		meter.add(b.data(), n);
	}
	lufs = meter.value();
	return true;
}

// One track of the song, from bar 1, `length` frames long, before the mixer. `song` is a copy.
inline bool exportStem(const Song& song, int track, int64_t length, const std::string& path, std::atomic<float>& progress,
                       const std::atomic<bool>& cancel) {
	WavOut out;
	int ch = 1;
	for (const Clip& c : song.tracks[track].clips)
		if (c.take->channels == 2)
			ch = 2;
	if (!out.open(path, song.rate, ch))
		return false;
	ClipReader reader;
	std::vector<float> b((size_t)CHUNK * 2);
	for (int64_t p = 0; p < length && !cancel.load(); p += CHUNK) {
		const uint32_t n = (uint32_t)std::min<int64_t>(CHUNK, length - p);
		std::fill(b.begin(), b.end(), 0.f);
		renderClips(reader, song.tracks[track].clips, song.folder, song.rate, p, n, b.data(), nullptr);
		if (!out.write(b.data(), n))
			return false;
		progress.store((float)((double)p / (double)length));
	}
	return out.close() && !cancel.load();
}

}  // namespace tape8
