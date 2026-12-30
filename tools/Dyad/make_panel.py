#!/usr/bin/env python3
"""Dyad panel generator: res/Dyad.svg + res/Dyad.png (MetaModule) + src/DyadLayout.hpp.

Same visual style as Duet / Grease / Recorder (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Dyad/make_panel.py              # writes the three files
    python3 tools/Dyad/make_panel.py --preview P  # also writes a preview PNG with
                                                  # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout: the panel is split vertically, OSC 1 on the left, OSC 2 on the right (same layout,
translated by half the width). Per oscillator: FREQ at the top with Hz marks, FM mode switch
(EXP/LIN) + FM + FINE, then
PROC (-/+) and SHAPE (sine -> target waveform). Each CV knob is tied by a coloured line to its
input jack at the bottom (FM = cyan, PROC = violet, SHAPE = grey). Outputs in an orange box.

FREQ marks: the knob is linear in octaves from 5 Hz to 20 kHz (log2 range 11.966 oct) over
Rack's +/-0.83*pi knob travel, so a frequency f sits at angle
    -149.4 deg + 298.8 deg * log2(f / 5) / log2(4000).
"""
import math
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
C = W / 2                # 45.72: split line, also the x offset of OSC 2
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, INBOX, OUTBOX = "#17181c", "#1f2127", "#191a1f", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FM_COL, PROC_COL = "#5ec8e5", "#c79bff"
FONT = "Segoe UI"

# Must match the DSP (src/Dyad.cpp) and Rack's RoundKnob travel
F_MIN, F_MAX = 5.0, 20000.0
KNOB_DEG = 0.83 * 180.0

# ------------------------------------------------------------------ layout (mm, OSC 1 coordinates)
ZONE_TOP, ZONE_BOT = 12.8, 111.5
HEAD_Y = 17.0
FREQ_XY = (C / 2, 34.5)
ROW2_Y = 61.0                      # FM mode, FM, FINE
ROW3_Y = 78.0                      # PROC, SHAPE
JX = [7.9 + 10.1 * i for i in range(4)]   # input columns: PROC, FM, SHAPE, V/OCT
FINE_X = JX[3]
IN_Z = 93.5
IN_LABEL, IN_JACK = IN_Z + 3.9, IN_Z + 10.8
OUT_Z, OUT_H = 113.0, 13.0         # compact output box: label between the two jacks
OUT_JACK = OUT_Z + OUT_H / 2
OUT_X = [9.0, C - 9.0]
RING_LARGE, RING_SMALL = 8.3, 5.0
FREQ_LABEL_R = 12.6                # short labels; long ones ("5Hz", "20kHz") sit further out
LABEL = 2.3                        # knob / section labels (as on Clap)
SMALL = 2.0                        # jack labels, Hz marks

# (Hz, label) marks around FREQ; the C4 mark is the knob's default position
FREQ_MARKS = [(5, "5Hz"), (20, "20"), (100, "100"), (1000, "1k"), (5000, "5k"), (20000, "20kHz")]
C4 = 261.6256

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


def circle(x, y, r, col, stroke=None, sw=0.3):
    if stroke:
        elems.append('<circle cx="%s" cy="%s" r="%s" fill="none" stroke="%s" stroke-width="%s"/>'
                     % (fmt(x), fmt(y), fmt(r), stroke, sw))
    else:
        elems.append('<circle cx="%s" cy="%s" r="%s" fill="%s"/>' % (fmt(x), fmt(y), fmt(r), col))


def line(x1, y1, x2, y2, sw, col=GREY):
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" d="M%s %sL%s %s"/>'
                 % (col, sw, fmt(x1), fmt(y1), fmt(x2), fmt(y2)))


def poly(pts, sw, col):
    d = "M" + "L".join("%s %s" % (fmt(x), fmt(y)) for x, y in pts)
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
                 'stroke-linejoin="round" d="%s"/>' % (col, sw, d))


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def ring(cx, cy, r, sw, col=GREY, dots=True):
    d = r * 0.70711
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
                 'd="M%s %sA%s %s 0 1 1 %s %s"/>'
                 % (col, sw, fmt(cx - d), fmt(cy + d), fmt(r), fmt(r), fmt(cx + d), fmt(cy + d)))
    if dots:
        circle(cx - d, cy + d, 0.4, col)
        circle(cx + d, cy + d, 0.4, col)


