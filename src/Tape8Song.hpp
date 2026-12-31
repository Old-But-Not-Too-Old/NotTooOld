// Tape8Song - the song of Tape 8: bar grid, takes (audio files), clips and their editing rules.
// No dependency on Rack, no file access. Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
#pragma once
#include "Tape8Auto.hpp"
#include "Tape8Pitch.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tape8 {

// The panel has 8 rows. A row holds one track, or a group of 8 (SeqFM, SeqTwine or SeqSampler on one MULTI
// cable). Tracks 0-7 are the rows; group g has tracks ROWS + 8 g to ROWS + 8 g + 7, whatever its row.
static const int ROWS = 8, GROUPS = 3, GROUP_TRACKS = 8;
static const int TRACKS = ROWS + GROUPS * GROUP_TRACKS;  // 32: the bit masks are full
static_assert(TRACKS == AUTO_TRACKS && TRACKS <= 32, "tracks");
inline int firstOf(int group) { return ROWS + group * GROUP_TRACKS; }
inline int groupOfTrack(int t) { return t < ROWS ? -1 : (t - ROWS) / GROUP_TRACKS; }
static const double BPM_MIN = 30.0, BPM_MAX = 300.0;

inline double roundBpm(double b) {
	b = std::floor(b * 100.0 + 0.5) / 100.0;
	return b < BPM_MIN ? BPM_MIN : (b > BPM_MAX ? BPM_MAX : b);
}

// ------------------------------------------------------------------ grid
// Every position is computed from the start of the song, never added step by step: no drift.
struct Grid {
	double beat = 24000.0;  // samples per beat (quarter note), not an integer in general
	int beats = 4;          // beats per bar

	Grid() {}
	Grid(double sampleRate, double bpm, int beatsPerBar) : beat(sampleRate * 60.0 / bpm), beats(beatsPerBar) {}

	// k-th line of a grid of `div` lines per beat
	int64_t line(int64_t k, int div) const { return (int64_t)std::floor((double)k * beat / div + 0.5); }
	int64_t bar(int64_t b) const { return line(b * beats, 1); }
	// first line at or after pos
	int64_t nextLine(int64_t pos, int div) const {
		int64_t k = (int64_t)std::floor((double)pos * div / beat) - 1;
		if (k < 0)
			k = 0;
		while (line(k, div) < pos)
			++k;
		return k;
	}
	// line at or before pos
	int64_t lineAt(int64_t pos, int div) const {
		const int64_t k = nextLine(pos, div);
		return line(k, div) == pos || k == 0 ? k : k - 1;
	}
	int64_t barAt(int64_t pos) const { return lineAt(pos, 1) / beats; }
	int64_t nextBar(int64_t pos) const { return (nextLine(pos, 1) + beats - 1) / beats; }
};

// ------------------------------------------------------------------ peaks (waveform display)
struct Peak {
	int16_t lo = 0, hi = 0;
};
static const int PEAK_FRAMES = 256;  // fine level; the coarse one has 16 times fewer entries
static const int PEAK_COARSE = 16;

struct Peaks {
	std::vector<Peak> fine, coarse;

	void add(const Peak& p) {
		if (fine.size() % PEAK_COARSE == 0)
			coarse.push_back(p);
		Peak& c = coarse.back();
		c.lo = std::min(c.lo, p.lo);
		c.hi = std::max(c.hi, p.hi);
		fine.push_back(p);
	}
	// Extremes of the frames [a, b)
	Peak range(int64_t a, int64_t b) const {
		const bool big = b - a >= 2 * PEAK_FRAMES * PEAK_COARSE;
		const std::vector<Peak>& v = big ? coarse : fine;
		const int64_t step = big ? PEAK_FRAMES * PEAK_COARSE : PEAK_FRAMES;
		Peak r;
		int64_t i = std::max<int64_t>(a, 0) / step;
		const int64_t e = std::min<int64_t>((int64_t)v.size(), std::max(i + 1, (b + step - 1) / step));
		if (i >= e)
			return r;
		r = v[(size_t)i];
		for (++i; i < e; ++i) {
			r.lo = std::min(r.lo, v[(size_t)i].lo);
			r.hi = std::max(r.hi, v[(size_t)i].hi);
		}
		return r;
	}
	void clear() {
		fine.clear();
		coarse.clear();
	}
};

