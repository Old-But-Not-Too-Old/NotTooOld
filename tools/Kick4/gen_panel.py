#!/usr/bin/env python3
"""Génère res/Kick4.svg et res/Kick4.png (panneau 12 HP) : texte converti en tracés, aucun <text>.

Usage :
    python3 tools/Kick4/gen_panel.py              # écrit les deux fichiers
    python3 tools/Kick4/gen_panel.py --preview P  # écrit aussi dans P un PNG avec les composants

Sous MSYS2 : /c/msys64/mingw64/bin/python3. Dépendances : fonttools et Inkscape 1.x (variable
INKSCAPE pour un autre chemin). Polices : Poppins-Bold.ttf et Poppins-Medium.ttf (OFL,
https://github.com/google/fonts/tree/main/ofl/poppins), dans tools/Kick4/fonts/, installées dans
le système, ou dans le dossier donné par la variable POPPINS_DIR.  Les coordonnées (mm) DOIVENT rester
synchronisées avec Kick4Widget dans src/Kick4.cpp (voir le dictionnaire POS)."""
import math, os, subprocess, sys, tempfile
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")
PNG_HEIGHT = 240   # écran du MetaModule

FONT_DIRS = [os.environ.get("POPPINS_DIR"), os.path.join(HERE, "fonts"),
             os.path.join(os.environ.get("LOCALAPPDATA") or os.path.expanduser("~/AppData/Local"),
                          "Microsoft", "Windows", "Fonts"),
             "C:/Windows/Fonts", "/usr/share/fonts/truetype/google-fonts"]

def find_font(name):
    for d in FONT_DIRS:
        if d and os.path.isfile(os.path.join(d, name)):
            return os.path.join(d, name)
    sys.exit(f"{name} introuvable : le télécharger depuis https://github.com/google/fonts/tree/main/ofl/poppins "
             f"et le placer dans {os.path.join(HERE, 'fonts')}")

BOLD, MED = find_font("Poppins-Bold.ttf"), find_font("Poppins-Medium.ttf")

W, H = 60.96, 128.5
BG, PLATE, PLATE2 = "#17181c", "#1f2127", "#0d0e10"
ACCENT, TEXT, DIM = "#ff7a2f", "#e9e9ec", "#6b6f7a"

# ---- Positions (mm) : identiques à Kick4Widget -------------------------------
POS = {
    "led_y": 12.8, "led_x": [15, 25, 35, 45],
    "model": (11, 25), "pitch": (30.5, 25), "length": (51, 25),
    "sustain": (11, 47), "attack": (30.5, 47), "tone": (51, 47),
    "drive": (11, 69), "level": (30.5, 69), "triglight": (51, 69),
    "att_x": [9, 23, 38, 52], "att_y": 85, "cv_y": 96,
    "io_y": 115, "io_x": [6.5, 16.5, 28.5, 41.5, 53],
}
KNOB_R, LARGE_R, TRIM_R, JACK_R = 6.4, 9.5, 2.9, 4.0

def ff(v):
    s = f"{v:.3f}".rstrip("0").rstrip(".")
    return s if s != "-0" else "0"

class Font:
    def __init__(self, path):
        self.f = TTFont(path)
        self.gs = self.f.getGlyphSet()
        self.cmap = self.f.getBestCmap()
        self.upm = self.f["head"].unitsPerEm
        self.cap = self.f["OS/2"].sCapHeight or int(0.7 * self.upm)
        self.hmtx = self.f["hmtx"]

    def path(self, text, x, base, cap_mm, anchor="middle", track=0.06):
        s = cap_mm / self.cap
        names = [self.cmap[ord(c)] for c in text]
        adv = [self.hmtx[n][0] + track * self.upm for n in names]
        total = (sum(adv) - track * self.upm) * s
        x0 = x - total / 2 if anchor == "middle" else (x - total if anchor == "end" else x)
        pen = SVGPathPen(self.gs, ntos=ff)
        cur = 0.0
        for n, a in zip(names, adv):
            tp = TransformPen(pen, (s, 0, 0, -s, x0 + cur * s, base))
            self.gs[n].draw(tp)
            cur += a
        return pen.getCommands()

bold, med = Font(BOLD), Font(MED)
out = []

def add(s): out.append(s)

def text(t, x, base, cap=1.75, color=TEXT, font=None, anchor="middle", track=0.06):
    d = (font or med).path(t, x, base, cap, anchor, track)
    add(f'<path fill="{color}" d="{d}"/>')

def rect(x, y, w, h, fill, rx=1.2, stroke=None, sw=0.3):
    st = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
    add(f'<rect x="{ff(x)}" y="{ff(y)}" width="{ff(w)}" height="{ff(h)}" rx="{rx}" fill="{fill}"{st}/>')

def pt(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)

def arc(cx, cy, r, color=DIM, sw=0.35, a0=-135, a1=135):
    x0, y0 = pt(cx, cy, r, a0); x1, y1 = pt(cx, cy, r, a1)
    add(f'<path fill="none" stroke="{color}" stroke-width="{sw}" stroke-linecap="round" '
        f'd="M{ff(x0)} {ff(y0)}A{ff(r)} {ff(r)} 0 1 1 {ff(x1)} {ff(y1)}"/>')

