#!/usr/bin/env python3
"""
Génère le panel et les composants SVG du module 8xScope (20 HP).

Usage :
    python3 tools/8xScope/make_8xscope.py              # écrit les fichiers ci-dessous
    python3 tools/8xScope/make_8xscope.py --preview P  # écrit aussi dans P un PNG avec les
                                                       # composants et des courbes factices

Sous MSYS2 : /c/msys64/mingw64/bin/python3. Dépendance : Inkscape 1.x (variable INKSCAPE pour
un autre chemin), qui convertit le texte en contours et exporte le PNG.

Produit :
  res/8xScope.svg + .png           panel propre (sans composants), pour le plugin
  res/components/ScopeJack.svg
  res/components/ScopeKnob.svg
  res/components/ScopeSwitch_0.svg (levier en bas  = -5V..+5V)
  res/components/ScopeSwitch_1.svg (levier en haut = -10V..+10V)
  src/8xScope_layout.hpp           coordonnées en mm, partagées avec le .cpp

Toutes les unités sont en mm (1 HP = 5.08 mm). Sur le MetaModule, 128.5 mm = 240 px
(1.868 px/mm) : tailles de texte et épaisseurs de trait choisies en conséquence.
"""
import math
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")
PNG_HEIGHT = 240   # écran du MetaModule

PREVIEW = None
if "--preview" in sys.argv:
    if sys.argv[-1] == "--preview":
        sys.exit("--preview : indiquer le fichier PNG à écrire")
    PREVIEW = os.path.abspath(sys.argv[sys.argv.index("--preview") + 1])

# ---------------------------------------------------------------- géométrie
HP = 20
W = round(HP * 5.08, 2)          # 101.6 mm
H = 128.5

MARGIN = 3.5
NUM_W = 4.0                      # languette du numéro de channel
COL_GAP = 2.0
COL_W = (W - 2 * MARGIN - COL_GAP) / 2   # numéro + cadre
FRAME_W = COL_W - NUM_W
FRAME_H = 16.0
SCREEN_Y = 9.5

CTRL_LABEL_Y = 77.6
CTRL_Y = 84.2
RANGE_X, GAIN_X, TIME_X = 20.0, W / 2, 81.6

BOX_H = 17.0
IN_BOX_Y, OUT_BOX_Y = 90.5, 108.5
IN_Y = IN_BOX_Y + 9.3
OUT_Y = OUT_BOX_Y + 9.3
JACK_X = [W / 2 - 3.5 * 12 + 12 * i for i in range(8)]

# ---------------------------------------------------------------- couleurs
PANEL_BG = "#d9d9d6"
BOX_BG = "#c3c3bf"
INK = "#161616"
FONT = "DejaVu Sans, Arial, Helvetica, sans-serif"
BG_COL = ["#2e2e2e", "#000000"]          # alternance gris foncé / noir
CH_COL = ["#ffd400", "#00e5ff", "#39ff14", "#ff3df2",
          "#ff8c00", "#ff4040", "#6aa0ff", "#ffffff"]


def tab(ch):
    """Coin haut-gauche de la languette (numéro + cadre) du channel ch."""
    col, row = divmod(ch, 4)
    return MARGIN + col * (COL_W + COL_GAP), SCREEN_Y + row * FRAME_H


def frame(ch):
    """Cadre d'affichage (x, y, w, h) du channel ch, en mm."""
    x0, y0 = tab(ch)
    return x0 + NUM_W, y0, FRAME_W, FRAME_H


# ---------------------------------------------------------------- composants
JACK_SIZE = (8.0, 8.0)
KNOB_SIZE = (9.0, 9.0)
SWITCH_SIZE = (7.0, 10.0)


def jack_inner():
    return ('<circle cx="4" cy="4" r="3.9" fill="#9a9a96" stroke="#2a2a2a" stroke-width="0.3"/>'
            '<circle cx="4" cy="4" r="2.7" fill="#3b3b3b"/>'
            '<circle cx="4" cy="4" r="1.5" fill="#000000"/>')


def knob_inner():
    return ('<circle cx="4.5" cy="4.5" r="4.4" fill="#262626" stroke="#0c0c0c" stroke-width="0.3"/>'
            '<circle cx="4.5" cy="4.5" r="3.4" fill="#3a3a3a"/>'
            '<line x1="4.5" y1="4.5" x2="4.5" y2="1.3" stroke="#f2f2f2" '
            'stroke-width="0.9" stroke-linecap="round"/>')


