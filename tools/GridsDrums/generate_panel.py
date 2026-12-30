#!/usr/bin/env python3
"""
Génère la face avant SVG (28 HP) sans affichage pas-à-pas (style Grids)
et le header C++ src/panel_coords.hpp pour VCV Rack 2 et 4ms MetaModule.

Module retiré du plugin (remplacé par GrooveDrums) : tout est écrit dans l'archive
tools/GridsDrums/ (res/GridsDrums.svg + .png, src/panel_coords.hpp), jamais dans le plugin.

Usage : python3 tools/GridsDrums/generate_panel.py
Sous MSYS2 : /c/msys64/mingw64/bin/python3. Dépendance : Inkscape 1.x (variable INKSCAPE pour
un autre chemin), qui convertit le texte en contours et exporte le PNG.
"""

import os
import subprocess
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")
PNG_HEIGHT = 240   # écran du MetaModule

HP = 28
WIDTH_MM = HP * 5.08   # 142.24 mm
HEIGHT_MM = 128.5      # Hauteur Eurorack 3U

# Coordonnées X
X_GLOBAL = 13.0
TRACK_X = [36.0, 59.0, 82.0, 105.0, 128.0]
TRACK_NAMES = ["KICK", "SNARE", "CLAP", "HH CL", "HH OP"]

# Coordonnées Y (contrôles globaux)
Y_TEMPO = 22.0
Y_CLK_LED = 29.5
Y_SWING = 38.5
Y_CLOCK_RATE = 52.0
Y_GLOBAL_VEL = 66.0
Y_CLK_IN = 97.5
Y_RST_IN = 113.5

# Coordonnées Y (pistes)
Y_TRACK_LED = 16.0
Y_KNOBS = [
    ("PAT",   24.0),
    ("SHIFT", 38.5),
    ("PROB",  53.0),
    ("GATE",  67.5),
    ("LEN",   82.0),
]
Y_GATE_OUT = 97.5
Y_VEL_OUT = 113.5


def svg_text(x, y, text, size=2.1, fill="#E6E8EC", weight="bold", anchor="middle"):
    return (
        f'<text x="{x:.2f}" y="{y:.2f}" font-family="DejaVu Sans, Arial, sans-serif" '
        f'font-size="{size:.2f}" font-weight="{weight}" fill="{fill}" '
        f'text-anchor="{anchor}">{text}</text>'
    )


