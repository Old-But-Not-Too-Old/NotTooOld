#!/usr/bin/env python3
"""ACID 303 panel generator: res/Acid303.svg + res/Acid303.png (MetaModule) + src/Acid303Layout.hpp.

Same visual style as PAN / TriLogic (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Acid303/make_panel.py              # writes the three files
    python3 tools/Acid303/make_panel.py --preview P  # also writes a preview PNG with
                                                     # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout (top to bottom): the four control inputs (V/OCT, GATE, ACCENT, SLIDE); four CV strips
(attenuverter + CV jack for CUTOFF, RESO, ENV MOD, SLIDE); the VOICE section, 3 x 3 controls
(TUNE / CUTOFF / RESO, ENV MOD / DECAY / ACCENT, SLIDE / WAVE switch / VOLUME); the outputs.
"""
import math
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 12
W = round(HP * 5.08, 2)  # 60.96 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, INBOX, OUTBOX = "#17181c", "#1f2127", "#191a1f", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
CV_COL = "#5ec8e5"
FONT = "Segoe UI"

KNOB_DEG = 0.83 * 180.0  # Rack's RoundKnob travel

# ------------------------------------------------------------------ layout (mm)
MARGIN = 1.5
N = 4                               # input / CV columns
COL_GAP = 1.0
COL_PITCH = (W - 2 * MARGIN + COL_GAP) / N
COL_W = COL_PITCH - COL_GAP
COL_X = [MARGIN + i * COL_PITCH + COL_W / 2 for i in range(N)]

IN_TOP, IN_BOT = 12.8, 27.0         # control inputs
IN_Y = 21.8

CV_TOP, CV_BOT = 28.0, 56.0         # CV strips
CV_HEAD_Y = 32.4
TRIM_Y, CV_JACK_Y = 39.4, 51.0
RING_TRIM = 4.2

VOICE_TOP, VOICE_BOT = 57.0, 108.6  # 3 x 3 voice controls
VX = [W / 2 - 19.0, W / 2, W / 2 + 19.0]
VY = [66.0, 82.6, 99.2]
RING_LARGE, RING_MED = 8.0, 6.5
NAME_DY = 8.1                       # control name below the knob centre

OUT_TOP = VOICE_BOT + 1.0           # outputs
OUT_Y = OUT_TOP + 10.4
OUT_X = [W / 2 - 13.0, W / 2 + 13.0]

LABEL, SMALL = 2.3, 2.0

# ------------------------------------------------------------------ helpers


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


def circle(x, y, r, col):
    elems.append('<circle cx="%s" cy="%s" r="%s" fill="%s"/>' % (fmt(x), fmt(y), fmt(r), col))


def line(x1, y1, x2, y2, sw, col=GREY):
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" d="M%s %sL%s %s"/>'
                 % (col, sw, fmt(x1), fmt(y1), fmt(x2), fmt(y2)))


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def ring(cx, cy, r, sw, col=GREY):
    d = r * 0.70711
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
                 'd="M%s %sA%s %s 0 1 1 %s %s"/>'
                 % (col, sw, fmt(cx - d), fmt(cy + d), fmt(r), fmt(r), fmt(cx + d), fmt(cy + d)))
    circle(cx - d, cy + d, 0.4, col)
    circle(cx + d, cy + d, 0.4, col)


def polar(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)


def knob(ident, x, y, r, kind, ends=None, centre_tick=False, tick_len=1.0):
    """Ring, optional end labels (left / right of the travel), optional orange tick at noon."""
    ring(x, y, r, 0.35)
    if centre_tick:
        p1, p2 = polar(x, y, r + 0.5, 0), polar(x, y, r + 0.5 + tick_len, 0)
        line(p1[0], p1[1], p2[0], p2[1], 0.35, ORANGE)
    for lab, a in zip(ends or (), (-KNOB_DEG, KNOB_DEG)):
        lx, ly = polar(x, y, r + 1.6, a)
        text(lab, lx, ly + 1.2, size=SMALL, color=WHITE, weight="bold", spacing=0.0)
    pos[ident] = (x, y)
    ov.append((kind, x, y, r - 1.6))


