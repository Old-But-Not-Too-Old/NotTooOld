// SeqTracker generator (GEN view) and undo history. The generator writes a pattern from a base (the
// pattern before the pass) and a seed: each line has a random rank and the density is a threshold on
// it, so turning DENS adds or removes lines without moving the others.
// No Rack dependency (tests/SeqTracker_test.cpp). Spec: docs/Specs/SeqTracker_Specs.md section 6.
#pragma once
#include "SeqTrackerSeq.hpp"

namespace trk {

enum { GW_RAND, GW_EUCL, GW_EVRY, GW_BLCK, GW_EMPT, GW_FULL, kGenWhere };
enum { GT_NOTE, GT_VEL, GT_LEN, GT_PROB, GT_FX1, GT_FX2, kGenWhat };
constexpr int GT_MODX = kGenWhat, kGenSlots = kGenWhat + 1;    // range slot of the notes of a MOD track
enum { GH_CNST, GH_RAMP, GH_TRI, GH_RAND, GH_WALK, kGenHow };

inline int genCount(int slot) {                     // values of LOW / HIGH (FX: % of the command's range)
    static const uint8_t n[kGenSlots] = {2 * kDegMax + 1, 128, kLens - 1, 101, 101, 101, 128};
    return n[clampi(slot, 0, kGenSlots - 1)];
}
inline uint32_t genHash(uint32_t seed, int track, int line, int use) {
    uint32_t h = seed ^ (uint32_t)(track + 1) * 0x9E3779B1u ^ (uint32_t)(line + 1) * 0x85EBCA77u ^ (uint32_t)(use + 1) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du;
    h ^= h >> 12; h *= 0x297A2D39u;
    return h ^ (h >> 15);
}
// 0 <= x < n
inline int genDraw(uint32_t h, int n) { return n > 0 ? (int)(((uint64_t)h * (uint32_t)n) >> 32) : 0; }

// commands drawn by CMD = ANY, with the part of their range that stays musical
struct TameCmd { uint8_t cmd, lo, hi, types; };     // types: bit per track type
inline const TameCmd& tameCmd(int i) {
    static const TameCmd t[8] = {
        {C_RTR, 0, 2, 3}, {C_RUP, 0, 4, 3}, {C_RDN, 0, 4, 3}, {C_DLY, 10, 60, 7},
        {C_GLD, 3, 31, 5}, {C_RND, 0, 4, 1}, {C_RVL, 10, 60, 7}, {C_ACC, 9, 12, 1}};
    return t[i & 7];
}

struct Gen {
    int where = GW_RAND, rot = 0, what = GT_NOTE, how = GH_RAND, cmd = 0 /* ANY */, span = 1 /* pattern */, repl = 100;
    int dens[kGenWhere] = {50, 5, 4, 4, 50, 50};
    int low[kGenSlots] = {kDegMax, 60, 1, 40, 0, 0, 0};
    int high[kGenSlots] = {kDegMax + 12, 127, 6, 100, 100, 100, 127};
    uint32_t seed = 1;

    int slot(int type) const { return what == GT_NOTE && type == TT_MOD ? GT_MODX : what; }
    static int densCount(int where) { return where == GW_EUCL ? 65 : where == GW_EVRY || where == GW_BLCK ? 33 : 101; }

