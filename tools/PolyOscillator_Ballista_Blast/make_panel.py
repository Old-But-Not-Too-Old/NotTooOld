#!/usr/bin/env python3
"""Génère res/PolyOscillator.svg (14 HP) + preview + positions.json.
Textes convertis en paths (Inter) ; uniquement rect/circle/path ; aucun clip-path, aucune balise CP2A.
Usage : python3 make_panel.py [sortie.svg]"""
import json, math, sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from PIL import Image, ImageDraw, ImageChops

HP = 14
W, H = round(HP * 5.08, 2), 128.5
BG, SEC, ORANGE, GREY, WHITE, DARK = "#17181c", "#1f2127", "#ff7a2f", "#6b6f7a", "#e9e9ec", "#0d0e10"
FD = "/usr/share/fonts/opentype/inter/"
fonts = {n: TTFont(FD + f"Inter-{n}.otf") for n in ("Medium", "SemiBold", "Bold")}

def fmt(v):
    s = f"{v:.3f}".rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s

svg, prev, boxes, foot, pos = [], [], [], [], {}

def text(t, x, y, cap, fill, anchor="start", weight="Medium", track=0.05, tid=None):
    f = fonts[weight]; gs = f.getGlyphSet(); cmap = f.getBestCmap(); hm = f["hmtx"]
    sc = cap / f["OS/2"].sCapHeight
    names = [cmap[ord(c)] for c in t]
    adv = [hm[n][0] * sc + track * cap for n in names]
    width = sum(adv) - track * cap
    x0 = x - (width if anchor == "end" else width / 2 if anchor == "middle" else 0)
    pen = SVGPathPen(gs, ntos=fmt); rec = []; cx = x0
    for n, a in zip(names, adv):
        gs[n].draw(TransformPen(pen, (sc, 0, 0, -sc, cx, y)))
        rp = DecomposingRecordingPen(gs); gs[n].draw(rp); rec.append((rp.value, cx))
        cx += a
    idattr = f' id="{tid}"' if tid else ""
    svg.append(f'  <path fill="{fill}" d="{pen.getCommands()}"{idattr} />')
    prev.append(("text", rec, y, sc, fill))
    boxes.append((t, x0, y - cap, x0 + width, y))
    return width

def rect(x, y, w, h, rx, fill, stroke=None, sw=0.3):
    st = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
    svg.append(f'  <rect x="{fmt(x)}" y="{fmt(y)}" width="{fmt(w)}" height="{fmt(h)}" rx="{rx}" fill="{fill}"{st} />')
    prev.append(("rect", x, y, w, h, rx, fill, stroke))

def circle(cx, cy, r, fill):
    svg.append(f'  <circle cx="{fmt(cx)}" cy="{fmt(cy)}" r="{r}" fill="{fill}" />')
    prev.append(("circle", cx, cy, r, fill))

A = 0.83 * math.pi  # plage réelle des knobs Rack
def pt(cx, cy, r, th): return cx + r * math.sin(th), cy - r * math.cos(th)

def arc(cx, cy, r, w=0.3):
    x1, y1 = pt(cx, cy, r, -A); x2, y2 = pt(cx, cy, r, A)
    svg.append(f'  <path fill="none" stroke="{GREY}" stroke-width="{w}" stroke-linecap="round" d="M{fmt(x1)} {fmt(y1)}A{r} {r} 0 1 1 {fmt(x2)} {fmt(y2)}" />')
    prev.append(("arc", cx, cy, r, w, A))
    circle(x1, y1, 0.42, GREY); circle(x2, y2, 0.42, GREY)

def ticks(cx, cy, r, n):
    for i in range(1, n - 1):
        x, y = pt(cx, cy, r, -A + 2 * A * i / (n - 1)); circle(x, y, 0.3, GREY)

# ---------------------------------------------------------------- grille
NC = 6
def col(i): return 2.5 + (W - 5) / NC * (i + 0.5)
SMALL_R, BIG_R = 4.8, 6.2
KS, KB, PORT, LATCH = 7.0, 10.0, 8.1, 6.4  # empreintes approximatives (mm) des composants Rack

