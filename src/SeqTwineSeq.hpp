// SeqTwine sequencer (copied from SeqFM): 8 tracks x 8 patterns x 64 steps, step states with a Fill layer, parameter locks, internal tempo.
// Time is counted in base steps (sixteenth notes at the tempo) and scheduled to the sample:
// each step is evaluated half a step ahead, then fired at its exact time (swing, micro timing,
// retrigs). No Rack dependency (tests/SeqTwine_test.cpp). Spec: docs/Specs/SeqTwine_Specs.md
// sections 2 and 3.
#pragma once
#include "SeqClock.hpp"
#include "SeqTwineParams.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>

namespace stw {

constexpr int kTracks = 8;
constexpr int kSteps = 64;
constexpr int kPatterns = 8;
constexpr int kQueue = 32;       // pending triggers per track (retrigs of two steps at most)
constexpr int kMaxTrigs = 64;    // triggers per process() call
constexpr double kEps = 1e-7;    // base steps: time accumulated sample by sample is not exact

struct Rng {
    uint32_t s = 0x9E3779B9u;
    void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uniform() { return (next() >> 8) * (1.f / 16777216.f); }
};

// Step state, two bits: plays outside Fill (N), plays in Fill (F).
//   0 = off, N|F = step, F = Fill step, N = "not in Fill" step. Active = N (step view).
constexpr uint8_t ST_N = 1, ST_F = 2, ST_STEP = ST_N | ST_F;

struct Step {
    uint8_t on = 0;     // state bits
    uint8_t v[kStepParams];
};

struct Pattern {
    Step step[kSteps];
    uint8_t lock[kSteps][kLockables];
    int first = 0, last = 15;
    void clear() {
        for (int s = 0; s < kSteps; s++) {
            step[s].on = 0;
            for (int i = 0; i < kStepParams; i++) step[s].v[i] = (uint8_t)def(i).def;
        }
        std::memset(lock, kNoLock, sizeof(lock));
        first = def(P_FIRST).def;
        last = def(P_LAST).def;
    }
    bool hasLocks(int s) const {
        for (int i = 0; i < kLockables; i++) if (lock[s][i] != kNoLock) return true;
        return false;
    }
    void clearLocks(int s) { std::memset(lock[s], kNoLock, kLockables); }
    // all the trigs off (values and locks too); the range is kept
    void clearSteps() {
        const int f = first, l = last;
        clear();
        first = f; last = l;
    }
    bool empty() const {
        for (int s = 0; s < kSteps; s++) if (step[s].on || hasLocks(s)) return false;
        return true;
    }
    // rotation of the steps of the range by one (left: the first step goes to the end), with their locks
    void rotate(bool left) {
        if (last <= first) return;
        Step st;
        uint8_t lk[kLockables];
        if (left) {
            st = step[first];
            std::memcpy(lk, lock[first], kLockables);
            for (int s = first; s < last; s++) { step[s] = step[s + 1]; std::memcpy(lock[s], lock[s + 1], kLockables); }
            step[last] = st;
            std::memcpy(lock[last], lk, kLockables);
        } else {
            st = step[last];
            std::memcpy(lk, lock[last], kLockables);
            for (int s = last; s > first; s--) { step[s] = step[s - 1]; std::memcpy(lock[s], lock[s - 1], kLockables); }
            step[first] = st;
            std::memcpy(lock[first], lk, kLockables);
        }
    }
};

// A trigger due now
struct Trig {
    int track, pat, step;   // step -1: not from the sequence (preview)
    int note;               // semitones (step NOTE in degrees of the scale, TRSP, MUTA)
    int vel;                // 0..127
    float len;              // note length (s), < 0 = infinite
    bool slide;             // SLID: glide from the previous note (legato if it still sounds)
    bool cont;              // arpeggio note after the first one (the LFOs are not triggered again)
};

// Arpeggio playing on a track: the notes of a step for its length, or the keys held (KEYS mode).
// Times in base steps since the arpeggio started.
struct ArpRun {
    bool on = false, keys = false;
    int n = 0;                      // notes (degrees before the transposition), sorted up
    int8_t deg[kArpNotes];
    int vel = 100;
    bool slide = false;
    int pat = 0, step = -1;         // trigger whose locks apply (-1: keys)
    double pos = 0.0, next = 0.0, end = -1.0;   // end < 0: until stopped
    long count = 0;                 // notes played (offset sequence)
    long ci = 0;                    // index in the note cycle
    uint8_t perm[kArpNotes * kArpMaxRange];     // SHUF: order of the current cycle
};

struct Track {
    Pattern pat[kPatterns];
    int cur = 0, target = 0;
    uint8_t trigDef[kStepParams];       // values of the new steps
    uint8_t tp[kLockables];             // track values of the lockable parameters
    int spd = kRateX1, swng = 0, mix = 100;
    int trsp = 24;                      // index of P_TRSP (24 = no transposition)
    int dir = DIR_FWD;
    uint8_t arp[kArpParams];            // ARP page values (index p - P_AMODE)
    int chainLo = -1, chainHi = -1;     // pattern chain lo..hi (PATTERN mode), none if chainHi <= chainLo
    bool mute = false, solo = false;
    bool chained() const { return chainLo >= 0 && chainHi > chainLo; }

