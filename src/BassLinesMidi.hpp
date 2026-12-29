// BassLines - lecture d'un fichier MIDI standard (.mid) vers une ligne de 64 pas. Sans dependance a Rack.
#pragma once
#include "BassLinesEngine.hpp"
#include <map>
#include <vector>

namespace basslines {

struct MidiNote { uint32_t start, end; int pitch, vel; };

class MidiReader {
public:
	int division = 480;
	std::vector<MidiNote> notes;  // la voix la plus grave du fichier

	bool read(const uint8_t* d, size_t size) {
		notes.clear();
		p = d; end = d + size;
		if (size < 14 || std::memcmp(d, "MThd", 4)) return false;
		p += 4;
		const uint32_t hl = be(4);
		if (hl < 6 || hl > (size_t)(end - p)) return false;
		const uint8_t* next = p + hl;
		be(2);
		be(2);
		division = (int)be(2);
		if (division <= 0 || division >= 0x8000) return false;  // SMPTE : pas de tempo musical
		p = next;
		std::map<int, std::vector<MidiNote>> voices;  // piste x 16 + canal
		for (int track = 0; end - p >= 8 && track < 256; track++) {
			const bool ours = !std::memcmp(p, "MTrk", 4);
			p += 4;
			const uint32_t len = be(4);
			const uint8_t* stop = len > (size_t)(end - p) ? end : p + len;  // fichier tronque : on lit ce qu'il y a
			if (ours) readTrack(stop, track, voices);
			p = stop;
		}
		float best = 1e9f;
		for (auto& v : voices) {
			if (v.first % 16 == 9 && voices.size() > 1) continue;  // batterie
			float m = 0.f;
			for (const MidiNote& n : v.second) m += n.pitch;
			m /= v.second.size();
			if (m < best) { best = m; notes = v.second; }
		}
		std::stable_sort(notes.begin(), notes.end(), [](const MidiNote& a, const MidiNote& b) { return a.start < b.start; });
		return !notes.empty();
	}

private:
	const uint8_t* p = nullptr;
	const uint8_t* end = nullptr;

