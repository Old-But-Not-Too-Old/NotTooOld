#!/usr/bin/env python3
"""Génère res/GrainLite.svg + .png (22 HP) ET le bloc widget C++ de src/GrainLite.cpp, à partir
d'une seule description de grille => SVG et code ne peuvent plus se désynchroniser.

- Texte converti en paths (fontTools, Poppins OFL) : aucune balise <text>
- Pas de clip-path, mask, filter, <use>, ni <style> (NanoSVG ne les gère pas)
- 3 layers Inkscape : background / art / components (components masqué)
- Les libellés sont placés à partir de rayons "de sécurité" volontairement plus
  grands que les widgets standard, pour ne jamais toucher un composant.

Usage :
    python3 tools/GrainLite/gen_panel.py              # écrit les trois fichiers
    python3 tools/GrainLite/gen_panel.py --preview P  # écrit aussi dans P un PNG avec les composants

Sous MSYS2 : /c/msys64/mingw64/bin/python3. Dépendances : fonttools et Inkscape 1.x (variable
INKSCAPE pour un autre chemin). Polices : Poppins-Bold.ttf et Poppins-Medium.ttf (OFL,
https://github.com/google/fonts/tree/main/ofl/poppins), dans tools/GrainLite/fonts/, installées
dans le système, ou dans le dossier donné par la variable POPPINS_DIR.
"""
import math, os, subprocess, sys, tempfile
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
SVG_OUT  = os.path.join(ROOT, "res", "GrainLite.svg")
PNG_OUT  = os.path.join(ROOT, "res", "GrainLite.png")
CPP_FILE = os.path.join(ROOT, "src", "GrainLite.cpp")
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

FONT_LABEL, FONT_TITLE = find_font("Poppins-Medium.ttf"), find_font("Poppins-Bold.ttf")

preview = None
if "--preview" in sys.argv:
    if sys.argv[-1] == "--preview":
        sys.exit("--preview : indiquer le fichier PNG à écrire")
    preview = os.path.abspath(sys.argv[sys.argv.index("--preview") + 1])

HP = 22
W, H = round(HP * 5.08, 2), 128.5          # mm (1 unité utilisateur = 1 mm)

# Palette
BG, BG_LOW, FRAME = "#1d2128", "#15181d", "#2c323c"
TEAL, TEAL_DARK   = "#2ec4b6", "#103a38"
WHITE, DIM, RING  = "#e8ecf1", "#8d97a6", "#4a5362"

# Rayons nominaux (cercles du layer components + arcs décoratifs)
NOM = dict(big=6.45, small=4.75, jack=4.25, btn=4.2, sw=3.0, led=1.6)
# Rayons de SÉCURITÉ pour placer les libellés (plus grands que le nominal)
SAFE = dict(big=7.2, small=5.6, jack=5.2, btn=5.4, sw=6.0)
LABEL_GAP = 3.5      # distance entre le bord de sécurité et la ligne de base du libellé
LABEL_EM  = 2.5      # corps du texte (mm) -> hauteur de capitale ~1.8 mm

N_COLS = 6
COLS = [W / (2 * N_COLS) * (2 * i + 1) for i in range(N_COLS)]
PITCH = W / N_COLS

Y_A, Y_B, Y_C, Y_D, Y_E = 24.5, 49.0, 73.0, 90.5, 113.0

# ---------------------------------------------------------------- texte -> path
class _Pen(BasePen):
    def __init__(self, gs, ox, oy, s):
        super().__init__(gs); self.ox, self.oy, self.s, self.d = ox, oy, s, []
    def _p(self, p): return "%.3f %.3f" % (self.ox + p[0] * self.s, self.oy - p[1] * self.s)
    def _moveTo(self, p):  self.d.append("M" + self._p(p))
    def _lineTo(self, p):  self.d.append("L" + self._p(p))
    def _curveToOne(self, a, b, c): self.d.append("C" + self._p(a) + " " + self._p(b) + " " + self._p(c))
    def _closePath(self):  self.d.append("Z")
    def _endPath(self):    pass

_fonts = {}
def _font(path):
    if path not in _fonts:
        f = TTFont(path); _fonts[path] = (f, f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm)
    return _fonts[path]