    // ---- playback
    double anchor = 0.0;    // base-step time of step index 0 of the current speed
    long k = 0;             // index of the next step to evaluate since the anchor
    double L = 1.0;         // step length in base steps (q / p)
    int runSpd = kRateX1;
    long count = 0;         // steps evaluated since start (swing parity)
    int pos = -1;           // pattern step being played, -1 = armed
    int loop = 0;           // loops since start or pattern change
    int walked = 0;         // DIR PEND / RND / DRNK: steps of the current loop
    int pend = 1;           // DIR PEND: way (+1 / -1)
    ArpRun run;
    struct Ev { double t; int16_t step; uint8_t pat; int8_t mut; uint8_t first; float len; };   // mut: degrees (MUTA); first: not a retrig
    Ev q[kQueue];
    int qn = 0;
    // ACCU: per step, passes played since the last return to the step's note, and the offset of
    // the last pass (degrees, kept for its retrigs). Reset by start (RESET) and pattern changes.
    uint8_t accN[kSteps];
    int8_t accOff[kSteps];
    void resetAcc() { std::memset(accN, 0, sizeof(accN)); std::memset(accOff, 0, sizeof(accOff)); }

    Track() { init(); }
    void init() {
        for (int k = 0; k < kPatterns; k++) pat[k].clear();
        cur = target = 0;
        for (int i = 0; i < kStepParams; i++) trigDef[i] = (uint8_t)def(i).def;
        for (int i = 0; i < kLockables; i++) tp[i] = (uint8_t)def(kFirstLockable + i).def;
        spd = kRateX1;
        swng = 0;
        trsp = def(P_TRSP).def;
        mix = def(P_MIX).def;
        dir = def(P_DIR).def;
        for (int i = 0; i < kArpParams; i++) arp[i] = (uint8_t)def(P_AMODE + i).def;
        chainLo = chainHi = -1;
        mute = solo = false;
        run.on = false;
        resetAcc();
    }
    Pattern& p() { return pat[cur]; }
    const Pattern& p() const { return pat[cur]; }
};

// Temporary save of the eight tracks (3 held + 1), recalled by 3 held + 2: the pattern each track
// plays and the settings of the track. Not saved in the patch.
struct TrackSnap {
    int pat = 0;
    Pattern p;
    uint8_t trigDef[kStepParams];
    uint8_t tp[kLockables];
    int spd = kRateX1, swng = 0, mix = 100, trsp = 24, dir = 0;
    uint8_t arp[kArpParams];
    int chainLo = -1, chainHi = -1;
};

struct Seq {
    Track track[kTracks];
    int bpm = 120, mainVol = 100, clk = 0;   // global values (BPM in beats per minute)
    int scale = 0;                           // index of scaleDef()
    int quant = 1;                           // REC: hits on the step (1) or with MICR (0)
    int clik = 0;                            // metronome level in REC mode (0 = off)
    int poly = kMaxPoly - 1;                 // voices at once - 1 (index of P_POLY)
    TrackSnap snap[kTracks];
    bool snapValid = false;
    bool running = false;
    bool paused = false;         // stopped by RUN, goes on from the same place (SeqClock.hpp)
    seqclock::Follower ck;       // CLK input
    bool fillAll = false;        // continuous Fill (all tracks)
    uint8_t fillMask = 0;        // tracks in Fill (held buttons), bit per track
    double t = 0.0;          // base steps since start
    Rng rng;

    Trig trigs[kMaxTrigs];
    int ntrigs = 0;

    Seq() {}

