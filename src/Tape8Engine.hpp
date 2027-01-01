// Tape8Engine - transport, clock, recording and playback of Tape 8. No dependency on Rack.
// Tested by tests/Tape8_test.cpp.
// License: GPL-3.0-or-later
//
// Two threads:
//   audio  process()  never touches the disk, never takes a lock;
//   disk   service()  writes the takes, prepares the playback, loads or computes the waveforms.
// They share one ring per track and direction, and a few atomics. The song is protected by `mx`,
// taken by the disk thread and the GUI only.
//
// Moving the head: the audio thread writes seekPos then a new seekGen, and leaves the playback rings alone
// until the disk thread, after refilling them from there, answers with the same number in readyGen.
//
// Editing, or changing the loop, while playing: the disk thread prepares a second set of rings from a
// point a little ahead (`swapAt`, counted in samples played since the last seek), and the audio thread
// goes from one set to the other when it gets there, with a short crossfade. Nothing stops.
#pragma once
#include "RecorderEngine.hpp"
#include "Tape8Song.hpp"

#include <array>
#include <atomic>
#include <cstdio>
#include <functional>
#include <mutex>

namespace tape8 {

static const float FULL_SCALE = 10.f;  // volts at 0 dBFS
static const uint32_t REC_RING = 1u << 19;   // 10.9 s at 48 kHz
static const uint32_t PLAY_RING = 1u << 17;  // 2.7 s at 48 kHz
static const uint32_t PREFILL = 32768;       // ready before playback starts
static const uint32_t CHUNK = 8192;          // frames read at once
static const uint32_t REC_CHUNK = 2048;      // frames written at once
static const int64_t MAX_TAKE_FRAMES = (int64_t)2147000000 / 6;  // 2 GB file: 2 h 04 in stereo at 48 kHz
static const double FADE_IN = 0.00025;   // clip edges: short enough to leave a kick on the first beat intact
static const double FADE_OUT = 0.002;
static const double SWAP_AHEAD = 0.12;   // an edit is heard this long after it is made
static const float SILENCE = 0.00005f;   // 0.5 mV: a track of a group that never goes beyond leaves no clip
static const double RESET_LEAD = 0.002;  // RESET comes this long before the first CLOCK

enum Command { CMD_START, CMD_STOP, CMD_PLAY, CMD_REC };
enum Monitor { MON_AUTO, MON_ALWAYS, MON_OFF };
enum TransportState { TR_STOPPED, TR_WAIT, TR_PRE, TR_ROLL, TR_FADE };
enum Message {
	MSG_NONE, MSG_ARM, MSG_RATE, MSG_DISK_SLOW, MSG_REC_LOST, MSG_WRITE_ERROR, MSG_OPEN_FAILED, MSG_TAKE_LIMIT, MSG_RECORDING,
	MSG_LOOP_EMPTY, MSG_MIX_DONE, MSG_MIX_CLIPPED, MSG_MIX_FAILED, MSG_AUX_TWICE,
	MSG_SILENT, MSG_GROUPS_FULL, MSG_GROUP_CLIPS
};

// Timeline position of every sample played since a seek, loop included
struct Loop {
	bool on = false;
	int64_t a = 0, b = 0;
	bool operator==(const Loop& o) const { return on == o.on && (!on || (a == o.a && b == o.b)); }
	int64_t wrap(int64_t p) const { return on && p >= b ? a + (p - b) % (b - a) : p; }
};

// ------------------------------------------------------------------ reading clips
inline int64_t edgeIn(double sr) { return std::max<int64_t>(1, (int64_t)(FADE_IN * sr)); }
inline int64_t edgeOut(double sr) { return std::max<int64_t>(1, (int64_t)(FADE_OUT * sr)); }

// Reads one take at a time, keeping its file open
struct ClipReader {
	FILE* f = nullptr;
	TakeRef take;
	rec::WavInfo info;
	int64_t at = -1;  // frame under the file pointer
	std::vector<uint8_t> bytes;

	ClipReader() {}
	ClipReader(const ClipReader&) = delete;
	ClipReader& operator=(const ClipReader&) = delete;
	~ClipReader() { close(); }
	void close() {
		if (f)
			std::fclose(f);
		f = nullptr;
		take.reset();
		at = -1;
	}
	// Writes nothing past the end of the file, or if it is missing: silence.
	void read(const TakeRef& k, const std::string& folder, int64_t from, uint32_t n, float* out, std::mutex* mx) {
		if (take != k) {
			close();
			take = k;
			f = std::fopen(rec::joinPath(folder, k->file).c_str(), "rb");
			if (f && (rec::parseWav(f, info) != rec::WAV_OK || info.blockAlign > 8)) {
				std::fclose(f);
				f = nullptr;
			}
			if (mx) {
				std::lock_guard<std::mutex> lock(*mx);
				k->missing = !f;
			}
		}
		if (!f || from < 0 || from >= (int64_t)info.frames)
			return;
		if (at != from)
			std::fseek(f, info.dataOffset + (long)(from * info.blockAlign), SEEK_SET);
		n = (uint32_t)std::min<int64_t>(n, (int64_t)info.frames - from);
		bytes.resize((size_t)n * (size_t)info.blockAlign);
		const size_t got = std::fread(bytes.data(), (size_t)info.blockAlign, n, f);
		at = from + (int64_t)got;
		const uint8_t* p = bytes.data();
		for (size_t i = 0; i < got; ++i, p += info.blockAlign)
			rec::decodeFrame(p, info, out[i * 2], out[i * 2 + 1]);
	}
};

// The clips of one track over [a, a + n), fades included; `out` (stereo) starts as silence.
inline void renderClips(ClipReader& rd, const std::vector<Clip>& v, const std::string& folder, double sr, int64_t a, uint32_t n,
                        float* out, std::mutex* mx) {
	const int64_t b = a + n, up = edgeIn(sr), down = edgeOut(sr);
	for (size_t i = 0; i < v.size(); ++i) {
		const Clip& c = v[i];
		const int64_t s = std::max(a, c.start), e = std::min(b, c.end());
		if (s >= e)
			continue;
		float* o = out + (s - a) * 2;
		rd.read(c.take, folder, c.offset + s - c.start, (uint32_t)(e - s), o, mx);
		const int64_t in = i > 0 && v[i - 1].continuedBy(c) ? 0 : std::max(up, c.fadeIn);
		const int64_t of = i + 1 < v.size() && c.continuedBy(v[i + 1]) ? 0 : std::max(down, c.fadeOut);
		for (int64_t p = s; p < e; ++p) {
			float g = 1.f;
			if (p - c.start < in)
				g = (float)(p - c.start + 1) / (float)(in + 1);
			if (c.end() - p <= of)
				g = std::min(g, (float)(c.end() - p) / (float)(of + 1));
			g *= c.gain;
			if (g != 1.f) {
				o[(p - s) * 2] *= g;
				o[(p - s) * 2 + 1] *= g;
			}
		}
	}
}

class Engine {
public:
	// ---------------------------------------------------------------- settings (any thread)
	std::atomic<float> wantBpm{120.f};  // from the knob; ignored while the tempo is locked
	std::atomic<int> wantBeats{4};
	std::atomic<uint32_t> armed{0};     // bit mask
	std::atomic<int> monitor[ROWS];     // of a row: a group has one for its 8 tracks, like recDelay
	std::atomic<int> countIn{0};        // bars
	std::atomic<bool> click{false};
	std::atomic<int> clockDiv{4};       // clocks per beat
	std::atomic<bool> stopAtOnce{false};
	std::atomic<int> snap{1};           // where tracks join and leave a recording: 4 bars, bar, beat, sixteenth, at once
	std::atomic<bool> loopOn{false}, loopReset{false};
	std::atomic<int> loopFrom{0}, loopTo{64};  // sixteenths: the clock stays regular where the loop turns
	std::atomic<float> recDelay[ROWS];        // ms: how late the input of a track arrives (sound card)

	// ---------------------------------------------------------------- song (disk thread and GUI, under mx)
	std::mutex mx;
	Song song;
	TakeRef live[TRACKS];  // takes being recorded
	std::function<std::string()> newFolder;             // creates the audio folder and returns it ("" = failed)
	std::function<void(const std::string&)> makeFolder;  // makes sure it exists
	std::function<int(const std::string&)> lastNumber;   // highest take number in a folder

