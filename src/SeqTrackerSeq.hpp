// SeqTracker sequencer: 8 tracks x 8 patterns x 64 lines, two commands per line, two outputs per
// track (X, Y). Time is counted in base steps (one line at x1) and scheduled to the sample: each
// line is evaluated half a line ahead (position, condition, probability, commands), then its events
// fire at their exact time. Internal tempo or external clock (interpolated between the pulses).
// Performance effects never write in the patterns: under REPEAT, ORDER or SPEED the normal playback
// goes on silently and a detour plays instead, so the track falls back in place afterwards.
// No Rack dependency (tests/SeqTracker_test.cpp). Spec: docs/Specs/SeqTracker_Specs.md sections 2-4, 7.
#pragma once
#include "SeqTrackerParams.hpp"

namespace trk {

constexpr int kQueue = 40;          // events waiting per track (two lines of 16 repeats at most)
constexpr double kEps = 1e-7;       // base steps
constexpr float kGap = 0.001f;      // gate low between two notes that touch (s)
constexpr float kPulse = 0.005f;    // clock / reset pulses of the MOD outputs (s)

struct Rng {
    uint32_t s = 0x9E3779B9u;
    void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uniform() { return (next() >> 8) * (1.f / 16777216.f); }
    int range(int n) { return n > 0 ? (int)(next() % (uint32_t)n) : 0; }
};

struct Event {
    double t = 0.0;         // base steps
    double len = 0.0;       // base steps, < 0 = infinite
    double glide = 0.0;     // base steps
    uint8_t note = N_EMPTY; // raw note (OFF or value)
    int16_t deg = 0;        // NOTE: degree, transpositions included
    uint8_t vel = 0;
    uint8_t fill = 0;       // 0 always, 1 only in Fill, 2 only outside
    uint8_t cv = 0;         // commands CV1..CV8 of the line: input + 1 (0 = none), and amount (%)
    int8_t cvAmt = 0;
    uint8_t cv2 = 0;
    int8_t cvAmt2 = 0;
    int8_t line = -1;
};

// what a track sends to its outputs
struct Voice {
    double from = 0.0, to = 0.0, t0 = 0.0, dur = 0.0;     // pitch (volts) or MOD X (volts), glide
    float now = 0.f;
    float y = 0.f, yFrom = 0.f;                           // MOD Y (volts)
    int vel = 0;                                          // last velocity
    bool gate = false;
    double off = -1.0;                                    // gate closes at this time, < 0: never
    float gap = 0.f, trig = 0.f, hear = 0.f;              // seconds left
};

struct Perf {
    int8_t fx[kPerf];                   // row of each effect, -1 = off
    uint8_t mask = 0xFF;                // tracks touched
    int thin[kTracks], trsp[kTracks];   // per track (knobs): %, degrees
    Perf() { off(); }
    void off() {
        for (int i = 0; i < kPerf; i++) fx[i] = -1;
        for (int t = 0; t < kTracks; t++) { thin[t] = 100; trsp[t] = 0; }
    }
    int get(int f, int t) const { return (mask >> t) & 1 ? fx[f] : -1; }
};

// what a track plays instead of its normal line under REPEAT, ORDER, SPEED
struct Detour {
    bool on = false, own = false;       // own: its lines do not fall on the normal ones
    int rep = -1, ord = -1, spd = -1;
    long c = 0;                         // lines since the start of the effect
    int i0 = 0, walk = 0;               // normal position at the start; DRNK
    uint8_t winPat[kRptMax] = {}, winLine[kRptMax] = {};    // lines heard before REPEAT, 0 = the last one
    double anchor = 0.0, L = 1.0;
    long k = 0;
    int pos = -1, pat = 0;
    double at = 0.0;
};

struct Track {
    Pattern pat[kPatterns];
    int cur = 0, target = 0;
    int chainLo = -1, chainHi = -1;
    int set[P_BPM];                     // track settings (indexes P_TYPE .. P_TRIG)
    Line fresh;                         // values of the new lines
    bool mute = false;

    // ---- playback
    double anchor = 0.0, L = 1.0;       // time of line k = 0 at the current rate, line length
    long k = 0, count = 0;
    int loops = 0;                      // chain: loops of the pattern already played
    int runRate = kRateX1;
    int pos = -1, played = -1;          // line evaluated; line heard now
    int playedPat = 0;
    int walked = 0, pend = 1;
    int jump = -1;                      // JMP: next line
    int trs = 0;                        // TRS: until the end of the pattern
    uint16_t pass[kLines];              // times each line was reached since start / pattern change
    uint8_t acc[kLines];                // ACC: plays of each line
    double playedAt = 0.0;              // time at which `pos` becomes `played`
    Event q[kQueue];
    int qn = 0;
    Detour d;
    uint8_t oldPat[kRptMax] = {}, oldLine[kRptMax] = {};    // last lines, ring
    long olds = 0;
    Voice v;