def dot(x, y, r=0.45, color=DIM):
    add(f'<circle cx="{ff(x)}" cy="{ff(y)}" r="{ff(r)}" fill="{color}"/>')

def line(x0, y0, x1, y1, color=DIM, sw=0.4):
    add(f'<path fill="none" stroke="{color}" stroke-width="{sw}" stroke-linecap="round" d="M{ff(x0)} {ff(y0)}L{ff(x1)} {ff(y1)}"/>')

# ---- Fond ----------------------------------------------------------------------
rect(0, 0, W, H, BG, rx=0)

# Titre + voyants de moteur
text("KICK4", W / 2, 6.3, cap=3.3, color=ACCENT, font=bold, track=0.12)
for x, name in zip(POS["led_x"], ["FM", "WT", "808", "HYB"]):
    text(name, x, 10.0, cap=1.6, color=DIM)

# Plaques
rect(2.5, 80.0, W - 5.0, 24.6, PLATE)       # CV
rect(2.5, 105.6, W - 5.0, 16.6, PLATE)      # I/O
rect(36.0, 106.4, 22.5, 15.0, PLATE2, rx=1.2, stroke=ACCENT, sw=0.3)  # sorties

# Boutons : arcs d'échelle + libellés
def knob(key, label, base, large=False, snap=False):
    cx, cy = POS[key]
    r = (LARGE_R + 2.4) if large else (KNOB_R + 1.7)
    if snap:
        for a in (-135, -45, 45, 135):
            dot(*pt(cx, cy, r, a), r=0.55)
    else:
        arc(cx, cy, r)
        dot(*pt(cx, cy, r, -135)); dot(*pt(cx, cy, r, 135))
    text(label, cx, base)

knob("model", "MODEL", 38.0, snap=True)
knob("pitch", "PITCH", 38.0, large=True)
knob("length", "LENGTH", 38.0)
knob("sustain", "SUSTAIN", 56.6)
knob("attack", "ATTACK", 56.6)
knob("tone", "TONE", 56.6)
knob("drive", "DRIVE", 78.6)
knob("level", "LEVEL", 78.6)
text("TRIG", POS["triglight"][0], 78.6)

# Atténuverteurs + jacks CV
for x, name in zip(POS["att_x"], ["PITCH", "LENGTH", "TONE", "DRIVE"]):
    y = POS["att_y"]
    arc(x, y, TRIM_R + 1.5, sw=0.3)
    dot(*pt(x, y, TRIM_R + 1.5, 0), r=0.4, color=ACCENT)   # zéro au centre
    line(x, y + TRIM_R + 0.9, x, POS["cv_y"] - JACK_R - 0.9)
    text(name, x, 103.4)

# E/S
io_names = ["TRIG", "V/OCT", "ACCENT", "OUT L", "OUT R"]
for x, name in zip(POS["io_x"], io_names):
    text(name, x, 108.8, cap=1.55, color=(ACCENT if name.startswith("OUT") else TEXT), track=0.04)

svg = (f'<?xml version="1.0" encoding="UTF-8"?>\n'
       f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">\n'
       + "\n".join(out) + "\n</svg>\n")

def inkscape(content, *exports):
    """Passe un SVG à Inkscape ; exports : listes d'options, une par fichier à écrire."""
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "kick4.svg")
        with open(src, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(content)
        for options in exports:
            subprocess.run([INKSCAPE, src] + options, check=True, capture_output=True)

preview = None
if "--preview" in sys.argv:
    if sys.argv[-1] == "--preview":
        sys.exit("--preview : indiquer le fichier PNG à écrire")
    preview = os.path.abspath(sys.argv[sys.argv.index("--preview") + 1])

out_base = os.path.join(ROOT, "res", "Kick4")
inkscape(svg,
         ["--export-plain-svg", "--export-filename=" + out_base + ".svg"],
         ["--export-type=png", f"--export-height={PNG_HEIGHT}", "--export-filename=" + out_base + ".png"])
print("res/Kick4.svg et res/Kick4.png écrits")

if preview:   # même panneau + silhouettes approximatives des composants
    pv = []
    def c(x, y, r, col): pv.append(f'<circle cx="{ff(x)}" cy="{ff(y)}" r="{ff(r)}" fill="none" stroke="{col}" stroke-width="0.25"/>')
    for k in ("model", "sustain", "attack", "tone", "drive", "level", "length"): c(*POS[k], KNOB_R, "#4af")
    c(*POS["pitch"], LARGE_R, "#4af")
    for x in POS["att_x"]: c(x, POS["att_y"], TRIM_R, "#fa4"); c(x, POS["cv_y"], JACK_R, "#4f8")
    for x in POS["io_x"]: c(x, POS["io_y"], JACK_R, "#4f8")
    for x in POS["led_x"]: c(x, POS["led_y"], 1.2, "#f44")
    c(*POS["triglight"], 1.6, "#f44")
    for sx in (5.3, W - 5.3):
        for sy in (2.6, H - 2.6): c(sx, sy, 2.5, "#888")
    pvsvg = svg.replace("</svg>", "\n".join(pv) + "\n</svg>")
    inkscape(pvsvg, ["--export-type=png", "--export-height=900", "--export-filename=" + preview])
    print("aperçu :", preview)
