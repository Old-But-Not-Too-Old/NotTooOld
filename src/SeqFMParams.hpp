// SeqFM parameters: ids, ranges, defaults, pages of the knob controller, value texts.
// Every parameter is an integer index 0..count-1 (most have 128 values, like the knobs).
// The lockable parameters (SYN1, SYN2, FLTR, AMP, LFO) are the "sound" of a track: the sound
// pool stores them. No Rack dependency. Spec: docs/Specs/SeqFM_Specs.md section 3.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace sfm {

enum ParamId {
    // TRIG page: step parameters (defaults of new steps when no pad is held)
    P_NOTE, P_VEL, P_LEN, P_PROB, P_COND, P_RTRG, P_MICR, P_MUTA, P_SLID, P_ACCU,
    // TRIG page, bottom row: track settings (not lockable)
    P_SPD, P_SWNG, P_FIRST, P_LAST, P_TRSP, P_DIR,
    // ARP page (second press on the TRIG pad): arpeggiator of the track (not lockable)
    P_AMODE, P_ASPD, P_ARNG, P_ANLEN, P_ALEN,
    P_AOF1, P_AOF2, P_AOF3, P_AOF4, P_AOF5, P_AOF6, P_AOF7, P_AOF8,
    // SYN1 page (sound, lockable): operators
    P_ALGO, P_RATC, P_RATA, P_RATB1, P_RATB2, P_HARM, P_DTUN, P_FDBK,
    P_OMIX, P_BRIG, P_TUNE, P_FINE, P_SND,
    // SYN2 page: modulation envelopes A and B
    P_AATK, P_ADEC, P_AEND, P_ALEV, P_BATK, P_BDEC, P_BEND, P_BLEV,
    // FLTR page: drive and filter
    P_CUT, P_RES, P_TYPE, P_FENV, P_FATK, P_FDEC, P_KTRK, P_DRIV,
    // AMP page: amp envelope, pan, volume, glide time of the slide steps
    P_ATK, P_DEC, P_SUS, P_REL, P_PAN, P_VOL, P_GLID,
    // LFO page: LFO 1 (top row), LFO 2 (bottom row), see SeqFMLfo.hpp
    P_L1SPD, P_L1WAVE, P_L1DEST, P_L1DEPT, P_L1MODE, P_L1FADE, P_L1PHAS, P_L1SYNC,
    P_L2SPD, P_L2WAVE, P_L2DEST, P_L2DEPT, P_L2MODE, P_L2FADE, P_L2PHAS, P_L2SYNC,
    // MIX page: level of each track in the main mix (not lockable)
    P_MIX,
    // SETUP page (global)
    P_BPM, P_MAIN, P_CLK, P_SCALE, P_QUANT, P_CLIK,
    P_COUNT
};

constexpr int kStepParams = P_ACCU + 1;                 // stored in each step
constexpr int kFirstLockable = P_ALGO;
constexpr int kLockables = P_L2SYNC - P_ALGO + 1;       // 52 (SYN1, SYN2, FLTR, AMP, LFO)
constexpr uint8_t kNoLock = 0xFF;
inline bool isStepParam(int p) { return p >= 0 && p < kStepParams; }
inline bool isLockable(int p) { return p >= kFirstLockable && p < kFirstLockable + kLockables; }
inline bool isTrackParam(int p) { return (p >= P_SPD && p <= P_AOF8) || isLockable(p) || p == P_MIX; }
inline bool isArpParam(int p) { return p >= P_AMODE && p <= P_AOF8; }
constexpr int kArpParams = P_AOF8 - P_AMODE + 1;
constexpr int kArpOffsets = 8;
inline bool isGlobalParam(int p) { return p >= P_BPM && p < P_COUNT; }
inline int li(int p) { return p - kFirstLockable; }    // index in the lockable arrays

enum Fmt { F_DIR, F_AMODE, F_ASPD, F_PCT5, F_INT, F_BIP, F_PCT, F_LEN, F_COND, F_RATE, F_SWING, F_MICRO, F_STEP, F_ONOFF,
           F_SLOT, F_FTIME, F_REL, F_PAN, F_BPM, F_CLK, F_NOTE, F_SCALE, F_OFFINT,
           F_LSPD, F_LWAVE, F_LDEST, F_LMODE, F_PHASE, F_LSYNC,
           F_ALGO, F_RATIO, F_RATIOA, F_CUT, F_FTYPE, F_CENT };

struct ParamDef {
    const char* name;     // 4 characters at most (screen cells)
    const char* longName; // footer of the screen
    uint16_t count;       // number of values
    uint16_t def;         // default index
    uint8_t fmt;
    int16_t offset;       // shown value = index + offset (F_INT / F_BIP / F_STEP / F_BPM)
};

