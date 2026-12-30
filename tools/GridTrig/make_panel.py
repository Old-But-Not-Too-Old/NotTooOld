#!/usr/bin/env python3
"""GridTrig panel generator: res/GridTrig.svg + res/GridTrig.png (MetaModule) + src/GridTrigLayout.hpp.

Same visual style as PAN / TriLogic (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/GridTrig/make_panel.py              # writes the three files
    python3 tools/GridTrig/make_panel.py --preview P  # also writes a preview PNG with
                                                      # component placeholders to P

Layout: CLOCK / RESET inputs and the MIDI LED at the top, then the eight gate outputs
A-D (left column) and E-H (right column), each with its LED. Everything else is played
on the MIDI grid controller.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 6
W = round(HP * 5.08, 2)  # 30.48 mm
H = 128.5
PNG_HEIGHT = 240

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
MARGIN = 1.5
COL_X = [8.6, W - 8.6]
IN_TOP, IN_Y = 13.6, 25.2
MIDI_Y = 35.6
OUT_TOP = 41.0
OUT_Y = [55.0, 72.6, 90.2, 107.8]
LABEL, SMALL = 2.4, 1.9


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


def jack(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


def led(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("led", x, y, 0.9))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("GRIDTRIG", W / 2, 7.0, size=4.0, color=ORANGE, weight="bold", spacing=0.08)
text("8 x 64 TRIG SEQUENCER", W / 2, 10.4, size=1.7, color=GREY, weight="normal", spacing=0.03)

# inputs
rect(MARGIN, IN_TOP, W - 2 * MARGIN, MIDI_Y + 3.0 - IN_TOP, ZONE)
for x, lab, ident in zip(COL_X, ("CLOCK", "RESET"), ("CLOCK", "RESET")):
    text(lab, x, IN_Y - 5.6, size=SMALL, color=WHITE, spacing=0.03)
    jack(ident, x, IN_Y)
led("MIDI_LED", W / 2 - 3.6, MIDI_Y)
text("MIDI", W / 2 + 1.2, MIDI_Y + 0.75, size=SMALL, color=GREY, weight="normal", anchor="middle")

# outputs
rect(MARGIN, OUT_TOP, W - 2 * MARGIN, H - OUT_TOP - 1.5, ZONE)
rect(MARGIN + 0.8, OUT_TOP + 5.2, W - 2 * MARGIN - 1.6, H - OUT_TOP - 7.6, OUTBOX, stroke=ORANGE)
text("GATES", W / 2, OUT_TOP + 4.0, size=2.4, color=ORANGE, weight="bold", spacing=0.08)
for c, x in enumerate(COL_X):
    for r, y in enumerate(OUT_Y):
        k = c * 4 + r
        name = "ABCDEFGH"[k]
        text(name, x - 1.8, y - 5.4, size=LABEL, color=ORANGE, weight="bold", spacing=0.0)
        led("LED_" + name, x + 2.2, y - 6.2)
        jack("OUT_" + name, x, y)
text("0 / 10 V", W / 2, OUT_Y[-1] + 10.6, size=SMALL, color=GREY, weight="normal")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3c8"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "GridTrig.svg")
    png_out = os.path.join(ROOT, "res", "GridTrig.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "gridtrig_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/GridTrig/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/GridTrig.svg, %g HP)." % HP,
             "#pragma once", "", "namespace gridtrig_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace gridtrig_layout\n")
    with open(os.path.join(ROOT, "src", "GridTrigLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/GridTrig.svg, res/GridTrig.png (%g x %g mm, %d HP) and src/GridTrigLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
