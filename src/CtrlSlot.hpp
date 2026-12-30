// Which module has the controllers, when several Seq* modules of a patch share the same grid
// (Launchpad Mini MK1, channel 1) and 16-knob controller (LaunchControl mk1).
//   - each module has a slot 1..8 = the factory template 1..8 of the knob controller, which sends
//     the same numbers on channels 9..16; slot 1 (channel 9) is the default;
//   - the slot in use is that of the template: announced by a SysEx when the template changes,
//     else known from the first knob, pad or arrow used. User templates (0..7) change nothing;
//   - the grid has a single channel: it belongs to the slot in use.
// Every module hears both controllers and works this out by itself: nothing is exchanged, except
// when a module takes the controllers from its menu (Take: all the modules of the plugin).
// Used by SeqFM, SeqTwine, SeqSampler and SeqTracker. No Rack dependency.
#pragma once
#include <atomic>
#include <cstdint>

namespace ctrlslot {

constexpr int kSlots = 8, kFirstChannel = 8;    // slot 1 = MIDI channel 9
constexpr float kTakeDelay = 0.02f;             // LEDs sent this long after getting the grid: the
                                                // module that had it has stopped sending by then

// slot asked from a menu: (number of requests << 3) | slot. Template: one definition, C++11.
template <int N>
struct TakeT { static std::atomic<uint32_t> last; };
template <int N>
std::atomic<uint32_t> TakeT<N>::last{0};
typedef TakeT<0> Take;

// knob 0..15 of a CC number, -1
inline int knobOf(int cc) { return cc >= 21 && cc <= 28 ? cc - 21 : cc >= 41 && cc <= 48 ? 8 + cc - 41 : -1; }

struct Focus {
    int slot = 0;               // of this module, 0..7
    int active = 0;             // slot in use
    bool shared = false;        // another slot was used: worth showing on the screen
    int matched = 0;            // bytes of the template SysEx received
    uint32_t seen = Take::last.load();

    bool here() const { return active == slot; }
    bool shown() const { return shared || slot > 0; }
    uint8_t channel() const { return (uint8_t)(kFirstChannel + slot); }
    void use(int s) {
        active = s;
        if (s != slot) shared = true;
    }

    // channel message: a control of the knob controller used on another template (the releases
    // are ignored: a pad can be released after the template has changed)
    void message(uint8_t s, uint8_t d1, uint8_t d2) {
        const int type = s & 0xF0, ch = s & 0x0F;
        if (ch < kFirstChannel) return;
        const bool pad = type == 0x90 && d2 > 0 && ((d1 >= 9 && d1 <= 12) || (d1 >= 25 && d1 <= 28));
        const bool arrow = type == 0xB0 && d2 > 0 && d1 >= 114 && d1 <= 117;
        if (pad || arrow || (type == 0xB0 && knobOf(d1) >= 0)) use(ch - kFirstChannel);
    }
    // SysEx, byte by byte (the MetaModule gets it in packets of 3): F0 00 20 29 02 0A 77 template F7
    void sysex(uint8_t b) {
        static const uint8_t head[7] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x0A, 0x77};
        if (b >= 0xF8) return;                  // clock and the like may come in between
        if (matched == 7) {
            matched = 0;
            if (b >= kFirstChannel && b < kFirstChannel + kSlots) use(b - kFirstChannel);
        } else if (b == head[matched]) matched++;
        else matched = b == 0xF0 ? 1 : 0;
    }
    // this module takes the controllers; the others see it at their next poll()
    void take() {
        const uint32_t n = Take::last.load() >> 3;
        seen = ((n + 1) << 3) | (uint32_t)slot;
        Take::last.store(seen);
        use(slot);
    }
    void poll() {
        const uint32_t t = Take::last.load(std::memory_order_relaxed);
        if (t == seen) return;
        seen = t;
        use((int)(t & 7));
    }
};

}  // namespace ctrlslot
