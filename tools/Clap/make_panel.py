#!/usr/bin/env python3
"""Clap panel generator: res/Clap.svg + res/Clap.png (MetaModule) + src/ClapLayout.hpp.

Same visual style as Kick1 (dark background, orange title, grey rings, CV zone and
I/O zone at the bottom). Text is written as <text> then converted to outlines by
Inkscape (MetaModule and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/Clap/make_panel.py              # writes the three files
    python3 tools/Clap/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 10
W = round(HP * 5.08, 2)  # 50.8 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
COL3 = [10.0, 25.4, 40.8]          # big knobs / CV zone columns
COL4 = [8.2, 19.6, 31.0, 42.6]     # small knobs / I/O jacks
ROW_A, ROW_B, ROW_C, ROW_D = 20.0, 35.0, 50.0, 63.5
RING_BIG, RING_SMALL, RING_TRIM = 6.0, 5.0, 3.9
LABEL_BIG, LABEL_SMALL = 7.9, 6.7  # label baseline below the control centre

CV_Z, CV_H = 72.6, 37.6            # CV zone
CV_ROWS = [(77.0, 84.6, 91.1), (95.4, 103.0, 109.5)]  # (trim y, jack y, label baseline)
IO_Z, IO_H = 111.4, 15.9           # I/O zone
IO_LABEL, IO_JACK = IO_Z + 3.1, IO_Z + 9.4

# big knobs: id -> (label, col, row)
BIG = [
    ("CLAPS", "CLAPS", 0, ROW_A), ("SPREAD", "SPREAD", 1, ROW_A), ("SNAP", "SNAP", 2, ROW_A),
    ("TONE", "TONE", 0, ROW_B), ("RESO", "RESO", 1, ROW_B),
    ("DECAY", "DECAY", 0, ROW_C), ("MIX", "MIX", 1, ROW_C), ("LEVEL", "LEVEL", 2, ROW_C),
]
MODE_LABELS = ["LP", "HP", "BP"]   # CKSSThree, top to bottom (value 2, 1, 0)
SMALL = [("HUMANIZE", "HUMANIZE", 0), ("DRIVE", "DRIVE", 1), ("ACCENT", "ACCENT", 2)]
BUTTON = ("MANUAL", "HIT", 3)
CV_ITEMS = [  # (id, label, has attenuverter), 3 per row
    ("CLAPS", "CLAPS", True), ("SPREAD", "SPREAD", True), ("HUMANIZE", "HUMAN.", True),
    ("DECAY", "DECAY", True), ("MIX", "MIX", True), ("TONE", "V/OCT", False),
]
IO = [("TRIG", "TRIG"), ("ACCENT_IN", "ACC"), ("CHOKE", "CHOKE"), ("OUT", "OUT")]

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
rect(COL4[3] - 6.0, IO_Z + 0.7, 11.6, IO_H - 1.4, OUTBOX, stroke=ORANGE)

text("CLAP", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("HAND CLAP", W / 2, 10.6, size=2.0, color=GREY, weight="normal")

for ident, name, c, y in BIG:
    x = COL3[c]
    ring(x, y, RING_BIG, 0.35)
    text(name, x, y + LABEL_BIG)
    pos[ident] = (x, y)
    ov.append(("knob", x, y, 5.1))

# MODE switch (CKSSThree) in row B, column 3, with its position labels on the right
sx = COL3[2] - 3.0
for t, dy in zip(MODE_LABELS, (-3.9, 0.0, 3.9)):
    text(t, sx + 3.9, ROW_B + dy + 0.7, size=2.0, color=GREY, anchor="start")
text("MODE", COL3[2], ROW_B + LABEL_BIG)
pos["MODE"] = (sx, ROW_B)
ov.append(("sw3", sx, ROW_B, 0))

# row D: small knobs + manual button
for ident, name, c in SMALL:
    x = COL4[c]
    ring(x, ROW_D, RING_SMALL, 0.3)
    size = 2.0 if len(name) <= 6 else 1.75
    text(name, x, ROW_D + LABEL_SMALL, size=size)
    pos[ident] = (x, ROW_D)
    ov.append(("sknob", x, ROW_D, 4.0))
bx = COL4[BUTTON[2]]
circle(bx, ROW_D, 4.3, ZONE)
text(BUTTON[1], bx, ROW_D + LABEL_SMALL, size=2.0, color=ORANGE)
pos[BUTTON[0]] = (bx, ROW_D)
ov.append(("button", bx, ROW_D, 3.0))

# CV zone: 2 rows x 3 columns, attenuverter above its jack
cv_trim, cv_jack = {}, {}
for k, (ident, name, att) in enumerate(CV_ITEMS):
    ty, jy, lb = CV_ROWS[k // 3]
    x = COL3[k % 3]
    if att:
        ring(x, ty, RING_TRIM, 0.3, dots=False)
        line(x, ty + 3.4, x, jy - 4.6, 0.4)
        cv_trim[ident] = (x, ty)
        ov.append(("trim", x, ty, 3.0))
    else:
        text("TONE", x, ty + 0.8, size=1.9, color=GREY)
    cv_jack[ident] = (x, jy)
    ov.append(("jack", x, jy, 4.2))
    text(name, x, lb, size=2.0)

# I/O zone
for (ident, name), x in zip(IO, COL4):
    text(name, x, IO_LABEL, size=2.0, color=ORANGE if ident == "OUT" else WHITE)
    pos[ident] = (x, IO_JACK)
    ov.append(("jack", x, IO_JACK, 4.2))
pos["TRIG_LED"] = (COL4[0] + 4.6, IO_LABEL - 0.8)
ov.append(("led", pos["TRIG_LED"][0], pos["TRIG_LED"][1], 0.9))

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
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.2"/>' % (fmt(x), fmt(y), r))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ffd040"/>' % (fmt(x), fmt(y), r))
        elif kind == "sw3":
            out.append('<rect x="%s" y="%s" width="5" height="12.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 2.5), fmt(y - 6.2)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Clap.svg")
    png_out = os.path.join(ROOT, "res", "Clap.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "clap_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Clap/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Clap.svg, %g HP)." % HP,
             "#pragma once", "", "namespace clap_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    lines.append("// CV zone: attenuverters and jacks")
    for k, (x, y) in cv_trim.items():
        lines.append("constexpr Pos %s_ATT{%.3ff, %.3ff};" % (k, x, y))
    for k, (x, y) in cv_jack.items():
        lines.append("constexpr Pos %s_CV{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace clap_layout\n")
    with open(os.path.join(ROOT, "src", "ClapLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Clap.svg, res/Clap.png (%g x %g mm, %d HP) and src/ClapLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
