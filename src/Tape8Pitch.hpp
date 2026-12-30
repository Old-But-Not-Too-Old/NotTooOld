// Tape8Pitch - transposes a recording: like a tape (its length changes), or at constant length. Works on
// whole takes in memory, offline: quality first. No dependency on Rack.
// License: GPL-3.0-or-later
//
// Constant length = stretched by the pitch ratio, then read faster or slower by the same ratio. Three ways
// to stretch:
//   SMOOTH    phase vocoder, long window: held sounds and chords; softens attacks
//   BALANCED  splits the sound in two: what holds goes through a phase vocoder, what strikes through HITS
//   HITS      pieces of the waveform joined where they match; attacks are copied untouched, at their time
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <utility>
#include <vector>

namespace tape8 {

struct Audio {
	std::vector<std::vector<float>> ch;  // one or two channels, same length
	int64_t size() const { return ch.empty() ? 0 : (int64_t)ch[0].size(); }
	void resize(size_t channels, int64_t n) { ch.assign(channels, std::vector<float>((size_t)std::max<int64_t>(0, n), 0.f)); }
	float at(size_t c, int64_t i) const { return i < 0 || i >= (int64_t)ch[c].size() ? 0.f : ch[c][(size_t)i]; }
};
enum PitchMode { PITCH_SMOOTH, PITCH_BALANCED, PITCH_HITS, PITCH_TAPE, PITCH_MODES };
static const float PITCH_MAX = 12.f;  // semitones, up and down

// Progress of a calculation, and the means to stop it
struct Watch {
	std::atomic<float>* progress = nullptr;
	const std::atomic<bool>* cancel = nullptr;
	float from = 0.f, to = 1.f;
	Watch part(float a, float b) const {
		Watch w = *this;
		w.from = from + (to - from) * a;
		w.to = from + (to - from) * b;
		return w;
	}
	bool stopped() const { return cancel && cancel->load(std::memory_order_relaxed); }
	bool stop(double done) const {
		if (progress)
			progress->store(from + (to - from) * (float)done, std::memory_order_relaxed);
		return stopped();
	}
};

namespace pitch {
typedef std::complex<float> Bin;
typedef std::vector<Bin> Spectrum;
static const double TAU = 6.283185307179586;

class Fft {
public:
	explicit Fft(size_t size) : n(size), turn(size / 2), rev(size) {
		for (size_t i = 0; i < n / 2; ++i)
			turn[i] = std::polar(1.f, (float)(-TAU * (double)i / (double)n));
		for (size_t i = 0, j = 0; i < n; ++i) {
			rev[i] = j;
			size_t b = n >> 1;
			for (; b && (j & b); b >>= 1)
				j ^= b;
			j |= b;
		}
	}
	void run(Spectrum& x, bool back = false) const {
		for (size_t i = 0; i < n; ++i)
			if (i < rev[i])
				std::swap(x[i], x[rev[i]]);
		for (size_t len = 2; len <= n; len <<= 1) {
			const size_t half = len / 2, step = n / len;
			for (size_t i = 0; i < n; i += len)
				for (size_t k = 0; k < half; ++k) {
					const Bin& w = turn[k * step];
					const Bin& b = x[i + k + half];
					const float wi = back ? -w.imag() : w.imag();
					const Bin t(b.real() * w.real() - b.imag() * wi, b.real() * wi + b.imag() * w.real());
					x[i + k + half] = x[i + k] - t;
					x[i + k] += t;
				}
		}
		if (back)
			for (Bin& v : x)
				v /= (float)n;
	}
	const size_t n;

private:
	std::vector<Bin> turn;
	std::vector<size_t> rev;
};

inline std::vector<float> hann(size_t n) {
	std::vector<float> w(n);
	for (size_t i = 0; i < n; ++i)
		w[i] = (float)(0.5 - 0.5 * std::cos(TAU * (double)i / (double)n));
	return w;
}
inline void analyse(const Fft& f, const std::vector<float>& w, const Audio& x, size_t c, int64_t from, Spectrum& s) {
	s.resize(f.n);
	for (size_t i = 0; i < f.n; ++i)
		s[i] = Bin(x.at(c, from + (int64_t)i) * w[i], 0.f);
	f.run(s);
}
inline void mirror(Spectrum& s) {  // the output is real
	const size_t n = s.size();
	s[0] = s[0].real();
	s[n / 2] = s[n / 2].real();
	for (size_t k = 1; k < n / 2; ++k)
		s[n - k] = std::conj(s[k]);
}

// Reads x at `ratio` input frames per output frame. Windowed sinc, 32 zero crossings on each side.
inline Audio resample(const Audio& x, double ratio, int64_t length, const Watch& watch = Watch()) {
	Audio y;
	y.resize(x.ch.size(), length);
	const double pi = TAU / 2, cut = std::min(1.0, 0.96 / ratio);
	const int half = (int)std::ceil(32.0 / cut), PH = 512;
	std::vector<float> kernel((size_t)(half * PH + 2));
	for (size_t i = 0; i < kernel.size(); ++i) {
		const double t = (double)i / PH, w = std::min(1.0, t / half), a = pi * t * cut;
		kernel[i] = (float)(cut * (a < 1e-9 ? 1.0 : std::sin(a) / a) *
		                    (0.35875 + 0.48829 * std::cos(pi * w) + 0.14128 * std::cos(2 * pi * w) + 0.01168 * std::cos(3 * pi * w)));
	}
	std::vector<float> k((size_t)half * 2);
	for (int64_t i = 0; i < length; ++i) {
		if (i % 8192 == 0 && watch.stop((double)i / (double)length))
			break;
		const double at = (double)i * ratio;
		const int64_t from = (int64_t)std::floor(at) - half + 1;
		for (int j = 0; j < 2 * half; ++j) {
			const double p = std::fabs((double)(from + j) - at) * PH;
			const size_t q = (size_t)p;
			k[(size_t)j] = q + 1 < kernel.size() ? kernel[q] + (kernel[q + 1] - kernel[q]) * (float)(p - (double)q) : 0.f;
		}
		for (size_t c = 0; c < x.ch.size(); ++c) {
			float s = 0.f;
			for (int j = 0; j < 2 * half; ++j)
				s += k[(size_t)j] * x.at(c, from + j);
			y.ch[c][(size_t)i] = s;
		}
	}
	return y;
}

// ---- phase vocoder. Each peak of the spectrum turns at its own speed and takes its surroundings along
// (identity phase locking); both channels turn together, so the stereo image holds.
inline Audio vocoder(const Audio& x, double r, size_t N, const Watch& watch = Watch()) {
	const int64_t hop = (int64_t)N / 8, length = (int64_t)std::ceil((double)x.size() * r);
	const size_t H = N / 2 + 1, C = x.ch.size();
	Audio y;
	y.resize(C, length);
	const Fft fft(N);
	const std::vector<float> w = hann(N);
	std::vector<Spectrum> now(C), was(C), out(C, Spectrum(N));  // `out` holds the last frame made
	std::vector<float> mag(H);
	std::vector<size_t> peaks;
	bool first = true;
	for (int64_t v = 0; v < length + (int64_t)N / 2 && !watch.stop((double)v / (double)(length + (int64_t)N)); v += hop) {
		const int64_t from = (int64_t)std::floor((double)v / r + 0.5) - (int64_t)N / 2;
		std::fill(mag.begin(), mag.end(), 0.f);
		for (size_t c = 0; c < C; ++c) {
			analyse(fft, w, x, c, from, now[c]);
			analyse(fft, w, x, c, from - hop, was[c]);  // one output hop earlier: gives the speed directly
			for (size_t k = 0; k < H; ++k)
				mag[k] += std::norm(now[c][k]);
		}
		peaks.clear();
		for (size_t k = 0; k < H; ++k) {
			bool top = mag[k] > 0.f;
			for (size_t d = 1; top && d <= 2; ++d)
				top = (k < d || mag[k] > mag[k - d]) && (k + d >= H || mag[k] >= mag[k + d]);
			if (top)
				peaks.push_back(k);
		}
		std::vector<Spectrum> next(C, Spectrum(N));
		size_t start = 0;
		for (size_t p = 0; p < peaks.size(); ++p) {
			const size_t k = peaks[p];
			size_t end = H;
			if (p + 1 < peaks.size()) {  // up to the lowest point before the next peak
				end = k + 1;
				for (size_t q = k + 1; q < peaks[p + 1]; ++q)
					if (mag[q] < mag[end])
						end = q;
			}
			size_t loud = 0;
			for (size_t c = 1; c < C; ++c)
				if (std::norm(now[c][k]) > std::norm(now[loud][k]))
					loud = c;
			Bin turn(1.f, 0.f);
			if (!first) {
				turn = out[loud][k] * std::conj(was[loud][k]);
				const float a = std::abs(turn);
				turn = a > 1e-12f ? turn / a : Bin(1.f, 0.f);
			}
			for (size_t c = 0; c < C; ++c)
				for (size_t q = start; q < end; ++q)
					next[c][q] = now[c][q] * turn;
			start = end;
		}
		first = false;
		for (size_t c = 0; c < C; ++c) {
			out[c] = next[c];
			mirror(next[c]);
			fft.run(next[c], true);
			for (size_t i = 0; i < N; ++i) {
				const int64_t at = v - (int64_t)N / 2 + (int64_t)i;
				if (at >= 0 && at < length)
					y.ch[c][(size_t)at] += next[c][i].real() * w[i] / 3.f;  // the squared windows add up to 3
			}
		}
	}
	return y;
}

// ---- attacks: sudden rise of the energy, low notes weighing less
inline std::vector<int64_t> onsets(const Audio& x, double rate) {
	const int64_t hop = std::max<int64_t>(1, (int64_t)(rate * 0.0025)), n = x.size() / hop;
	std::vector<float> e((size_t)n);
	for (int64_t i = 0; i < n; ++i) {
		double s = 0.0;
		for (size_t c = 0; c < x.ch.size(); ++c)
			for (int64_t j = i * hop; j < (i + 1) * hop; ++j) {
				const float d = x.at(c, j) - x.at(c, j - 1), v = x.at(c, j);
				s += d * d * 4.f + v * v * 0.02f;
			}
		e[(size_t)i] = (float)std::sqrt(s / (double)(hop * (int64_t)x.ch.size()));
	}
	float top = 0.f;
	for (float v : e)
		top = std::max(top, v);
	std::vector<int64_t> o;
	const int64_t gap = (int64_t)(0.06 * rate);
	for (int64_t i = 0; i < n; ++i) {
		float before = 0.f, ahead = 0.f;  // loudest of the last 25 ms, of the next 7.5
		for (int64_t j = std::max<int64_t>(0, i - 10); j < i; ++j)
			before = std::max(before, e[(size_t)j]);
		for (int64_t j = i; j < std::min(n, i + 3); ++j)
			ahead = std::max(ahead, e[(size_t)j]);
		if (ahead > 0.02f * top && ahead > 2.2f * before && e[(size_t)i] > before * 1.3f && (o.empty() || i * hop - o.back() >= gap))
			o.push_back(i * hop);
	}
	return o;
}

// Stretched time -> source time, attacks at full speed
struct TimeMap {
	std::vector<std::pair<double, double>> p;  // (stretched, source)
	struct Zone { double a, b, u; };           // stretched times, source time at a: copied as it is
	std::vector<Zone> kept;
	TimeMap(const std::vector<int64_t>& on, int64_t length, double r, double rate) {
		p.push_back(std::make_pair(0.0, 0.0));
		const double lead = 0.003 * rate;
		for (size_t i = 0; i < on.size(); ++i) {
			const double gap = (double)((i + 1 < on.size() ? on[i + 1] : length) - on[i]);
			const double keep = std::min(0.045 * rate, 0.6 * gap * std::min(1.0, r)), u = std::max(0.0, (double)on[i] - lead);
			const double v = std::max(p.back().first, (double)on[i] * r - lead);
			if (u < p.back().second || keep < lead)
				continue;
			p.push_back(std::make_pair(v, u));
			p.push_back(std::make_pair(v + keep + lead, u + keep + lead));
			kept.push_back(Zone{v, v + keep + lead, u});
		}
		p.push_back(std::make_pair(std::max(p.back().first + 1.0, (double)length * r), (double)length));
	}
	double at(double v) const {
		size_t i = 1;
		while (i + 1 < p.size() && p[i].first < v)
			++i;
		const double d = p[i].first - p[i - 1].first;
		return d <= 0.0 ? p[i].second : p[i - 1].second + (v - p[i - 1].first) * (p[i].second - p[i - 1].second) / d;
	}
};

// ---- pieces of N frames, each shifted by up to N / 2 so that it goes on from the one before
inline Audio pieces(const Audio& x, double r, double rate, size_t N, const std::vector<int64_t>& on, const Watch& watch = Watch()) {
	const TimeMap map(on, x.size(), r, rate);
	const int64_t n = (int64_t)N, hop = n / 2, length = (int64_t)std::ceil((double)x.size() * r);
	const size_t C = x.ch.size();
	Audio y;
	y.resize(C, length);
	const std::vector<float> w = hann(N);
	std::vector<float> mono((size_t)x.size());
	for (size_t c = 0; c < C; ++c)
		for (size_t i = 0; i < mono.size(); ++i)
			mono[i] += x.ch[c][i];
	auto m = [&](int64_t i) { return i < 0 || i >= (int64_t)mono.size() ? 0.f : mono[(size_t)i]; };
	int64_t last = 0;
	size_t zone = 0;
	for (int64_t v = -hop; v < length && !watch.stop((double)std::max<int64_t>(0, v) / (double)length); v += hop) {
		const double mid = (double)(v + hop);
		while (zone < map.kept.size() && map.kept[zone].b < mid)
			++zone;
		int64_t at = (int64_t)std::floor(map.at(mid) + 0.5) - hop;
		if (v > -hop && !(zone < map.kept.size() && mid >= map.kept[zone].a)) {
			// what would have followed naturally, against what is around the wanted place
			const int64_t wanted = last + hop;
			// An attack is heard once: nothing of the next one before its time, nor of the last one after it
			int64_t lo = at - hop, hi = at + hop;
			if (zone > 0) {
				const TimeMap::Zone& z = map.kept[zone - 1];
				lo = std::max(lo, (int64_t)(z.u + 0.5 * (z.b - z.a) - std::max(0.0, z.b - (double)v)));
			}
			if (zone < map.kept.size()) {
				const TimeMap::Zone& z = map.kept[zone];
				hi = std::min(hi, (int64_t)std::floor(z.u - (std::min((double)(v + n), z.a) - (double)v)));
			}
			lo = std::min(lo, hi);
			double best = -1e30;
			int64_t found = std::max(lo, std::min(at, hi));
			auto score = [&](int64_t a, int64_t step) {
				double s = 0.0, e = 1e-9;
				for (int64_t i = 0; i < n; i += step) {
					const double q = m(a + i);
					s += q * m(wanted + i);
					e += q * q;
				}
				return s / std::sqrt(e);
			};
			for (int64_t a = lo; a <= hi; a += 4) {
				const double s = score(a, 4);
				if (s > best) {
					best = s;
					found = a;
				}
			}
			best = -1e30;
			const int64_t rough = found;
			for (int64_t a = std::max(lo, rough - 4); a <= std::min(hi, rough + 4); ++a) {
				const double s = score(a, 1);
				if (s > best) {
					best = s;
					found = a;
				}
			}
			at = found;
		}
		last = at;
		for (size_t c = 0; c < C; ++c)
			for (int64_t i = 0; i < n; ++i)
				if (v + i >= 0 && v + i < length)
					y.ch[c][(size_t)(v + i)] += x.at(c, at + i) * w[(size_t)i];
	}
	// Attacks themselves: the source, untouched, with short fades
	const double fade = 0.002 * rate;
	for (const TimeMap::Zone& z : map.kept) {
		const int64_t a = (int64_t)std::ceil(z.a), shift = (int64_t)std::floor(z.u - z.a + 0.5);
		for (int64_t i = a; i < (int64_t)z.b && i < length; ++i) {
			const float g = (float)std::min(1.0, std::min(((double)i - z.a) / fade, (z.b - (double)i) / fade));
			for (size_t c = 0; c < C; ++c) {
				float& o = y.ch[c][(size_t)i];
				o += (x.at(c, i + shift) - o) * g;
			}
		}
	}
	return y;
}

// ---- what holds (long in time) and what strikes (wide in frequency): median filters on the spectrogram
inline void separate(const Audio& x, double rate, Audio& holds, Audio& strikes, const Watch& watch = Watch()) {
	const size_t N = 2048, H = N / 2 + 1, C = x.ch.size();
	const int64_t hop = N / 4, frames = (x.size() + (int64_t)N) / hop + 1;
	const Fft fft(N);
	const std::vector<float> w = hann(N);
	Spectrum s;
	const int64_t T = std::max<int64_t>(2, (int64_t)(0.1 * rate / hop)), F = std::max<int64_t>(2, (int64_t)(250.0 * N / rate));
	const int64_t R = 2 * T + 1;
	std::vector<std::vector<float>> mag((size_t)R, std::vector<float>(H, 0.f));  // the frames around the current one
	auto measure = [&](int64_t t) {
		std::vector<float>& m = mag[(size_t)(t % R)];
		std::fill(m.begin(), m.end(), 0.f);
		for (size_t c = 0; t < frames && c < C; ++c) {
			analyse(fft, w, x, c, t * hop - (int64_t)N / 2, s);
			for (size_t k = 0; k < H; ++k)
				m[k] += std::abs(s[k]);
		}
	};
	for (int64_t t = 0; t < T; ++t)
		measure(t);
	holds.resize(C, x.size());
	strikes.resize(C, x.size());
	std::vector<float> v, mask(H);
	auto median = [&]() {
		std::nth_element(v.begin(), v.begin() + (std::ptrdiff_t)(v.size() / 2), v.end());
		return v[v.size() / 2];
	};
	for (int64_t t = 0; t < frames && !watch.stop((double)t / (double)frames); ++t) {
		measure(t + T);
		for (int64_t k = 0; k < (int64_t)H; ++k) {
			v.clear();
			for (int64_t q = t - T; q <= t + T; ++q)
				v.push_back(q < 0 || q >= frames ? 0.f : mag[(size_t)(q % R)][(size_t)k]);
			const float h = median();
			v.clear();
			for (int64_t q = std::max<int64_t>(0, k - F); q <= std::min<int64_t>((int64_t)H - 1, k + F); ++q)
				v.push_back(mag[(size_t)(t % R)][(size_t)q]);
			const float p = median();
			mask[(size_t)k] = h * h / (h * h + p * p + 1e-20f);
		}
		for (size_t c = 0; c < C; ++c) {
			analyse(fft, w, x, c, t * hop - (int64_t)N / 2, s);
			for (size_t k = 0; k < H; ++k)
				s[k] *= mask[k];
			mirror(s);
			fft.run(s, true);
			for (size_t i = 0; i < N; ++i) {
				const int64_t at = t * hop - (int64_t)N / 2 + (int64_t)i;
				if (at >= 0 && at < x.size())
					holds.ch[c][(size_t)at] += s[i].real() * w[i] / 1.5f;
			}
		}
	}
	for (size_t c = 0; c < C; ++c)
		for (size_t i = 0; i < x.ch[c].size(); ++i)
			strikes.ch[c][i] = x.ch[c][i] - holds.ch[c][i];  // together: exactly the source
}
}  // namespace pitch

inline double pitchRatio(double semitones) { return std::pow(2.0, semitones / 12.0); }

// Length of `frames` once transposed
inline double pitchSpeed(double semitones, int mode) { return mode == PITCH_TAPE ? pitchRatio(semitones) : 1.0; }

inline Audio transpose(const Audio& x, double rate, double semitones, int mode, const Watch& watch = Watch()) {
	const double r = pitchRatio(semitones);
	if (mode == PITCH_TAPE)
		return pitch::resample(x, r, (int64_t)std::floor((double)x.size() / r + 0.5), watch);
	size_t unit = 1024;  // about 20 ms
	while ((double)unit < rate * 0.016)
		unit *= 2;
	Audio y;
	if (mode == PITCH_SMOOTH) {
		y = pitch::vocoder(x, r, unit * 8, watch.part(0.f, 0.7f));
	} else if (mode == PITCH_HITS) {
		y = pitch::pieces(x, r, rate, unit * 2, pitch::onsets(x, rate), watch.part(0.f, 0.6f));
	} else {
		Audio holds, strikes;
		pitch::separate(x, rate, holds, strikes, watch.part(0.f, 0.5f));
		y = pitch::vocoder(holds, r, unit * 4, watch.part(0.5f, 0.75f));
		holds = Audio();
		const Audio s = pitch::pieces(strikes, r, rate, unit, pitch::onsets(x, rate), watch.part(0.75f, 0.85f));
		for (size_t c = 0; c < y.ch.size(); ++c)
			for (size_t i = 0; i < y.ch[c].size(); ++i)
				y.ch[c][i] += s.ch[c][i];
	}
	if (watch.stopped())
		return Audio();
	return pitch::resample(y, r, x.size(), watch.part(0.85f, 1.f));
}

}  // namespace tape8
