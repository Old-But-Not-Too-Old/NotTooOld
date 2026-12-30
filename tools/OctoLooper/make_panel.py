#!/usr/bin/env python3
"""OctoLooper / OctoLooper_ST panel generator:
res/OctoLooper.svg + .png, res/OctoLooper_ST.svg + .png (MetaModule) and src/OctoLooperLayout.hpp
(shared by both modules: same grid, OctoLooper_ST only adds the L/R jacks of tracks 1-4).

Text is written as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg
do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/OctoLooper/make_panel.py              # writes the five files
    python3 tools/OctoLooper/make_panel.py --preview P  # also writes preview PNGs with component
                                                        # placeholders to P (and P_ST for OctoLooper_ST)
To move a control, edit the layout below and re-run: SVGs, PNGs and header stay in sync.

Layout: header band (title + global SPEED RESET controls), then 8 track columns of 18 mm
(labels in the left column), rows: REC, CLEAR, SPEED, DRY/WET, IN, RECORD trig, OUT, EOC.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 32
W = 162.56
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, LEFTCOL, BAND_A, BAND_B = "#181A1F", "#121418", "#1D2027", "#16181D"
DIVIDER, COLLINE, RING = "#363C47", "#282D36", "#3E4552"
LABEL, NUMBER, DIM, ACCENT, TITLE = "#CBD5E1", "#94A3B8", "#64748B", "#38BDF8", "#E2E8F0"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
LEFT_W = 18.56                     # label column
COL_START, COL_STEP, NUM_TRACKS = 27.56, 18.0, 8
COL_X = [COL_START + COL_STEP * i for i in range(NUM_TRACKS)]

HEADER_H = 19.0                    # title + SPEED RESET controls
TITLE_XY = (4.0, 10.8)
RESET_Y = 8.6                      # centre of the reset knob / button
RESET_TIME_X = 126.56
RESET_BTN_X = 148.56
RESET_LABEL_Y = 16.6

NUMBERS_Y = 24.0                   # baseline of the track numbers
ROWS = [  # (row id, label, y, label colour)
    ("REC", "REC", 31.0, LABEL),
    ("CLEAR", "CLEAR", 42.5, LABEL),
    ("SPEED", "SPEED", 55.0, LABEL),
    ("DRYWET", "DRY/WET", 70.0, LABEL),
    ("IN", "IN", 84.0, LABEL),
    ("TRIG_REC", "RECORD", 96.5, ACCENT),
    ("OUT", "OUT", 109.0, LABEL),
    ("EOC", "EOC", 121.0, LABEL),
]
BANDS = [(HEADER_H, 48.0, BAND_A), (48.0, 77.0, BAND_B), (77.0, 102.5, BAND_A), (102.5, H, BAND_B)]

NUM_STEREO_TRACKS = 4              # OctoLooper_ST: tracks 1-4 have L/R jacks on IN and OUT
STEREO_JACK_DX = 4.2               # offset of the L / R jacks from the column centre
STEREO_LABEL_DY = 5.8              # baseline of the small "L" / "R" under the stereo jacks

OVERLAY = {"REC": ("bezel", 4.8), "CLEAR": ("button", 3.0), "SPEED": ("knob", 5.0),
           "DRYWET": ("knob", 5.0), "IN": ("jack", 4.1), "TRIG_REC": ("jack", 4.1),
           "OUT": ("jack", 4.1), "EOC": ("jack", 4.1)}

# ------------------------------------------------------------------ helpers


def fmt(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


elems, ov = [], []


def text(s, x, y, size=2.0, color=LABEL, weight="600", anchor="middle", spacing=0.06):
    elems.append(
        '<text x="%s" y="%s" font-family="%s" font-weight="%s" font-size="%s" letter-spacing="%s" '
        'text-anchor="%s" fill="%s">%s</text>'
        % (fmt(x), fmt(y), FONT, weight, fmt(size), fmt(spacing * size), anchor, color, s))


def rect(x, y, w, h, fill):
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" fill="%s"/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), fill))


def line(x1, y1, x2, y2, sw, col):
    elems.append('<path fill="none" stroke="%s" stroke-width="%s" d="M%s %sL%s %s"/>'
                 % (col, sw, fmt(x1), fmt(y1), fmt(x2), fmt(y2)))


def ring(x, y, r, sw=0.4, col=RING):
    elems.append('<circle cx="%s" cy="%s" r="%s" fill="none" stroke="%s" stroke-width="%s"/>'
                 % (fmt(x), fmt(y), fmt(r), col, sw))


# ------------------------------------------------------------------ build
def build(stereo):
    """Fills elems / ov for one panel (stereo = OctoLooper_ST)."""
    del elems[:]
    del ov[:]
    rect(0, 0, W, H, BG)
    rect(0, 0, LEFT_W, H, LEFTCOL)
    for y0, y1, col in BANDS:
        rect(LEFT_W, y0, W - LEFT_W, y1 - y0, col)
    rect(LEFT_W, 0, W - LEFT_W, HEADER_H, LEFTCOL)            # header band
    line(0, HEADER_H, W, HEADER_H, 0.6, DIVIDER)
    line(LEFT_W, HEADER_H, LEFT_W, H, 0.6, DIVIDER)
    for i in range(1, NUM_TRACKS):
        x = LEFT_W + COL_STEP * i
        line(x, HEADER_H, x, H, 0.5, COLLINE)

    # Header: title + global speed reset
    text("OctoLooper", TITLE_XY[0], TITLE_XY[1], size=7.0, color=TITLE, weight="bold", anchor="start",
         spacing=0.02)
    if stereo:
        text("ST", TITLE_XY[0] + 41.8, TITLE_XY[1], size=4.2, color=ACCENT, weight="bold", anchor="start",
             spacing=0.04)
    subtitle = "8-TRACK LOOPER  ·  TRACKS 1-4 STEREO" if stereo else "8-TRACK LOOPER"
    text(subtitle, TITLE_XY[0] + 0.3, TITLE_XY[1] + 4.6, size=1.9, color=DIM, weight="600",
         anchor="start", spacing=0.12)
    ring(RESET_TIME_X, RESET_Y, 5.2)
    text("RESET TIME", RESET_TIME_X, RESET_LABEL_Y, size=1.8)
    ring(RESET_BTN_X, RESET_Y, 4.8)
    text("RESET SPEED", RESET_BTN_X, RESET_LABEL_Y, size=1.8, color=ACCENT)
    line(RESET_TIME_X + 7.5, RESET_Y, RESET_BTN_X - 6.3, RESET_Y, 0.4, RING)   # links the two controls
    ov.append(("knob", RESET_TIME_X, RESET_Y, 4.0))
    ov.append(("bezel", RESET_BTN_X, RESET_Y, 4.8))

    # Track numbers
    text("TRACK", LEFT_W / 2, NUMBERS_Y, size=1.9, color=DIM, weight="bold", spacing=0.08)
    for i, x in enumerate(COL_X):
        text(str(i + 1), x, NUMBERS_Y + 0.2, size=2.6, color=NUMBER, weight="bold")

    # Rows: labels in the left column, rings around the REC buttons, L/R jacks (ST, tracks 1-4)
    for ident, label, y, col in ROWS:
        text(label, LEFT_W / 2, y + 0.7, size=2.0, color=col, weight="bold")
        kind, r = OVERLAY[ident]
        for t, x in enumerate(COL_X):
            if ident == "REC":
                ring(x, y, 4.8)
            if stereo and t < NUM_STEREO_TRACKS and ident in ("IN", "OUT"):
                for side, name in ((-1, "L"), (1, "R")):
                    xs = x + side * STEREO_JACK_DX
                    text(name, xs, y + STEREO_LABEL_DY, size=1.5, color=DIM, weight="bold", spacing=0)
                    ov.append((kind, xs, y, r))
            else:
                ov.append((kind, x, y, r))


SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = []
    for kind, x, y, r in ov:
        if kind == "knob":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "bezel":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r - 0.6)))
            out.append('<circle cx="%s" cy="%s" r="2.2" fill="#3a3" />' % (fmt(x), fmt(y)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    for stereo, name in ((False, "OctoLooper"), (True, "OctoLooper_ST")):
        build(stereo)
        svg_out = os.path.join(ROOT, "res", name + ".svg")
        png_out = os.path.join(ROOT, "res", name + ".png")
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, "octolooper_text.svg")
            with open(src, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
            inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
            inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
            if preview:
                base, ext = os.path.splitext(preview)
                pv_out = base + ("_ST" if stereo else "") + ext
                pv = os.path.join(tmp, "preview.svg")
                with open(pv, "w", encoding="utf-8") as f:
                    f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
                inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + pv_out)
                print("wrote preview", pv_out)

    lines = ["// AUTO-GENERATED by tools/OctoLooper/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/OctoLooper.svg and",
             "// res/OctoLooper_ST.svg, %g HP)." % HP,
             "#pragma once", "", "namespace octolooper_layout {",
             "struct Pos { float x, y; };", "",
             "constexpr float COL_START = %.3ff;  // x of track 1" % COL_START,
             "constexpr float COL_STEP = %.3ff;   // distance between tracks" % COL_STEP,
             "constexpr float STEREO_JACK_DX = %.3ff;  // OctoLooper_ST: L / R jacks at x -/+ this" % STEREO_JACK_DX,
             ""]
    for ident, _label, y, _col in ROWS:
        lines.append("constexpr float Y_%s = %.3ff;" % (ident, y))
    lines.append("")
    lines.append("constexpr Pos RESET_TIME{%.3ff, %.3ff};" % (RESET_TIME_X, RESET_Y))
    lines.append("constexpr Pos RESET_SPEED{%.3ff, %.3ff};" % (RESET_BTN_X, RESET_Y))
    lines.append("}  // namespace octolooper_layout\n")
    with open(os.path.join(ROOT, "src", "OctoLooperLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/OctoLooper[_ST].svg, res/OctoLooper[_ST].png (%g x %g mm, %d HP) and src/OctoLooperLayout.hpp"
          % (W, H, HP))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