def jack(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("ACID 303", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("ACID BASS VOICE", W / 2, 10.6, size=2.0, color=GREY, weight="normal")

# control inputs
rect(MARGIN, IN_TOP, W - 2 * MARGIN, IN_BOT - IN_TOP, ZONE)
rect(MARGIN + 0.6, IN_TOP + 0.6, W - 2 * MARGIN - 1.2, IN_BOT - IN_TOP - 1.2, INBOX)
for cx, lab, ident in zip(COL_X, ("V/OCT", "GATE", "ACCENT", "SLIDE"),
                          ("VOCT", "GATE", "ACCENT_IN", "SLIDE_IN")):
    text(lab, cx, IN_Y - 5.3, size=SMALL, color=WHITE, spacing=0.03)
    jack(ident, cx, IN_Y)

# CV strips: header, attenuverter (centre = 0), CV jack
for cx, lab, ident in zip(COL_X, ("CUTOFF", "RESO", "ENV MOD", "SLIDE"),
                          ("CUTOFF", "RES", "ENVMOD", "SLIDETIME")):
    rect(cx - COL_W / 2, CV_TOP, COL_W, CV_BOT - CV_TOP, ZONE)
    text(lab, cx, CV_HEAD_Y, size=SMALL, color=ORANGE, weight="bold", spacing=0.03)
    knob(ident + "_ATT", cx, TRIM_Y, RING_TRIM, "trim", ("-", "+"), centre_tick=True, tick_len=0.8)
    text("CV", cx, CV_JACK_Y - 5.2, size=SMALL, color=CV_COL, spacing=0.0)
    jack(ident + "_CV", cx, CV_JACK_Y)

# VOICE: 3 x 3 controls, name under each knob
rect(MARGIN, VOICE_TOP, W - 2 * MARGIN, VOICE_BOT - VOICE_TOP, ZONE)
grid = [[("TUNING", "TUNE", RING_MED, "mknob"), ("CUTOFF", "CUTOFF", RING_LARGE, "lknob"),
         ("RESONANCE", "RESO", RING_MED, "mknob")],
        [("ENVMOD", "ENV MOD", RING_MED, "mknob"), ("DECAY", "DECAY", RING_MED, "mknob"),
         ("ACCENT", "ACCENT", RING_MED, "mknob")],
        [("SLIDETIME", "SLIDE", RING_MED, "mknob"), None,
         ("VOLUME", "VOLUME", RING_MED, "mknob")]]
for row, y in zip(grid, VY):
    for cell, x in zip(row, VX):
        if cell is None:
            continue
        ident, lab, r, kind = cell
        knob(ident, x, y, r, kind, centre_tick=(ident == "TUNING"))
        main = ident == "CUTOFF"
        text(lab, x, y + (r - RING_MED) * 0.7071 + NAME_DY, size=LABEL if main else SMALL,
             color=ORANGE if main else WHITE, spacing=0.03)

# waveform switch (CKSS: value 0 = lever down = saw, 1 = up = square)
wx, wy = VX[1], VY[2]
pos["WAVEFORM"] = (wx, wy)
ov.append(("switch", wx, wy, 0))
text("SQR", wx + 3.2, wy - 1.7, size=SMALL, color=WHITE, anchor="start", spacing=0.0)
text("SAW", wx + 3.2, wy + 3.2, size=SMALL, color=WHITE, anchor="start", spacing=0.0)
text("WAVE", wx, wy + NAME_DY, size=SMALL, color=WHITE, spacing=0.03)

# outputs: orange box, like PAN's MIX section
rect(MARGIN, OUT_TOP, W - 2 * MARGIN, H - OUT_TOP - 1.2, ZONE)
rect(OUT_X[0] - 7.0, OUT_TOP + 1.4, OUT_X[1] - OUT_X[0] + 14.0, H - OUT_TOP - 3.8, OUTBOX, stroke=ORANGE)
for x, lab, ident in zip(OUT_X, ("OUT", "ENV"), ("OUT", "ENV_OUT")):
    text(lab, x, OUT_Y - 6.0, size=LABEL, color=ORANGE)
    jack(ident, x, OUT_Y)
text("OUTPUTS", W / 2, OUT_Y + 0.8, size=SMALL, color=GREY, weight="normal")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("mknob", "lknob", "trim"):
            if kind == "trim":
                r = 3.0
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "switch":
            out.append('<rect x="%s" y="%s" width="3.4" height="7.4" rx="0.6" fill="#ccc"/>' % (fmt(x - 1.7), fmt(y - 3.7)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Acid303.svg")
    png_out = os.path.join(ROOT, "res", "Acid303.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "acid_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Acid303/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Acid303.svg, %g HP)." % HP,
             "#pragma once", "", "namespace acid303_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace acid303_layout\n")
    with open(os.path.join(ROOT, "src", "Acid303Layout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Acid303.svg, res/Acid303.png (%g x %g mm, %d HP) and src/Acid303Layout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