	// ---------------------------------------------------------------- state for the GUI
	std::atomic<int64_t> posA{0};
	std::atomic<double> bpmA{120.0};
	std::atomic<int> beatsA{4};
	std::atomic<double> rateA{48000.0};
	std::atomic<int> stateA{TR_STOPPED};
	std::atomic<int> countLeftA{0};     // beats left in the count-in
	std::atomic<uint32_t> recMaskA{0};  // tracks being recorded now
	std::atomic<int64_t> recStartA[TRACKS];
	std::atomic<int> rowA[TRACKS];        // row of a track, -1: not used (also a row that holds a group)
	std::atomic<int> groupA[ROWS];        // group of a row, -1: none
	std::atomic<bool> recOnA{false};      // REC is on, even if no track is left in it
	std::atomic<uint32_t> punchMaskA{0};  // tracks about to join or leave it
	std::atomic<uint32_t> fromMixA{0};    // tracks that record the mix: nothing is patched to them
	std::atomic<bool> recPendingA{false}, recEndingA{false};
	std::atomic<int> message{MSG_NONE};
	std::atomic<uint32_t> messageSerial{0};
	std::atomic<uint32_t> lostPlay{0}, lostRec{0};  // frames
	std::atomic<bool> loopingA{false};
	std::atomic<uint32_t> swaps{0};     // edits taken over while playing
	std::atomic<bool> mixingA{false};
	std::atomic<float> mixPeak{0.f};    // of the last mixdown, 1 = 0 dBFS

	// Takes put on the timeline by the disk thread, for the undo history (under mx)
	struct Recorded { Snapshot before, after; const char* name = "record"; };
	std::vector<Recorded> recorded;

	// ---------------------------------------------------------------- outputs of process(), volts
	float outL[TRACKS], outR[TRACKS];
	float clickOut = 0.f;
	bool clockOut = false, resetOut = false, runOut = false;
	int patternOut = 0;  // 1 to 8, 0 = none
	bool clipIn[TRACKS];  // input beyond full scale on this sample

	Engine() {
		for (int r = 0; r < ROWS; ++r) {
			monitor[r].store(MON_AUTO);
			recDelay[r].store(0.f);
			groupA[r].store(-1);
			makeRings(r);
			row[r] = use[r] = r;
			reading[r] = has[0][r] = has[1][r] = true;
		}
		uses = ROWS;
		for (int t = 0; t < TRACKS; ++t) {
			rowA[t].store(t < ROWS ? t : -1);
			recStartA[t].store(0);
			trk[t].store(TRK_IDLE);
			punchAt[t] = -1;
			outL[t] = outR[t] = 0.f;
			clipIn[t] = false;
		}
		mixRing.init(1u << 18);
		autoSet = new AutoSet;
		lastSet = *autoSet;
		bytes.resize((size_t)CHUNK * 8);
		block.resize((size_t)CHUNK * 2);
	}

	~Engine() {
		shutdown();
		delete autoSet;
		delete autoNext.load();
		delete autoOld.load();
	}

	// ================================================================ automation
	AutoPlayer autos;
	double beatNow() const { return (double)pos / grid.beat; }  // audio thread
	bool automated(int t, int p) const { return !autoSet->c[t][p].empty(); }  // audio thread
	// Audio thread, once per control step of `frames` samples: what each knob is worth now
	void runAutos(const AutoInput in[][AUTOS], float out[][AUTOS], bool write, int frames, int tracks = TRACKS) {
		takeAutoSet();
		AutoPlayer::Clock k;
		k.beat = (double)pos / grid.beat;
		k.step = frames / grid.beat;
		k.seconds = rate > 0.0 ? frames / rate : 0.0;
		k.roll = st == TR_ROLL;
		k.write = write && mix.load(std::memory_order_relaxed) == MIX_IDLE;
		autos.run(*autoSet, k, in, out, tracks);
	}

	// Once both threads are stopped: saves what is being recorded.
	void shutdown() {
		if (session.load() == SES_RUN)
			endSession();
		finishTails();
		if (mix.load() == MIX_RUN)
			mix.store(MIX_FINISH);
		for (int i = 0; i < 1000 && mix.load() == MIX_FINISH; ++i)
			serviceMix();
		for (int i = 0; i < 100000 && session.load() == SES_FINISH; ++i)
			serviceRecord();
		for (int t = 0; t < TRACKS; ++t)
			reader[t].close();
		job.close();
	}

	// ================================================================ audio thread
	void setSampleRate(double sr) {
		if (sr == rate)
			return;
		if (rate > 0.0) {
			if (session.load() == SES_RUN)
				endSession();
			finishTails();
			endMix();
			halt();
			origin = 0;
			seek(0);
		}
		rate = sr;
		rateA.store(sr);
		grid = Grid(rate, bpm, beats);
		lead = (int64_t)(RESET_LEAD * rate + 0.5);
	}

	// Audio thread: is the tempo fixed?
	bool locked() const { return hasClips.load() || session.load() != SES_IDLE || recWanted; }
	double tempo() const { return bpm; }
	bool rateOk() const {
		const uint32_t p = projectRate.load();
		return p == 0 || p == (uint32_t)rate;
	}

	// GUI: put the head there (ignored while recording)
	void requestSeek(int64_t p) { guiSeek.store(p < 0 ? 0 : p); }
	// GUI: new tempo although there are clips. Only when stopped.
	bool changeTempo(double b) {
		if (stateA.load() != TR_STOPPED || session.load() != SES_IDLE)
			return false;
		b = roundBpm(b);
		std::lock_guard<std::mutex> lock(mx);
		const double sr = song.rate ? (double)song.rate : rateA.load();
		song.retime(Grid(sr, bpmA.load(), 4), Grid(sr, b, 4));
		forcedBpm.store(b);
		songReplaced.store(true, std::memory_order_release);
		return true;
	}
	// After replacing or emptying `song` (mx held by the caller)
	void songChanged(double newBpm = 0.0) {
		++song.version;
		publishSong();
		if (newBpm > 0.0)
			forcedBpm.store(roundBpm(newBpm));
		songReplaced.store(true, std::memory_order_release);
	}

	// GUI: play the song from bar 1 and write what comes out of the mixer, returns included. In real
	// time: the effects live outside. False if something is running.
	bool startMix(const std::string& path) {
		if (stateA.load() != TR_STOPPED || session.load() != SES_IDLE || mix.load() != MIX_IDLE)
			return false;
		std::lock_guard<std::mutex> lock(mx);
		mixPath = path;
		mixEnd.store(song.length());
		mix.store(MIX_ASKED, std::memory_order_release);
		return true;
	}
	// Audio thread, after the mixer, on every sample (volts)
	void pushMix(float l, float r) {
		if (mix.load(std::memory_order_relaxed) != MIX_RUN || st != TR_ROLL)
			return;
		l /= FULL_SCALE;
		r /= FULL_SCALE;
		const float a = std::max(std::fabs(l), std::fabs(r));
		if (a > mixPeak.load(std::memory_order_relaxed))
			mixPeak.store(a, std::memory_order_relaxed);
		if (!mixRing.push(clampSample(l), clampSample(r)))
			mixLost = true;
		++mixCount;
		// after the last clip: until the effects have died away (-66 dB for 1 s), 20 s at most
		if (pos > mixEnd.load(std::memory_order_relaxed)) {
			mixQuiet = a < 0.0005f ? mixQuiet + 1 : 0;
			if (mixQuiet > rate || pos > mixEnd.load() + (int64_t)(20 * rate) || mixCount >= MAX_TAKE_FRAMES)
				press(CMD_STOP);
		}
	}

	void press(Command c) {
		if (mix.load() == MIX_RUN && c != CMD_STOP)
			return;
		const bool recording = session.load() == SES_RUN;
		switch (c) {
			case CMD_START:
				if (!recording && !recWanted && recAt < 0)
					jump(0);
				break;
			case CMD_PLAY:
				if (st == TR_STOPPED) {
					if (checkRate())
						startRoll(false);
				} else if (st == TR_WAIT || st == TR_PRE) {
					cancelStart();
				} else if (recording) {
					stopRecording(true);
				} else if (st == TR_ROLL) {
					fadeTo(AFTER_PAUSE);
				}
				break;
			case CMD_STOP:
				if (st == TR_WAIT || st == TR_PRE)
					cancelStart();
				else if (recording)
					stopRecording(true);
				else if (st == TR_ROLL || (st == TR_FADE && after == AFTER_JUMP))
					fadeTo(AFTER_STOP);
				else  // already stopped: back to the beginning
					jump(home());
				break;
			case CMD_REC:
				if (recording) {
					stopRecording(false);
				} else if (st == TR_ROLL) {
					if (recAt >= 0)
						recAt = -1;
					else if (checkArmed())
						planRecording();
				} else if (st == TR_STOPPED) {
					if (checkArmed() && checkRate())
						startRoll(true);
				} else if (recWanted) {
					cancelStart();
				}
				break;
		}
	}

	// What the mixer has just made of this sample, before MASTER and the metronome. A track without a cable
	// records it. It comes one sample after the tracks it is made of: the take is put back by as much.
	void setMix(float l, float r) {
		busL = l;
		busR = r;
	}
	void post(int m) {
		message.store(m);
		messageSerial.fetch_add(1);
	}

