// SeqTracker parameters: lines, commands, track settings, scales, pages of the knob controller,
// value texts. No Rack dependency. Spec: docs/Specs/SeqTracker_Specs.md sections 2 to 5.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace trk {

constexpr int kTracks = 8;
constexpr int kPatterns = 8;
constexpr int kLines = 64;
constexpr int kPageLines = 8;                       // lines of a page (rows of the grid)
constexpr int kPagesOfLines = kLines / kPageLines;
constexpr int kFx = 2;                              // commands of a line
constexpr int kKnobs = 16;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int posMod(int a, int b) { const int r = a % b; return r < 0 ? r + b : r; }

// ---------------------------------------------------------------- track types
enum { TT_NOTE, TT_DRUM, TT_MOD, kTypes };

// ---------------------------------------------------------------- note column
// 0 = empty, 1 = OFF (closes the gate), 2.. = value. NOTE: degree + kDegMax + 2; DRUM: any value
// is a trig; MOD: X = value - 2 (0..127). Changing the type of a track only changes the reading.
constexpr int kDegMax = 36;
constexpr uint8_t N_EMPTY = 0, N_OFF = 1, N_FIRST = 2;
constexpr uint8_t kNoteZero = N_FIRST + kDegMax;    // degree 0 (root, C4 + ROOT)
constexpr uint8_t kModZero = N_FIRST + 64;          // MOD: middle of the range
inline uint8_t noteOfDegree(int d) { return (uint8_t)(clampi(d, -kDegMax, kDegMax) + kNoteZero); }
inline int degreeOf(uint8_t n) { return clampi((int)n - kNoteZero, -kDegMax, kDegMax); }
inline int modX(uint8_t n) { return clampi((int)n - N_FIRST, 0, 127); }
// has the line something to play on a track of this type?
inline bool sounds(int type, uint8_t n) { return n >= N_FIRST || (type == TT_NOTE && n == N_OFF); }
inline uint8_t defaultNote(int type) { return type == TT_MOD ? kModZero : kNoteZero; }

// ---------------------------------------------------------------- lengths, rates, directions
constexpr int kLens = 16;                           // LEN (in lines), the last one = INF
inline float lenLines(int i) {
    static const float t[kLens] = {0.125f, 0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f, 16.f, 32.f, 64.f, 1e9f};
    return t[clampi(i, 0, kLens - 1)];
}
inline bool lenInfinite(int i) { return i >= kLens - 1; }

constexpr int kRates = 12, kRateX1 = 6;             // RATE: p lines every q base steps
struct Rate { uint8_t p, q; };
inline Rate rate(int i) {
    static const Rate r[kRates] = {{1, 8}, {1, 4}, {1, 3}, {1, 2}, {2, 3}, {3, 4}, {1, 1}, {4, 3}, {3, 2}, {2, 1}, {3, 1}, {4, 1}};
    return r[clampi(i, 0, kRates - 1)];
}
enum { DIR_FWD, DIR_REV, DIR_PEND, DIR_RND, DIR_DRNK, kDirs };

// MOD tracks: source and range of each output
enum { SRC_LINE, SRC_VEL1, SRC_CLK = SRC_VEL1 + kTracks, SRC_RST, SRC_RUN, kSources };
enum { RG_5, RG_10, RG_BI5, kRanges };
inline float toVolts(float v, int range) {          // v: 0..127
    if (range == RG_BI5) { const float x = (v - 64.f) * (5.f / 63.f); return x < -5.f ? -5.f : x; }
    return v * ((range == RG_10 ? 10.f : 5.f) / 127.f);
}
constexpr int kTrigTimes = 7;                       // DRUM: length of the trig (ms)
inline float trigMs(int i) {
    static const float t[kTrigTimes] = {1.f, 2.f, 5.f, 10.f, 20.f, 50.f, 100.f};
    return t[clampi(i, 0, kTrigTimes - 1)];
}

