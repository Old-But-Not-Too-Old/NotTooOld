#!/usr/bin/env python3
"""BassLines panel generator: res/BassLines.svg + res/BassLines.png (MetaModule)
+ src/BassLinesLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (28 HP): screen, with the eight pattern buttons under their thumbnails; column STYLE / LINE /
LENGTH / NEW / KEEP; playing and variation knobs; inputs; outputs. DISPLAY_SIZE keeps the 240 x 140
ratio of the canvas.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/BassLines/make_panel.py              # writes the three files
    python3 tools/BassLines/make_panel.py --preview P  # also writes a preview PNG with
                                                          # component placeholders to P
"""
import math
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
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
LEFT = 2.4                            # left edge of the zones
GAP = 0.6                             # between zones
DISP_W, DISP_H = 109.2, 63.7          # 240 x 140 canvas units, see src/BassLines.cpp
DISP_X, DISP_Y = 3.6, 10.2

# ------------------------------------------------------------------ helpers


def fmt(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


elems, ov, pos, arrays = [], [], {}, {}


def text(s, x, y, size=2.3, color=WHITE, weight="600", anchor="middle", spacing=0.06):
    elems.append(
        '<text x="%s" y="%s" font-family="%s" font-weight="%s" font-size="%s" letter-spacing="%s" '
        'text-anchor="%s" fill="%s">%s</text>'
        % (fmt(x), fmt(y), FONT, weight, fmt(size), fmt(spacing * size), anchor, color, s))


def circle(x, y, r, col):
    elems.append('<circle cx="%s" cy="%s" r="%s" fill="%s"/>' % (fmt(x), fmt(y), fmt(r), col))


def ring(cx, cy, r, sw, col=GREY, dots=True):
    d = r * 0.70711
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
                 'd="M%s %sA%s %s 0 1 1 %s %s"/>'
                 % (col, sw, fmt(cx - d), fmt(cy + d), fmt(r), fmt(r), fmt(cx + d), fmt(cy + d)))
    if dots:
        circle(cx - d, cy + d, 0.4, col)
        circle(cx + d, cy + d, 0.4, col)
        circle(cx, cy - r, 0.4, col)  # centre mark


def rect(x, y, w, h, fill, rx=1.2, stroke=None, sw=0.3):
    st = ' stroke="%s" stroke-width="%s"' % (stroke, sw) if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def triangle(cx, cy, s, direction, col=ORANGE):
    pts = {"up": [(0, -1), (0.9, 0.6), (-0.9, 0.6)], "down": [(0, 1), (0.9, -0.6), (-0.9, -0.6)],
           "left": [(-1, 0), (0.6, -0.9), (0.6, 0.9)], "right": [(1, 0), (-0.6, -0.9), (-0.6, 0.9)]}[direction]
    d = "M" + " L".join("%s %s" % (fmt(cx + px * s), fmt(cy + py * s)) for px, py in pts) + "Z"
    elems.append('<path fill="%s" d="%s"/>' % (col, d))


# ------------------------------------------------------------------ build
def knob(ident, name, x, y, r=4.6, dy=7.3, size=1.9):
    ring(x, y, r, 0.3)
    text(name, x, y + dy, size=size)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, r - 0.8))


def button(ident, name, x, y, dy=6.2, color=WHITE, size=1.8):
    text(name, x, y + dy, size=size, color=color, weight="bold")
    arrays.setdefault(ident, []).append((x, y))
    ov.append(("button", x, y, 3.7))


def jack(ident, name, x, top, color=WHITE):
    text(name, x, top + 3.4, size=1.9, color=color)
    pos[ident] = (x, top + 9.2)
    ov.append(("jack", x, top + 9.2, 4.0))


