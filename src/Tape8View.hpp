// Tape8View - the knobs and buttons of the eight rows, when they also serve an open group.
// No dependency on Rack. Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
//
// A controller mapped to the rows (MIDI-Map) sets their params all the time. While a group is open its
// eight tracks take the rows, and the controller must drive them. The param of a row is then only the
// place of the physical knob: its moves go to the track in sight, and the value of the row is kept apart
// until knob and value meet again. Values are knob travel, 0 to 1.
#pragma once
#include "Tape8Auto.hpp"

namespace tape8 {

// step() belongs to the audio thread; `loose` and `kept` are read by the GUI too
struct RowKnob {
	std::atomic<bool> loose{false};  // the value of the row is `kept`, not the param
	std::atomic<float> kept{0.f};
	float seen = 0.f;
	uint32_t moves = 0;

	float value(float param) const { return loose.load() ? kept.load() : param; }
	void keep(float v) {
		kept.store(v);
		loose.store(true);
	}
	// The param was set by something that is not a hand: a patch, a preset
	void start(float param, uint32_t count) {
		seen = param;
		moves = count;
	}
	// `target`: value of the track this knob drives in an open group; null: the row itself. True if the
	// target has changed. `quiet`, `count`, `held`: as in AutoInput.
	bool step(float param, bool quiet, uint32_t count, bool held, float* target) {
		quiet = quiet || count != moves;
		moves = count;
		if (quiet || (!target && !loose.load())) {
			seen = param;
			return false;
		}
		if (!(std::fabs(param - seen) > 5e-4f || (param != seen && (param == 0.f || param == 1.f))))
			return false;
		const float from = seen;
		seen = param;
		if (target) {
			if (!loose.load())
				keep(from);
			*target = AutoPlayer::follow(*target, from, param);
			return true;
		}
		const float v = AutoPlayer::follow(kept.load(), from, param);
		kept.store(v);
		if (!held && std::fabs(v - param) < 1e-3f)
			loose.store(false);  // together again
		return false;
	}
};

// R, M or S of a row. Every change of the param is a press, which turns over what is in sight.
struct RowButton {
	std::atomic<bool> flip{false};  // the row is the opposite of its param
	bool seen = false;

	bool on(bool param) const { return param != flip.load(); }
	void set(bool param, bool state) { flip.store(param != state); }
	// `elsewhere`: a group is open, the row must not change. True: pressed
	bool step(bool param, bool elsewhere) {
		if (param == seen)
			return false;
		seen = param;
		if (elsewhere)
			flip.store(!flip.load());
		return true;
	}
};

}  // namespace tape8
