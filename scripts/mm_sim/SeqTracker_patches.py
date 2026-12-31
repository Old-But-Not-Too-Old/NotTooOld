#!/usr/bin/env python3
"""Screens of SeqTracker taken with the MetaModule simulator (./build.sh release sim first).

    python3 scripts/mm_sim/SeqTracker_patches.py <folder> [--shots]

Writes one MetaModule patch (.yml) per view into <folder>, with a demo song; --shots also captures
the display of each one, playing, in <folder>/<name>.png (captures run at the same time).
"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from SeqGroove_patches import PLAY, PY, ROOT, patch  # noqa: E402

RTR, DLY, GLD, CND, RND, ACC, JMP = 1, 4, 5, 6, 7, 9, 11      # Cmd (SeqTrackerParams.hpp)
ZERO = 38                                                     # kNoteZero


def ln(s, note=ZERO, vel=100, length=2, prob=100, fx1=(0, 0), fx2=(0, 0)):
    return [s, note, vel, length, prob, fx1[0], fx1[1], fx2[0], fx2[1]]


def song():
    bass = [ln(0, ZERO - 7), ln(3, ZERO - 7, 80), ln(6, ZERO - 3, fx1=(GLD, 15)), ln(8, ZERO - 7),
            ln(10, 1), ln(11, ZERO - 5, fx1=(CND, 0)), ln(14, ZERO - 7, 90, fx1=(RTR, 0), fx2=(RND, 1))]
    lead = [ln(1, ZERO + 7), ln(2, ZERO + 9, prob=60), ln(5, ZERO + 4, fx1=(ACC, 11)), ln(7, ZERO + 6), ln(12, ZERO + 2)]
    kick = [ln(s, vel=120) for s in (0, 4, 8, 12)]
    snare = [ln(4, vel=110), ln(12, vel=110), ln(15, vel=60, fx1=(RTR, 1))]
    hat = [ln(s, vel=60 + 30 * (s % 4 == 2)) for s in range(0, 16, 2)]
    mod = [ln(0, 2 + 127, 0), ln(4, 2 + 20, 127, fx1=(GLD, 63)), ln(8, 2 + 64, 64)]
    jump = [ln(0, ZERO, 100), ln(3, 0, fx1=(JMP, 0), fx2=(CND, 0))]
    tracks = []
    for i, (ty, lines) in enumerate([(0, bass), (0, lead), (1, kick), (1, snare), (1, hat), (2, mod), (0, jump), (0, [])]):
        pats = [{"last": [15, 31, 15, 15, 15, 23, 11, 15][i], "lines": lines}] + [{"last": 15, "lines": lines[:2 if k < 3 else 0]} for k in range(1, 8)]
        t = {"settings": {"TYPE": ty}, "new": ln(0)[1:], "mute": i == 6, "pattern": 0, "patterns": pats}
        if i == 0:
            t.update(chainLo=0, chainHi=2)
        tracks.append(t)
    return tracks


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    os.makedirs(out, exist_ok=True)
    jobs = []
    for name, view, page, sel, frames in (("line", 0, 0, 1, 140), ("track", 1, 1, 0, 160), ("pattern", 2, 3, 0, 60), ("keys", 3, 3, 1, 60), ("gen", 4, 0, 1, 60), ("perf", 5, 0, 1, 60),
                                         ("drum", 1, 0, 2, 60), ("mod", 1, 0, 5, 60), ("row", 0, 2, 0, 60), ("song", 6, 0, 0, 160), ("presets", 7, 0, 0, 60)):
        data = {"version": 1, "scale": 2, "root": 9, "view": view, "page": page, "selected": sel, "tracks": song()}
        if name == "pattern":
            data["tracks"][0]["patterns"][1]["rep"] = 3
        if name == "song":
            data.update(song=[[0, 1, 1], [1, 2, 2], [2, 3, 0], [3, 1, 15], [8, 2, 3]], songOn=True)
        if name == "keys":
            data.update(song=[[0, 1, 1]], songOn=True)
        if name == "presets":
            data.update(preset=2, presets=[[i, {"bpm": 100 + i}] for i in (0, 1, 2, 8, 9, 63)])
        with open(os.path.join(out, name + ".yml"), "w", newline="\n") as f:
            f.write(patch("SeqTracker", "SeqTracker " + name, data))
        if "--shots" in sys.argv:
            jobs.append(subprocess.Popen([PY, os.path.join(ROOT, "scripts", "mm_screenshot.py"), "--patch-dir", out, "--patch", name + ".yml",
                                          "--out", os.path.join(out, name + ".png"), "--display", "--keys", PLAY,
                                          "--frames", str(frames), "--crop", "0,26,320,188", "--scale", "2"]))
    sys.exit(max([j.wait() for j in jobs] or [0]))


if __name__ == "__main__":
    main()
