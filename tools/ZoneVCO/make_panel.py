#!/usr/bin/env python3
"""ZoneVCO panel generator: res/ZoneVCO.svg + res/ZoneVCO.png (MetaModule) + src/ZoneVCOLayout.hpp.

18 HP: screen over the whole width (240 x 170 canvas), OCT and TUNE, two attenuverters above their
jacks, 10 inputs and 2 outputs. Same style and requirements as tools/SequencerLab/make_panel.py.

Usage: python3 tools/ZoneVCO/make_panel.py [--preview P]
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 18
W = round(HP * 5.08, 2)  # 91.44 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX, SCREEN = "#17181c", "#1f2127", "#0d0e10", "#050506"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
DISP_W = 86.4
DISP_H = round(DISP_W * 170 / 240, 3)               # 61.2: canvas of the module, 240 x 170
DISP_X, DISP_Y = round((W - DISP_W) / 2, 3), 9.6
COL = [9.6 + i * 14.448 for i in range(6)]          # 9.6 .. 81.84
KNOB_Y, TRIM_Y = 84.0, 83.4
ROW1, ROW2 = 100.4, 117.2
TOP = [("VOCT_IN", "V/OCT"), ("SYNC_IN", "SYNC"), ("TRIG_IN", "TRIG"), ("MOD_IN", "MOD"), ("MORPH_IN", "MORPH"), ("FOLD_IN", "FOLD")]
BOTTOM = [("Z1_IN", "Z1"), ("Z2_IN", "Z2"), ("Z3_IN", "Z3"), ("Z4_IN", "Z4")]
OUTS = [("MOD_OUT", "MOD"), ("OUT", "OUT")]
ZONE_COL = ["#ff7a2f", "#ffd040", "#50e070", "#40b8ff"]   # same colours as on the screen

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
        circle(cx - d, cy + d, 0.4, GREY)
        circle(cx + d, cy + d, 0.4, GREY)
        circle(cx, cy - r, 0.4, GREY)  # centre mark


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
rect(0, 0, W, H, BG, rx=0)
text("ZONEVCO", DISP_X, 7.2, size=4.4, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", DISP_X + DISP_W, 7.2, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

rect(DISP_X - 0.8, DISP_Y - 0.8, DISP_W + 1.6, DISP_H + 1.6, "#2a2c33", rx=1.6)
rect(DISP_X, DISP_Y, DISP_W, DISP_H, SCREEN, rx=1.0)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

rect(2.0, 73.4, W - 4.0, 35.0, ZONE)
for ident, name, x in (("OCT", "OCT", COL[0] + 2.0), ("TUNE", "TUNE", COL[1] + 5.0)):
    text(name, x, KNOB_Y - 7.1, size=2.3)
    ring(x, KNOB_Y, 6.0, 0.3)
    pos[ident] = (x, KNOB_Y)
    ov.append(("knob", x, KNOB_Y, 5.1))
xm = (COL[2] + COL[3]) / 2 + 2.0
text("MIDI", xm, KNOB_Y - 3.0, size=1.9, color=GREY, weight="normal")
pos["LED_MIDI"] = (xm, KNOB_Y)
for ident, x in (("MORPH_ATT", COL[4]), ("FOLD_ATT", COL[5])):
    ring(x, TRIM_Y, 4.0, 0.3)
    pos[ident] = (x, TRIM_Y)
    ov.append(("knob", x, TRIM_Y, 3.1))
    elems.append('<path stroke="%s" stroke-width="0.3" d="M%s %sV%s"/>' % (GREY, fmt(x), fmt(TRIM_Y + 4.8), fmt(TRIM_Y + 7.4)))
for (ident, name), x in zip(TOP, COL):
    text(name, x, ROW1 - 5.4, size=2.2)
    pos[ident] = (x, ROW1)
    ov.append(("jack", x, ROW1, 4.2))

rect(2.0, 109.6, COL[3] + 6.6 - 2.0, 16.4, ZONE)
for (ident, name), x, col in zip(BOTTOM, COL, ZONE_COL):
    text(name, x, ROW2 - 5.2, size=2.3, color=col)
    pos[ident] = (x, ROW2)
    ov.append(("jack", x, ROW2, 4.2))
rect(COL[4] - 6.4, 109.6, W - 2.0 - (COL[4] - 6.4), 16.4, OUTBOX, stroke=ORANGE)
for (ident, name), x in zip(OUTS, COL[4:]):
    text(name, x, ROW2 - 5.2, size=2.2, color=ORANGE)
    pos[ident] = (x, ROW2)
    ov.append(("jack", x, ROW2, 4.2))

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
    svg_out = os.path.join(ROOT, "res", "ZoneVCO.svg")
    png_out = os.path.join(ROOT, "res", "ZoneVCO.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "zonevco_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/ZoneVCO/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/ZoneVCO.svg, %g HP)." % HP,
             "// DISPLAY is the top-left corner of the screen, DISPLAY_SIZE its width / height.",
             "#pragma once", "", "namespace zonevco_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace zonevco_layout\n")
    with open(os.path.join(ROOT, "src", "ZoneVCOLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/ZoneVCO.svg, res/ZoneVCO.png (%g x %g mm, %d HP) and src/ZoneVCOLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
