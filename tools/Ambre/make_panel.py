#!/usr/bin/env python3
"""Ambre panel generator: res/Ambre.svg + res/Ambre.png (MetaModule), the KBT switch
(res/Ambre_switch_0/1) and src/AmbreLayout.hpp.

Same visual style and helpers as tools/FMLab/make_panel.py (text converted to outlines by Inkscape).

Usage:
    python3 tools/Ambre/make_panel.py              # writes all the files
    python3 tools/Ambre/make_panel.py --preview P  # also writes a preview PNG with placeholders to P
To move a control, edit the layout below and re-run: SVG, PNG and header stay in sync.

Layout, top to bottom: two identical oscillator strips, with the mixer on their right; filter and
envelopes; at the bottom, inputs, the 9 CVs with their attenuverters, the outputs.
Switch conventions (Rack): CKSS / CKSSThree value 0 = down.
"""
import math
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 32
W = round(HP * 5.08, 2)  # 162.56 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"
L, R = 1.5, W - 1.5

# ------------------------------------------------------------------ layout (mm)
OSC_Z, OSC_H, OSC_STEP = 11.5, 23.0, 24.0
OSC_R = 105.5            # right edge of the oscillator strips
MID_Z, MID_H = 59.5, 34.0
MID_Y = [69.3, 85.3]
LOW_Z, LOW_H = 94.5, 32.5
UP_Y, JACK_LABEL, JACK_Y = 102.0, 112.9, 119.5
IO_Y = [104.5, 119.5]
RK, RL, RM, RT = 5.0, 7.7, 6.2, 3.9  # ring radii: knob, large knob, TYPE, trimmer
SW_W, SW_H = 3.0, 7.0    # KBT switch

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


def switch(ident, label, x, y):
    """Value 1 (on) = up."""
    text("ON", x, y - SW_H / 2 - 1.0, size=1.5)
    text(label, x, y + RK + 2.1, size=1.9)
    pos[ident] = (x, y)
    ov.append(("switch", x, y, 0))


def led(ident, x, y):
    pos[ident] = (x, y)
    ov.append(("led", x, y, 0.9))


def heading(s, x, y, anchor="start"):
    text(s, x, y, size=2.1, color=ORANGE, weight="bold", anchor=anchor, spacing=0.08)


def jack(ident, label, x, y, color=WHITE, size=1.7):
    text(label, x, y - 5.4, size=size, color=color)
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


def dial(names, x, y, r, size=2.0, gap=1.2):
    """Names of the positions of a stepped knob, around its ring, with a tick for each one."""
    for i, s in enumerate(names):
        a = math.radians(-135.0 + 270.0 * i / (len(names) - 1))
        dx, dy = math.sin(a), -math.cos(a)
        anchor = "middle" if abs(dx) < 0.1 else ("start" if dx > 0 else "end")
        line(x + (r - 0.2) * dx, y + (r - 0.2) * dy, x + (r + 0.5) * dx, y + (r + 0.5) * dy, 0.3, WHITE)
        # near the top, names next to the centre line start close to it
        tx = x + (r + gap) * dx - (0.55 if 0.1 < dx < 0.45 else (-0.55 if -0.45 < dx < -0.1 else 0.0)) * 2.4
        text(s, tx, y + (r + gap) * dy + 0.62 + (0.2 if dy > 0.6 else (-0.75 if dy < -0.8 else 0)), size=size, color=WHITE, anchor=anchor, spacing=0.0)


