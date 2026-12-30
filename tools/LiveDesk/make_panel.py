#!/usr/bin/env python3
"""LiveDesk panel generator: res/LiveDesk.svg + res/LiveDesk.png (MetaModule) + src/LiveDeskLayout.hpp.

Same style and screen as SeqSampler (docs/Specs/LiveDesk_Specs.md section 9): screen, four stereo
and four mono inputs, clock and reset, master and three stereo sends, MIDI LED (top right).
Text is converted to outlines by Inkscape.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path). Under MSYS2 use /c/msys64/mingw64/bin/python3.

Usage:
    python3 tools/LiveDesk/make_panel.py              # writes the three files
    python3 tools/LiveDesk/make_panel.py --preview P  # also writes a preview PNG with
                                                   # component placeholders to P

The screen is drawn on a virtual 240 x 140 canvas (MetaModule screen pixels):
DISPLAY_SIZE keeps that ratio.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 28
W = round(HP * 5.08, 2)  # 142.24 mm
H = 128.5
PNG_HEIGHT = 240

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
CANVAS_W, CANVAS_H = 240.0, 140.0
DISP_W = 120.0
DISP_H = round(DISP_W * CANVAS_H / CANVAS_W, 3)
DISP_X = (W - DISP_W) / 2
DISP_Y = 12.5
ZONE_TOP = DISP_Y + DISP_H + 2.4
ROW_A = ZONE_TOP + 11.2
ROW_B = ROW_A + 20.2
SMALL = 2.5      # labels
CAPTION = 2.2    # captions under the boxes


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


def rect(x, y, w, h, fill, rx=1.2, stroke=None):
    st = ' stroke="%s" stroke-width="0.3"' % stroke if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def comp(kind, ident, x, y, r):
    pos[ident] = (x, y)
    ov.append((kind, x, y, r))


def jack(ident, label, x, y, color=WHITE):
    text(label, x, y - 5.6, size=SMALL, color=color, weight="bold" if color == ORANGE else "600", spacing=0.02)
    comp("jack", ident, x, y, 4.2)


# ------------------------------------------------------------------ build
rect(0, 0, W, H, BG, rx=0)
text("LIVEDESK", W / 2, 7.2, size=4.0, color=ORANGE, weight="bold", spacing=0.08)
text("8-CHANNEL LIVE MIXER + LOOPER", W / 2, 10.7, size=2.2, color=GREY, weight="normal", spacing=0.03)

# MIDI activity LED, top right
text("MIDI", 129.5, 5.4, size=CAPTION, color=GREY, weight="normal", anchor="end")
comp("led", "LED_MIDI", 133.0, 4.6, 1.2)

# screen frame (the screen itself is drawn by the module)
rect(DISP_X - 1.0, DISP_Y - 1.0, DISP_W + 2.0, DISP_H + 2.0, OUTBOX, rx=1.5, stroke=GREY)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

rect(1.5, ZONE_TOP, W - 3.0, H - ZONE_TOP - 1.5, ZONE)

# stereo pairs: L above R, close together in one frame
PAIR_L = ZONE_TOP + 11.6
PAIR_R = PAIR_L + 9.8


def pair(ident_l, ident_r, label, x, color=WHITE):
    rect(x - 4.9, PAIR_L - 4.9, 9.8, PAIR_R - PAIR_L + 9.8, "#30333c", rx=4.9, stroke=color if color == ORANGE else GREY)
    text(label, x, PAIR_L - 6.3, size=SMALL, color=color, weight="bold" if color == ORANGE else "600", spacing=0.02)
    text("L/R", x, PAIR_R + 7.7, size=CAPTION, color=GREY, weight="normal")
    comp("jack", ident_l, x, PAIR_L, 4.2)
    comp("jack", ident_r, x, PAIR_R, 4.2)


# inputs: one column per channel; 1-4 stereo, 5-8 mono; clock and reset
IX = [8.6 + 10.5 * i for i in range(4)] + [51.5 + 10.2 * i for i in range(4)]
for i in range(4):
    pair("IN_%d" % (i + 1), "IN_R%d" % (i + 1), "%d" % (i + 1), IX[i])
    text("%d" % (i + 5), IX[i + 4], PAIR_L - 6.3, size=SMALL, spacing=0.02)
    comp("jack", "IN_%d" % (i + 5), IX[i + 4], PAIR_L, 4.2)
text("STEREO IN", (IX[0] + IX[3]) / 2, H - 4.2, size=CAPTION, color=GREY, weight="normal")
text("MONO IN", (IX[4] + IX[7]) / 2, PAIR_L + 7.4, size=CAPTION, color=GREY, weight="normal")
jack("CLOCK_IN", "CLOCK", IX[5], ROW_B)
jack("RESET_IN", "RESET", IX[7], ROW_B)

# outputs: master and three sends, stereo
OX = [97.6 + 11.6 * i for i in range(4)]
rect(OX[0] - 6.4, ZONE_TOP + 1.2, OX[3] - OX[0] + 12.8, H - ZONE_TOP - 4.0, OUTBOX, stroke=ORANGE)
for x, lab in zip(OX, ("MAIN", "AUX1", "AUX2", "AUX3")):
    pair(lab + "_L", lab + "_R", lab, x, ORANGE)
text("OUTPUTS", (OX[0] + OX[3]) / 2, H - 4.2, size=CAPTION, color=GREY, weight="normal")

SVG_HEAD = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
            % (fmt(W), fmt(H), fmt(W), fmt(H)))


def overlay_elems():
    out = ['<rect x="%s" y="%s" width="%s" height="%s" fill="#000"/>'
           % (fmt(DISP_X), fmt(DISP_Y), fmt(DISP_W), fmt(DISP_H))]
    for kind, x, y, r in ov:
        if kind == "jack":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#8a909c" stroke="#333" stroke-width="0.15"/>' % (fmt(x), fmt(y), fmt(r)))
            out.append('<circle cx="%s" cy="%s" r="1.8" fill="#111"/>' % (fmt(x), fmt(y)))
        elif kind == "led":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#3c8"/>' % (fmt(x), fmt(y), fmt(r)))
        elif kind == "knob":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#333" stroke="#999" stroke-width="0.3"/>' % (fmt(x), fmt(y), fmt(r)))
        elif kind == "button":
            out.append('<circle cx="%s" cy="%s" r="%s" fill="#555"/>' % (fmt(x), fmt(y), fmt(r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "LiveDesk.svg")
    png_out = os.path.join(ROOT, "res", "LiveDesk.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "livedesk_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/LiveDesk/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/LiveDesk.svg, %g HP)." % HP,
             "// DISPLAY is the top-left corner of the screen, DISPLAY_SIZE its width / height",
             "// (virtual canvas %g x %g)." % (CANVAS_W, CANVAS_H),
             "#pragma once", "", "namespace livedesk_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("}  // namespace livedesk_layout\n")
    with open(os.path.join(ROOT, "src", "LiveDeskLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/LiveDesk.svg, res/LiveDesk.png (%g x %g mm, %d HP) and src/LiveDeskLayout.hpp" % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
