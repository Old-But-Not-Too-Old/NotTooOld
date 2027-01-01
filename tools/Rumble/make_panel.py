#!/usr/bin/env python3
"""Rumble panel generator: res/Rumble.svg + res/Rumble.png (MetaModule)
+ src/RumbleLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (28 HP, same as Rumble): screen, with the eight pattern buttons under their thumbnails;
column SOURCE / GROOVE / NEW and KEEP of the rumble and of the fill; two rows of knobs grouped by
what they act on; one row of jacks. DISPLAY_SIZE keeps the 240 x 140 ratio of the canvas.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/Rumble/make_panel.py              # writes the three files
    python3 tools/Rumble/make_panel.py --preview P  # also writes a preview PNG with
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
DISP_W, DISP_H = 109.2, 63.7          # 240 x 140 canvas units, see src/Rumble.cpp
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
def knob(ident, name, x, y, r=4.6, dy=5.6, size=1.8):
    ring(x, y, r, 0.3)
    text(name, x, y + dy, size=size)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, r - 0.8))


def button(ident, name, x, y, dy=5.6):
    text(name, x, y + dy, size=1.8, color=ORANGE, weight="bold")
    pos[ident] = (x, y)
    ov.append(("button", x, y, 3.7))


rect(0, 0, W, H, BG, rx=0)
text("RUMBLE", 3.6, 7.0, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", 112.8, 7.0, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- screen (drawn by the module); each pattern button is under its thumbnail (30.2 canvas units apart)
rect(DISP_X - 1.2, DISP_Y - 1.2, DISP_W + 2.4, DISP_H + 2.4, OUTBOX, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)
U = DISP_W / 240.0
arrays["PATTERN"] = [(DISP_X + U * (14.25 + 30.2 * i), 79.3) for i in range(8)]
ov += [("button", x, y, 3.7) for x, y in arrays["PATTERN"]]

# ---- column: SOURCE and GROOVE, then NEW and KEEP of the rumble and of the fill
CX, CW = 115.0, W - LEFT - 115.0
MID, HALF = CX + CW / 2, 6.0
rect(CX, 3.0, CW, 50.6, ZONE)
SY, GY = 15.4, 39.4
knob("SOURCE", "SOURCE", MID, SY, r=7.0, dy=11.2, size=2.3)
text("DELAY", MID, SY - 8.4, size=1.7)
text("REVERB", MID - 7.7, SY + 7.9, size=1.7)
text("SYNTH", MID + 7.7, SY + 7.9, size=1.7)
knob("GROOVE", "GROOVE", MID, GY, r=7.0, dy=12.5, size=2.3)
# the six grooves, as four little bars, where the pointer goes (Rack knobs turn +-0.83 pi)
SHAPES = ((1, 1, 1, 1), (0, .45, .7, 1), (0, 1, .2, 1), (0, .25, 1, .35), (0, 0, 1, 0), (0, 0, 1, 1))
for i, shape in enumerate(SHAPES):
    t = math.pi * 0.83 * (2.0 * i / 5 - 1.0)
    gx, gy = MID + 9.6 * math.sin(t), GY - 9.0 * math.cos(t) + 1.1
    for j, v in enumerate(shape):
        h = max(0.25, 2.2 * v)
        rect(gx - 1.78 + 0.95 * j, gy - h, 0.7, h, WHITE, rx=0)
for ident, title, top in (("RUMBLE", "RUMBLE", 54.2), ("FILL", "FILL", 69.2)):
    rect(CX, top, CW, 14.4, ZONE)
    text(title, MID, top + 2.5, size=1.7, color=GREY, weight="bold")
    button(ident + "_NEW", "NEW", MID - HALF, top + 7.2, dy=6.1)
    button(ident + "_KEEP", "KEEP", MID + HALF, top + 7.2, dy=6.1)


# ---- two rows of knobs, grouped by what they act on
RH = 13.8


def row(top, groups):
    n = sum(len(items) for _, items in groups)
    cell = (W - 2 * LEFT - GAP * (len(groups) - 1)) / n
    x = LEFT
    for title, items in groups:
        w = cell * len(items)
        rect(x, top, w, RH, ZONE)
        text(title, x + w / 2, top + 2.1, size=1.6, color=GREY, weight="bold")
        for i, (ident, name, kind) in enumerate(items):
            (button if kind == "b" else knob)(ident, name, x + cell * (i + 0.5), top + 7.4)
        x += w + GAP


def K(ident, name=None):
    return ident, name or ident, "k"


row(84.2, [("REVERB", [K("DECAY"), K("SIZE")]), ("DELAY", [K("REPEATS")]),
           ("SYNTH", [K("TONE"), K("TUNE"), K("NOTES"), K("SCALE"), ("LINE", "NEW LINE", "b")]),
           ("MIX", [K("LEVEL"), K("KICK_LEVEL", "KICK")])])
row(98.6, [("ALL SOURCES", [K("DRIVE"), K("CUTOFF"), K("GATE")]), ("DUCK", [K("DUCK", "AMOUNT"), K("RELEASE")]),
           ("FILL", [K("FILL_TYPE", "AUTO"), K("EVERY"), K("FILL_LEN", "LENGTH"), ("FILL", "FILL", "b")])])

# ---- one row of jacks
JT, JH = 113.0, 13.6
GROUPS = [(("KICK_IN", "KICK"), ("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET"), ("PAT_IN", "PAT")),
          (("VOCT_IN", "V/OCT"), ("SOURCE_IN", "SOURCE"), ("CUTOFF_IN", "CUTOFF"), ("LEVEL_IN", "LEVEL"), ("FILL_IN", "FILL")),
          (("DUCK_OUT", "DUCK"), ("RUMBLE_OUT", "RUMBLE"), ("MIX_OUT", "MIX"))]
cell = (W - 2 * LEFT - 2 * GAP) / 12
x = LEFT
for gi, group in enumerate(GROUPS):
    out = gi == 2
    rect(x, JT, cell * len(group), JH, OUTBOX if out else ZONE, **(dict(stroke=ORANGE) if out else {}))
    for i, (ident, name) in enumerate(group):
        jx = x + cell * (i + 0.5)
        text(name, jx, JT + 3.1, size=1.8, color=ORANGE if out else WHITE)
        pos[ident] = (jx, JT + 8.6)
        ov.append(("jack", jx, JT + 8.6, 4.0))
    x += cell * len(group) + GAP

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
    svg_out = os.path.join(ROOT, "res", "Rumble.svg")
    png_out = os.path.join(ROOT, "res", "Rumble.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "rumble_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Rumble/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Rumble.svg, %g HP)." % HP,
             "#pragma once", "", "namespace rumble_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace rumble_layout\n")
    with open(os.path.join(ROOT, "src", "RumbleLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Rumble.svg, res/Rumble.png (%g x %g mm, %d HP) and src/RumbleLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
