#!/usr/bin/env python3
"""Twin Echo panel generator: res/TwinEcho.svg + res/TwinEcho.png (MetaModule)
+ src/TwinEchoLayout.hpp.

Same visual style as Rumble / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>). DISPLAY_SIZE keeps the 240 x 104 ratio of the canvas of src/TwinEcho.cpp.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/TwinEcho/make_panel.py              # writes the three files
    python3 tools/TwinEcho/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 22
W = round(HP * 5.08, 2)  # 111.76 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
LEFT = 2.4                            # left edge of the zones
GAP = 0.6                             # between zones
DISP_W = 104.56
DISP_H = DISP_W * 104 / 240           # 240 x 104 canvas units, see src/TwinEcho.cpp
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
text("TWIN ECHO", 3.6, 7.0, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", W - 3.6, 7.0, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

rect(DISP_X - 1.2, DISP_Y - 1.2, DISP_W + 2.4, DISP_H + 2.4, OUTBOX, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

# ---- the eight scenes, each number on the left of its button
arrays["SCENE"] = [(DISP_X + DISP_W / 8 * (i + 0.5) + 1.4, 61.7) for i in range(8)]
for i, (x, y) in enumerate(arrays["SCENE"]):
    text(str(i + 1), x - 5.4, y + 0.85, size=2.4, color=WHITE, weight="bold", spacing=0)
    ov.append(("button", x, y, 3.7))

# ---- three rows of controls, grouped by what they act on
RH = 14.2


def zone(title, x, w, top, items):
    rect(x, top, w, RH, ZONE)
    text(title, x + w / 2, top + 2.2, size=1.6, color=GREY, weight="bold")
    cell = w / len(items)
    for i, (ident, name) in enumerate(items):
        b = ident == "LINK" or ident.startswith("HEAD")
        (button if b else knob)(ident, name, x + cell * (i + 0.5), top + 7.7, dy=5.6)


A, B, C = 61.0, 80.0, W - 2 * LEFT - GAP
zone("TIME", LEFT, A, 66.6, [("TIME_L", "TIME L"), ("LINK", "LINK"), ("RATIO", "RATIO"), ("TIME_R", "TIME R")])
zone("HEADS", LEFT + A + GAP, C - A, 66.6, [("HEAD1", "1"), ("HEAD2", "2"), ("HEAD3", "3")])
zone("LOOP", LEFT, B, 81.4, [("FEEDBACK", "FEEDBACK"), ("DRIVE", "DRIVE"), ("LOW_CUT", "LOW CUT"), ("HIGH_CUT", "HIGH CUT")])
zone("TAPE", LEFT + B + GAP, C - B, 81.4, [("FLUTTER", "FLUTTER")])
zone("STEREO", LEFT, B, 96.2, [("OFFSET", "OFFSET"), ("CROSS", "CROSS"), ("WIDTH", "WIDTH")])
zone("OUT", LEFT + B + GAP, C - B, 96.2, [("MIX", "MIX")])

# ---- one row of jacks
JT, JH = 111.0, 14.8
GROUPS = [(("L_IN", "IN L"), ("R_IN", "IN R")),
          (("CLOCK_IN", "CLOCK"), ("SCENE_IN", "SCENE"), ("TIME_IN", "TIME"), ("FEEDBACK_IN", "FDBK"), ("CROSS_IN", "CROSS"),
           ("HIGH_CUT_IN", "HI CUT"), ("MIX_IN", "MIX")),
          (("L_OUT", "OUT L"), ("R_OUT", "OUT R"))]
cell = (W - 2 * LEFT - 2 * GAP) / 11
x = LEFT
for gi, group in enumerate(GROUPS):
    out = gi == 2
    rect(x, JT, cell * len(group), JH, OUTBOX if out else ZONE, **(dict(stroke=ORANGE) if out else {}))
    for i, (ident, name) in enumerate(group):
        jx = x + cell * (i + 0.5)
        text(name, jx, JT + 3.4, size=1.7, color=ORANGE if out else WHITE)
        pos[ident] = (jx, JT + 9.3)
        ov.append(("jack", jx, JT + 9.3, 4.0))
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
    svg_out = os.path.join(ROOT, "res", "TwinEcho.svg")
    png_out = os.path.join(ROOT, "res", "TwinEcho.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "twinecho_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/TwinEcho/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/TwinEcho.svg, %g HP)." % HP,
             "#pragma once", "", "namespace twinecho_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace twinecho_layout\n")
    with open(os.path.join(ROOT, "src", "TwinEchoLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/TwinEcho.svg, res/TwinEcho.png (%g x %g mm, %d HP) and src/TwinEchoLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
