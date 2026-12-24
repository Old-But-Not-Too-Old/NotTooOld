// Factory sounds of SeqTwine: classic engines (synths, pads, drums) and FM 6-op patches of the
// Twine banks. Only the values that differ from the defaults (SeqTwineParams.hpp) are listed, as
// parameter indexes:
//   OCT 0..4 = -2..+2; SND in classic mode = 4 x engine (bank 12: 7 engines, see twineSoundValue);
//   times: fmTimeIndex (10 ms 22, 50 ms 43, 0.1 s 52, 0.2 s 61, 0.5 s 73, 1 s 82, 2 s 92, 5 s 104);
//   cutoff: 200 Hz 42, 500 Hz 59, 1 kHz 72, 2 kHz 85, 4 kHz 98; bipolar values: 64 = 0;
//   LFO destinations: FREQ 1, FINE 2, HARM 3, TIMB 4, MORP 5, AUX 6, SND 7, CUT 8, RES 9, FENV 10,
//   DRIV 11, PAN 12, VOL 13.
// Engines of the classic banks: twine/src/twine_engines.cpp; FM patches: twine/src/generated_syx_banks.cpp.
#pragma once
#include "SeqTwinePool.hpp"

namespace stw {

struct FactoryValue { int8_t p; uint8_t v; };
struct FactorySound { const char* name; FactoryValue val[24]; };   // ends with p = -1

constexpr int kFactorySounds = 26;
inline const FactorySound& factorySound(int i) {
    static const FactorySound t[kFactorySounds] = {
        // ---- classic engines: synths
        {"VA BASS", {{P_BANK, 0}, {P_TSND, 0}, {P_OCT, 0}, {P_HARM, 0}, {P_TIMB, 40}, {P_MORP, 100},
                     {P_CUT, 50}, {P_RES, 40}, {P_FENV, 104}, {P_FDEC, 55}, {P_DRIV, 20},
                     {P_DEC, 61}, {P_SUS, 60}, {P_REL, 40}, {-1, 0}}},
        {"ACID LINE", {{P_BANK, 11}, {P_TSND, 23}, {P_OCT, 1}, {P_DEC, 73}, {P_SUS, 100}, {P_REL, 40},
                       {P_GLID, 49}, {-1, 0}}},
        {"DUAL LEAD", {{P_BANK, 0}, {P_TSND, 4}, {P_HARM, 30}, {P_ATK, 6}, {P_SUS, 110}, {P_GLID, 46},
                       {P_L1SPD, 80}, {P_L1DEST, 2}, {P_L1DEPT, 70}, {P_L1MODE, 1}, {P_L1FADE, 82}, {-1, 0}}},
        {"WAVE PAD", {{P_BANK, 0}, {P_TSND, 28}, {P_ATK, 85}, {P_DEC, 92}, {P_SUS, 110}, {P_REL, 97},
                      {P_CUT, 90}, {P_L1SPD, 40}, {P_L1DEST, 5}, {P_L1DEPT, 84},
                      {P_L2SPD, 30}, {P_L2DEST, 4}, {P_L2DEPT, 80}, {P_VOL, 90}, {-1, 0}}},
        {"CHORDS", {{P_BANK, 1}, {P_TSND, 0}, {P_ATK, 52}, {P_SUS, 100}, {P_REL, 82}, {P_CUT, 85},
                    {P_VOL, 85}, {-1, 0}}},
        {"SUPERSAW", {{P_BANK, 11}, {P_TSND, 28}, {P_ATK, 31}, {P_SUS, 110}, {P_REL, 82}, {P_CUT, 98},
                      {P_RES, 20}, {P_VOL, 85}, {-1, 0}}},
        {"STRING MACHINE", {{P_BANK, 2}, {P_TSND, 28}, {P_ATK, 67}, {P_SUS, 110}, {P_REL, 92}, {P_CUT, 92},
                            {P_VOL, 90}, {-1, 0}}},
        {"BRASS", {{P_BANK, 10}, {P_TSND, 8}, {P_ATK, 43}, {P_SUS, 110}, {P_REL, 61}, {-1, 0}}},
        {"BOWED", {{P_BANK, 8}, {P_TSND, 20}, {P_ATK, 61}, {P_SUS, 127}, {P_REL, 82}, {-1, 0}}},
        {"CHIPTUNE", {{P_BANK, 3}, {P_TSND, 0}, {P_DEC, 61}, {P_SUS, 80}, {P_VOL, 80}, {-1, 0}}},
        {"SPEECH", {{P_BANK, 1}, {P_TSND, 4}, {P_DEC, 82}, {P_SUS, 127}, {-1, 0}}},
        // ---- classic engines: struck and plucked
        {"STRING PLUCK", {{P_BANK, 1}, {P_TSND, 28}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82}, {-1, 0}}},
        {"MODAL BELL", {{P_BANK, 2}, {P_TSND, 0}, {P_OCT, 3}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 92}, {-1, 0}}},
        // ---- classic engines: drums
        {"ANALOG KICK", {{P_BANK, 2}, {P_TSND, 4}, {P_OCT, 0}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82},
                         {P_VOL, 110}, {-1, 0}}},
        {"ANALOG SNARE", {{P_BANK, 2}, {P_TSND, 8}, {P_OCT, 1}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82}, {-1, 0}}},
        {"ANALOG HAT", {{P_BANK, 2}, {P_TSND, 12}, {P_OCT, 3}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82},
                        {P_VOL, 85}, {-1, 0}}},
        {"CLAP", {{P_BANK, 10}, {P_TSND, 28}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82}, {-1, 0}}},
        {"PERCUSSION", {{P_BANK, 11}, {P_TSND, 0}, {P_DEC, 92}, {P_SUS, 127}, {P_REL, 82}, {-1, 0}}},
        // ---- classic engines: textures and drones
        {"GRAIN CLOUD", {{P_BANK, 6}, {P_TSND, 0}, {P_ATK, 92}, {P_SUS, 127}, {P_REL, 104},
                         {P_L1SPD, 30}, {P_L1DEST, 4}, {P_L1DEPT, 84}, {P_VOL, 90}, {-1, 0}}},
        {"NOISE SWEEP", {{P_BANK, 1}, {P_TSND, 20}, {P_ATK, 82}, {P_SUS, 127}, {P_REL, 97},
                         {P_L1SPD, 20}, {P_L1DEST, 4}, {P_L1DEPT, 104}, {P_VOL, 85}, {-1, 0}}},
        {"HARMONIC DRONE", {{P_BANK, 0}, {P_TSND, 24}, {P_ATK, 92}, {P_SUS, 127}, {P_REL, 104},
                            {P_L1SPD, 20}, {P_L1DEST, 3}, {P_L1DEPT, 88},
                            {P_L2SPD, 12}, {P_L2DEST, 5}, {P_L2DEPT, 80},
                            {P_L3SPD, 30}, {P_L3DEST, 12}, {P_L3DEPT, 84}, {P_VOL, 90}, {-1, 0}}},
        // ---- FM 6-op patches (the DX7 envelopes do the shape: SUS 127)
        {"FM E-PIANO", {{P_MODE, 1}, {P_BANK, 7}, {P_TSND, 3}, {P_HARM, 20}, {P_DEC, 92}, {P_SUS, 127},
                        {P_REL, 82}, {-1, 0}}},
        {"FM BASS", {{P_MODE, 1}, {P_BANK, 5}, {P_TSND, 6}, {P_OCT, 1}, {P_HARM, 0}, {P_DEC, 92},
                     {P_SUS, 127}, {P_REL, 52}, {-1, 0}}},
        {"FM BELL", {{P_MODE, 1}, {P_BANK, 5}, {P_TSND, 28}, {P_HARM, 20}, {P_DEC, 92}, {P_SUS, 127},
                     {P_REL, 92}, {P_VOL, 90}, {-1, 0}}},
        {"FM STRINGS", {{P_MODE, 1}, {P_BANK, 5}, {P_TSND, 23}, {P_HARM, 30}, {P_SUS, 127}, {P_REL, 92},
                        {P_VOL, 90}, {-1, 0}}},
        {"FM BRASS", {{P_MODE, 1}, {P_BANK, 6}, {P_TSND, 5}, {P_HARM, 20}, {P_SUS, 127}, {P_REL, 61}, {-1, 0}}},
    };
    return t[i < 0 ? 0 : i >= kFactorySounds ? kFactorySounds - 1 : i];
}

// the factory sounds in slots 1, 2, ... (the other slots empty)
inline void loadFactoryPool(SoundPool& pool) {
    pool.clear();
    for (int i = 0; i < kFactorySounds && i < kSlots; i++) {
        const FactorySound& f = factorySound(i);
        uint8_t v[kLockables];
        Sound::defaults(v);
        for (const FactoryValue* x = f.val; x->p >= 0; x++)
            if (isLockable(x->p)) v[li(x->p)] = (uint8_t)clampValue(x->p, x->v);
        pool.store(i, v, f.name);
    }
}

}  // namespace stw