def switch_inner(up):
    ly = 3.3 if up else 6.7
    return ('<rect x="0.5" y="0.5" width="6" height="9" rx="1" fill="#222222" stroke="#000000" stroke-width="0.3"/>'
            '<rect x="2.5" y="1.8" width="2" height="6.4" rx="1" fill="#000000"/>'
            f'<circle cx="3.5" cy="{ly}" r="1.9" fill="#e6e6e6" stroke="#888888" stroke-width="0.3"/>')


def comp_svg(size, inner):
    w, h = size
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" '
            f'viewBox="0 0 {w} {h}">{inner}</svg>\n')


def place(size, cx, cy, inner, rot=0.0):
    w, h = size
    r = f' rotate({rot} {w / 2} {h / 2})' if rot else ''
    return f'<g transform="translate({cx - w / 2:.2f} {cy - h / 2:.2f}){r}">{inner}</g>'


# ---------------------------------------------------------------- panel
def text(x, y, s, size, anchor="middle", fill=INK, weight="bold"):
    return (f'<text x="{x:.2f}" y="{y:.2f}" font-family="{FONT}" font-size="{size}" '
            f'font-weight="{weight}" text-anchor="{anchor}" fill="{fill}">{s}</text>')


# courbes factices pour la preview uniquement (tension en V en fonction de t dans [0,1])
WAVES = [
    lambda t: 8 * math.sin(2 * math.pi * 3 * t),
    lambda t: 5 * (2 * ((3 * t) % 1) - 1),
    lambda t: 5 if (4 * t) % 1 < 0.5 else -5,
    lambda t: 10 * (4 * abs(((2.5 * t) % 1) - 0.5) - 1),
    lambda t: 1.5 * math.sin(2 * math.pi * 5 * t),
    lambda t: 14 * math.sin(2 * math.pi * 2 * t),            # dépasse : écrêtée
    lambda t: 0.0,
    lambda t: 4 * math.sin(2 * math.pi * 2 * t) + 3 * math.sin(2 * math.pi * 7 * t),
]


def fake_curve(ch):
    fx, fy, fw, fh = frame(ch)
    mid = fy + fh / 2
    pts = []
    n = 80
    for i in range(n + 1):
        t = i / n
        v = max(-10.0, min(10.0, WAVES[ch](t)))
        pts.append(f"{fx + t * fw:.2f},{mid - v / 10 * (fh / 2):.2f}")
    return (f'<polyline points="{" ".join(pts)}" fill="none" stroke="{CH_COL[ch]}" '
            'stroke-width="0.5" stroke-linejoin="round"/>')


def panel(preview=False):
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">',
         f'<rect width="{W}" height="{H}" fill="{PANEL_BG}"/>',
         text(W / 2, 7.0, "8xScope", 5.0)]

    # écrans : fond alterné, numéro, cadre, ligne 0 V (statique -> pas de coût CPU)
    for ch in range(8):
        x0, y0 = tab(ch)
        fx, fy, fw, fh = frame(ch)
        o.append(f'<rect x="{x0:.2f}" y="{y0:.2f}" width="{COL_W:.2f}" height="{FRAME_H}" '
                 f'fill="{BG_COL[(ch % 4) % 2]}"/>')
        o.append(text(x0 + NUM_W / 2, y0 + FRAME_H / 2 + 1.4, ch + 1, 4.0, fill=CH_COL[ch]))
        o.append(f'<line x1="{fx:.2f}" y1="{fy + fh / 2:.2f}" x2="{fx + fw:.2f}" y2="{fy + fh / 2:.2f}" '
                 'stroke="#7a7a7a" stroke-width="0.5" stroke-dasharray="1 1"/>')
        o.append(f'<rect x="{fx:.2f}" y="{fy:.2f}" width="{fw:.2f}" height="{fh}" '
                 'fill="none" stroke="#5a5a5a" stroke-width="0.3"/>')
        if preview:
            o.append(fake_curve(ch))

    # contrôles
    o.append(text(RANGE_X, CTRL_LABEL_Y, "RANGE", 3.4))
    o.append(text(RANGE_X + 5.0, CTRL_Y - 1.6, "±10", 3.2, anchor="start", weight="normal"))
    o.append(text(RANGE_X + 5.0, CTRL_Y + 4.0, "±5", 3.2, anchor="start", weight="normal"))
    o.append(text(GAIN_X, CTRL_LABEL_Y, "GAIN", 3.4))
    o.append(text(TIME_X, CTRL_LABEL_Y, "TIME", 3.4))

    # rangées de jacks
    for label, by in (("IN", IN_BOX_Y), ("OUT", OUT_BOX_Y)):
        o.append(f'<rect x="{MARGIN}" y="{by}" width="{W - 2 * MARGIN:.2f}" height="{BOX_H}" '
                 f'rx="1.5" fill="{BOX_BG}"/>')
        o.append(text(W / 2, by + 3.7, label, 3.4))
        for i in range(8):
            o.append(text(JACK_X[i], by + 15.7, i + 1, 3.2, weight="normal"))

    if preview:
        o.append(place(SWITCH_SIZE, RANGE_X, CTRL_Y, switch_inner(True)))
        o.append(place(KNOB_SIZE, GAIN_X, CTRL_Y, knob_inner(), rot=-40))
        o.append(place(KNOB_SIZE, TIME_X, CTRL_Y, knob_inner(), rot=30))
        for y in (IN_Y, OUT_Y):
            for x in JACK_X:
                o.append(place(JACK_SIZE, x, y, jack_inner()))

    o.append('</svg>\n')
    return "\n".join(o)