// Step lengths (in steps): LEN of the TRIG page. Index 15 = INF.
constexpr int kLens = 16;
inline float lenSteps(int i) {
    static const float t[kLens] = {0.125f, 0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f, 16.f, 32.f, 64.f, 1e9f};
    return t[i < 0 ? 0 : i >= kLens ? kLens - 1 : i];
}
inline bool lenInfinite(int i) { return i >= kLens - 1; }

// Conditions (COND): plays always, on loop a of b, or 1ST: on the first loop only (since start or
// the pattern change). Fill is a state of the step (SeqFMSeq.hpp).
constexpr int kConds = 11;
enum { COND_ALWAYS = 0, COND_FIRST = 10 };
inline void condAB(int c, int& a, int& b) {
    static const uint8_t A[kConds] = {1, 1, 2, 1, 2, 3, 1, 2, 3, 4, 1}, B[kConds] = {1, 2, 2, 3, 3, 3, 4, 4, 4, 4, 1};
    a = c >= 0 && c < kConds ? A[c] : 1;
    b = c >= 0 && c < kConds ? B[c] : 1;
}

// Track speed (SPD): p steps every q base steps, slowest to fastest. Index 6 = x1.
constexpr int kRates = 12;
struct Rate { uint8_t p, q; };
inline Rate rate(int i) {
    static const Rate r[kRates] = {{1, 8}, {1, 4}, {1, 3}, {1, 2}, {2, 3}, {3, 4}, {1, 1}, {4, 3}, {3, 2}, {2, 1}, {3, 1}, {4, 1}};
    return r[i < 0 ? 0 : i >= kRates ? kRates - 1 : i];
}
constexpr int kRateX1 = 6;

// Play direction of a track (DIR): forward, backward, pendulum (ends not repeated), random step,
// drunk walk (+1 half the time, -1 or the same step a quarter of the time each)
enum { DIR_FWD, DIR_REV, DIR_PEND, DIR_RND, DIR_DRNK, kDirs };

// Arpeggiator (ARP page): modes, speeds (track steps per arp note)
enum { ARP_OFF, ARP_UP, ARP_DOWN, ARP_CYCLE, ARP_SHUF, ARP_RND, kArpModes };
constexpr int kArpSpeeds = 12;
inline float arpSteps(int i) {
    static const float t[kArpSpeeds] = {0.25f, 1.f / 3.f, 0.5f, 2.f / 3.f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f};
    return t[i < 0 ? 0 : i >= kArpSpeeds ? kArpSpeeds - 1 : i];
}
constexpr int kArpNotes = 8;     // held keys arpeggiated at most
constexpr int kArpMaxRange = 4;  // octaves

// Clock output resolutions (CLK): pulses per step
constexpr int kClks = 5;
inline float clkPerStep(int i) {
    static const float t[kClks] = {1.f, 0.5f, 0.25f, 6.f, 12.f};
    return t[i < 0 ? 0 : i >= kClks ? kClks - 1 : i];
}

// Scales (SCAL, global; same list as SequencerLab). NOTE, TRSP, the KEYS mode, the random notes
// and MUTA count in degrees of the scale; Chromatic: degree = semitone.
struct Scale {
    const char* name;
    const char* shortName;  // 4 characters (screen cell)
    int n;
    int iv[12];
};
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
    return t[i < 0 ? 0 : i >= kScales ? kScales - 1 : i];
}
inline int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int posMod(int a, int b) { const int r = a % b; return r < 0 ? r + b : r; }
// degree of the scale (0 = root of the track, C4 + TUNE) -> semitones
inline int degreeToSemis(int scale, int degree) {
    const Scale& s = scaleDef(scale);
    const int oct = floorDiv(degree, s.n);
    return oct * 12 + s.iv[degree - oct * s.n];
}
constexpr int kMaxSemis = 60;

