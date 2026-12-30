#!/usr/bin/env python3
"""BassLines panel generator: res/BassLines.svg + res/BassLines.png (MetaModule)
+ src/BassLinesLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (36 HP): screen and the four slots (one row each); playing and variation knobs; chain and
step editing; one row of jacks. DISPLAY_SIZE keeps the 240 x 100 ratio of the canvas.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/BassLines/make_panel.py              # writes the three files
    python3 tools/BassLines/make_panel.py --preview P  # also writes a preview PNG with
                                                          # component placeholders to P
"""
import math
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

HP = 36
W = round(HP * 5.08, 2)  # 182.88 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
LEFT = 2.4                            # left edge of the zones
GAP = 0.6                             # between zones
DISP_W, DISP_H = 109.2, 45.5          # 240 x 100 canvas units, see src/BassLines.cpp
DISP_X, DISP_Y = 3.6, 13.6
JACK_Y = 115.6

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
        circle(cx - d, cy + d, 0.4, col)
        circle(cx + d, cy + d, 0.4, col)
        circle(cx, cy - r, 0.4, col)  # centre mark


def rect(x, y, w, h, fill, rx=1.2, stroke=None, sw=0.3):
    st = ' stroke="%s" stroke-width="%s"' % (stroke, sw) if stroke else ""
    elems.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
                 % (fmt(x), fmt(y), fmt(w), fmt(h), rx, fill, st))


def triangle(cx, cy, s, direction, col=ORANGE):
    pts = {"up": [(0, -1), (0.9, 0.6), (-0.9, 0.6)], "down": [(0, 1), (0.9, -0.6), (-0.9, -0.6)],
           "left": [(-1, 0), (0.6, -0.9), (0.6, 0.9)], "right": [(1, 0), (-0.6, -0.9), (-0.6, 0.9)]}[direction]
    d = "M" + " L".join("%s %s" % (fmt(cx + px * s), fmt(cy + py * s)) for px, py in pts) + "Z"
    elems.append('<path fill="%s" d="%s"/>' % (col, d))


# ------------------------------------------------------------------ build
def around(x, y, r, names):
    """Values of a stepped knob, written where its pointer goes (Rack knobs turn +-0.83 pi)."""
    for i, name in enumerate(names):
        t = math.pi * 0.83 * (2.0 * i / (len(names) - 1) - 1.0)
        dx, dy = math.sin(t), -math.cos(t)
        circle(x + r * dx, y + r * dy, 0.4, WHITE)
        anchor = "middle" if abs(dx) < 0.1 else ("start" if dx > 0 else "end")
        text(name, x + (r + 0.9) * dx + (0.0 if dy < 0.5 else math.copysign(0.7, dx)), y + (r + 0.9) * dy + (0.0 if dy < -0.8 else 0.55), size=1.6, color=WHITE, anchor=anchor, spacing=0.02)


def knob(ident, name, x, y, big=False, mutated=False, values=None):
    """mutated: orange ring = moved by the MUTATE of the rumble. big: SOURCE and GROOVE."""
    r = 7.3 if big else 5.0
    cy = y - 0.9 if big else y
    ring(x, cy, r, 0.65 if mutated else 0.3, ORANGE if mutated else GREY, dots=not (mutated or values))
    if values:
        around(x, cy, r, values)
    text(name, x, y + 8.4, size=2.5 if big else 2.1, weight="bold" if big else "600")
    pos[ident] = (x, cy)
    ov.append(("knob", x, cy, 6.35 if big else 4.2))


def button(ident, name, x, y):
    text(name, x, y + 8.4, size=1.8, color=ORANGE, weight="bold")
    pos[ident] = (x, y)
    ov.append(("button", x, y, 3.7))


def jack(ident, name, x, y, color=WHITE):
    text(name, x, y - 5.8, size=2.0, color=color)
    pos[ident] = (x, y)
    ov.append(("jack", x, y, 4.2))


