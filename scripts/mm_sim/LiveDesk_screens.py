#!/usr/bin/env python3
"""Screens of LiveDesk for its user guide, taken with the MetaModule simulator.

    python3 scripts/mm_sim/LiveDesk_screens.py [--only send,loop] [--no-build]

Adds the demonstration set scripts/mm_sim/LiveDesk_demo.inc to src/LiveDesk.cpp for the time of a
simulator build (./build.sh dev sim), restores the source, then captures each screen with
scripts/mm_screenshot.py into docs/img/LiveDesk_screen_<name>.png (the display only, 2x).
Afterwards the simulator still contains the demonstration: rebuild it (./build.sh dev sim) before
any other use of LiveDesk in it. --no-build: the simulator already contains it.
"""
import json
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, "src", "LiveDesk.cpp")
BASH = os.environ.get("MM_BASH", "C:/Program Files/Git/bin/bash.exe")

# (name, demo scene, page, mode of the top buttons)
SHOTS = [("send", 1, 0, 1), ("loop", 2, 1, 3), ("eq", 3, 2, 1), ("chan", 4, 3, 2), ("fx", 5, 4, 0), ("lfo", 6, 5, 0),
         ("filt", 7, 6, 1), ("save", 8, 0, 0), ("recall", 9, 0, 0), ("monitor", 10, 0, 0), ("tracks", 11, 0, 0), ("mast", 12, 7, 0)]


def dest(kind, ch):                              # knob position of a destination: LiveDeskParams.hpp
    kinds = ["VOL", "PAN", "LOW", "MID", "HIGH", "AUX1", "AUX2", "AUX3", "CUT"]
    return (1 + kinds.index(kind) * 8 + ch - 1) / 72.0


VALUES = {
    "VOL": [.72, .6, .8, .65, .55, .7, .5, .6],
    "AUX1": [.3, .55, 0, .84, 0, .5, 0, .2], "AUX2": [0, .7, .6, 0, 0, .84, 0, .4], "AUX3": [.84, 0, 0, .3, .5, 0, 0, 0],
    "SPEED": [.75, .75, .75, .625, .75, .75, .75, .25], "FDBK": [.9, 1, .8, 1, 1, 1, 1, 1], "MIX": [.5, .5, .7, 1, .5, .5, .5, 0],
    "HIGH": [.5, .4, .5, .3, .5, .65, .5, .5], "MID": [.5, .5, .4, .5, .6, .5, .5, .5], "LOW": [.6, .2, .5, .5, .3, .5, .5, .5],
    "GAIN": [.5, .55, .5, .6, .5, .45, .5, .5], "PAN": [.5, .3, .7, .5, .35, .65, .5, .5], "SEAM": [.29, .8, .6, .29, .29, .9, .29, .29],
    "CUT": [1, .62, .55, .8, .45, .3, 1, .7], "RES": [0, .3, .6, 0, .4, .7, 0, .5], "TYPE": [0, 0, 0, .5, 0, 1, 0, .5],
    "LFO1": [.17, 0, .62, .35, .3, .68, .8, 1],
    "LFO2": [dest("CUT", 3), .8, dest("PAN", 2), .85, dest("AUX2", 6), .85, dest("VOL", 5), .7],
    "LFO3": [dest("AUX1", 2), .3, 0, .5, dest("HIGH", 4), .75, 0, .5],
}


# MAST page: limiter at work, DUCK by channel 3, low cuts
MAST = {"MST1": [.45, 1, 2 / 7.0, 1, .5, .3, 0, .1], "MST2": [.7, 0, .6, 0, .7, 1, .8, 1], "MST3": [.62, 0, .52, 0, .84, .84, .75, .84]}


def patch(name, scene, page, mode):
    values = dict(VALUES, **MAST) if scene == 12 else VALUES
    data = {"version": 3, "page": page, "mode": mode, "demo": scene, "bpm": 120, "values": values,
            "mutes": [False, False, False, True, False, False, False, False], "preset": 1 if scene in (1, 8, 9) else -1,
            "presets": [{"slot": s, "values": VALUES, "mutes": [False] * 8} for s in (0, 1, 2, 5)],
            "fxTracks": [c not in (0, 4) for c in range(8)] if scene in (5, 11) else [True] * 8,
            "pagePresets": [{"page": "SEND", "slot": s} for s in (0, 3, 4)], "pagePreset": [3 if scene in (8, 9) else -1] + [-1] * 6}
    return ("PatchData:\n  patch_name: LiveDesk %s\n  description: ''\n  module_slugs:\n    0: '4msCompany:HubMedium'\n"
            "    1: 'NotTooOld_dev:LiveDesk'\n  int_cables: []\n  mapped_ins: []\n  mapped_outs: []\n  static_knobs: []\n"
            "  mapped_knobs: []\n  midi_maps:\n    name: ''\n    set: []\n  midi_poly_num: 0\n  vcvModuleStates:\n"
            "    - module_id: 1\n      data: |-\n        %s\n") % (name, json.dumps(data, separators=(",", ":")))


def replace_once(s, a, b):
    if s.count(a) != 1:
        sys.exit("src/LiveDesk.cpp has changed, adapt this script: " + a)
    return s.replace(a, b)


def build():
    with open(SRC, encoding="utf-8", newline="") as f:
        original = f.read()
    demo = open(os.path.join(HERE, "LiveDesk_demo.inc"), encoding="utf-8").read()
    s = replace_once(original, "    void process(const ProcessArgs& args) override {\n",
                     demo + "    void process(const ProcessArgs& args) override {\n        if (demoDone) return;\n")
    s = replace_once(s, "        if (++ctrlCounter >= kCtrlDiv) {\n",
                     "        if (demoScene > 0) { runDemo(); return; }\n        if (++ctrlCounter >= kCtrlDiv) {\n")
    s = replace_once(s, "        reqResync = true;\n    }\n};\n",
                     "        reqResync = true;\n        demoScene = (int)json_integer_value(json_object_get(root, \"demo\"));\n    }\n};\n")
    try:
        with open(SRC, "w", encoding="utf-8", newline="") as f:
            f.write(s)
        subprocess.check_call([BASH, "./build.sh", "dev", "sim"], cwd=ROOT, stdout=subprocess.DEVNULL)
    finally:
        with open(SRC, "w", encoding="utf-8", newline="") as f:
            f.write(original)


def main():
    if "--no-build" not in sys.argv:
        build()
    only = sys.argv[sys.argv.index("--only") + 1].split(",") if "--only" in sys.argv else None
    with tempfile.TemporaryDirectory() as tmp:
        def shot(x):
            name = x[0]
            with open(os.path.join(tmp, name + ".yml"), "w", newline="\n") as f:
                f.write(patch(*x))
            subprocess.check_call([sys.executable, os.path.join(ROOT, "scripts", "mm_screenshot.py"), "--patch-dir", tmp,
                                   "--patch", name + ".yml", "--out", os.path.join(ROOT, "docs", "img", "LiveDesk_screen_%s.png" % name),
                                   "--display", "--frames", "120", "--crop", "0,26,320,188", "--scale", "2"])
        with ThreadPoolExecutor(3) as pool:
            list(pool.map(shot, [x for x in SHOTS if only is None or x[0] in only]))


if __name__ == "__main__":
    main()