// LFO (page LFO, two per track): parameter k of LFO l, waves, modes, destinations, speeds
enum LfoK { LK_SPD, LK_WAVE, LK_DEST, LK_DEPT, LK_MODE, LK_FADE, LK_PHAS, LK_SYNC, kLfoParams };
constexpr int kLfos = 2;
inline int lfoParam(int l, int k) { return P_L1SPD + l * kLfoParams + k; }
inline bool isLfoParam(int p) { return p >= P_L1SPD && p <= P_L2SYNC; }
enum { LW_SIN, LW_TRI, LW_RND, LW_SRND, kLfoWaves };
enum { LM_FREE, LM_TRIG, LM_ONE, LM_HOLD, kLfoModes };
constexpr int kLfoDestsVoice = 16;                    // parameters of the voice
constexpr int kLfoDests = kLfoDestsVoice + 2 * (kLfos - 1);   // then SPD and DEPT of the other LFOs
// parameter aimed at by destination d of LFO k (-1: none)
inline int lfoDestParam(int k, int d) {
    static const int8_t t[kLfoDestsVoice] = {-1, P_TUNE, P_FINE, P_RATA, P_HARM, P_DTUN, P_FDBK, P_OMIX, P_BRIG,
                                        P_ALEV, P_BLEV, P_CUT, P_RES, P_DRIV, P_PAN, P_VOL};
    if (d >= kLfoDestsVoice && d < kLfoDests) {      // the other LFOs, in order (not itself)
        int j = (d - kLfoDestsVoice) / 2;
        if (j >= k) j++;
        return lfoParam(j, (d - kLfoDestsVoice) % 2 ? LK_DEPT : LK_SPD);
    }
    return d >= 0 && d < kLfoDestsVoice ? t[d] : -1;
}
constexpr int kLfoSyncs = 16;
inline int lfoSyncSteps(int spd) {   // SYNC = BPM: cycle in steps, 8 knob values each
    static const int16_t t[kLfoSyncs] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 256, 512};
    const int i = spd / 8;
    return t[i < 0 ? 0 : i >= kLfoSyncs ? kLfoSyncs - 1 : i];
}
// LFO speed in Hz (SYNC = FREE): 0.01 Hz to 10 Hz, exponential. A table (no pow at the control
// rate), linear between the knob values: SPD modulated by another LFO moves without steps.
inline float lfoHz(float spd) {
    static const float t[128] = {
        0.01f, 0.01055898f, 0.01114921f, 0.01177243f, 0.01243049f, 0.01312533f, 0.01385901f, 0.01463371f,
        0.0154517f, 0.01631543f, 0.01722743f, 0.01819041f, 0.01920722f, 0.02028087f, 0.02141454f, 0.02261157f,
        0.02387552f, 0.02521011f, 0.02661931f, 0.02810729f, 0.02967843f, 0.0313374f, 0.03308911f, 0.03493873f,
        0.03689174f, 0.03895392f, 0.04113138f, 0.04343054f, 0.04585823f, 0.04842163f, 0.05112831f, 0.05398629f,
        0.05700402f, 0.06019045f, 0.06355498f, 0.06710759f, 0.07085878f, 0.07481966f, 0.07900195f, 0.08341801f,
        0.08808093f, 0.09300449f, 0.09820328f, 0.1036927f, 0.1094889f, 0.1156091f, 0.1220715f, 0.128895f,
        0.1361f, 0.1437078f, 0.1517408f, 0.1602228f, 0.169179f, 0.1786358f, 0.1886212f, 0.1991648f,
        0.2102978f, 0.222053f, 0.2344654f, 0.2475716f, 0.2614104f, 0.2760228f, 0.2914519f, 0.3077436f,
        0.3249459f, 0.3431098f, 0.362289f, 0.3825403f, 0.4039236f, 0.4265022f, 0.4503429f, 0.4755162f,
        0.5020967f, 0.530163f, 0.5597982f, 0.5910899f, 0.6241308f, 0.6590185f, 0.6958565f, 0.7347536f,
        0.775825f, 0.8191922f, 0.8649836f, 0.9133346f, 0.9643884f, 1.018296f, 1.075217f, 1.13532f,
        1.198782f, 1.265792f, 1.336547f, 1.411258f, 1.490144f, 1.573441f, 1.661393f, 1.754262f,
        1.852322f, 1.955864f, 2.065193f, 2.180633f, 2.302527f, 2.431234f, 2.567136f, 2.710634f,
        2.862153f, 3.022143f, 3.191075f, 3.36945f, 3.557796f, 3.756671f, 3.966662f, 4.188391f,
        4.422515f, 4.669725f, 4.930755f, 5.206375f, 5.497402f, 5.804697f, 6.129169f, 6.471778f,
        6.833539f, 7.215521f, 7.618856f, 8.044736f, 8.494422f, 8.969245f, 9.47061f, 10.f,
    };
    if (spd <= 0.f) return t[0];
    if (spd >= 127.f) return t[127];
    const int i = (int)spd;
    return t[i] + (t[i + 1] - t[i]) * (spd - (float)i);
}

constexpr int kBpmMin = 30, kBpmMax = 300;
constexpr int kSlots = 128;      // sound pool

// FM operator ratios (same lists as FM-LAB): C, B1, B2 0.25, 0.5, 0.75, 1..16; A 0.25..5, 5.5..10, 11..16
constexpr int kRatios = 19, kRatiosA = 36;
inline float ratioValue(int i) {
    i = i < 0 ? 0 : (i >= kRatios ? kRatios - 1 : i);
    return i < 3 ? 0.25f * (float)(i + 1) : (float)(i - 2);
}
inline float ratioValueA(int i) {
    i = i < 0 ? 0 : (i >= kRatiosA ? kRatiosA - 1 : i);
    if (i < 20) return 0.25f * (float)(i + 1);
    if (i < 30) return 5.f + 0.5f * (float)(i - 19);
    return 10.f + (float)(i - 29);
}
constexpr int kAlgos = 8;
enum { FT_LP24, FT_LP12, FT_HP12, kFilterTypes };
// cutoff: 0..127 -> 20 Hz .. 20 kHz (log2 Hz, as FM-LAB)
constexpr float kCutMin = 4.321928f, kCutMax = 14.287712f;
inline float cutLog2(float v) { return kCutMin + v / 127.f * (kCutMax - kCutMin); }