def wave_icon(kind, x, y, w=3.8, h=2.0):
    if kind == "sine":
        xy = [(i / 16.0, 0.5 - 0.5 * math.sin(2 * math.pi * i / 16.0)) for i in range(17)]
    else:
        xy = {"tri": [(0, 0.5), (0.25, 0), (0.75, 1), (1, 0.5)],
              "saw": [(0, 1), (0.95, 0), (0.95, 1)],
              "tpulse": [(0, 1), (0.5, 1), (0.5, 0.45), (1, 0), (1, 1)],
              "pulse": [(0, 1), (0.5, 1), (0.5, 0), (1, 0), (1, 1)]}[kind]
    d = " ".join("%s%s %s" % ("M" if i == 0 else "L", fmt(x + (px - 0.5) * w), fmt(y + (py - 0.5) * h))
                 for i, (px, py) in enumerate(xy))
    elems.append('<path fill="none" stroke="%s" stroke-width="0.35" stroke-linejoin="round" '
                 'stroke-linecap="round" d="%s"/>' % (WHITE, d))


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("AMBRE", L + 1.5, 8.6, size=5.0, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("DUAL MORPHING OSCILLATOR VOICE", 33.0, 8.4, size=1.9, color=GREY, weight="normal", anchor="start")

# ---- Oscillators: two identical strips
for n in (1, 2):
    z = OSC_Z + OSC_STEP * (n - 1)
    y = z + 12.0
    s = "_%d" % n
    rect(L, z, OSC_R - L, OSC_H, ZONE)
    text("OSC", 6.0, z + 4.6, size=1.9, color=ORANGE, weight="bold")
    text(str(n), 6.0, y + 2.0, size=5.6, color=ORANGE, weight="bold")
    ring(14.8, y, RK, 0.35, dots=False)
    dial(["-3", "", "", "0", "", "", "+3"], 14.8, y, RK, size=1.7)
    text("OCT", 14.8, y + RK + 2.1, size=1.9)
    pos["OCT" + s] = (14.8, y)
    ov.append(("knob", 14.8, y, RK - 1.2))
    knob("TUNE" + s, "TUNE", 26.6, y, RK, "knob", bipolar=True)
    knob("FINE" + s, "", 36.2, y, RT, "trim", bipolar=True)
    text("FINE", 36.2, y + RK + 2.1, size=1.7)
    switch("KBT" + s, "KBT", 43.4, y)
    line(48.0, z + 3.0, 48.0, z + OSC_H - 3.0, 0.15)
    WX = 60.8
    ring(WX, y, RL, 0.35)
    text("WAVE", WX, y + RL + 1.7, size=2.2, color=ORANGE)
    pos["WAVE" + s] = (WX, y)
    ov.append(("lknob", WX, y, RL - 1.2))
    for i, kind in enumerate(("sine", "tri", "saw", "tpulse", "pulse")):
        a = math.radians(-135.0 + 67.5 * i)
        wave_icon(kind, WX + (RL + (2.7 if i != 2 else 1.9)) * math.sin(a), y - (RL + (2.7 if i != 2 else 1.9)) * math.cos(a))
    knob("FM" + s, "FM 2 &gt; 1" if n == 1 else "FM 1 &gt; 2", 78.8, y, RK, "knob", color=ORANGE)
    ring(94.8, y, RK, 0.35, dots=False)
    dial(["OFF", "-1", "-2", "-2P", "-5TH"], 94.8, y, RK)
    text("SUB", 94.8, y + RK + 2.1, size=1.9)
    pos["SUB" + s] = (94.8, y)
    ov.append(("knob", 94.8, y, RK - 1.2))

# ---- Mixer: each level on the line of its oscillator
rect(OSC_R + 1.0, OSC_Z, R - OSC_R - 1.0, OSC_STEP + OSC_H, ZONE)
heading("LEVELS", OSC_R + 2.8, OSC_Z + 3.6)
MX = [114.0, 126.4, 138.8, 153.0]
for n in (1, 2):
    y = OSC_Z + OSC_STEP * (n - 1) + 12.0
    knob("LEVEL_%d" % n, "OSC %d" % n, MX[0], y, RK, "knob")
    knob("SUB_LEVEL_%d" % n, "SUB %d" % n, MX[1], y, RK, "knob")
knob("NOISE", "NOISE", MX[2], OSC_Z + 12.0, RK, "knob")
knob("COLOR", "COLOR", MX[2], OSC_Z + OSC_STEP + 12.0, RK, "knob", bipolar=True)
line(MX[2], OSC_Z + 21.2, MX[2], OSC_Z + OSC_STEP + 4.6, 0.25)
line(146.0, OSC_Z + 3.0, 146.0, OSC_Z + OSC_STEP + OSC_H - 3.0, 0.15)
knob("VOLUME", "VOLUME", MX[3], OSC_Z + OSC_STEP - 0.5, RK, "knob", color=ORANGE)

# ---- Filter
FX = 76.5               # right edge of the filter
rect(L, MID_Z, FX - L, MID_H, ZONE)
heading("FILTER", L + 1.8, MID_Z + 3.4)
MY = sum(MID_Y) / 2
knob("CUTOFF", "CUTOFF", 12.0, MY - 0.2, 8.3, "lknob", size=2.3, color=ORANGE)
knob("RES", "RES", 28.0, MID_Y[0], RK, "knob")
knob("DRIVE", "DRIVE", 40.2, MID_Y[0], RK, "knob", bipolar=True)
knob("KEY", "KEY", 28.0, MID_Y[1], RK, "knob")
knob("FENV", "ENV", 40.2, MID_Y[1], RK, "knob", bipolar=True)
TX = 60.4
ring(TX, MY, RM, 0.35, dots=False)
dial(["LP24", "LP12", "LP6", "BP", "HP6", "HP12", "NOTCH", "PEAK"], TX, MY, RM, size=1.7)
text("TYPE", TX, MY + RM + 3.2, size=1.9)
pos["TYPE"] = (TX, MY)
ov.append(("knob", TX, MY, RM - 1.2))

# ---- Envelopes
E0 = FX + 1.0
rect(E0, MID_Z, R - E0, MID_H, ZONE)
EX = [E0 + 12.0 + 12.9 * i for i in range(6)]
heading("ENVELOPES", E0 + 1.8, MID_Z + 3.4)
for tag, name, y in (("F", "FILTER", MID_Y[0]), ("A", "AMP", MID_Y[1])):
    text(tag, E0 + 4.0, y + 1.6, size=4.0, color=ORANGE, weight="bold")
    led("ENV_LED_" + tag, E0 + 4.0, y + 4.8)
    for i, (ident, label) in enumerate((("ATK", "ATTACK"), ("DEC", "DECAY"), ("SUS", "SUSTAIN"), ("REL", "RELEASE"))):
        knob(tag + ident, label, EX[i], y, RK, "knob", size=1.8)
text("F = FILTER, A = AMP", EX[0] + 9.0, MID_Z + 3.3, size=1.5, color=WHITE, weight="normal", anchor="start", spacing=0.04)
knob("ENV_WAVE", "&gt; WAVE", EX[4], MID_Y[0], RK, "knob", bipolar=True, size=1.8)
knob("ENV_SHAPE", "&gt; SHAPE", EX[5], MID_Y[0], RK, "knob", bipolar=True, size=1.8)
knob("CURVE", "CURVE F + A", (EX[4] + EX[5]) / 2, MID_Y[1], RK, "knob", size=1.8)
# infinity sign at the RELEASE end stop of the amp
ix, iy = EX[3] + 5.4, MID_Y[1] + 4.6
for s in (-1, 1):
    elems.append('<circle cx="%s" cy="%s" r="0.55" fill="none" stroke="%s" stroke-width="0.3"/>' % (fmt(ix + s * 0.55), fmt(iy), ORANGE))

# ---- Inputs
rect(L, LOW_Z, 25.5, LOW_H, ZONE)
jack("VOCT_IN", "V/OCT", 8.0, IO_Y[0])
jack("GATE_IN", "GATE", 20.5, IO_Y[0])
jack("VEL_IN", "VEL", 8.0, IO_Y[1])
led("GATE_LED", 25.0, IO_Y[0] - 5.9)
for i, t in enumerate(("NO GATE", "CABLE", "= DRONE")):
    text(t, 20.5, IO_Y[1] - 1.8 + 2.4 * i, size=1.5, color=WHITE, weight="normal", spacing=0.02)

# ---- CV attenuverters above their jacks
C0, C1 = 28.0, 132.0
rect(C0, LOW_Z, C1 - C0, LOW_H, ZONE)
CV = [("WAVE_1", "WAVE 1"), ("WAVE_2", "WAVE 2"), ("SHAPE_1", "SHAPE 1"), ("SHAPE_2", "SHAPE 2"), ("FM_1", "FM 2 &gt; 1"),
      ("FM_2", "FM 1 &gt; 2"), ("CUTOFF", "CUTOFF"), ("FENV", "FILT ENV"), ("DRIVE", "DRIVE")]
for i, (ident, label) in enumerate(CV):
    x = C0 + (C1 - C0) / 9.0 * (i + 0.5)
    ring(x, UP_Y, 4.0, 0.3)
    centre_tick(x, UP_Y, 4.0)
    line(x, UP_Y + 4.8, x, JACK_LABEL - 1.2, 0.25)
    pos[ident + "_ATT"] = (x, UP_Y)
    ov.append(("trim", x, UP_Y, 3.0))
    jack(ident + "_IN", label, x, JACK_Y)

# ---- Outputs
rect(C1 + 1.2, LOW_Z, R - C1 - 1.2, LOW_H, OUTBOX, stroke=ORANGE)
jack("OSC1_OUT", "OSC 1", 140.4, IO_Y[0])
jack("OSC2_OUT", "OSC 2", 153.2, IO_Y[0])
jack("ENV_OUT", "ENV F", 140.4, IO_Y[1])
jack("MAIN_OUT", "OUT", 153.2, IO_Y[1], color=ORANGE, size=2.0)
led("OUT_LED", 158.2, IO_Y[1] - 6.1)


def switch_svg(up):
    ky = 0.5 if up else SW_H / 2
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" '
            'viewBox="0 0 %s %s">\n' % (fmt(SW_W), fmt(SW_H), fmt(SW_W), fmt(SW_H))
            + '<rect x="0.1" y="0.1" width="%s" height="%s" rx="0.6" fill="#050506" stroke="%s" stroke-width="0.2"/>\n' % (fmt(SW_W - 0.2), fmt(SW_H - 0.2), GREY)
            + '<rect x="0.5" y="%s" width="%s" height="%s" rx="0.35" fill="%s"/>\n' % (fmt(ky), fmt(SW_W - 1.0), fmt(SW_H / 2 - 0.5), WHITE if up else "#8a8e98")
            + '<path stroke="#17181c" stroke-width="0.3" d="M0.9 %sH%s"/>\n</svg>\n' % (fmt(ky + SW_H / 4 - 0.25), fmt(SW_W - 0.9)))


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
        elif kind == "switch":
            out.append('<rect x="%s" y="%s" width="%s" height="%s" fill="#c9ccd2"/>' % (fmt(x - SW_W / 2), fmt(y - SW_H / 2), fmt(SW_W), fmt(SW_H)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "Ambre.svg")
    png_out = os.path.join(ROOT, "res", "Ambre.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "ambre_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        for i in (0, 1):
            sw = os.path.join(ROOT, "res", "Ambre_switch_%d" % i)
            with open(sw + ".svg", "w", encoding="utf-8", newline="\n") as f:
                f.write(switch_svg(i == 1))
            inkscape(sw + ".svg", "--export-type=png", "--export-height=%d" % round(SW_H * PNG_HEIGHT / H), "--export-filename=" + sw + ".png")
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=1100", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Ambre/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Ambre.svg, %g HP)." % HP,
             "#pragma once", "", "namespace ambre_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace ambre_layout\n")
    with open(os.path.join(ROOT, "src", "AmbreLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Ambre.svg, res/Ambre.png (%g x %g mm, %d HP) and src/AmbreLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
