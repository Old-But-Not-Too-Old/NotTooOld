// Genere par scripts/make_panel.py - ne pas editer a la main.
#pragma once

namespace aula_panel {
struct P { float x, y; };
constexpr P BIG_MIX{38.00f, 22.00f};
constexpr P BIG_DECAY{60.00f, 22.00f};
constexpr P BIG_SIZE{82.00f, 22.00f};
constexpr P BIG_PREDELAY{104.00f, 22.00f};
constexpr P SMALL_EARLY_SIZE{34.00f, 43.00f};
constexpr P SMALL_EARLY_LATE{50.00f, 43.00f};
constexpr P SMALL_DIFFUSION{66.00f, 43.00f};
constexpr P SMALL_MOD_RATE{82.00f, 43.00f};
constexpr P SMALL_MOD_DEPTH{98.00f, 43.00f};
constexpr P SMALL_WIDTH{114.00f, 43.00f};
constexpr P SMALL_LOW_CUT{34.00f, 61.00f};
constexpr P SMALL_HIGH_CUT{50.00f, 61.00f};
constexpr P SMALL_BASS_MULT{66.00f, 61.00f};
constexpr P SMALL_HIGH_DAMP{82.00f, 61.00f};
constexpr P SMALL_CROSSOVER{98.00f, 61.00f};
constexpr P MODE_KNOB{14.00f, 23.00f};
constexpr float MODE_LED_X = 5.50f, MODE_LED_Y0 = 31.00f, MODE_LED_DY = 4.60f;
constexpr P FREEZE_BTN{114.00f, 61.00f};
constexpr P CLEAR_BTN{14.00f, 66.00f};
constexpr P CLOCK_LED{115.80f, 22.00f};
// Attenuverteurs et jacks CV, dans l'ordre des parametres continus.
constexpr P CV_TRIM[15] = {{8.50f, 80.50f}, {23.50f, 80.50f}, {38.50f, 80.50f}, {53.50f, 80.50f}, {68.50f, 80.50f}, {83.50f, 80.50f}, {98.50f, 80.50f}, {113.50f, 80.50f}, {8.50f, 100.00f}, {23.50f, 100.00f}, {38.50f, 100.00f}, {53.50f, 100.00f}, {68.50f, 100.00f}, {83.50f, 100.00f}, {98.50f, 100.00f}};
constexpr P CV_JACK[15] = {{8.50f, 89.50f}, {23.50f, 89.50f}, {38.50f, 89.50f}, {53.50f, 89.50f}, {68.50f, 89.50f}, {83.50f, 89.50f}, {98.50f, 89.50f}, {113.50f, 89.50f}, {8.50f, 109.00f}, {23.50f, 109.00f}, {38.50f, 109.00f}, {53.50f, 109.00f}, {68.50f, 109.00f}, {83.50f, 109.00f}, {98.50f, 109.00f}};
constexpr P IO_IN_L{8.50f, 121.00f};
constexpr P IO_IN_R{23.50f, 121.00f};
constexpr P IO_MODE_CV{38.50f, 121.00f};
constexpr P IO_FREEZE_GATE{53.50f, 121.00f};
constexpr P IO_CLEAR_TRIG{68.50f, 121.00f};
constexpr P IO_CLOCK{83.50f, 121.00f};
constexpr P IO_OUT_L{98.50f, 121.00f};
constexpr P IO_OUT_R{113.50f, 121.00f};
} // namespace aula_panel
