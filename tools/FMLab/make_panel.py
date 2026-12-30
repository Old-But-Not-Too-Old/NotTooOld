#!/usr/bin/env python3
"""FM-LAB panel generator: res/FMLab.svg + res/FMLab.png (MetaModule) + src/FMLabLayout.hpp.

Same visual style and helpers as tools/Duet/make_panel.py (text converted to outlines by Inkscape).

Usage:
    python3 tools/FMLab/make_panel.py              # writes the three files
    python3 tools/FMLab/make_panel.py --preview P  # also writes a preview PNG with placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout, top to bottom: the 8 algorithms with their LEDs; tone; modulation A / B, filter, amp and
BRIGHT; at the bottom, pitch and note inputs, the 8 CVs with their attenuverters, the outputs.
Switch conventions (Rack): CKSSThree value 0 = down, 2 = up.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 30
W = round(HP * 5.08, 2)  # 152.4 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"
L, R = 1.5, W - 1.5

# ------------------------------------------------------------------ layout (mm)
ALG_Z, ALG_H = 12.5, 17.0
TONE_Z, TONE_H = 30.5, 19.5
TONE_Y = 39.0
MID_Z, MID_H = 51.0, 39.5
MID_Y = [62.5, 79.5]
LOW_Z, LOW_H = 91.5, 35.0
UP_Y, JACK_LABEL, JACK_Y = 99.5, 111.0, 118.0
RK, RL = 5.0, 8.3        # ring radii: knob, large knob
IN_X = [7.4, 18.1, 28.8]
CV_X = [40.2 + 10.1 * i for i in range(10)]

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
text("FM-LAB", L + 1.5, 8.6, size=5.0, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("FOUR-OPERATOR FM VOICE", 37.0, 8.4, size=1.9, color=GREY, weight="normal", anchor="start")
# Legend of the algorithm diagrams
for lx, fill, label in ((82.0, ORANGE, "HEARD ON X"), (103.5, WHITE, "HEARD ON Y"), (125.0, None, "MODULATOR ONLY")):
    rect(lx, 6.2, 2.6, 2.6, fill or BG, rx=0.4, stroke=None if fill else "#9a9ea8")
    text(label, lx + 3.8, 8.2, size=1.7, color=WHITE if fill else "#9a9ea8", weight="normal", anchor="start")


def heading(s, x, y, anchor="start"):
    text(s, x, y, size=2.1, color=ORANGE, weight="bold", anchor=anchor, spacing=0.08)


# ---- Algorithms: X carriers orange, Y carriers white, modulators outlined.
# nodes: name -> (column, row from the bottom, role); edges: modulator -> target; fb: operator
ALGOS = [
    ({"C": (0, 0, "X"), "A": (0, 1, ""), "B1": (1, 1, "Y"), "B2": (1, 2, "")}, ["B2B1", "A C", "B1C"], "A"),
    ({"C": (0, 0, "X"), "A": (0, 1, ""), "B1": (1, 0, "Y"), "B2": (1, 1, "")}, ["A C", "B2B1"], "B2"),
    ({"A": (1, 1, ""), "C": (0, 0, "X"), "B2": (1, 0, "X"), "B1": (2, 0, "Y")}, ["A C", "A B2", "A B1"], "A"),
    ({"C": (0, 0, "X"), "A": (0, 1, ""), "B1": (0, 2, "Y"), "B2": (0, 3, "")}, ["B2B1", "B1A", "A C"], "B2"),
    ({"C": (0, 0, "X"), "A": (0, 1, "Y"), "B1": (0, 2, ""), "B2": (1, 2, "")}, ["B2B1", "B1A", "B2A", "A C"], "B1"),
    ({"C": (0, 0, "X"), "A": (0, 1, ""), "B1": (1, 0, "Y"), "B2": (1, 1, "")}, ["A C", "B2B1", "A B1", "B2C"], "A"),
    ({"C": (0, 0, "X"), "A": (0, 1, "X"), "B1": (1, 0, "Y"), "B2": (1, 1, "Y")}, ["A C", "B2B1"], "A"),
    ({"C": (0, 0, "X"), "A": (0, 1, ""), "B2": (1, 0, "X"), "B1": (2, 0, "Y")}, ["A C"], "B1"),
]
rect(L, ALG_Z, R - L, ALG_H, ZONE)
CELL = (R - L) / 8
NODE, DX, DY = 2.9, 4.4, 3.85
for i, (nodes, edges, fbk) in enumerate(ALGOS):
    x0 = L + CELL * i
    if i:
        line(x0, ALG_Z + 2.0, x0, ALG_Z + ALG_H - 2.0, 0.15)
    text(str(i + 1), x0 + 3.2, ALG_Z + 4.0, size=2.4, weight="bold")
    led("ALGO_LED%d" % (i + 1), x0 + 3.2, ALG_Z + 7.2)
    cols = max(n[0] for n in nodes.values())
    nx = x0 + (10.4 if cols == 2 else 11.2) - cols * DX / 2
    ny = ALG_Z + ALG_H - 2.7
    P = {k: (nx + c * DX, ny - r * DY) for k, (c, r, _) in nodes.items()}
    for e in edges:
        a, b = e[:2].strip(), e[2:]
        line(P[a][0], P[a][1], P[b][0], P[b][1], 0.3, "#9a9ea8")
    fx, fy = P[fbk]
    s = -1 if fx <= x0 + 11.2 else 1
    h = NODE / 2
    elems.append('<path fill="none" stroke="#9a9ea8" stroke-width="0.3" d="M%s %sH%sV%sH%s"/>' % (
        fmt(fx + s * h), fmt(fy - 0.7), fmt(fx + s * (h + 1.0)), fmt(fy + 0.7), fmt(fx + s * h)))
    for k, (_, _, role) in nodes.items():
        x, y = P[k]
        fill = {"X": ORANGE, "Y": WHITE, "": ZONE}[role]
        rect(x - h, y - h, NODE, NODE, fill, rx=0.4, stroke=None if role else "#9a9ea8")
        text(k, x, y + 0.6, size=1.6, color="#17181c" if role else WHITE, weight="bold", spacing=0)

# ---- Tone
rect(L, TONE_Z, R - L, TONE_H, ZONE)
TONE = [("ALGO", "ALGO"), ("RATIO_C", "RATIO C"), ("RATIO_A", "RATIO A"), ("RATIO_B1", "RATIO B1"),
        ("RATIO_B2", "RATIO B2"), ("HARM", "HARM"), ("DETUNE", "DETUNE"), ("FEEDBACK", "FEEDBACK"), ("MIX", "MIX")]
for i, (ident, label) in enumerate(TONE):
    x = L + (R - L) / 9 * (i + 0.5)
    knob(ident, label, x, TONE_Y, RK, "knob", bipolar=ident == "HARM", color=ORANGE if ident == "ALGO" else WHITE)
    ends = {"HARM": ("C", "A B1"), "MIX": ("X", "Y")}.get(ident)
    if ends:
        text(ends[0], x - 6.6, TONE_Y + 5.6, size=1.6, color=ORANGE if ident == "MIX" else GREY)
        text(ends[1], x + 6.8, TONE_Y + 5.6, size=1.6, color=WHITE if ident == "MIX" else GREY)

# ---- Modulation A / B
rect(L, MID_Z, 51.5, MID_H, ZONE)
heading("MODULATION", L + 1.8, MID_Z + 3.6)
for op, y in zip("AB", MID_Y):
    text(op, 5.2, y + 0.4, size=4.0, color=ORANGE, weight="bold")
    led("ENV_LED_" + op, 5.2, y + 4.0)
    for i, (ident, label) in enumerate((("ATK", "ATTACK"), ("DEC", "DECAY"), ("END", "END"), ("LEVEL", "LEVEL"))):
        knob(ident + "_" + op, label, 13.6 + 11.3 * i, y, RK, "knob", color=ORANGE if ident == "LEVEL" else WHITE)

# ---- Drive and filter
rect(54.0, MID_Z, 48.0, MID_H, ZONE)
heading("DRIVE + FILTER", 55.8, MID_Z + 3.6)
FX = [60.4, 72.0, 83.6]
knob("DRIVE", "DRIVE", FX[0], MID_Y[0], RK, "knob")
knob("CUTOFF", "CUTOFF", FX[1], MID_Y[0], RK, "knob", color=ORANGE)
knob("RES", "RES", FX[2], MID_Y[0], RK, "knob")
knob("FENV", "ENV", FX[0], MID_Y[1], RK, "knob", bipolar=True)
knob("FATK", "ATTACK", FX[1], MID_Y[1], RK, "knob")
knob("FDEC", "DECAY", FX[2], MID_Y[1], RK, "knob")
switch("TYPE", "TYPE", 93.2, sum(MID_Y) / 2, ["HP12", "LP12", "LP24"], 1)

# ---- Amp
rect(103.0, MID_Z, 25.0, MID_H, ZONE)
heading("AMP", 104.8, MID_Z + 3.6)
knob("AATK", "ATTACK", 109.4, MID_Y[0], RK, "knob")
knob("ADEC", "DECAY", 121.6, MID_Y[0], RK, "knob")
knob("ASUS", "SUSTAIN", 109.4, MID_Y[1], RK, "knob")
knob("AREL", "RELEASE", 121.6, MID_Y[1], RK, "knob")
# infinity sign at the RELEASE end stop
ix, iy = 126.9, MID_Y[1] + 2.8
for s in (-1, 1):
    elems.append('<circle cx="%s" cy="%s" r="0.55" fill="none" stroke="%s" stroke-width="0.3"/>' % (fmt(ix + s * 0.55), fmt(iy), ORANGE))

# ---- BRIGHT
rect(129.0, MID_Z, R - 129.0, MID_H, ZONE)
knob("BRIGHT", "BRIGHT", (129.0 + R) / 2, sum(MID_Y) / 2 - 1.0, RL, "lknob", bipolar=True, size=2.6, color=ORANGE)


def jack(ident, label, x, y, color=WHITE, size=1.7):
    text(label, x, y - 5.6, size=size, color=color)
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


# ---- Pitch and note inputs
rect(L, LOW_Z, 32.4, LOW_H, ZONE)
knob("OCTAVE", "OCTAVE", IN_X[0] + 0.9, UP_Y, RK, "knob", bipolar=True)
knob("TUNE", "TUNE", IN_X[1] + 3.0, UP_Y, RK, "knob", bipolar=True)
for ident, label, x in zip(("VOCT_IN", "GATE_IN", "VEL_IN"), ("V/OCT", "GATE", "VEL"), IN_X):
    jack(ident, label, x, JACK_Y)
text("NO CABLE = DRONE", IN_X[1], JACK_Y + 6.7, size=1.3, color=GREY, weight="normal", spacing=0.02)
led("GATE_LED", 23.45, JACK_LABEL + 1.0)

# ---- CV attenuverters above their jacks
rect(34.7, LOW_Z, 101.0, LOW_H, ZONE)
CV = [("BRIGHT", "BRIGHT"), ("LEVEL_A", "LEVEL A"), ("LEVEL_B", "LEVEL B"), ("RATIO_A", "RATIO A"),
      ("HARM", "HARM"), ("DETUNE", "DETUNE"), ("FEEDBACK", "FEEDBACK"), ("MIX", "MIX"), ("DRIVE", "DRIVE"),
      ("CUTOFF", "CUTOFF")]
for (ident, label), x in zip(CV, CV_X):
    ring(x, UP_Y, 4.0, 0.3)
    centre_tick(x, UP_Y, 4.0)
    line(x, UP_Y + 5.0, x, JACK_LABEL - 1.6, 0.25)
    pos[ident + "_ATT"] = (x, UP_Y)
    ov.append(("trim", x, UP_Y, 3.0))
    jack(ident + "_IN", label, x, JACK_Y, size=1.6)

# ---- Outputs
rect(136.8, LOW_Z, R - 136.8, LOW_H, OUTBOX, stroke=ORANGE)
for ident, label, y, color in (("MAIN_OUT", "OUT", 98.0, ORANGE), ("X_OUT", "X", 109.0, ORANGE), ("Y_OUT", "Y", 120.0, WHITE)):
    text(label, 139.5, y + 0.6, size=1.6, color=color)
    pos[ident] = (146.1, y)
    ov.append(("jack", 146.1, y, 4.2))
led("OUT_LED", 139.5, 94.9)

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
    svg_out = os.path.join(ROOT, "res", "FMLab.svg")
    png_out = os.path.join(ROOT, "res", "FMLab.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "fmlab_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=1100", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/FMLab/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/FMLab.svg, %g HP)." % HP,
             "#pragma once", "", "namespace fmlab_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace fmlab_layout\n")
    with open(os.path.join(ROOT, "src", "FMLabLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/FMLab.svg, res/FMLab.png (%g x %g mm, %d HP) and src/FMLabLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
