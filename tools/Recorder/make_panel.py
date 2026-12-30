#!/usr/bin/env python3
"""Recorder panel generator: res/Recorder.svg + res/Recorder.png (MetaModule) + src/RecorderLayout.hpp.

Same visual style as Grease / Clap / HiHat (dark background, orange title, grey rings,
trigger zone and I/O zone at the bottom). Text is written as <text> then converted to
outlines by Inkscape (MetaModule and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/Recorder/make_panel.py              # writes the three files
    python3 tools/Recorder/make_panel.py --preview P  # also writes a preview PNG with
                                                      # component placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.
The DISPLAY entry is the top-left corner of the screen; DISPLAY_SIZE its width / height.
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

BG, ZONE, OUTBOX, SCREEN = "#17181c", "#1f2127", "#0d0e10", "#0b0c0e"
ORANGE, GREY, WHITE, RED, GREEN = "#ff7a2f", "#6b6f7a", "#e9e9ec", "#ff4a3a", "#4ad66d"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
DISP_X, DISP_Y, DISP_W, DISP_H = 3.0, 14.0, W - 6.0, 27.0
COLL, COLR = 12.0, W - 12.0          # left / right columns
KNOB_Y = 53.5                        # GAIN knob, LIMIT switch
BTN_Y = 74.0                         # REC / LOAD / PLAY buttons
RING_BIG = 6.6

TRIG_Z, TRIG_H = 85.5, 19.0          # trigger zone: label on top, jack below
TRIG_LABEL, TRIG_JACK = TRIG_Z + 3.4, TRIG_Z + 11.0
IO_Z, IO_H = 107.0, 20.0             # I/O zone
IO_LABEL, IO_JACK = IO_Z + 3.4, IO_Z + 11.4
IO_COLS = [7.4, 17.9, 32.9, 43.4]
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


def rect(x, y, w, h, fill, rx=1.2, stroke=None, sw=0.3):
    st = ' stroke="%s" stroke-width="%s"' % (stroke, sw) if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
rect(1.5, TRIG_Z, W - 3.0, TRIG_H, ZONE)
rect(1.5, IO_Z, W - 3.0, IO_H, ZONE)
rect(IO_COLS[2] - 4.8, IO_Z + 0.7, IO_COLS[3] - IO_COLS[2] + 9.6, IO_H - 1.4, OUTBOX, stroke=ORANGE)

text("RECORDER", W / 2, 7.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("STEREO WAV", W / 2, 10.6, size=1.9, color=GREY, weight="normal")

# Screen (drawn by the module; the panel only gives a frame behind it)
rect(DISP_X - 0.4, DISP_Y - 0.4, DISP_W + 0.8, DISP_H + 0.8, SCREEN, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)
ov.append(("screen", DISP_X, DISP_Y, (DISP_W, DISP_H)))

# GAIN knob + CLIP LED
ring(COLL, KNOB_Y, RING_BIG, 0.35)
text("GAIN", COLL, KNOB_Y + 8.6, size=2.2)
pos["GAIN"] = (COLL, KNOB_Y)
ov.append(("knob", COLL, KNOB_Y, 5.1))
d = RING_BIG * 0.70711
text("-12", COLL - d - 0.6, KNOB_Y + d + 2.4, size=1.4, color=GREY)
text("+12", COLL + d + 0.6, KNOB_Y + d + 2.4, size=1.4, color=GREY)
line(COLL, KNOB_Y - RING_BIG - 0.4, COLL, KNOB_Y - RING_BIG - 1.4, 0.35, ORANGE)  # 0 dB at the top
led = (W / 2, KNOB_Y - 4.0)
pos["CLIP_LED"] = led
ov.append(("led", led[0], led[1], 0.9))
text("CLIP", led[0], led[1] + 3.3, size=1.5, color=GREY)

# LIMIT switch (up = on)
pos["LIMIT"] = (COLR, KNOB_Y)
ov.append(("sw2", COLR, KNOB_Y, None))
text("ON", COLR + 4.2, KNOB_Y - 2.0, size=1.4, color=GREY, anchor="start")
text("OFF", COLR + 4.2, KNOB_Y + 3.0, size=1.4, color=GREY, anchor="start")
text("LIMIT", COLR, KNOB_Y + 8.6, size=2.2)

# Buttons
pos["REC"] = (COLL, BTN_Y)
ov.append(("bezel", COLL, BTN_Y, 4.5))
text("REC", COLL, BTN_Y + 7.4, size=2.2, color=RED)
pos["PLAY"] = (COLR, BTN_Y)
ov.append(("bezel", COLR, BTN_Y, 4.5))
text("PLAY", COLR, BTN_Y + 7.4, size=2.2, color=GREEN)
pos["LOAD"] = (W / 2, BTN_Y)
ov.append(("button", W / 2, BTN_Y, 2.4))
text("LOAD", W / 2, BTN_Y + 7.4, size=1.8)

# Trigger zone (REC / PLAY toggles)
text("REC TRIG", COLL, TRIG_LABEL, size=1.6)
pos["REC_TRIG"] = (COLL, TRIG_JACK)
ov.append(("jack", COLL, TRIG_JACK, 4.2))
text("PLAY TRIG", COLR, TRIG_LABEL, size=1.6)
pos["PLAY_TRIG"] = (COLR, TRIG_JACK)
ov.append(("jack", COLR, TRIG_JACK, 4.2))
text("TOGGLE", W / 2, TRIG_JACK + 0.6, size=1.4, color=GREY, weight="normal")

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
        if kind == "knob":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#050506" stroke="#999" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<path stroke="#ddd" stroke-width="0.35" d="M%s %sV%s"/>' % (fmt(x), fmt(y), fmt(y - r * 0.8)))
        elif kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c9ccd2" stroke="#222" stroke-width="0.2"/>' % (fmt(x), fmt(y), r))
        elif kind == "bezel":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#2a2c31" stroke="#888" stroke-width="0.3"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#c03028"/>' % (fmt(x), fmt(y), r * 0.7))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ff3020"/>' % (fmt(x), fmt(y), r))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
        elif kind == "screen":
            w, h = r
            out.append('<rect x="%s" y="%s" width="%s" height="%s" fill="#203040" opacity="0.6"/>' % (fmt(x), fmt(y), fmt(w), fmt(h)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Recorder.svg")
    png_out = os.path.join(ROOT, "res", "Recorder.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "recorder_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Recorder/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Recorder.svg, %g HP)." % HP,
             "// DISPLAY is the top-left corner of the screen, DISPLAY_SIZE its width / height.",
             "#pragma once", "", "namespace recorder_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace recorder_layout\n")
    with open(os.path.join(ROOT, "src", "RecorderLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Recorder.svg, res/Recorder.png (%g x %g mm, %d HP) and src/RecorderLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
