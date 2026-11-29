#!/usr/bin/env python3
# Genere res/8LfoFriends.svg (32 HP = 160.02 x 128.5 mm). Memes coordonnees que LfoFriends.cpp
W, H = 160.02, 128.5
BG, BOX, COL, TXT, ACC, FRAME, FTXT = "#1b1e23", "#262a31", "#21252b", "#c9ced6", "#8fa9bd", "#d8dce2", "#1b1e23"
FONT = "Helvetica, Arial, sans-serif"
o = []
def text(x, y, s, size=3.5, fill=TXT, weight="bold", ls=0.1):
    o.append(f'<text x="{x:.2f}" y="{y:.2f}" font-family="{FONT}" font-size="{size}" font-weight="{weight}" '
             f'fill="{fill}" text-anchor="middle" letter-spacing="{ls}">{s}</text>')
def rect(x, y, w, h, fill, rx=1.5, stroke=None):
    st = f' stroke="{stroke}" stroke-width="0.3"' if stroke else ""
    o.append(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="{rx}" fill="{fill}"{st}/>')

o.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">')
rect(0, 0, W, H, BG, rx=0)
text(W/2, 6.2, "8 LFO FRIENDS", 4.8, ACC, ls=0.6)

# groupes globaux
for x0 in (8, 38, 80, 122):
    w = 16 if x0 == 8 else 36
    rect(x0, 9.2, w, 30, BOX, 2, "#3a4048")
text(16, 12.6, "CLOCK"); text(16, 27.2, "RESET")
text(56, 12.6, "FREQ"); text(56, 16.4, "MODULATION"); text(48, 27.2, "CV"); text(64, 27.2, "ATVT")
text(98, 12.6, "CURVE"); text(90, 27.2, "CV"); text(106, 27.2, "ATVT")
text(140, 12.6, "PHASE"); text(132, 27.2, "CV"); text(148, 27.2, "ATVT")

# reperes des atténuvertisseurs : trait central en haut, - a gauche, + a droite
for ax in (64, 106, 148):
    o.append(f'<line x1="{ax}" y1="28.3" x2="{ax}" y2="29.8" stroke="{TXT}" stroke-width="0.4" stroke-linecap="round"/>')
    text(ax - 5.4, 34.1, "&#8722;", 3.4)
    text(ax + 5.4, 34.1, "+", 3.4)

labels = ["WAVE", "FREQ", "OFFS", "LVL"]
ky = [53, 66, 79, 92]
for i in range(8):
    cx = 13.5 + 19 * i
    rect(cx - 9.2, 40.8, 18.4, 57, COL, 1.5)
    text(cx, 43.8, str(i + 1), 3.6, ACC)
    for y, l in zip(ky, labels):
        text(cx, y - 5.6, l, 3.2)
    rect(cx - 8.5, 99, 17, 28.2, FRAME, 2)
    text(cx, 103.4, "OUT", 3.2, FTXT)
    text(cx, 116.6, "INV", 3.2, FTXT)
o.append("</svg>")
open("res/8LfoFriends.svg", "w").write("\n".join(o))
print("ok")