	uint32_t be(int n) { uint32_t v = 0; while (n-- > 0 && p < end) v = v << 8 | *p++; return v; }
	uint32_t var(const uint8_t* stop) {
		uint32_t v = 0;
		for (int i = 0; i < 4 && p < stop; i++) { const uint8_t b = *p++; v = v << 7 | (b & 0x7f); if (!(b & 0x80)) break; }
		return v;
	}
	void readTrack(const uint8_t* stop, int track, std::map<int, std::vector<MidiNote>>& voices) {
		uint32_t t = 0;
		int status = 0;
		std::map<int, size_t> open;  // canal x 128 + note -> rang + 1
		while (p < stop) {
			t += var(stop);
			if (p >= stop) break;
			if (*p & 0x80) status = *p++;
			if (status == 0xff) {
				if (p < stop) p++;
				const uint32_t l = var(stop);
				p = l > (size_t)(stop - p) ? stop : p + l;
				status = 0;
				continue;
			}
			if (status == 0xf0 || status == 0xf7) {
				const uint32_t l = var(stop);
				p = l > (size_t)(stop - p) ? stop : p + l;
				status = 0;
				continue;
			}
			if (status < 0x80 || status > 0xef) { p++; continue; }  // donnees perdues
			const int kind = status >> 4, ch = status & 15, n = kind == 0xc || kind == 0xd ? 1 : 2;
			if (stop - p < n) { p = stop; break; }
			const int a = p[0] & 0x7f, b = n > 1 ? p[1] & 0x7f : 0;
			p += n;
			if (kind != 8 && kind != 9) continue;
			std::vector<MidiNote>& v = voices[track * 16 + ch];
			size_t& o = open[ch * 128 + a];
			if (o) { v[o - 1].end = t; o = 0; }
			if (kind == 9 && b > 0 && v.size() < 20000) { v.push_back({t, 0xffffffffu, a, b}); o = v.size(); }
		}
		for (auto& v : voices)
			for (MidiNote& n : v.second)
				if (n.end == 0xffffffffu) n.end = std::max(t, n.start + 1);
		for (auto it = voices.begin(); it != voices.end();) { if (it->second.empty()) it = voices.erase(it); else ++it; }
	}
};

// Cale a la double croche, a partir de la premiere mesure qui contient une note ; tonique = premiere note.
// 1, 2 ou 4 mesures lues, repetees pour remplir les 4 mesures.
inline bool midiToLine(const uint8_t* data, size_t size, UserLine& out) {
	MidiReader r;
	if (!r.read(data, size)) return false;
	const double tick = r.division / 4.0;
	auto stepOf = [&](uint32_t t) { return (long)std::floor(t / tick + .5); };
	const long origin = stepOf(r.notes[0].start) / 16 * 16;
	// Une note par pas : la plus grave
	const MidiNote* at[STEPS] = {};
	int last = 0, vmin = 127, vmax = 0;
	for (const MidiNote& n : r.notes) {
		const long i = stepOf(n.start) - origin;
		if (i < 0 || i >= STEPS) continue;
		if (!at[i] || n.pitch < at[i]->pitch) at[i] = &n;
		last = std::max(last, (int)i);
	}
	const int len = last < 16 ? 16 : last < 32 ? 32 : 64;
	int root = -1;
	for (int i = 0; i < STEPS; i++) if (at[i]) {
		if (root < 0) root = at[i]->pitch;
		vmin = std::min(vmin, at[i]->vel); vmax = std::max(vmax, at[i]->vel);
	}
	Step s[STEPS];
	std::fill(s, s + STEPS, makeRest());
	double gate = 0.;
	int gates = 0;
	for (int i = 0; i < len; i++) {
		if (!at[i]) continue;
		const MidiNote& n = *at[i];
		int next = i + 1;
		while (next < len && !at[next]) next++;
		int semi = n.pitch - root;
		while (semi < NOTE_MIN) semi += 12;
		while (semi > NOTE_MAX) semi -= 12;
		// Velocite constante dans le fichier : elle ne dit rien des accents
		const bool flat = vmin == vmax, acc = !flat && n.vel >= 100;
		Step note = makeNote(semi, acc);
		if (!flat) note.vel = (uint8_t)n.vel;
		const double dur = (n.end - n.start) / tick;
		const bool over = next < len && n.end > at[next]->start + tick * .1 && at[next]->start > n.start;
		int held = std::max(1, (int)std::floor(dur + .5));
		held = std::min(held, next - i);
		if (over) {
			// Glisse : la note est tenue jusqu'a la suivante, en pas lies sur la meme hauteur
			for (int k = i; k < next; k++) { s[k] = note; s[k].slide = true; }
			continue;
		}
		s[i] = note;
		for (int k = i + 1; k < i + held; k++) s[k] = makeTie();
		const double part = dur - (held - 1);
		if (part > 0. && part < 1.) { gate += part; gates++; }
	}
	for (int i = len; i < STEPS; i++) s[i] = s[i % len];
	for (int n : {16, 32, 64}) { Step t[STEPS]; std::copy(s, s + STEPS, t); sanitize(t, n); if (n == len) std::copy(t, t + n, s); }
	for (int i = len; i < STEPS; i++) s[i] = s[i % len];
	std::copy(s, s + STEPS, out.s);
	out.gate = (uint8_t)std::max(20, std::min(95, gates ? (int)(gate / gates * 100. + .5) : 80));
	out.used = true;
	return true;
}

// Nom affichable : ASCII, 14 caracteres au plus, sans dossier ni extension
inline void lineNameFromPath(const std::string& path, char* out, size_t size) {
	size_t a = path.find_last_of("/\\");
	a = a == std::string::npos ? 0 : a + 1;
	size_t b = path.rfind('.');
	if (b == std::string::npos || b <= a) b = path.size();
	std::string n;
	for (size_t i = a; i < b && n.size() < 14; i++) {
		const unsigned char c = (unsigned char)path[i];
		if (c >= 32 && c < 127) n += (char)(c == '_' ? ' ' : c);
	}
	std::snprintf(out, size, "%s", n.empty() ? "MIDI" : n.c_str());
}

}  // namespace basslines