// Envelope times: 0 -> 0.5 ms, 1..127 -> 2 ms .. 30 s (exponential). REL 127 = infinite.
inline float fmTime(int v) {
    if (v <= 0) return 0.0005f;
    return 0.002f * std::pow(15000.f, (float)(v - 1) / 126.f);
}
// index nearest to a time (inverse of fmTime), 0..127
inline int fmTimeIndex(float s) {
    if (s <= 0.001f) return 0;
    const float x = 1.f + 126.f * std::log(s / 0.002f) / std::log(15000.f);
    return x < 1.f ? 1 : x > 127.f ? 127 : (int)(x + 0.5f);
}
inline bool relInfinite(int v) { return v >= 127; }

inline const ParamDef& def(int p) {
    static const ParamDef d[P_COUNT] = {
        {"NOTE", "Note (scale degrees)",    49, 24, F_NOTE, -24},
        {"VEL",  "Velocity",               128, 100, F_INT, 0},
        {"LEN",  "Note length (steps)",    kLens, 4, F_LEN, 0},
        {"PROB", "Probability",            101, 100, F_PCT, 0},
        {"COND", "Condition",              kConds, 0, F_COND, 0},
        {"RTRG", "Retrigs in the step",      8, 0, F_INT, 1},
        {"MICR", "Micro timing (1/48 step)", 47, 23, F_MICRO, -23},
        {"MUTA", "Mutate (nearby note)",   101, 0, F_PCT, 0},
        {"SLID", "Slide (glide, legato)",    2, 0, F_ONOFF, 0},
        {"ACCU", "Accumulate (degrees per pass)", 9, 4, F_BIP, -4},
        {"SPD",  "Track speed",            kRates, kRateX1, F_RATE, 0},
        {"SWNG", "Swing",                   26, 0, F_SWING, 50},
        {"STRT", "First step",              64, 0, F_STEP, 1},
        {"END",  "Last step",               64, 15, F_STEP, 1},
        {"TRSP", "Transpose (scale degrees)", 49, 24, F_BIP, -24},
        {"DIR",  "Play direction",         kDirs, 0, F_DIR, 0},
        {"MODE", "Arp mode",           kArpModes, 0, F_AMODE, 0},
        {"SPD",  "Arp speed (steps per note)", kArpSpeeds, 2, F_ASPD, 0},
        {"RNGE", "Arp range (octaves)", kArpMaxRange, 0, F_INT, 1},
        {"NLEN", "Arp note length",         20, 9, F_PCT5, 0},
        {"LEN",  "Arp offset steps used",   kArpOffsets, 0, F_INT, 1},
        {"OFS1", "Arp offset 1 (degrees)",  25, 12, F_BIP, -12},
        {"OFS2", "Arp offset 2 (degrees)",  25, 12, F_BIP, -12},
        {"OFS3", "Arp offset 3 (degrees)",  25, 12, F_BIP, -12},
        {"OFS4", "Arp offset 4 (degrees)",  25, 12, F_BIP, -12},
        {"OFS5", "Arp offset 5 (degrees)",  25, 12, F_BIP, -12},
        {"OFS6", "Arp offset 6 (degrees)",  25, 12, F_BIP, -12},
        {"OFS7", "Arp offset 7 (degrees)",  25, 12, F_BIP, -12},
        {"OFS8", "Arp offset 8 (degrees)",  25, 12, F_BIP, -12},
        {"ALGO", "Algorithm",            kAlgos, 0, F_ALGO, 0},
        {"C",    "Ratio C",             kRatios, 3, F_RATIO, 0},
        {"A",    "Ratio A",            kRatiosA, 3, F_RATIOA, 0},
        {"B1",   "Ratio B1",            kRatios, 3, F_RATIO, 0},
        {"B2",   "Ratio B2",            kRatios, 3, F_RATIO, 0},
        {"HARM", "Harmonics (-: C, +: A B1)", 129, 64, F_BIP, -64},
        {"DTUN", "Detune A / B2",          128, 0, F_INT, 0},
        {"FDBK", "Feedback",               128, 0, F_INT, 0},
        {"MIX",  "Mix X / Y",              128, 0, F_INT, 0},
        {"BRIG", "Brightness (64 = 100%)", 128, 64, F_INT, 0},
        {"TUNE", "Tune (semitones from C4)", 73, 36, F_BIP, -36},
        {"FINE", "Fine tune (cents)",      101, 50, F_CENT, -50},
        {"SND",  "Sound slot (lock: sound lock)", kSlots + 1, 0, F_SLOT, 0},
        {"ATK",  "Mod A attack",           128, 0, F_FTIME, 0},
        {"DEC",  "Mod A decay",            128, 91, F_FTIME, 0},
        {"END",  "Mod A end level",        128, 127, F_INT, 0},
        {"LEV",  "Mod A level",            128, 44, F_INT, 0},
        {"ATK",  "Mod B attack",           128, 0, F_FTIME, 0},
        {"DEC",  "Mod B decay",            128, 91, F_FTIME, 0},
        {"END",  "Mod B end level",        128, 127, F_INT, 0},
        {"LEV",  "Mod B level",            128, 0, F_INT, 0},
        {"CUT",  "Filter cutoff",          128, 127, F_CUT, 0},
        {"RES",  "Filter resonance",       128, 0, F_INT, 0},
        {"TYPE", "Filter type",     kFilterTypes, 0, F_FTYPE, 0},
        {"ENV",  "Filter envelope amount", 129, 64, F_BIP, -64},
        {"FATK", "Filter attack",          128, 0, F_FTIME, 0},
        {"FDEC", "Filter decay",           128, 64, F_FTIME, 0},
        {"KTRK", "Filter key tracking",    128, 64, F_INT, 0},
        {"DRIV", "Overdrive",              128, 0, F_INT, 0},
        {"ATK",  "Amp attack",             128, 0, F_FTIME, 0},
        {"DEC",  "Amp decay",              128, 73, F_FTIME, 0},
        {"SUS",  "Amp sustain",            128, 96, F_INT, 0},
        {"REL",  "Amp release (127 = INF)", 128, 70, F_REL, 0},
        {"PAN",  "Pan",                    128, 64, F_PAN, 0},
        {"VOL",  "Volume",                 128, 100, F_INT, 0},
        {"GLID", "Glide time (slide steps)", 128, 50, F_FTIME, 0},
        {"SPD",  "LFO 1 speed",            128, 72, F_LSPD, 0},
        {"WAVE", "LFO 1 wave",       kLfoWaves, 0, F_LWAVE, 0},
        {"DEST", "LFO 1 destination", kLfoDests, 0, F_LDEST, 0},
        {"DEPT", "LFO 1 depth",            128, 64, F_BIP, -64},
        {"MODE", "LFO 1 mode",       kLfoModes, 0, F_LMODE, 0},
        {"FADE", "LFO 1 fade in",          128, 0, F_FTIME, 0},
        {"PHAS", "LFO 1 start phase",      128, 0, F_PHASE, 0},
        {"SYNC", "LFO 1 sync",               2, 0, F_LSYNC, 0},
        {"SPD",  "LFO 2 speed",            128, 72, F_LSPD, 0},
        {"WAVE", "LFO 2 wave",       kLfoWaves, 0, F_LWAVE, 0},
        {"DEST", "LFO 2 destination", kLfoDests, 0, F_LDEST, 0},
        {"DEPT", "LFO 2 depth",            128, 64, F_BIP, -64},
        {"MODE", "LFO 2 mode",       kLfoModes, 0, F_LMODE, 0},
        {"FADE", "LFO 2 fade in",          128, 0, F_FTIME, 0},
        {"PHAS", "LFO 2 start phase",      128, 0, F_PHASE, 0},
        {"SYNC", "LFO 2 sync",               2, 0, F_LSYNC, 0},
        {"MIX",  "Mix level",              128, 100, F_INT, 0},
        {"BPM",  "Tempo",   kBpmMax - kBpmMin + 1, 120 - kBpmMin, F_BPM, kBpmMin},
        {"MAIN", "Main volume",            128, 100, F_INT, 0},
        {"CLK",  "Clock output",           kClks, 0, F_CLK, 0},
        {"SCAL", "Scale",                  kScales, 0, F_SCALE, 0},
        {"QUAN", "Record quantize",          2, 1, F_ONOFF, 0},
        {"CLIK", "Metronome level (REC)",  128, 0, F_OFFINT, 0},
    };
    return d[p < 0 ? 0 : p >= P_COUNT ? P_COUNT - 1 : p];
}