    // ------------------------------------------------------------ parameters
    // Value of parameter p for track tr; step s >= 0: value of that step (its own value for a
    // step parameter, its lock or the track value for a lockable one), on pattern pt (-1 = playing).
    int get(int p, int tr, int s = -1, int pt = -1) const {
        if (tr < 0 || tr >= kTracks) tr = 0;
        const Track& T = track[tr];
        const Pattern& P = T.pat[pt < 0 ? T.cur : pt];
        if (isStepParam(p)) return s >= 0 ? P.step[s].v[p] : T.trigDef[p];
        if (isLockable(p)) {
            const int i = p - kFirstLockable;
            if (s >= 0 && P.lock[s][i] != kNoLock) return P.lock[s][i];
            return T.tp[i];
        }
        if (isArpParam(p)) return T.arp[p - P_AMODE];
        switch (p) {
            case P_SPD: return T.spd;
            case P_SWNG: return T.swng;
            case P_FIRST: return P.first;
            case P_LAST: return P.last;
            case P_TRSP: return T.trsp;
            case P_DIR: return T.dir;
            case P_MIX: return T.mix;
            case P_BPM: return bpm - kBpmMin;
            case P_MAIN: return mainVol;
            case P_CLK: return clk;
            case P_SCALE: return scale;
            case P_QUANT: return quant;
            case P_CLIK: return clik;
            case P_POLY: return poly;
            default: return 0;
        }
    }
    // Value of a lockable parameter p for a trigger: the lock of step s if any, else the sound
    // snd (sound lock: values of a pool slot, index li(p)) if given, else the track value.
    int value(int p, int tr, int s, int pt, const uint8_t* snd) const {
        if (tr < 0 || tr >= kTracks) tr = 0;
        const Track& T = track[tr];
        const int i = li(p);
        if (s >= 0) {
            const uint8_t l = T.pat[pt < 0 ? T.cur : pt].lock[s][i];
            if (l != kNoLock) return l;
        }
        return snd ? snd[i] : T.tp[i];
    }
    bool locked(int p, int tr, int s, int pt = -1) const {
        if (!isLockable(p) || s < 0) return false;
        const Track& T = track[tr];
        return T.pat[pt < 0 ? T.cur : pt].lock[s][p - kFirstLockable] != kNoLock;
    }
    // Sets parameter p (see get()); s >= 0 writes the step value or a lock.
    void set(int p, int tr, int v, int s = -1, int pt = -1) {
        if (tr < 0 || tr >= kTracks) return;
        v = clampValue(p, v);
        Track& T = track[tr];
        Pattern& P = T.pat[pt < 0 ? T.cur : pt];
        if (isStepParam(p)) {
            if (s >= 0) P.step[s].v[p] = (uint8_t)v;
            else T.trigDef[p] = (uint8_t)v;
            return;
        }
        if (isLockable(p)) {
            if (s >= 0) P.lock[s][p - kFirstLockable] = (uint8_t)v;
            else T.tp[p - kFirstLockable] = (uint8_t)v;
            return;
        }
        if (isArpParam(p)) { T.arp[p - P_AMODE] = (uint8_t)v; return; }
        switch (p) {
            case P_SPD: T.spd = v; break;
            case P_SWNG: T.swng = v; break;
            case P_FIRST: P.first = v; if (P.last < v) P.last = v; break;
            case P_LAST: P.last = v; if (P.first > v) P.first = v; break;
            case P_TRSP: T.trsp = v; break;
            case P_DIR: T.dir = v; break;
            case P_MIX: T.mix = v; break;
            case P_BPM: bpm = v + kBpmMin; break;
            case P_MAIN: mainVol = v; break;
            case P_CLK: clk = v; break;
            case P_SCALE: scale = v; break;
            case P_QUANT: quant = v; break;
            case P_CLIK: clik = v; break;
            case P_POLY: poly = v; break;
            default: break;
        }
    }

    // ------------------------------------------------------------ edits
    // new state of a step; a step that was off takes the track's trig values (keeps its locks)
    void setState(int tr, int s, uint8_t bits) {
        Step& st = track[tr].p().step[s];
        if (!st.on && bits)
            for (int i = 0; i < kStepParams; i++) st.v[i] = track[tr].trigDef[i];
        st.on = bits;
    }
    uint8_t state(int tr, int s) const { return track[tr].p().step[s].on; }
    bool active(int tr, int s) const { return (state(tr, s) & ST_N) != 0; }
    // step view: an inactive step becomes a step (a Fill step too)
    void stepOn(int tr, int s) { if (!active(tr, s)) setState(tr, s, ST_STEP); }
    void stepOff(int tr, int s) { setState(tr, s, 0); }
    bool inFill(int tr) const { return fillAll || ((fillMask >> tr) & 1); }

