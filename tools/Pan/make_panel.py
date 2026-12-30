#!/usr/bin/env python3
"""PAN panel generator: res/Pan.svg + res/Pan.png (MetaModule) + src/PanLayout.hpp.

Same visual style as TriLogic (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Pan/make_panel.py              # writes the three files
    python3 tools/Pan/make_panel.py --preview P  # also writes a preview PNG with
                                                 # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout: four identical vertical channel strips (inputs A and B, X-FADE knob + CV,
PAN knob + CV), then the MIX section at the bottom: stereo outputs L / R with their LEDs.
"""
import math
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 16
W = round(HP * 5.08, 2)  # 81.28 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, INBOX, OUTBOX = "#17181c", "#1f2127", "#191a1f", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
CV_COL = "#5ec8e5"
FONT = "Segoe UI"

KNOB_DEG = 0.83 * 180.0  # Rack's RoundKnob travel

# ------------------------------------------------------------------ layout (mm)
N = 4
MARGIN, COL_GAP = 1.5, 1.0
COL_PITCH = (W - 2 * MARGIN + COL_GAP) / N
COL_W = COL_PITCH - COL_GAP
COL_X = [MARGIN + i * COL_PITCH + COL_W / 2 for i in range(N)]   # strip centres

ZONE_TOP, ZONE_BOT = 12.8, 105.0
IN_DX = 4.75                       # A / B jacks at centre -/+ IN_DX
IN_Y = 27.4
XF_Y, XF_CV_Y = 43.0, 60.8
PAN_Y, PAN_CV_Y = 77.4, 96.6
RING_LARGE, RING_MED = 8.0, 6.5
LABEL, SMALL = 2.3, 2.0

MIX_TOP = ZONE_BOT + 1.0
MIX_Y = MIX_TOP + 12.6             # output jacks
OUT_X = [W / 2 - 13.0, W / 2 + 13.0]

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


def knob(ident, x, y, r, kind, ends, centre_tick=True):
    """Ring, end labels (left / right of the travel) and an orange tick at noon (default)."""
    ring(x, y, r, 0.35)
    if centre_tick:
        p1, p2 = polar(x, y, r + 0.5, 0), polar(x, y, r + 1.5, 0)
        line(p1[0], p1[1], p2[0], p2[1], 0.35, ORANGE)
    for lab, a in zip(ends, (-KNOB_DEG, KNOB_DEG)):
        lx, ly = polar(x, y, r + 1.9, a)
        text(lab, lx, ly + 1.4, size=SMALL, color=WHITE, weight="bold", spacing=0.0)
    pos[ident] = (x, y)
    ov.append((kind, x, y, r - 1.6))


def jack(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("PAN", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("QUAD CROSSFADE + PANNING MIXER", W / 2, 10.6, size=2.0, color=GREY, weight="normal")

for k in range(N):
    n = str(k + 1)
    cx = COL_X[k]
    x0 = cx - COL_W / 2
    rect(x0, ZONE_TOP, COL_W, ZONE_BOT - ZONE_TOP, ZONE)
    text(n, cx, ZONE_TOP + 4.6, size=3.2, color=ORANGE, weight="bold", spacing=0.0)

    # audio inputs A / B
    rect(x0 + 0.6, ZONE_TOP + 6.2, COL_W - 1.2, IN_Y + 5.0 - (ZONE_TOP + 6.2), INBOX)
    for lab, dx in (("A", -IN_DX), ("B", IN_DX)):
        text(lab, cx + dx, IN_Y - 5.3, size=LABEL, color=WHITE, spacing=0.0)
        jack("IN_" + lab + n, cx + dx, IN_Y)

    # X-FADE (A -> B) and its CV
    knob("XFADE" + n, cx, XF_Y, RING_MED, "mknob", ("A", "B"))
    text("X-FADE", cx, XF_Y + 11.0, size=SMALL, color=WHITE, spacing=0.03)
    text("CV", cx - 7.0, XF_CV_Y + 0.7, size=SMALL, color=CV_COL, spacing=0.0)
    jack("XFADE_CV" + n, cx, XF_CV_Y)

    # PAN (L -> R) and its CV
    knob("PAN" + n, cx, PAN_Y, RING_LARGE, "lknob", ("L", "R"))
    text("PAN", cx, PAN_Y + 11.0, size=LABEL, color=ORANGE)
    text("CV", cx - 7.0, PAN_CV_Y + 0.7, size=SMALL, color=CV_COL, spacing=0.0)
    jack("PAN_CV" + n, cx, PAN_CV_Y)

# MIX section: stereo outputs, orange box, LED above each jack
rect(MARGIN, MIX_TOP, W - 2 * MARGIN, H - MIX_TOP - 1.2, ZONE)
text("MIX", 3.4, MIX_TOP + 4.4, size=2.8, color=ORANGE, weight="bold", anchor="start", spacing=0.08)
rect(OUT_X[0] - 7.0, MIX_TOP + 1.4, OUT_X[1] - OUT_X[0] + 14.0, H - MIX_TOP - 3.8, OUTBOX, stroke=ORANGE)
for x, lab in zip(OUT_X, ("L", "R")):
    pos["LED_" + lab] = (x - 5.6, MIX_Y - 7.6)
    ov.append(("led", x - 5.6, MIX_Y - 7.6, 0.9))
    text("OUT " + lab, x, MIX_Y - 6.8, size=LABEL, color=ORANGE)
    jack("OUT_" + lab, x, MIX_Y)
text("STEREO", W / 2, MIX_Y + 0.8, size=SMALL, color=GREY, weight="normal")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("mknob", "lknob"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3c8"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Pan.svg")
    png_out = os.path.join(ROOT, "res", "Pan.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "pan_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Pan/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Pan.svg, %g HP)." % HP,
             "#pragma once", "", "namespace pan_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace pan_layout\n")
    with open(os.path.join(ROOT, "src", "PanLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Pan.svg, res/Pan.png (%g x %g mm, %d HP) and src/PanLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
