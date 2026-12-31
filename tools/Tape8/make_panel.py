#!/usr/bin/env python3
"""Tape 8 panel generator: res/Tape8.svg, res/Tape8_knob_*.svg and src/Tape8Layout.hpp.

VCV Rack only: no PNG for the MetaModule. Text is converted to outlines by Inkscape 1.x
(env INKSCAPE to override the path). The whole front panel with its components is shown by
Rack's own screenshot (see CLAUDE.md), not by this script.

Usage: /c/msys64/mingw64/bin/python3 tools/Tape8/make_panel.py
"""
import os
import subprocess
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 77
W, H = round(HP * 5.08, 2), 128.5
BG, ZONE, OUTBOX, SCREEN = "#17181c", "#1f2127", "#0d0e10", "#0b0c0e"
ORANGE, GREY, WHITE, RED, GREEN = "#ff7a2f", "#6b6f7a", "#e9e9ec", "#ff4a3a", "#4ad66d"
YELLOW = "#ffd23a"  # pattern markers
LIGHT = "#b9bcc6"  # secondary text; GREY is for outlines
QUIET, QUIET_OUT = "#8a8e9a", "#b5693f"  # labels of the jacks
MIX_R = 361.5      # right edge of the track rows
FONT = "Segoe UI"
# One colour per function: the four knob columns, and the return / master knobs that go with them
KNOB = {"aux1": "#3d8fe0", "aux2": "#a865e0", "pan": "#35b57c", "vol": "#ff7a2f"}

# ---------------------------------------------------------------- layout (mm)
ROW0, ROW = 27.0, 11.65
SCR = (24.2, 17.0, 299.2, 126.0)      # left, top, right, bottom
IN_L, IN_R = 7.0, 16.6
REC, MUTE, SOLO = 304.2, 310.4, 316.6
AUX1, AUX2, PAN, VOL, METER = 324.0, 333.0, 342.0, 351.0, 358.2
BY, LABEL_Y = 7.2, 14.9
HEAD_Y, AUTO_Y = 20.4, 23.9           # column titles; automation buttons under them
LABEL = 2.35                          # size of nearly every label

e, pos = [], {}


def fmt(v):
    s = ("%.3f" % v).rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


def rect(x, y, w, h, fill, rx=1.0, stroke=None, sw=0.3):
    st = ' stroke="%s" stroke-width="%s"' % (stroke, sw) if stroke else ""
    e.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
             % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def text(s, x, y, size=1.9, color=WHITE, weight="600", sp=0.06):
    e.append('<text x="%s" y="%s" font-family="%s" font-weight="%s" font-size="%s" letter-spacing="%s" '
             'text-anchor="middle" fill="%s">%s</text>'
             % (fmt(x), fmt(y), FONT, weight, fmt(size), fmt(sp * size), color, s))


rect(0, 0, W, H, BG, 0)
text("TAPE 8", 21.5, 8.2, 5.2, ORANGE, "bold", 0.12)
text("8-TRACK RECORDER + TIMELINE", 21.5, 12.4, 2.0, LIGHT, "normal", 0.03)

# ---- transport
for ident, name, x, col in [("START", "START", 50, WHITE), ("STOP", "STOP", 60.5, WHITE), ("PLAY", "PLAY", 71.5, GREEN),
                            ("REC", "REC", 83, RED), ("AUTO", "AUTO", 94, WHITE), ("LOOP", "LOOP", 104.5, WHITE),
                            ("CLICK", "CLICK", 115, WHITE), ("COUNT", "COUNT-IN", 128, WHITE), ("TEMPO", "TEMPO", 264, WHITE)]:
    pos[ident] = (x, BY)
    text(name, x, LABEL_Y, LABEL, col)
for i in range(3):
    text(str(i), 125 + 3 * i, 3.8, 2.0, LIGHT)
rect(139.6, 2.0, 112.8, 12.8, SCREEN, 1.0, GREY, 0.25)
pos["LCD"], pos["LCD_SIZE"] = (140, 2.4), (112, 12.0)
# knob, and its stereo meter on the right: top left corner and size
for ident, name, x, y, col, mx in [("RET1", "RET 1", 323.0, 6.6, "aux1", 327.3), ("RET2", "RET 2", 335.0, 6.6, "aux2", 339.3),
                                   ("MASTER", "MASTER", VOL, 6.6, "vol", 356.6)]:
    pos[ident] = (x, y)
    pos[ident + "_METER"] = (mx, 2.2)
    text(name, x, LABEL_Y, LABEL, KNOB[col])
pos["METER_SIZE"] = (2.8, 9.4)

# ---- track rows
for name, x, col in [("IN L", IN_L, QUIET), ("IN R", IN_R, QUIET), ("AUX 1", AUX1, KNOB["aux1"]), ("AUX 2", AUX2, KNOB["aux2"]),
                     ("PAN", PAN, KNOB["pan"]), ("VOL", VOL, KNOB["vol"])]:
    text(name, x, 24.8 if name.startswith("IN") else HEAD_Y, LABEL, col)
for t in range(8):
    y = ROW0 + t * ROW
    rect(1.5, y + 0.2, SCR[0] - 3.0, ROW - 0.4, ZONE)
    rect(SCR[2] + 1.5, y + 0.2, MIX_R - SCR[2] - 1.5, ROW - 0.4, ZONE)
