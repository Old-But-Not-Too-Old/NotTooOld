// Sequencer Lab - control layer: 16 knobs, 8 mode pads and 4 arrow buttons -> edits of the sequence.
// Edit modes, pickup, short / long presses. The knobs are read as positions (0..127): the module
// never moves them, so a MIDI mapping that keeps re-sending the same value changes nothing.
// Spec: docs/Specs/SequencerLab_Specs.md (sections 1, 2, 7). Pure C++11, no Rack dependency.
// License: GPL-3.0-or-later
#pragma once
#include "SequencerLabEngine.hpp"

namespace seqlab {

constexpr int NUM_KNOBS = 16;
constexpr int NUM_PADS = 8;
enum Arrow { A_UP, A_DOWN, A_LEFT, A_RIGHT, NUM_ARROWS };

constexpr double LONG_PRESS = 0.4;
constexpr double POPUP_TIME = 1.0;

enum Event { EV_RUN_TOGGLE = 1, EV_RESET = 2 };

// messages shown on the screen after a whole-mode edit
enum Message { MSG_NONE, MSG_INIT, MSG_RANDOM, MSG_UNDO, MSG_REDO, MSG_NO_UNDO };
constexpr double MESSAGE_TIME = 1.2;

struct Controller {
	Model* m = nullptr;
	bool pickup = true;  // false = jump

	int selected = M_NOTE;  // mode being edited (includes a temporary mode)
	int page = 0;           // 0..3

	// pads
	bool padDown[NUM_PADS] = {};
	int padsHeld = 0;
	int prevMode = M_NOTE;
	double firstPress = 0.0;

	// arrows
	bool arrowDown[NUM_ARROWS] = {};
	bool arrowLong[NUM_ARROWS] = {};  // long press reached, or used in a combination: no short action

	// combinations: hold <| or |> then press a pad (init / randomize that mode), <| + |> = undo
	bool padCombo[NUM_PADS] = {};  // this pad was pressed as part of a combination
	Model undoBuf;                 // steps before the last whole-mode edit (after an undo: the redo)
	bool undoValid = false;
	bool undone = false;
	uint32_t rng = 0x2545F491u;    // xorshift32 state for randomize (never 0)

	// screen message
	int msg = MSG_NONE;
	int msgMode = 0;
	double msgTime = -10.0;
	double arrowTime[NUM_ARROWS] = {};

	// pickup
	bool caught[NUM_KNOBS] = {};
	int lastIdx[NUM_KNOBS];

	// events for the glue (EV_*), cleared by the glue
	int events = 0;

	// value pop-up for the screen
	int popKnob = -1;
	int popMode = 0, popPage = 0;
	bool popCaught = true;
	int popKnobIdx = 0;     // index the knob points at (when not caught)
	double popTime = -10.0;

	double now = 0.0;

	explicit Controller(Model* model = nullptr) : m(model) {
		uncatchAll();
	}

	bool temporary() const {
		return padsHeld > 0 && now - firstPress >= LONG_PRESS;
	}
	bool popupVisible() const {
		return popKnob >= 0 && now - popTime < POPUP_TIME;
	}
	bool messageVisible() const {
		return msg != MSG_NONE && now - msgTime < MESSAGE_TIME;
	}

	void message(int kind, int mode) {
		msg = kind;
		msgMode = mode;
		msgTime = now;
		popKnob = -1;
	}

	// ---- whole-mode edits on the 64 steps (GLOBAL: nothing)
	void initMode(int mode) {
		editMode(mode, false);
	}
	void randomizeMode(int mode) {
		editMode(mode, true);
	}
	void editMode(int mode, bool random) {
		if (mode < 0 || mode >= M_GLOBAL)
			return;
		undoBuf.copySteps(*m);
		undoValid = true;
		undone = false;
		if (random) {
			if (rng == 0)
				rng = 0x2545F491u;
			m->randomizeMode(mode, rng);
		} else {
			m->initMode(mode);
		}
		if (mode == selected)
			uncatchAll();
		message(random ? MSG_RANDOM : MSG_INIT, mode);
	}
	// all the steps of every mode back to their defaults (msgMode -1 = all)
	void initAll() {
		undoBuf.copySteps(*m);
		undoValid = true;
		undone = false;
		m->initSteps();
		if (selected != M_GLOBAL)
			uncatchAll();
		message(MSG_INIT, -1);
	}
	// undo the last whole-mode edit; a second undo redoes it
	void undo() {
		if (!undoValid) {
			message(MSG_NO_UNDO, selected);
			return;
		}
		m->swapSteps(undoBuf);
		undone = !undone;
		if (selected != M_GLOBAL)
			uncatchAll();
		message(undone ? MSG_UNDO : MSG_REDO, selected);
	}