    Track() { init(); }
    void init() {
        for (int i = 0; i < kPatterns; i++) pat[i].clear();
        cur = target = 0;
        chainLo = chainHi = -1;
        for (int p = 0; p < P_BPM; p++) set[p] = def(p).def;
        fresh = Line();
        fresh.note = kNoteZero;
        mute = false;
        resetPasses();
        qn = 0;
    }
    int type() const { return set[P_TYPE]; }
    bool chained() const { return chainLo >= 0 && chainHi > chainLo; }
    Pattern& p() { return pat[cur]; }
    const Pattern& p() const { return pat[cur]; }
    void resetPasses() { std::memset(pass, 0, sizeof(pass)); std::memset(acc, 0, sizeof(acc)); trs = 0; jump = -1; loops = 0; }
};

// what a preset holds: everything but the clock input, FOLW and the MIDI ports
struct State {
    struct T {
        Pattern pat[kPatterns];
        int set[P_BPM];
        Line fresh;
        int cur = 0, chainLo = -1, chainHi = -1;
        bool mute = false;
    };
    T tr[kTracks];
    SongStep song[kSong];
    int bpm = 120, scale = 0, root = 0;
    bool songOn = false;
    State() { clear(); }
    void clear() {                      // a new module
        for (int t = 0; t < kTracks; t++) {
            T& x = tr[t];
            for (int k = 0; k < kPatterns; k++) x.pat[k].clear();
            for (int p = 0; p < P_BPM; p++) x.set[p] = def(p).def;
            x.fresh = Line();
            x.fresh.note = kNoteZero;
            x.cur = 0;
            x.chainLo = x.chainHi = -1;
            x.mute = false;
        }
        for (int i = 0; i < kSong; i++) song[i] = SongStep();
        bpm = 120;
        scale = root = 0;
        songOn = false;
    }
};

struct Seq {
    Track track[kTracks];
    int bpm = 120, scale = 0, root = 0, follow = 0, clkIn = 0;
    bool running = false;
    bool fill = false;
    float cv[8] = {};                   // CV inputs (volts)
    float outX[kTracks] = {}, outY[kTracks] = {};
    uint8_t fired = 0;                  // tracks that played since the last look (LED flash)
    double t = 0.0;
    Rng rng;
    Perf perf;

    // ---- song: rows of patterns, a step lasts its longest pattern; then all the tracks restart
    SongStep song[kSong];
    bool songOn = false;
    int songStep = -1;                  // step played, -1 = none
    int songNext = 0;                   // step that comes at songEnd
    double songT0 = 0.0, songLen = 1.0, songEnd = 0.0;
    double barT0 = 0.0;                 // the bars (16 base steps) are counted from here

    // ---- preset asked while playing: swapped with the present state at pendAt
    State* pend = nullptr;              // holds what was playing once loaded
    double pendAt = 0.0;
    bool pendDone = false;

    // ---- metronome: a click every 4 base steps, accent every 16
    int metro = MT_REC, metroVol = 60;
    bool recording = false;             // set by the controller layer
    long clickBeat = -1;
    float clickAge = 1.f, clickHz = 1000.f, outClick = 0.f;

    // ---- external clock
    bool ext = false, armed = false;    // armed: waits for the first pulse
    long pulses = 0;                    // pulses since the start
    double period = 0.0;                // seconds between pulses (0 = not known)
    double since = 1e9;                 // seconds since the last pulse
    long beat = -1;                     // last base step sent by CLK
    float clkPulse = 0.f, rstPulse = 0.f;