def foot_add(kind, x, y, w, h=None): foot.append((kind, x, y, w, h if h else w))

def small_knob(pid, cx, cy, name, n=None, nm=6.6):
    arc(cx, cy, SMALL_R)
    if n: ticks(cx, cy, SMALL_R, n)
    text(name, cx, cy + nm, 1.3, WHITE, "middle")
    pos[pid] = (round(cx, 2), round(cy, 2)); foot_add("circle", cx, cy, KS)

def big_knob(pid, cx, cy, name):
    arc(cx, cy, BIG_R, 0.35)
    text(name, cx, cy + 7.8, 1.5, WHITE, "middle")
    pos[pid] = (round(cx, 2), round(cy, 2)); foot_add("circle", cx, cy, KB)

def latch(pid, light, cx, cy, name):   # petit interrupteur (VCVLightLatch) : aucun texte de valeur
    text(name, cx, cy + 6.6, 1.3, WHITE, "middle")
    pos[pid] = (round(cx, 2), round(cy, 2)); pos[light] = pos[pid]; foot_add("circle", cx, cy, LATCH)

def ckss(pid, cx, cy, name):           # CKSS 5 x 10 mm
    text(name, cx, cy + 6.6, 1.3, WHITE, "middle")
    pos[pid] = (round(cx, 2), round(cy, 2)); foot_add("rect", cx, cy, 5.0, 10.0)

def jack(pid, cx, cy, label, out=False):
    text(label, cx, cy - 5.2, 1.3, ORANGE if out else WHITE, "middle")
    pos[pid] = (round(cx, 2), round(cy, 2)); foot_add("circle", cx, cy, PORT)

def section(y, h, title):
    rect(2.5, y, W - 5, h, 1.2, SEC)
    text(title, 4.8, y + 3.2, 1.35, ORANGE, "start", "SemiBold", 0.12)

GAP = 1.2
# ---------------------------------------------------------------- panneau
rect(0, 0, W, H, 0, BG)
text("POLY-OSCILLATOR", 4.8, 6.0, 2.8, ORANGE, "start", "Bold", 0.05, tid="title")
text("HYBRID SYNTH VOICE", 4.8, 9.4, 1.1, GREY, "start", "Medium", 0.1)

y = 11.8
# ---- OSC
r1 = y + 8.4
big_cy = r1 + 6.6 + 1.5 + BIG_R
h_osc = (big_cy + 7.8 + 1.3) - y
section(y, h_osc, "OSC")
small_knob("ENGINE_PARAM", col(0), r1, "ENGINE", n=3)
small_knob("MODE_PARAM", col(1), r1, "MODE", n=7)
small_knob("TABLE_PARAM", col(2), r1, "TABLE", n=16)
small_knob("OCTAVE_PARAM", col(3), r1, "OCT", n=7)
latch("ALT_PARAM", "ALT_LIGHT", col(4), r1, "ALT")
latch("FMAM_PARAM", "FMAM_LIGHT", col(5), r1, "FM/AM")
for i, (pid, nm) in enumerate((("PITCH_PARAM", "PITCH"), ("HARM_PARAM", "HARMONICS"),
                               ("EMPH_PARAM", "EMPHASIS"), ("PARAMETER_PARAM", "PARAMETER"))):
    big_knob(pid, 2.5 + (W - 5) / 4 * (i + 0.5), big_cy, nm)
y += h_osc + GAP

# ---- ANALOG
r3 = y + 8.4; h_row = 8.4 + 6.6 + 1.2
section(y, h_row, "ANALOG")
small_knob("FILTER_PARAM", col(0), r3, "FILT-TYP", n=4)
small_knob("TRACK_PARAM", col(1), r3, "TRACK")
small_knob("VCAMODE_PARAM", col(2), r3, "VCA", n=3)
small_knob("DIST_PARAM", col(3), r3, "DIST", n=6)
latch("DISTTYPE_PARAM", "DISTTYPE_LIGHT", col(4), r3, "TYPE")
small_knob("LEVEL_PARAM", col(5), r3, "LEVEL")
y += h_row + GAP

