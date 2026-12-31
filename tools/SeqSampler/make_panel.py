#!/usr/bin/env python3
"""SeqSampler panel generator: res/SeqSampler.svg + res/SeqSampler.png (MetaModule) + src/SeqSamplerLayout.hpp.

V3 (docs/Specs/SeqSampler_Specs.md section 8): screen, PLAY button, BPM and VOLUME knobs,
RUN input, CLOCK / RESET / RUN outputs, main outputs, eight track outputs, sampling inputs
IN L / IN R, MIDI LEDs (top right). Texts outside the screen are large (V3), the title unchanged.
Same visual style as GridTrig. Text is converted to outlines by Inkscape.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/SeqSampler/make_panel.py              # writes the three files
    python3 tools/SeqSampler/make_panel.py --preview P  # also writes a preview PNG with
                                                        # component placeholders to P

The screen is drawn on a virtual 240 x 140 canvas (MetaModule screen pixels):
DISPLAY_SIZE keeps that ratio.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 28
W = round(HP * 5.08, 2)  # 142.24 mm
H = 128.5
PNG_HEIGHT = 240

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
CANVAS_W, CANVAS_H = 240.0, 140.0
DISP_W = 120.0
DISP_H = round(DISP_W * CANVAS_H / CANVAS_W, 3)
DISP_X = (W - DISP_W) / 2
DISP_Y = 12.5
ZONE_TOP = DISP_Y + DISP_H + 2.4
ROW_A = ZONE_TOP + 11.2
ROW_B = ROW_A + 20.2
SMALL = 2.5      # labels
CAPTION = 2.2    # captions under the boxes


def fmt(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


elems, ov, pos = [], [], {}


def text(s, x, y, size=2.3, color=WHITE, weight="600", anchor="middle", spacing=0.06):
    elems.append(
        '<text x="%s" y="%s" font-family="%s" font-weight="%s" font-size="%s" letter-spacing="%s" '
        'text-anchor="%s" fill="%s">%s</text>'
        % (fmt(x), fmt(y), FONT, weight, fmt(size), fmt(spacing * size), anchor, color, s))


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def comp(kind, ident, x, y, r):
    pos[ident] = (x, y)
    ov.append((kind, x, y, r))


def jack(ident, label, x, y, color=WHITE):
    text(label, x, y - 5.6, size=SMALL, color=color, weight="bold" if color == ORANGE else "600", spacing=0.02)
    comp("jack", ident, x, y, 4.2)


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("SEQSAMPLER", W / 2, 7.2, size=4.0, color=ORANGE, weight="bold", spacing=0.08)
text("8-TRACK SAMPLE GROOVEBOX", W / 2, 10.7, size=2.2, color=GREY, weight="normal", spacing=0.03)

# MIDI activity LEDs, top right
text("MIDI", 115.0, 5.6, size=CAPTION, color=GREY, weight="normal", anchor="end")
comp("led", "LED_GRID", 122.0, 4.6, 1.2)
comp("led", "LED_KNOBS", 133.0, 4.6, 1.2)
text("GRID", 122.0, 9.2, size=CAPTION, color=GREY, weight="normal")
text("KNOBS", 133.0, 9.2, size=CAPTION, color=GREY, weight="normal")

# screen frame (the screen itself is drawn by the module)
rect(DISP_X - 1.0, DISP_Y - 1.0, DISP_W + 2.0, DISP_H + 2.0, OUTBOX, rx=1.5, stroke=GREY)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

rect(1.5, ZONE_TOP, W - 3.0, H - ZONE_TOP - 1.5, ZONE)

# row A: transport, tempo, volume | clock inputs | clock outputs | main outputs
text("PLAY", 7.6, ROW_A - 6.4, size=SMALL)
comp("button", "PLAY", 7.6, ROW_A, 3.0)
text("BPM", 18.4, ROW_A - 6.4, size=SMALL)
comp("knob", "BPM", 18.4, ROW_A, 4.0)
text("VOLUME", 31.0, ROW_A - 6.4, size=SMALL)
comp("knob", "VOLUME", 31.0, ROW_A, 4.0)
IX = [43.6, 53.0, 62.4, 71.8]
rect(IX[0] - 5.2, ROW_A - 9.8, IX[3] - IX[0] + 10.4, 19.2, OUTBOX, stroke=GREY)
for x, lab, ident in zip(IX, ("CLK", "RST", "RUN", "PAT"), ("CLOCK_IN", "RESET_IN", "RUN_IN", "PATTERN_IN")):
    jack(ident, lab, x, ROW_A)
text("IN", (IX[0] + IX[3]) / 2, ROW_A + 7.8, size=CAPTION, color=GREY, weight="normal")

CX = [83.2, 92.4, 101.6]
rect(CX[0] - 5.0, ROW_A - 9.8, CX[2] - CX[0] + 10.0, 19.2, OUTBOX, stroke=ORANGE)
for x, lab, ident in zip(CX, ("CLK", "RST", "RUN"), ("CLOCK_OUT", "RESET_OUT", "RUN_OUT")):
    jack(ident, lab, x, ROW_A, ORANGE)
text("OUT", (CX[0] + CX[2]) / 2, ROW_A + 7.8, size=CAPTION, color=GREY, weight="normal")

MX = [112.8, 122.0]
rect(MX[0] - 5.0, ROW_A - 9.8, MX[1] - MX[0] + 10.0, 19.2, OUTBOX, stroke=ORANGE)
for x, lab, ident in zip(MX, ("L", "R"), ("MAIN_L", "MAIN_R")):
    jack(ident, lab, x, ROW_A, ORANGE)
text("MAIN", (MX[0] + MX[1]) / 2, ROW_A + 7.8, size=CAPTION, color=GREY, weight="normal")
comp("led", "LED_PLAY", 7.6, ROW_A + 6.2, 0.9)

# MULTI: VCV Rack only (16 channels), so left out of the MetaModule image
n0 = len(elems)
rect(134.2 - 6.0, ROW_A - 9.8, 2 * 6.0, 19.2, OUTBOX, stroke=ORANGE)
jack("MULTI", "MULTI", 134.2, ROW_A, ORANGE)
text("8 TRACKS", 134.2, ROW_A + 7.8, size=CAPTION, color=GREY, weight="normal")
rack_only = range(n0, len(elems))

# row B: individual outputs A-H, sampling inputs
TX = [10.0 + 12.0 * i for i in range(8)]
rect(TX[0] - 6.4, ROW_B - 9.8, TX[7] - TX[0] + 12.8, 19.2, OUTBOX, stroke=ORANGE)
for i, x in enumerate(TX):
    jack("OUT_" + "ABCDEFGH"[i], "ABCDEFGH"[i], x, ROW_B, ORANGE)
text("TRACK OUTPUTS (MONO, LEAVE THE MIX)", (TX[0] + TX[7]) / 2, ROW_B + 7.8, size=CAPTION, color=GREY, weight="normal")
SX = [117.0, 129.0]
rect(SX[0] - 6.4, ROW_B - 9.8, SX[1] - SX[0] + 12.8, 19.2, OUTBOX, stroke=GREY)
for x, lab, ident in zip(SX, ("L", "R"), ("IN_L", "IN_R")):
    jack(ident, lab, x, ROW_B)
text("SAMPLING IN", (SX[0] + SX[1]) / 2, ROW_B + 7.8, size=CAPTION, color=GREY, weight="normal")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = ['<rect x="%s" y="%s" width="%s" height="%s" fill="#000"/>'
           % (fmt(DISP_X), fmt(DISP_Y), fmt(DISP_W), fmt(DISP_H))]
    for kind, x, y, r in ov:
        if kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3c8"/>' % (fmt(x), fmt(y), fmt(r)))
        elif kind == "knob":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#333" stroke="#999" stroke-width="0.3"/>' % (fmt(x), fmt(y), fmt(r)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#555"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "SeqSampler.svg")
    png_out = os.path.join(ROOT, "res", "SeqSampler.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "seqsampler_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        mm_src = os.path.join(tmp, "seqsampler_mm.svg")
        with open(mm_src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(e for i, e in enumerate(elems) if i not in rack_only) + "\n</svg>\n")
        inkscape(mm_src, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/SeqSampler/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/SeqSampler.svg, %g HP)." % HP,
             "// DISPLAY is the top-left corner of the screen, DISPLAY_SIZE its width / height",
             "// (virtual canvas %g x %g)." % (CANVAS_W, CANVAS_H),
             "#pragma once", "", "namespace seqsampler_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace seqsampler_layout\n")
    with open(os.path.join(ROOT, "src", "SeqSamplerLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/SeqSampler.svg, res/SeqSampler.png (%g x %g mm, %d HP) and src/SeqSamplerLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
