// Tape8Ui - what the screens and panels of Tape 8 and Tape 8 CV have in common. Included by their .cpp
// only: everything is local to each of them.
// License: GPL-3.0-or-later
#pragma once
#include "plugin.hpp"

namespace {

const NVGcolor TRACK_COLORS[] = {
    nvgRGB(0xd9, 0x77, 0x4a), nvgRGB(0xc9, 0xa3, 0x4a), nvgRGB(0x5f, 0x9f, 0xd0), nvgRGB(0x8f, 0x7f, 0xd0),
    nvgRGB(0x5f, 0xb5, 0x9a), nvgRGB(0xc9, 0x6a, 0x94), nvgRGB(0x7f, 0xa3, 0x5a), nvgRGB(0x9a, 0x9e, 0xa8)};
const char* const COLOR_NAMES[] = {"Orange", "Yellow", "Blue", "Violet", "Teal", "Pink", "Green", "Grey"};
const int COLORS = 8;
enum SnapMode { SNAP_4BARS, SNAP_BAR, SNAP_BEAT, SNAP_16TH, SNAP_OFF, SNAPS };
const char* const SNAP_NAMES[] = {"4 BARS", "BAR", "BEAT", "1/16", "OFF"};

struct Pen {
	NVGcontext* vg;
	int font = -1;

	explicit Pen(NVGcontext* v) : vg(v) {
		std::shared_ptr<window::Font> f = APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
		if (f)
			font = f->handle;
	}
	void rect(float x, float y, float w, float h, NVGcolor c, float r = 0.f) {
		nvgBeginPath(vg);
		if (r > 0.f)
			nvgRoundedRect(vg, x, y, w, h, r);
		else
			nvgRect(vg, x, y, w, h);
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	void frame(float x, float y, float w, float h, NVGcolor c, float sw, float r = 0.f) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x, y, w, h, r);
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, sw);
		nvgStroke(vg);
	}
	void text(float x, float y, float size, NVGcolor c, const std::string& s, int align = NVG_ALIGN_LEFT) {
		if (font < 0)
			return;
		nvgFontFaceId(vg, font);
		nvgFontSize(vg, size);
		nvgFillColor(vg, c);
		nvgTextAlign(vg, align | NVG_ALIGN_BASELINE);
		nvgText(vg, x, y, s.c_str(), NULL);
	}
};

const NVGcolor WHITE = nvgRGB(0xf0, 0xf0, 0xf2), GREY = nvgRGB(0x8a, 0x8e, 0x9a), DIM = nvgRGB(0x5a, 0x5e, 0x68);
const NVGcolor ORANGE = nvgRGB(0xff, 0x7a, 0x2f), RED = nvgRGB(0xff, 0x4a, 0x3a), GREEN = nvgRGB(0x4a, 0xd6, 0x6d);
const NVGcolor YELLOW = nvgRGB(0xff, 0xd2, 0x3a), SCREEN = nvgRGB(0x0b, 0x0c, 0x0e), STRIP = nvgRGB(0x16, 0x18, 0x1d);

// R, M or S: the letter in its colour, the whole button when it is on
inline void drawLetter(NVGcontext* vg, Vec size, const char* letter, NVGcolor color, float on) {
	Pen p(vg);
	p.rect(0, 0, size.x, size.y, nvgLerpRGBA(nvgRGB(0x24, 0x26, 0x2d), color, on), 2.4f);
	p.frame(0.5f, 0.5f, size.x - 1.f, size.y - 1.f, nvgLerpRGBA(nvgRGB(0x4a, 0x4e, 0x59), color, on), 0.9f, 2.4f);
	std::shared_ptr<window::Font> f = APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
	if (!f)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, 12.f);
	nvgTextLetterSpacing(vg, 0.f);
	nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	nvgFillColor(vg, on > 0.5f ? nvgRGB(0x15, 0x16, 0x1a) : color);
	nvgText(vg, size.x * 0.5f, size.y * 0.5f + 0.6f, letter, NULL);
}
// Button that shows curves. Dim: there is none. Bright outline: at least one. Filled: shown.
inline void drawCurveButton(NVGcontext* vg, Vec size, NVGcolor color, bool any, bool on) {
	Pen p(vg);
	const NVGcolor edge = any || on ? color : nvgLerpRGBA(SCREEN, color, 0.45f), ink = on ? SCREEN : edge;
	const float w = size.x, h = size.y;
	p.rect(0, 0, w, h, on ? color : SCREEN, 2.5f);
	p.frame(0.4f, 0.4f, w - 0.8f, h - 0.8f, edge, any ? 1.1f : 0.8f, 2.5f);
	nvgBeginPath(vg);
	nvgMoveTo(vg, w * 0.18f, h * 0.70f);
	nvgLineTo(vg, w * 0.42f, h * 0.32f);
	nvgLineTo(vg, w * 0.62f, h * 0.62f);
	nvgLineTo(vg, w * 0.82f, h * 0.30f);
	nvgStrokeColor(vg, ink);
	nvgStrokeWidth(vg, any || on ? 1.4f : 1.1f);
	nvgStroke(vg);
}

struct Tape8Knob : app::SvgKnob {
	Tape8Knob() {
		minAngle = -0.83f * (float)M_PI;
		maxAngle = 0.83f * (float)M_PI;
	}
	void look(const char* name) {
		setSvg(window::Svg::load(asset::plugin(pluginInstance, std::string("res/Tape8_knob_") + name + ".svg")));
		shadow->opacity = 0.f;
	}
};

struct Tape8Port : app::SvgPort {
	Tape8Port() {
		setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/Tape8_jack.svg")));
		shadow->opacity = 0.f;
	}
};

}  // namespace
