// SeqTwine sound pool: 128 slots, each one a sound (the 58 lockable values of a track: TWIN,
// FLTR, AMP, LFO) and a name. A track loads a sound (its parameters become the sound's), saves its
// own sound to a slot, or plays a slot on one step (sound lock: lock of POOL). The pool is saved in
// the patch and in pool files (SeqTwine.cpp, JSON); factory sounds: SeqTwineFactory.hpp.
// Only the audio thread changes the pool; the UI thread prepares a whole pool and hands it over
// (SeqTwine.cpp). No Rack dependency (tests/SeqTwine_test.cpp). Spec: docs/Specs/SeqTwine_Specs.md section 5.
#pragma once
#include "SeqTwineParams.hpp"
#include <cstdio>
#include <cstring>

namespace stw {

constexpr int kNameLen = 16;

struct Sound {
    bool used = false;
    char name[kNameLen + 1] = {};
    uint8_t v[kLockables];
    Sound() { defaults(v); }
    // the default sound (values of def())
    static void defaults(uint8_t* x) {
        for (int i = 0; i < kLockables; i++) x[i] = (uint8_t)def(kFirstLockable + i).def;
    }
    void setName(const char* s) {
        std::snprintf(name, sizeof(name), "%s", s ? s : "");
        for (char* c = name; *c; c++)   // the screen font: upper case, printable
            if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
            else if (*c < 32 || *c > 126) *c = '?';
    }
};

struct SoundPool {
    Sound slot[kSlots];

    // slot s1 = 1..128 (0 = none), nullptr if empty
    const Sound* get(int s1) const {
        if (s1 < 1 || s1 > kSlots || !slot[s1 - 1].used) return nullptr;
        return &slot[s1 - 1];
    }
    const uint8_t* values(int s1) const { const Sound* s = get(s1); return s ? s->v : nullptr; }
    void store(int i, const uint8_t* v, const char* name) {
        if (i < 0 || i >= kSlots) return;
        Sound& s = slot[i];
        std::memcpy(s.v, v, kLockables);
        s.v[li(P_SND)] = 0;
        for (int k = 0; k < kLockables; k++) s.v[k] = (uint8_t)clampValue(kFirstLockable + k, s.v[k]);
        s.setName(name);
        s.used = true;
    }
    void remove(int i) { if (i >= 0 && i < kSlots) slot[i] = Sound(); }
    void clear() { for (int i = 0; i < kSlots; i++) slot[i] = Sound(); }
    int count() const { int n = 0; for (int i = 0; i < kSlots; i++) n += slot[i].used; return n; }
    int firstFree() const { for (int i = 0; i < kSlots; i++) if (!slot[i].used) return i; return -1; }
    // the track values tp equal the sound of slot s1 (SND apart): not modified since loaded
    bool same(int s1, const uint8_t* tp) const {
        const Sound* s = get(s1);
        if (!s) return false;
        for (int k = 0; k < kLockables; k++)
            if (k != li(P_SND) && s->v[k] != tp[k]) return false;
        return true;
    }
};

}  // namespace stw