    // Euclidean fill: n positions over the range, the first on the first step. Main layer: chosen
    // steps -> step, other active steps -> off (Fill steps kept). Fill layer: only on inactive
    // steps, chosen -> Fill step, others -> off.
    void euclid(int tr, int n, bool fillLayer) {
        Pattern& P = track[tr].p();
        const int len = P.last - P.first + 1;
        if (n > len) n = len;
        for (int i = 0; i < len; i++) {
            const int s = P.first + i;
            const bool hit = n > 0 && (i * n) % len < n;   // Bresenham: hits at floor(k * len / n)
            const uint8_t st = P.step[s].on;
            if (!fillLayer) {
                if (hit) { if (!(st & ST_N)) setState(tr, s, ST_STEP); }
                else if (st & ST_N) setState(tr, s, 0);
            } else if (!(st & ST_N)) {
                setState(tr, s, hit ? ST_F : 0);
            }
        }
    }
    // pattern copy (steps, locks, range), across tracks too
    void copyPattern(int fromTr, int fromPat, int toTr, int toPat) {
        if (fromTr == toTr && fromPat == toPat) return;
        track[toTr].pat[toPat] = track[fromTr].pat[fromPat];
    }
    void clearLocks(int tr, int s, int page = -1) {
        Pattern& P = track[tr].p();
        for (int i = 0; i < kLockables; i++) {
            const int p = kFirstLockable + i;
            bool onPage = page < 0;
            for (int k = 0; k < kKnobs && !onPage; k++) onPage = knobParam(page, k) == p;
            if (onPage) P.lock[s][i] = kNoLock;
        }
    }
    // step back to the track's settings: sound locks removed, TRIG values of the track (NOTE kept)
    void resetStep(int tr, int s) {
        Track& T = track[tr];
        Step& st = T.p().step[s];
        T.p().clearLocks(s);
        for (int i = 0; i < kStepParams; i++) if (i != P_NOTE) st.v[i] = T.trigDef[i];
    }
    void resetSteps(int tr) { for (int s = 0; s < kSteps; s++) resetStep(tr, s); }
    // copy of step `from` of the playing pattern onto step `to`: state, values and locks
    void copyStep(int tr, int from, int to) {
        if (from == to || from < 0 || to < 0 || from >= kSteps || to >= kSteps) return;
        Pattern& P = track[tr].p();
        P.step[to] = P.step[from];
        std::memcpy(P.lock[to], P.lock[from], kLockables);
    }
    // Reset (random = false) or random values of the parameters of page pg (page pad held + LEFT /
    // RIGHT). Without steps (n = 0): the track's settings (reset = default values). With the steps
    // held: their TRIG values (reset = the track's, NOTE kept) or their locks (reset = removed).
    // Returns the number of parameters changed (0: nothing on this page).
    int editPage(int tr, int pg, const int* steps, int n, bool random) {
        if (!pageEditable(pg)) return 0;
        Track& T = track[tr];
        Pattern& P = T.p();
        int done = 0;
        for (int k = 0; k < kKnobs; k++) {
            const int p = knobParam(pg, k);
            if (!(random ? randomizable(p) : resettable(p))) continue;
            if (n > 0 && !isStepParam(p) && !isLockable(p)) continue;   // track settings
            const int rv = (int)(rng.next() % (uint32_t)def(p).count);
            if (n == 0) {
                set(p, tr, random ? rv : def(p).def);
            } else {
                for (int j = 0; j < n; j++) {
                    const int s = steps[j];
                    if (random) set(p, tr, (int)(rng.next() % (uint32_t)def(p).count), s);
                    else if (isStepParam(p)) { if (p != P_NOTE) P.step[s].v[p] = T.trigDef[p]; }
                    else P.lock[s][li(p)] = kNoLock;
                }
            }
            done++;
        }
        return done;
    }
    // the track value of parameter p on all the steps of the pattern: step parameter = the TRIG
    // value of the track on the steps that are on; lockable = its locks removed
    void spread(int tr, int p) {
        Track& T = track[tr];
        Pattern& P = T.p();
        for (int s = 0; s < kSteps; s++) {
            if (isStepParam(p)) { if (P.step[s].on) P.step[s].v[p] = T.trigDef[p]; }
            else if (isLockable(p)) P.lock[s][li(p)] = kNoLock;
        }
    }
    // ------------------------------------------------------------ scale
    int scaleSize() const { return scaleDef(scale).n; }
    // pitch (semitones) of degree deg on track tr: transposition of the track, then the scale
    int pitchOf(int tr, int deg) const {
        const int x = degreeToSemis(scale, deg + track[tr].trsp + def(P_TRSP).offset);
        return x < -kMaxSemis ? -kMaxSemis : x > kMaxSemis ? kMaxSemis : x;
    }
    // random notes in the scale (one octave around the root) on the steps that are on
    void randomNotes(int tr) {
        Pattern& P = track[tr].p();
        const int n = scaleSize();
        for (int s = 0; s < kSteps; s++)
            if (P.step[s].on)
                P.step[s].v[P_NOTE] = (uint8_t)clampValue(P_NOTE, (int)(rng.next() % (uint32_t)(2 * n + 1)) - n - def(P_NOTE).offset);
    }
    // MUTA: with probability mu %, a nearby degree (up to an octave away at 100 %)
    int mutation(int mu) {
        if (mu <= 0 || rng.uniform() * 100.f >= mu) return 0;
        const int n = scaleSize();
        int a = (int)(mu * n / 100.f + 0.5f);
        if (a < 1) a = 1;
        const int off = 1 + (int)(rng.next() % (uint32_t)a);
        return (rng.next() & 1u) ? off : -off;
    }