    // ------------------------------------------------------------ parameters
    int count(int p, int tr, const Line* l) const {
        if (p == P_NOTE) return noteCount(track[tr].type());
        if (p == P_VAL1) return l ? cmdDef(l->cmd[0]).count : 1;
        if (p == P_VAL2) return l ? cmdDef(l->cmd[1]).count : 1;
        return def(p).count;
    }
    // line >= 0: a line of the pattern played; -1: values of the new lines (line parameters)
    Line& lineRef(int tr, int line) { return line < 0 ? track[tr].fresh : track[tr].p().line[line]; }
    const Line& lineRef(int tr, int line) const { return line < 0 ? track[tr].fresh : track[tr].p().line[line]; }
    int get(int p, int tr, int line = -1) const {
        const Track& T = track[tr];
        const Line& l = lineRef(tr, line);
        switch (p) {
            case P_NOTE: return noteToIndex(T.type(), l.note);
            case P_VEL: return l.vel;
            case P_LEN: return l.len;
            case P_PROB: return l.prob;
            case P_CMD1: return l.cmd[0];
            case P_VAL1: return l.val[0];
            case P_CMD2: return l.cmd[1];
            case P_VAL2: return l.val[1];
            case P_LAST: return T.p().last;
            case P_BPM: return bpm - kBpmMin;
            case P_SCAL: return scale;
            case P_ROOT: return root;
            case P_FOLW: return follow;
            case P_CLKI: return clkIn;
            case P_PTHIN: return perf.thin[tr];
            case P_METR: return metro;
            case P_MVOL: return metroVol;
            case P_PTRSP: return perf.trsp[tr] - def(p).offset;
            default: return p >= P_TYPE && p < P_BPM ? T.set[p] : 0;
        }
    }
    void set(int p, int tr, int v, int line = -1) {
        Track& T = track[tr];
        Line& l = lineRef(tr, line);
        v = clampi(v, 0, count(p, tr, &l) - 1);
        switch (p) {
            case P_NOTE:
                l.note = noteFromIndex(T.type(), v);
                if (line < 0 && l.note < N_FIRST) l.note = defaultNote(T.type());   // a new line always plays
                break;
            case P_VEL: l.vel = (uint8_t)v; break;
            case P_LEN: l.len = (uint8_t)v; break;
            case P_PROB: l.prob = (uint8_t)v; break;
            case P_CMD1: case P_CMD2: {
                const int i = p == P_CMD2;
                if (l.cmd[i] == v) break;
                // the same family keeps its value (RTR / RUP / RDN, CV1..CV8)
                const bool rep = l.cmd[i] >= C_RTR && l.cmd[i] <= C_RDN && v >= C_RTR && v <= C_RDN;
                const bool cvs = l.cmd[i] >= C_CV1 && v >= C_CV1;
                l.cmd[i] = (uint8_t)v;
                if (!rep && !cvs) l.val[i] = cmdDef(v).def;
                break;
            }
            case P_VAL1: l.val[0] = (uint8_t)v; break;
            case P_VAL2: l.val[1] = (uint8_t)v; break;
            case P_LAST: T.p().last = v; break;
            case P_BPM: bpm = v + kBpmMin; break;
            case P_SCAL: scale = v; break;
            case P_ROOT: root = v; break;
            case P_FOLW: follow = v; break;
            case P_CLKI: clkIn = v; period = 0.0; break;
            case P_PTHIN: perf.thin[tr] = v; break;
            case P_METR: metro = v; break;
            case P_MVOL: metroVol = v; break;
            case P_PTRSP: perf.trsp[tr] = v + def(p).offset; break;
            case P_TYPE:
                T.set[P_TYPE] = v;
                T.fresh.note = defaultNote(v);
                T.v = Voice();
                break;
            default: if (p >= P_TYPE && p < P_BPM) T.set[p] = v; break;
        }
    }
    void format(int p, int tr, int line, char* b, size_t n) const {
        const Line& l = lineRef(tr, line);
        const int v = get(p, tr, line);
        if (p == P_NOTE && track[tr].type() == TT_DRUM) std::snprintf(b, n, "%s", l.note >= N_FIRST ? "ON" : "OFF");
        else if (p == P_NOTE) formatNote(tr, l, b, n);
        else if (p == P_LEN && !usesLen(track[tr].type())) std::snprintf(b, n, "---");
        else if (p == P_CMD1 || p == P_CMD2) cmdName(v, b, n);
        else if (p == P_VAL1) formatCmdValue(l.cmd[0], v, b, n);
        else if (p == P_VAL2) formatCmdValue(l.cmd[1], v, b, n);
        else formatParam(p, v, b, n);
    }
    // note column on 3 characters: note name, velocity (DRUM), value (MOD)
    void formatNote(int tr, const Line& l, char* b, size_t n) const {
        const int ty = track[tr].type();
        if (!sounds(ty, l.note)) std::snprintf(b, n, "---");
        else if (l.note == N_OFF) std::snprintf(b, n, "OFF");
        else if (ty == TT_NOTE) noteName(semis(degreeOf(l.note)), b, n);
        else if (ty == TT_DRUM) std::snprintf(b, n, "%d", l.vel);
        else std::snprintf(b, n, "%d", track[tr].set[P_RNGX] == RG_BI5 ? modX(l.note) - 64 : modX(l.note));
    }
    int semis(int degree) const { return clampi(degreeToSemis(scale, degree) + root, -kMaxSemis, kMaxSemis); }

    // ------------------------------------------------------------ edits
    void put(int tr, int line) {                       // a new line with the values of the track
        Track& T = track[tr];
        T.p().line[line] = T.fresh;
        if (!sounds(T.type(), T.fresh.note) || T.fresh.note == N_OFF) T.p().line[line].note = defaultNote(T.type());
    }
    void copyPattern(int st, int sp, int dt, int dp) {
        if (st == dt && sp == dp) return;
        track[dt].pat[dp] = track[st].pat[sp];
    }
    void setTarget(int i, int k) {
        track[i].target = k;
        if (!running && track[i].cur != k) { track[i].cur = k; track[i].resetPasses(); }
    }
    void launchRow(int k) { for (int i = 0; i < kTracks; i++) { clearChain(i); setTarget(i, k); } }
    void setChain(int i, int lo, int hi) {
        track[i].loops = 0;
        track[i].chainLo = lo < hi ? lo : hi;
        track[i].chainHi = lo < hi ? hi : lo;
    }
    void clearChain(int i) { track[i].chainLo = track[i].chainHi = -1; }

