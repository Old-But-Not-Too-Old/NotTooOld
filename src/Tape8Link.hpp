// Tape8Link - what Tape 8 tells Tape 8 CV, and what Tape 8 CV asks of it. No dependency on Rack.
// License: GPL-3.0-or-later
//
// The two modules may be in two plugins (NotTooOld, NotTooOld_dev), compiled at different times: this
// layout never changes. Any change gets a new VERSION, and Tape 8 CV then says "UPDATE TAPE 8".
// Tape 8 owns it and leaves its address in rightExpander.producerMessage, which Rack and the modules
// next to it do not touch.
#pragma once
#include <atomic>
#include <cstdint>

namespace tape8 {

struct Link {
	static const uint32_t MAGIC = 0x4b4c3854;  // "T8LK"
	static const uint32_t VERSION = 2;
	static const int NAME = 64;
	enum Flag : uint32_t { ROLL = 1, COUNTING = 2, REC = 4, AUTO = 8, LOOP = 16, MIXDOWN = 32 };
	enum Ask : uint32_t { ASK_PLAY = 1, ASK_REC = 2, ASK_AUTO = 4, ASK_LOOP = 8 };

	uint32_t magic = MAGIC, version = VERSION;

	// Written by the audio thread of Tape 8, every 32 samples
	std::atomic<double> beat{0.0};      // position, in beats
	std::atomic<double> bpm{120.0};
	std::atomic<uint32_t> flags{0};
	std::atomic<int32_t> beats{4};      // per bar
	std::atomic<int32_t> loopFrom{0}, loopTo{64};  // sixteenths

	// Asked by Tape 8 CV, any thread
	std::atomic<uint32_t> asks{0};

	// Everything below belongs to the GUI thread, on both sides.
	char title[NAME] = {};        // its first tracks, to tell one Tape 8 from another
	bool ready = false;           // what follows has been written
	double viewStart = 0.0, viewBars = 32.0, totalBars = 32.0;
	int32_t snap = 1;             // 4 bars, bar, beat, sixteenth, off
	bool follow = true;
	// Requests, taken and cleared by the next step() of Tape 8
	bool wantView = false, wantSeek = false, wantOptions = false;
	bool scrolling = false;       // the overview is being dragged: the head does not pull the view
	double askStart = 0.0, askBars = 32.0, askBeat = 0.0;
	int32_t askSnap = 1;
	bool askFollow = true;
};

}  // namespace tape8