    // ------------------------------------------------------------ temporary save
    void saveSnapshot() {
        for (int i = 0; i < kTracks; i++) {
            const Track& T = track[i];
            TrackSnap& S = snap[i];
            S.pat = T.cur;
            S.p = T.pat[T.cur];
            std::memcpy(S.trigDef, T.trigDef, sizeof(S.trigDef));
            std::memcpy(S.tp, T.tp, sizeof(S.tp));
            S.spd = T.spd; S.swng = T.swng; S.mix = T.mix; S.trsp = T.trsp; S.dir = T.dir;
            std::memcpy(S.arp, T.arp, sizeof(S.arp));
            S.chainLo = T.chainLo; S.chainHi = T.chainHi;
        }
        snapValid = true;
    }
    // back to the saved patterns (each track asks for its saved pattern, like a pattern change)
    bool recallSnapshot() {
        if (!snapValid) return false;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            const TrackSnap& S = snap[i];
            T.pat[S.pat] = S.p;
            std::memcpy(T.trigDef, S.trigDef, sizeof(S.trigDef));
            std::memcpy(T.tp, S.tp, sizeof(S.tp));
            T.spd = S.spd; T.swng = S.swng; T.mix = S.mix; T.trsp = S.trsp; T.dir = S.dir;
            std::memcpy(T.arp, S.arp, sizeof(T.arp));
            setTarget(i, S.pat);
            T.chainLo = S.chainLo; T.chainHi = S.chainHi;
        }
        return true;
    }

    // ------------------------------------------------------------ live recording (REC)
    // Step nearest to now on track tr: the last step evaluated (steps are evaluated half a step
    // ahead, so its time is within half a step of now). off = (now - its time) in steps, -0.5..0.5,
    // swing included. -1 if the track has not started.
    int nearestStep(int tr, double& off) const {
        const Track& T = track[tr];
        off = 0.0;
        if (!running || T.pos < 0 || T.k <= 0) return -1;
        double nominal = T.anchor + (T.k - 1) * T.L;
        if ((T.count - 1) & 1) nominal += (2.0 * (def(P_SWNG).offset + T.swng) / 100.0 - 1.0) * T.L;
        off = (t - nominal) / T.L;
        if (off < -0.5) off = -0.5;
        if (off > 0.5) off = 0.5;
        return T.pos;
    }
    // triggers of a step still waiting in the queue are dropped (it was just played live, or erased)
    void dropPending(int tr, int pat, int s) {
        Track& T = track[tr];
        int k = 0;
        for (int i = 0; i < T.qn; i++)
            if (!(T.q[i].step == s && T.q[i].pat == pat)) T.q[k++] = T.q[i];
        T.qn = k;
    }
    // a hit recorded on the nearest step: new step with the TRIG defaults (locks kept), note index
    // ni; MICR keeps the offset when QUANT is off. Returns the step, -1 if not recorded.
    int recordHit(int tr, int ni) {
        double off;
        const int s = nearestStep(tr, off);
        if (s < 0) return -1;
        Track& T = track[tr];
        Step& st = T.p().step[s];
        for (int i = 0; i < kStepParams; i++) st.v[i] = T.trigDef[i];
        st.on = ST_STEP;
        st.v[P_NOTE] = (uint8_t)clampValue(P_NOTE, ni);
        if (!quant) {
            const double m = off * 48.0;
            st.v[P_MICR] = (uint8_t)clampValue(P_MICR, (int)(m < 0 ? m - 0.5 : m + 0.5) - def(P_MICR).offset);
        }
        dropPending(tr, T.cur, s);
        return s;
    }
    // REC erase: the nearest step of the track off, with its locks
    void eraseNearest(int tr) {
        double off;
        const int s = nearestStep(tr, off);
        if (s < 0) return;
        Track& T = track[tr];
        T.p().step[s].on = 0;
        T.p().clearLocks(s);
        dropPending(tr, T.cur, s);
    }
    // LEN index nearest to a duration in steps of the track (INF excluded)
    static int lenIndexFor(double steps) {
        int best = 0;
        double bd = 1e9;
        for (int i = 0; i < kLens - 1; i++) {
            const double d = std::fabs(std::log((steps > 0.01 ? steps : 0.01) / lenSteps(i)));
            if (d < bd) { bd = d; best = i; }
        }
        return best;
    }

    bool anySolo() const {
        for (int i = 0; i < kTracks; i++) if (track[i].solo) return true;
        return false;
    }
    bool audible(int i) const { return !track[i].mute && (!anySolo() || track[i].solo); }
    void toggleSolo(int i) { track[i].solo = !track[i].solo; if (track[i].solo) track[i].mute = false; }
    void toggleMute(int i) { track[i].mute = !track[i].mute; if (track[i].mute) track[i].solo = false; }
    // pattern wanted: changes at the end of the loop (now if stopped)
    void setTarget(int i, int k) {
        track[i].target = k;
        if (!running) track[i].cur = k;
    }
    // pattern chain of track i: patterns lo..hi in turn, one loop each, from the pattern asked for
    void setChain(int i, int lo, int hi) {
        if (lo > hi) { const int x = lo; lo = hi; hi = x; }
        track[i].chainLo = lo;
        track[i].chainHi = hi;
    }
    void clearChain(int i) { track[i].chainLo = track[i].chainHi = -1; }
    void allTo(int k) { for (int i = 0; i < kTracks; i++) { clearChain(i); setTarget(i, k); } }

