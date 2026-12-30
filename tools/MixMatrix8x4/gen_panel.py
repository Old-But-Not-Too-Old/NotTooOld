#!/usr/bin/env python3
"""Génère dans res/ le panel MixMatrix8x4 (SVG + PNG, texte converti en chemins) et les SVG + PNG
des knobs/sliders.  Les positions (mm) DOIVENT rester synchronisées avec src/MixMatrix8x4.cpp.

Usage :
    python3 tools/MixMatrix8x4/gen_panel.py              # écrit tous les fichiers
    python3 tools/MixMatrix8x4/gen_panel.py --preview P  # écrit aussi dans P un PNG avec les composants

Sous MSYS2 : /c/msys64/mingw64/bin/python3. Dépendances : fonttools et Inkscape 1.x (variable
INKSCAPE pour un autre chemin). Police : DejaVuSans-Bold.ttf (licence libre, https://dejavu-fonts.github.io),
dans tools/MixMatrix8x4/fonts/, installée dans le système, ou dans le dossier donné par la variable
DEJAVU_DIR.
"""
import os, subprocess, sys, tempfile
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
INKSCAPE = os.environ.get("INKSCAPE") or (
    "C:/Program Files/Inkscape/bin/inkscape.exe" if os.name == "nt" else "inkscape")

FONT_DIRS = [os.environ.get("DEJAVU_DIR"), os.path.join(HERE, "fonts"),
             os.path.join(os.environ.get("LOCALAPPDATA") or os.path.expanduser("~/AppData/Local"),
                          "Microsoft", "Windows", "Fonts"),
             "C:/Windows/Fonts", "/usr/share/fonts/truetype/dejavu"]

def find_font(name):
    for d in FONT_DIRS:
        if d and os.path.isfile(os.path.join(d, name)):
            return os.path.join(d, name)
    sys.exit(f"{name} introuvable : le télécharger depuis https://dejavu-fonts.github.io "
             f"et le placer dans {os.path.join(HERE, 'fonts')}")

HP = 5.08
PANEL_H = 128.5
CH = 8
PITCH = 12.7
MASTER_X0 = CH * PITCH               # 101.6
PANEL_W = MASTER_X0 + 30.48          # 132.08 mm = 26 HP

# ---- LAYOUT (mm) : miroir du C++ ----
Y_JACK1, Y_JACK2, Y_JACK_MONO = 15.0, 24.0, 19.5
Y_GAIN = 35.0
Y_SEND = [46.0, 55.0, 64.0]
Y_PAN = 76.0
Y_BTN = 86.0
Y_FADER = 107.0
Y_VU0 = 97.5
Y_SEND_VU0 = 44.5
SEND_VU_STEP = 2.6
VU_STEP, VU_N = 3.0, 8
SL_W, SL_H = 6.3, 26.0
SH_W, SH_H = 5.0, 3.6
KNOB_D, TRIM_D = 7.0, 6.0
FADER_DX, VU_DX, BTN_DX = -1.6, 3.9, 3.2
def cx(i): return PITCH / 2 + PITCH * i

SEND_X0, SEND_PITCH = MASTER_X0 + 5.08, 10.16
def send_cx(k): return SEND_X0 + SEND_PITCH * k

# Master section (en dessous des VU-mètres des Sends qui finissent à 62.7 mm)
X_MASTER = MASTER_X0 + 9.5           # 111.1 mm (décalé à gauche)
Y_MGAIN = 73.0
Y_MLABEL = 83.5
X_MVU_L, X_MVU_R = X_MASTER - 2.4, X_MASTER + 2.4
MVU_Y0 = 89.5

X_MOUT = MASTER_X0 + 23.0            # 124.6 mm (à droite du gain et des VU Master)
MY_OUT1, MY_OUT2 = 92.0, 102.0       # Alignés à hauteur des VU-mètres Master

SEND_COL = ["#ff9f1c", "#35c6f4", "#e65fd1"]

