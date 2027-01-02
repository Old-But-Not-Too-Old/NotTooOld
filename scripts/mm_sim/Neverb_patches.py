#!/usr/bin/env python3
"""Screens of Neverb taken with the MetaModule simulator (./build.sh dev sim first).

    python3 scripts/mm_sim/Neverb_patches.py <folder> [--shots]

Writes one MetaModule patch (.yml) per setting into <folder>, a 4ms LFO as clock and as sound;
--shots also captures the display of each one, playing, in <folder>/<name>.png (at the same time).
"""
import json
import math
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from SeqGroove_patches import PLAY, PY, ROOT  # noqa: E402

PLUGIN = "NotTooOld_dev"
# Order of Neverb::ParamId
NAMES = ["LOW_CUT", "HIGH_CUT", "PRE_DELAY", "SIZE", "DECAY", "DIFFUSION", "DAMP", "BASS", "MOD", "LATE", "WIDTH", "MIX", "FREEZE"]
# the settings a new module has in a MetaModule patch: it then plays scene 1
START = dict(LOW_CUT=math.log(6) / math.log(100), HIGH_CUT=math.log(40) / math.log(60), PRE_DELAY=.03 ** .4, SIZE=.5, DECAY=.5,
             DIFFUSION=.75, DAMP=.4, BASS=.5, MOD=.25, LATE=.65, WIDTH=.5, MIX=.3, FREEZE=0)
HALL = dict(LOW_CUT=.327, HIGH_CUT=.88, PRE_DELAY=.302, SIZE=.65, DECAY=.588, DAMP=.45, BASS=.569, MOD=.3, LATE=.75)
# name, clock patched ("gate": the LFO freezes too, to capture with LFO=0.02), settings (knobs 0..1)
SCREENS = [("new", False, dict()),
           ("hall", False, HALL),
           ("clock", True, dict(HALL, PRE_DELAY=.625, DIFFUSION=.2, LATE=.4)),
           ("freeze", "gate", dict(HALL, DECAY=.9)),
           ("damp", False, dict(HALL, DAMP=1, BASS=1)),
           ("lowcut", False, dict(HALL, LOW_CUT=.8)),
           ("highcut", False, dict(HALL, HIGH_CUT=.4)),
           ("diffusion", False, dict(HALL, DIFFUSION=0, SIZE=1)),
           ("scenes", None, dict())]  # the LFO (a saw) calls the scenes


def patch(name, clock, settings):
    k = dict(START, **settings)
    knobs = "".join("    - module_id: 1\n      param_id: %d\n      value: %g\n" % (i, k[n]) for i, n in enumerate(NAMES))
    jacks = "".join("        - module_id: 1\n          jack_id: %d\n" % j for j in ([0, 4] if clock == "gate" else [0, 2] if clock else [0]))
    out = 1
    if clock is None:
        out, jacks = 2, "        - module_id: 1\n          jack_id: 3\n"
    return f"""PatchData:
  patch_name: Neverb {name}
  description: ''
  module_slugs:
    0: '4msCompany:HubMedium'
    1: '{PLUGIN}:Neverb'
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
      value: {0.6 if clock == 'gate' else 0.1}
  mapped_knobs:
    - name: ''
      set:
        - panel_knob_id: 0
          module_id: 1
          param_id: 10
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
                                          "--frames", "300", "--scale", "2"]))
    sys.exit(max([j.wait() for j in jobs] or [0]))


if __name__ == "__main__":
    main()