    // ------------------------------------------------------------ transport
    double stepSeconds() const { return ck.stepSeconds(bpm); }   // a sixteenth note
    bool playing() const { return running && !ck.armed; }        // false while waiting for the clock
    void setExternal(bool on) { ck.setExternal(on, t); }
    void clockIn() { ck.clockIn(t, running); }
    void start() {
        running = true;
        paused = false;
        t = 0.0;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.anchor = 0.0; T.k = 0; T.count = 0; T.pos = -1; T.loop = 0; T.qn = 0;
            T.runSpd = T.spd;
            const Rate r = rate(T.spd);
            T.L = (double)r.q / r.p;
            if (T.chained()) T.target = T.chainLo;    // a chain starts again from its first pattern
            T.cur = T.target;
            T.resetAcc();
            if (!T.run.keys) T.run.on = false;
        }
        ck.start(t);
    }
    void stop() {
        running = paused = ck.armed = false;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            T.qn = 0;
            T.cur = T.target;
            if (!T.run.keys) T.run.on = false;
        }
    }
    void pause() {
        if (!running) return;
        running = false;
        paused = true;
        for (int i = 0; i < kTracks; i++) if (!track[i].run.keys) track[i].run.on = false;
    }
    void resume() {
        if (!paused) return;
        paused = false;
        running = true;
        ck.resume(t);
    }
    void reset() { if (running) start(); else stop(); }          // stopped or paused: step 1 at the next start

    // first step of a loop for the direction of the track
    int startPos(Track& T) {
        const Pattern& P = T.p();
        T.walked = 0;
        T.pend = 1;
        if (T.dir == DIR_REV) return P.last;
        if (T.dir == DIR_RND) return P.first + (int)(rng.next() % (uint32_t)(P.last - P.first + 1));
        return P.first;
    }
    // end of a loop: next pattern of the chain, pattern change (true) or loop count
    bool loopEnd(Track& T) {
        if (T.cur == T.target && T.chained())
            T.target = T.cur < T.chainLo || T.cur >= T.chainHi ? T.chainLo : T.cur + 1;
        if (T.cur != T.target) { T.cur = T.target; T.loop = 0; T.resetAcc(); return true; }
        T.loop++;
        return false;
    }
    // next pattern step of a track. FWD / REV: a loop ends on the last (first) step; PEND, RND,
    // DRNK: after as many steps as the range has.
    void advance(Track& T) {
        if (T.pos < 0) {
            T.cur = T.target;
            T.loop = 0;
            T.pos = startPos(T);
            return;
        }
        const int first = T.p().first, last = T.p().last;
        if (T.dir == DIR_FWD || T.dir == DIR_REV) {
            const bool fwd = T.dir == DIR_FWD;
            if (T.pos < first || T.pos > last || T.pos == (fwd ? last : first)) {
                loopEnd(T);
                T.pos = startPos(T);
            } else {
                T.pos += fwd ? 1 : -1;
            }
            return;
        }
        const int n = last - first + 1;
        if (++T.walked >= n) {
            T.walked = 0;
            if (loopEnd(T)) { T.pos = startPos(T); return; }
        }
        if (T.pos < first || T.pos > last) { T.pos = first; return; }
        if (n == 1) { T.pos = first; return; }
        if (T.dir == DIR_PEND) {
            if (T.pos + T.pend > last || T.pos + T.pend < first) T.pend = -T.pend;
            T.pos += T.pend;
        } else if (T.dir == DIR_RND) {
            T.pos = first + (int)(rng.next() % (uint32_t)n);
        } else {                                   // DRNK
            const uint32_t r = rng.next() & 3u;
            const int d = r < 2 ? 1 : r == 2 ? -1 : 0;
            T.pos = first + posMod(T.pos - first + d, n);
        }
    }

    // loop conditions are decided when the step is evaluated, Fill when it plays
    bool condition(const Track& T, int c) const {
        if (c == COND_FIRST) return T.loop == 0;
        int a, b;
        condAB(c, a, b);
        return T.loop % b == a - 1;
    }

    void push(Track& T, double time, int s, float len, int mut, bool first) {
        if (T.qn >= kQueue) return;
        int i = T.qn++;
        while (i > 0 && T.q[i - 1].t > time) { T.q[i] = T.q[i - 1]; i--; }   // sorted by time
        T.q[i].t = time; T.q[i].step = (int16_t)s; T.q[i].pat = (uint8_t)T.cur; T.q[i].mut = (int8_t)mut; T.q[i].first = first; T.q[i].len = len;
    }

    // evaluates step index T.k (half a step ahead): position, conditions, then its triggers
    void evaluate(int tr) {
        Track& T = track[tr];
        const double nominal = T.anchor + T.k * T.L;
        const bool odd = (T.count & 1) != 0;
        T.k++;
        T.count++;
        advance(T);
        const Step& st = T.p().step[T.pos];
        if (!st.on || !condition(T, st.v[P_COND])) return;
        if (st.v[P_PROB] < 100 && rng.uniform() * 100.f >= st.v[P_PROB]) return;
        const double d = 2.0 * (def(P_SWNG).offset + T.swng) / 100.0 - 1.0;   // 0 .. 0.5
        double time = nominal + (odd ? d * T.L : 0.0) + (st.v[P_MICR] + def(P_MICR).offset) * T.L / 48.0;
        if (time < t) time = t;
        const double dur = T.L * (odd ? 1.0 - d : 1.0 + d);
        const int n = st.v[P_RTRG] + 1;
        const float len = lenInfinite(st.v[P_LEN]) ? -1.f : (float)(lenSteps(st.v[P_LEN]) * T.L / n);
        const int mut = mutation(st.v[P_MUTA]);    // once per pass: the retrigs keep the same note
        for (int i = 0; i < n; i++) push(T, time + i * dur / n, T.pos, len, mut, i == 0);
    }

    // ACCU a (-4..4): the step plays |a| + 1 notes in turn, one more degree up (down) each pass,
    // then its own note again. Counted when the step plays (probability, condition and Fill
    // passed), muted or not; its retrigs keep the offset of their pass.
    static int accumulate(Track& T, const Step& st, int s, bool first) {
        if (!first) return T.accOff[s];
        const int a = st.v[P_ACCU] + def(P_ACCU).offset;
        const int n = a < 0 ? -a : a;
        const int c = n ? T.accN[s] % (n + 1) : 0;
        T.accN[s] = (uint8_t)(n ? (c + 1) % (n + 1) : 0);
        T.accOff[s] = (int8_t)(a < 0 ? -c : c);
        return T.accOff[s];
    }

    // Advances by dt base steps and collects the triggers due (trigs / ntrigs).
    void process(double dt) {
        ntrigs = 0;
        for (int i = 0; i < kTracks; i++) arpTick(i, dt);
        ck.since += dt * stepSeconds();
        if (!playing()) return;
        for (int i = 0; i < kTracks; i++) {
            Track& T = track[i];
            if (T.spd != T.runSpd) {                  // new speed: from the next step
                T.anchor += T.k * T.L;
                T.k = 0;
                const Rate r = rate(T.spd);
                T.L = (double)r.q / r.p;
                T.runSpd = T.spd;
            }
            while (T.anchor + T.k * T.L <= t + 0.5 * T.L + kEps) evaluate(i);
            while (T.qn > 0 && T.q[0].t <= t + kEps) {
                const Track::Ev e = T.q[0];
                for (int j = 1; j < T.qn; j++) T.q[j - 1] = T.q[j];
                T.qn--;
                const Step& st = T.pat[e.pat].step[e.step];
                if (!(st.on & (inFill(i) ? ST_F : ST_N))) continue;
                const int acc = accumulate(T, st, e.step, e.first != 0);   // muted too
                const int deg = st.v[P_NOTE] + def(P_NOTE).offset + acc + e.mut;
                if (T.run.on && T.run.keys) continue;         // keys held: their arpeggio plays
                if (T.arp[0] != ARP_OFF) {                    // arpeggio of the step for its length
                    const int8_t d = (int8_t)deg;
                    arpStart(i, &d, 1, st.v[P_VEL], st.v[P_SLID] != 0, e.pat, e.step, e.len < 0.f ? -1.0 : e.len, false);
                    continue;
                }
                emit(i, e.pat, e.step, pitchOf(i, deg), st.v[P_VEL], e.len < 0.f ? -1.f : (float)(e.len * stepSeconds()), st.v[P_SLID] != 0, false);
            }
        }
        t += ck.limit(t, dt);
    }
    void emit(int tr, int pat, int step, int note, int vel, float len, bool slide, bool cont) {
        if (!audible(tr) || ntrigs >= kMaxTrigs) return;
        Trig& g = trigs[ntrigs++];
        g.track = tr; g.pat = pat; g.step = step;
        g.note = note; g.vel = vel; g.len = len; g.slide = slide; g.cont = cont;
    }

    // ------------------------------------------------------------ arpeggiator
    // The notes (degrees), sorted up over RNGE octaves, in the order of MODE; each note adds the
    // next offset OFS1..OFS<LEN>. A note every SPD steps of the track, NLEN of that long (100 %:
    // the gate stays up into the next note, a slide step plays legato).
    bool arpOn(int tr) const { return track[tr].arp[0] != ARP_OFF; }
    double trackStep(int tr) const { const Rate r = rate(track[tr].spd); return (double)r.q / r.p; }
    static void sortNotes(int8_t* d, int& n) {
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && d[j] < d[j - 1]; j--) { const int8_t x = d[j]; d[j] = d[j - 1]; d[j - 1] = x; }
        int k = 0;
        for (int i = 0; i < n; i++) if (k == 0 || d[i] != d[k - 1]) d[k++] = d[i];
        n = k;
    }
    // index in the notes x octaves of the ci-th note of the cycle (SHUF / RND: drawn here)
    static int arpIndex(ArpRun& R, int mode, int m, Rng& g) {
        switch (mode) {
            case ARP_DOWN: return m - 1 - (int)(R.ci % m);
            case ARP_CYCLE: {
                const int per = m > 1 ? 2 * m - 2 : 1;
                const int c = (int)(R.ci % per);
                return c < m ? c : per - c;
            }
            case ARP_SHUF: {
                const int c = (int)(R.ci % m);
                if (c == 0) {
                    for (int i = 0; i < m; i++) R.perm[i] = (uint8_t)i;
                    for (int i = m - 1; i > 0; i--) { const int j = (int)(g.next() % (uint32_t)(i + 1)); const uint8_t x = R.perm[i]; R.perm[i] = R.perm[j]; R.perm[j] = x; }
                }
                return R.perm[c];
            }
            case ARP_RND: return (int)(g.next() % (uint32_t)m);
            default: return (int)(R.ci % m);
        }
    }
    // degree of the next note (advances the cycle and the offsets)
    int arpNextDegree(int tr, ArpRun& R, int mode, Rng& g) const {
        const Track& T = track[tr];
        const int oct = T.arp[P_ARNG - P_AMODE] + 1;
        const int m = R.n * oct;
        const int idx = arpIndex(R, mode, m, g);
        R.ci++;
        const int ofs = T.arp[P_AOF1 - P_AMODE + (int)(R.count % (T.arp[P_ALEN - P_AMODE] + 1))] + def(P_AOF1).offset;
        R.count++;
        return R.deg[idx % R.n] + (idx / R.n) * scaleSize() + ofs;
    }
    // the next note of the arpeggio of track tr, now
    void arpNote(int tr) {
        Track& T = track[tr];
        ArpRun& R = T.run;
        const double period = arpSteps(T.arp[P_ASPD - P_AMODE]) * trackStep(tr);
        const int nl = T.arp[P_ANLEN - P_AMODE];
        double len = period * (nl + 1) / 20.0 * (nl >= 19 ? 1.05 : 1.0);
        if (R.end >= 0.0 && len > R.end - R.pos) len = R.end - R.pos;
        const bool cont = R.count > 0;
        const int deg = arpNextDegree(tr, R, T.arp[0], rng);
        emit(tr, R.pat, R.step, pitchOf(tr, deg), R.vel, (float)(len * stepSeconds()), R.slide, cont);
        R.next += period;
    }
    // starts an arpeggio on the notes d[0..n-1], for len base steps (< 0: until stopped): first
    // note now (from process()), else (keys, from the controller) at the next sample
    void arpStart(int tr, const int8_t* d, int n, int vel, bool slide, int pat, int step, double len, bool keys) {
        ArpRun& R = track[tr].run;
        R.n = n < kArpNotes ? n : kArpNotes;
        for (int i = 0; i < R.n; i++) R.deg[i] = d[i];
        sortNotes(R.deg, R.n);
        R.on = R.n > 0;
        R.keys = keys;
        R.vel = vel; R.slide = slide; R.pat = pat; R.step = step;
        R.pos = 0.0; R.next = 0.0; R.end = len;
        R.count = 0; R.ci = 0;
        if (R.on && !keys) arpNote(tr);
    }
    // KEYS mode: the keys held on track tr (n = 0: released); new keys keep the running arpeggio
    void arpKeys(int tr, const int8_t* d, int n, int vel, bool slide) {
        ArpRun& R = track[tr].run;
        if (n <= 0) { if (R.keys) { R.on = false; R.keys = false; } return; }
        if (R.on && R.keys) {
            R.n = n < kArpNotes ? n : kArpNotes;
            for (int i = 0; i < R.n; i++) R.deg[i] = d[i];
            sortNotes(R.deg, R.n);
            return;
        }
        arpStart(tr, d, n, vel, slide, track[tr].cur, -1, -1.0, true);
    }
    // every sample, running or not (keys)
    void arpTick(int tr, double dt) {
        Track& T = track[tr];
        ArpRun& R = T.run;
        if (!R.on) return;
        if (T.arp[0] == ARP_OFF) { R.on = R.keys = false; return; }
        R.pos += dt;
        if (R.end >= 0.0 && R.pos >= R.end - kEps) { R.on = false; return; }
        if (R.pos + kEps >= R.next) arpNote(tr);
    }
    // first notes of the arpeggio of a single note (screen): UP order for SHUF / RND
    void arpPreview(int tr, int deg, int* out, int n) const {
        ArpRun R;
        R.n = 1; R.deg[0] = (int8_t)deg;
        Rng g;
        int mode = track[tr].arp[0];
        if (mode == ARP_SHUF || mode == ARP_RND || mode == ARP_OFF) mode = ARP_UP;
        for (int i = 0; i < n; i++) out[i] = arpNextDegree(tr, R, mode, g);
    }
    // base steps per sample
    double stepsPerSample(float sampleRate) const { return ck.ext ? 1.0 / (stepSeconds() * sampleRate) : bpm / (15.0 * sampleRate); }
};

}  // namespace stw