	// One sample. Inputs in volts, one value per track; `stereo` = tracks whose right input is used,
	// `patched` = tracks with a cable.
	void process(const float* inL, const float* inR, uint32_t stereo, uint32_t patched = 0xff) {
		wired = patched;
		if (songReplaced.load(std::memory_order_acquire))
			applySongChange();
		if (guiSeek.load(std::memory_order_relaxed) >= 0) {
			const int64_t p = guiSeek.exchange(-1);
			if (p >= 0 && session.load() != SES_RUN && !recWanted && mix.load() == MIX_IDLE)
				jump(p);
		}
		if (--control <= 0)
			controlStep();

		bool beatClick = false, barClick = false;
		clockOut = false;

		if (mix.load(std::memory_order_relaxed) == MIX_ASKED && st == TR_STOPPED) {
			if (rateOk()) {
				mixQuiet = mixCount = 0;
				mixLost = false;
				mixPeak.store(0.f);
				noLoop.store(true);
				seek(0);
				needReset = true;
				startRoll(false);
				mix.store(MIX_RUN, std::memory_order_release);
			} else {
				mix.store(MIX_IDLE);
				post(MSG_RATE);
			}
		}
		if (st == TR_WAIT && readyGen.load(std::memory_order_acquire) == gen &&
		    (!recWanted || session.load(std::memory_order_acquire) == SES_IDLE)) {
			lead = (int64_t)(RESET_LEAD * rate + 0.5);
			const int64_t count = recWanted ? grid.bar(countIn.load()) : 0;
			preLen = pre = needReset ? std::max(count, lead) : count;
			counting = count > 0;
			countBeat = 0;
			st = TR_PRE;
		}
		if (st == TR_PRE) {
			if (pre == 0) {
				enterRoll();
			} else {
				if (counting && preLen - pre == grid.line(countBeat, 1)) {
					beatClick = true;
					barClick = countBeat % grid.beats == 0;
					++countBeat;
				}
				if (pre == lead && needReset) {
					runOut = true;
					resetLeft = (int)(0.001 * rate);
				}
				--pre;
			}
		}
		if (st == TR_ROLL && swapState.load(std::memory_order_acquire) == 1 && ticks >= swapAt)
			takeSwap();
		bool rolling = st == TR_ROLL;
		if (rolling && pos == nextBar)
			nextBar = grid.bar(++barIdx);
		if (rolling && recStopAt == pos) {
			finishRecording();
			rolling = st == TR_ROLL;
		}
		if (rolling && recAt == pos) {
			if (session.load(std::memory_order_acquire) != SES_IDLE)
				recAt = loop.on ? recAt : nextBar;  // the last take is still being saved
			else
				startPlanned(stereo);
		}
		if (rolling) {
			if (recWanted) {
				recWanted = false;
				if (recAt < 0)
					beginSession(stereo);  // else: rolls until the zone
			}
			if (pos == nextClock) {
				clockLeft = (int)(0.001 * rate);
				nextClock = grid.line(++clockIdx, div);
			}
			if (session.load(std::memory_order_relaxed) == SES_RUN)
				punch(stereo);
			if (loop.on && loopReset.load(std::memory_order_relaxed) && pos == loop.b - lead)
				resetLeft = (int)(0.001 * rate);
			if (pos == nextBeat) {
				beatClick = click.load(std::memory_order_relaxed) && mix.load(std::memory_order_relaxed) == MIX_IDLE;
				barClick = beatIdx % grid.beats == 0;
				nextBeat = grid.line(++beatIdx, 1);
			}
		}
		if (clockLeft > 0) {
			--clockLeft;
			clockOut = true;
		}
		followMarks();
		resetOut = resetLeft > 0;
		if (resetOut)
			--resetLeft;

		// ---- tracks
		const bool playing = st == TR_ROLL || st == TR_FADE;
		const uint32_t recMask = rolling ? runMask : 0;
		bool full = false;
		const uint32_t arm = armed.load(std::memory_order_relaxed) & usable;
		if (st == TR_ROLL)
			amp = std::min(1.f, amp + ampUp);
		else if (st == TR_FADE)
			amp = std::max(0.f, amp - ampDown);
		if (fadeSwap > 0.f && playing) {
			fadeSwap -= ampDown;
			if (fadeSwap <= 0.f) {
				fadeSwap = 0.f;
				swapState.store(0, std::memory_order_release);  // the disk thread may reuse the old rings
			}
		}
		for (int i = 0; i < uses; ++i) {
			const int t = use[i];
			const uint32_t bit = 1u << t;
			float l = 0.f, r = 0.f;
			if (playing)
				popTrack(t, l, r);
			const float sl = trkMix[t] ? busL : inL[t], sr = trkMix[t] ? busR : inR[t];
			if (recMask & bit) {
				l = r = 0.f;  // not in the mix it may be recording
				pushTrack(t, sl / FULL_SCALE, sr / FULL_SCALE);
				full = ++trkFrames[t] >= MAX_TAKE_FRAMES || full;
			} else if (tailMask & bit) {
				pushTrack(t, sl / FULL_SCALE, sr / FULL_SCALE);
				++trkFrames[t];
				if (--tailLeft[t] <= 0)
					finishTrack(t);
			}
			l *= amp * FULL_SCALE;
			r *= amp * FULL_SCALE;
			clipIn[t] = std::fabs(inL[t]) > FULL_SCALE || std::fabs(inR[t]) > FULL_SCALE ||
			            ((recMask & bit) && (std::fabs(sl) > FULL_SCALE || std::fabs(sr) > FULL_SCALE));
			const int mode = monitorNow[t];
			const bool on = (recMask & bit) && trkMix[t] ? false : mode == MON_ALWAYS || (mode == MON_AUTO && ((recMask & bit) || ((arm & bit) && (!rolling || !clipNow[t]))));
			mon[t] = on ? std::min(1.f, mon[t] + ampUp) : std::max(0.f, mon[t] - ampDown);
			l += inL[t] * mon[t];
			r += inR[t] * mon[t];
			outL[t] = l;
			outR[t] = r;
		}
		if (full && session.load(std::memory_order_relaxed) == SES_RUN) {
			endSession();
			post(MSG_TAKE_LIMIT);
		}
		if (recFailed.load(std::memory_order_relaxed) && session.load() == SES_RUN) {
			endSession();
			fadeTo(AFTER_STOP);
		}

		// ---- metronome
		if (beatClick) {
			clickAmp = 2.5f;
			clickPhase = 0.f;
			clickStep = (barClick ? 1600.f : 1000.f) / (float)rate;
		}
		if (clickAmp > 0.001f) {
			clickOut = clickAmp * std::sin(6.2831853f * clickPhase);
			clickPhase += clickStep;
			clickPhase -= std::floor(clickPhase);
			clickAmp *= clickDecay;
		} else {
			clickOut = 0.f;
		}

		if (playing) {
			++ticks;
			++pos;
			if (loop.on && pos >= loop.b) {
				if (recStopAt >= 0 && recStopAt <= pos)
					finishRecording();
				pos = loop.wrap(pos);
				findLines();
			}
		}
		if (st == TR_FADE && amp <= 0.f)
			fadeDone();
	}

	// ================================================================ disk thread
	// Returns true if there is more work waiting.
	bool service() {
		const uint32_t g = seekGen.load(std::memory_order_acquire);  // before looking at the session: a stop
		                                                             // that came first is then always seen
		if (closeFiles.exchange(false))
			for (int t = 0; t < TRACKS; ++t)
				reader[t].close();
		bool busy = serviceRecord();
		busy = serviceMix() || busy;
		serviceAutos();
		const int ses = session.load(std::memory_order_acquire);
		if (g != doneGen) {
			if (ses == SES_FINISH)
				return true;  // the new take must be on the timeline before it is played
			doneGen = g;
			prepare(seekPos.load());
			readyGen.store(g, std::memory_order_release);
			busy = true;
		}
		refreshClips();
		if ((dirty || !(wantedLoop() == asked)) && stateA.load() == TR_ROLL && swapState.load(std::memory_order_acquire) == 0) {
			prepareSwap();
			busy = true;
		}
		for (int t = 0; t < TRACKS; ++t)
			if (has[set][t] && playRing[set][t].space() >= CHUNK) {
				fillTrack(t);
				busy = true;
			}
		if (!busy && session.load() == SES_IDLE)
			busy = servicePeaks();
		return busy;
	}

	// Next free take number in the folder, and creation of the file. One process-wide lock: two
	// instances may share a folder, and a take is never overwritten.
	// (GUI) lets go of the audio files, to move them
	void releaseFiles() { closeFiles.store(true); }