def centre_tick(cx, cy, r, col=ORANGE):  # bipolar knob: neutral position at the top
    line(cx, cy - r - 0.4, cx, cy - r - 1.4, 0.35, col)


def polar(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)


def freq_angle(f):
    return -KNOB_DEG + 2.0 * KNOB_DEG * math.log2(f / F_MIN) / math.log2(F_MAX / F_MIN)


def sign_mark(x, y, plus, col):  # circled - / + (Processing knob)
    circle(x, y, 1.25, None, stroke=col, sw=0.3)
    line(x - 0.65, y, x + 0.65, y, 0.3, col)
    if plus:
        line(x, y - 0.65, x, y + 0.65, 0.3, col)


def wave_icon(kind, x, y, w, h, col, sw=0.35):
    """Small waveform glyph centred on (x, y)."""
    x0, x1, yt, yb = x - w / 2, x + w / 2, y - h / 2, y + h / 2
    if kind == "sine":
        n = 24
        poly([(x0 + w * i / n, y - (h / 2) * math.sin(2 * math.pi * i / n)) for i in range(n + 1)], sw, col)
    elif kind == "saw":       # OSC 1 at 100 %: fast fall, slow rise (rising ramp)
        xm = x0 + w / 2
        poly([(x0, y), (xm, yt), (xm, yb), (x1, y)], sw, col)
    elif kind == "square":    # OSC 2 at 100 %
        q = w / 4
        poly([(x0, y), (x0, yt), (x0 + 2 * q, yt), (x0 + 2 * q, yb), (x1, yb), (x1, y)], sw, col)


def knob(ident, x, y, r, kind, col=GREY, bipolar=False):
    ring(x, y, r, 0.35, col)
    if bipolar:
        centre_tick(x, y, r)
    pos[ident] = (x, y)
    ov.append((kind, x, y, r - 1.0 if kind == "knob" else r - 1.6))


