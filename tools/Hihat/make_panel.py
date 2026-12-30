#!/usr/bin/env python3
"""HiHat panel generator: res/HiHat.svg + res/HiHat.png (MetaModule) + src/HiHatLayout.hpp.

Same visual style as Clap (dark background, orange title, grey rings, CV zone and
I/O zone at the bottom). Text is written as <text> then converted to outlines by
Inkscape (MetaModule and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/Hihat/make_panel.py              # writes the three files
    python3 tools/Hihat/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 12
W = round(HP * 5.08, 2)  # 60.96 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
COL3 = [11.0, W / 2, W - 11.0]     # CH column, common column, OH column
ROW_A, ROW_B, ROW_C, ROW_D = 23.0, 37.5, 52.0, 65.5
RING_BIG, RING_SMALL = 6.0, 5.0
LABEL_BIG, LABEL_SMALL = 7.9, 6.7  # label baseline below the control centre

CV_Z, CV_H = 74.5, 31.0            # CV zone
CV_COLS = [9.0, 23.0, W - 23.0, W - 9.0]
CV_ROW1, CV_ROW2 = (80.5, 88.6), (95.0, 103.1)  # (jack y, label baseline)
IO_Z, IO_H = 107.5, 19.0           # I/O zone
IO_LABEL, IO_JACK = IO_Z + 3.4, IO_Z + 10.6
IO_COLS = [8.0, 19.5, 31.5, 42.75, 54.0]

# big knobs: id -> (label, column, row)
BIG = [
    ("CH_TUNE", "TUNE", 0, ROW_A), ("CH_DECAY", "DECAY", 0, ROW_B), ("CH_LEVEL", "LEVEL", 0, ROW_C),
    ("OH_TUNE", "TUNE", 2, ROW_A), ("OH_DECAY", "DECAY", 2, ROW_B), ("OH_LEVEL", "LEVEL", 2, ROW_C),
]
SMALL = [("TONE", "TONE", COL3[1], ROW_A), ("METAL", "METAL", COL3[1], ROW_B), ("GRIT", "GRIT", COL3[1], ROW_C),
         ("ACCENT", "ACCENT", COL3[1] - 7.0, ROW_D)]
BUTTONS = [("CH_BTN", "CH", COL3[0]), ("OH_BTN", "OH", COL3[2])]
CHOKE_X = COL3[1] + 7.0
CV1 = [("CH_VOCT", "CH V/OCT"), ("CH_DECAY_CV", "CH DECAY"), ("OH_DECAY_CV", "OH DECAY"), ("OH_VOCT", "OH V/OCT")]
CV2 = [("CH_VEL", "CH VEL", CV_COLS[0]), ("ACCENT_IN", "ACCENT", COL3[1]), ("OH_VEL", "OH VEL", CV_COLS[3])]
IO = [("CH_TRIG", "CH TRIG"), ("OH_TRIG", "OH TRIG"), ("CH_OUT", "CH"), ("OH_OUT", "OH"), ("MIX_OUT", "MIX")]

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


def line(x1, y1, x2, y2, sw, col=GREY):
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" d="M%s %sL%s %s"/>'
                 % (col, sw, fmt(x1), fmt(y1), fmt(x2), fmt(y2)))


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
rect(2.0, CV_Z, W - 4.0, CV_H, ZONE)
rect(2.0, IO_Z, W - 4.0, IO_H, ZONE)
rect(IO_COLS[2] - 6.0, IO_Z + 0.7, IO_COLS[4] - IO_COLS[2] + 12.0, IO_H - 1.4, OUTBOX, stroke=ORANGE)

text("HI-HAT", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("CLOSED + OPEN", W / 2, 10.6, size=2.0, color=GREY, weight="normal")
text("CLOSED", COL3[0], 15.4, size=2.1, color=ORANGE)
text("OPEN", COL3[2], 15.4, size=2.1, color=ORANGE)
line(COL3[0] + 8.6, 14.7, COL3[2] - 8.6, 14.7, 0.25)

for ident, name, c, y in BIG:
    x = COL3[c]
    ring(x, y, RING_BIG, 0.35)
    text(name, x, y + LABEL_BIG)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, 5.1))

for ident, name, x, y in SMALL:
    ring(x, y, RING_SMALL, 0.3)
    text(name, x, y + LABEL_SMALL, size=2.0 if len(name) <= 5 else 1.8)
    pos[ident] = (x, y)
    ov.append(("sknob", x, y, 4.0))
# TONE is bipolar: mark the centre (neutral = 909)
line(COL3[1], ROW_A - RING_SMALL - 0.4, COL3[1], ROW_A - RING_SMALL - 1.4, 0.35, ORANGE)

for ident, name, x in BUTTONS:
    circle(x, ROW_D, 4.3, ZONE)
    text(name, x, ROW_D + LABEL_SMALL, size=2.0, color=ORANGE)
    pos[ident] = (x, ROW_D)
    ov.append(("button", x, ROW_D, 3.0))
    led = ident.replace("_BTN", "_LED")
    lx = x - 5.2 if ident == "CH_BTN" else x + 5.2  # LEDs on the outer side
    pos[led] = (lx, ROW_D - 3.6)
    ov.append(("led", lx, ROW_D - 3.6, 0.9))

# CHOKE switch (CKSS: value 1 = up = ON)
text("ON", CHOKE_X + 2.6, ROW_D - 2.4, size=1.7, color=GREY, anchor="start")
text("OFF", CHOKE_X + 2.6, ROW_D + 3.0, size=1.7, color=GREY, anchor="start")
text("CHOKE", CHOKE_X, ROW_D + LABEL_SMALL, size=1.8)
pos["CHOKE"] = (CHOKE_X, ROW_D)
ov.append(("sw2", CHOKE_X, ROW_D, 0))

# CV zone
for (ident, name), x in zip(CV1, CV_COLS):
    pos[ident] = (x, CV_ROW1[0])
    ov.append(("jack", x, CV_ROW1[0], 4.2))
    text(name, x, CV_ROW1[1], size=1.75)
for ident, name, x in CV2:
    pos[ident] = (x, CV_ROW2[0])
    ov.append(("jack", x, CV_ROW2[0], 4.2))
    text(name, x, CV_ROW2[1], size=1.75)

# I/O zone
for (ident, name), x in zip(IO, IO_COLS):
    out = ident.endswith("_OUT")
    text(name, x, IO_LABEL, size=1.75 if len(name) > 4 else 2.0, color=ORANGE if out else WHITE)
    pos[ident] = (x, IO_JACK)
    ov.append(("jack", x, IO_JACK, 4.2))

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind in ("knob", "sknob"):
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.2"/>' % (fmt(x), fmt(y), r))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ffd040"/>' % (fmt(x), fmt(y), r))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "HiHat.svg")
    png_out = os.path.join(ROOT, "res", "HiHat.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "hihat_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Hihat/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/HiHat.svg, %g HP)." % HP,
             "#pragma once", "", "namespace hihat_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace hihat_layout\n")
    with open(os.path.join(ROOT, "src", "HiHatLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/HiHat.svg, res/HiHat.png (%g x %g mm, %d HP) and src/HiHatLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