// ---------------------------------------------------------------- commands
enum Cmd {
    C_NONE, C_RTR, C_RUP, C_RDN, C_DLY, C_GLD, C_CND, C_RND, C_RVL, C_ACC, C_TRS, C_JMP, C_NXT,
    C_CV1, C_CV8 = C_CV1 + 7, kCmds
};
struct CmdDef {
    const char* name;       // 3 letters
    const char* longName;
    uint8_t count, def;     // values, default index
    int16_t offset;         // shown value = index + offset
};
enum { CND_FIRST = 9, CND_FILL, CND_NOFILL, kConds };   // after 1:2 .. 4:4
inline void condAB(int c, int& a, int& b) {
    static const uint8_t A[CND_FIRST] = {1, 2, 1, 2, 3, 1, 2, 3, 4}, B[CND_FIRST] = {2, 2, 3, 3, 3, 4, 4, 4, 4};
    a = A[clampi(c, 0, CND_FIRST - 1)];
    b = B[clampi(c, 0, CND_FIRST - 1)];
}
inline const CmdDef& cmdDef(int c) {
    static const CmdDef d[C_CV1 + 1] = {
        {"---", "No command", 1, 0, 0},
        {"RTR", "Repeat the note", 15, 2, 2},
        {"RUP", "Repeat, getting louder", 15, 2, 2},
        {"RDN", "Repeat, getting softer", 15, 2, 2},
        {"DLY", "Delay (% of a line)", 96, 50, 0},
        {"GLD", "Glide (1/16 of a line)", 127, 15, 1},
        {"CND", "Condition", kConds, 0, 0},
        {"RND", "Random note (+/- degrees)", 14, 1, 1},
        {"RVL", "Random velocity (+/-)", 127, 29, 1},
        {"ACC", "Accumulate (degrees)", 17, 11, -8},
        {"TRS", "Transpose to the pattern end", 49, 24, -24},
        {"JMP", "Jump to line", kLines, 0, 1},
        {"NXT", "Next pattern", kPatterns, 0, 1},
        {"CV1", "Add CV input (%)", 201, 200, -100},
    };
    return d[clampi(c, 0, C_CV1)];
}
inline void cmdName(int c, char* b, size_t n) {
    if (c >= C_CV1 && c <= C_CV8) std::snprintf(b, n, "CV%d", c - C_CV1 + 1);
    else std::snprintf(b, n, "%s", cmdDef(c).name);
}
inline void formatCmdValue(int c, int v, char* b, size_t n) {
    if (c == C_NONE) { std::snprintf(b, n, "---"); return; }
    if (c == C_CND) {
        if (v == CND_FIRST) std::snprintf(b, n, "1ST");
        else if (v == CND_FILL) std::snprintf(b, n, "FIL");
        else if (v == CND_NOFILL) std::snprintf(b, n, "NOF");
        else { int x, y; condAB(v, x, y); std::snprintf(b, n, "%d:%d", x, y); }
        return;
    }
    const int x = v + cmdDef(c).offset;
    if (cmdDef(c).offset < 0) std::snprintf(b, n, "%+d", x);
    else std::snprintf(b, n, "%d", x);
}

// ---------------------------------------------------------------- performance effects
// a column of the grid = an effect, a row = a value
enum { PF_RPT, PF_ORD, PF_TRSP, PF_THIN, PF_ROLL, PF_GATE, PF_SPD, PF_RND, kPerf };
constexpr int kPerfRows = 8;
enum { ORD_REV, ORD_PEND, ORD_RND, ORD_DRNK, ORD_EVOD, ORD_ENDS, ORD_SWAP, ORD_TWCE };
constexpr int kRptMax = 16;
inline int rptLines(int r) { static const uint8_t t[kPerfRows] = {16, 8, 6, 4, 3, 2, 1, 1}; return t[r & 7]; }   // the last one: half a line
inline int perfTranspose(int r, int octave) {
    static const int8_t oc[kPerfRows] = {2, 1, 0, 0, 0, 0, -1, -2}, dg[kPerfRows] = {0, 0, 4, 2, -2, -4, 0, 0};
    return oc[r & 7] * octave + dg[r & 7];
}
inline int perfThin(int r) { static const uint8_t t[kPerfRows] = {90, 80, 70, 60, 50, 35, 20, 10}; return t[r & 7]; }
inline int perfRoll(int r) { static const uint8_t t[kPerfRows] = {2, 3, 4, 6, 8, 12, 16, 0}; return t[r & 7]; }  // 0: random
inline double perfGate(int r) { static const double t[kPerfRows] = {0.05, 0.1, 0.25, 0.5, 0.75, 1.0, 2.0, -1.0}; return t[r & 7]; }
inline double perfSpeed(int r) { static const double t[kPerfRows] = {0.25, 0.5, 2.0 / 3.0, 0.75, 4.0 / 3.0, 1.5, 2.0, 4.0}; return t[r & 7]; }
inline int perfChaos(int r) { static const uint8_t t[kPerfRows] = {1, 2, 3, 4, 5, 7, 10, 14}; return t[r & 7]; }
inline const char* perfName(int f, bool full) {
    static const char* t[2][kPerf] = {{"RPT", "ORD", "TRSP", "THIN", "ROLL", "GATE", "SPD", "RND"},
        {"REPEAT, LINES", "ORDER", "TRANSPOSE", "LINES PLAYED, %", "ROLL", "GATE, % OF A LINE", "SPEED", "RANDOM NOTES, +/-"}};
    return t[full][f & 7];
}
inline const char* perfValue(int f, int r) {
    static const char* t[kPerf][kPerfRows] = {
        {"16", "8", "6", "4", "3", "2", "1", "1/2"}, {"REV", "PEND", "RND", "DRNK", "EVOD", "ENDS", "SWAP", "TWCE"},
        {"+2OC", "+1OC", "+4", "+2", "-2", "-4", "-1OC", "-2OC"}, {"90", "80", "70", "60", "50", "35", "20", "10"},
        {"2", "3", "4", "6", "8", "12", "16", "RND"}, {"5", "10", "25", "50", "75", "100", "200", "HOLD"},
        {"/4", "/2", "2/3", "3/4", "4/3", "3/2", "x2", "x4"}, {"1", "2", "3", "4", "5", "7", "10", "14"}};
    return t[f & 7][r & 7];
}

