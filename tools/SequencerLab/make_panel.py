#!/usr/bin/env python3
"""Sequencer Lab panel generator: res/SequencerLab.svg + res/SequencerLab.png (MetaModule)
+ src/SequencerLabLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (28 HP): screen at the top; below, 2 rows of 8 knobs, 8 mode pads and 4 arrow buttons
(the knobs and buttons to map to a MIDI controller); inputs and outputs in one row at the bottom.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/SequencerLab/make_panel.py              # writes the three files
    python3 tools/SequencerLab/make_panel.py --preview P  # also writes a preview PNG with
                                                          # component placeholders to P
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
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX, SCREEN = "#17181c", "#1f2127", "#0d0e10", "#050506"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
DISP_W, DISP_H = 128.0, 46.0
DISP_X, DISP_Y = round((W - DISP_W) / 2, 3), 10.5

# knobs, pads, arrows
CTL_X0, CTL_DX = 9.5, 13.7           # knob / pad columns 9.5 .. 105.4
ROW_K1, ROW_K2, ROW_PAD = 66.5, 80.5, 94.5
ARROW_X, ARROW_LR = 124.6, (116.4, 132.8)   # PAGE label between left and right
PAD_NAMES = ["NOTE", "GATE", "RATCH", "ACCUM", "PROB", "MUTATE", "SLIDE", "GLOBAL"]

# inputs / outputs (one row)
IO_Z, IO_H = 105.0, 20.5
IO_LABEL, IO_JACK = IO_Z + 4.6, IO_Z + 12.8
IN_X = [9.0 + i * 11.3 for i in range(7)]           # 9 .. 76.8
OUT_X = [94.0 + i * 12.2 for i in range(4)]         # 94 .. 130.6
INPUTS = [("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET"), ("TRANSP_IN", "TRANSP"), ("MOD1_IN", "MOD 1"),
          ("MOD2_IN", "MOD 2"), ("MOD3_IN", "MOD 3"), ("MOD4_IN", "MOD 4")]
OUTS = [("VOCT_OUT", "V/OCT"), ("THIRD_OUT", "3RD"), ("FIFTH_OUT", "5TH"), ("GATE_OUT", "GATE")]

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

# ---- title
text("SEQUENCER LAB", DISP_X, 7.4, size=4.4, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", DISP_X + DISP_W, 7.4, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- screen (drawn by the module)
rect(DISP_X - 0.8, DISP_Y - 0.8, DISP_W + 1.6, DISP_H + 1.6, "#2a2c33", rx=1.6)
rect(DISP_X, DISP_Y, DISP_W, DISP_H, SCREEN, rx=1.0)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

# ---- knobs, pads, arrows
rect(2.5, 58.8, W - 5.0, 44.6, ZONE)
for i in range(8):
    x = CTL_X0 + i * CTL_DX
    for r, y in enumerate((ROW_K1, ROW_K2)):
        text(str(i + 1 + 8 * r), x - 6.1, y - 4.3, size=2.0, color=GREY, weight="normal")
        ring(x, y, 6.0, 0.3)
        ov.append(("knob", x, y, 5.1))
    text(PAD_NAMES[i], x, ROW_PAD + 7.0, size=2.1, color=ORANGE)
    ov.append(("pad", x, ROW_PAD, 4.4))
# knob order: top row 1..8, then bottom row 9..16
arrays["KNOB"] = [(CTL_X0 + i * CTL_DX, ROW_K1) for i in range(8)] + \
                 [(CTL_X0 + i * CTL_DX, ROW_K2) for i in range(8)]
arrays["PAD"] = [(CTL_X0 + i * CTL_DX, ROW_PAD) for i in range(8)]
# arrows: up, down, left, right
arrays["ARROW"] = [(ARROW_X, ROW_K1), (ARROW_X, ROW_K2), (ARROW_LR[0], ROW_PAD), (ARROW_LR[1], ROW_PAD)]
triangle(ARROW_X, ROW_K1 - 5.2, 0.9, "up")
text("OCT+ / RUN", ARROW_X, ROW_K1 + 6.2, size=1.9, color=GREY, weight="normal")
triangle(ARROW_X, ROW_K2 - 5.2, 0.9, "down")
text("OCT- / RST", ARROW_X, ROW_K2 + 6.2, size=1.9, color=GREY, weight="normal")
triangle(ARROW_LR[0], ROW_PAD - 5.0, 0.9, "left")
triangle(ARROW_LR[1], ROW_PAD - 5.0, 0.9, "right")
text("PAGE", ARROW_X, ROW_PAD + 0.75, size=2.1, color=ORANGE)
text("INIT", ARROW_LR[0], ROW_PAD + 7.0, size=1.9, color=GREY, weight="normal")
text("RAND", ARROW_LR[1], ROW_PAD + 7.0, size=1.9, color=GREY, weight="normal")
for x, y in arrays["ARROW"]:
    ov.append(("button", x, y, 3.0))

# ---- inputs / outputs
rect(2.5, IO_Z, IN_X[-1] + 6.0 - 2.5, IO_H, ZONE)
for (ident, name), x in zip(INPUTS, IN_X):
    text(name, x, IO_LABEL, size=2.2)
    pos[ident] = (x, IO_JACK)
    ov.append(("jack", x, IO_JACK, 4.2))
text("-5..+5 V", (IN_X[2] + IN_X[6]) / 2, IO_Z + IO_H - 0.9, size=1.7, color=GREY, weight="normal")
rect(OUT_X[0] - 6.5, IO_Z, W - 2.5 - (OUT_X[0] - 6.5), IO_H, OUTBOX, stroke=ORANGE)
for (ident, name), x in zip(OUTS, OUT_X):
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
    svg_out = os.path.join(ROOT, "res", "SequencerLab.svg")
    png_out = os.path.join(ROOT, "res", "SequencerLab.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "seqlab_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/SequencerLab/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/SequencerLab.svg, %g HP)." % HP,
             "// DISPLAY is the top-left corner of the screen, DISPLAY_SIZE its width / height.",
             "#pragma once", "", "namespace seqlab_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    lines.append("// KNOB: top row 1-8 then bottom row 9-16; PAD 1-8; ARROW: up, down, left, right")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace seqlab_layout\n")
    with open(os.path.join(ROOT, "src", "SequencerLabLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/SequencerLab.svg, res/SequencerLab.png (%g x %g mm, %d HP) and src/SequencerLabLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
