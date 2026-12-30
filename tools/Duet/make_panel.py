#!/usr/bin/env python3
"""Duet panel generator: res/Duet.svg + res/Duet.png (MetaModule) + src/DuetLayout.hpp.

Same visual style as Grease / Clap / HiHat (dark background, orange title, grey rings, zones).
Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Duet/make_panel.py              # writes the three files
    python3 tools/Duet/make_panel.py --preview P  # also writes a preview PNG with
                                                  # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout: OSC 1 on the left, OSC 2 mirrored on the right; shared controls (attenuverters,
FM MODE) in the row above the input jacks; outputs at the bottom. The sync source of each
oscillator is written next to its SYNC switch (OSC 1 <- SYNC input, OSC 2 <- OSC 1).
Switch conventions (Rack): CKSSThree value 0 = down, 2 = up.
"""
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
C = W / 2
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
# Left-section coordinates; OSC 2 uses x -> W - x.
ZONE_TOP, ZONE_BOT = 12.8, 72.8
ALGO_XY = (8.0, 26.0)
PARAM_XY = (26.0, 28.0)
ROW2_Y = 47.0                      # OCT, TUNE
ROW2_X = [10.0, 27.0]
ROW3_Y = 63.0                      # SYNC switch + sync LED + source caption
SYNC_X = 8.0
SYNC_LED = (20.5, 59.5)
SYNC_SRC_X = 28.5                  # centre of the "from ..." caption
RING_LARGE, RING_BIG, RING_SMALL, RING_TRIM = 8.3, 6.0, 5.0, 4.0

GLOBAL_Y = 80.0                    # attenuverters + FM MODE
IN_Z, IN_H = 88.0, 17.0
IN_LABEL, IN_JACK, IN_HINT = IN_Z + 3.3, IN_Z + 10.0, IN_Z + 15.6
IN_X = [5.6 + 10.0 * i for i in range(8)]
OUT_Z, OUT_H = 106.5, 20.5
OUT_LABEL, OUT_JACK = OUT_Z + 3.5, OUT_Z + 11.0
OUT_X = [12.0, 31.0, W - 31.0, W - 12.0]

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


def ring(cx, cy, r, sw, col=GREY, dots=True):
    d = r * 0.70711
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
                 'd="M%s %sA%s %s 0 1 1 %s %s"/>'
                 % (col, sw, fmt(cx - d), fmt(cy + d), fmt(r), fmt(r), fmt(cx + d), fmt(cy + d)))
    if dots:
        circle(cx - d, cy + d, 0.4, GREY)
        circle(cx + d, cy + d, 0.4, GREY)


def centre_tick(cx, cy, r):  # bipolar knob: neutral position at the top
    line(cx, cy - r - 0.4, cx, cy - r - 1.4, 0.35, ORANGE)


def line(x1, y1, x2, y2, sw, col=GREY):
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" d="M%s %sL%s %s"/>'
                 % (col, sw, fmt(x1), fmt(y1), fmt(x2), fmt(y2)))


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def knob(ident, label, x, y, r, kind, bipolar=False, size=1.9, color=WHITE):
    ring(x, y, r, 0.35)
    if bipolar:
        centre_tick(x, y, r)
    text(label, x, y + r + 2.1, size=size, color=color)
    pos[ident] = (x, y)
    ov.append((kind, x, y, r - 1.2))


def switch(ident, label, x, y, names, side):
    """names from top to bottom; side = +1 labels on the right, -1 on the left."""
    dys = (-2.2, 3.1) if len(names) == 2 else (-3.0, 0.7, 4.4)
    for s, dy in zip(names, dys):
        text(s, x + 2.6 * side, y + dy, size=1.45, color=GREY, anchor="start" if side > 0 else "end",
             spacing=0.02)
    text(label, x, y + 7.6, size=1.9)
    pos[ident] = (x, y)
    ov.append(("sw%d" % len(names), x, y, 0))


