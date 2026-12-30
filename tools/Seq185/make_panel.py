#!/usr/bin/env python3
"""Seq185 panel generator: res/Seq185.svg + res/Seq185.png (MetaModule) + src/Seq185Layout.hpp.

Same visual style as HiHat / Clap (dark background, orange title, grey rings, CV zone and
output zone). Text is written as <text> then converted to outlines by Inkscape (MetaModule
and Rack's nanosvg do not render <text>).

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/Seq185/make_panel.py              # writes the three files
    python3 tools/Seq185/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 40
W = round(HP * 5.08, 2)  # 203.2 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
# Stage area (left)
ST_X0, ST_DX = 15.0, 10.5           # stage columns: 15 .. 88.5
ST_RIGHT = 96.5                     # end of the stage area
ROW_NUM, ROW_LED = 12.8, 17.2
ROW_PITCH = 25.5
ROW_COUNT, ROW_GATE = 48.0, 79.0    # slider centres
ROW_GLIDE, ROW_AUX = 100.0, 110.5
SLIDER_W, SLIDER_H = 6.72, 25.93    # VCVSlider (19.84 x 76.54 px)
SLIDER_TRAVEL = 10.97               # handle centre: +/- from the slider centre
GATE_NAMES = ["OFF", "1", "ALL", "/2", "/3", "/4", "RND", "LNG"]

# Global area (right)
GX = [107.0, 123.5, 140.0, 156.5, 173.0, 189.5]
ROW1, ROW2, ROW3 = 23.0, 41.0, 59.0
RING_BIG, RING_SMALL = 6.0, 5.0
LABEL_BIG, LABEL_SMALL = 7.9, 6.7
CV_Z, CV_H = 67.5, 33.0
CV_ROW1, CV_ROW2 = (74.0, 81.4), (88.5, 95.9)   # (jack y, label baseline)
OUT_Z, OUT_H = 103.0, 22.5
OUT_LABEL, OUT_JACK = OUT_Z + 3.6, OUT_Z + 12.0
OUT_X = [106.0 + i * 14.6 for i in range(7)]

ROW1_KNOBS = [("TEMPO", "TEMPO", 0, True), ("STAGES", "STAGES", 3, False), ("MODE", "MODE", 4, False)]
ROW2_KNOBS = [("GATE_TIME", "GATE TIME", 0, False), ("PORTA", "PORTA", 1, False), ("PROB", "PROB", 2, False),
              ("SCALE", "SCALE", 4, False), ("ROOT", "ROOT", 5, False)]
ROW3_KNOBS = [("SPLIT_AT", "SPLIT AT", 1, False), ("A_REP", "A REP", 2, False), ("B_REP", "B REP", 3, False)]
CV1 = [("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET"), ("RUN_IN", "RUN"), ("TRANSPOSE_IN", "TRANSP"),
       ("STAGES_IN", "STAGES"), ("MODE_IN", "MODE")]
CV2 = [("COUNT_IN", "COUNT"), ("GATE_TIME_IN", "GATE T"), ("PORTA_IN", "PORTA"), ("PROB_IN", "PROB"),
       ("ROOT_IN", "ROOT"), ("SCALE_IN", "SCALE")]
OUTS = [("CV1_OUT", "CV 1"), ("GATE1_OUT", "GATE 1"), ("CV2_OUT", "CV 2"), ("GATE2_OUT", "GATE 2"),
        ("AUX_OUT", "AUX"), ("CLOCK_OUT", "CLOCK"), ("EOC_OUT", "EOC")]

# ------------------------------------------------------------------ helpers


def fmt(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


elems, ov, pos, arrays = [], [], {}, {}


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


def knob(ident, label, x, y, big):
    r = RING_BIG if big else RING_SMALL
    ring(x, y, r, 0.35 if big else 0.3)
    text(label, x, y + (LABEL_BIG if big else LABEL_SMALL), size=2.0 if len(label) <= 6 else 1.8)
    pos[ident] = (x, y)
    ov.append(("knob" if big else "sknob", x, y, 5.1 if big else 4.0))


def switch3(ident, label, x, y, top, mid, bottom):
    for s, dy in ((top, -3.0), (mid, 0.7), (bottom, 4.4)):
        text(s, x + 2.6, y + dy, size=1.6, color=GREY, anchor="start")
    text(label, x, y + LABEL_SMALL + 0.8, size=1.9)
    pos[ident] = (x, y)
    ov.append(("sw3", x, y, 0))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)

# ---- stage area
rect(1.5, 6.0, ST_RIGHT - 1.5, 118.0, ZONE)
row_labels = [("PITCH", ROW_PITCH), ("COUNT", ROW_COUNT), ("GATE", ROW_GATE), ("GLIDE", ROW_GLIDE), ("AUX", ROW_AUX)]
for name, y in row_labels:
    text(name, 2.6, y + 0.7, size=1.7, color=ORANGE, anchor="start", spacing=0.02)
text("MODE", 2.6, ROW_GATE + 3.2, size=1.7, color=ORANGE, anchor="start", spacing=0.02)
for key in ("STAGE_LED", "GATE_LED", "PITCH", "COUNT", "GATE", "GLIDE", "AUX"):
    arrays[key] = []
for i in range(8):
    x = ST_X0 + i * ST_DX
    text(str(i + 1), x, ROW_NUM, size=2.6, color=ORANGE, weight="bold")
    arrays["STAGE_LED"].append((x - 1.9, ROW_LED))
    arrays["GATE_LED"].append((x + 1.9, ROW_LED))
    ov.append(("led", x - 1.9, ROW_LED, 0.9))
    ov.append(("yled", x + 1.9, ROW_LED, 0.9))
    ring(x, ROW_PITCH, 4.7, 0.3, dots=False)
    arrays["PITCH"].append((x, ROW_PITCH))
    ov.append(("sknob", x, ROW_PITCH, 4.0))
    for key, cy, names in (("COUNT", ROW_COUNT, [str(n) for n in range(1, 9)]), ("GATE", ROW_GATE, GATE_NAMES)):
        arrays[key].append((x, cy))
        ov.append(("slider", x, cy, 0))
        for v, s in enumerate(names):
            ty = cy + SLIDER_TRAVEL - v * (2 * SLIDER_TRAVEL / 7.0)
            line(x + SLIDER_W / 2 + 0.2, ty, x + SLIDER_W / 2 + 0.7, ty, 0.2)
            text(s, x + SLIDER_W / 2 + 0.95, ty + 0.45, size=1.25 if key == "COUNT" else 1.05,
                 color=GREY, weight="normal", anchor="start", spacing=0.0)
    arrays["GLIDE"].append((x, ROW_GLIDE))
    ov.append(("latch", x, ROW_GLIDE, 2.6))
    arrays["AUX"].append((x, ROW_AUX))
    ring(x, ROW_AUX, 3.6, 0.25, dots=False)
    ov.append(("trim", x, ROW_AUX, 2.9))
text("NotTooOld", ST_RIGHT / 2, 120.6, size=2.0, color=GREY, weight="normal", spacing=0.15)

# ---- title
text("SEQ 185", (ST_RIGHT + W) / 2, 8.0, size=4.7, color=ORANGE, weight="bold", spacing=0.12)
text("PULSE STAGE SEQUENCER", (ST_RIGHT + W) / 2, 11.8, size=1.9, color=GREY, weight="normal")

# ---- row 1: transport + sequence
for ident, label, c, big in ROW1_KNOBS:
    knob(ident, label, GX[c], ROW1, big)
text("FWD REV PP RND", GX[4], ROW1 + LABEL_SMALL + 2.4, size=1.3, color=GREY, weight="normal", spacing=0.0)
for ident, label, c in (("RUN_BTN", "RUN", 1), ("RESET_BTN", "RESET", 2)):
    x = GX[c]
    circle(x, ROW1, 4.3, ZONE)
    text(label, x, ROW1 + LABEL_SMALL, size=2.0, color=ORANGE)
    pos[ident] = (x, ROW1)
    ov.append(("button", x, ROW1, 3.0))
pos["RUN_LED"] = (GX[1] + 4.6, ROW1 - 3.6)
ov.append(("led", GX[1] + 4.6, ROW1 - 3.6, 0.9))
x = GX[5]
text("ON", x + 2.6, ROW1 - 2.4, size=1.6, color=GREY, anchor="start")
text("OFF", x + 2.6, ROW1 + 3.0, size=1.6, color=GREY, anchor="start")
text("FIXED", x, ROW1 + LABEL_SMALL + 0.8, size=1.9)
pos["FIXED"] = (x, ROW1)
ov.append(("sw2", x, ROW1, 0))

# ---- row 2: gate / glide / pitch
for ident, label, c, big in ROW2_KNOBS:
    knob(ident, label, GX[c], ROW2, big)
switch3("RANGE", "RANGE", GX[3], ROW2, "5V", "2V", "1V")

# ---- row 3: split A/B
rect(GX[0] - 8.0, ROW3 - 7.2, GX[3] - GX[0] + 16.0, 15.6, "none", rx=1.2, stroke=GREY)
switch3("SPLIT", "SPLIT", GX[0], ROW3, "PAR", "SER", "OFF")
for ident, label, c, big in ROW3_KNOBS:
    knob(ident, label, GX[c], ROW3, big)
text("A = 1 .. SPLIT AT-1", GX[4] + 6.0, ROW3 - 1.0, size=1.5, color=GREY, weight="normal")
text("B = SPLIT AT .. STAGES", GX[4] + 6.0, ROW3 + 2.0, size=1.5, color=GREY, weight="normal")

# ---- CV zone
rect(ST_RIGHT + 2.0, CV_Z, W - ST_RIGHT - 3.5, CV_H, ZONE)
for (ident, name), x in zip(CV1, GX):
    pos[ident] = (x, CV_ROW1[0])
    ov.append(("jack", x, CV_ROW1[0], 4.2))
    text(name, x, CV_ROW1[1], size=1.75)
for (ident, name), x in zip(CV2, GX):
    pos[ident] = (x, CV_ROW2[0])
    ov.append(("jack", x, CV_ROW2[0], 4.2))
    text(name, x, CV_ROW2[1], size=1.75)

# ---- outputs
rect(ST_RIGHT + 2.0, OUT_Z, W - ST_RIGHT - 3.5, OUT_H, OUTBOX, stroke=ORANGE)
for (ident, name), x in zip(OUTS, OUT_X):
    text(name, x, OUT_LABEL, size=1.75, color=ORANGE)
    pos[ident] = (x, OUT_JACK)
    ov.append(("jack", x, OUT_JACK, 4.2))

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
        elif kind == "latch":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#2a2d33" stroke="#888" stroke-width="0.3"/>' % (fmt(x), fmt(y), r))
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3a6"/>' % (fmt(x), fmt(y), r * 0.6))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ff3030"/>' % (fmt(x), fmt(y), r))
        elif kind == "yled":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#ffd040"/>' % (fmt(x), fmt(y), r))
        elif kind == "sw2":
            out.append('<rect x="%s" y="%s" width="3.6" height="7.4" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 3.7)))
        elif kind == "sw3":
            out.append('<rect x="%s" y="%s" width="3.6" height="9.6" fill="#c9ccd2" stroke="#222" stroke-width="0.15"/>' % (fmt(x - 1.8), fmt(y - 4.8)))
        elif kind == "slider":
            out.append('<rect x="%s" y="%s" width="%s" height="%s" fill="#0a0a0c" stroke="#777" stroke-width="0.15"/>'
                       % (fmt(x - SLIDER_W / 2), fmt(y - SLIDER_H / 2), fmt(SLIDER_W), fmt(SLIDER_H)))
            out.append('<rect x="%s" y="%s" width="%s" height="3.98" fill="#ddd"/>'
                       % (fmt(x - SLIDER_W / 2 + 0.4), fmt(y + SLIDER_TRAVEL - 1.99), fmt(SLIDER_W - 0.8)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Seq185.svg")
    png_out = os.path.join(ROOT, "res", "Seq185.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "seq185_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Seq185/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Seq185.svg, %g HP)." % HP,
             "#pragma once", "", "namespace seq185_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    lines.append("// per stage, index 0 = stage 1")
    for k, pts in arrays.items():
        lines.append("constexpr Pos STAGE_%s[8] = {%s};" % (
            k.replace("STAGE_", ""), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace seq185_layout\n")
    with open(os.path.join(ROOT, "src", "Seq185Layout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Seq185.svg, res/Seq185.png (%g x %g mm, %d HP) and src/Seq185Layout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