def text_width(text, em, font=FONT_LABEL, ls=0.04):
    f, gs, cmap, upm = _font(font); s = em / upm
    return sum(f["hmtx"][cmap[ord(c)]][0] * s + ls * em for c in text) - ls * em

def text_path(text, x, y, em, anchor="middle", font=FONT_LABEL, ls=0.04):
    f, gs, cmap, upm = _font(font); s = em / upm
    w = text_width(text, em, font, ls)
    cx = x - (w / 2 if anchor == "middle" else w if anchor == "end" else 0)
    parts = []
    for ch in text:
        g = cmap[ord(ch)]
        if ch != " ":
            pen = _Pen(gs, cx, y, s); gs[g].draw(pen); parts.extend(pen.d)
        cx += f["hmtx"][g][0] * s + ls * em
    return "".join(parts)

# ---------------------------------------------------------------- accumulateurs
bg, art, comps, widgets = [], [], [], []
RED, GREEN, BLUE, MAGENTA = "#ff0000", "#00ff00", "#0000ff", "#ff00ff"

def label(text, x, y, em=LABEL_EM, anchor="middle", fill=WHITE, font=FONT_LABEL, ident=None, ls=0.04):
    idattr = ' id="%s"' % ident if ident else ""
    art.append('<path%s d="%s" fill="%s"/>' % (idattr, text_path(text, x, y, em, anchor, font, ls), fill))

def ring(cx, cy, r):   # arc de 300 degrés, ouvert vers le bas
    a = math.radians(150)
    x0, y0 = cx - r * math.sin(a), cy - r * math.cos(a)
    x1, y1 = cx + r * math.sin(a), cy - r * math.cos(a)
    art.append('<path d="M%.3f %.3fA%.3f %.3f 0 1 1 %.3f %.3f" fill="none" stroke="%s" '
               'stroke-width="0.35" stroke-linecap="round"/>' % (x0, y0, r, r, x1, y1, RING))

def comp(ident, cx, cy, r, color):
    comps.append('<circle id="%s" cx="%.3f" cy="%.3f" r="%.2f" fill="%s"/>' % (ident, cx, cy, r, color))

def lbl_y(y, kind): return y + SAFE[kind] + LABEL_GAP

def add_knob(ident, name, col, y, kind, with_label=True):
    cx = COLS[col]
    ring(cx, y, NOM[kind] + 1.5)
    if with_label: label(name, cx, lbl_y(y, kind))
    comp(ident, cx, y, NOM[kind], RED)
    cls = "RoundBlackKnob" if kind == "big" else "RoundSmallBlackKnob"
    widgets.append("addParam(createParamCentered<%s>(mm2px(Vec(%.2ff, %.2ff)), module, GrainLite::%s));" % (cls, cx, y, ident))

def add_jack(ident, name, col, y, kind_io, with_label=True):
    cx = COLS[col]
    if with_label: label(name, cx, lbl_y(y, "jack"))
    comp(ident, cx, y, NOM["jack"], GREEN if kind_io == "in" else BLUE)
    if kind_io == "in":
        widgets.append("addInput(createInputCentered<PJ301MPort>(mm2px(Vec(%.2ff, %.2ff)), module, GrainLite::%s));" % (cx, y, ident))
    else:
        widgets.append("addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(%.2ff, %.2ff)), module, GrainLite::%s));" % (cx, y, ident))

def add_latch(pid, lid, col, y, color_cls):
    cx = COLS[col]
    comp(pid, cx, y, NOM["btn"], RED)
    comp(lid, cx, y, NOM["led"], MAGENTA)
    widgets.append("addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<%s>>>(mm2px(Vec(%.2ff, %.2ff)), module, GrainLite::%s, GrainLite::%s));"
                   % (color_cls, cx, y, pid, lid))

def group_rect(col_a, col_b, y0, y1):
    x0, x1 = COLS[col_a] - PITCH / 2 + 1.0, COLS[col_b] + PITCH / 2 - 1.0
    art.append('<rect x="%.2f" y="%.2f" width="%.2f" height="%.2f" rx="1.8" fill="none" stroke="%s" stroke-width="0.3"/>'
               % (x0, y0, x1 - x0, y1 - y0, FRAME))