	static FILE* createTake(const std::string& folder, const std::string& track, int& number, std::string& name) {
		static std::mutex files;
		std::lock_guard<std::mutex> lock(files);
		for (; number < 100000; ++number) {
			char num[16];
			std::snprintf(num, sizeof(num), "%03d_", number);
			name = num + safeName(track) + ".wav";
			const std::string path = rec::joinPath(folder, name);
			FILE* f = std::fopen(path.c_str(), "rb");
			if (f) {
				std::fclose(f);
				continue;
			}
			return std::fopen(path.c_str(), "wb");
		}
		return nullptr;
	}
	static std::string safeName(const std::string& s) {
		std::string o;
		for (char c : s)
			o += (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' ? c : '_';
		if (o.size() > 24)
			o.resize(24);
		return o.empty() ? "TAKE" : o;
	}

private:
	// REC as a whole; FINISH = off, some takes are still being saved
	enum Session { SES_IDLE, SES_RUN, SES_FINISH };
	// One track in it. It may join and leave several times: one take each time.
	// TAIL = goes on writing an input that arrives late; FINISH = the disk thread has the last word
	enum TrackRec { TRK_IDLE, TRK_RUN, TRK_TAIL, TRK_FINISH };
	enum Mix { MIX_IDLE, MIX_ASKED, MIX_RUN, MIX_FINISH };
	enum After { AFTER_STOP, AFTER_PAUSE, AFTER_JUMP };

	// ---------------------------------------------------------------- tracks in use
	// The buffers of a group are made by the disk thread the first time it is used, and kept.
	bool ringsMade[TRACKS] = {};              // disk thread
	std::atomic<uint32_t> ringsA{0};          // same, for the audio thread
	bool reading[TRACKS] = {};                // disk thread: the track can have clips
	bool has[2][TRACKS] = {};                 // set of rings that is filled for this track; written before the set is handed over
	int row[TRACKS] = {}, use[TRACKS] = {}, uses = 0;  // audio thread
	uint32_t usable = (1u << ROWS) - 1;       // audio thread: tracks that can record
	void makeRings(int t) {
		if (ringsMade[t])
			return;
		ringsMade[t] = true;
		recRing[t].init(REC_RING);
		playRing[0][t].init(PLAY_RING);
		playRing[1][t].init(PLAY_RING);
		ringsA.fetch_or(1u << t, std::memory_order_release);
	}
	void findTracks() {  // audio thread
		const uint32_t made = ringsA.load(std::memory_order_acquire);
		uses = 0;
		usable = 0;
		for (int t = 0; t < TRACKS; ++t) {
			const int r = rowA[t].load(std::memory_order_relaxed);
			if ((r >= 0 && (made >> t & 1)) || ((runMask | tailMask) >> t & 1)) {
				row[t] = r >= 0 ? r : row[t];
				use[uses++] = t;
				usable |= 1u << t;
			} else {
				outL[t] = outR[t] = mon[t] = 0.f;
				clipIn[t] = false;
			}
		}
	}

	// ---------------------------------------------------------------- shared
	rec::StereoRing recRing[TRACKS], playRing[2][TRACKS], mixRing;
	std::atomic<int> mix{MIX_IDLE};
	std::string mixPath;  // under mx
	std::atomic<int64_t> mixEnd{0};
	std::atomic<bool> mixLost{false}, closeFiles{false};
	std::atomic<bool> noLoop{false};       // this run ignores the loop (recording from a stop, mixdown)
	std::atomic<int64_t> ticksA{0}, aheadA{0};  // samples played since the seek; pos - ticks
	std::atomic<int> swapState{0};         // 1: another set of rings is ready, 2: crossfade, 0: free
	int64_t swapAt = 0;                    // written before swapState = 1, or before readyGen:
	int nextSet = 0;
	Loop nextLoop;
	std::atomic<int64_t> seekPos{0}, guiSeek{-1};
	std::atomic<uint32_t> seekGen{1}, readyGen{0};
	std::atomic<bool> songReplaced{false}, recFailed{false};
	std::atomic<double> forcedBpm{0.0};
	std::atomic<bool> hasClips{false};
	std::atomic<uint32_t> projectRate{0};
	// These fields are written by the audio thread before the state that publishes them
	std::atomic<int> session{SES_IDLE}, trk[TRACKS];
	uint32_t sesRate = 0;
	bool trkStereo[TRACKS] = {};
	bool trkMix[TRACKS] = {};  // audio thread only: this take is the mix
	int64_t trkStart[TRACKS] = {}, trkLength[TRACKS] = {};  // on the timeline
	int64_t trkFrames[TRACKS] = {}, trkOffset[TRACKS] = {};  // to write; how late the input is

	// ---------------------------------------------------------------- audio thread
	double rate = 0.0, bpm = 120.0;
	int beats = 4, div = 4;
	Grid grid;
	int st = TR_STOPPED;
	int64_t pos = 0, origin = 0;
	uint32_t gen = 1;
	int64_t markFrom = 0, markTo = 0;  // patternOut is right between them
	bool needReset = true, recWanted = false, stopAfter = false, counting = false;
	bool stopPressed = false;       // REC or STOP pressed during this take
	int64_t recAt = -1;             // recording starts there
	int64_t recEnd = -1;            // and ends there (zone), -1 = until told
	bool recThenStop = false;
	int64_t recStopAt = -1;
	uint32_t runMask = 0, tailMask = 0;
	int64_t tailLeft[TRACKS] = {}, punchAt[TRACKS];
	int64_t ticks = 0;
	int act = 0;                    // set of rings being played
	Loop loop, loopKnown;
	float fadeSwap = 0.f;
	int64_t mixCount = 0, mixQuiet = 0;
	int64_t lead = 0, pre = 0, preLen = 0, countBeat = 0;
	int64_t barIdx = 0, nextBar = 0, clockIdx = 0, nextClock = 0, beatIdx = 0, nextBeat = 0;
	int clockLeft = 0, resetLeft = 0, control = 0;
	int after = AFTER_STOP;
	int64_t afterPos = 0;
	float amp = 0.f, ampUp = 1.f, ampDown = 1.f, mon[TRACKS] = {};
	int monitorNow[TRACKS] = {};
	uint32_t wired = 0xff;
	float busL = 0.f, busR = 0.f;
	bool clipNow[TRACKS] = {};      // a clip is being played
	uint32_t behind[TRACKS] = {}, behindOld[TRACKS] = {}, pendingZeros[TRACKS] = {};
	float clickAmp = 0.f, clickPhase = 0.f, clickStep = 0.f, clickDecay = 0.99f;

	bool checkRate() {
		if (rateOk())
			return true;
		post(MSG_RATE);
		return false;
	}
	bool checkArmed() {
		if (armed.load() & usable)
			return true;
		post(MSG_ARM);
		return false;
	}

	void seek(int64_t p) {
		pos = p;
		ticks = 0;
		fadeSwap = 0.f;
		seekPos.store(p);
		seekGen.store(++gen, std::memory_order_release);
		for (int t = 0; t < TRACKS; ++t)
			behind[t] = 0;
	}
	void halt() {
		st = TR_STOPPED;
		runOut = false;
		recWanted = false;
		recAt = -1;
		endMix();
		needReset = true;
		amp = 0.f;
	}
	// The zone in samples, off if it is empty
	Loop zone() const {
		Loop z;
		z.a = grid.line(loopFrom.load(), 4);
		z.b = grid.line(loopTo.load(), 4);
		z.on = loopOn.load() && z.b > z.a;
		return z;
	}
	int64_t home() const {
		const Loop z = zone();
		return z.on ? z.a : 0;
	}
	void startRoll(bool rec) {
		recAt = recEnd = -1;
		recThenStop = false;
		if (rec) {
			int64_t b = grid.bar(grid.barAt(pos));
			const Loop z = zone();
			if (z.on) {  // LOOP + REC: records the zone, once; a head placed before it gives a run-up
				b = pos >= z.a ? z.a : b;
				recEnd = z.b;
				recThenStop = true;
				if (b < z.a)
					recAt = z.a;
			}
			noLoop.store(true);
			seek(b);
			needReset = true;
		}
		if (needReset)
			origin = pos;
		recWanted = rec;
		st = TR_WAIT;
	}
	// REC while playing: at the next bar, or for one turn of the loop
	void planRecording() {
		recEnd = -1;
		recThenStop = false;
		recAt = nextBar;
		if (loop.on) {
			recAt = loop.a;
			recEnd = loop.b;
		}
	}
	void startPlanned(uint32_t stereo) {
		recAt = -1;
		beginSession(stereo);
	}
	void finishRecording() {
		const bool s = stopAfter;
		endSession();
		if (s)
			fadeTo(AFTER_STOP);
	}
	void endMix() {
		if (mix.load() == MIX_RUN)
			mix.store(MIX_FINISH, std::memory_order_release);
	}
	// The other set of rings takes over
	void takeSwap() {
		const uint32_t late = (uint32_t)(ticks - swapAt);
		swapState.store(2, std::memory_order_relaxed);
		act = nextSet;
		loop = nextLoop;
		for (int t = 0; t < TRACKS; ++t) {
			behindOld[t] = behind[t];
			behind[t] = late;
		}
		fadeSwap = 1.f;
		swaps.fetch_add(1);
	}
	void cancelStart() {
		const bool r = needReset;
		halt();
		needReset = r;
		if (noLoop.load()) {  // the rings were filled for a run without the loop
			noLoop.store(false);
			seek(pos);
		}
	}
	void enterRoll() {
		st = TR_ROLL;
		runOut = true;
		needReset = false;
		amp = 0.f;
		act = nextSet;
		loop = nextLoop;
		findLines();
	}
	void findLines() {
		barIdx = grid.nextBar(pos);
		nextBar = grid.bar(barIdx);
		clockIdx = grid.nextLine(pos, div);
		nextClock = grid.line(clockIdx, div);
		beatIdx = grid.nextLine(pos, 1);
		nextBeat = grid.line(beatIdx, 1);
	}
	// PATTERN: changes like RESET, 2 ms before the marker, so that the clock of the marker plays step 1 of
	// the new pattern. Same thing where the loop turns.
	void followMarks() {
		if (st == TR_FADE)
			return;
		int64_t p = pos + lead;
		if (st == TR_ROLL && loop.on && p >= loop.b)
			p = loop.a + p - loop.b;
		if (p >= markFrom && p < markTo)
			return;
		patternOut = 0;
		markFrom = 0;
		markTo = INT64_MAX;
		for (const Mark& m : autoSet->marks) {
			const int64_t a = grid.line(m.at, 4);
			if (a > p) {
				markTo = a;
				break;
			}
			markFrom = a;
			patternOut = m.pattern;
		}
	}
	void fadeTo(int what, int64_t target = 0) {
		after = what;
		afterPos = what == AFTER_PAUSE ? pos : what == AFTER_STOP ? origin : target;
		recAt = -1;
		endMix();
		if (what != AFTER_JUMP)
			runOut = false;
		st = TR_FADE;
	}
	void fadeDone() {
		const int what = after;
		amp = 0.f;
		if (what != AFTER_JUMP)
			noLoop.store(false);
		seek(afterPos);
		needReset = what != AFTER_PAUSE;
		if (what == AFTER_JUMP) {
			origin = pos;
			st = TR_WAIT;
		} else {
			st = TR_STOPPED;
		}
	}
	void jump(int64_t p) {
		if (st == TR_ROLL) {
			fadeTo(AFTER_JUMP, p);
		} else if (st == TR_FADE) {
			after = after == AFTER_PAUSE ? (int)AFTER_STOP : after;
			afterPos = p;
		} else {
			seek(p);
			needReset = true;
			origin = p;
			if (st == TR_PRE)
				st = TR_WAIT;
		}
	}
	void applySongChange() {
		songReplaced.store(false);
		const double b = forcedBpm.exchange(0.0);
		if (b > 0.0) {
			pos = (int64_t)((double)pos * bpm / b + 0.5);
			origin = (int64_t)((double)origin * bpm / b + 0.5);
			setTempo(b);
		}
		if (st == TR_ROLL || st == TR_FADE)
			return;  // the disk thread prepares the other set of rings, or the seek to come does it
		seek(pos);
		if (st == TR_PRE)
			st = TR_WAIT;
	}
	void setTempo(double b) {
		bpm = b;
		grid = Grid(rate, bpm, beats);
		wantBpm.store((float)b);
		if (st == TR_ROLL || st == TR_FADE)
			findLines();
	}

	void stopRecording(bool stop) {
		stopAfter = stop || (stopPressed && stopAfter);  // REC alone: playback goes on
		if (stopPressed || stopAtOnce.load() || !runMask) {  // second press, or no track left: now
			finishRecording();
			return;
		}
		stopPressed = true;
		recStopAt = loop.on ? std::min(nextBar, loop.b) : nextBar;
	}
	void beginSession(uint32_t stereo) {
		stopPressed = false;
		stopAfter = recThenStop && recEnd >= 0;
		sesRate = (uint32_t)rate;
		recStopAt = recEnd;
		recEnd = -1;
		recFailed.store(false);
		session.store(SES_RUN, std::memory_order_release);
		const uint32_t arm = armed.load() & usable;
		for (int t = 0; t < TRACKS; ++t) {
			punchAt[t] = -1;
			if (arm >> t & 1)
				startTrack(t, stereo);
		}
	}
	void startTrack(int t, uint32_t stereo) {
		trkMix[t] = t < ROWS && !(wired >> t & 1);
		trkOffset[t] = trkMix[t] ? 1 : (int64_t)(std::max(0.f, std::min(500.f, recDelay[row[t]].load())) * 0.001 * rate + 0.5);
		trkStereo[t] = trkMix[t] || (stereo >> t & 1);
		trkStart[t] = pos;
		trkFrames[t] = 0;
		pendingZeros[t] = 0;
		recStartA[t].store(pos);
		runMask |= 1u << t;
		recMaskA.store(runMask);
		trk[t].store(TRK_RUN, std::memory_order_release);
	}
	void endTrack(int t) {
		trkLength[t] = trkFrames[t];
		runMask &= ~(1u << t);
		recMaskA.store(runMask);
		tailLeft[t] = trkOffset[t];
		if (tailLeft[t] > 0 && !recFailed.load()) {  // the input arrives late: until its last sample is in
			tailMask |= 1u << t;
			trk[t].store(TRK_TAIL, std::memory_order_release);
		} else {
			trk[t].store(TRK_FINISH, std::memory_order_release);
		}
	}
	void finishTrack(int t) {
		tailMask &= ~(1u << t);
		trk[t].store(TRK_FINISH, std::memory_order_release);
	}
	void finishTails() {
		for (int t = 0; t < TRACKS; ++t)
			if (tailMask >> t & 1)
				finishTrack(t);
	}
	void endSession() {
		recStopAt = -1;
		for (int t = 0; t < TRACKS; ++t) {
			punchAt[t] = -1;
			if (runMask >> t & 1)
				endTrack(t);
		}
		session.store(SES_FINISH, std::memory_order_release);
	}
	// REC is on: a track armed or disarmed joins or leaves the recording on the next line of the grid.
	// Planned again at each control step, so that a change of mind before the line is taken into account.
	void planPunches() {
		const uint32_t arm = armed.load(std::memory_order_relaxed) & usable;
		uint32_t waiting = 0, mixed = 0;
		const bool on = st == TR_ROLL && session.load(std::memory_order_relaxed) == SES_RUN;
		for (int t = 0; t < TRACKS; ++t) {
			const bool run = runMask >> t & 1, want = arm >> t & 1;
			const bool change = on && run != want && !(want && stopPressed);
			mixed |= (uint32_t)(run ? trkMix[t] : t < ROWS && (usable >> t & 1) && !(wired >> t & 1)) << t;
			punchAt[t] = change ? nextSnap() : -1;
			if (change)
				waiting |= 1u << t;
		}
		punchMaskA.store(waiting, std::memory_order_relaxed);
		fromMixA.store(mixed, std::memory_order_relaxed);
		recOnA.store(session.load(std::memory_order_relaxed) == SES_RUN, std::memory_order_relaxed);
	}
	int64_t nextSnap() const {
		switch (snap.load(std::memory_order_relaxed)) {
			case 0: return grid.bar((grid.nextBar(pos) + 3) / 4 * 4);
			case 1: return grid.bar(grid.nextBar(pos));
			case 2: return grid.line(grid.nextLine(pos, 1), 1);
			case 3: return grid.line(grid.nextLine(pos, 4), 4);
			default: return pos;
		}
	}
	void punch(uint32_t stereo) {
		for (int t = 0; t < TRACKS; ++t) {
			if (punchAt[t] != pos)
				continue;
			punchAt[t] = -1;
			if (runMask >> t & 1)
				endTrack(t);
			else if (trk[t].load(std::memory_order_acquire) == TRK_IDLE)  // else its last take is still being saved: next line
				startTrack(t, stereo);
		}
	}
	static float clampSample(float x) { return x > 1.f ? 1.f : x < -1.f ? -1.f : x; }

	// A late disk leaves holes, never a shift: what was missed is skipped once the data is there.
	void popTrack(int t, float& l, float& r) {
		if (has[act][t])
			popRing(playRing[act][t], behind[t], l, r);
		if (fadeSwap > 0.f) {  // crossfade after an edit
			float ol = 0.f, or_ = 0.f;
			if (has[act ^ 1][t])
				popRing(playRing[act ^ 1][t], behindOld[t], ol, or_);
			l += (ol - l) * fadeSwap;
			r += (or_ - r) * fadeSwap;
		}
	}
	void popRing(rec::StereoRing& q, uint32_t& b, float& l, float& r) {
		for (int i = 0; b > 0 && i < 64; ++i) {
			if (!q.pop(l, r))
				break;
			--b;
		}
		if (b > 0 || !q.pop(l, r)) {
			l = r = 0.f;
			lostPlay.fetch_add(1);
			if (++b == 1)
				post(MSG_DISK_SLOW);
		}
	}
	// Same while recording: lost samples are written as silence.
	void pushTrack(int t, float l, float r) {
		uint32_t& z = pendingZeros[t];
		for (int i = 0; z > 0 && i < 8; ++i) {
			if (!recRing[t].push(0.f, 0.f))
				break;
			--z;
		}
		l = clampSample(l);
		r = clampSample(r);
		if (z > 0 || !recRing[t].push(l, r)) {
			lostRec.fetch_add(1);
			if (++z == 1)
				post(MSG_REC_LOST);
		}
	}

	void controlStep() {
		control = 32;
		ampUp = (float)(1.0 / (FADE_IN * rate));
		ampDown = (float)(1.0 / (FADE_OUT * rate));
		clickDecay = (float)std::exp(-1.0 / (0.008 * rate));
		findTracks();
		for (int i = 0; i < uses; ++i)
			monitorNow[use[i]] = monitor[row[use[i]]].load(std::memory_order_relaxed);
		takeAutoSet();
		for (int t = 0; t < TRACKS; ++t)
			clipNow[t] = (usable >> t & 1) && autoSet->clipAt(t, pos);
		if (!locked()) {
			const double b = roundBpm(wantBpm.load());
			if (b != bpm) {
				// nothing on the timeline: the head keeps its place in bars
				pos = (int64_t)((double)pos * bpm / b + 0.5);
				origin = (int64_t)((double)origin * bpm / b + 0.5);
				afterPos = (int64_t)((double)afterPos * bpm / b + 0.5);
				setTempo(b);
			}
		}
		const int nb = wantBeats.load(), nd = clockDiv.load();
		if (nb != beats && st == TR_STOPPED) {
			beats = nb;
			grid = Grid(rate, bpm, beats);
		}
		if (nd != div) {
			div = nd;
			if (st == TR_ROLL)
				findLines();
		}
		if (st == TR_STOPPED || st == TR_WAIT) {  // rolling: the disk thread sees the change by itself
			const Loop z = zone();
			if (!(z == loopKnown)) {
				loopKnown = z;
				seek(pos);
			}
		} else if (st == TR_ROLL) {
			loopKnown = zone();
		}
		markTo = markFrom;  // looked up again: markers, tempo or head may have changed
		planPunches();
		ticksA.store(ticks, std::memory_order_relaxed);
		aheadA.store(pos - ticks, std::memory_order_relaxed);
		loopingA.store(st == TR_ROLL && loop.on, std::memory_order_relaxed);
		mixingA.store(mix.load(std::memory_order_relaxed) != MIX_IDLE, std::memory_order_relaxed);
		posA.store(pos, std::memory_order_relaxed);
		bpmA.store(bpm, std::memory_order_relaxed);
		beatsA.store(beats, std::memory_order_relaxed);
		stateA.store(st, std::memory_order_relaxed);
		countLeftA.store(st == TR_PRE && counting ? (int)(countIn.load() * beats - countBeat + 1) : 0, std::memory_order_relaxed);
		recPendingA.store(recAt >= 0 || recWanted, std::memory_order_relaxed);
		recEndingA.store(recStopAt >= 0 && stopPressed, std::memory_order_relaxed);
	}

	// ================================================================ disk thread: recording
	struct Writer {
		FILE* f = nullptr;
		int channels = 2;
		int64_t frames = 0;
		uint32_t sinceHeader = 0;
		std::string path;
		TakeRef take;
		PeakBuilder builder;
		bool silent = true;
	} writer[TRACKS], mixWriter;
	bool takeOpen[TRACKS] = {}, mixOpen = false, mixBad = false;
	rec::PcmEncoder encoder;
	std::vector<uint8_t> bytes;
	std::vector<float> block;
	std::vector<Peak> newPeaks[2];

	void publishSong() {
		hasClips.store(!song.empty());
		projectRate.store(song.rate);
		for (int r = 0; r < ROWS; ++r)
			groupA[r].store(song.groupAt[r]);
		for (int t = 0; t < TRACKS; ++t)
			rowA[t].store(song.used(t) ? song.rowOf(t) : -1);
	}

	// `number`: next number to try, 0 = look in the folder
	void openTake(int t, int& number) {
		takeOpen[t] = true;
		std::string folder, name;
		{
			std::lock_guard<std::mutex> lock(mx);
			folder = song.folder;
			name = song.label(t);
		}
		if (folder.empty()) {
			folder = newFolder ? newFolder() : "";
			std::lock_guard<std::mutex> lock(mx);
			song.folder = folder;
		} else if (makeFolder) {
			makeFolder(folder);
		}
		if (!number)
			number = lastNumber ? lastNumber(folder) + 1 : 1;
		Writer& w = writer[t];
		w = Writer();
		w.channels = trkStereo[t] ? 2 : 1;
		w.take = std::make_shared<Take>();
		w.take->channels = w.channels;
		w.take->peaksReady = true;
		w.builder.stereo = w.channels == 2;
		w.f = folder.empty() ? nullptr : createTake(folder, name, number, w.take->file);
		w.path = rec::joinPath(folder, w.take->file);
		uint8_t h[rec::WAV_HEADER_BYTES];
		rec::makeWavHeader(h, sesRate, 24, 0, w.channels);
		if (!w.f || std::fwrite(h, 1, sizeof(h), w.f) != sizeof(h)) {
			fail(MSG_OPEN_FAILED);
			return;
		}
		++number;
		std::lock_guard<std::mutex> lock(mx);
		live[t] = w.take;
	}
	void fail(int m) {
		if (!recFailed.exchange(true))
			post(m);
	}

	// Writes n frames of `block`
	bool writeFrames(Writer& w, uint32_t n) {
		uint8_t* p = bytes.data();
		newPeaks[0].clear();
		newPeaks[1].clear();
		for (uint32_t i = 0; i < n; ++i) {
			const float l = block[i * 2], r = w.channels == 2 ? block[i * 2 + 1] : l;
			p += encoder.encode(l, 24, p);
			if (w.channels == 2)
				p += encoder.encode(r, 24, p);
			w.builder.add(l, r, newPeaks);
			w.silent = w.silent && std::fabs(l) <= SILENCE && std::fabs(r) <= SILENCE;
		}
		const size_t len = (size_t)(p - bytes.data());
		if (!w.f || std::fwrite(bytes.data(), 1, len, w.f) != len)
			return false;
		w.frames += n;
		w.sinceHeader += n;
		if (w.sinceHeader >= 240000) {  // Rack may crash: the file stays readable
			w.sinceHeader = 0;
			rec::patchWavSizes(w.f, (uint32_t)(w.frames * w.channels * 3));
		}
		if (!w.take)
			return true;
		std::lock_guard<std::mutex> lock(mx);
		w.take->frames = w.frames;
		w.take->addPeaks(newPeaks);
		return true;
	}

	// ---- mixdown, one more file written like a take
	bool serviceMix() {
		const int m = mix.load(std::memory_order_acquire);
		if (m != MIX_RUN && m != MIX_FINISH)
			return false;
		if (!mixOpen) {
			mixOpen = true;
			mixBad = false;
			mixWriter = Writer();
			std::string path;
			{
				std::lock_guard<std::mutex> lock(mx);
				path = mixPath;
			}
			mixWriter.f = std::fopen(path.c_str(), "wb");
			uint8_t h[rec::WAV_HEADER_BYTES];
			rec::makeWavHeader(h, (uint32_t)rateA.load(), 24, 0);
			mixBad = !mixWriter.f || std::fwrite(h, 1, sizeof(h), mixWriter.f) != sizeof(h);
		}
		const uint32_t n = std::min(mixRing.size(), CHUNK);
		if (n >= REC_CHUNK || (m == MIX_FINISH && n > 0)) {
			for (uint32_t i = 0; i < n; ++i)
				mixRing.pop(block[i * 2], block[i * 2 + 1]);
			mixBad = mixBad || !writeFrames(mixWriter, n);
			return true;
		}
		if (m == MIX_FINISH) {
			if (mixWriter.f) {
				rec::patchWavSizes(mixWriter.f, (uint32_t)(mixWriter.frames * 6));
				std::fclose(mixWriter.f);
			}
			mixWriter = Writer();
			mixOpen = false;
			post(mixBad || mixLost ? MSG_MIX_FAILED : mixPeak.load() > 1.f ? MSG_MIX_CLIPPED : MSG_MIX_DONE);
			mix.store(MIX_IDLE, std::memory_order_release);
		}
		return false;
	}

	bool serviceRecord() {
		const int s = session.load(std::memory_order_acquire);  // before the tracks: none starts after FINISH
		if (s == SES_IDLE)
			return false;
		bool busy = false;
		uint32_t active = 0, closing = 0, ready = 0;
		int number = 0;
		for (int t = 0; t < TRACKS; ++t) {
			const int k = trk[t].load(std::memory_order_acquire);
			const uint32_t bit = 1u << t;
			if (k == TRK_IDLE)
				continue;
			active |= bit;
			if (k != TRK_RUN)
				closing |= bit;
			if (!takeOpen[t])
				openTake(t, number);
			Writer& w = writer[t];
			if (recFailed.load()) {
				recRing[t].discard();
				if (k == TRK_FINISH)
					ready |= bit;
				continue;
			}
			uint32_t n = std::min(recRing[t].size(), CHUNK);
			if (k == TRK_FINISH) {
				const int64_t left = trkFrames[t] - w.frames;
				if (left <= 0) {
					ready |= bit;
					continue;
				}
				const bool pad = n == 0;  // samples lost at the very end
				n = (uint32_t)std::min<int64_t>(pad ? CHUNK : n, left);
			} else if (n < REC_CHUNK) {
				continue;
			}
			for (uint32_t i = 0; i < n; ++i) {
				float l = 0.f, r = 0.f;
				recRing[t].pop(l, r);
				block[i * 2] = l;
				block[i * 2 + 1] = r;
			}
			if (!writeFrames(w, n))
				fail(MSG_WRITE_ERROR);
			busy = true;
		}
		if (closing && closing == ready) {  // takes that end together are undone together
			closeTakes(ready);
			active &= ~ready;
			busy = true;
		}
		if (s == SES_FINISH && !active)
			session.store(SES_IDLE, std::memory_order_release);
		return busy;
	}

	void closeTakes(uint32_t mask) {
		for (int t = 0; t < TRACKS; ++t) {
			if (!(mask >> t & 1))
				continue;
			Writer& w = writer[t];
			recRing[t].discard();
			if (w.f) {
				rec::patchWavSizes(w.f, (uint32_t)(w.frames * w.channels * 3));
				std::fclose(w.f);
				w.f = nullptr;
				if (w.frames == 0 || (t >= ROWS && w.silent))
					std::remove(w.path.c_str());  // only an empty header, or a track of a group that never played
			}
			newPeaks[0].clear();
			newPeaks[1].clear();
			w.builder.flush(newPeaks);
			std::lock_guard<std::mutex> lock(mx);
			w.take->addPeaks(newPeaks);
		}
		{
			std::lock_guard<std::mutex> lock(mx);
			Recorded undo;
			undo.before = song.snapshot();
			bool any = false, sound = false;
			for (int t = 0; t < TRACKS; ++t) {
				if (!(mask >> t & 1))
					continue;
				const Writer& w = writer[t];
				live[t].reset();
				const int64_t length = std::min(trkLength[t], w.frames - trkOffset[t]);
				if (length <= 0)
					continue;
				any = true;
				if (t >= ROWS && w.silent) {  // the passage is replaced by nothing
					song.clearRange(t, trkStart[t], trkStart[t] + length);
					continue;
				}
				sound = true;
				Clip c;
				c.take = w.take;
				c.start = trkStart[t];
				c.offset = trkOffset[t];
				c.length = length;
				c.name = song.label(t, ' ') + " " + w.take->file.substr(0, w.take->file.find('_'));
				song.place(t, c);
				song.rate = sesRate;
			}
			publishSong();
			if (any) {
				undo.after = song.snapshot();
				if (!undo.after.same(undo.before))
					recorded.push_back(undo);
				if (!sound)
					post(MSG_SILENT);
			}
		}
		for (int t = 0; t < TRACKS; ++t) {
			if (!(mask >> t & 1))
				continue;
			Writer& w = writer[t];
			if (w.frames > 0 && !(t >= ROWS && w.silent))
				savePeaks(w.path, *w.take);
			w.take.reset();
			takeOpen[t] = false;
			trk[t].store(TRK_IDLE, std::memory_order_release);
		}
	}

	// ================================================================ disk thread: automation
	AutoSet* autoSet = nullptr;  // audio thread
	std::atomic<AutoSet*> autoNext{nullptr}, autoOld{nullptr};
	AutoSet lastSet;             // what was handed over last
	uint32_t autoVersion = 0;
	struct Gesture {
		bool on = false;
		float old = 0.f;
		Curve c;
	} gesture[TRACKS][AUTOS];

	void takeAutoSet() {  // audio thread
		if (autoOld.load(std::memory_order_acquire))
			return;
		if (AutoSet* n = autoNext.exchange(nullptr, std::memory_order_acq_rel)) {
			autoOld.store(autoSet, std::memory_order_release);  // freed by the disk thread
			autoSet = n;
		}
	}

	void serviceAutos() {
		static const char* const names[AUTOS] = {"volume automation", "pan automation", "AUX 1 automation", "AUX 2 automation", "mute automation"};
		delete autoOld.exchange(nullptr, std::memory_order_acq_rel);
		uint32_t written = lastSet.written;
		AutoEvent e;
		while (autos.events.pop(e)) {
			Gesture& g = gesture[e.track][e.param];
			if (e.kind == AutoEvent::BEGIN) {
				g.on = true;
				g.old = e.old;
				g.c.assign(1, AutoPoint(e.t, e.v));
				continue;
			}
			if (e.kind == AutoEvent::POINT) {
				if (g.on)
					g.c.push_back(AutoPoint(e.t, e.v));
				continue;
			}
			++written;
			if (e.kind == AutoEvent::END) {
				if (!g.on)
					continue;
				g.c.push_back(AutoPoint(e.t, e.v));
				g.on = false;
			}
			std::lock_guard<std::mutex> lock(mx);
			Recorded undo;
			undo.name = names[e.param];
			undo.before = song.snapshot();
			Curve& c = song.tracks[e.track].autos[e.param];
			c = e.kind == AutoEvent::MUTE ? curve::writeMute(c, e.t, e.v, e.old) : curve::write(c, g.c, g.old);
			++song.version;
			undo.after = song.snapshot();
			recorded.push_back(undo);
		}
		AutoSet* n = nullptr;
		{
			std::lock_guard<std::mutex> lock(mx);
			if (written == lastSet.written && song.version == autoVersion)
				return;
			autoVersion = song.version;
			bool same = written == lastSet.written;
			for (int t = 0; t < TRACKS; ++t)
				for (int p = 0; p < AUTOS; ++p)
					if (!(lastSet.c[t][p] == song.tracks[t].autos[p])) {
						lastSet.c[t][p] = song.tracks[t].autos[p];
						same = false;
					}
			for (int t = 0; t < TRACKS; ++t) {
				std::vector<std::pair<int64_t, int64_t>> v;
				for (const Clip& c : song.tracks[t].clips)
					if (!v.empty() && v.back().second == c.start)
						v.back().second = c.end();
					else
						v.push_back(std::make_pair(c.start, c.end()));
				if (v != lastSet.busy[t]) {
					lastSet.busy[t].swap(v);
					same = false;
				}
			}
			if (!(lastSet.marks == song.marks)) {
				lastSet.marks = song.marks;
				same = false;
			}
			if (same)
				return;
		}
		lastSet.written = written;
		n = new AutoSet(lastSet);
		delete autoNext.exchange(n, std::memory_order_acq_rel);  // one that was never taken
	}

	// ================================================================ disk thread: playback
	ClipReader reader[TRACKS];
	uint32_t doneGen = 0;
	int set = 0;                      // set of rings being filled
	int64_t fillTick[TRACKS] = {};    // next sample to prepare, counted from the seek
	int64_t mapTick = 0, mapPos = 0;  // timeline position mapPos at sample mapTick, then on, looping
	Loop mapLoop, asked;              // loop in use; loop asked for when it was chosen
	bool dirty = false;               // the rings no longer match the song
	double ahead = SWAP_AHEAD;
	std::vector<Clip> clips[TRACKS];  // copy of the song used for reading
	std::string clipFolder;
	uint32_t clipVersion = 0;

	Loop wantedLoop() const {
		if (noLoop.load() || session.load() != SES_IDLE)
			return asked;  // not now
		const Grid g(rateA.load(), bpmA.load(), beatsA.load());
		Loop z;
		z.a = g.line(loopFrom.load(), 4);
		z.b = g.line(loopTo.load(), 4);
		z.on = loopOn.load() && z.b > z.a;
		return z;
	}

	void refreshClips() {
		std::lock_guard<std::mutex> lock(mx);
		if (song.version == clipVersion)
			return;
		clipVersion = song.version;
		if (clipFolder != song.folder) {
			for (int i = 0; i < TRACKS; ++i)
				reader[i].close();
			dirty = true;
		}
		clipFolder = song.folder;
		for (int i = 0; i < TRACKS; ++i)
			if (!(clips[i] == song.tracks[i].clips)) {
				clips[i] = song.tracks[i].clips;
				dirty = true;
			}
		for (int t = 0; t < TRACKS; ++t)
			if (reading[t] != song.used(t)) {
				reading[t] = song.used(t);
				if (reading[t])
					makeRings(t);
				dirty = true;
			}
	}

	void startMap(int64_t tick, int64_t p, bool allowLoop) {
		mapTick = tick;
		asked = Loop();
		if (allowLoop)
			asked = wantedLoop();
		mapLoop = asked;
		mapLoop.on = asked.on && p < asked.b;  // from beyond the zone: plays on
		mapPos = p;
		for (int t = 0; t < TRACKS; ++t)
			fillTick[t] = tick;
	}

	// After a seek. The audio thread does not touch the rings.
	void prepare(int64_t p) {
		refreshClips();
		dirty = false;
		swapState.store(0);
		set = 0;
		for (int t = 0; t < TRACKS; ++t)
			if ((has[0][t] = reading[t]))
				playRing[0][t].reset();
		startMap(0, p, !noLoop.load());
		prefill();
		nextSet = 0;
		nextLoop = mapLoop;
	}
	void prefill() {
		for (uint32_t n = 0; n < PREFILL; n += CHUNK)
			for (int t = 0; t < TRACKS; ++t)
				if (has[set][t])
					fillTrack(t);
	}
	// While playing: the other set, from a point ahead
	void prepareSwap() {
		const int64_t at = ticksA.load() + (int64_t)(ahead * rateA.load());
		int64_t p = at + aheadA.load();
		if (mapLoop.on)
			p = mapLoop.wrap(p);
		dirty = false;
		const Loop before = mapLoop, askedBefore = asked;
		const int64_t tick0 = mapTick, pos0 = mapPos;
		int64_t fill0[TRACKS];
		std::copy(fillTick, fillTick + TRACKS, fill0);
		set ^= 1;
		for (int t = 0; t < TRACKS; ++t)
			if ((has[set][t] = reading[t]))
				playRing[set][t].reset();
		const bool sameLoop = noLoop.load() || session.load() != SES_IDLE;
		startMap(at, p, !sameLoop);
		if (sameLoop) {
			asked = askedBefore;
			mapLoop = before;
		}
		prefill();
		if (at - ticksA.load() < (int64_t)(0.02 * rateA.load())) {  // too slow: again, further ahead
			ahead = std::min(1.0, ahead * 2);
			set ^= 1;
			mapTick = tick0;
			mapPos = pos0;
			mapLoop = before;
			asked = askedBefore;
			std::copy(fill0, fill0 + TRACKS, fillTick);
			dirty = true;
			return;
		}
		swapAt = at;
		nextSet = set;
		nextLoop = mapLoop;
		swapState.store(1, std::memory_order_release);
	}

	void fillTrack(int t) {
		std::fill(block.begin(), block.end(), 0.f);
		const double sr = rateA.load();
		uint32_t done = 0;
		while (done < CHUNK) {
			const int64_t raw = mapPos + fillTick[t] - mapTick, p = mapLoop.wrap(raw);
			uint32_t n = CHUNK - done;
			if (mapLoop.on)
				n = (uint32_t)std::min<int64_t>(n, mapLoop.b - p);
			float* out = &block[(size_t)done * 2];
			renderClips(reader[t], clips[t], clipFolder, sr, p, n, out, &mx);
			if (mapLoop.on) {  // soft edges where the loop turns
				const int64_t up = edgeIn(sr), down = edgeOut(sr);
				for (uint32_t i = 0; i < n; ++i) {
					const int64_t q = p + i;
					float g = 1.f;
					if (raw + i >= mapLoop.b && q - mapLoop.a < up)
						g = (float)(q - mapLoop.a + 1) / (float)(up + 1);
					if (mapLoop.b - q <= down)
						g = std::min(g, (float)(mapLoop.b - q) / (float)(down + 1));
					out[i * 2] *= g;
					out[i * 2 + 1] *= g;
				}
			}
			done += n;
			fillTick[t] += n;
		}
		for (uint32_t i = 0; i < CHUNK; ++i)
			playRing[set][t].push(block[i * 2], block[i * 2 + 1]);
	}

	// ================================================================ disk thread: waveforms
	// Kept next to the audio ("003_BASS.wav.peaks"), computed again if missing.
	static std::string peaksPath(const std::string& wav) { return wav + ".peaks"; }
	static void savePeaks(const std::string& wav, const Take& k) {
		FILE* f = std::fopen(peaksPath(wav).c_str(), "wb");
		if (!f)
			return;
		const uint32_t n = (uint32_t)k.peaks.fine.size();
		std::fwrite(k.twoPeaks() ? "TPK2" : "TPK1", 1, 4, f);  // 2: left then right
		std::fwrite(&n, 4, 1, f);
		std::fwrite(k.peaks.fine.data(), sizeof(Peak), n, f);
		std::fwrite(k.right.fine.data(), sizeof(Peak), k.right.fine.size(), f);
		std::fclose(f);
	}
	static bool loadPeaks(const std::string& wav, int64_t frames, int channels, std::vector<Peak>* out) {
		FILE* f = std::fopen(peaksPath(wav).c_str(), "rb");
		if (!f)
			return false;
		char magic[4];
		uint32_t n = 0;
		// a stereo take with one list for both channels: from before, computed again
		bool ok = std::fread(magic, 1, 4, f) == 4 && std::memcmp(magic, channels > 1 ? "TPK2" : "TPK1", 4) == 0 && std::fread(&n, 4, 1, f) == 1 &&
		          (int64_t)n == (frames + PEAK_FRAMES - 1) / PEAK_FRAMES;
		for (int c = 0; ok && c < (channels > 1 ? 2 : 1); ++c) {
			out[c].resize(n);
			ok = std::fread(out[c].data(), sizeof(Peak), n, f) == n;
		}
		std::fclose(f);
		return ok;
	}

	struct PeakJob {
		TakeRef take;
		std::string path;
		FILE* f = nullptr;
		rec::WavInfo info;
		int64_t left = 0;
		PeakBuilder builder;
		std::vector<Peak> out[2];
		void close() {
			if (f)
				std::fclose(f);
			*this = PeakJob();
		}
		PeakJob() {}
	} job;
	uint32_t peaksVersion = 0;  // song version already looked at

	void finishPeaks(bool save) {
		{
			std::lock_guard<std::mutex> lock(mx);
			job.take->peaks.clear();
			job.take->right.clear();
			job.take->addPeaks(job.out);
			job.take->peaksReady = true;
			++song.version;
		}
		if (save)
			savePeaks(job.path, *job.take);
		job.close();
	}

	bool servicePeaks() {
		if (!job.take) {
			{
				std::lock_guard<std::mutex> lock(mx);
				if (song.version == peaksVersion)
					return false;
				for (int t = 0; t < TRACKS && !job.take; ++t)
					for (const Clip& c : song.tracks[t].clips)
						if (!c.take->peaksReady) {
							job.take = c.take;
							job.path = rec::joinPath(song.folder, c.take->file);
							break;
						}
				if (!job.take) {
					peaksVersion = song.version;
					return false;
				}
			}
			job.f = std::fopen(job.path.c_str(), "rb");
			const bool ok = job.f && rec::parseWav(job.f, job.info) == rec::WAV_OK && job.info.blockAlign <= 8;
			{
				std::lock_guard<std::mutex> lock(mx);
				job.take->missing = !ok;
			}
			if (!ok) {
				finishPeaks(false);
				return true;
			}
			if (loadPeaks(job.path, job.info.frames, job.info.channels, job.out)) {
				finishPeaks(false);
				return true;
			}
			job.out[0].clear();
			job.out[1].clear();
			job.builder.stereo = job.info.channels > 1;
			job.left = job.info.frames;
			return true;
		}
		// one slice per pass: playback comes first
		const uint32_t n = (uint32_t)std::min<int64_t>(CHUNK, job.left);
		const size_t got = std::fread(bytes.data(), (size_t)job.info.blockAlign, n, job.f);
		const uint8_t* p = bytes.data();
		for (size_t i = 0; i < got; ++i, p += job.info.blockAlign) {
			float l, r;
			rec::decodeFrame(p, job.info, l, r);
			job.builder.add(l, r, job.out);
		}
		job.left -= (int64_t)got;
		if (got < n || job.left <= 0) {
			job.builder.flush(job.out);
			finishPeaks(true);
		}
		return true;
	}
};

}  // namespace tape8