rect(SCR[0] - 0.4, SCR[1] - 0.4, SCR[2] - SCR[0] + 0.8, SCR[3] - SCR[1] + 0.8, SCREEN, 1.0, GREY, 0.25)

# ---- other inputs and outputs: a column on the right, as quiet as possible. Outputs in orange.
IO_X, IO_W, IO_TOP, IO_STEP = W - 26.4, 24.0, 1.4, 13.9
for i, (title, jacks, out) in enumerate([
        (None, [("CLOCK", "CLK"), ("RESET", "RST"), ("RUN", "RUN")], True),
        (None, [("PATTERN", "PATTERN")], True),
        (None, [("PLAY_IN", "PLAY IN"), ("REC_IN", "REC IN")], False),
        ("AUX 1 SEND", [("SEND1_L", "L"), ("SEND1_R", "R")], True),
        ("AUX 1 RETURN", [("RET1_L", "L"), ("RET1_R", "R")], False),
        ("AUX 2 SEND", [("SEND2_L", "L"), ("SEND2_R", "R")], True),
        ("AUX 2 RETURN", [("RET2_L", "L"), ("RET2_R", "R")], False),
        ("TRACKS (POLY)", [("TRACKS_L", "L"), ("TRACKS_R", "R")], True),
        ("MASTER", [("MASTER_L", "L"), ("MASTER_R", "R")], True)]):
    y = IO_TOP + i * IO_STEP
    color = QUIET_OUT if out else QUIET
    if title:
        text(title, IO_X + IO_W / 2, y + 3.0, 2.15, color)
    for k, (ident, name) in enumerate(jacks):
        jx = IO_X + IO_W * (k + 0.5) / len(jacks)
        jy = y + 8.6
        if title:
            text(name, IO_X + IO_W / 2 + (-1.0 if k == 0 else 1.0), jy + 0.7, 1.9, color)
        else:
            text(name, jx, y + 3.0, 2.15, YELLOW if ident == "PATTERN" else color)
        pos["OUT_" + ident if out else "IN_" + ident] = (jx, jy)


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def jack_svg():
    d = 7.6
    with open(os.path.join(ROOT, "res", "Tape8_jack.svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">' % (d, d, d, d)
                + "".join('<circle cx="3.8" cy="3.8" r="%s" fill="%s"/>' % c for c in
                          [(3.75, "#50545f"), (3.55, "#2b2e35"), (2.7, "#1c1e23"), (1.8, "#050506")]) + "</svg>\n")


def knob_svg(name, color, d):
    r = d / 2
    with open(os.path.join(ROOT, "res", "Tape8_knob_%s.svg" % name), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">'
                '<circle cx="%s" cy="%s" r="%s" fill="#0a0a0c"/>'
                '<circle cx="%s" cy="%s" r="%s" fill="%s"/>'
                '<rect x="%s" y="%s" width="%s" height="%s" rx="0.3" fill="#ffffff"/></svg>\n'
                % (d, d, d, d, r, r, fmt(r), r, r, fmt(r - 0.3), color,
                   fmt(r - 0.35), fmt(0.35), 0.7, fmt(r * 0.72)))


with tempfile.TemporaryDirectory() as tmp:
    src = os.path.join(tmp, "tape8.svg")
    with open(src, "w", encoding="utf-8") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="%smm" '
                'height="%smm" viewBox="0 0 %s %s">\n%s\n</svg>\n' % (W, H, W, H, "\n".join(e)))
    inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + os.path.join(ROOT, "res", "Tape8.svg"))
for k, c in KNOB.items():
    knob_svg(k, c, 6.4)
jack_svg()
knob_svg("master", KNOB["vol"], 9.0)
knob_svg("tempo", "#4a4e59", 9.0)

L = ["// AUTO-GENERATED by tools/Tape8/make_panel.py - do not edit.",
     "// Positions in millimetres, panel origin top-left (res/Tape8.svg, %d HP)." % HP,
     "#pragma once", "", "namespace tape8_layout {", "struct Pos { float x, y; };", "",
     "constexpr float ROW0 = %sf, ROW = %sf;  // first track row, height of a row" % (ROW0, ROW),
     "constexpr float SCREEN_X = %.1ff, SCREEN_Y = %.1ff, SCREEN_W = %.1ff, SCREEN_H = %.1ff;"
     % (SCR[0], SCR[1], SCR[2] - SCR[0], SCR[3] - SCR[1])]
for n, x in [("IN_L", IN_L), ("IN_R", IN_R), ("REC", REC), ("MUTE", MUTE), ("SOLO", SOLO), ("AUX1", AUX1),
             ("AUX2", AUX2), ("PAN", PAN), ("VOL", VOL), ("METER", METER), ("AUTO_Y", AUTO_Y)]:
    L.append("constexpr float %s = %.1ff;" % (n if n == "AUTO_Y" else "COL_" + n, x))
for k, (x, y) in pos.items():
    L.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
L.append("}  // namespace tape8_layout\n")
with open(os.path.join(ROOT, "src", "Tape8Layout.hpp"), "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(L))
print("wrote res/Tape8.svg, 6 knobs, the jack, src/Tape8Layout.hpp")