def jack(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("DYAD", C, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("DUAL OSCILLATOR", C, 10.6, size=2.0, color=GREY, weight="normal")
line(C, ZONE_TOP + 1.5, C, OUT_Z + OUT_H - 1.5, 0.25, "#2c2f37")   # split line

for s in (0, 1):
    n = str(s + 1)
    off = s * C
    X = lambda x: x + off
    target = "saw" if s == 0 else "square"

    # zone + header
    rect(X(1.5) if s == 0 else X(1.0), ZONE_TOP, C - 2.5, ZONE_BOT - ZONE_TOP, ZONE)
    text("OSC " + n, X(3.4), HEAD_Y, size=2.8, color=ORANGE, weight="bold", anchor="start", spacing=0.08)
    hy = HEAD_Y - 0.7                 # header glyphs: sine -> target waveform
    wave_icon("sine", X(C - 13.0), hy, 3.0, 1.7, GREY, 0.3)
    line(X(C - 10.6), hy, X(C - 8.6), hy, 0.3, GREY)
    poly([(X(C - 9.2), hy - 0.55), (X(C - 8.6), hy), (X(C - 9.2), hy + 0.55)], 0.3, GREY)
    wave_icon(target, X(C - 5.9), hy, 3.4, 2.0, ORANGE, 0.35)

    # FREQ with Hz marks
    fx, fy = X(FREQ_XY[0]), FREQ_XY[1]
    knob("FREQ" + n, fx, fy, RING_LARGE, "lknob")
    for f, lab in FREQ_MARKS:
        a = freq_angle(f)
        p1, p2 = polar(fx, fy, RING_LARGE + 0.5, a), polar(fx, fy, RING_LARGE + 1.5, a)
        line(p1[0], p1[1], p2[0], p2[1], 0.35, WHITE)
        lx, ly = polar(fx, fy, FREQ_LABEL_R + (1.3 if len(lab) > 3 else 0.0), a)
        text(lab, lx, ly + 0.7, size=SMALL, color=WHITE, weight="normal", spacing=0.02)
    a = freq_angle(C4)
    p1, p2 = polar(fx, fy, RING_LARGE + 0.5, a), polar(fx, fy, RING_LARGE + 1.5, a)
    line(p1[0], p1[1], p2[0], p2[1], 0.35, ORANGE)
    lx, ly = polar(fx, fy, FREQ_LABEL_R - 0.5, a)
    text("C4", lx, ly + 0.6, size=1.7, color=ORANGE, weight="normal", spacing=0.02)
    text("FREQ", fx, fy + 16.4, size=2.6, color=ORANGE)

    # FM (amount, unipolar) and FINE (bipolar)
    fmx = X(JX[1])
    knob("FM" + n, fmx, ROW2_Y, RING_SMALL, "sknob", FM_COL)
    text("FM", fmx, ROW2_Y + RING_SMALL + 2.7, size=LABEL, color=FM_COL)
    line(fmx, ROW2_Y + RING_SMALL + 4.0, fmx, IN_Z, 0.35, FM_COL)
    # FM mode switch (CKSS: value 0 = down = EXP, 1 = up = LIN)
    mx = X(JX[0])
    text("LIN", mx, ROW2_Y - 4.8, size=1.8, color=FM_COL, spacing=0.02)
    text("EXP", mx, ROW2_Y + 6.6, size=1.8, color=FM_COL, spacing=0.02)
    pos["FM_MODE" + n] = (mx, ROW2_Y)
    ov.append(("sw2", mx, ROW2_Y, 0))
    knob("FINE" + n, X(FINE_X), ROW2_Y, RING_SMALL, "sknob", bipolar=True)
    text("FINE", X(FINE_X), ROW2_Y + RING_SMALL + 2.7, size=LABEL)

    # PROC (bipolar, circled - and +)
    px = X(JX[0])
    knob("PROC" + n, px, ROW3_Y, RING_SMALL, "sknob", PROC_COL, bipolar=True)
    sign_mark(px - 3.3, ROW3_Y + 7.4, False, PROC_COL)
    sign_mark(px + 3.3, ROW3_Y + 7.4, True, PROC_COL)
    line(px, ROW3_Y + RING_SMALL + 0.9, px, IN_Z, 0.35, PROC_COL)

    # SHAPE: sine at 0 %, target waveform at 100 %
    sx = X(JX[2])
    knob("SHAPE" + n, sx, ROW3_Y, RING_SMALL, "sknob")
    wave_icon("sine", sx - 5.6, ROW3_Y + 5.6, 2.8, 1.6, GREY)
    wave_icon(target, sx + 5.8, ROW3_Y + 5.6, 3.2, 2.0, ORANGE, 0.4)
    line(sx, ROW3_Y + RING_SMALL + 0.9, sx, IN_Z, 0.35, GREY)

    # inputs
    rect(X(3.0), IN_Z, C - 6.0, ZONE_BOT - IN_Z - 1.5, INBOX)
    for (ident, lab, col), x in zip((("PROC_IN", "PROC", PROC_COL), ("FM_IN", "FM", FM_COL),
                                     ("SHAPE_IN", "SHAPE", WHITE), ("VOCT_IN", "V/OCT", WHITE)), JX):
        text(lab, X(x), IN_LABEL, size=SMALL, color=col)
        jack(ident + n, X(x), IN_JACK)

    # outputs: one orange box per oscillator, both jacks carry the same signal
    rect(X(3.0), OUT_Z, C - 6.0, OUT_H, OUTBOX, stroke=ORANGE)
    text("OSC %s OUT" % n, X(C / 2), OUT_JACK - 0.9, size=LABEL, color=ORANGE)
    line(X(OUT_X[0]) + 4.8, OUT_JACK + 1.6, X(OUT_X[1]) - 4.8, OUT_JACK + 1.6, 0.35, ORANGE)
    for i, x in enumerate(OUT_X):
        jack("OUT%d_%s" % (i + 1, n), X(x), OUT_JACK)

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("knob", "sknob", "lknob"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Dyad.svg")
    png_out = os.path.join(ROOT, "res", "Dyad.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "dyad_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Dyad/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Dyad.svg, %g HP)." % HP,
             "#pragma once", "", "namespace dyad_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace dyad_layout\n")
    with open(os.path.join(ROOT, "src", "DyadLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Dyad.svg, res/Dyad.png (%g x %g mm, %d HP) and src/DyadLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
