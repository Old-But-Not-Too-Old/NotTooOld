#!/usr/bin/env python3
"""Genere res/Twine.svg (facade 14 HP). Les libelles sont dessines par Twine.cpp (nanovg)."""
import os
import sys

W, H = 71.12, 128.5
parts = []
a = parts.append
a('<?xml version="1.0" encoding="UTF-8" standalone="no"?>')
a('<svg xmlns="http://www.w3.org/2000/svg" width="%.2fmm" height="%.2fmm" viewBox="0 0 %.2f %.2f">' % (W, H, W, H))
a('  <rect x="0" y="0" width="%.2f" height="%.2f" fill="#1d2126"/>' % (W, H))
a('  <rect x="0.4" y="0.4" width="%.2f" height="%.2f" fill="none" stroke="#3a424c" stroke-width="0.4"/>' % (W - 0.8, H - 0.8))
# afficheur (cadre)
a('  <rect x="4.2" y="11.2" width="62.72" height="13.6" rx="2" fill="#2b3139" stroke="#4a5562" stroke-width="0.3"/>')
# groupes
for (y0, y1) in ((28.0, 52.0), (54.5, 88.5), (91.5, 125.8)):
    a('  <rect x="3.0" y="%.1f" width="%.2f" height="%.1f" rx="2.5" fill="#242a31" stroke="#39414b" stroke-width="0.3"/>'
      % (y0, W - 6.0, y1 - y0))
# bande des LED
a('  <rect x="8.0" y="45.4" width="%.2f" height="4.2" rx="2.1" fill="#161a1e"/>' % (W - 16.0))
# traits de liaison vers les attenuverteurs
for x in (14.0, 35.5, 57.0):
    a('  <line x1="%.1f" y1="92.2" x2="%.1f" y2="94.0" stroke="#4a5562" stroke-width="0.3"/>' % (x, x))
a('</svg>')
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'res', 'Twine.svg')
os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
with open(out, 'w', encoding='utf-8', newline='\n') as f:
    f.write('\n'.join(parts) + '\n')
print('ecrit', os.path.abspath(out))
