#!/usr/bin/env python3
"""HoldFX panel generator: res/HoldFX.svg + res/HoldFX.png (MetaModule)
+ src/HoldFxLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (24 HP): one column per effect (two knobs, pad, gate input); FADE and the four arrow
buttons on the right; inputs and outputs at the bottom.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/HoldFX/make_panel.py              # writes the three files
    python3 tools/HoldFX/make_panel.py --preview P  # also writes a preview PNG with
                                                          # component placeholders to P
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 24
W = round(HP * 5.08, 2)  # 121.92 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
CTL_X0, CTL_DX = 9.0, 11.7           # effect columns 9.0 .. 90.9
ROW_K1, ROW_K2, ROW_PAD, ROW_GATE = 24.0, 42.5, 61.5, 82.0
RX = 108.2                           # centre of the right-hand block
FADE_Y = 24.0
ARROW_Y, ARROW_DX = (47.0, 59.5, 72.0), 7.0
EFFECTS = [("ROLL", "LEN", "PITCH"), ("TAPE", "TIME", "SPEED"), ("GATE", "DIV", "SHAPE"), ("DRIVE", "DRIVE", "TONE"),
           ("CRUSH", "RATE", "BITS"), ("FILTER", "FREQ", "RESO"), ("DELAY", "TIME", "FDBK"), ("EQ", "LOW", "HIGH")]
BIPOLAR = {(0, 1), (1, 1), (5, 0), (7, 0), (7, 1)}   # (column, row): orange mark at the centre

IO_Z, IO_H = 101.0, 22.0
IO_LABEL, IO_JACK = IO_Z + 5.2, IO_Z + 13.8
INPUTS = [("IN_L", "IN L", 9.0), ("IN_R", "IN R", 20.7), ("CLOCK_IN", "CLOCK", 38.25)]
MIX_CV_X, MIX_X = 71.0, 83.7          # dry / wet, next to the outputs
OUTS = [("OUT_L", "OUT L", 101.2), ("OUT_R", "OUT R", 113.0)]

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
text("HOLDFX", 4.0, 8.6, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", W - 4.0, 8.6, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- one column per effect: two knobs, pad, gate input
for i, (name, p1, p2) in enumerate(EFFECTS):
    x = CTL_X0 + i * CTL_DX
    rect(x - 5.5, 13.5, 11.0, 80.0, ZONE)
    for r, (y, lab) in enumerate(((ROW_K1, p1), (ROW_K2, p2))):
        ring(x, y, 5.0, 0.3)
        if (i, r) in BIPOLAR:
            circle(x, y - 5.0, 0.55, ORANGE)
        text(lab, x, y + 8.2, size=2.1)
        ov.append(("knob", x, y, 4.2))
    text(name, x, ROW_PAD + 8.2, size=2.3, color=ORANGE, weight="bold")
    ov.append(("pad", x, ROW_PAD, 4.0))
    text("GATE", x, ROW_GATE - 5.6, size=1.6, color=GREY, weight="normal")
    ov.append(("jack", x, ROW_GATE, 4.2))
cols = [CTL_X0 + i * CTL_DX for i in range(8)]
arrays["KNOB"] = [(x, ROW_K1) for x in cols] + [(x, ROW_K2) for x in cols]
arrays["PAD"] = [(x, ROW_PAD) for x in cols]
arrays["GATE_IN"] = [(x, ROW_GATE) for x in cols]

# ---- right-hand block: FADE, then the four arrows
ring(RX, FADE_Y, 8.0, 0.4)
text("FADE", RX, FADE_Y + 10.6, size=2.6, color=ORANGE, weight="bold")
pos["FADE"] = (RX, FADE_Y)
ov.append(("knob", RX, FADE_Y, 6.4))
arrays["ARROW"] = [(RX, ARROW_Y[0]), (RX, ARROW_Y[2]), (RX - ARROW_DX, ARROW_Y[1]), (RX + ARROW_DX, ARROW_Y[1])]
for x, y in arrays["ARROW"]:
    ov.append(("button", x, y, 4.0))
text("TAP", RX, ARROW_Y[0] - 5.5, size=2.1)
text("LATCH", RX, ARROW_Y[2] + 8.1, size=2.1)
text("FREEZE", RX - ARROW_DX, ARROW_Y[1] - 5.5, size=1.9)
text("QUANT", RX + ARROW_DX, ARROW_Y[1] - 5.5, size=1.9)

for direction, dx, dy in (("up", 0, -1.7), ("down", 0, 1.7), ("left", -1.7, 0), ("right", 1.7, 0)):
    triangle(RX + dx, ARROW_Y[1] + dy, 0.75, direction)

# ---- inputs / outputs
rect(CTL_X0 - 5.5, IO_Z, 41.0, IO_H, ZONE)
for ident, name, x in INPUTS:
    text(name, x, IO_LABEL, size=2.2)
    pos[ident] = (x, IO_JACK)
    ov.append(("jack", x, IO_JACK, 4.2))
rect(MIX_CV_X - 6.0, IO_Z, MIX_X - MIX_CV_X + 12.5, IO_H, ZONE)
text("MIX CV", MIX_CV_X, IO_LABEL, size=2.2)
pos["MIX_CV"] = (MIX_CV_X, IO_JACK)
ov.append(("jack", MIX_CV_X, IO_JACK, 4.2))
text("MIX", MIX_X, IO_LABEL, size=2.3, color=ORANGE, weight="bold")
ring(MIX_X, IO_JACK, 5.0, 0.3)
text("DRY", MIX_X - 3.6, IO_JACK + 6.3, size=1.5, color=GREY, weight="normal")
text("WET", MIX_X + 3.6, IO_JACK + 6.3, size=1.5, color=GREY, weight="normal")
pos["MIX"] = (MIX_X, IO_JACK)
ov.append(("knob", MIX_X, IO_JACK, 4.2))
rect(OUTS[0][2] - 6.3, IO_Z, OUTS[1][2] - OUTS[0][2] + 12.0, IO_H, OUTBOX, stroke=ORANGE)
for ident, name, x in OUTS:
    text(name, x, IO_LABEL, size=2.2, color=ORANGE)
    pos[ident] = (x, IO_JACK)
    ov.append(("jack", x, IO_JACK, 4.2))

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
    svg_out = os.path.join(ROOT, "res", "HoldFX.svg")
    png_out = os.path.join(ROOT, "res", "HoldFX.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "holdfx_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/HoldFX/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/HoldFX.svg, %g HP)." % HP,
             "#pragma once", "", "namespace holdfx_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    lines.append("// KNOB: top row 1-8 then bottom row 9-16; PAD and GATE_IN 1-8; ARROW: up, down, left, right")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace holdfx_layout\n")
    with open(os.path.join(ROOT, "src", "HoldFxLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/HoldFX.svg, res/HoldFX.png (%g x %g mm, %d HP) and src/HoldFxLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
