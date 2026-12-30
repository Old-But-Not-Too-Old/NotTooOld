#!/usr/bin/env python3
"""Grease panel generator: res/Grease.svg + res/Grease.png (MetaModule) + src/GreaseLayout.hpp.

Same visual style as Clap / HiHat (dark background, orange title, grey rings, CV zone and
I/O zone at the bottom). Text is written as <text> then converted to outlines by
Inkscape (MetaModule and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Grease/make_panel.py              # writes the three files
    python3 tools/Grease/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 8
W = round(HP * 5.08, 2)  # 40.64 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
COL2 = [10.5, W - 10.5]            # two knob columns
COL3 = [7.5, W / 2, W - 7.5]       # three columns (commands, CV jacks)
DRIVE_Y = 25.0
ROWS = [47.0, 65.5]                # TONE/COLOR, MIX/LEVEL
CMD_Y = 82.0                       # DRIVE CV attenuverter (above the DRIVE CV jack)
RING_LARGE, RING_BIG, RING_SMALL = 8.3, 6.0, 4.0
LABEL_BIG, LABEL_CMD = 7.9, 6.9    # label baseline below the control centre

CV_Z, CV_H = 91.5, 15.0            # CV zone: label on top, jack below
CV_LABEL, CV_JACK = CV_Z + 3.3, CV_Z + 10.0
IO_Z, IO_H = 108.0, 19.0           # I/O zone
IO_LABEL, IO_JACK = IO_Z + 3.4, IO_Z + 10.6
IO_COLS = [6.4, 15.4, 25.24, 34.24]

KNOBS = [("TONE", "TONE", 0, 0), ("COLOR", "COLOR", 1, 0),
         ("MIX", "MIX", 0, 1), ("LEVEL", "LEVEL", 1, 1)]
CV = [("DRIVE_CV", "DRIVE CV"), ("TONE_CV", "TONE CV"), ("MIX_CV", "MIX CV")]
IO = [("IN_L", "IN L"), ("IN_R", "IN R"), ("OUT_L", "OUT L"), ("OUT_R", "OUT R")]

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
rect(1.5, CV_Z, W - 3.0, CV_H, ZONE)
rect(1.5, IO_Z, W - 3.0, IO_H, ZONE)
rect(IO_COLS[2] - 4.6, IO_Z + 0.7, IO_COLS[3] - IO_COLS[2] + 9.2, IO_H - 1.4, OUTBOX, stroke=ORANGE)

text("GREASE", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("WARM OVERDRIVE", W / 2, 10.6, size=1.9, color=GREY, weight="normal")

# DRIVE: large knob, clip LED on the right
ring(W / 2, DRIVE_Y, RING_LARGE, 0.4)
text("DRIVE", W / 2, DRIVE_Y + RING_LARGE + 2.6, size=2.4, color=ORANGE)
pos["DRIVE"] = (W / 2, DRIVE_Y)
ov.append(("knob", W / 2, DRIVE_Y, 6.4))
led = (W - 4.2, DRIVE_Y - 7.0)
pos["DRIVE_LED"] = led
ov.append(("led", led[0], led[1], 0.9))
text("CLIP", led[0], led[1] + 3.3, size=1.5, color=GREY)

for ident, name, c, r in KNOBS:
    x, y = COL2[c], ROWS[r]
    ring(x, y, RING_BIG, 0.35)
    text(name, x, y + LABEL_BIG, size=2.0 if len(name) <= 6 else 1.75)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, 5.1))

# TONE is bipolar: mark the centre (neutral)
line(COL2[0], ROWS[0] - RING_BIG - 0.4, COL2[0], ROWS[0] - RING_BIG - 1.4, 0.35, ORANGE)
# End-of-travel captions
d = RING_BIG * 0.70711


def ends(x, y, left, right):
    text(left, x - d - 0.6, y + d + 2.4, size=1.4, color=GREY)
    text(right, x + d + 0.6, y + d + 2.4, size=1.4, color=GREY)


ends(COL2[0], ROWS[0], "DARK", "BRIGHT")
ends(COL2[1], ROWS[0], "TIGHT", "FAT")
ends(COL2[0], ROWS[1], "DRY", "WET")

# DRIVE CV attenuverter, above the DRIVE CV jack
x0 = COL3[0]
ring(x0, CMD_Y, RING_SMALL, 0.3)
text("ATTEN", x0, CMD_Y + LABEL_CMD, size=1.8)
pos["DRIVE_ATTEN"] = (x0, CMD_Y)
ov.append(("sknob", x0, CMD_Y, 3.0))

# CV zone
for (ident, name), x in zip(CV, COL3):
    text(name, x, CV_LABEL, size=1.6)
    pos[ident] = (x, CV_JACK)
    ov.append(("jack", x, CV_JACK, 4.2))

# I/O zone
for (ident, name), x in zip(IO, IO_COLS):
    out = ident.startswith("OUT")
    text(name, x, IO_LABEL, size=1.75, color=ORANGE if out else WHITE)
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
            out.append('<circle cx="%s" cy="%s" r="1.6" fill="#ffd040"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ff3020"/>' % (fmt(x), fmt(y), r))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Grease.svg")
    png_out = os.path.join(ROOT, "res", "Grease.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "grease_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Grease/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Grease.svg, %g HP)." % HP,
             "#pragma once", "", "namespace grease_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace grease_layout\n")
    with open(os.path.join(ROOT, "src", "GreaseLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Grease.svg, res/Grease.png (%g x %g mm, %d HP) and src/GreaseLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
