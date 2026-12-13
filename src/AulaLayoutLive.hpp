// Genere par scripts/make_panel_live.py - ne pas editer a la main.
#pragma once

namespace aula_live_panel {
struct P { float x, y; };
constexpr P MODE_KNOB{25.40f, 23.00f};
constexpr P MODE_LED[4] = {{17.00f, 25.30f}, {17.00f, 20.70f}, {33.80f, 20.70f}, {33.80f, 25.30f}};
constexpr P KNOB_MIX{13.00f, 43.00f};
constexpr P KNOB_DECAY{37.80f, 43.00f};
constexpr P KNOB_SIZE{13.00f, 60.50f};
constexpr P KNOB_PREDELAY{37.80f, 60.50f};
constexpr P COLOR_KNOB{19.00f, 78.50f};
constexpr P FREEZE_BTN{41.50f, 78.50f};
constexpr P CV_DECAY{7.00f, 98.00f};
constexpr P CV_SIZE{19.25f, 98.00f};
constexpr P CV_MIX{31.50f, 98.00f};
constexpr P CV_COLOR{43.80f, 98.00f};
constexpr P FREEZE_GATE{13.00f, 109.50f};
constexpr P CLEAR_TRIG{37.80f, 109.50f};
constexpr P CLEAR_LED{45.50f, 109.50f};
constexpr P IO_IN_L{7.00f, 121.50f};
constexpr P IO_IN_R{19.25f, 121.50f};
constexpr P IO_OUT_L{31.50f, 121.50f};
constexpr P IO_OUT_R{43.80f, 121.50f};
} // namespace aula_live_panel