font = TTFont(find_font("DejaVuSans-Bold.ttf"))
glyphs, cmap, kern = font.getGlyphSet(), font.getBestCmap(), font["kern"].kernTables[0].kernTable

class _Pen(BasePen):
    """Note les segments (lettre, points) d'un glyphe décalé de ox (unités de la police)."""
    def __init__(self, segs, ox):
        super().__init__(glyphs); self.segs, self.ox = segs, ox
    def _add(self, c, *pts): self.segs.append((c, [(x + self.ox, y) for x, y in pts]))
    def _moveTo(self, p): self.start = p; self._add("M", p)
    def _lineTo(self, p): self._add("L", p)
    def _qCurveToOne(self, a, b): self._add("Q", a, b)
    def _closePath(self):
        if self._getCurrentPoint() != self.start: self._add("L", self.start)
        self._add("Z")

def text_path(x, y, s, size=2.4, anchor="middle", fill="#e8e8e8"):
    upm = font["head"].unitsPerEm
    segs, ox, prev = [], 0.0, None
    for ch in s:
        g = cmap[ord(ch)]
        ox += round(kern.get((prev, g), 0) * 100 / upm) * upm / 100   # crénage arrondi au 1/100 de corps
        glyphs[g].draw(_Pen(segs, ox))
        ox += glyphs[g].width
        prev = g
    xs = [px for _, pts in segs for px, _ in pts]
    x0, x1, k = min(xs), max(xs), size / upm
    dx = x - {"middle": (x0 + x1) / 2, "end": x1}.get(anchor, x0) * k
    d = [c + " ".join(f"{px * k + dx:.3f},{y - py * k:.3f}" for px, py in pts) for c, pts in segs]
    return f'<path d="{" ".join(d)}" fill="{fill}"/>'

def knob_svg(d, body, edge):
    r = d / 2
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{d}mm" height="{d}mm" viewBox="0 0 {d} {d}">'
            f'<circle cx="{r}" cy="{r}" r="{r-0.15:.2f}" fill="{body}" stroke="{edge}" stroke-width="0.3"/>'
            f'<rect x="{r-0.3:.2f}" y="0.5" width="0.6" height="{r*0.8:.2f}" rx="0.3" fill="#ffffff"/></svg>')