inline int clampValue(int p, int v) {
    const int n = def(p).count;
    return v < 0 ? 0 : v >= n ? n - 1 : v;
}

inline void formatTime(float s, char* buf, int n) {
    if (s < 0.00099f) std::snprintf(buf, n, "0");
    else if (s < 0.1f) std::snprintf(buf, n, "%dm", (int)(s * 1000.f + 0.5f));
    else if (s < 10.f) std::snprintf(buf, n, "%.1fs", s);
    else std::snprintf(buf, n, "%ds", (int)(s + 0.5f));
}
inline void formatRatio(float r, char* buf, int n) {
    if (r == (float)(int)r) std::snprintf(buf, n, "%d", (int)r);
    else if (r * 2.f == (float)(int)(r * 2.f)) std::snprintf(buf, n, "%.1f", r);
    else std::snprintf(buf, n, "%.2f", r);
}

// Value text, 4-5 characters. NOTE is shown in semitones (degree of the current scale); an LFO
// speed in Hz or, sync = 1, as a cycle in steps (B = bars of 16 steps).
inline void formatValue(int p, int v, char* buf, int n, int scale = 0, int sync = 0) {
    const ParamDef& d = def(p);
    switch (d.fmt) {
        case F_DIR: { static const char* t[kDirs] = {"FWD", "REV", "PEND", "RND", "DRNK"}; std::snprintf(buf, n, "%s", t[clampValue(p, v)]); break; }
        case F_AMODE: { static const char* t[kArpModes] = {"OFF", "UP", "DOWN", "CYCL", "SHUF", "RND"}; std::snprintf(buf, n, "%s", t[clampValue(p, v)]); break; }
        case F_ASPD: {
            static const char* t[kArpSpeeds] = {"1/4", "1/3", "1/2", "2/3", "3/4", "1", "1.5", "2", "3", "4", "6", "8"};
            std::snprintf(buf, n, "%s", t[clampValue(p, v)]);
            break;
        }
        case F_PCT5: std::snprintf(buf, n, "%d%%", (v + 1) * 5); break;
        case F_LSPD:
            if (sync) {
                const int st = lfoSyncSteps(v);
                if (st < 16) std::snprintf(buf, n, "%d", st);
                else if (st % 16) std::snprintf(buf, n, "%.1fB", st / 16.f);
                else std::snprintf(buf, n, "%dB", st / 16);
            } else {
                const float hz = lfoHz(v);
                if (hz < 0.995f) std::snprintf(buf, n, "%.2f", hz);
                else if (hz < 9.95f) std::snprintf(buf, n, "%.1f", hz);
                else std::snprintf(buf, n, "%d", (int)(hz + 0.5f));
            }
            break;
        case F_LWAVE: { static const char* t[kLfoWaves] = {"SIN", "TRI", "RND", "SRND"}; std::snprintf(buf, n, "%s", t[clampValue(p, v)]); break; }
        case F_LDEST: {
            static const char* t[kLfoDestsVoice] = {"---", "TUNE", "FINE", "RATA", "HARM", "DTUN", "FDBK", "MIX",
                                               "BRIG", "ALEV", "BLEV", "CUT", "RES", "DRIV", "PAN", "VOL"};
            const int d = clampValue(p, v);
            if (d < kLfoDestsVoice) { std::snprintf(buf, n, "%s", t[d]); break; }
            const int q = lfoDestParam((p - P_L1SPD) / kLfoParams, d) - P_L1SPD;   // L2SP: speed of LFO 2
            std::snprintf(buf, n, "L%d%s", q / kLfoParams + 1, q % kLfoParams == LK_SPD ? "SP" : "DP");
            break;
        }
        case F_LMODE: { static const char* t[kLfoModes] = {"FREE", "TRIG", "ONE", "HOLD"}; std::snprintf(buf, n, "%s", t[clampValue(p, v)]); break; }
        case F_PHASE: std::snprintf(buf, n, "%d", (v * 360 + 64) / 128); break;
        case F_LSYNC: std::snprintf(buf, n, "%s", v ? "BPM" : "FREE"); break;
        case F_NOTE: {
            const int x = degreeToSemis(scale, v + d.offset);
            if (x > 0) std::snprintf(buf, n, "+%d", x);
            else std::snprintf(buf, n, "%d", x);
            break;
        }
        case F_SCALE: std::snprintf(buf, n, "%s", scaleDef(v).shortName); break;
        case F_ONOFF: std::snprintf(buf, n, "%s", v ? "ON" : "OFF"); break;
        case F_BIP: case F_MICRO: case F_CENT: {
            const int x = v + d.offset;
            if (x > 0) std::snprintf(buf, n, "+%d", x);
            else std::snprintf(buf, n, "%d", x);
            break;
        }
        case F_PCT: std::snprintf(buf, n, "%d%%", v); break;
        case F_LEN: {
            static const char* t[kLens] = {"1/8", "1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8", "12", "16", "32", "64", "INF"};
            std::snprintf(buf, n, "%s", t[clampValue(p, v)]);
            break;
        }
        case F_COND: {
            static const char* t[kConds] = {"---", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1ST"};
            std::snprintf(buf, n, "%s", t[clampValue(p, v)]);
            break;
        }
        case F_RATE: {
            static const char* t[kRates] = {"/8", "/4", "/3", "/2", "2/3", "3/4", "x1", "4/3", "3/2", "x2", "x3", "x4"};
            std::snprintf(buf, n, "%s", t[clampValue(p, v)]);
            break;
        }
        case F_SWING: std::snprintf(buf, n, "%d%%", v + d.offset); break;
        case F_OFFINT:
            if (v == 0) std::snprintf(buf, n, "OFF");
            else std::snprintf(buf, n, "%d", v);
            break;
        case F_SLOT:
            if (v == 0) std::snprintf(buf, n, "---");
            else std::snprintf(buf, n, "%03d", v);
            break;
        case F_FTIME: formatTime(fmTime(v), buf, n); break;
        case F_REL:
            if (relInfinite(v)) std::snprintf(buf, n, "INF");
            else formatTime(fmTime(v), buf, n);
            break;
        case F_PAN:
            if (v == 64) std::snprintf(buf, n, "C");
            else if (v < 64) std::snprintf(buf, n, "L%d", 64 - v);
            else std::snprintf(buf, n, "R%d", v - 64);
            break;
        case F_CLK: {
            static const char* t[kClks] = {"1/16", "1/8", "1/4", "24pq", "48pq"};
            std::snprintf(buf, n, "%s", t[clampValue(p, v)]);
            break;
        }
        case F_ALGO: std::snprintf(buf, n, "%d", clampValue(p, v) + 1); break;
        case F_RATIO: formatRatio(ratioValue(v), buf, n); break;
        case F_RATIOA: formatRatio(ratioValueA(v), buf, n); break;
        case F_CUT: {
            const float hz = std::exp2(cutLog2((float)v));
            if (hz < 999.5f) std::snprintf(buf, n, "%d", (int)(hz + 0.5f));
            else if (hz < 9950.f) std::snprintf(buf, n, "%.1fk", hz / 1000.f);
            else std::snprintf(buf, n, "%dk", (int)(hz / 1000.f + 0.5f));
            break;
        }
        case F_FTYPE: { static const char* t[kFilterTypes] = {"LP24", "LP12", "HP12"}; std::snprintf(buf, n, "%s", t[clampValue(p, v)]); break; }
        default: std::snprintf(buf, n, "%d", v + d.offset); break;
    }
}

// ------------------------------------------------------------------ pages of the knob controller
// PG_ARP has no pad of its own: a second press on the TRIG pad shows it (and again, TRIG)
enum Page { PG_TRIG, PG_SYN1, PG_SYN2, PG_FLTR, PG_AMP, PG_LFO, PG_MIX, PG_SETUP, PG_ARP, kPages };
constexpr int kKnobs = 16;
inline const char* pageName(int pg) {
    static const char* t[kPages] = {"TRIG", "SYN1", "SYN2", "FLTR", "AMP", "LFO", "MIX", "SETUP", "ARP"};
    return t[pg < 0 ? 0 : pg >= kPages ? kPages - 1 : pg];
}
inline bool pageAvailable(int pg) { return pg >= 0 && pg < kPages; }
inline int pagePadOf(int pg) { return pg == PG_ARP ? PG_TRIG : pg; }   // pad that shows page pg
inline int altPage(int pad) { return pad == PG_TRIG ? PG_ARP : -1; }   // second page of a pad (a press toggles)

// Knob k of page pg: parameter id, -1 if none. On MIX, knob k targets track k % 8 (see knobTrack).
inline int knobParam(int pg, int k) {
    static const int8_t t[kPages][kKnobs] = {
        {P_NOTE, P_VEL, P_LEN, P_PROB, P_COND, P_RTRG, P_MICR, P_MUTA,   P_SPD, P_SWNG, P_FIRST, P_LAST, P_TRSP, P_SLID, P_ACCU, P_DIR},
        {P_ALGO, P_RATC, P_RATA, P_RATB1, P_RATB2, P_HARM, P_DTUN, P_FDBK,   P_OMIX, P_BRIG, P_TUNE, P_FINE, P_SND, -1, -1, -1},
        {P_AATK, P_ADEC, P_AEND, P_ALEV, P_BATK, P_BDEC, P_BEND, P_BLEV,   -1, -1, -1, -1, -1, -1, -1, -1},
        {P_CUT, P_RES, P_TYPE, P_FENV, P_FATK, P_FDEC, P_KTRK, P_DRIV,   -1, -1, -1, -1, -1, -1, -1, -1},
        {P_ATK, P_DEC, P_SUS, P_REL, P_PAN, P_VOL, P_GLID, -1,   -1, -1, -1, -1, -1, -1, -1, -1},
        {P_L1SPD, P_L1WAVE, P_L1DEST, P_L1DEPT, P_L1MODE, P_L1FADE, P_L1PHAS, P_L1SYNC,
         P_L2SPD, P_L2WAVE, P_L2DEST, P_L2DEPT, P_L2MODE, P_L2FADE, P_L2PHAS, P_L2SYNC},
        {P_MIX, P_MIX, P_MIX, P_MIX, P_MIX, P_MIX, P_MIX, P_MIX,   P_PAN, P_PAN, P_PAN, P_PAN, P_PAN, P_PAN, P_PAN, P_PAN},
        {P_BPM, P_MAIN, P_CLK, P_SCALE, P_QUANT, P_CLIK, -1, -1,   -1, -1, -1, -1, -1, -1, -1, -1},
        {P_AMODE, P_ASPD, P_ARNG, P_ANLEN, P_ALEN, -1, -1, -1,
         P_AOF1, P_AOF2, P_AOF3, P_AOF4, P_AOF5, P_AOF6, P_AOF7, P_AOF8},
    };
    if (pg < 0 || pg >= kPages || k < 0 || k >= kKnobs) return -1;
    return t[pg][k];
}
// track a knob acts on: the selected one, except on MIX (one column per track)
inline int knobTrack(int pg, int k, int selected) { return pg == PG_MIX ? k % 8 : selected; }
// Page pad held + LEFT / RIGHT: reset / random of the page shown (not MIX, SETUP). Left out: the
// sound slot (both), and for the random the range, the speed and the level (VOL).
inline bool pageEditable(int pg) { return pg >= 0 && pg < kPages && pg != PG_MIX && pg != PG_SETUP; }
inline bool resettable(int p) { return p >= 0 && !isGlobalParam(p) && p != P_MIX && p != P_SND; }
inline bool randomizable(int p) {
    return resettable(p) && p != P_FIRST && p != P_LAST && p != P_SPD && p != P_VOL;
}

// ------------------------------------------------------------------ algorithms (screen, SYN1)
// Same eight algorithms as FM-LAB (FMLabEngine.hpp render()). Nodes C, A, B1, B2: column, row from
// the bottom, role (0 modulator, 1 heard on X, 2 heard on Y); edges: modulator -> target; fb: the
// operator with the feedback loop.
enum { OP_C, OP_A, OP_B1, OP_B2 };
struct AlgoNode { int8_t col, row, role; };
struct AlgoDef { AlgoNode node[4]; int8_t edge[4][2]; int8_t edges; int8_t fb; };
inline const AlgoDef& algoDef(int a) {
    static const AlgoDef t[kAlgos] = {
        {{{0, 0, 1}, {0, 1, 0}, {1, 1, 2}, {1, 2, 0}}, {{OP_B2, OP_B1}, {OP_A, OP_C}, {OP_B1, OP_C}, {0, 0}}, 3, OP_A},
        {{{0, 0, 1}, {0, 1, 0}, {1, 0, 2}, {1, 1, 0}}, {{OP_A, OP_C}, {OP_B2, OP_B1}, {0, 0}, {0, 0}}, 2, OP_B2},
        {{{0, 0, 1}, {1, 1, 0}, {2, 0, 2}, {1, 0, 1}}, {{OP_A, OP_C}, {OP_A, OP_B2}, {OP_A, OP_B1}, {0, 0}}, 3, OP_A},
        {{{0, 0, 1}, {0, 1, 0}, {0, 2, 2}, {0, 3, 0}}, {{OP_B2, OP_B1}, {OP_B1, OP_A}, {OP_A, OP_C}, {0, 0}}, 3, OP_B2},
        {{{0, 0, 1}, {0, 1, 2}, {0, 2, 0}, {1, 2, 0}}, {{OP_B2, OP_B1}, {OP_B1, OP_A}, {OP_B2, OP_A}, {OP_A, OP_C}}, 4, OP_B1},
        {{{0, 0, 1}, {0, 1, 0}, {1, 0, 2}, {1, 1, 0}}, {{OP_A, OP_C}, {OP_B2, OP_B1}, {OP_A, OP_B1}, {OP_B2, OP_C}}, 4, OP_A},
        {{{0, 0, 1}, {0, 1, 1}, {1, 0, 2}, {1, 1, 2}}, {{OP_A, OP_C}, {OP_B2, OP_B1}, {0, 0}, {0, 0}}, 2, OP_A},
        {{{0, 0, 1}, {0, 1, 0}, {2, 0, 2}, {1, 0, 1}}, {{OP_A, OP_C}, {0, 0}, {0, 0}, {0, 0}}, 1, OP_B1},
    };
    return t[a < 0 ? 0 : a >= kAlgos ? kAlgos - 1 : a];
}
inline const char* opName(int o) { static const char* t[4] = {"C", "A", "B1", "B2"}; return t[o & 3]; }

}  // namespace sfm