// Samples -> peaks, one list per channel; the second one stays empty for a mono take
struct PeakBuilder {
	bool stereo = false;
	float lo[2] = {}, hi[2] = {};
	int n = 0;
	static int16_t q(float x) { return (int16_t)(x >= 1.f ? 32767.f : x <= -1.f ? -32767.f : x * 32767.f); }
	void add(float l, float r, std::vector<Peak>* out) {
		const float x[2] = {l, r};
		for (int c = 0; c < (stereo ? 2 : 1); ++c) {
			lo[c] = n ? std::min(lo[c], x[c]) : x[c];
			hi[c] = n ? std::max(hi[c], x[c]) : x[c];
		}
		if (++n == PEAK_FRAMES)
			flush(out);
	}
	void flush(std::vector<Peak>* out) {
		if (!n)
			return;
		for (int c = 0; c < (stereo ? 2 : 1); ++c) {
			Peak p;
			p.lo = q(lo[c]);
			p.hi = q(hi[c]);
			out[c].push_back(p);
		}
		n = 0;
	}
};

// ------------------------------------------------------------------ takes and clips
struct Take {
	std::string file;    // name inside the audio folder
	int channels = 2;
	int64_t frames = 0;
	bool missing = false;    // file not found
	bool peaksReady = false;
	Peaks peaks, right;      // left or mono; right: empty if mono

	bool twoPeaks() const { return !right.fine.empty(); }
	void addPeaks(const std::vector<Peak>* v) {
		for (const Peak& p : v[0])
			peaks.add(p);
		for (const Peak& p : v[1])
			right.add(p);
	}
	Peak range(int64_t a, int64_t b) const {  // both channels together
		Peak p = peaks.range(a, b);
		if (twoPeaks()) {
			const Peak r = right.range(a, b);
			p.lo = std::min(p.lo, r.lo);
			p.hi = std::max(p.hi, r.hi);
		}
		return p;
	}
};
typedef std::shared_ptr<Take> TakeRef;

// A piece of a take placed on the timeline. Editing never touches the file.
struct Clip {
	TakeRef take;
	int64_t start = 0;   // on the timeline
	int64_t offset = 0;  // first frame inside the take
	int64_t length = 0;
	int64_t fadeIn = 0, fadeOut = 0;  // frames; 0 = only the very short one that avoids clicks
	float gain = 1.f;
	uint32_t id = 0;     // given by Song::place, for the selection
	std::string name;
	// Transposed: `take` was calculated from `origin`, starting at its frame `originFrom`
	TakeRef origin;
	int64_t originFrom = 0;
	float pitch = 0.f;   // semitones
	int pitchMode = PITCH_BALANCED;
	// Grouped: the clips its source was made from, starts counted from the first frame of that file, and
	// the gain that undoes the reduction it was written with
	std::shared_ptr<const std::vector<Clip>> parts;
	float partsGain = 1.f;

	int64_t end() const { return start + length; }
	const TakeRef& source() const { return origin ? origin : take; }
	// Frame of the original recording heard at frame `i` of `take`
	double sourceAt(int64_t i) const { return origin ? (double)originFrom + (double)i * pitchSpeed(pitch, pitchMode) : (double)i; }
	// `next` goes on exactly where this clip stops, in the same file (after a split): no fade between them
	bool continuedBy(const Clip& next) const {
		return next.take == take && next.start == end() && next.offset == offset + length && fadeOut == 0 && next.fadeIn == 0 && gain == next.gain;
	}
	bool operator==(const Clip& c) const {
		return take == c.take && start == c.start && offset == c.offset && length == c.length && fadeIn == c.fadeIn && fadeOut == c.fadeOut && gain == c.gain &&
		       pitch == c.pitch && pitchMode == c.pitchMode && parts == c.parts;
	}
	void fitFades() {
		fadeIn = std::max<int64_t>(0, std::min(fadeIn, length));
		fadeOut = std::max<int64_t>(0, std::min(fadeOut, length - fadeIn));
	}
};

struct Track {
	std::string name;
	int color = 0;
	std::vector<Clip> clips;  // sorted by start, never overlapping
	Curve autos[AUTOS];       // automation
};

