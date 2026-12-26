// LiveDesk - driver of the Novation Launch Control XL (first generation), factory template 1:
// MIDI messages -> controls, colours -> LED messages. Knows nothing about the desk: another
// controller = another file like this one.
//   - factory template 1 sends on MIDI channel 9: knobs CC 13-20 / 29-36 / 49-56, faders CC 77-84,
//     channel buttons notes 41-44 57-60 (top) and 73-76 89-92 (bottom), DEVICE MUTE SOLO RECORD ARM
//     notes 105-108, arrows CC 104-107 (up, down, left, right). To be confirmed on the hardware
//     (step 0 of the spec): the MIDI monitor of the module shows any message not recognised.
//   - SysEx (Novation programmer's guide): LEDs F0 00 20 29 02 11 78 template (index value)... F7,
//     template F0 00 20 29 02 11 77 template F7 (both ways)
// No Rack dependency (tests/LiveDesk_test.cpp). Spec: docs/Specs/LiveDesk_Specs.md section 4.
#pragma once
#include <cstdint>
#include <cstring>

namespace ldk {
namespace xl {

constexpr int kTemplate = 8;      // factory template 1
constexpr int kChannel = 8;       // MIDI channel 9
constexpr int kLeds = 48;
// LED indices of the SysEx protocol: 24 knobs, then the buttons
constexpr int LED_KNOB = 0, LED_TOP = 24, LED_BOTTOM = 32, LED_MODE = 40, LED_ARROW = 44;
enum { AR_UP, AR_DOWN, AR_LEFT, AR_RIGHT };
enum { MB_DEVICE, MB_MUTE, MB_SOLO, MB_RECORD };

constexpr uint8_t colour(int green, int red) { return (uint8_t)(16 * green + red + 12); }
constexpr uint8_t L_OFF = colour(0, 0), L_RED_LOW = colour(0, 1), L_RED = colour(0, 3), L_GREEN_LOW = colour(1, 0),
                  L_GREEN = colour(3, 0), L_AMBER_LOW = colour(1, 1), L_AMBER = colour(3, 3);
constexpr uint8_t L_ON = L_AMBER;   // single-colour LEDs (modes, arrows)

struct Event {
    enum Type { NONE, KNOB, FADER, TOP, BOTTOM, MODE, ARROW, TEMPLATE };
    Type type;
    int index;      // knob 0-23 (row by row), fader / button 0-7, mode / arrow 0-3
    int value;      // CC 0-127; buttons: 1 pressed, 0 released; TEMPLATE: number 0-15
};

inline Event decode(uint8_t status, uint8_t d1, uint8_t d2) {
    const Event none = {Event::NONE, 0, 0};
    if ((status & 0x0F) != kChannel) return none;
    const int type = status & 0xF0;
    if (type == 0xB0) {
        if (d1 >= 13 && d1 <= 20) return {Event::KNOB, d1 - 13, d2};
        if (d1 >= 29 && d1 <= 36) return {Event::KNOB, 8 + d1 - 29, d2};
        if (d1 >= 49 && d1 <= 56) return {Event::KNOB, 16 + d1 - 49, d2};
        if (d1 >= 77 && d1 <= 84) return {Event::FADER, d1 - 77, d2};
        if (d1 >= 104 && d1 <= 107) return {Event::ARROW, d1 - 104, d2 > 0};
        return none;
    }
    if (type != 0x90 && type != 0x80) return none;
    const int on = type == 0x90 && d2 > 0;
    if (d1 >= 41 && d1 <= 44) return {Event::TOP, d1 - 41, on};
    if (d1 >= 57 && d1 <= 60) return {Event::TOP, 4 + d1 - 57, on};
    if (d1 >= 73 && d1 <= 76) return {Event::BOTTOM, d1 - 73, on};
    if (d1 >= 89 && d1 <= 92) return {Event::BOTTOM, 4 + d1 - 89, on};
    if (d1 >= 105 && d1 <= 108) return {Event::MODE, d1 - 105, on};
    return none;
}

// SysEx received in one message (Rack) or in packets of three bytes (MetaModule)
struct SysexIn {
    uint8_t b[16];
    int n = 0;
    bool open = false;
    // returns the template number when a "template changed" message is complete, else -1
    int feed(const uint8_t* d, int len) {
        int r = -1;
        for (int i = 0; i < len; i++) {
            const uint8_t x = d[i];
            if (x == 0xF0) { open = true; n = 0; continue; }
            if (!open) continue;
            if (x == 0xF7) {
                static const uint8_t head[6] = {0x00, 0x20, 0x29, 0x02, 0x11, 0x77};
                if (n == 7 && std::memcmp(b, head, 6) == 0) r = b[6];
                open = false;
            } else if (x >= 0x80) {
                open = false;            // interrupted by another message
            } else if (n < (int)sizeof(b)) {
                b[n++] = x;
            }
        }
        return r;
    }
};

// One outgoing message
constexpr int kLedsPerMessage = 16;
struct Out {
    uint8_t n = 0;
    uint8_t b[9 + 2 * kLedsPerMessage] = {};
};
inline Out templateMessage() {
    static const uint8_t sx[9] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x11, 0x77, kTemplate, 0xF7};
    Out o;
    o.n = 9;
    std::memcpy(o.b, sx, 9);
    return o;
}
inline Out darkMessage() {               // every LED off
    Out o;
    o.n = 3;
    o.b[0] = 0xB0 | kChannel;
    return o;
}

// Wanted colours and what the controller shows: only the differences are sent, sixteen LEDs per
// message. In the background the whole surface is sent again little by little, so that a controller
// plugged in late (or plugged in again) lights up by itself.
struct Leds {
    uint8_t want[kLeds];
    uint8_t sent[kLeds];                 // 0xFF: unknown
    int refreshAt = 0;
    Leds() { std::memset(want, L_OFF, sizeof(want)); invalidate(); }
    void invalidate() { std::memset(sent, 0xFF, sizeof(sent)); }
    void refreshSome() {
        for (int i = 0; i < kLedsPerMessage; i++) sent[refreshAt + i] = 0xFF;
        refreshAt = (refreshAt + kLedsPerMessage) % kLeds;
    }
    bool next(Out& o) {
        static const uint8_t head[8] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x11, 0x78, kTemplate};
        int k = 8, count = 0;
        for (int i = 0; i < kLeds && count < kLedsPerMessage; i++) {
            if (want[i] == sent[i]) continue;
            o.b[k++] = (uint8_t)i;
            o.b[k++] = want[i];
            sent[i] = want[i];
            count++;
        }
        if (!count) return false;
        std::memcpy(o.b, head, 8);
        o.b[k++] = 0xF7;
        o.n = (uint8_t)k;
        return true;
    }
};

}  // namespace xl
}  // namespace ldk