# ---------------------------------------------------------------- en-tête partagé avec le .cpp
def layout_hpp():
    def arr(name, vals):
        return f'constexpr float {name}[8] = {{{", ".join(f"{v:.2f}f" for v in vals)}}};'

    fr = [frame(c) for c in range(8)]
    rgb = ", ".join("{%d, %d, %d}" % tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for c in CH_COL)
    return "\n".join([
        "// Généré par make_8xscope.py - ne pas éditer à la main (toutes les valeurs en mm)",
        "#pragma once",
        f"constexpr float PANEL_W_MM = {W}f;",
        f"constexpr float PANEL_H_MM = {H}f;",
        arr("FRAME_X", [f[0] for f in fr]),
        arr("FRAME_Y", [f[1] for f in fr]),
        f"constexpr float FRAME_W = {FRAME_W:.2f}f;",
        f"constexpr float FRAME_H = {FRAME_H:.2f}f;",
        arr("JACK_X", JACK_X),
        f"constexpr float JACK_IN_Y = {IN_Y:.2f}f;",
        f"constexpr float JACK_OUT_Y = {OUT_Y:.2f}f;",
        f"constexpr float RANGE_X = {RANGE_X:.2f}f;",
        f"constexpr float GAIN_X = {GAIN_X:.2f}f;",
        f"constexpr float TIME_X = {TIME_X:.2f}f;",
        f"constexpr float CTRL_Y = {CTRL_Y:.2f}f;",
        f"constexpr unsigned char CH_RGB[8][3] = {{{rgb}}};",
        "",
    ])


# ---------------------------------------------------------------- écriture
def write(path, content):
    """Écrit un fichier texte en gardant les fins de ligne du fichier existant."""
    full = os.path.join(ROOT, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    crlf = os.path.isfile(full) and b"\r\n" in open(full, "rb").read()
    with open(full, "w", encoding="utf-8", newline="\r\n" if crlf else "\n") as f:
        f.write(content)
    print("écrit :", full)


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def write_panel(path, content):
    """Écrit le panel (texte converti en contours par Inkscape) et son PNG."""
    full = os.path.join(ROOT, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    png = full[:-4] + ".png"
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "panel.svg")
        with open(src, "w", encoding="utf-8", newline="\n") as f:
            f.write(content)
        inkscape(src, "--export-text-to-path", "--export-plain-svg", "--export-filename=" + full)
    inkscape(full, "--export-type=png", f"--export-height={PNG_HEIGHT}", "--export-filename=" + png)
    print("écrit :", full)
    print("écrit :", png)


if __name__ == "__main__":
    write_panel("res/8xScope.svg", panel(False))
    write("res/components/ScopeJack.svg", comp_svg(JACK_SIZE, jack_inner()))
    write("res/components/ScopeKnob.svg", comp_svg(KNOB_SIZE, knob_inner()))
    write("res/components/ScopeSwitch_0.svg", comp_svg(SWITCH_SIZE, switch_inner(False)))
    write("res/components/ScopeSwitch_1.svg", comp_svg(SWITCH_SIZE, switch_inner(True)))
    write("src/8xScope_layout.hpp", layout_hpp())
    if PREVIEW:
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, "preview.svg")
            with open(src, "w", encoding="utf-8", newline="\n") as f:
                f.write(panel(True))
            inkscape(src, "--export-type=png", "--export-height=900", "--export-filename=" + PREVIEW)
        print("aperçu :", PREVIEW)
