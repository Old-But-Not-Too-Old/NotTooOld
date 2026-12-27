// LiveDesk - settings of the desk: every value the controller changes, its default, its law and
// its text on the screen, and the table that places the settings on the 24 knobs, page by page.
// All values are stored as knob positions (0..1); laws are applied where the value is used.
// No Rack dependency (tests/LiveDesk_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 5.
#pragma once
#include "HoldFxDsp.hpp"

#include <cmath>
#include <cstdio>

namespace ldk {

constexpr int kCh = 8;            // channels = columns of the controller
constexpr int kStereo = 4;        // channels 1-4 are stereo
constexpr int kRows = 3;          // knob rows

// A group = eight settings on one row (one per column). Names are used in the patch: a group can
// move to another page or row without losing the saved values.
enum Group {
    G_VOL,                              // faders
    G_AUX1, G_AUX2, G_AUX3,
    G_SPEED, G_FDBK, G_MIX,
    G_HIGH, G_MID, G_LOW,
    G_GAIN, G_PAN, G_SEAM,
    G_CUT, G_RES, G_TYPE,
    G_FX1, G_FX2, G_FXG,                // effect parameters 1 and 2, then general settings
    G_MST1, G_MST2, G_MST3,             // outputs: see the columns below
    G_LFO1, G_LFO2, G_LFO3,             // two columns per LFO: SPD WAVE / DST1 DEP1 / DST2 DEP2
    kGroups
};
enum { FG_FADE, FG_MIX };              // columns of G_FXG (columns 5-8: the levels of the outputs in older files)
// columns of G_MST1-3; 5-8, one per output: low cut, high cut, level
enum { MC_LIMIT = 0, MC_DUCK, MC_SOURCE, MC_LFO, MC_AUX1, MC_AUX2, MC_AUX3, MC_MAIN };   // row 1: limiter, DUCK on / off, its source, LFO amount
enum { MC_MONO = 0, MC_DEPTH = 2 };    // row 2
enum { MC_TILT = 0, MC_RELEASE = 2 };  // row 3

inline const char* groupName(int g) {
    static const char* n[kGroups] = {"VOL", "AUX1", "AUX2", "AUX3", "SPEED", "FDBK", "MIX", "HIGH", "MID", "LOW",
                                     "GAIN", "PAN", "SEAM", "CUT", "RES", "TYPE", "FX1", "FX2", "FXG", "MST1", "MST2", "MST3", "LFO1", "LFO2", "LFO3"};
    return g >= 0 && g < kGroups ? n[g] : "";
}

enum Page { PG_SEND, PG_LOOP, PG_EQ, PG_CHAN, PG_FX, PG_LFO, PG_FILT, PG_MAST, kPages };
constexpr int kArrowPages = PG_MAST;   // UP / DOWN go round the pages before this one: the outputs are not touched by accident
inline const char* pageName(int p) {
    static const char* n[kPages] = {"SEND", "LOOP", "EQ", "CHAN", "FX", "LFO", "FILT", "MAST"};
    return n[p];
}
// knob pages: group of each row
inline int pageGroup(int page, int row) {
    static const int g[kPages][kRows] = {
        {G_AUX1, G_AUX2, G_AUX3},
        {G_SPEED, G_FDBK, G_MIX},
        {G_HIGH, G_MID, G_LOW},
        {G_GAIN, G_PAN, G_SEAM},
        {G_FX1, G_FX2, G_FXG},
        {G_LFO1, G_LFO2, G_LFO3},
        {G_CUT, G_RES, G_TYPE},
        {G_MST1, G_MST2, G_MST3}};
    return g[page][row];
}
// pages 1-4 and 7: one column = one channel; FX, LFO and MAST: every knob has its own name
inline bool channelPage(int page) { return page <= PG_CHAN || page == PG_FILT; }

constexpr int kWaves = 4;         // SIN TRI RND SRND
enum { FT_LP24, FT_LP12, FT_HP12, kFilterTypes };
constexpr int kDestKinds = 9;     // VOL PAN LOW MID HIGH AUX1 AUX2 AUX3 CUT (new ones at the end: same order in old files)
constexpr int kDests = 1 + kDestKinds * kCh;   // OFF, then each kind x 8 channels
constexpr int kDestsV1 = 41, kDestsV2 = 65;   // files before the sends, then before CUT became destinations
constexpr int kLfoDivs = 9;       // synced speeds, left half of SPD
constexpr float kLfoSplit = 0.5f; // SPD below: synced; from here: free

inline bool isUsed(int g, int c) {
    if (g == G_FXG) return c <= FG_MIX;
    return !((g == G_MST2 || g == G_MST3) && (c == 1 || c == 3));
}
// settings of the room, kept by the presets of the MAST page and left alone by those of the whole desk
inline bool roomSetting(int g, int c) { return g >= G_MST1 && g <= G_MST3 && (c == 0 || c >= MC_AUX1) && isUsed(g, c); }

// ------------------------------------------------------------------ laws
inline float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
inline int pick(float v, int n) {             // one of n choices
    const int i = (int)(v * (n - 1) + 0.5f);
    return i < 0 ? 0 : i > n - 1 ? n - 1 : i;
}
// -1..1 with a small neutral zone (one or two MIDI steps) around the centre
inline float bipolar(float v) {
    const float x = 2.f * v - 1.f, dead = 0.025f;
    if (std::fabs(x) <= dead) return 0.f;
    return x > 0.f ? (x - dead) / (1.f - dead) : (x + dead) / (1.f - dead);
}
// levels: square law, top of the knob = max gain (same ranges as MixMatrix8x4)
inline float faderGain(float v) { return 2.f * v * v; }      // +6 dB, 0 dB at 0.707
inline float sendGain(float v) { return 1.4125f * v * v; }   // +3 dB, 0 dB at 0.841 (sends, AUX, master)
inline float inputGain(float v) { return 4.f * v * v; }      // +12 dB, 0 dB at the centre
inline float eqDb(float v) { const float x = bipolar(v); return x < 0.f ? 24.f * x : 9.f * x; }
inline float loopSpeed(float v) {             // -2..2, detents at 0 and 1
    const float x = 4.f * v - 2.f;
    return std::fabs(x) <= 0.04f ? 0.f : std::fabs(x - 1.f) <= 0.04f ? 1.f : x;
}
// outputs; 4.3 and 14.3 (20 Hz, 20 kHz): filter open, not computed
inline float lowCutOctaves(float v) { return v < 0.02f ? 4.3f : 4.321928f + 5.643856f * v; }                // OFF, 20 Hz to 1 kHz
inline float highCutOctaves(float v) { return v > 0.98f ? 14.3f : 8.965784f + 5.321928f * v; }              // 500 Hz to 20 kHz, OFF
inline float monoOctaves(float v) { return v < 0.02f ? 4.3f : 5.321928f + 2.321928f * v; }                  // OFF, 40 to 200 Hz
inline float limitVolts(float v) { return 1.f + 6.f * v; }
inline float tiltDb(float v) { return 6.f * bipolar(v); }
inline float duckRelease(float v) { return 0.03f * std::pow(2.f / 0.03f, v); }
inline float cutOctaves(float v) { return 4.321928f + 9.965784f * v; }       // log2 Hz: 20 Hz to 20 kHz, as SeqFM
inline float seamSeconds(float v) { return 0.003f * std::pow(2.f / 0.003f, v); }
// MIX: input alone (left), both at full level (centre), loop alone (right)
inline float mixIn(float v) { const float x = bipolar(v); return x > 0.f ? 1.f - x : 1.f; }
inline float mixLoop(float v) { const float x = bipolar(v); return x < 0.f ? 1.f + x : 1.f; }
inline bool lfoSynced(float v) { return v < kLfoSplit; }
inline int lfoDiv(float v) { return pick(v / kLfoSplit, kLfoDivs); }          // only when synced
inline float lfoHz(float v) { return 0.01f * std::pow(1000.f, (v - kLfoSplit) / (1.f - kLfoSplit)); }
inline float lfoDivBeats(int i) {             // cycle length in quarter notes
    static const float b[kLfoDivs] = {64.f, 32.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 0.25f};
    return b[i];
}

// ------------------------------------------------------------------ defaults
inline float defaultValue(int g, int c) {
    static const holdfx::Params d;
    const float unity = 0.8414f;              // sendGain = 1
    switch (g) {
        case G_VOL: return 0.70711f;
        case G_SPEED: return 0.75f;           // 1x
        case G_FDBK: case G_CUT: return 1.f;  // CUT: low-pass fully open = no filter
        case G_MIX: case G_HIGH: case G_MID: case G_LOW: case G_GAIN: case G_PAN: return 0.5f;
        case G_SEAM: return 0.29f;            // ~20 ms
        case G_FX1: {
            const float v[kCh] = {d.rollLen / (holdfx::NUM_ROLL_DIV - 1.f), d.tapeTime, d.gateDiv / (holdfx::NUM_GATE_DIV - 1.f),
                                  d.drive, d.crushRate, 0.5f * (d.filterFreq + 1.f), d.delayTime / (holdfx::NUM_DELAY_DIV - 1.f),
                                  0.5f * (d.eqLow / holdfx::cal::EQ_DB + 1.f)};
            return v[c];
        }
        case G_FX2: {
            const float v[kCh] = {0.5f, 0.5f * (d.tapeSpeed + 1.f), d.gateShape, d.driveTone, d.crushBits, d.filterReso, d.delayFdbk,
                                  0.5f * (d.eqHigh / holdfx::cal::EQ_DB + 1.f)};
            return v[c];
        }
        case G_FXG: {
            const float v[kCh] = {0.f, 1.f, 0.f, 0.f, unity, unity, unity, unity};
            return v[c];
        }
        case G_MST1: return c == MC_LIMIT || c == MC_LFO ? 1.f : 0.f;     // 7 V, no DUCK, whole LFOs, no low cut
        case G_MST2: return c >= MC_AUX1 ? 1.f : c == MC_DEPTH ? 0.6f : 0.f;
        case G_MST3: return c >= MC_AUX1 ? unity : c == MC_RELEASE ? 0.52f : 0.5f;
        case G_LFO1: return c & 1 ? 0.f : 0.7f;      // WAVE SIN, SPD free ~0.16 Hz
        case G_LFO2: case G_LFO3: return c & 1 ? 0.5f : 0.f;   // DEP 0, DST OFF
        default: return 0.f;                          // sends closed
    }
}

// name of one setting (4 letters at most), for FX and LFO pages and the footer
inline const char* paramName(int g, int c) {
    static const char* fx1[kCh] = {"LEN", "TIME", "DIV", "DRIV", "RATE", "FREQ", "TIME", "LOW"};
    static const char* fx2[kCh] = {"PTCH", "SPD", "SHAP", "TONE", "BITS", "RESO", "FDBK", "HIGH"};
    static const char* fxg[kCh] = {"FADE", "MIX", "", "", "", "", "", ""};
    static const char* mst[3][kCh] = {{"LIM", "DUCK", "SRC", "LFO", "LCUT", "LCUT", "LCUT", "LCUT"},
                                      {"MONO", "", "DPTH", "", "HCUT", "HCUT", "HCUT", "HCUT"},
                                      {"TILT", "", "REL", "", "AUX1", "AUX2", "AUX3", "MAIN"}};
    switch (g) {
        case G_FX1: return fx1[c];
        case G_FX2: return fx2[c];
        case G_FXG: return fxg[c];
        case G_MST1: case G_MST2: case G_MST3: return mst[g - G_MST1][c];
        case G_LFO1: return c & 1 ? "WAVE" : "SPD";
        case G_LFO2: case G_LFO3: return c & 1 ? "DEP" : "DEST";
        default: return groupName(g);
    }
}
inline const char* fxName(int i) {
    static const char* n[kCh] = {"ROLL", "TAPE", "GATE", "DRIV", "CRSH", "FILT", "DLAY", "EQ"};
    return n[i];
}

// ------------------------------------------------------------------ text (4 characters at most)
inline void fmtDb(float gain, char* b, size_t n) {
    if (gain < 0.001f) { std::snprintf(b, n, "OFF"); return; }
    const float db = 20.f * std::log10(gain);
    if (std::fabs(db) < 0.05f) std::snprintf(b, n, "0");
    else if (std::fabs(db) < 9.95f) std::snprintf(b, n, "%+.1f", db);
    else std::snprintf(b, n, "%+.0f", db);
}
inline void fmtSeconds(float s, char* b, size_t n) {
    if (s < 0.0995f) std::snprintf(b, n, "%.0fms", s * 1000.f);
    else if (s < 0.995f) std::snprintf(b, n, ".%02ds", (int)(s * 100.f + 0.5f));
    else if (s < 9.95f) std::snprintf(b, n, "%.1fs", s);
    else std::snprintf(b, n, "%.0fs", s);
}
inline void fmtHertz(float f, char* b, size_t n) {
    if (f < 0.995f) std::snprintf(b, n, ".%02d", (int)(f * 100.f + 0.5f));
    else if (f < 9.95f) std::snprintf(b, n, "%.1f", f);
    else if (f < 999.5f) std::snprintf(b, n, "%.0f", f);
    else if (f < 9950.f) std::snprintf(b, n, "%.1fk", f / 1000.f);
    else std::snprintf(b, n, "%.0fk", f / 1000.f);
}
inline void fmtSigned(float x, char* b, size_t n) {
    const int i = (int)std::lround(x);
    std::snprintf(b, n, i ? "%+d" : "%d", i);
}
inline void fmtPct(float x, char* b, size_t n) { std::snprintf(b, n, "%.0f%%", 100.f * x); }

inline void formatValue(int g, int c, float v, char* b, size_t n) {
    static const char* roll[holdfx::NUM_ROLL_DIV] = {"1/64", "1/32", "16T", "1/16", "1/8T", "1/8", "1/4", "1/2", "1bar"};
    static const char* gate[holdfx::NUM_GATE_DIV] = {"4bar", "2bar", "1bar", "1/2", "1/2T", "1/4", "1/4T", "1/8", "1/8T", "1/16", "16T", "1/32"};
    static const char* delay[holdfx::NUM_DELAY_DIV] = {"1/32", "16T", "1/16", "1/8T", "16.", "1/8", "1/4T", "1/8.", "1/4", "1/2T", "1/4.", "1/2", "1bar"};
    static const char* wave[kWaves] = {"SIN", "TRI", "RND", "SRND"};
    static const char* div[kLfoDivs] = {"16br", "8bar", "4bar", "2bar", "1bar", "1/2", "1/4", "1/8", "1/16"};
    static const char* dst[kDestKinds] = {"VOL", "PAN", "LOW", "MID", "HI", "A1-", "A2-", "A3-", "CUT"};
    switch (g) {
        case G_VOL: fmtDb(faderGain(v), b, n); return;
        case G_AUX1: case G_AUX2: case G_AUX3: fmtDb(sendGain(v), b, n); return;
        case G_GAIN: fmtDb(inputGain(v), b, n); return;
        case G_HIGH: case G_MID: case G_LOW: {
            const float db = eqDb(v);
            if (db == 0.f) std::snprintf(b, n, "0");
            else std::snprintf(b, n, std::fabs(db) < 9.95f ? "%+.1f" : "%+.0f", db);
            return;
        }
        case G_PAN: {
            const int x = (int)std::lround(bipolar(v) * 100.f);
            if (x == 0) std::snprintf(b, n, "C");
            else std::snprintf(b, n, "%c%d", x < 0 ? 'L' : 'R', x < 0 ? -x : x);
            return;
        }
        case G_SPEED: {
            const float s = loopSpeed(v);
            if (s == 0.f) std::snprintf(b, n, "STOP");
            else if (s < 0.f) std::snprintf(b, n, "%.1f", s);
            else std::snprintf(b, n, "%.2f", s);
            return;
        }
        case G_FDBK: fmtPct(v, b, n); return;
        case G_MIX: {
            const float x = bipolar(v);
            if (x == 0.f) std::snprintf(b, n, "BOTH");
            else if (x <= -0.995f) std::snprintf(b, n, "IN");
            else if (x >= 0.995f) std::snprintf(b, n, "LOOP");
            else std::snprintf(b, n, "%c%.0f", x < 0.f ? 'I' : 'L', 100.f * std::fabs(x));
            return;
        }
        case G_SEAM: fmtSeconds(seamSeconds(v), b, n); return;
        case G_CUT: fmtHertz(std::exp2(cutOctaves(v)), b, n); return;
        case G_RES: fmtPct(v, b, n); return;
        case G_TYPE: {
            static const char* type[kFilterTypes] = {"LP24", "LP12", "HP12"};
            std::snprintf(b, n, "%s", type[pick(v, kFilterTypes)]);
            return;
        }
        case G_FX1:
            switch (c) {
                case 0: std::snprintf(b, n, "%s", roll[pick(v, holdfx::NUM_ROLL_DIV)]); return;
                case 1: fmtSeconds(holdfx::tapeSeconds(v), b, n); return;
                case 2: std::snprintf(b, n, "%s", gate[pick(v, holdfx::NUM_GATE_DIV)]); return;
                case 3: std::snprintf(b, n, "%.0fdB", v * holdfx::cal::DRIVE_MAX_DB); return;
                case 4: fmtHertz(holdfx::crushHz(v, 48000.f), b, n); return;
                case 5: {
                    const float p = holdfx::filterPos(2.f * v - 1.f);
                    if (p == 0.f) std::snprintf(b, n, "0");
                    else fmtHertz(holdfx::filterHz(p), b, n);
                    return;
                }
                case 6: std::snprintf(b, n, "%s", delay[pick(v, holdfx::NUM_DELAY_DIV)]); return;
                default: fmtSigned(bipolar(v) * holdfx::cal::EQ_DB, b, n); return;
            }
        case G_FX2:
            switch (c) {
                case 0: {
                    const int h = pick(v, 17) - 8;          // half semitones per repetition
                    if (h == 0) std::snprintf(b, n, "0");
                    else std::snprintf(b, n, h & 1 ? "%+.1f" : "%+.0f", 0.5f * h);
                    return;
                }
                case 1: {
                    const float s = holdfx::tapeSpeed(2.f * v - 1.f);
                    if (s == 0.f) std::snprintf(b, n, "STOP");
                    else std::snprintf(b, n, "%.0f%%", 100.f * s);
                    if (s <= -0.995f) std::snprintf(b, n, "REV");
                    return;
                }
                case 3: fmtHertz(holdfx::driveToneHz(v), b, n); return;
                case 4: std::snprintf(b, n, "%.1f", holdfx::crushBits(v)); return;
                case 7: fmtSigned(bipolar(v) * holdfx::cal::EQ_DB, b, n); return;
                default: fmtPct(v, b, n); return;
            }
        case G_FXG:
            if (c == FG_FADE) fmtSeconds(holdfx::fadeSeconds(v), b, n);
            else if (c == FG_MIX) fmtPct(v, b, n);
            else b[0] = 0;
            return;
        case G_MST1:
            if (c == MC_LIMIT) std::snprintf(b, n, "%.1fV", limitVolts(v));
            else if (c == MC_DUCK) std::snprintf(b, n, v >= 0.5f ? "ON" : "OFF");
            else if (c == MC_SOURCE) std::snprintf(b, n, "CH%d", pick(v, kCh) + 1);
            else if (c == MC_LFO) fmtPct(v, b, n);
            else if (v < 0.02f) std::snprintf(b, n, "OFF");
            else fmtHertz(std::exp2(lowCutOctaves(v)), b, n);
            return;
        case G_MST2:
            if (c == MC_DEPTH) fmtPct(v, b, n);
            else if (!isUsed(g, c)) b[0] = 0;
            else if (c == MC_MONO ? v < 0.02f : v > 0.98f) std::snprintf(b, n, "OFF");
            else fmtHertz(std::exp2(c == MC_MONO ? monoOctaves(v) : highCutOctaves(v)), b, n);
            return;
        case G_MST3:
            if (c == MC_TILT) {
                const float db = tiltDb(v);
                std::snprintf(b, n, db == 0.f ? "0" : "%+.1f", db);
            }
            else if (c == MC_RELEASE) fmtSeconds(duckRelease(v), b, n);
            else if (isUsed(g, c)) fmtDb(sendGain(v), b, n);
            else b[0] = 0;
            return;
        case G_LFO1:
            if (c & 1) std::snprintf(b, n, "%s", wave[pick(v, kWaves)]);
            else if (lfoSynced(v)) std::snprintf(b, n, "%s", div[lfoDiv(v)]);
            else fmtHertz(lfoHz(v), b, n);
            return;
        case G_LFO2: case G_LFO3:
            if (c & 1) fmtSigned(100.f * bipolar(v), b, n);
            else {
                const int d = pick(v, kDests);
                if (d == 0) std::snprintf(b, n, "OFF");
                else std::snprintf(b, n, "%s%d", dst[(d - 1) / kCh], (d - 1) % kCh + 1);
            }
            return;
        default: b[0] = 0; return;
    }
}

// ------------------------------------------------------------------ modulation
inline int destGroup(int kind) {              // settings an LFO can move, in the order of DEST
    static const int g[kDestKinds] = {G_VOL, G_PAN, G_LOW, G_MID, G_HIGH, G_AUX1, G_AUX2, G_AUX3, G_CUT};
    return g[kind];
}
inline int destKind(int group) {              // -1: not a destination
    for (int k = 0; k < kDestKinds; k++) if (destGroup(k) == group) return k;
    return -1;
}
// knob position v moved by m (-1..1, sum of the LFOs): half of the travel each way at depth 100 %;
// VOL and the sends are scaled instead: closed, they stay closed
inline float modulated(int group, float v, float m) {
    return clamp01(group == G_VOL || (group >= G_AUX1 && group <= G_AUX3) ? v * (1.f + m) : v + 0.5f * m);
}

// settings of the MAST page in full, for the footer
inline void masterName(int g, int c, char* b, size_t n) {
    static const char* out[4] = {"AUX1", "AUX2", "AUX3", "MAIN"};
    static const char* row[3] = {"LOW CUT", "HIGH CUT", "LEVEL"};
    static const char* own[3][4] = {{"LIMITER", "DUCK", "DUCK SOURCE", "LFO AMOUNT"}, {"BASS MONO", "", "DUCK DEPTH", ""}, {"TILT", "", "DUCK RELEASE", ""}};
    if (c >= MC_AUX1) std::snprintf(b, n, "%s %s", out[c - MC_AUX1], row[g - G_MST1]);
    else std::snprintf(b, n, "%s", own[g - G_MST1][c]);
}

// LFO settings in full, for the drawing of the LFO page and the footer
inline void fmtLfoSpeed(float v, char* b, size_t n) {
    static const char* div[kLfoDivs] = {"16 BARS", "8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16"};
    if (lfoSynced(v)) { std::snprintf(b, n, "%s", div[lfoDiv(v)]); return; }
    const float f = lfoHz(v);
    std::snprintf(b, n, f < 0.995f ? "%.2fHz" : "%.1fHz", f);
}
inline void fmtDest(float v, char* b, size_t n) {
    static const char* what[kDestKinds] = {"VOL", "PAN", "LOW", "MID", "HIGH", "AUX1", "AUX2", "AUX3", "CUT"};
    const int d = pick(v, kDests);
    if (d == 0) std::snprintf(b, n, "OFF");
    else std::snprintf(b, n, "CH%d %s", (d - 1) % kCh + 1, what[(d - 1) / kCh]);
}
struct Values {
    float v[kGroups][kCh];
    Values() { init(); }
    void init() {
        for (int g = 0; g < kGroups; g++)
            for (int c = 0; c < kCh; c++) v[g][c] = defaultValue(g, c);
    }
    // values read from a file written when there were fewer destinations (kDestsV1, kDestsV2)
    void convertDests(int count) {
        for (int k = 0; k < 2; k++)
            for (int l = 0; l < 4; l++) {
                float& x = v[G_LFO2 + k][2 * l];
                x = pick(x, count) / (float)(kDests - 1);
            }
    }
    // destination k (0, 1) of LFO l does something
    bool lfoUsed(int l, int k) const {
        const float* x = v[G_LFO2 + k];
        return pick(x[2 * l], kDests) > 0 && bipolar(x[2 * l + 1]) != 0.f;
    }
    void reset(int g, int c) { v[g][c] = defaultValue(g, c); }
};

}  // namespace ldk
