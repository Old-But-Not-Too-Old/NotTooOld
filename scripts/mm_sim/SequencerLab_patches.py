#!/usr/bin/env python3
"""MetaModule patches (.yml) showing Sequencer Lab in each mode, for screenshots in the 4ms simulator.

    python3 scripts/mm_sim/SequencerLab_patches.py <output dir> [--brand NotTooOld_dev]

Writes SequencerLab_<MODE>.yml (one per mode, same demo sequence) in the output dir, and
SequencerLab_POPUP.yml (GATE mode, MetaModule knob A mapped to knob 1: turn it to open the value window).
Then: scripts/mm_screenshot.py (see MAINTENANCE.md).
"""
import argparse
import json
import math
import os

MODES = ["NOTE", "GATE", "RATCHET", "ACCUM", "PROB", "MUTATE", "SLIDE", "GLOBAL"]
STEPS = 64

# demo sequence on the first page (same idea as the module browser preview)
NOTES = [0, 2, 4, 7, 4, 2, 9, 7, 0, -3, 0, 4, 7, 11, 9, 7]
GATES = [8, 4, 12, 0, 8, 6, 16, 8, 8, 4, 0, 10, 8, 14, 6, 8]  # 0 = tie
RATCHETS = [1, 1, 3, 1, 1, 2, 1, 4, 1, 1, 2, 1, 3, 1, 1, 2]
ACCUMS = [0, 0, 2, 0, 0, 0, 0, -1, 0, 4, 0, 3, 0, 0, -2, -4]
PROBS = [10, 10, 7, 10, 10, 0, 10, 12, 10, 5, 10, 10, 13, 10, 3, 10]  # 0 = muted, 11.. = 1/2..
MUTATES = [0, 6, 0, 0, 12, 0, 20, 0, 0, 4, 0, 0, 0, 10, 0, 2]
SLIDES = [0, 0, 0, 5, 0, 0, 10, 0, 0, 2, 0, 0, 7, 0, 0, 0]


def x_from_tempo(bpm):
    if bpm < 120:
        return 0.5 * math.log(bpm / 30) / math.log(4)
    return 0.5 + 0.5 * math.log(bpm / 120) / math.log(2.5)


def pad(a, default):
    return a + [default] * (STEPS - len(a))


def state(mode):
    # FIRST LAST SHIFT DIR ATT1-4 TEMPO ROOT SCALE TRANSP DEST1-4
    glob = [1, 12, 2, 2, 0.5, -0.25, 0, 0, x_from_tempo(120), 2, 5, 2, 1, 11, 0, 0]
    return {
        "note": pad(NOTES, 0),
        "gate": pad(GATES, 8),
        "ratchet": pad(RATCHETS, 1),
        "accum": pad(ACCUMS, 0),
        "prob": pad(PROBS, 10),
        "mutate": pad(MUTATES, 0),
        "slide": pad(SLIDES, 0),
        "global": glob,
        "swing": 54.0,
        "octave": 1,
        "mode": mode,
        "page": 0,
        "running": True,
        "pickup": True,
        "pageFollow": False,
        "clockRes": 0,
    }


# MetaModule knob A mapped to the module's knob 1 (to open the value window from the simulator)
KNOB_A = """
    - name: ''
      set:
        - panel_knob_id: 0
          module_id: 1
          param_id: 0
          curve_type: 0
          min: 0
          max: 1"""


def patch(name, brand, mode, knob=False):
    data = json.dumps(state(mode), separators=(",", ":"))
    return f"""PatchData:
  patch_name: {name}
  description: ''
  module_slugs:
    0: '4msCompany:HubMedium'
    1: '{brand}:SequencerLab'
  int_cables: []
  mapped_ins: []
  mapped_outs: []
  static_knobs: []
  mapped_knobs:{KNOB_A if knob else ' []'}
  midi_maps:
    name: ''
    set: []
  midi_poly_num: 0
  vcvModuleStates:
    - module_id: 1
      data: |-
        {data}
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("outdir")
    ap.add_argument("--brand", default="NotTooOld_dev")
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    for i, m in enumerate(MODES):
        p = os.path.join(a.outdir, f"SequencerLab_{m}.yml")
        with open(p, "w", newline="\n") as f:
            f.write(patch(f"SequencerLab {m}", a.brand, i))
        print(p)
    # value window (popup): GATE mode, knob A turned in the simulator
    p = os.path.join(a.outdir, "SequencerLab_POPUP.yml")
    with open(p, "w", newline="\n") as f:
        f.write(patch("SequencerLab POPUP", a.brand, MODES.index("GATE"), knob=True))
    print(p)


if __name__ == "__main__":
    main()
