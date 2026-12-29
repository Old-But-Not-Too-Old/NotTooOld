#!/usr/bin/env python3
"""lines.txt -> src/BassLinesBank.hpp (verifie chaque ligne en 1, 2 et 4 mesures)."""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "..", "src", "BassLinesBank.hpp")
STYLES = "AHT"


def bars_of(text, lid):
	bars = [[beat.split() for beat in bar.split("/")] for bar in text.split(" // ")]
	bars = [[bars[0][i] if beat == ["="] else beat for i, beat in enumerate(bar)] for bar in bars]
	if len(bars) == 3:
		bars = [bars[0], bars[1], bars[0], bars[2]]
	assert len(bars) == 4 and all(len(b) == 4 and all(len(t) == 4 for t in b) for b in bars), lid
	return [t for bar in bars for beat in bar for t in beat]


def pack(tokens, lid):
	out = []
	for t in tokens:
		if t in ".-":
			out.append(".-".index(t) * 2)  # 0 silence, 2 tenue
			continue
		m = re.fullmatch(r"(-?\d+)(!?)(~?)", t)
		assert m and -24 <= int(m[1]) <= 24, (lid, t)
		out.append(1 | (4 if m[2] else 0) | (8 if m[3] else 0) | (int(m[1]) + 32) << 4)
	for n in (16, 32, 64):
		for i in range(n):
			t, nxt = tokens[i], tokens[(i + 1) % n]
			assert not (t[-1] == "~" and nxt in ".-"), (lid, n, i, "glisse vers rien")
			assert not (t == "-" and (i == 0 or tokens[i - 1] == ".")), (lid, n, i, "tenue sans note")
	return out


def main():
	lines = [l.strip() for l in open(os.path.join(HERE, "lines.txt"), encoding="utf-8") if l.strip() and l[0] != "#"]
	groups = {s: [] for s in STYLES}
	seen = {}
	for head, text in zip(lines[::2], lines[1::2]):
		f = [x.strip() for x in head.split("|")]
		lid, name, bpm, gate = f[0], f[1], int(f[3]), round(float(f[5].split()[6]) * 100)
		assert name.isascii() and len(name) <= 14, name
		steps = pack(bars_of(text, lid), lid)
		assert tuple(steps) not in seen, (lid, "doublon de", seen.get(tuple(steps)))
		seen[tuple(steps)] = lid
		groups[lid[0]].append((name, bpm, gate, steps, lid))
	o = "// Genere par scripts/basslines/make_bank.py : ne pas editer.\n#pragma once\n#include <cstdint>\n\nnamespace basslines {\n\n"
	o += "// Pas : bits 0-1 type (0 silence, 1 note, 2 tenue), 2 accent, 3 glisse vers la suivante, 4-9 demi-tons + 32\n"
	o += "struct BankLine {\n\tconst char* name;\n\tuint8_t bpm, gate;  // gate en % du pas\n\tuint16_t steps[64];\n};\n\n"
	for s, label in zip(STYLES, ("ACID", "HOUSE", "TECHNO")):
		o += "static const BankLine BANK_%s[] = {\n" % label
		for name, bpm, gate, steps, lid in groups[s]:
			o += '\t{"%s", %d, %d, {%s}},  // %s\n' % (name, bpm, gate, ",".join(map(str, steps)), lid)
		o += "};\nstatic const int NUM_%s = %d;\n\n" % (label, len(groups[s]))
	o += "}  // namespace basslines\n"
	open(OUT, "w", encoding="utf-8", newline="\n").write(o)
	print({k: len(v) for k, v in groups.items()}, "lignes")


if __name__ == "__main__":
	main()