# ---- ENVELOPE
r4 = y + 8.4
section(y, h_row, "ENVELOPE")
small_knob("ATTACK_PARAM", col(0), r4, "ATTACK")
small_knob("DECAY_PARAM", col(1), r4, "DECAY")
small_knob("ENVMODE_PARAM", col(2), r4, "MODE", n=4)
ckss("ENVSHAPE_PARAM", col(3), r4, "SHAPE")
small_knob("DEPTH_PARAM", col(4), r4, "DEPTH")
small_knob("DEST_PARAM", col(5), r4, "DEST", nm=7.7)           # knob 4 positions ; une LED par position
for i in range(4):
    x, ly = pt(col(5), r4, 6.1, -A + 2 * A * i / 3)
    pos[f"DEST_LIGHT_{i}"] = (round(x, 2), round(ly, 2)); foot_add("circle", x, ly, 1.6)
y += h_row + GAP

# ---- RANDOM
r5 = y + 8.4
section(y, h_row, "RANDOM")
for i, nm in enumerate(("HRMN", "EMPHS", "PARAM", "PITCH")):
    small_knob(f"RND_{i}", col(i), r5, nm)
y += h_row + GAP

# ---- JACKS
j1 = y + 10.6
j2 = j1 + 11.2
h_j = j2 + PORT / 2 + 1.4 - y
rect(2.5, y, W - 5, h_j, 1.2, SEC)
text("CV", 4.8, y + 3.2, 1.35, ORANGE, "start", "SemiBold", 0.12)
for i, (pid, nm) in enumerate((("HARM_INPUT", "HRMN"), ("EMPH_INPUT", "EMPHS"), ("PARAMETER_INPUT", "PARAM"),
                               ("DEPTH_INPUT", "DEPTH"), ("ATTACK_INPUT", "ATTACK"))):
    jack(pid, col(i), j1, nm)
jack("VOCT_INPUT", col(0), j2, "V/OCT")
jack("GATE_INPUT", col(1), j2, "GATE")
text("TRIG", col(2), j2 - 5.2, 1.3, WHITE, "middle")
pos["TRIG_PARAM"] = pos["TRIG_LIGHT"] = (round(col(2), 2), round(j2, 2)); foot_add("circle", col(2), j2, 6.6)
jack("FMAM_INPUT", col(3), j2, "FM/AM")
jack("DECAY_INPUT", col(4), j2, "DECAY")
bw = 10.2
rect(col(5) - bw / 2, j2 - 8.2, bw, 16.4, 1.2, DARK, ORANGE, 0.3)
jack("OUT_OUTPUT", col(5), j2, "OUT", out=True)
y += h_j
print("W=%.2f  fin du dernier bloc: y=%.2f / %.1f" % (W, y, H), file=sys.stderr)

# ---------------------------------------------------------------- sortie
out = ['<?xml version="1.0" encoding="UTF-8" standalone="no"?>',
       f'<svg width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}" version="1.1" xmlns="http://www.w3.org/2000/svg">']
out += svg + ["</svg>"]
open(sys.argv[1] if len(sys.argv) > 1 else "PolyOscillator.svg", "w").write("\n".join(out) + "\n")
json.dump(pos, open("positions.json", "w"), indent=1)

# ---------------------------------------------------------------- contrôles de collision
def inter(a, b): return not (a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1])
def fb(f): return (f[1] - f[3] / 2, f[2] - f[4] / 2, f[1] + f[3] / 2, f[2] + f[4] / 2)
issues = 0
for i in range(len(boxes)):
    for j in range(i + 1, len(boxes)):
        if inter(boxes[i][1:], boxes[j][1:]): print("TEXTE/TEXTE:", boxes[i][0], "<->", boxes[j][0]); issues += 1
for t, x0, y0, x1, y1 in boxes:
    if x0 < 2.6 or x1 > W - 2.6: print("HORS SECTION:", t, round(x0, 1), round(x1, 1)); issues += 1
    for f in foot:
        if inter((x0, y0, x1, y1), fb(f)): print("TEXTE/COMPOSANT:", t, "<->", f[1:3]); issues += 1