struct Placed {
	int track = 0;
	Clip clip;
	AutoSeg autos[AUTOS];  // automation under it, if asked for
	bool block() const { return !clip.take; }  // no clip: the place of a block of a closed group, `track` is its row
};
typedef std::vector<uint32_t> Ids;
inline bool has(const Ids& ids, uint32_t id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

// What an undo puts back
struct Snapshot {
	std::vector<Clip> clips[TRACKS];
	Curve autos[TRACKS][AUTOS];
	int groupAt[ROWS] = {-1, -1, -1, -1, -1, -1, -1, -1};
	std::vector<Mark> marks;
	uint32_t rate = 0;
	double bpm = 0.0;  // 0 = unchanged
	bool sameClips(const Snapshot& s) const {
		for (int t = 0; t < TRACKS; ++t)
			if (!(clips[t] == s.clips[t]))
				return false;
		return true;
	}
	bool same(const Snapshot& s) const {
		if (!(marks == s.marks))
			return false;
		for (int t = 0; t < TRACKS; ++t) {
			if (!(clips[t] == s.clips[t]))
				return false;
			for (int p = 0; p < AUTOS; ++p)
				if (!(autos[t][p] == s.autos[t][p]))
					return false;
		}
		return true;
	}
};

struct Song {
	Track tracks[TRACKS];
	int groupAt[ROWS];        // group shown in each row, -1: a normal track
	std::vector<Mark> marks;  // in order, one per position; they stay where they are when clips move
	uint32_t rate = 0;       // sample rate of the project, 0 = nothing recorded yet
	std::string folder;      // audio folder, empty = nothing recorded yet
	uint32_t version = 1;    // changes with every edit
	uint32_t nextId = 1;
	double beat = 24000.0;                // samples per beat, and
	float manual[TRACKS][AUTOS] = {};     // knobs: kept up to date by the owner before an edit
	bool follow = true;                   // automation goes with the clips

	Song() {
		for (int t = 0; t < TRACKS; ++t) {
			tracks[t].name = t < ROWS ? std::string("TRACK ") + (char)('1' + t) : std::string(1, (char)('A' + (t - ROWS) % GROUP_TRACKS));
			tracks[t].color = t % ROWS;
			if (t >= ROWS) {  // no knob of their own yet: 0 dB, in the middle
				manual[t][AUTO_VOL] = 0.70710678f;
				manual[t][AUTO_PAN] = 0.5f;
			}
		}
		std::fill(groupAt, groupAt + ROWS, -1);
	}
	// ---- groups of 8 tracks
	int rowOfGroup(int g) const {
		for (int r = 0; r < ROWS; ++r)
			if (g >= 0 && groupAt[r] == g)
				return r;
		return -1;
	}
	int rowOf(int t) const { return t < ROWS ? t : rowOfGroup(groupOfTrack(t)); }  // -1: a group that is not used
	bool used(int t) const { return t < ROWS ? groupAt[t] < 0 : rowOf(t) >= 0; }
	bool groupEmpty(int g) const {
		for (int k = 0; k < GROUP_TRACKS; ++k)
			if (!tracks[firstOf(g) + k].clips.empty())
				return false;
		return true;
	}
	bool rowEmpty(int r) const { return groupAt[r] < 0 ? tracks[r].clips.empty() : groupEmpty(groupAt[r]); }
	int freeGroup() const {
		for (int g = 0; g < GROUPS; ++g)
			if (rowOfGroup(g) < 0)
				return g;
		return -1;
	}
	// Only a row without clips changes: nothing can be lost
	bool makeGroup(int r) {
		const int g = freeGroup();
		if (g < 0 || groupAt[r] >= 0 || !rowEmpty(r))
			return false;
		groupAt[r] = g;
		for (int k = 0; k < GROUP_TRACKS; ++k)
			for (Curve& c : tracks[firstOf(g) + k].autos)
				c.clear();
		++version;
		return true;
	}
	bool dropGroup(int r) {
		if (groupAt[r] < 0 || !rowEmpty(r))
			return false;
		groupAt[r] = -1;
		++version;
		return true;
	}
	// Full name of a track, for files and clips: "SEQTWINE_C"
	std::string label(int t, char between = '_') const {
		const int r = rowOf(t);
		return t < ROWS || r < 0 ? tracks[t].name : tracks[r].name + between + tracks[t].name;
	}
	// What is seen and moved as one clip when the group is closed: all the clips that overlap from track to
	// track. Two takes end to end stay apart, as no clip goes across; `slack` forgives a few samples (less
	// for tiny clips).
	typedef std::pair<int64_t, int64_t> Span;
	enum { SLACK = 48 };
	std::vector<Span> blocks(int g, int64_t slack = SLACK) const {
		std::vector<Span> all, out;
		for (int k = 0; k < GROUP_TRACKS; ++k)
			for (const Clip& c : tracks[firstOf(g) + k].clips)
				all.push_back(std::make_pair(c.start, c.end()));
		std::sort(all.begin(), all.end());
		for (const auto& c : all)
			if (!out.empty() && out.back().second - c.first > std::min(slack, std::min(c.second - c.first, out.back().second - out.back().first) / 2))
				out.back().second = std::max(out.back().second, c.second);
			else
				out.push_back(c);
		return out;
	}
	Ids blockIds(int g, const Span& s) const {
		Ids out;
		for (int k = 0; k < GROUP_TRACKS; ++k)
			for (const Clip& c : tracks[firstOf(g) + k].clips)
				if (c.start >= s.first && c.end() <= s.second)
					out.push_back(c.id);
		return out;
	}
	// The block drawn and grabbed as one clip: its fades are those of the clips at its edges
	Clip blockClip(int g, const Span& s) const {
		Clip b;
		b.start = s.first;
		b.length = s.second - s.first;
		for (int k = 0; k < GROUP_TRACKS; ++k)
			for (const Clip& c : tracks[firstOf(g) + k].clips) {
				if (c.start >= s.first && c.start <= s.first + SLACK)
					b.fadeIn = std::max(b.fadeIn, c.fadeIn);
				if (c.end() <= s.second && c.end() >= s.second - SLACK)
					b.fadeOut = std::max(b.fadeOut, c.fadeOut);
			}
		return b;
	}
	// Blocks of a group with all their clips in `ids`
	std::vector<Span> wholeBlocks(int g, Ids ids) const {
		std::vector<Span> out;
		std::sort(ids.begin(), ids.end());
		for (const Span& b : blocks(g)) {
			const Ids v = blockIds(g, b);
			if (!v.empty() && std::all_of(v.begin(), v.end(), [&](uint32_t id) { return std::binary_search(ids.begin(), ids.end(), id); }))
				out.push_back(b);
		}
		return out;
	}
	// Selection in closed groups, where a block goes as one: those touched are taken whole (`grow`), or
	// those not whole are left
	Ids byBlocks(const Ids& ids, bool grow) const {
		Ids sorted = ids, out;
		std::sort(sorted.begin(), sorted.end());
		for (int t = 0; t < ROWS; ++t)
			for (const Clip& c : tracks[t].clips)
				if (std::binary_search(sorted.begin(), sorted.end(), c.id))
					out.push_back(c.id);
		for (int g = 0; g < GROUPS; ++g)
			for (const Span& b : blocks(g)) {
				const Ids v = blockIds(g, b);
				const size_t n = (size_t)std::count_if(v.begin(), v.end(), [&](uint32_t id) { return std::binary_search(sorted.begin(), sorted.end(), id); });
				if (grow ? n > 0 : n == v.size())
					out.insert(out.end(), v.begin(), v.end());
			}
		return out;
	}
	// Moves one edge of a block. Inwards, everything beyond it is cut; outwards, the clips at this edge are
	// pulled out as far as their recordings go, and what they run over is replaced on the eight tracks.
	void trimBlock(int g, const Span& s, bool left, int64_t at) {
		const Ids ids = blockIds(g, s);
		at = left ? std::min(at, s.second - 1) : std::max(at, s.first + 1);
		Ids gone, pulled;
		if (left ? at > s.first : at < s.second) {
			for (uint32_t id : ids) {
				const Clip* c = find(id);
				if (left ? c->end() <= at : c->start >= at)
					gone.push_back(id);
				else if (left ? c->start < at : c->end() > at)
					pulled.push_back(id);
			}
			remove(gone);
		} else {
			int64_t reach = left ? s.first : s.second;
			for (uint32_t id : ids) {
				const Clip* c = find(id);
				if (left ? c->start > s.first + SLACK : c->end() < s.second - SLACK)
					continue;
				pulled.push_back(id);
				reach = left ? std::min(reach, std::max(at, std::max<int64_t>(0, c->start - c->offset)))
				             : std::max(reach, std::min(at, c->start + c->take->frames - c->offset));
			}
			for (int k = 0; k < GROUP_TRACKS; ++k)
				clearRange(firstOf(g) + k, left ? reach : s.second, left ? s.first : reach);
		}
		for (uint32_t id : pulled)
			trim(id, left, at);
	}
	// Fade of a block, on the clips at that edge
	void fadeBlock(int g, const Span& s, bool in, int64_t length) {
		for (uint32_t id : blockIds(g, s)) {
			Clip* c = find(id);
			if (in ? c->start > s.first + SLACK : c->end() < s.second - SLACK)
				continue;
			int64_t &one = in ? c->fadeIn : c->fadeOut, &other = in ? c->fadeOut : c->fadeIn;
			one = std::max<int64_t>(0, std::min(length, c->length));
			other = std::min(other, c->length - one);
		}
		++version;
	}
	bool empty() const {
		for (int t = 0; t < TRACKS; ++t)
			if (!tracks[t].clips.empty())
				return false;
		return true;
	}
	int64_t length() const {
		int64_t e = 0;
		for (int t = 0; t < TRACKS; ++t)
			if (!tracks[t].clips.empty())
				e = std::max(e, tracks[t].clips.back().end());
		return e;
	}
	// Empties [a, b) on a track; what sticks out on either side stays.
	void clearRange(int t, int64_t a, int64_t b) {
		std::vector<Clip> out;
		for (const Clip& c : tracks[t].clips) {
			if (c.end() <= a || c.start >= b) {
				out.push_back(c);
				continue;
			}
			if (c.start < a) {
				Clip l = c;
				l.length = a - c.start;
				l.fadeOut = 0;
				l.fitFades();
				out.push_back(l);
			}
			if (c.end() > b) {
				Clip r = c;
				r.offset += b - c.start;
				r.length = c.end() - b;
				r.start = b;
				r.fadeIn = 0;
				r.fitFades();
				if (c.start < a)
					r.id = nextId++;  // the left part keeps the identity
				out.push_back(r);
			}
		}
		tracks[t].clips.swap(out);
		++version;
	}
	// The one rule of the timeline: a clip replaces what it covers.
	uint32_t place(int t, Clip c) {
		if (c.length <= 0)
			return 0;
		c.fitFades();
		c.id = nextId++;
		clearRange(t, c.start, c.end());
		std::vector<Clip>& v = tracks[t].clips;
		size_t i = 0;
		while (i < v.size() && v[i].start < c.start)
			++i;
		v.insert(v.begin() + (std::ptrdiff_t)i, c);
		return c.id;
	}

	// ---- editing
	Clip* find(uint32_t id, int* track = nullptr) {
		for (int t = 0; t < TRACKS; ++t)
			for (Clip& c : tracks[t].clips)
				if (c.id == id) {
					if (track)
						*track = t;
					return &c;
				}
		return nullptr;
	}
	AutoSeg autoUnder(int t, int a, const Clip& c) const { return curve::extract(tracks[t].autos[a], c.start / beat, c.end() / beat, a == AUTO_MUTE); }
	// `closed`: the groups are seen as rows; their blocks come first, with the automation of the row
	std::vector<Placed> get(Ids ids, bool autos = false, bool closed = false) const {
		std::vector<Placed> v;
		for (int g = 0; closed && g < GROUPS; ++g)
			for (const Span& b : wholeBlocks(g, ids)) {
				Placed p;
				p.track = rowOfGroup(g);
				p.clip = blockClip(g, b);
				for (int a = 0; autos && p.track >= 0 && a < AUTOS; ++a)
					p.autos[a] = autoUnder(p.track, a, p.clip);
				v.push_back(p);
			}
		std::sort(ids.begin(), ids.end());
		for (int t = 0; t < TRACKS; ++t)
			for (const Clip& c : tracks[t].clips)
				if (std::binary_search(ids.begin(), ids.end(), c.id)) {
					Placed p;
					p.track = t;
					p.clip = c;
					for (int a = 0; autos && a < AUTOS; ++a)
						p.autos[a] = autoUnder(t, a, c);
					v.push_back(p);
				}
		return v;
	}
	void remove(const Ids& ids) {
		for (int t = 0; t < TRACKS; ++t) {
			std::vector<Clip>& v = tracks[t].clips;
			v.erase(std::remove_if(v.begin(), v.end(), [&](const Clip& c) { return has(ids, c.id); }), v.end());
		}
		++version;
	}
	// Puts copies on the timeline, moved by dt samples and dTrack tracks; returns the new identities.
	Ids paste(const std::vector<Placed>& v, int64_t dt, int dTrack = 0) {
		Ids out;
		for (const Placed& p : v) {
			const int t = p.track + dTrack;
			Clip c = p.clip;
			c.start = std::max<int64_t>(0, c.start + dt);
			if (p.block()) {  // the rule again: a block replaces what it covers, on the eight tracks
				if (t < 0 || t >= ROWS || groupAt[t] < 0)
					continue;
				for (int k = 0; k < GROUP_TRACKS; ++k)
					clearRange(firstOf(groupAt[t]) + k, c.start, c.end());
			} else {
				if (t < 0 || t >= TRACKS || !used(t))
					continue;
				out.push_back(place(t, c));
			}
			for (int a = 0; follow && a < AUTOS; ++a)
				if (p.autos[a].has)  // cut to the clip: the tempo may have changed since it was copied
					setAuto(t, a, c.start / beat, c.end() / beat, curve::shifted(curve::extract(p.autos[a].c, 0.0, c.length / beat, a == AUTO_MUTE).c, c.start / beat));
		}
		return out;
	}
	Ids move(const Ids& ids, int64_t dt, int dTrack, bool copy) {
		const std::vector<Placed> v = get(ids, true);
		std::vector<Placed> to = v;
		for (Placed& p : to)
			p.track += dTrack;
		return move(v, to, dt, copy);
	}
	// `to`: the same ones, on the tracks where they go
	Ids move(const std::vector<Placed>& from, const std::vector<Placed>& to, int64_t dt, bool copy) {
		if (!copy) {
			Ids ids;
			for (const Placed& p : from)
				if (!p.block())
					ids.push_back(p.clip.id);
			remove(ids);
			for (const Placed& p : from)  // where they were, the values at both ends are simply joined
				for (int a = 0; follow && a < AUTOS; ++a)
					if (p.autos[a].has) {
						const double b = p.clip.start / beat;
						setAuto(p.track, a, b, p.clip.end() / beat, a == AUTO_MUTE ? Curve(1, AutoPoint(b, curve::at(tracks[p.track].autos[a], b, true, false, manual[p.track][a]))) : Curve());
					}
		}
		return paste(to, dt);
	}
	// ---- automation, times in beats
	void setAuto(int t, int p, double a, double b, const Curve& seg, bool resume = true) {
		Curve& c = tracks[t].autos[p];
		c = curve::replace(c, a, b, seg, p == AUTO_MUTE, manual[t][p], resume);
		++version;
	}
	bool hasAuto(int p) const {
		for (int t = 0; t < TRACKS; ++t)
			if (!tracks[t].autos[p].empty())
				return true;
		return false;
	}
	static int64_t blockStart(const std::vector<Placed>& v) {
		int64_t a = INT64_MAX;
		for (const Placed& p : v)
			a = std::min(a, p.clip.start);
		return a;
	}
	static int64_t blockEnd(const std::vector<Placed>& v) {
		int64_t b = 0;
		for (const Placed& p : v)
			b = std::max(b, p.clip.end());
		return b;
	}
	bool split(uint32_t id, int64_t at) {
		int t;
		Clip* c = find(id, &t);
		if (!c || at <= c->start || at >= c->end())
			return false;
		Clip r = *c;
		r.id = nextId++;
		r.offset += at - c->start;
		r.start = at;
		r.length = c->end() - at;
		r.fadeIn = 0;
		r.fitFades();
		c->length = at - c->start;
		c->fadeOut = 0;
		c->fitFades();
		std::vector<Clip>& v = tracks[t].clips;
		v.insert(v.begin() + (c - v.data()) + 1, r);
		++version;
		return true;
	}
	// Moves one edge of a clip, within the audio recorded; the neighbours it runs over are cut.
	void trim(uint32_t id, bool left, int64_t at) {
		int t;
		Clip* f = find(id, &t);
		if (!f)
			return;
		Clip c = *f;
		if (left) {
			at = std::max(std::max<int64_t>(0, c.start - c.offset), std::min(at, c.end() - 1));
			c.offset += at - c.start;
			c.length -= at - c.start;
			c.start = at;
		} else {
			at = std::min(c.start + c.take->frames - c.offset, std::max(at, c.start + 1));
			c.length = at - c.start;
		}
		c.fitFades();
		remove(Ids(1, id));
		const uint32_t n = place(t, c);
		find(n)->id = id;
	}

	// The clip plays `made`, calculated from frame `from` of its source; pitch 0: the source itself. It keeps
	// its place and what it plays. Longer than before (tape), it stops at the next clip.
	bool transpose(uint32_t id, const TakeRef& made, int64_t from, float pitch, int mode) {
		int t;
		Clip* c = find(id, &t);
		if (!c)
			return false;
		const double a = c->sourceAt(c->offset), b = c->sourceAt(c->offset + c->length);
		const TakeRef source = c->source();
		c->pitch = pitch;
		c->pitchMode = mode;
		const bool plain = pitch == 0.f;
		c->take = plain ? source : made;
		c->origin = plain ? TakeRef() : source;
		c->originFrom = plain ? 0 : from;
		const double speed = plain ? 1.0 : pitchSpeed(pitch, mode);
		c->offset = std::max<int64_t>(0, std::min(c->take->frames - 1, (int64_t)std::floor((a - (double)c->originFrom) / speed + 0.5)));
		c->length = std::min(c->take->frames - c->offset, (int64_t)std::floor((b - a) / speed + 0.5));
		const std::vector<Clip>& v = tracks[t].clips;
		const size_t next = (size_t)(c - v.data()) + 1;
		if (next < v.size())
			c->length = std::min(c->length, v[next].start - c->start);
		c->length = std::max<int64_t>(1, c->length);
		c->fitFades();
		++version;
		return true;
	}

	// ---- groups
	// First and last clip of a track among `ids`: what lies between them goes with them
	bool groupRange(int t, const Ids& ids, int64_t& a, int64_t& b) const {
		int n = 0;
		for (const Clip& c : tracks[t].clips)
			if (has(ids, c.id)) {
				if (!n++)
					a = c.start;
				b = c.end();
			}
		return n > 1;
	}
	std::vector<Clip> between(int t, int64_t a, int64_t b) const {
		std::vector<Clip> v;
		for (const Clip& c : tracks[t].clips)
			if (c.start >= a && c.end() <= b)
				v.push_back(c);
		return v;
	}
	// `parts` (as given by between) become one clip that plays `made`, the same passage written to a file
	uint32_t group(int t, const std::vector<Clip>& parts, const TakeRef& made, float gain) {
		Clip g;
		g.take = made;
		g.start = parts.front().start;
		g.length = parts.back().end() - g.start;
		g.gain = g.partsGain = gain;
		g.name = parts.front().name;
		std::shared_ptr<std::vector<Clip>> v = std::make_shared<std::vector<Clip>>(parts);
		for (Clip& c : *v)
			c.start -= g.start;
		g.parts = v;
		return place(t, g);
	}
	// Puts the parts back where the group is now, within what it shows; its volume and fades go with them.
	Ids ungroup(uint32_t id) {
		Ids out;
		int t;
		const Clip* f = find(id, &t);
		if (!f || !f->parts || f->origin)  // transposed: its parts are not
			return out;
		const Clip g = *f;
		remove(Ids(1, id));
		const int64_t zero = g.start - g.offset;
		for (Clip c : *g.parts) {
			c.start += zero;
			const int64_t a = std::max(c.start, g.start), b = std::min(c.end(), g.end());
			if (a >= b)
				continue;
			if (a > c.start) {
				c.offset += a - c.start;
				c.fadeIn = std::max<int64_t>(0, c.fadeIn - (a - c.start));
			}
			if (b < c.end())
				c.fadeOut = std::max<int64_t>(0, c.fadeOut - (c.end() - b));
			c.start = a;
			c.length = b - a;
			c.gain = std::min(4.f, c.gain * (g.gain == g.partsGain ? 1.f : g.gain / g.partsGain));
			if (g.fadeIn > a - g.start)
				c.fadeIn = std::max(c.fadeIn, g.fadeIn - (a - g.start));
			if (g.fadeOut > g.end() - b)
				c.fadeOut = std::max(c.fadeOut, g.fadeOut - (g.end() - b));
			out.push_back(place(t, c));
		}
		return out;
	}

	Snapshot snapshot() const {
		Snapshot s;
		for (int t = 0; t < TRACKS; ++t)
			s.clips[t] = tracks[t].clips;
		for (int t = 0; t < TRACKS; ++t)
			for (int p = 0; p < AUTOS; ++p)
				s.autos[t][p] = tracks[t].autos[p];
		std::copy(groupAt, groupAt + ROWS, s.groupAt);
		s.marks = marks;
		s.rate = rate;
		return s;
	}
	void restore(const Snapshot& s) {
		for (int t = 0; t < TRACKS; ++t)
			tracks[t].clips = s.clips[t];
		for (int t = 0; t < TRACKS; ++t)
			for (int p = 0; p < AUTOS; ++p)
				tracks[t].autos[p] = s.autos[t][p];
		// The groups are not undone themselves, but clips that come back need their row as it was
		for (int r = 0; r < ROWS; ++r) {
			if (groupAt[r] >= 0 && !tracks[r].clips.empty())
				groupAt[r] = -1;
			const int g = s.groupAt[r];
			if (g < 0 || groupEmpty(g) || groupAt[r] == g)
				continue;
			const int now = rowOfGroup(g);
			if (now >= 0)
				groupAt[now] = -1;
			groupAt[r] = g;
		}
		marks = s.marks;
		rate = s.rate;
		++version;
	}
	// ---- pattern markers
	// The one in force at a sixteenth note, NULL before the first
	const Mark* markAt(int at) const {
		const Mark* m = NULL;
		for (const Mark& k : marks)
			if (k.at <= at)
				m = &k;
		return m;
	}
	void removeMark(int at) {
		marks.erase(std::remove_if(marks.begin(), marks.end(), [at](const Mark& m) { return m.at == at; }), marks.end());
		++version;
	}
	void setMark(int at, int pattern) {  // replaces the one that was there
		at = std::max(0, at);
		removeMark(at);
		size_t i = 0;
		while (i < marks.size() && marks[i].at < at)
			++i;
		marks.insert(marks.begin() + (std::ptrdiff_t)i, Mark(at, std::max(1, std::min(PATTERNS, pattern))));
	}
	void moveMark(int from, int to) {
		const Mark* m = markAt(from);
		if (!m || m->at != from || to == from)
			return;
		const int p = m->pattern;
		removeMark(from);
		setMark(to, p);
	}
	void removeClips() {
		for (int t = 0; t < TRACKS; ++t)
			tracks[t].clips.clear();
		++version;
	}
	// New tempo: clips keep their place in bars, their audio is not stretched. When the tempo goes up,
	// a clip that now runs into the next one is shortened (its file still has the rest).
	void retime(const Grid& from, const Grid& to) {
		for (int t = 0; t < TRACKS; ++t) {
			std::vector<Clip>& v = tracks[t].clips;
			for (Clip& c : v)
				c.start = (int64_t)std::floor((double)c.start * to.beat / from.beat + 0.5);
			for (size_t i = 0; i + 1 < v.size(); ++i)
				v[i].length = std::min(v[i].length, v[i + 1].start - v[i].start);
			for (Clip& c : v)
				c.fitFades();
			v.erase(std::remove_if(v.begin(), v.end(), [](const Clip& c) { return c.length <= 0; }), v.end());
		}
		++version;
	}
};

}  // namespace tape8
