#!/usr/bin/env python3
"""Rumble panel generator: res/Rumble.svg + res/Rumble.png (MetaModule)
+ src/RumbleLayout.hpp.

Same visual style as Seq185 / HiHat (dark background, orange title, grey rings). Text is written
as <text> then converted to outlines by Inkscape (MetaModule and Rack's nanosvg do not render
<text>).

Layout (28 HP): screen; sources with their own knobs; knobs of all sources, levels;
memories; evolution of the rumble and of the fill; one row of jacks. DISPLAY_SIZE keeps the 240 x 70 ratio of the canvas.

Requirements: Python 3 (standard library only) + Inkscape 1.x
(env INKSCAPE to override the path, default "C:/Program Files/Inkscape/bin/inkscape.exe"
on Windows, "inkscape" elsewhere).

Usage:
    python3 tools/Rumble/make_panel.py              # writes the three files
    python3 tools/Rumble/make_panel.py --preview P  # also writes a preview PNG with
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

HP = 28
W = round(HP * 5.08, 2)  # 142.24 mm
H = 128.5
PNG_HEIGHT = 240         # MetaModule panel images are 240 px high

BG, ZONE, OUTBOX = "#17181c", "#1f2127", "#0d0e10"
ORANGE, GREY, WHITE = "#ff7a2f", "#6b6f7a", "#e9e9ec"
FONT = "Segoe UI"

# ------------------------------------------------------------------ layout (mm)
LEFT = 2.4                            # left edge of the zones
GAP = 0.6                             # between zones
DISP_W, DISP_H = 120.0, 35.0          # 240 x 70 canvas units, see src/Rumble.cpp
DISP_X, DISP_Y = (W - DISP_W) / 2, 12.0
ROWS = (49.4, 69.0, 88.6)             # top of the rows
ZH = 18.6                             # height of a row
JACK_Y = 117.0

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
text("RUMBLE", 4.0, 8.6, size=4.8, color=ORANGE, weight="bold", anchor="start", spacing=0.12)
text("NotTooOld", W - 4.0, 8.6, size=2.0, color=GREY, weight="normal", anchor="end", spacing=0.15)

# ---- screen (drawn by the module)
rect(DISP_X - 1.2, DISP_Y - 1.2, DISP_W + 2.4, DISP_H + 2.4, OUTBOX, rx=1.0, stroke=GREY, sw=0.25)
pos["DISPLAY"] = (DISP_X, DISP_Y)
pos["DISPLAY_SIZE"] = (DISP_W, DISP_H)


def zones(top, groups):
    """groups: (title, [(width, draw function)]). Returns the right edge."""
    x = LEFT
    for title, items in groups:
        w = sum(i[0] for i in items)
        rect(x, top, w, ZH, ZONE)
        if title:
            text(title, x + 1.6, top + 2.7, size=1.6, color=GREY, weight="bold", anchor="start", spacing=0.1)
        for iw, draw in items:
            draw(x + iw / 2, top + 9.2)
            x += iw
        x += GAP
    return x


def K(ident, name, w=12.0, **kw):
    return w, lambda x, y: knob(ident, name, x, y, **kw)


def B(ident, name, w):
    return w, lambda x, y: button(ident, name, x, y)


# ---- row 1: the sources, each one with its own knobs
mem_x = zones(ROWS[0], [
    (None, [K("SOURCE", "SOURCE", 18.0, big=True, mutated=True)]),
    ("REVERB", [K("DECAY", "DECAY")]),
    ("DELAY", [K("REPEATS", "REPEATS")]),
    ("SYNTH", [K("COLOR", "COLOR"), K("TUNE", "TUNE"), K("NOTES", "NOTES"),
               K("SCALE", "SCALE", 15.0, values=("MIN", "PHRYG", "PENT")), B("LINE", "NEW LINE", 11.0)])])
sx, sy = pos["SOURCE"]
for name, dx, dy, anchor in (("REV", -6.0, 7.2, "end"), ("SYN", 6.0, 7.2, "start")):
    text(name, sx + dx, sy + dy, size=1.4, color=WHITE, anchor=anchor, spacing=0.02)

# ---- row 2: what acts on every source, then the levels
zones(ROWS[1], [
    (None, [K("GROOVE", "GROOVE", 18.0, big=True, mutated=True)]),
    ("ALL SOURCES", [K("DRIVE", "DRIVE", 12.2, mutated=True), K("CUTOFF", "CUTOFF", 12.2, mutated=True), K("GATE", "GATE", 12.2),
                     K("DUCK", "DUCK", 12.2), K("RELEASE", "RELEASE", 12.2)]),
    ("LEVELS", [K("LEVEL", "RUMBLE", 12.8), K("KICK_LEVEL", "KICK", 12.8)])])

# ---- memories, on the height of rows 1 and 2
mem_w = W - LEFT - mem_x
rect(mem_x, ROWS[0], mem_w, ROWS[1] + ZH - ROWS[0], ZONE)
text("MEMORY", mem_x + 1.6, ROWS[0] + 2.7, size=1.6, color=GREY, weight="bold", anchor="start", spacing=0.1)
arrays["MEMORY"] = [(mem_x + mem_w / 2 + (i % 4 - 1.5) * 7.5, ROWS[0] + 9.8 + (i // 4) * 13.4) for i in range(8)]
for i, (x, y) in enumerate(arrays["MEMORY"]):
    text(str(i + 1), x, y + 6.2, size=2.0)
    ov.append(("button", x, y, 3.0))
text("SHORT PRESS: RECALL", mem_x + mem_w / 2, ROWS[1] + 14.6, size=1.5, color=GREY, weight="normal")
text("LONG PRESS: SAVE", mem_x + mem_w / 2, ROWS[1] + 17.0, size=1.5, color=GREY, weight="normal")

# ---- row 3: evolution of the rumble, evolution of the fill
end = zones(ROWS[2], [
    ("RUMBLE VARIATION", [B("NEW", "NEW", 10.4), B("BACK", "BACK", 9.8), K("MUTATE", "MUTATE", 12.4, mutated=True),
                          K("EVERY", "EVERY", 16.8, values=("1", "2", "4", "8", "16", "32")), B("HOLD", "HOLD", 9.8)]),
    ("FILL", [K("FILL_TYPE", "AUTO FILL", 18.4, values=("OFF", "FILL", "RISE", "BOTH")),
              K("FILL_LEN", "LENGTH", 13.6, values=("1/2", "1", "2")), B("NEW_FILL", "NEW FILL", 11.6),
              K("FILL_MUTATE", "MUTATE", 12.4), B("HOLD_FILL", "HOLD FILL", 12.0), B("FILL", "FILL", 9.6)])])
assert end - GAP <= W - LEFT + 0.05, end

# ---- one row of jacks
JP, JG = 9.35, 1.75                   # pitch, extra gap between groups
GROUPS = [(("KICK_IN", "KICK"), ("TRIG_IN", "TRIG"), ("CLOCK_IN", "CLOCK"), ("RESET_IN", "RESET")),
          (("VOCT_IN", "V/OCT"), ("SOURCE_IN", "SOURCE"), ("CUTOFF_IN", "CUTOFF"), ("LEVEL_IN", "LEVEL")),
          (("NEW_IN", "NEW"), ("LINE_IN", "LINE"), ("FILL_IN", "FILL")),
          (("DUCK_OUT", "DUCK"), ("RUMBLE_OUT", "RUMBLE"), ("MIX_OUT", "MIX"))]
x = (W - 13 * JP - 3 * JG) / 2
for gi, group in enumerate(GROUPS):
    out = gi == 3
    rect(x - 4.95, JACK_Y - 8.4, (len(group) - 1) * JP + 9.9, 15.0, OUTBOX if out else ZONE, **(dict(stroke=ORANGE) if out else {}))
    for ident, name in group:
        text(name, x, JACK_Y - 5.4, size=1.75, color=ORANGE if out else WHITE)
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
    svg_out = os.path.join(ROOT, "res", "Rumble.svg")
    png_out = os.path.join(ROOT, "res", "Rumble.png")
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "rumble_text.svg")
        with open(src, "w", encoding="utf-8") as f:
            f.write(SVG_HEAD + "\n".join(elems) + "\n</svg>\n")
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + svg_out)
        inkscape(svg_out, "--export-type=png", "--export-height=%d" % PNG_HEIGHT, "--export-filename=" + png_out)
        if preview:
            pv = os.path.join(tmp, "preview.svg")
            with open(pv, "w", encoding="utf-8") as f:
                f.write(SVG_HEAD + "\n".join(elems + overlay_elems()) + "\n</svg>\n")
            inkscape(pv, "--export-type=png", "--export-height=900", "--export-filename=" + preview)

    lines = ["// AUTO-GENERATED by tools/Rumble/make_panel.py - do not edit.",
             "// Positions in millimetres, panel origin top-left (res/Rumble.svg, %g HP)." % HP,
             "#pragma once", "", "namespace rumble_layout {",
             "struct Pos { float x, y; };", ""]
    for k, (x, y) in pos.items():
        lines.append("constexpr Pos %s{%.3ff, %.3ff};" % (k, x, y))
    lines.append("")
    for k, pts in arrays.items():
        lines.append("constexpr Pos %s[%d] = {%s};" % (k, len(pts), ", ".join("{%.3ff, %.3ff}" % p for p in pts)))
    lines.append("}  // namespace rumble_layout\n")
    with open(os.path.join(ROOT, "src", "RumbleLayout.hpp"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote res/Rumble.svg, res/Rumble.png (%g x %g mm, %d HP) and src/RumbleLayout.hpp"
          % (W, H, HP))
    if preview:
        print("wrote preview", preview)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