for i in range(len(foot)):
    for j in range(i + 1, len(foot)):
        if inter(fb(foot[i]), fb(foot[j])): print("COMPOSANT/COMPOSANT:", foot[i][1:3], foot[j][1:3]); issues += 1
for f in foot:
    b = fb(f)
    if b[0] < 2.5 or b[2] > W - 2.5 or b[3] > H - 2.0: print("COMPOSANT HORS ZONE:", f[1:3]); issues += 1
print("problèmes:", issues, file=sys.stderr)

# ---------------------------------------------------------------- preview PNG
S = 12
img = Image.new("RGB", (int(W * S), int(H * S)), BG)
dr = ImageDraw.Draw(img, "RGBA")
def px(v): return v * S
def flat(cmds, ox, y0, sc):
    contours, cur, last = [], [], None
    for op, args in cmds:
        if op == "moveTo":
            if cur: contours.append(cur)
            cur = [(ox + args[0][0] * sc, y0 - args[0][1] * sc)]; last = args[0]
        elif op == "lineTo": cur.append((ox + args[0][0] * sc, y0 - args[0][1] * sc)); last = args[0]
        elif op == "curveTo":
            p0, (p1, p2, p3) = last, args
            for k in range(1, 9):
                t = k / 8; mt = 1 - t
                cur.append((ox + (mt**3*p0[0]+3*mt*mt*t*p1[0]+3*mt*t*t*p2[0]+t**3*p3[0]) * sc,
                            y0 - (mt**3*p0[1]+3*mt*mt*t*p1[1]+3*mt*t*t*p2[1]+t**3*p3[1]) * sc))
            last = p3
        elif op in ("closePath", "endPath"):
            if cur: contours.append(cur); cur = []
    if cur: contours.append(cur)
    return contours
def hexc(c): return tuple(int(c[i:i+2], 16) for i in (1, 3, 5))
for p in prev:
    k = p[0]
    if k == "rect":
        _, x, yy, w, h, rx, f, st = p
        dr.rounded_rectangle([px(x), px(yy), px(x + w), px(yy + h)], radius=px(rx), fill=f, outline=ORANGE if st else None, width=3 if st else 0)
    elif k == "circle":
        _, cx, cy, r, f = p; dr.ellipse([px(cx - r), px(cy - r), px(cx + r), px(cy + r)], fill=f)
    elif k == "arc":
        _, cx, cy, r, w, a = p
        dr.arc([px(cx - r), px(cy - r), px(cx + r), px(cy + r)], math.degrees(-a) - 90, math.degrees(a) - 90, fill=GREY, width=max(1, int(w * S)))
    elif k == "text":
        _, rec, yb, sc, fill = p
        for cmds, ox in rec:
            cons = flat(cmds, ox, yb, sc)
            xs = [q[0] for c in cons for q in c]; ys = [q[1] for c in cons for q in c]
            if not xs: continue
            x0, y0, x1, y1 = int(px(min(xs))) - 1, int(px(min(ys))) - 1, int(px(max(xs))) + 2, int(px(max(ys))) + 2
            m = Image.new("1", (x1 - x0, y1 - y0), 0)
            for c in cons:
                t = Image.new("1", m.size, 0); ImageDraw.Draw(t).polygon([(px(a) - x0, px(b) - y0) for a, b in c], fill=1)
                m = ImageChops.logical_xor(m, t)
            img.paste(Image.new("RGB", m.size, hexc(fill)), (x0, y0), m.convert("L"))
for kind, fx, fy, fw, fh in foot:   # empreintes (aperçu seulement, absentes du SVG)
    if kind == "circle": dr.ellipse([px(fx - fw / 2), px(fy - fw / 2), px(fx + fw / 2), px(fy + fw / 2)], outline=(0, 200, 200, 150), width=2)
    else: dr.rectangle([px(fx - fw / 2), px(fy - fh / 2), px(fx + fw / 2), px(fy + fh / 2)], outline=(0, 200, 200, 150), width=2)
img.save("preview.png")
img.resize((img.width * 6 // 10, img.height * 6 // 10), Image.LANCZOS).save("preview_small.png")