rect(0, 0, W, H, BG, rx=0)
text("BASSLINES", 3.6, 7.0, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", 112.8, 7.0, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- screen (drawn by the module); each pattern button is under its thumbnail (30.2 canvas units apart)
rect(DISP_X - 1.2, DISP_Y - 1.2, DISP_W + 2.4, DISP_H + 2.4, OUTBOX, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)
U = DISP_W / 240.0
arrays["PATTERN"] = [(DISP_X + U * (14.25 + 30.2 * i), 79.3) for i in range(8)]
ov += [("button", x, y, 3.7) for x, y in arrays["PATTERN"]]

# ---- column: the line of the shown pattern, then NEW and KEEP above the variation knobs
CX, CW = 115.0, W - LEFT - 115.0
MID, HALF = CX + CW / 2, 6.0
rect(CX, 3.0, CW, 80.6, ZONE)
for i, name in enumerate(("ACID", "HOUSE", "TECHNO", "USER")):
    button("STYLE", name, MID + HALF * (2 * (i % 2) - 1), 8.6 + 12.4 * (i // 2))
knob("LINE", "LINE", MID, 35.4, r=6.2, dy=9.4, size=2.3)
rect(MID - 12.1, 47.0, 24.2, 8.4, OUTBOX, rx=4.2)
for i, name in enumerate(("1 BAR", "2 BARS", "4 BARS")):
    button("LENGTH", name, MID + 8.0 * (i - 1), 51.2, size=1.6)
text("STEPS", MID - HALF, 64.9, size=1.9)
knob("STEPS", "", MID + HALF - 1.0, 64.2)
button("NEW", "NEW", MID - HALF, 75.2, color=ORANGE)
button("KEEP", "KEEP", MID + HALF, 75.2, color=ORANGE)

# ---- knobs, then two rows of jacks
ZW = (W - 2 * LEFT - GAP) / 2         # two zones side by side
KT, KH = 84.2, 14.0
for z, names in enumerate((("TEMPO", "ROOT", "OCTAVE", "GATE", "SWING"), ("DENSITY", "VARIATION", "ACCENT", "SLIDE", "ROTATE"))):
    x0 = LEFT + z * (ZW + GAP)
    rect(x0, KT, ZW, KH, ZONE)
    for i, name in enumerate(names):
        knob(name, name, x0 + ZW * (i + 0.5) / 5, KT + 5.5)
IT, OT, JH = 98.8, 113.2, 13.8
for z, group in enumerate(((("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET"), ("RUN_IN", "RUN"), ("PAT_IN", "PAT")),
                           (("TRANSP_IN", "TRANSP"), ("NEW_IN", "NEW"), ("DENSITY_IN", "DENSITY"), ("VARIATION_IN", "VARIATION")))):
    x0 = LEFT + z * (ZW + GAP)
    rect(x0, IT, ZW, JH, ZONE)
    for i, (ident, name) in enumerate(group):
        jack(ident, name, x0 + ZW * (i + 0.5) / 4, IT)
OX = LEFT + ZW / 2                    # outputs: under the last six inputs
rect(OX, OT, W - LEFT - OX, JH, OUTBOX, stroke=ORANGE)
for i, (ident, name) in enumerate((("VOCT_OUT", "V/OCT"), ("GATE_OUT", "GATE"), ("VEL_OUT", "VELOCITY"), ("ACCENT_OUT", "ACCENT"),
                                   ("SLIDE_OUT", "SLIDE"), ("EOC_OUT", "EOC"))):
    k = i + 2
    jack(ident, name, LEFT + (k // 4) * (ZW + GAP) + ZW * (k % 4 + 0.5) / 4, OT, ORANGE)

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind == "knob":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.2"/>' % (fmt(x), fmt(y), r))
        elif kind == "pad":
            out.append('<rect x="%s" y="%s" width="%s" height="%s" rx="0.8" fill="#3a6" stroke="#222" stroke-width="0.2"/>'
                       % (fmt(x - r), fmt(y - r), fmt(2 * r), fmt(2 * r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "BassLines.svg")
    png_out = os.path.join(ROOT, "res", "BassLines.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "basslines_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/BassLines/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/BassLines.svg, %g HP)." % HP,
             "#pragma once", "", "namespace basslines_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace basslines_layout\n")
    with open(os.path.join(ROOT, "src", "BassLinesLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/BassLines.svg, res/BassLines.png (%g x %g mm, %d HP) and src/BassLinesLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