# ---------------------------------------------------------------- fond
bg.append('<rect id="panel-bg" x="0" y="0" width="%.2f" height="%.2f" fill="%s"/>' % (W, H, BG))
bg.append('<rect id="panel-io-zone" x="0" y="104.0" width="%.2f" height="%.2f" fill="%s"/>' % (W, H - 104.0, BG_LOW))

# ---------------------------------------------------------------- titre "GrainLite"
TITLE_EM, TITLE_Y = 5.8, 11.2
label("Grain", 5.0, TITLE_Y, em=TITLE_EM, anchor="start", font=FONT_TITLE, ls=0.02, fill=WHITE, ident="title-grain")
wg = text_width("Grain", TITLE_EM, FONT_TITLE, 0.02)
label("Lite", 5.0 + wg + 0.5, TITLE_Y, em=TITLE_EM, anchor="start", font=FONT_TITLE, ls=0.02, fill=TEAL, ident="title-lite")
label("GRAINS", W - 10.4, 8.0, em=2.1, anchor="end", fill=DIM)
comp("GRAIN_LIGHT", W - 6.6, 7.0, NOM["led"], MAGENTA)
widgets.append("addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(%.2ff, 7.0f)), module, GrainLite::GRAIN_LIGHT));" % (W - 6.6))
art.append('<line x1="3" y1="14.6" x2="%.2f" y2="14.6" stroke="%s" stroke-width="0.4" stroke-linecap="round"/>' % (W - 3, TEAL))

# ---------------------------------------------------------------- Rangée A : gros knobs
for col, (pid, name) in enumerate([("POSITION_PARAM", "POSITION"), ("SIZE_PARAM", "SIZE"),
                                    ("DENSITY_PARAM", "DENSITY"), ("PITCH_PARAM", "PITCH"),
                                    ("SCATTER_PARAM", "SCATTER"), ("PITCH_RND_PARAM", "PITCH RND")]):
    add_knob(pid, name, col, Y_A, "big")

# ---------------------------------------------------------------- Rangée B : petits knobs + MODE
for col, (pid, name) in enumerate([("REVERSE_PARAM", "REVERSE"), ("SHAPE_PARAM", "SHAPE"),
                                    ("WINDOW_PARAM", "WINDOW"), ("SPREAD_PARAM", "SPREAD"),
                                    ("MIX_PARAM", "MIX")]):
    add_knob(pid, name, col, Y_B, "small")

# Switch MODE (CKSS vertical) : haut = SAMPLE (1), bas = LIVE (0). Libellés au-dessus / en dessous.
sx = COLS[5]
comp("MODE_PARAM", sx, Y_B, NOM["sw"], RED)
widgets.append("addParam(createParamCentered<CKSS>(mm2px(Vec(%.2ff, %.2ff)), module, GrainLite::MODE_PARAM));" % (sx, Y_B))
label("SAMPLE", sx, Y_B - SAFE["sw"] - 1.6, em=2.0, fill=WHITE)
label("LIVE",   sx, Y_B + SAFE["sw"] + 3.6, em=2.0, fill=WHITE)

# ---------------------------------------------------------------- séparateur
art.append('<line x1="3" y1="63.0" x2="%.2f" y2="63.0" stroke="%s" stroke-width="0.3"/>' % (W - 3, FRAME))

# ---------------------------------------------------------------- Rangées C/D : attenuverter (ou bouton) au-dessus du jack
Y_GRP0, Y_GRP1 = 65.4, 102.4
pairs = [
    (0, "POS CV",  "POS_ATT_PARAM",  "POS_CV_INPUT"),
    (1, "SIZE CV", "SIZE_ATT_PARAM", "SIZE_CV_INPUT"),
    (2, "DENS CV", "DENS_ATT_PARAM", "DENS_CV_INPUT"),
]
for col, name, att, jk in pairs:
    group_rect(col, col, Y_GRP0, Y_GRP1)
    add_knob(att, "", col, Y_C, "small", with_label=False)
    add_jack(jk, name, col, Y_D, "in")