def led(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("led", x, y, 0.9))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("DUET", C, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("DUAL VCO", C, 10.6, size=1.9, color=GREY, weight="normal")

for s in (0, 1):
    n = str(s + 1)
    X = (lambda x: x) if s == 0 else (lambda x: W - x)
    side = 1 if s == 0 else -1
    rect(1.5 if s == 0 else C + 1.0, ZONE_TOP, C - 2.5, ZONE_BOT - ZONE_TOP, ZONE)
    text("OSC " + n, X(3.2), ZONE_TOP + 3.6, size=2.4, color=ORANGE, weight="bold",
         anchor="start" if s == 0 else "end", spacing=0.08)

    knob("ALGO" + n, "ALGO", X(ALGO_XY[0]), ALGO_XY[1], RING_BIG, "knob")
    knob("PARAM" + n, "PARAM", X(PARAM_XY[0]), PARAM_XY[1], RING_LARGE, "lknob", size=2.3, color=ORANGE)

    knob("OCT" + n, "OCT", X(ROW2_X[0]), ROW2_Y, RING_BIG, "knob", bipolar=True)
    knob("TUNE" + n, "TUNE", X(ROW2_X[1]), ROW2_Y, RING_BIG, "knob", bipolar=True)

    switch("SYNC" + n, "SYNC", X(SYNC_X), ROW3_Y, ["SOFT", "HARD", "OFF"], side)
    led("SYNC_LED" + n, X(SYNC_LED[0]), SYNC_LED[1])
    text("SYNC FROM", X(SYNC_SRC_X), ROW3_Y + 0.4, size=1.45, color=GREY, weight="normal", spacing=0.02)
    text("SYNC IN" if s == 0 else "OSC 1", X(SYNC_SRC_X), ROW3_Y + 3.4, size=1.9,
         color=WHITE if s == 0 else ORANGE)


# Shared row: PARAM CV attenuverters above their jacks, FM amount above FM, FM MODE
for ident, x in (("PARAM_ATT1", IN_X[1]), ("FM_ATT", IN_X[3]), ("PARAM_ATT2", IN_X[6])):
    ring(x, GLOBAL_Y, RING_TRIM, 0.3)
    centre_tick(x, GLOBAL_Y, RING_TRIM)
    text("FM AMT" if ident == "FM_ATT" else "CV AMT", x, GLOBAL_Y + 6.4, size=1.6)
    pos[ident] = (x, GLOBAL_Y)
    ov.append(("trim", x, GLOBAL_Y, 3.0))
switch("FM_MODE", "FM MODE", 25.2, GLOBAL_Y, ["VCA", "LIN", "TZ"], 1)

# Inputs
rect(1.5, IN_Z, W - 3.0, IN_H, ZONE)
IN = [("VOCT1_IN", "V/OCT", ""), ("PARAM1_IN", "PARAM", "OUT 2"), ("ALGO1_IN", "ALGO", ""),
      ("FM_IN", "FM", ""), ("SYNC_IN", "SYNC", "> OSC 1"), ("ALGO2_IN", "ALGO", ""),
      ("PARAM2_IN", "PARAM", "OUT 1"), ("VOCT2_IN", "V/OCT", "V/OCT 1")]
for (ident, name, hint), x in zip(IN, IN_X):
    text(name, x, IN_LABEL, size=1.7)
    if hint:
        text(hint, x, IN_HINT, size=1.25, color=GREY, weight="normal", spacing=0.02)
    pos[ident] = (x, IN_JACK)
    ov.append(("jack", x, IN_JACK, 4.2))

# Outputs (dark box, orange labels) with signal LEDs
rect(1.5, OUT_Z, W - 3.0, OUT_H, ZONE)
rect(4.0, OUT_Z + 0.8, W - 8.0, OUT_H - 1.6, OUTBOX, stroke=ORANGE)
OUT = [("OUT1_OUT", "OUT 1", "OUT1_LED"), ("SUB_OUT", "SUB", "SUB_LED"),
       ("MIX_OUT", "MIX", None), ("OUT2_OUT", "OUT 2", "OUT2_LED")]
for (ident, name, ledid), x in zip(OUT, OUT_X):
    text(name, x, OUT_LABEL, size=1.9, color=ORANGE)
    pos[ident] = (x, OUT_JACK)
    ov.append(("jack", x, OUT_JACK, 4.2))
    if ledid:
        led(ledid, x + 6.0, OUT_JACK - 4.6)

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("knob", "sknob", "lknob", "trim"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ff3020"/>' % (fmt(x), fmt(y), fmt(r)))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
        elif kind == "sw3":
            out.append('<rect x="%s" y="%s" width="3.6" height="9.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 4.7)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Duet.svg")
    png_out = os.path.join(ROOT, "res", "Duet.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "duet_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Duet/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Duet.svg, %g HP)." % HP,
             "#pragma once", "", "namespace duet_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace duet_layout\n")
    with open(os.path.join(ROOT, "src", "DuetLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Duet.svg, res/Duet.png (%g x %g mm, %d HP) and src/DuetLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