// ---------------------------------------------------------------- lines and patterns
struct Line {
    uint8_t note = N_EMPTY, vel = 100, len = 2, prob = 100;
    uint8_t cmd[kFx] = {C_NONE, C_NONE}, val[kFx] = {0, 0};
    bool hasCmd() const { return cmd[0] != C_NONE || cmd[1] != C_NONE; }
    bool empty() const { return note == N_EMPTY && !hasCmd(); }
};
struct Pattern {
    Line line[kLines];
    int last = 15;
    int rep = 0;                                    // chain: times played - 1
    void clear() { *this = Pattern(); }
    void clearLines() { for (int i = 0; i < kLines; i++) line[i] = Line(); }
    bool empty() const { for (int i = 0; i < kLines; i++) if (!line[i].empty()) return false; return true; }
};

constexpr int kSong = 64, kReps = 16;
struct SongStep { uint8_t row = 0, rep = 0; };      // row of patterns, 1..8 (0 = no step); times played - 1

// ---------------------------------------------------------------- scales (same list as the other Seq*)
struct Scale { const char* name; const char* shortName; int n; int iv[12]; };
constexpr int kScales = 27;
inline const Scale& scaleDef(int i) {
    static const Scale t[kScales] = {
        {"Chromatic", "CHRO", 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
        {"Major", "MAJ", 7, {0, 2, 4, 5, 7, 9, 11}},
        {"Minor", "MIN", 7, {0, 2, 3, 5, 7, 8, 10}},
        {"Harmonic minor", "HARM", 7, {0, 2, 3, 5, 7, 8, 11}},
        {"Melodic minor", "MELO", 7, {0, 2, 3, 5, 7, 9, 11}},
        {"Dorian", "DOR", 7, {0, 2, 3, 5, 7, 9, 10}},
        {"Phrygian", "PHRY", 7, {0, 1, 3, 5, 7, 8, 10}},
        {"Lydian", "LYD", 7, {0, 2, 4, 6, 7, 9, 11}},
        {"Mixolydian", "MIXO", 7, {0, 2, 4, 5, 7, 9, 10}},
        {"Locrian", "LOCR", 7, {0, 1, 3, 5, 6, 8, 10}},
        {"Major pentatonic", "PMAJ", 5, {0, 2, 4, 7, 9}},
        {"Minor pentatonic", "PMIN", 5, {0, 3, 5, 7, 10}},
        {"Blues", "BLUE", 6, {0, 3, 5, 6, 7, 10}},
        {"Whole tone", "WHOL", 6, {0, 2, 4, 6, 8, 10}},
        {"Hirajoshi", "HIRA", 5, {0, 2, 3, 7, 8}},
        {"In-sen", "INSN", 5, {0, 1, 5, 7, 10}},
        {"Iwato", "IWAT", 5, {0, 1, 5, 6, 10}},
        {"Kumoi", "KUMO", 5, {0, 2, 3, 7, 9}},
        {"Yo", "YO", 5, {0, 2, 5, 7, 9}},
        {"Pelog (approx.)", "PELO", 5, {0, 1, 3, 7, 8}},
        {"Chinese", "CHIN", 5, {0, 4, 6, 7, 11}},
        {"Hungarian minor", "HUMI", 7, {0, 2, 3, 6, 7, 8, 11}},
        {"Hungarian major", "HUMA", 7, {0, 3, 4, 6, 7, 9, 10}},
        {"Ukrainian dorian", "UKRD", 7, {0, 2, 3, 6, 7, 9, 10}},
        {"Phrygian dominant", "PDOM", 7, {0, 1, 4, 5, 7, 8, 10}},
        {"Double harmonic", "DHRM", 7, {0, 1, 4, 5, 7, 8, 11}},
        {"Neapolitan minor", "NEAP", 7, {0, 1, 3, 5, 7, 8, 11}},
    };
    return t[clampi(i, 0, kScales - 1)];
}
inline int degreeToSemis(int scale, int degree) {
    const Scale& s = scaleDef(scale);
    const int oct = floorDiv(degree, s.n);
    return oct * 12 + s.iv[degree - oct * s.n];
}
constexpr int kMaxSemis = 60;                       // +/- 5 V
inline void noteName(int semis, char* b, size_t n) {   // 0 = C4
    static const char* t[12] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    std::snprintf(b, n, "%s%d", t[posMod(semis, 12)], 4 + floorDiv(semis, 12));
}

// ---------------------------------------------------------------- parameters of the knobs
enum ParamId {
    // line (a held pad), or the values of the new lines
    P_NOTE, P_VEL, P_LEN, P_PROB, P_CMD1, P_VAL1, P_CMD2, P_VAL2,
    // track
    P_TYPE, P_RATE, P_SWNG, P_LAST, P_DIR, P_TRSP, P_GLID, P_VGAT,
    P_SRCX, P_SRCY, P_RNGX, P_RNGY, P_TRIG,
    // global
    P_BPM, P_SCAL, P_ROOT, P_FOLW, P_CLKI,
    P_STEP, P_QUAN,                                 // KEYS (kept by the controller layer)
    // generator (kept by the controller layer)
    P_GWHER, P_GDENS, P_GROT, P_GWHAT, P_GHOW, P_GLOW, P_GHIGH, P_GCMD, P_GSPAN, P_GREPL,
    P_PTHIN, P_PTRSP,                               // performance: one per track, back to neutral afterwards
    P_REP, P_PLAST,                                 // PATT view: pattern held or played of each track
    P_SROW, P_SREP, P_SONG,                         // SONG view
    P_METR, P_MVOL,                                 // metronome (CLICK output)
    P_COUNT
};
inline bool isLineParam(int p) { return p >= P_NOTE && p <= P_VAL2; }
inline bool isGlobalParam(int p) { return (p >= P_BPM && p < P_PTHIN) || p >= P_SROW; }
inline bool isGenParam(int p) { return p >= P_GWHER && p <= P_GREPL; }

struct ParamDef { const char* name; const char* longName; uint16_t count, def; int16_t offset; };
constexpr int kBpmMin = 30, kBpmMax = 300;
inline const ParamDef& def(int p) {
    static const ParamDef d[P_COUNT] = {
        {"NOTE", "Note", 0, 0, 0},                  // count: noteCount(type)
        {"VEL", "Velocity", 128, 100, 0},
        {"LEN", "Length (lines)", kLens, 2, 0},
        {"PROB", "Probability", 101, 100, 0},
        {"FX1", "Command 1", kCmds, 0, 0},
        {"VAL1", "Value 1", 0, 0, 0},               // count: cmdDef()
        {"FX2", "Command 2", kCmds, 0, 0},
        {"VAL2", "Value 2", 0, 0, 0},
        {"TYPE", "Track type", kTypes, 0, 0},
        {"RATE", "Speed", kRates, kRateX1, 0},
        {"SWNG", "Swing", 26, 0, 50},
        {"LAST", "Last line", kLines, 15, 1},
        {"DIR", "Direction", kDirs, 0, 0},
        {"TRSP", "Transpose (degrees)", 49, 24, -24},
        {"GLID", "Glide (1/16 of a line)", 128, 0, 0},
        {"VGAT", "Gate height by velocity", 2, 0, 0},
        {"SRCX", "Source of X", kSources, 0, 0},
        {"SRCY", "Source of Y", kSources, 0, 0},
        {"RNGX", "Range of X", kRanges, RG_BI5, 0},
        {"RNGY", "Range of Y", kRanges, RG_10, 0},
        {"TRIG", "Trig length (ms)", kTrigTimes, 2, 0},
        {"BPM", "Tempo", kBpmMax - kBpmMin + 1, 90, kBpmMin},
        {"SCAL", "Scale", kScales, 0, 0},
        {"ROOT", "Root", 12, 0, 0},
        {"FOLW", "Page follows the playback", 2, 0, 0},
        {"CLKI", "Clock input", 2, 0, 0},
        {"STEP", "Lines after a note (KEYS)", 17, 1, 0},
        {"QUAN", "Quantize the recording", 2, 1, 0},
        {"WHER", "Where", 6, 0, 0},
        {"DENS", "Density", 101, 50, 0},            // count: Gen::densCount()
        {"ROT", "Rotate (lines)", 64, 0, 0},
        {"WHAT", "What", 6, 0, 0},
        {"HOW", "Values", 5, 0, 0},
        {"LOW", "From", 128, 0, 0},                 // count: genCount()
        {"HIGH", "To", 128, 0, 0},
        {"CMD", "Command written (FX1, FX2)", kCmds, 0, 0},
        {"SPAN", "Lines filled", 2, 1, 0},
        {"REPL", "Existing lines replaced (%)", 101, 100, 0},
        {"THIN", "Lines played (%)", 101, 100, 0},
        {"TRSP", "Transpose (degrees)", 49, 24, -24},
        {"REP", "Times in a chain", kReps, 0, 1},
        {"LAST", "Last line of the pattern", kLines, 15, 1},
        {"PATT", "Patterns of the step", kPatterns, 0, 1},
        {"REP", "Times the step is played", kReps, 0, 1},
        {"SONG", "Play the song", 2, 0, 0},
        {"METR", "Metronome", 4, 1, 0},
        {"MVOL", "Metronome volume (%)", 101, 60, 0},
    };
    return d[p < 0 || p >= P_COUNT ? P_VEL : p];
}

// LEN only acts on the NOTE tracks: shown as "---" elsewhere
inline bool usesLen(int type) { return type == TT_NOTE; }
// NOTE and VEL under the name they have on this type of track
inline const char* paramName(int p, int type, bool full = false) {
    static const char* t[kTypes][2][2] = {{{"NOTE", "Note"}, {"VEL", "Velocity"}}, {{"TRG", "Trig"}, {"VEL", "Velocity"}}, {{"X", "Value of X"}, {"Y", "Value of Y"}}};
    if (p == P_NOTE || p == P_VEL) return t[clampi(type, 0, kTypes - 1)][p == P_VEL][full];
    if (p == P_LEN && !usesLen(type)) return full ? "Length: only on NOTE tracks" : "---";
    return full ? def(p).longName : def(p).name;
}

enum { MT_OFF, MT_REC, MT_PLAY, MT_BOTH };          // metronome: while recording, while only playing, always

enum KnobPage { PG_LINE, PG_TRCK, PG_ROW, PG_SETUP, kPages, PG_GEN = kPages, PG_PERF, PG_PATT, PG_SONG, kAllPages };   // after kPages: in their view
inline int knobParam(int pg, int k) {               // -1 = nothing on this knob
    static const int8_t t[kAllPages][kKnobs] = {
        {P_NOTE, P_VEL, P_LEN, P_PROB, P_CMD1, P_VAL1, P_CMD2, P_VAL2, -1, -1, -1, -1, -1, -1, -1, -1},
        {P_TYPE, P_RATE, P_SWNG, P_LAST, P_DIR, P_TRSP, P_GLID, P_VGAT, P_SRCX, P_SRCY, P_RNGX, P_RNGY, P_TRIG, -1, -1, -1},
        {P_NOTE, P_NOTE, P_NOTE, P_NOTE, P_NOTE, P_NOTE, P_NOTE, P_NOTE, P_VEL, P_VEL, P_VEL, P_VEL, P_VEL, P_VEL, P_VEL, P_VEL},
        {P_BPM, P_SCAL, P_ROOT, P_FOLW, P_CLKI, P_STEP, P_QUAN, -1, P_METR, P_MVOL, -1, -1, -1, -1, -1, -1},
        {P_GWHER, P_GDENS, P_GROT, P_GWHAT, P_GHOW, P_GLOW, P_GHIGH, P_GCMD, P_GSPAN, P_GREPL, -1, -1, -1, -1, -1, -1},
        {P_PTHIN, P_PTHIN, P_PTHIN, P_PTHIN, P_PTHIN, P_PTHIN, P_PTHIN, P_PTHIN, P_PTRSP, P_PTRSP, P_PTRSP, P_PTRSP, P_PTRSP, P_PTRSP, P_PTRSP, P_PTRSP},
        {P_REP, P_REP, P_REP, P_REP, P_REP, P_REP, P_REP, P_REP, P_PLAST, P_PLAST, P_PLAST, P_PLAST, P_PLAST, P_PLAST, P_PLAST, P_PLAST},
        {P_SROW, P_SREP, P_SONG, P_BPM, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    };
    return pg >= 0 && pg < kAllPages && k >= 0 && k < kKnobs ? t[pg][k] : -1;
}

// NOTE knob: index in the values of the type (NOTE: empty, OFF, degrees; DRUM: empty, trig;
// MOD: empty, 0..127) <-> stored note
inline int noteCount(int type) { return type == TT_NOTE ? 2 * kDegMax + 3 : type == TT_DRUM ? 2 : 129; }
inline int noteToIndex(int type, uint8_t n) {
    if (type == TT_NOTE) return clampi(n, 0, noteCount(type) - 1);
    if (n < N_FIRST) return 0;
    return type == TT_DRUM ? 1 : modX(n) + 1;
}
inline uint8_t noteFromIndex(int type, int i) {
    if (type == TT_NOTE) return (uint8_t)clampi(i, 0, noteCount(type) - 1);
    if (i <= 0) return N_EMPTY;
    return type == TT_DRUM ? kNoteZero : (uint8_t)(clampi(i, 1, 128) - 1 + N_FIRST);
}

// text of a parameter that does not depend on the line (4 characters)
inline void formatParam(int p, int v, char* b, size_t n) {
    static const char* types[] = {"NOTE", "DRUM", "MOD"};
    static const char* dirs[] = {"FWD", "REV", "PEND", "RND", "DRNK"};
    static const char* rates[] = {"/8", "/4", "/3", "/2", "2/3", "3/4", "x1", "4/3", "3/2", "x2", "x3", "x4"};
    static const char* lens[] = {"1/8", "1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8", "12", "16", "32", "64", "INF"};
    static const char* ranges[] = {"0-5V", "0-10", "+-5V"};
    static const char* metro[] = {"OFF", "REC", "PLAY", "BOTH"};
    static const char* roots[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    switch (p) {
        case P_LEN: std::snprintf(b, n, "%s", lens[clampi(v, 0, kLens - 1)]); break;
        case P_TYPE: std::snprintf(b, n, "%s", types[clampi(v, 0, kTypes - 1)]); break;
        case P_RATE: std::snprintf(b, n, "%s", rates[clampi(v, 0, kRates - 1)]); break;
        case P_DIR: std::snprintf(b, n, "%s", dirs[clampi(v, 0, kDirs - 1)]); break;
        case P_TRSP: case P_PTRSP: std::snprintf(b, n, "%+d", v + def(p).offset); break;
        case P_SRCX: case P_SRCY:
            if (v == SRC_LINE) std::snprintf(b, n, "LINE");
            else if (v < SRC_CLK) std::snprintf(b, n, "VEL%d", v - SRC_VEL1 + 1);
            else std::snprintf(b, n, "%s", v == SRC_CLK ? "CLK" : v == SRC_RST ? "RST" : "RUN");
            break;
        case P_RNGX: case P_RNGY: std::snprintf(b, n, "%s", ranges[clampi(v, 0, kRanges - 1)]); break;
        case P_TRIG: std::snprintf(b, n, "%d", (int)trigMs(v)); break;
        case P_SCAL: std::snprintf(b, n, "%s", scaleDef(v).shortName); break;
        case P_ROOT: std::snprintf(b, n, "%s", roots[posMod(v, 12)]); break;
        case P_FOLW: case P_VGAT: case P_QUAN: case P_SONG: std::snprintf(b, n, "%s", v ? "ON" : "OFF"); break;
        case P_METR: std::snprintf(b, n, "%s", metro[clampi(v, 0, 3)]); break;
        case P_REP: case P_SREP: std::snprintf(b, n, "x%d", v + 1); break;
        case P_CLKI: std::snprintf(b, n, "%s", v ? "24PQ" : "LINE"); break;
        default: std::snprintf(b, n, "%d", v + def(p).offset); break;
    }
}

}  // namespace trk