def write(path, content):
    """Écrit un fichier texte en gardant les fins de ligne du fichier existant."""
    full = os.path.join(HERE, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    crlf = os.path.isfile(full) and b"\r\n" in open(full, "rb").read()
    with open(full, "w", encoding="utf-8", newline="\r\n" if crlf else "\n") as f:
        f.write(content)
    print("écrit :", full)


def inkscape(*args):
    subprocess.run([INKSCAPE] + list(args), check=True, capture_output=True)


def write_panel(path, content):
    """Écrit le panel (texte converti en contours par Inkscape) et son PNG."""
    full = os.path.join(HERE, path)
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


def panel_svg():
    lines = [
        '<?xml version="1.0" encoding="UTF-8" standalone="no"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH_MM:.2f}mm" height="{HEIGHT_MM:.2f}mm" '
        f'viewBox="0 0 {WIDTH_MM:.2f} {HEIGHT_MM:.2f}">',
        '  <defs>',
        '    <linearGradient id="bgGrad" x1="0" y1="0" x2="0" y2="1">',
        '      <stop offset="0%" stop-color="#20232A"/>',
        '      <stop offset="100%" stop-color="#14161B"/>',
        '    </linearGradient>',
        '  </defs>',
        '',
        '  <!-- Fond de panneau -->',
        f'  <rect x="0" y="0" width="{WIDTH_MM:.2f}" height="{HEIGHT_MM:.2f}" fill="url(#bgGrad)"/>',
        f'  <rect x="0.4" y="0.4" width="{WIDTH_MM - 0.8:.2f}" height="{HEIGHT_MM - 0.8:.2f}" '
        f'fill="none" stroke="#343942" stroke-width="0.6"/>',
        '',
        '  <!-- Titre -->',
        f'  {svg_text(WIDTH_MM / 2.0, 6.5, "POLYGRIDS 5", size=3.4, fill="#F3F5F8")}',
        f'  <line x1="6.0" y1="8.5" x2="{WIDTH_MM - 6.0:.2f}" y2="8.5" stroke="#2F343D" stroke-width="0.4"/>',
        '',
        '  <!-- Colonne Globale -->',
        f'  <rect x="3.5" y="10.0" width="19.0" height="112.0" rx="1.8" fill="#1A1D23" stroke="#2D323B" stroke-width="0.4"/>',
        f'  {svg_text(X_GLOBAL, 13.2, "MASTER", size=2.2, fill="#9BA3B0")}',
        f'  {svg_text(X_GLOBAL, Y_TEMPO - 5.2, "TEMPO", size=1.95)}',
        f'  {svg_text(X_GLOBAL, Y_SWING - 4.7, "SWING", size=1.9)}',
        f'  {svg_text(X_GLOBAL, Y_CLOCK_RATE - 4.7, "RATE", size=1.9)}',
        f'  {svg_text(X_GLOBAL, Y_GLOBAL_VEL - 4.7, "VEL", size=1.9)}',
        '',
        '  <!-- Jacks Entrées Globales -->',
        f'  <rect x="5.5" y="90.0" width="15.0" height="29.5" rx="1.5" fill="#232730" stroke="#3A404C" stroke-width="0.4"/>',
        f'  {svg_text(X_GLOBAL, Y_CLK_IN - 4.8, "CLK", size=2.0)}',
        f'  {svg_text(X_GLOBAL, Y_RST_IN - 4.8, "RST", size=2.0)}',
    ]

    for i, (tx, name) in enumerate(zip(TRACK_X, TRACK_NAMES)):
        accent = "#E08A3C" if i == 0 else ("#4DA3FF" if i in (1, 2) else "#52C48A")
        lines.append(f'  <!-- Piste {name} -->')
        lines.append(
            f'  <rect x="{tx - 10.2:.2f}" y="10.0" width="20.4" height="112.0" rx="1.8" '
            f'fill="#191C22" stroke="#2B3039" stroke-width="0.4"/>'
        )
        lines.append(
            f'  <rect x="{tx - 10.2:.2f}" y="10.0" width="20.4" height="4.4" rx="1.2" '
            f'fill="{accent}" fill-opacity="0.24"/>'
        )
        lines.append(f'  {svg_text(tx, 13.1, name, size=2.25, fill="#F3F5F8")}')

        for label, ky in Y_KNOBS:
            lines.append(f'  {svg_text(tx, ky - 4.7, label, size=1.9, fill="#C8CDD6")}')

        lines.append(
            f'  <rect x="{tx - 8.4:.2f}" y="90.0" width="16.8" height="29.5" rx="1.5" '
            f'fill="#D8DCE3" stroke="#9AA2B0" stroke-width="0.4"/>'
        )
        lines.append(f'  {svg_text(tx, Y_GATE_OUT - 4.8, "GATE", size=1.9, fill="#181B20")}')
        lines.append(f'  {svg_text(tx, Y_VEL_OUT - 4.8, "VEL", size=1.9, fill="#181B20")}')

    # Indication Choke entre HH CL (index 3) et HH OP (index 4)
    x_cl = TRACK_X[3]
    x_op = TRACK_X[4]
    x_mid = (x_cl + x_op) / 2.0
    lines.extend([
        '  <!-- Choke HH CL -> HH OP -->',
        f'  <path d="M {x_cl:.2f} 87.2 L {x_cl:.2f} 88.6 L {x_op:.2f} 88.6 L {x_op:.2f} 87.2" '
        f'fill="none" stroke="#52C48A" stroke-width="0.45"/>',
        f'  <rect x="{x_mid - 5.2:.2f}" y="87.2" width="10.4" height="2.6" rx="0.6" fill="#14161B"/>',
        f'  {svg_text(x_mid, 89.1, "CHOKE", size=1.65, fill="#52C48A")}',
    ])

    for mx in (7.5, WIDTH_MM - 7.5):
        for my in (3.0, HEIGHT_MM - 3.0):
            lines.append(
                f'  <circle cx="{mx:.2f}" cy="{my:.2f}" r="1.6" fill="#0D0F12" stroke="#454B57" stroke-width="0.35"/>'
            )

    lines.append('</svg>')
    return "\n".join(lines)


def header():
    return f"""#pragma once
// Généré automatiquement par generate_panel.py - Ne pas éditer à la main

namespace PanelCoords {{
    static constexpr int PANEL_HP = {HP};
    static constexpr float PANEL_WIDTH_MM = {WIDTH_MM:.2f}f;
    static constexpr float PANEL_HEIGHT_MM = {HEIGHT_MM:.2f}f;

    // Globaux
    static constexpr float X_GLOBAL = {X_GLOBAL:.2f}f;
    static constexpr float Y_TEMPO = {Y_TEMPO:.2f}f;
    static constexpr float Y_CLK_LED = {Y_CLK_LED:.2f}f;
    static constexpr float Y_SWING = {Y_SWING:.2f}f;
    static constexpr float Y_CLOCK_RATE = {Y_CLOCK_RATE:.2f}f;
    static constexpr float Y_GLOBAL_VEL = {Y_GLOBAL_VEL:.2f}f;
    static constexpr float Y_CLK_IN = {Y_CLK_IN:.2f}f;
    static constexpr float Y_RST_IN = {Y_RST_IN:.2f}f;

    // Pistes
    static constexpr float TRACK_X[5] = {{{", ".join(f"{x:.2f}f" for x in TRACK_X)}}};
    static constexpr float Y_TRACK_LED = {Y_TRACK_LED:.2f}f;
    static constexpr float Y_PAT_KNOB = {Y_KNOBS[0][1]:.2f}f;
    static constexpr float Y_SHIFT_KNOB = {Y_KNOBS[1][1]:.2f}f;
    static constexpr float Y_PROB_KNOB = {Y_KNOBS[2][1]:.2f}f;
    static constexpr float Y_GATE_KNOB = {Y_KNOBS[3][1]:.2f}f;
    static constexpr float Y_LEN_KNOB = {Y_KNOBS[4][1]:.2f}f;
    static constexpr float Y_GATE_OUT = {Y_GATE_OUT:.2f}f;
    static constexpr float Y_VEL_OUT = {Y_VEL_OUT:.2f}f;
}}
"""


if __name__ == "__main__":
    write_panel("res/GridsDrums.svg", panel_svg())
    write("src/panel_coords.hpp", header())
