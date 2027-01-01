#!/usr/bin/env python3
"""Screens of Twin Echo taken with the MetaModule simulator (./build.sh dev sim first).

    python3 scripts/mm_sim/TwinEcho_patches.py <folder> [--shots]

Writes one MetaModule patch (.yml) per setting into <folder>, a 4ms LFO as clock and as sound;
--shots also captures the display of each one, playing, in <folder>/<name>.png (at the same time).
"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from SeqGroove_patches import PLAY, PY, ROOT  # noqa: E402

PLUGIN = "NotTooOld_dev"
# Order of TwinEcho::ParamId
NAMES = ["TIME_L", "TIME_R", "RATIO", "OFFSET", "CROSS", "WIDTH", "FEEDBACK", "DRIVE", "LOW_CUT", "HIGH_CUT", "FLUTTER", "MIX",
         "LINK", "HEAD1", "HEAD2", "HEAD3"]
START = dict(TIME_L=7 / 13, TIME_R=7 / 13, RATIO=.5, OFFSET=.5, CROSS=0, WIDTH=.5, FEEDBACK=.4 / 1.1, DRIVE=.2, LOW_CUT=.354,
             HIGH_CUT=.693, FLUTTER=.1, MIX=.35, LINK=1, HEAD1=1, HEAD2=0, HEAD3=0)
# name, clock patched, settings (knobs 0..1)
SCREENS = [("pingpong", True, dict(TIME_L=5 / 13, CROSS=1, FEEDBACK=.6)),
           ("limping", True, dict(TIME_L=8 / 13, RATIO=2 / 6, CROSS=1, FEEDBACK=.65)),
           ("heads", True, dict(TIME_L=4 / 13, TIME_R=3 / 13, LINK=0, CROSS=.5, FEEDBACK=.5, HEAD2=1, HEAD3=1)),
           ("free", False, dict(TIME_L=.55, TIME_R=.45, LINK=0, FEEDBACK=.6)),
           ("scenes", None, dict())]  # the LFO (a saw) calls the scenes


def patch(name, clock, settings):
    k = dict(START, **settings)
    knobs = "".join("    - module_id: 1\n      param_id: %d\n      value: %g\n" % (i, k[n]) for i, n in enumerate(NAMES))
    jacks = "".join("        - module_id: 1\n          jack_id: %d\n" % j for j in ([0, 2] if clock else [0]))
    out = 1
    if clock is None:
        out, jacks = 2, "        - module_id: 1\n          jack_id: 8\n"
    return f"""PatchData:
  patch_name: TwinEcho {name}
  description: ''
  module_slugs:
    0: '4msCompany:HubMedium'
    1: '{PLUGIN}:TwinEcho'
    2: '4msCompany:MultiLFO'
  int_cables:
    - out:
        module_id: 2
        jack_id: {out}
      ins:
{jacks}      color: 61865
  mapped_ins: []
  mapped_outs: []
  static_knobs:
{knobs}    - module_id: 2
      param_id: 0
      value: {os.environ.get('LFO', '0.24')}
    - module_id: 2
      param_id: 2
      value: 0.1
  mapped_knobs:
    - name: ''
      set:
        - panel_knob_id: 0
          module_id: 1
          param_id: 7
          curve_type: 0
          min: 0
          max: 1
  midi_maps:
    name: ''
    set: []
  midi_poly_num: 0
  vcvModuleStates:
    - module_id: 1
      data: |-
        {json.dumps({"clockResolution": 2}, separators=(",", ":"))}
"""


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    os.makedirs(out, exist_ok=True)
    jobs = []
    for name, clock, settings in SCREENS:
        with open(os.path.join(out, name + ".yml"), "w", newline="\n") as f:
            f.write(patch(name, clock, settings))
        if "--shots" in sys.argv:
            jobs.append(subprocess.Popen([PY, os.path.join(ROOT, "scripts", "mm_screenshot.py"), "--patch-dir", out, "--patch", name + ".yml",
                                          "--out", os.path.join(out, name + ".png"), "--display", "--keys", PLAY,
                                          "--frames", "300", "--crop", "0,50,320,140", "--scale", "2"]))
    sys.exit(max([j.wait() for j in jobs] or [0]))


if __name__ == "__main__":
    main()
