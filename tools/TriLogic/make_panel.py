#!/usr/bin/env python3
"""TriLogic panel generator: res/TriLogic.svg + res/TriLogic.png (MetaModule) + src/TriLogicLayout.hpp.

Same visual style as Dyad / Duet / Grease (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/TriLogic/make_panel.py              # writes the three files
    python3 tools/TriLogic/make_panel.py --preview P  # also writes a preview PNG with
                                                      # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout: three identical LFO rows (FREQ with Hz marks, SHAPE with the 7 waveform glyphs around
it, FREQ CV + SHAPE CV inputs, output LEVEL, output + LED), then the LOGIC section:
two rows (LFO 1-2, LFO 2-3) of AND / OR / XOR / MIX outputs.

FREQ marks: the knob position x in [0,1] maps to f = F_MIN * 2^(OCT * g(x)),
g(x) = x (A + x (B + x C)) (see src/TriLogicDsp.hpp), over Rack's +/-0.83*pi knob travel.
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
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, INBOX, OUTBOX = "#17181c", "#1f2127", "#191a1f", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
CV_COL = "#5ec8e5"
FONT = "Segoe UI"

# Must match the DSP (src/TriLogicDsp.hpp) and Rack's RoundKnob travel
F_MIN, F_MAX = 0.01, 2000.0
CURVE = (0.88513051, -0.63711017, 0.75197966)
KNOB_DEG = 0.83 * 180.0

# ------------------------------------------------------------------ layout (mm)
ZONE_TOP, ROW_H, ROW_GAP = 12.8, 27.6, 1.0
CY = 14.6                          # knob centre, from the top of the row zone
FREQ_X, SHAPE_X = 17.5, 45.5
IN_X, LEVEL_X, OUT_X = 63.0, 74.0, 84.6
IN_DY = (-5.4, 7.6)                # FREQ CV / SHAPE CV jacks, relative to CY
RING_LARGE, RING_MED, RING_SMALL = 8.3, 6.5, 5.0
FREQ_LABEL_R = 12.4
ICON_R = 10.6                      # waveform glyphs around SHAPE
LABEL, SMALL = 2.3, 2.0

LOGIC_TOP = ZONE_TOP + 3 * ROW_H + 2 * ROW_GAP + 1.0
LOGIC_X = [27.0, 44.0, 61.0, 78.0]
LOGIC_Y = [LOGIC_TOP + 12.4, LOGIC_TOP + 22.6]

FREQ_MARKS = [(0.01, "0.01"), (0.1, "0.1"), (1, "1Hz"), (10, "10"), (100, "100"), (2000, "2k")]
SHAPES = ["sine", "tri", "rampup", "rampdown", "square", "step", "smooth"]   # DSP order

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


def polar(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)


def knob_to_hz(x):
    a, b, c = CURVE
    return F_MIN * (F_MAX / F_MIN) ** (x * (a + x * (b + x * c)))


def freq_angle(f):
    lo, hi = 0.0, 1.0
    for _ in range(60):
        m = 0.5 * (lo + hi)
        if knob_to_hz(m) < f:
            lo = m
        else:
            hi = m
    return -KNOB_DEG + 2.0 * KNOB_DEG * 0.5 * (lo + hi)


def wave_icon(kind, x, y, w, h, col, sw=0.3):
    """Small waveform glyph centred on (x, y), same phase convention as the DSP."""
    x0, x1, yt, yb = x - w / 2, x + w / 2, y - h / 2, y + h / 2
    xm = x0 + w / 2
    if kind == "sine":
        n = 24
        poly([(x0 + w * i / n, y + (h / 2) * math.cos(2 * math.pi * i / n)) for i in range(n + 1)], sw, col)
    elif kind == "tri":
        poly([(x0, yb), (xm, yt), (x1, yb)], sw, col)
    elif kind == "rampup":
        poly([(x0, yb), (x1, yt), (x1, yb)], sw, col)
    elif kind == "rampdown":
        poly([(x0, yb), (x0, yt), (x1, yb)], sw, col)
    elif kind == "square":
        poly([(x0, yb), (x0, yt), (xm, yt), (xm, yb), (x1, yb)], sw, col)
    elif kind == "step":
        lv = [0.25, 0.9, 0.0, 0.6]
        pts, q = [], w / len(lv)
        for i, v in enumerate(lv):
            yy = yb - v * h
            pts += [(x0 + i * q, yy), (x0 + (i + 1) * q, yy)]
        poly(pts, sw, col)
    elif kind == "smooth":
        lv = [0.25, 0.9, 0.0, 0.6, 0.35]
        n, pts = 32, []
        for i in range(n + 1):
            t = i / n * (len(lv) - 1)
            k = min(int(t), len(lv) - 2)
            u = t - k
            u = u * u * (3 - 2 * u)
            pts.append((x0 + w * i / n, yb - (lv[k] + (lv[k + 1] - lv[k]) * u) * h))
        poly(pts, sw, col)


def knob(ident, x, y, r, kind, col=GREY):
    ring(x, y, r, 0.35, col)
    pos[ident] = (x, y)
    ov.append((kind, x, y, r - 1.6))


def jack(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("TRILOGIC", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("TRIPLE MORPHING LFO + LOGIC", W / 2, 10.6, size=2.0, color=GREY, weight="normal")

for k in range(3):
    n = str(k + 1)
    y0 = ZONE_TOP + k * (ROW_H + ROW_GAP)
    cy = y0 + CY
    rect(1.5, y0, W - 3.0, ROW_H, ZONE)
    text("LFO " + n, 3.4, y0 + 4.4, size=2.8, color=ORANGE, weight="bold", anchor="start", spacing=0.08)

    # FREQ with Hz marks (default = 1 Hz, orange)
    knob("FREQ" + n, FREQ_X, cy, RING_LARGE, "lknob")
    for f, lab in FREQ_MARKS:
        a = freq_angle(f)
        col = ORANGE if f == 1 else WHITE
        p1, p2 = polar(FREQ_X, cy, RING_LARGE + 0.5, a), polar(FREQ_X, cy, RING_LARGE + 1.5, a)
        line(p1[0], p1[1], p2[0], p2[1], 0.35, col)
        lx, ly = polar(FREQ_X, cy, FREQ_LABEL_R + (0.6 if len(lab) > 2 else 0.0), a)
        text(lab, lx, ly + 0.7, size=SMALL, color=col, weight="normal", spacing=0.02)
    text("FREQ", FREQ_X, cy + 12.2, size=LABEL, color=ORANGE)

    # SHAPE with the 7 waveforms at their knob positions
    knob("SHAPE" + n, SHAPE_X, cy, RING_MED, "mknob")
    for i, kind in enumerate(SHAPES):
        a = -KNOB_DEG + 2.0 * KNOB_DEG * i / (len(SHAPES) - 1)
        ix, iy = polar(SHAPE_X, cy, ICON_R, a)
        wave_icon(kind, ix, iy, 3.0, 1.7, WHITE if i % 2 == 0 else "#b4b8c2")
    text("SHAPE", SHAPE_X, cy + 12.4, size=SMALL, color=WHITE, spacing=0.03)

    # CV inputs: FREQ (1 V/oct) and SHAPE
    rect(IN_X - 4.9, y0 + 1.4, 9.8, ROW_H - 2.8, INBOX)
    for (ident, lab, col), dy in zip((("FREQ_IN", "FREQ", CV_COL), ("SHAPE_IN", "SHAPE", WHITE)), IN_DY):
        text(lab, IN_X, cy + dy - 5.4, size=SMALL, color=col)
        jack(ident + n, IN_X, cy + dy)

    # output level (attenuator, also applied to what feeds the logic section)
    knob("LEVEL" + n, LEVEL_X, cy + 0.4, RING_SMALL, "sknob")
    text("LEVEL", LEVEL_X, cy + 9.0, size=SMALL, color=WHITE, spacing=0.03)

    # output, orange box, LED above the label
    rect(OUT_X - 4.9, y0 + 1.4, 9.8, ROW_H - 2.8, OUTBOX, stroke=ORANGE)
    pos["LED" + n] = (OUT_X, cy - 9.0)
    ov.append(("led", OUT_X, cy - 9.0, 0.9))
    text("OUT", OUT_X, cy - 4.6, size=LABEL, color=ORANGE)
    jack("OUT" + n, OUT_X, cy + 3.4)

# LOGIC section
rect(1.5, LOGIC_TOP, W - 3.0, H - LOGIC_TOP - 1.2, ZONE)
text("LOGIC", 3.4, LOGIC_TOP + 4.4, size=2.8, color=ORANGE, weight="bold", anchor="start", spacing=0.08)
rect(LOGIC_X[0] - 6.2, LOGIC_TOP + 6.6, LOGIC_X[-1] - LOGIC_X[0] + 12.4, H - LOGIC_TOP - 8.6,
     OUTBOX, stroke=ORANGE)
for x, lab in zip(LOGIC_X, ("AND", "OR", "XOR", "MIX")):
    text(lab, x, LOGIC_TOP + 4.9, size=LABEL, color=WHITE)
for p, (y, lab) in enumerate(zip(LOGIC_Y, ("LFO 1·2", "LFO 2·3"))):
    text(lab, 12.0, y + 0.8, size=LABEL, color=ORANGE)
    for i, x in enumerate(LOGIC_X):
        jack("LOGIC%d_%d" % (p + 1, i + 1), x, y)

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("sknob", "mknob", "lknob"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3c8"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "TriLogic.svg")
    png_out = os.path.join(ROOT, "res", "TriLogic.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "trilogic_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/TriLogic/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/TriLogic.svg, %g HP)." % HP,
             "#pragma once", "", "namespace trilogic_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace trilogic_layout\n")
    with open(os.path.join(ROOT, "src", "TriLogicLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/TriLogic.svg, res/TriLogic.png (%g x %g mm, %d HP) and src/TriLogicLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