rect(0, 0, W, H, BG, rx=0)
text("BASSLINES", 4.0, 8.6, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", 113.0, 8.6, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- screen (drawn by the module)
rect(DISP_X - 1.2, DISP_Y - 1.2, DISP_W + 2.4, DISP_H + 2.4, OUTBOX, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)

# ---- slots: one row each, column titles above
SX, SY, SW, SH = 116.4, 3.4, W - LEFT - 116.4, 57.2
rect(SX, SY, SW, SH, ZONE)
COLS = [("PLAY", "PLAY", 11.4), ("STYLE", "STYLE", 23.4), ("LINE", "LINE", 34.9), ("LENGTH", "LENGTH", 46.4), ("BARS", "BARS", 57.9)]
for ident, name, dx in COLS:
    text(name, SX + dx, SY + 3.6, size=2.0, color=ORANGE if ident == "PLAY" else WHITE, weight="bold")
    arrays[ident] = [(SX + dx, SY + 11.4 + 13.0 * i) for i in range(4)]
    for x, y in arrays[ident]:
        if ident != "PLAY":
            ring(x, y, 5.0, 0.3)
        ov.append(("button" if ident == "PLAY" else "knob", x, y, 3.7 if ident == "PLAY" else 4.2))
for i in range(4):
    text("ABCD"[i], SX + 3.9, SY + 12.8 + 13.0 * i, size=4.2, color=ORANGE, weight="bold")


def zones(top, h, groups, cy):
    x = LEFT
    for title, items in groups:
        w = sum(i[0] for i in items)
        rect(x, top, w, h, ZONE)
        text(title, x + 1.6, top + 2.7, size=1.6, color=GREY, weight="bold", anchor="start", spacing=0.1)
        for iw, draw in items:
            draw(x + iw / 2, top + cy)
            x += iw
        x += GAP
    return x


def K(ident, name, w, **kw):
    return w, lambda x, y: knob(ident, name, x, y, **kw)


def B(ident, name, w):
    return w, lambda x, y: button(ident, name, x, y)


end = zones(63.0, 19.4, [
    ("PLAY", [K("TEMPO", "TEMPO", 14.6), K("ROOT", "ROOT", 14.6), K("OCTAVE", "OCTAVE", 14.6), K("GATE", "GATE", 14.6), K("SWING", "SWING", 14.6)]),
    ("VARIATION (CENTRE / ZERO = ORIGINAL LINE)", [K("DENSITY", "DENSITY", 15.0), K("VARIATION", "VARIATION", 15.0), K("ACCENT", "ACCENT", 15.0),
                   K("SLIDE", "SLIDE", 15.0), K("ROTATE", "ROTATE", 15.0), B("NEW", "NEW", 14.7), B("KEEP", "KEEP", 14.7)])], 10.0)
assert abs(end - GAP - (W - LEFT)) < 0.3, end
end = zones(83.0, 19.4, [
    ("CHAIN", [B("CHAIN", "CHAIN", 16.0), K("ORDER", "ORDER", 27.6, values=("ABCD", "ABACAD", "RND"))]),
    ("EDIT", [K("STEP", "STEP", 20.0), K("NOTE", "NOTE", 20.0), B("ON", "ON / OFF", 18.8), B("ED_ACCENT", "ACCENT", 18.8), B("ED_SLIDE", "SLIDE", 18.8),
              B("TIE", "TIE", 18.8), B("UNDO", "UNDO", 18.6)])], 10.0)
assert abs(end - GAP - (W - LEFT)) < 0.3, end

# ---- one row of jacks
JP, JG = 12.6, 3.0
GROUPS = [(("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET")),
          (("TRANSP_IN", "TRANSP"), ("SLOT_IN", "SLOT"), ("NEW_IN", "NEW"), ("DENSITY_IN", "DENSITY"), ("VARIATION_IN", "VARIATION")),
          (("VOCT_OUT", "V/OCT"), ("GATE_OUT", "GATE"), ("VEL_OUT", "VELOCITY"), ("ACCENT_OUT", "ACCENT"), ("SLIDE_OUT", "SLIDE"), ("EOC_OUT", "EOC"))]
x = (W - 12 * JP - 2 * JG) / 2
for gi, group in enumerate(GROUPS):
    out = gi == 2
    rect(x - 6.2, JACK_Y - 9.0, (len(group) - 1) * JP + 12.4, 15.6, OUTBOX if out else ZONE, **(dict(stroke=ORANGE) if out else {}))
    for ident, name in group:
        text(name, x, JACK_Y - 5.6, size=1.9, color=ORANGE if out else WHITE)
        pos[ident] = (x, JACK_Y)
        ov.append(("jack", x, JACK_Y, 4.0))
        x += JP
    x += JG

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
        elif kind == "pad":
            out.append('<rect x="%s" y="%s" width="%s" height="%s" rx="0.8" fill="#3a6" stroke="#222" stroke-width="0.2"/>'
                       % (fmt(x - r), fmt(y - r), fmt(2 * r), fmt(2 * r)))
    return out


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def main(argv):
    preview = argv[argv.index("--preview") + 1] if "--preview" in argv else None
    svg_out = os.path.join(ROOT, "res", "BassLines.svg")
    png_out = os.path.join(ROOT, "res", "BassLines.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "basslines_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/BassLines/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/BassLines.svg, %g HP)." % HP,
             "#pragma once", "", "namespace basslines_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace basslines_layout\n")
    with open(os.path.join(ROOT, "src", "BassLinesLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/BassLines.svg, res/BassLines.png (%g x %g mm, %d HP) and src/BassLinesLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