def build(preview):
    o = []
    A = o.append
    A(f'<svg xmlns="http://www.w3.org/2000/svg" width="{PANEL_W:.2f}mm" height="{PANEL_H}mm" viewBox="0 0 {PANEL_W:.2f} {PANEL_H}">')
    A('<g id="background">')
    A(f'<rect width="{PANEL_W:.2f}" height="{PANEL_H}" fill="#1e2126"/>')
    for i in range(CH):
        col = "#26303d" if i < 4 else "#2f2a3d"
        A(f'<rect x="{PITCH*i+0.5:.2f}" y="9.6" width="{PITCH-1.0:.2f}" height="20.2" rx="1.2" fill="{col}"/>')
    for i in range(1, CH):
        A(f'<rect x="{PITCH*i-0.12:.2f}" y="9.6" width="0.24" height="112" fill="#2b3037"/>')
    A(f'<rect x="{MASTER_X0:.2f}" y="0" width="{PANEL_W-MASTER_X0:.2f}" height="{PANEL_H}" fill="#16181c"/>')
    A(f'<rect x="{MASTER_X0:.2f}" y="0" width="0.5" height="{PANEL_H}" fill="#e0a030"/>')
    for k in range(3):
        A(f'<rect x="{send_cx(k)-SEND_PITCH/2+0.5:.2f}" y="9.6" width="{SEND_PITCH-1.0:.2f}" height="55.5" rx="1.2" fill="{SEND_COL[k]}" opacity="0.14"/>')
    A('</g>')

    A('<g id="labels">')
    A(text_path(PITCH*2, 3.4, "STEREO", 2.2, fill="#7fa6d6"))
    A(text_path(PITCH*6, 3.4, "MONO", 2.2, fill="#a98fd6"))
    for i in range(CH):
        A(text_path(cx(i), 8.4, str(i+1), 3.2))
        if i < 4:
            A(text_path(cx(i)+5.3, Y_JACK1+0.8, "L", 1.8, fill="#9aa0a8"))
            A(text_path(cx(i)+5.3, Y_JACK2+0.8, "R", 1.8, fill="#9aa0a8"))
        else:
            A(text_path(cx(i), 27.8, "IN", 2.0, fill="#9aa0a8"))
        A(text_path(cx(i), Y_GAIN+6.4, "GAIN", 2.0, fill="#9aa0a8"))
        A(text_path(cx(i), Y_PAN+6.4, "PAN", 2.0, fill="#9aa0a8"))
        A(text_path(cx(i)-BTN_DX, Y_BTN+5.6, "M", 2.0, fill="#e06060"))
        A(text_path(cx(i)+BTN_DX, Y_BTN+5.6, "S", 2.0, fill="#e0d060"))

    mid = send_cx(1)
    A(text_path(mid, 3.4, "SENDS", 2.2, fill="#e0a030"))
    for k in range(3):
        A(text_path(send_cx(k), 8.4, str(k+1), 3.2, fill=SEND_COL[k]))

    A(text_path(X_MASTER, Y_MLABEL, "MASTER OUT", 1.9, fill="#e0a030"))
    A(text_path(X_MVU_L, MVU_Y0 - 2.0, "L", 1.7, fill="#9aa0a8"))
    A(text_path(X_MVU_R, MVU_Y0 - 2.0, "R", 1.7, fill="#9aa0a8"))
    A(text_path(X_MOUT, MY_OUT1 - 4.8, "L", 1.7, fill="#9aa0a8"))
    A(text_path(X_MOUT, MY_OUT2 + 6.2, "R", 1.7, fill="#9aa0a8"))

    A(text_path(mid, 123.4, "MIX 8x4", 3.4, fill="#e0a030"))
    A(text_path(mid, 126.9, "MATRIX MIXER", 1.7, fill="#9aa0a8"))

    def pm(x, y, r):
        A(text_path(x - r*0.95, y + r + 1.5, "\u2212", 2.6, fill="#c8ccd2"))
        A(text_path(x + r*0.95, y + r + 1.5, "+", 2.6, fill="#c8ccd2"))
        A(f'<line x1="{x+r*0.92:.2f}" y1="{y-r*0.22:.2f}" x2="{x+r*1.45:.2f}" y2="{y-r*0.35:.2f}" stroke="#e0a030" stroke-width="0.6"/>')

    for k in range(3): pm(send_cx(k), Y_GAIN, TRIM_D/2)
    pm(X_MASTER, Y_MGAIN, KNOB_D/2)
    A('</g>')

    if preview:
        A('<g id="apercu-composants">')
        def jack(x, y): A(f'<circle cx="{x}" cy="{y}" r="4.2" fill="#0d0d0d" stroke="#888" stroke-width="0.3"/><circle cx="{x}" cy="{y}" r="1.7" fill="#444"/>')
        def knob(x, y, d, body="#3a3d44", edge="#bbb"):
            r = d/2; A(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{body}" stroke="{edge}" stroke-width="0.3"/><rect x="{x-0.3}" y="{y-r+0.5}" width="0.6" height="{r*0.8:.2f}" fill="#fff"/>')
        def btn(x, y, col): A(f'<circle cx="{x}" cy="{y}" r="2.7" fill="#101010" stroke="#999" stroke-width="0.3"/><circle cx="{x}" cy="{y}" r="1.4" fill="{col}" opacity="0.6"/>')
        def fader(x, y): A(f'<rect x="{x-SL_W/2}" y="{y-SL_H/2}" width="{SL_W}" height="{SL_H}" rx="1" fill="#0d0d0d" stroke="#666" stroke-width="0.3"/><rect x="{x-0.4}" y="{y-SL_H/2+2.2}" width="0.8" height="{SL_H-4.4}" fill="#555"/><rect x="{x-SH_W/2}" y="{y-1.8}" width="{SH_W}" height="{SH_H}" rx="0.6" fill="#ccc"/>')
        def vu(x, y0, step=VU_STEP, r=1.0):
            for k in range(VU_N):
                col = "#e03030" if k == 0 else ("#e0c030" if k < 3 else "#30c050")
                A(f'<circle cx="{x:.2f}" cy="{y0+step*k:.2f}" r="{r}" fill="{col}" opacity="0.85"/>')
        for i in range(CH):
            c = cx(i)
            if i < 4: jack(c, Y_JACK1); jack(c, Y_JACK2)
            else: jack(c, Y_JACK_MONO)
            knob(c, Y_GAIN, KNOB_D)
            for s, y in enumerate(Y_SEND): knob(c, y, TRIM_D, SEND_COL[s], "none")
            knob(c, Y_PAN, KNOB_D)
            btn(c-BTN_DX, Y_BTN, "#ff4040"); btn(c+BTN_DX, Y_BTN, "#ffe040")
            fader(c+FADER_DX, Y_FADER); vu(c+VU_DX, Y_VU0)
        for k in range(3):
            x = send_cx(k)
            jack(x, Y_JACK1); jack(x, Y_JACK2)
            knob(x, Y_GAIN, TRIM_D, SEND_COL[k], "none")
            vu(x, Y_SEND_VU0, SEND_VU_STEP, 0.85)

        knob(X_MASTER, Y_MGAIN, KNOB_D)
        vu(X_MVU_L, MVU_Y0, VU_STEP, 1.0); vu(X_MVU_R, MVU_Y0, VU_STEP, 1.0)
        jack(X_MOUT, MY_OUT1); jack(X_MOUT, MY_OUT2)
        A('</g>')
    A('</svg>')
    return "\n".join(o)

if __name__ == "__main__":
    preview = None
    if "--preview" in sys.argv:
        if sys.argv[-1] == "--preview":
            sys.exit("--preview : indiquer le fichier PNG à écrire")
        preview = os.path.abspath(sys.argv[sys.argv.index("--preview") + 1])

    def export_png(src, dst, height):   # height : pixels pour la hauteur du panel
        subprocess.run([INKSCAPE, src, "--export-type=png", f"--export-dpi={height / PANEL_H * 25.4:.4f}",
                        "--export-filename=" + dst], check=True, capture_output=True)

    def w(name, svg):   # res/<name> et son PNG (MetaModule)
        path = os.path.join(ROOT, "res", name)
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(svg)
        export_png(path, path[:-4] + ".png", 240)
        print("res/" + name, "+ .png")

    w("MixMatrix8x4.svg", build(False))
    w("MixKnob.svg", knob_svg(KNOB_D, "#3a3d44", "#8a8f98"))
    for k in range(3):
        w(f"MixTrim{k+1}.svg", knob_svg(TRIM_D, SEND_COL[k], SEND_COL[k]))
    w("MixSliderBg.svg",
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{SL_W}mm" height="{SL_H}mm" viewBox="0 0 {SL_W} {SL_H}">'
        f'<rect x="0.15" y="0.15" width="{SL_W-0.3:.2f}" height="{SL_H-0.3:.2f}" rx="1" fill="#0d0d0d" stroke="#555" stroke-width="0.3"/>'
        f'<rect x="{SL_W/2-0.4:.2f}" y="2.2" width="0.8" height="{SL_H-4.4:.2f}" rx="0.4" fill="#4a4d55"/></svg>')
    w("MixSliderHandle.svg",
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{SH_W}mm" height="{SH_H}mm" viewBox="0 0 {SH_W} {SH_H}">'
        f'<rect width="{SH_W}" height="{SH_H}" rx="0.7" fill="#d0d3d8"/>'
        f'<rect x="0.5" y="{SH_H/2-0.2:.2f}" width="{SH_W-1:.2f}" height="0.4" fill="#222"/></svg>')

    if preview:
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, "preview.svg")
            with open(src, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(build(True))
            export_png(src, preview, 900)
        print("aperçu :", preview)