    // Writes P (a copy of base when called) for a track; lines a..b. Returns the lines written.
    uint64_t apply(Pattern& P, const Track& T, int track, int a, int b) const {
        const int n = b - a + 1, ty = T.type();
        const Pattern& B = P;                       // every line is read before it is written
        const bool notes = what == GT_NOTE;
        uint64_t hits = 0;
        if (what == GT_LEN && !usesLen(ty)) return 0;
        // candidates and their rank
        bool cand[kLines] = {}, hit[kLines] = {};
        uint32_t h[kLines];
        int nc = 0;
        for (int i = 0; i < n; i++) {
            const Line& l = B.line[a + i];
            const bool full = l.note >= N_FIRST;
            cand[i] = where == GW_EMPT ? notes && l.empty() : where == GW_FULL || !notes ? full : true;
            h[i] = genHash(seed, track, posMod(i - rot, n), 0);
            nc += cand[i];
        }
        const int d = dens[where];
        for (int i = 0; i < n; i++) {
            if (!cand[i]) continue;
            const int k = posMod(i - rot, n);
            if (where == GW_EUCL) { const int e = d < n ? d : n; hit[i] = e > 0 && (k * e) % n < e; }
            else if (where == GW_EVRY) hit[i] = d > 0 && k % d == 0;
            else if (where == GW_BLCK) hit[i] = d > 0 && (k / d) % 2 == 0;
            else {
                int r = 0;
                for (int j = 0; j < n; j++) if (cand[j] && (h[j] < h[i] || (h[j] == h[i] && j < i))) r++;
                hit[i] = r < (d * nc + 50) / 100;
            }
        }
        const int s = slot(ty), lo = low[s], hi = high[s];
        const int mn = lo < hi ? lo : hi, mx = lo < hi ? hi : lo;
        int walk = (mn + mx) / 2;
        for (int i = 0; i < n; i++) {
            const int line = a + i;
            int v = lo;
            if (how == GH_RAMP) v = n > 1 ? lo + floorDiv(2 * (hi - lo) * i + (n - 1), 2 * (n - 1)) : lo;
            else if (how == GH_TRI) { const int m = n / 2 > 0 ? n / 2 : 1; const int x = i <= m ? i : n - i; v = lo + (hi - lo) * x / m; }
            else if (how == GH_RAND) v = mn + genDraw(genHash(seed, track, line, 1), mx - mn + 1);
            else if (how == GH_WALK) {
                if (hit[i]) {
                    const int st = (mx - mn) / 6 + 1;
                    walk += genDraw(genHash(seed, track, line, 1), 2 * st + 1) - st;
                    if (walk < mn) walk = 2 * mn - walk;
                    if (walk > mx) walk = 2 * mx - walk;
                    walk = clampi(walk, mn, mx);
                }
                v = walk;
            }
            Line& l = P.line[line];
            // an existing content is only touched if it is among the REPL % replaced
            const bool open = genDraw(genHash(seed, track, line, 2), 100) < repl;
            if (notes) {
                if (!l.empty() && !open) continue;
                if (hit[i]) {
                    if (l.empty()) l = T.fresh;
                    l.note = ty == TT_MOD ? (uint8_t)(N_FIRST + clampi(v, 0, 127)) : ty == TT_DRUM ? kNoteZero : noteOfDegree(v - kDegMax);
                    hits |= 1ull << line;
                } else if (where != GW_EMPT && where != GW_FULL) l = Line();
                continue;
            }
            if (l.note < N_FIRST) continue;
            if (what >= GT_FX1) {
                const int f = what - GT_FX1;
                if (l.cmd[f] != C_NONE && !open) continue;
                if (!hit[i]) { if (where != GW_FULL) l.cmd[f] = C_NONE, l.val[f] = 0; continue; }
                int c = cmd, r0 = 0, r1 = 0;
                if (c == 0) {
                    int k = genDraw(genHash(seed, track, line, 3), 8);
                    while (!((tameCmd(k).types >> ty) & 1)) k = (k + 1) & 7;
                    c = tameCmd(k).cmd; r0 = tameCmd(k).lo; r1 = tameCmd(k).hi;
                } else r1 = cmdDef(c).count - 1;
                l.cmd[f] = (uint8_t)c;
                l.val[f] = (uint8_t)(r0 + ((r1 - r0) * v + 50) / 100);
                hits |= 1ull << line;
            } else if (hit[i] && open) {
                if (what == GT_VEL) l.vel = (uint8_t)v;
                else if (what == GT_LEN) l.len = (uint8_t)v;
                else l.prob = (uint8_t)v;
                hits |= 1ull << line;
            }
        }
        return hits;
    }
};

// MAGIC: everything drawn, within musical bounds
inline uint64_t magicFill(Pattern& P, const Track& T, int track, int scaleNotes, Rng& r) {
    const int last = P.last;
    Gen g;
    g.seed = r.next();
    if (r.range(3) == 0) { g.where = GW_EUCL; g.dens[GW_EUCL] = (last + 1) * (25 + r.range(45)) / 100 + 1; g.rot = r.range(4); }
    else g.dens[GW_RAND] = 25 + r.range(50);
    g.how = r.range(2) ? GH_WALK : GH_RAND;
    const int root = kDegMax - (r.range(3) == 0 ? scaleNotes : 0);
    g.low[GT_NOTE] = root;
    g.high[GT_NOTE] = root + scaleNotes * (1 + r.range(2)) / (1 + r.range(2));
    uint64_t hits = g.apply(P, T, track, 0, last);
    g.where = GW_FULL;
    g.dens[GW_FULL] = 100;
    g.how = GH_RAND;
    g.what = GT_VEL;
    g.apply(P, T, track, 0, last);
    g.what = GT_LEN;
    g.apply(P, T, track, 0, last);
    g.what = GT_PROB;
    g.dens[GW_FULL] = r.range(30);
    g.apply(P, T, track, 0, last);
    g.where = GW_RAND;
    g.what = GT_FX1;
    g.dens[GW_RAND] = 5 + r.range(30);
    g.apply(P, T, track, 0, last);
    return hits;
}

// Undo / redo: patterns as they were before an action, a group = an action (several tracks at most).
// Undoing swaps the saved pattern with the present one, so the same entry serves for the redo.
struct History {
    static constexpr int N = 40, kActions = 16;
    struct Entry { Pattern p; uint8_t track = 0, pat = 0; uint16_t group = 0; };
    Entry e[N];
    int base = 0, done = 0, total = 0;              // entries to undo, entries in all (the rest: redo)
    uint16_t group = 0;
    Entry& at(int i) { return e[(base + i) % N]; }
    void clear() { base = done = total = 0; }
    void begin() { group++; }
    // before a change of pattern pat of a track: saved once per action
    void touch(Seq& s, int track, int pat) {
        for (int i = done - 1; i >= 0 && at(i).group == group; i--)
            if (at(i).track == track && at(i).pat == pat) return;
        if (done == N) {                            // full: the oldest action goes, whole
            const uint16_t g = at(0).group;
            while (done > 0 && at(0).group == g) { base = (base + 1) % N; done--; }
        }
        Entry& x = at(done++);
        total = done;
        x.p = s.track[track].pat[pat];
        x.track = (uint8_t)track;
        x.pat = (uint8_t)pat;
        x.group = group;
        int groups = 1;                             // at most kActions actions kept
        for (int i = done - 1; i > 0; i--) if (at(i).group != at(i - 1).group) groups++;
        while (groups > kActions) {
            const uint16_t g = at(0).group;
            while (done > 0 && at(0).group == g) { base = (base + 1) % N; done--; total--; }
            groups--;
        }
    }
    void swap(Seq& s, Entry& x) {
        Pattern& p = s.track[x.track].pat[x.pat];
        const Pattern k = p;
        p = x.p;
        x.p = k;
    }
    // return the track of the change, -1 if there is nothing to do
    int undo(Seq& s) {
        if (!done) return -1;
        const uint16_t g = at(done - 1).group;
        int t = -1;
        while (done > 0 && at(done - 1).group == g) { done--; t = at(done).track; swap(s, at(done)); }
        group++;
        return t;
    }
    int redo(Seq& s) {
        if (done >= total) return -1;
        const uint16_t g = at(done).group;
        int t = -1;
        while (done < total && at(done).group == g) { t = at(done).track; swap(s, at(done)); done++; }
        group++;
        return t;
    }
};

}  // namespace trk