	void uncatchAll() {
		for (int k = 0; k < NUM_KNOBS; ++k) {
			caught[k] = false;
			lastIdx[k] = -1;
		}
	}

	void setMode(int mode) {
		if (mode != selected) {
			selected = mode;
			uncatchAll();
		}
	}

	void setPage(int p) {
		p = clampi(p, 0, NUM_PAGES - 1);
		if (p != page) {
			page = p;
			if (selected != M_GLOBAL)
				uncatchAll();
		}
	}

	// ---- knob k (0..15) moved to position pos (0..127)
	void knob(int k, int pos) {
		if (k < 0 || k >= NUM_KNOBS)
			return;
		const int mode = selected;
		const int n = m->count(mode, k), c = m->center(mode, k);
		const int idx = ccToIndex(pos, n, c);
		const int target = m->index(mode, k, page);
		bool set;
		if (!pickup || caught[k]) {
			set = true;
			caught[k] = true;
		} else {
			const int last = lastIdx[k];
			set = idx == target || (last >= 0 && (last - target) * (idx - target) < 0);
			caught[k] = set;
		}
		lastIdx[k] = idx;
		if (set && idx != target)
			m->setIndex(mode, k, page, idx);
		popKnob = k;
		popMode = mode;
		popPage = page;
		popCaught = set;
		popKnobIdx = idx;
		popTime = now;
	}

	// ---- pads: mode at once; a long press makes it temporary
	void pad(int p, bool down) {
		if (p < 0 || p >= NUM_PADS || down == padDown[p])
			return;
		padDown[p] = down;
		const bool left = arrowDown[A_LEFT], right = arrowDown[A_RIGHT];
		if (down && left != right) {  // <| or |> held (not both): edit the mode of this pad
			padCombo[p] = true;
			arrowLong[left ? A_LEFT : A_RIGHT] = true;  // no page change on release
			if (left)
				initMode(p);
			else
				randomizeMode(p);
			return;
		}
		if (!down && padCombo[p]) {
			padCombo[p] = false;
			return;
		}
		if (down) {
			if (padsHeld == 0) {
				prevMode = selected;
				firstPress = now;
			}
			++padsHeld;
			setMode(p);
		} else if (--padsHeld <= 0) {
			padsHeld = 0;
			if (now - firstPress >= LONG_PRESS)
				setMode(prevMode);
		}
	}

	// ---- arrows: short action on release, long action once LONG_PRESS is reached
	void arrow(int a, bool down) {
		if (a < 0 || a >= NUM_ARROWS || down == arrowDown[a])
			return;
		arrowDown[a] = down;
		if (down) {
			arrowTime[a] = now;
			arrowLong[a] = false;
			if ((a == A_LEFT && arrowDown[A_RIGHT]) || (a == A_RIGHT && arrowDown[A_LEFT])) {
				arrowLong[A_LEFT] = arrowLong[A_RIGHT] = true;  // no page change on release
				undo();
			}
			return;
		}
		if (arrowLong[a])
			return;
		switch (a) {
			case A_LEFT: setPage(page - 1); break;
			case A_RIGHT: setPage(page + 1); break;
			case A_UP: m->octave = clampi(m->octave + 1, -3, 3); break;
			case A_DOWN: m->octave = clampi(m->octave - 1, -3, 3); break;
		}
	}

	// Call regularly with the time in seconds (long presses, temporary mode)
	void tick(double t) {
		now = t;
		for (int a = 0; a < NUM_ARROWS; ++a) {
			if (arrowDown[a] && !arrowLong[a] && now - arrowTime[a] >= LONG_PRESS) {
				arrowLong[a] = true;
				if (a == A_UP)
					events |= EV_RUN_TOGGLE;
				else if (a == A_DOWN)
					events |= EV_RESET;
			}
		}
	}
};

}  // namespace seqlab