group_rect(3, 3, Y_GRP0, Y_GRP1)
add_latch("FREEZE_PARAM", "FREEZE_LIGHT", 3, Y_C, "BlueLight")
add_jack("FREEZE_INPUT", "FREEZE", 3, Y_D, "in")

group_rect(4, 4, Y_GRP0, Y_GRP1)
add_latch("REC_PARAM", "REC_LIGHT", 4, Y_C, "RedLight")
add_jack("REC_INPUT", "REC", 4, Y_D, "in")

add_jack("VOCT_INPUT", "V/OCT", 5, Y_D, "in")

# ---------------------------------------------------------------- Rangée E : entrées audio / trig, sorties
add_jack("AUDIO_INPUT", "AUDIO IN", 0, Y_E, "in")
add_jack("TRIG_INPUT",  "TRIG",     1, Y_E, "in")

px0, px1 = COLS[4] - PITCH / 2 + 1.0, COLS[5] + PITCH / 2 - 1.0
art.append('<rect x="%.2f" y="106.6" width="%.2f" height="19.0" rx="1.8" fill="%s" stroke="%s" stroke-width="0.3"/>'
           % (px0, px1 - px0, TEAL_DARK, TEAL))
add_jack("OUT_L_OUTPUT", "OUT L", 4, Y_E, "out")
add_jack("OUT_R_OUTPUT", "OUT R", 5, Y_E, "out")

# ---------------------------------------------------------------- SVG
svg = f'''<?xml version="1.0" encoding="UTF-8" standalone="no"?>
<svg xmlns="http://www.w3.org/2000/svg" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}" version="1.1">
<g id="background" inkscape:groupmode="layer" inkscape:label="background">
{chr(10).join(bg)}
</g>
<g id="art" inkscape:groupmode="layer" inkscape:label="art">
{chr(10).join(art)}
</g>
<g id="components" inkscape:groupmode="layer" inkscape:label="components" style="display:none">
{chr(10).join(comps)}
</g>
</svg>
'''

# ---------------------------------------------------------------- Bloc widget C++
widget_cpp = '''struct GrainLiteWidget : ModuleWidget {
	GrainLiteWidget(GrainLite* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GrainLite.svg")));  // %d HP

		// Bloc GENERE par gen_panel.py : positions identiques aux cercles du layer "components".
		// Ne pas modifier à la main : relancer le script.
%s
	}
};

''' % (HP, "\n".join("\t\t" + w for w in widgets))

with open(CPP_FILE, encoding="utf-8", newline="") as fh:
    cpp = fh.read()
if "\r\n" in cpp:
    widget_cpp = widget_cpp.replace("\n", "\r\n")
i, j = cpp.index("struct GrainLiteWidget"), cpp.index("Model* modelGrainLite")
new_cpp = cpp[:i] + widget_cpp + cpp[j:]

# ---------------------------------------------------------------- Écriture
def export_png(src, dst, height):
    subprocess.run([INKSCAPE, src, "--export-type=png", "--export-height=%d" % height,
                    "--export-filename=" + dst], check=True, capture_output=True)

with open(SVG_OUT, "w", encoding="utf-8", newline="\n") as fh:
    fh.write(svg)
export_png(SVG_OUT, PNG_OUT, PNG_HEIGHT)
if new_cpp != cpp:
    with open(CPP_FILE, "w", encoding="utf-8", newline="") as fh:
        fh.write(new_cpp)
print("res/GrainLite.svg et res/GrainLite.png écrits, src/GrainLite.cpp",
      "mis à jour" if new_cpp != cpp else "inchangé")
if preview:
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "preview.svg")
        with open(src, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(svg.replace('style="display:none"', 'style="opacity:0.6"'))
        export_png(src, preview, 900)
    print("aperçu :", preview)

# ---------------------------------------------------------------- Contrôles
print("Panel %d HP = %.2f mm, colonnes %s (pas %.2f mm)" % (HP, W, [round(c, 2) for c in COLS], PITCH))
worst = max(text_width(t, LABEL_EM) for t in ["POSITION", "PITCH RND", "AUDIO IN", "DENS CV", "SCATTER", "REVERSE"])
print("Libellé le plus large : %.1f mm (pas de colonne %.1f mm)" % (worst, PITCH))
