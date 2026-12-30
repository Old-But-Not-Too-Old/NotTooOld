#!/usr/bin/env python3
"""GrooveDrums panel generator: res/GrooveDrums.svg + res/GrooveDrums.png (MetaModule)
+ src/GrooveDrumsLayout.hpp.

Same visual style as Clap / Kick1. Text is written as <text> then converted to outlines by
Inkscape (MetaModule and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path).

Usage:
    python3 tools/GrooveDrums/make_panel.py              # writes the three files
    python3 tools/GrooveDrums/make_panel.py --preview P  # also writes a preview PNG with
                                                         # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.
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
PNG_HEIGHT = 240

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
GX = 12.5                         # global column centre
GX1, GX2 = 7.4, 17.6              # global sub-columns
COLS = [  # (id, label, centre x, column left, column right, accent colour)
    ("KICK", "KICK", 34.0, 23.6, 44.4, "#ff7a2f"),
    ("SNARE", "SNARE", 56.0, 45.6, 66.4, "#4da3ff"),
    ("CLAP", "CLAP", 78.0, 67.6, 88.4, "#c77dff"),
    ("HATS", "HATS", 104.6, 89.6, 119.6, "#52c48a"),
]
HAT_X = (97.6, 111.6)             # CH, OH sub-columns

Y_NAME, Y_LED = 12.6, 17.2
Y_VARIANT, Y_VARIATION = 26.0, 43.0
Y_TRIM1, Y_TRIM2 = 58.5, 70.5
Y_CV = 84.0
Y_GATE, Y_ACC = 103.0, 117.0
COL_TOP, COL_BOT = 9.4, 123.8
CV_Z, CV_H = 77.6, 15.0           # CV row zone
IO_Z = 94.2                       # jacks zone (inputs left, outputs right)
RING_BIG, RING_SMALL, RING_TRIM = 6.0, 5.0, 3.9
LABEL_BIG, LABEL_SMALL, LABEL_TRIM, LABEL_JACK = 7.9, 6.7, 5.7, 6.8

# ------------------------------------------------------------------ helpers


def fmt(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


elems, ov, pos = [], [], {}


def text(s, x, y, size=2.1, color=WHITE, weight="600", anchor="middle", spacing=0.06):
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


def rect(x, y, w, h, fill, rx=1.2, stroke=None, opacity=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    op = ' fill-opacity="%s"' % opacity if opacity else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, op, st))


def big_knob(ident, x, y, label):
    ring(x, y, RING_BIG, 0.35)
    text(label, x, y + LABEL_BIG, size=2.1)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, 5.1))


def small_knob(ident, x, y, label):
    ring(x, y, RING_SMALL, 0.3)
    text(label, x, y + LABEL_SMALL, size=1.9)
    pos[ident] = (x, y)
    ov.append(("sknob", x, y, 4.0))


def trim(ident, x, y, label):
    ring(x, y, RING_TRIM, 0.3, dots=False)
    text(label, x, y + LABEL_TRIM, size=1.7)
    pos[ident] = (x, y)
    ov.append(("trim", x, y, 3.0))


def jack(ident, x, y, label, color=WHITE, size=1.7, above=False):
    text(label, x, y - 5.0 if above else y + LABEL_JACK, size=size, color=color)
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


def led(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("led", x, y, 0.9))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("GROOVE DRUMS", W / 2, 6.6, size=3.6, color=ORANGE, weight="bold", spacing=0.12)

# global column
rect(2.0, COL_TOP, 21.0, COL_BOT - COL_TOP, ZONE)
text("MASTER", GX, Y_NAME, size=2.2, color=GREY)
small_knob("TEMPO", GX, Y_VARIANT, "TEMPO")
led("CLOCK_LED", GX + 7.6, Y_VARIANT - 4.6)
big_knob("STYLE", GX, Y_VARIATION, "STYLE")
trim("HUMANIZE", GX, Y_TRIM1, "HUMANIZE")
trim("RATE", GX, Y_TRIM2, "RATE")
jack("STYLE_CV", GX1, Y_CV, "STYLE")
jack("FILL", GX2, Y_CV, "FILL")
rect(3.0, IO_Z, 19.0, COL_BOT - IO_Z - 0.8, OUTBOX, stroke=GREY)
jack("CLOCK", GX, Y_GATE, "CLOCK", above=True)
jack("RESET", GX, Y_ACC, "RESET", above=True)

# instrument columns
for ident, name, cx, x0, x1, col in COLS:
    rect(x0, COL_TOP, x1 - x0, COL_BOT - COL_TOP, ZONE)
    rect(x0, COL_TOP, x1 - x0, 4.6, col, opacity="0.28")
    text(name, cx, Y_NAME, size=2.4, color=WHITE, weight="bold")
    small_knob(ident + "_VARIANT", cx, Y_VARIANT, "VARIANT")
    big_knob(ident + "_VARIATION", cx, Y_VARIATION, "VARIATION")
    trim(ident + "_SHIFT", cx - 5.0, Y_TRIM1, "SHIFT")
    trim(ident + "_LEN", cx + 5.0, Y_TRIM1, "LEN")
    trim(ident + "_GATELEN", cx, Y_TRIM2, "GATE")
    jack(ident + "_VAR_CV", cx, Y_CV, "VAR CV")
    rect(x0 + 0.8, IO_Z, x1 - x0 - 1.6, COL_BOT - IO_Z - 0.8, OUTBOX, stroke=col)
    if ident == "HATS":
        for sub, hx in zip(("CH", "OH"), HAT_X):
            led(sub + "_LED", hx, Y_LED)
            text(sub, hx + 2.6, Y_LED + 0.7, size=1.7, color=GREY, anchor="start")
            jack(sub + "_GATE_OUT", hx, Y_GATE, sub + " GATE", color=col, above=True)
            jack(sub + "_ACC_OUT", hx, Y_ACC, sub + " ACC", color=col, above=True)
    else:
        led(ident + "_LED", cx, Y_LED)
        jack(ident + "_GATE_OUT", cx, Y_GATE, "GATE", color=col, above=True)
        jack(ident + "_ACC_OUT", cx, Y_ACC, "ACCENT", color=col, above=True)

for mx in (7.5, W - 7.5):
    for my in (3.0, H - 3.0):
        circle(mx, my, 1.6, "#0d0e10")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("knob", "sknob", "trim"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ffd040"/>' % (fmt(x), fmt(y), r))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "GrooveDrums.svg")
    png_out = os.path.join(ROOT, "res", "GrooveDrums.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "groove_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/GrooveDrums/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/GrooveDrums.svg, %g HP)." % HP,
             "#pragma once", "", "namespace groove_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace groove_layout\n")
    with open(os.path.join(ROOT, "src", "GrooveDrumsLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/GrooveDrums.svg, res/GrooveDrums.png (%g x %g mm, %d HP) and src/GrooveDrumsLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