    // ------------------------------------------------------------ song
    int songFind(int from) const {                     // first step written from there, -1 = none
        for (int i = 0; i < kSong; i++) if (song[posMod(from + i, kSong)].row) return posMod(from + i, kSong);
        return -1;
    }
    double nextBar() const { return barT0 + (std::floor((t - barT0) / 16.0 + kEps) + 1.0) * 16.0; }
    void setSong(bool on) {
        if (on && songFind(0) < 0) on = false;
        songOn = on;
        songStep = -1;
        if (on) { songNext = 0; songEnd = nextBar(); }
    }
    // from a step: at the next bar, or at the start if stopped
    void songGo(int step) {
        songOn = true;
        songNext = step;
        if (running) songEnd = nextBar();
    }
    // all the tracks from their first line at `at`; what was ready for later is dropped
    void restartTracks(double at) {
        barT0 = at;
        clickBeat = -1;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.anchor = at; T.k = 0; T.count = 0; T.pos = -1; T.qn = 0;
            T.d.anchor = at; T.d.k = 0;
            T.resetPasses();
        }
    }
    void songEnter(double at) {
        const int s = songFind(songNext);
        if (s < 0) { songOn = false; songStep = -1; return; }
        const int row = song[s].row - 1;
        double len = 0.0, any = 0.0;                   // the empty patterns do not count, unless all are
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.cur = T.target = row;
            const double x = (T.p().last + 1) * lineLength(T.set[P_RATE]);
            if (x > any) any = x;
            if (x > len && !T.p().empty()) len = x;
        }
        songLen = len > 0.0 ? len : any;
        songStep = s;
        songNext = s + 1;
        songT0 = at;
        songEnd = at + songLen * (song[s].rep + 1);
        restartTracks(at);
    }

    // ------------------------------------------------------------ presets
    void capture(State& s) const {
        for (int i = 0; i < kTracks; i++) {
            const Track& T = track[i];
            State::T& x = s.tr[i];
            for (int k = 0; k < kPatterns; k++) x.pat[k] = T.pat[k];
            for (int p = 0; p < P_BPM; p++) x.set[p] = T.set[p];
            x.fresh = T.fresh;
            x.cur = T.target; x.chainLo = T.chainLo; x.chainHi = T.chainHi;
            x.mute = T.mute;
        }
        for (int i = 0; i < kSong; i++) s.song[i] = song[i];
        s.bpm = bpm; s.scale = scale; s.root = root; s.songOn = songOn;
    }
    // the playback goes on at the same place, with the new contents
    void load(const State& s) {
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            const State::T& x = s.tr[i];
            for (int k = 0; k < kPatterns; k++) T.pat[k] = x.pat[k];
            const bool type = T.set[P_TYPE] != x.set[P_TYPE];
            for (int p = 0; p < P_BPM; p++) T.set[p] = x.set[p];
            T.fresh = x.fresh;
            T.cur = T.target = x.cur; T.chainLo = x.chainLo; T.chainHi = x.chainHi;
            T.mute = x.mute;
            T.resetPasses();
            T.qn = 0;
            if (type) T.v = Voice();
            if (T.v.gate) { T.v.gate = false; T.v.gap = kGap; }
        }
        for (int i = 0; i < kSong; i++) song[i] = s.song[i];
        bpm = s.bpm; scale = s.scale; root = s.root;
        songOn = false;
        songStep = -1;
        songNext = 0;
        if (s.songOn) setSong(true);
    }
    // x: the state to load, replaced by the present one; at the next bar if atBar and playing
    void recall(State* x, bool atBar) {
        pend = x;
        pendAt = nextBar();
        if (!running || armed || !atBar) recallNow(false);
    }
    void recallNow(bool restart) {
        State* x = pend;
        pend = nullptr;
        pendDone = true;
        swapWith(*x);
        if (!restart) return;
        for (int i = 0; i < kTracks; i++) {            // from line 1, at the speed of the preset
            Track& T = track[i];
            T.runRate = T.set[P_RATE];
            T.L = lineLength(T.runRate);
            if (T.chained()) T.cur = T.target = T.chainLo;
        }
        restartTracks(pendAt);
        if (songOn) songEnter(pendAt);
    }
    State spare;
    void swapWith(State& x) { capture(spare); load(x); x = spare; }

    // ------------------------------------------------------------ transport
    void rewind() {
        t = 0.0;
        pulses = 0;
        beat = -1;
        barT0 = 0.0;
        clickBeat = -1;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.anchor = 0.0; T.k = 0; T.count = 0; T.pos = T.played = -1; T.qn = 0;
            T.d = Detour();
            T.olds = 0;
            T.runRate = T.set[P_RATE];
            T.L = lineLength(T.runRate);
            if (T.chained()) T.target = T.chainLo;
            T.cur = T.target;
            T.resetPasses();
            settle(T);
        }
        songStep = -1;
        if (songOn && running) { songEnter(0.0); }
    }
    // glides end, gates close (their times refer to the clock that stops or goes back to 0)
    static void settle(Track& T) {
        T.v.gate = false;
        T.v.dur = 0.0;
        T.v.from = T.v.to;
        T.v.now = (float)T.v.to;
        T.v.yFrom = T.v.y;
        T.v.hear = 0.f;
    }
    void start() {
        running = true;
        rewind();
        armed = ext;
        rstPulse = kPulse;
        if (armed && since < 0.002) pulse();           // the clock came just before: it counts
    }
    void stop() {
        running = armed = false;
        songStep = -1;
        songNext = 0;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.qn = 0;
            T.d = Detour();
            T.cur = T.target;
            T.pos = T.played = -1;
            settle(T);
        }
    }
    void reset() { songNext = 0; if (running) start(); else rewind(); }
    static double lineLength(int r) { const Rate x = rate(r); return (double)x.q / x.p; }
    double pulseSteps() const { return clkIn ? 1.0 / 6.0 : 1.0; }
    double stepSeconds() const {
        return ext && period > 0.0 ? period / pulseSteps() : 15.0 / bpm;
    }
    // clock cable plugged or removed: the playback goes on from where it is
    void setExternal(bool on) {
        if (on == ext) return;
        ext = on;
        armed = false;
        period = 0.0;
        if (on) pulses = (long)std::floor(t / pulseSteps() + kEps);
    }
    // a pulse of the clock input
    void clockIn() {
        if (since < 4.0) period = since;               // longer: the clock was stopped
        since = 0.0;
        if (running) pulse();
    }
    void pulse() {
        if (armed) { armed = false; pulses = 0; }
        else pulses++;
        const double x = pulses * pulseSteps();
        if (t < x) t = x;
    }

    // ------------------------------------------------------------ order of the lines
    int startPos(Track& T) {
        const int last = T.p().last;
        T.walked = 0;
        T.pend = 1;
        if (T.set[P_DIR] == DIR_REV) return last;
        if (T.set[P_DIR] == DIR_RND) return rng.range(last + 1);
        return 0;
    }
    bool loopEnd(Track& T) {                           // true: another pattern
        T.trs = 0;
        if (T.cur == T.target && T.chained() && songStep < 0) {  // the song replaces the chains
            if (T.cur >= T.chainLo && T.cur <= T.chainHi && ++T.loops <= T.p().rep) return false;
            T.loops = 0;
            T.target = T.cur < T.chainLo || T.cur >= T.chainHi ? T.chainLo : T.cur + 1;
        }
        if (T.cur == T.target) return false;
        T.cur = T.target;
        T.resetPasses();
        return true;
    }
    void advance(Track& T) {
        const int j = T.jump, dir = T.set[P_DIR];
        T.jump = -1;
        if (T.pos < 0) { T.cur = T.target; T.pos = startPos(T); return; }
        const int last = T.p().last, n = last + 1;
        if (j >= 0 && j <= last) { T.pos = j; return; }
        if (dir == DIR_FWD || dir == DIR_REV) {
            if (T.pos > last || T.pos == (dir == DIR_FWD ? last : 0)) { loopEnd(T); T.pos = startPos(T); }
            else T.pos += dir == DIR_FWD ? 1 : -1;
            return;
        }
        if (++T.walked >= n) {
            T.walked = 0;
            if (loopEnd(T)) { T.pos = startPos(T); return; }
        }
        if (T.pos > last || n == 1) { T.pos = 0; return; }
        if (dir == DIR_PEND) {
            if (T.pos + T.pend > last || T.pos + T.pend < 0) T.pend = -T.pend;
            T.pos += T.pend;
        } else if (dir == DIR_RND) {
            T.pos = rng.range(n);
        } else {
            const uint32_t r = rng.next() & 3u;
            T.pos = posMod(T.pos + (r < 2 ? 1 : r == 2 ? -1 : 0), n);
        }
    }

    // ------------------------------------------------------------ lines
    void push(Track& T, const Event& e) {
        if (T.qn >= kQueue) return;
        int i = T.qn++;
        while (i > 0 && T.q[i - 1].t > e.t) { T.q[i] = T.q[i - 1]; i--; }
        T.q[i] = e;
    }
    void evaluate(int tr) {
        Track& T = track[tr];
        const double nominal = T.anchor + T.k * T.L;
        const bool odd = (T.count & 1) != 0;
        T.k++;
        T.count++;
        advance(T);
        const double d = 2.0 * (def(P_SWNG).offset + T.set[P_SWNG]) / 100.0 - 1.0;   // 0 .. 0.5
        const double at = nominal + (odd ? d * T.L : 0.0);
        const double room = T.L * (odd ? 1.0 - d : 1.0 + d);     // until the next line
        T.playedAt = at;
        detourUpdate(tr, nominal, at);
        T.oldPat[T.olds % kRptMax] = (uint8_t)T.cur;
        T.oldLine[T.olds % kRptMax] = (uint8_t)T.pos;
        T.olds++;
        playLine(tr, T.cur, T.pos, at, room, T.L, true);
        if (T.d.on && !T.d.own) detourLine(tr, at, room, T.L);
    }

    // ------------------------------------------------------------ detour (REPEAT, ORDER, SPEED)
    // The effects start, change and end on the normal lines; `at`: time of the line T.pos.
    void detourUpdate(int tr, double nominal, double at) {
        Track& T = track[tr];
        Detour& D = T.d;
        const int r = perf.get(PF_RPT, tr), o = perf.get(PF_ORD, tr), s = perf.get(PF_SPD, tr);
        const double L = T.L * (r == kPerfRows - 1 ? 0.5 : 1.0) / (s >= 0 ? perfSpeed(s) : 1.0);
        if (r == D.rep && o == D.ord && s == D.spd && (!D.on || L == D.L)) return;
        if (r >= 0 && D.rep < 0) {                               // the lines just heard
            const int n = T.p().last + 1;
            for (int i = 0; i < kRptMax; i++) {
                const bool known = i < T.olds;
                const long j = T.olds - 1 - i;
                D.winPat[i] = known ? T.oldPat[j % kRptMax] : (uint8_t)T.cur;
                D.winLine[i] = known ? T.oldLine[j % kRptMax] : (uint8_t)posMod(T.pos - 1 - i, n);
            }
        }
        if (!D.on || r != D.rep || o != D.ord) {
            D.c = 0;
            D.i0 = T.pos;
            D.walk = r >= 0 ? 0 : T.pos;
        }
        D.rep = r; D.ord = o; D.spd = s;
        D.on = r >= 0 || o >= 0 || s >= 0;
        D.own = D.on && (s >= 0 || r == kPerfRows - 1);
        D.L = L;
        D.anchor = nominal;
        D.k = 0;
        const double from = (D.own ? nominal : at) - kEps;       // what was to be heard from here is dropped
        while (T.qn > 0 && T.q[T.qn - 1].t >= from) T.qn--;
    }
    // index of the next line, 0 .. n-1
    int detourIndex(const Track& T, Detour& D, int n) {
        const int dir = T.set[P_DIR], i0 = D.rep >= 0 ? 0 : D.i0, c = (int)(D.c++ % (1L << 24));
        int o = D.ord;
        if (o < 0) {                                             // the order of the track
            if (D.rep >= 0 || dir == DIR_FWD) return posMod(i0 + c, n);
            if (dir == DIR_REV) return posMod(i0 - c, n);
            o = dir == DIR_PEND ? ORD_PEND : dir == DIR_RND ? ORD_RND : ORD_DRNK;
        }
        const int k = posMod(i0 + c, n);
        switch (o) {
            case ORD_REV: return posMod(D.rep < 0 && dir == DIR_REV ? i0 + 2 + c : i0 - 2 - c, n);   // turns back
            case ORD_PEND: { const int m = n > 1 ? 2 * n - 2 : 1, x = posMod(i0 + c, m); return x < n ? x : m - x; }
            case ORD_RND: return rng.range(n);
            case ORD_DRNK: {
                const int x = posMod(D.walk, n);
                const uint32_t r = rng.next() & 3u;
                D.walk = x + (r < 2 ? 1 : r == 2 ? -1 : 0);
                return x;
            }
            case ORD_EVOD: return k < n / 2 ? 2 * k + 1 : 2 * (k - n / 2);
            case ORD_ENDS: return k & 1 ? n - 1 - k / 2 : k / 2;
            case ORD_SWAP: return (k ^ 1) < n ? k ^ 1 : k;
            default: return posMod(i0 + c / 2, n);
        }
    }
    void detourLine(int tr, double at, double room, double L) {
        Track& T = track[tr];
        Detour& D = T.d;
        if (D.rep >= 0) {
            const int n = rptLines(D.rep), i = n - 1 - detourIndex(T, D, n);
            D.pat = D.winPat[i];
            D.pos = D.winLine[i];
        } else {
            D.pat = T.cur;
            D.pos = detourIndex(T, D, T.p().last + 1);
        }
        D.at = at;
        playLine(tr, D.pat, D.pos, at, room, L, false);
    }

    // Conditions, probability, commands and events of a line. normal: the line of the normal playback,
    // the only one that counts passes and moves the track, silent under a detour.
    void playLine(int tr, int pat, int pos, double at, double room, double L, bool normal) {
        Track& T = track[tr];
        const Line& l = T.pat[pat].line[pos];
        // in a detour: as the last time the line was reached
        const bool known = pat == T.cur && T.pass[pos] > 0;
        const int pass = normal ? T.pass[pos] : known ? T.pass[pos] - 1 : 0;
        if (normal && T.pass[pos] < 0xFFFF) T.pass[pos]++;
        if (l.empty()) return;

        Event e;
        for (int i = 0; i < kFx; i++) {                          // conditions first: they rule the whole line
            if (l.cmd[i] != C_CND) continue;
            const int c = l.val[i];
            if (c == CND_FILL) e.fill = 1;
            else if (c == CND_NOFILL) e.fill = 2;
            else if (c == CND_FIRST) { if (pass != 0) return; }
            else { int a, b; condAB(c, a, b); if (pass % b != a - 1) return; }
        }
        if (l.prob < 100 && rng.uniform() * 100.f >= l.prob) return;
        const bool now = normal && (e.fill == 0 || (e.fill == 1) == fill);   // commands that move the track: Fill as it is now

        int reps = 1, ramp = 0, rnd = 0, rvl = 0, acc = 0;
        double delay = 0.0, glide = T.set[P_GLID] * L / 16.0;
        for (int i = 0; i < kFx; i++) {
            const int c = l.cmd[i], v = l.val[i] + cmdDef(c).offset;
            switch (c) {
                case C_RTR: reps = v; ramp = 0; break;
                case C_RUP: reps = v; ramp = 1; break;
                case C_RDN: reps = v; ramp = -1; break;
                case C_DLY: delay = v / 100.0; break;
                case C_GLD: glide = v * L / 16.0; break;
                case C_RND: rnd = v; break;
                case C_RVL: rvl = v; break;
                case C_ACC: acc = v; break;
                case C_TRS: if (now) T.trs = v; break;
                case C_JMP: if (now) T.jump = v - 1; break;
                case C_NXT: if (now) T.target = v - 1; break;
                default:
                    if (c >= C_CV1) {
                        if (!e.cv) { e.cv = (uint8_t)(c - C_CV1 + 1); e.cvAmt = (int8_t)v; }
                        else { e.cv2 = (uint8_t)(c - C_CV1 + 1); e.cvAmt2 = (int8_t)v; }
                    }
                    break;
            }
        }
        if (!sounds(T.type(), l.note)) return;

        e.note = l.note;
        e.line = (int8_t)pos;
        e.glide = glide;
        const int roll = perf.get(PF_ROLL, tr), up = perf.get(PF_TRSP, tr), chaos = perf.get(PF_RND, tr);
        if (roll >= 0) reps = perfRoll(roll) ? perfRoll(roll) : perfRandomRoll();
        if (l.note == N_OFF || T.type() == TT_MOD) reps = 1;     // nothing to repeat
        int deg = degreeOf(l.note) + T.set[P_TRSP] + def(P_TRSP).offset + T.trs + perf.trsp[tr];
        if (up >= 0) deg += perfTranspose(up, scaleDef(scale).n);
        if (chaos >= 0) deg += rng.range(2 * perfChaos(chaos) + 1) - perfChaos(chaos);
        if (rnd) deg += rng.range(2 * rnd + 1) - rnd;
        if (acc) {
            const int n = (acc < 0 ? -acc : acc) + 1, c = normal ? T.acc[pos] % n : known ? posMod(T.acc[pos] - 1, n) : 0;
            deg += acc < 0 ? -c : c;
            if (normal) T.acc[pos] = (uint8_t)((c + 1) % n);
        }
        if (normal && T.d.on) return;
        const int thin = perf.get(PF_THIN, tr), keep = perf.thin[tr] * (thin >= 0 ? perfThin(thin) : 100);
        if (keep < 10000 && rng.uniform() * 10000.f >= keep) return;
        e.deg = (int16_t)deg;
        int vel = l.vel;
        if (rvl) vel = clampi(vel + rng.range(2 * rvl + 1) - rvl, 1, 127);
        const double first = at + delay * room, each = (at + room - first) / reps;
        const int gate = perf.get(PF_GATE, tr);
        const double lines = gate >= 0 ? perfGate(gate) : lenInfinite(l.len) ? -1.0 : lenLines(l.len);
        e.len = lines < 0.0 ? -1.0 : lines * L / reps;
        if (e.len > 0.0 && reps > 1 && e.len > each) e.len = each;
        for (int i = 0; i < reps; i++) {
            e.t = first + i * each;
            if (e.t < t) e.t = t;
            const float g = ramp == 0 || reps < 2 ? 1.f : 0.25f + 0.75f * (ramp > 0 ? i : reps - 1 - i) / (float)(reps - 1);
            e.vel = (uint8_t)clampi((int)(vel * g + 0.5f), 0, 127);
            push(T, e);
        }
    }
    int perfRandomRoll() { static const uint8_t t[6] = {1, 2, 3, 4, 6, 8}; return t[rng.range(6)]; }
    float cvOf(const Event& e) const {                           // volts
        float x = 0.f;
        if (e.cv) x += cv[e.cv - 1] * e.cvAmt / 100.f;
        if (e.cv2) x += cv[e.cv2 - 1] * e.cvAmt2 / 100.f;
        return x;
    }
    void glideTo(Voice& v, double volts, double dur) {
        v.from = v.now;
        v.to = volts;
        v.t0 = t;
        v.dur = dur;
        if (dur <= 0.0) { v.from = volts; v.now = (float)volts; }
    }
    void fire(int tr, const Event& e) {
        Track& T = track[tr];
        Voice& v = T.v;
        if (e.fill && (e.fill == 1) != fill) return;
        if (T.mute) return;
        fired |= (uint8_t)(1 << tr);
        v.hear = 0.f;
        const float add = cvOf(e);
        if (T.type() == TT_NOTE) {
            if (e.note == N_OFF) { v.gate = false; return; }
            const int cvDeg = (int)std::floor(add * scaleDef(scale).n + 0.5f);   // 1 V = an octave of the scale
            glideTo(v, semis(e.deg + cvDeg) / 12.0, e.glide);
            v.vel = e.vel;
            if (v.gate && e.glide <= 0.0) v.gap = kGap;          // a glide is legato
            v.gate = true;
            v.off = e.len < 0.0 ? -1.0 : e.t + e.len;
        } else if (T.type() == TT_DRUM) {
            v.vel = clampi(e.vel + (int)(add * 127.f / 5.f), 0, 127);
            if (v.trig > 0.f) v.gap = kGap;                      // still high: a new edge
            v.trig = trigMs(T.set[P_TRIG]) * 0.001f;
        } else {
            const float x = toVolts((float)modX(e.note), T.set[P_RNGX]) + add;
            v.yFrom = yNow(v);
            v.y = toVolts((float)e.vel, T.set[P_RNGY]);
            v.vel = e.vel;
            glideTo(v, x < -10.f ? -10.f : x > 10.f ? 10.f : x, e.glide);
        }
    }
    double phase(const Voice& v) const {                         // 0..1 along the glide
        if (v.dur <= 0.0) return 1.0;
        const double f = (t - v.t0) / v.dur;
        return f < 0.0 ? 0.0 : f > 1.0 ? 1.0 : f;
    }
    float yNow(const Voice& v) const { return v.yFrom + (v.y - v.yFrom) * (float)phase(v); }

    // a line heard while the sequencer is stopped (a pad pressed, NOTE turned)
    void hear(int tr, const Line& l) {
        if (running) return;
        play(tr, l);
        track[tr].v.hear = 0.15f;
    }
    // a key of the keyboard: played at once, muted or not, until keyOff()
    void play(int tr, const Line& l) {
        Track& T = track[tr];
        if (l.note < N_FIRST) return;
        Event e;
        e.note = l.note;
        e.deg = (int16_t)(degreeOf(l.note) + T.set[P_TRSP] + def(P_TRSP).offset);
        e.vel = l.vel;
        e.len = -1.0;
        const bool m = T.mute;
        T.mute = false;
        fire(tr, e);
        T.mute = m;
        T.v.hear = 1e6f;                                         // until the release
    }
    void keyOff(int tr) { Voice& v = track[tr].v; if (v.hear > 0.f) { v.hear = 0.f; v.gate = false; } }

    // live recording: where a note played now goes. QUAN: the nearest line; else the line before
    // it with a delay (% of the line). Its events still waiting are dropped (just played live).
    int recordLine(int tr, bool quantize, int& delay) {
        Track& T = track[tr];
        delay = 0;
        if (!running || armed || T.pos < 0) return -1;
        const double off = (t - T.playedAt) / T.L;               // of the last line evaluated, -0.5 .. 0.5
        int s = T.pos;
        if (!quantize) {
            if (off >= 0.0) delay = (int)(off * 100.0);
            else if (T.played >= 0 && T.playedPat == T.cur) { s = T.played; delay = (int)((1.0 + off) * 100.0); }
            delay = clampi(delay, 0, 95);
        }
        int k = 0;
        for (int i = 0; i < T.qn; i++) if (T.q[i].line != s) T.q[k++] = T.q[i];
        T.qn = k;
        return s;
    }
    static int lenIndexFor(double lines) {                       // nearest LEN, INF excluded
        int best = 0;
        double bd = 1e9;
        for (int i = 0; i < kLens - 1; i++) {
            const double d = std::fabs(std::log((lines > 0.01 ? lines : 0.01) / lenLines(i)));
            if (d < bd) { bd = d; best = i; }
        }
        return best;
    }

    void heard(Track& T) const {                                 // the line evaluated is now the one heard
        if (T.d.on) { if (T.d.pos >= 0 && t + kEps >= T.d.at) { T.played = T.d.pos; T.playedPat = T.d.pat; } }
        else if (T.pos >= 0 && t + kEps >= T.playedAt) { T.played = T.pos; T.playedPat = T.cur; }
    }

    // ------------------------------------------------------------ one sample
    void process(double dt) {
        since += dt;
        if (clkPulse > 0.f) clkPulse -= (float)dt;
        if (rstPulse > 0.f) rstPulse -= (float)dt;
        if (pend && !running) recallNow(false);
        if (running && !armed) {
            if (pend && t + kEps >= pendAt) recallNow(true);
            for (int n = 0; n < 8 && songOn && t + kEps >= songEnd; n++) songEnter(songEnd);
            for (int i = 0; i < kTracks; i++) {
                Track& T = track[i];
                if (T.set[P_RATE] != T.runRate) {                // new speed: from the next line
                    T.anchor += T.k * T.L;
                    T.k = 0;
                    T.runRate = T.set[P_RATE];
                    T.L = lineLength(T.runRate);
                }
                // the line in the queue is heard before the next one is evaluated
                heard(T);
                while (T.anchor + T.k * T.L <= t + 0.5 * T.L + kEps) {
                    evaluate(i);
                    heard(T);
                }
                Detour& D = T.d;
                while (D.own && D.anchor + D.k * D.L <= t + 0.5 * (D.L < T.L ? D.L : T.L) + kEps) {
                    detourLine(i, D.anchor + D.k * D.L, D.L, D.L);
                    D.k++;
                    heard(T);
                }
                while (T.qn > 0 && T.q[0].t <= t + kEps) {
                    const Event e = T.q[0];
                    for (int j = 1; j < T.qn; j++) T.q[j - 1] = T.q[j];
                    T.qn--;
                    fire(i, e);
                }
                if (T.v.gate && T.v.off >= 0.0 && t + kEps >= T.v.off) T.v.gate = false;
            }
            const long b = (long)std::floor(t + kEps);
            if (b != beat) { beat = b; clkPulse = kPulse; }
            const long c = (long)std::floor((t - barT0) / 4.0 + kEps);
            if (c != clickBeat) {
                clickBeat = c;
                if (metro == MT_BOTH || metro == (recording ? MT_REC : MT_PLAY)) { clickAge = 0.f; clickHz = c % 4 == 0 ? 1600.f : 1000.f; }
            }
        }
        outputs((float)dt);
        if (running && !armed) {
            double step = dt / stepSeconds();
            if (ext) {                                           // never past the next pulse
                const double lim = (pulses + 1) * pulseSteps() - 1e-4;
                if (t + step > lim) step = t < lim ? lim - t : 0.0;
            }
            t += step;
        }
    }
    float source(int s, float own, int range) const {
        if (s == SRC_LINE) return own;
        if (s < SRC_CLK) return toVolts((float)track[s - SRC_VEL1].v.vel, range);
        if (s == SRC_CLK) return clkPulse > 0.f ? 10.f : 0.f;
        if (s == SRC_RST) return rstPulse > 0.f ? 10.f : 0.f;
        return running ? 10.f : 0.f;
    }
    void outputs(float dt) {
        outClick = 0.f;
        if (clickAge < 0.1f) {
            outClick = 5.f * metroVol / 100.f * std::sin(6.2831853f * clickHz * clickAge) * std::exp(-clickAge / 0.012f);
            clickAge += dt;
        }
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            Voice& v = T.v;
            float y = v.y;
            if (v.dur > 0.0) {
                const double f = phase(v);
                v.now = (float)(v.from + (v.to - v.from) * f);
                y = yNow(v);
                if (f >= 1.0) { v.dur = 0.0; v.yFrom = v.y; }
            }
            if (v.hear > 0.f) { v.hear -= dt; if (v.hear <= 0.f) v.gate = false; }
            const bool open = v.gap <= 0.f;
            if (v.gap > 0.f) v.gap -= dt;
            if (T.type() == TT_NOTE) {
                outX[i] = v.now;
                const float h = T.set[P_VGAT] ? 5.f + 5.f * v.vel / 127.f : 10.f;
                outY[i] = v.gate && open && (!T.mute || v.hear > 0.f) ? h : 0.f;
            } else if (T.type() == TT_DRUM) {
                outX[i] = v.trig > 0.f && open ? 10.f : 0.f;
                if (v.trig > 0.f && open) v.trig -= dt;
                outY[i] = v.vel * (10.f / 127.f);
            } else {
                outX[i] = source(T.set[P_SRCX], v.now, T.set[P_RNGX]);
                outY[i] = source(T.set[P_SRCY], y, T.set[P_RNGY]);
            }
        }
    }
};

}  // namespace trk
