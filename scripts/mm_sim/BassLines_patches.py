#!/usr/bin/env python3
"""MetaModule patch (.yml) for BassLines screenshots in the 4ms simulator (see MAINTENANCE.md).

    python3 scripts/mm_sim/BassLines_patches.py <output dir> [--brand NotTooOld_dev]

Writes BassLines.yml: chain on, knob A = STEP (turn it to open the edit view: --keys "key=a key=]:3"), knob B = VARIATION.
"""
import argparse
import os

STEP, VARIATION, CHAIN, STYLE, LINE = 34, 26, 32, 4, 8
COUNTS = (29, 25, 27)
SLOTS = [(0, 5), (1, 1), (2, 3), (0, 18)]  # (style, line)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("outdir")
    ap.add_argument("--brand", default="NotTooOld_dev")
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    values = {CHAIN: 1.0}
    for i, (st, l) in enumerate(SLOTS):
        values[STYLE + i] = st / 3.0
        values[LINE + i] = (l + 0.5) / COUNTS[st]
    # static knobs: every knob, as normalised values (defaults below)
    d = {0: 0, 1: 0, 2: 0, 3: 0, 12: 1, 13: 1, 14: 1, 15: 1, 16: .6, 17: .4, 18: .6, 19: 0, 20: 96 / 210, 21: 9 / 11, 22: .5, 23: .5, 24: 0,
         25: .5, 26: 0, 27: .5, 28: .5, 29: .5, 30: 0, 31: 0, 33: 0, 35: .4}
    d.update(values)
    knobs = "".join(f"\n    - module_id: 1\n      param_id: {p}\n      value: {v:.5f}" for p, v in sorted(d.items()))
    maps = "".join(f"\n        - panel_knob_id: {k}\n          module_id: 1\n          param_id: {p}\n          curve_type: 0\n          min: 0\n          max: 1"
                   for k, p in ((0, STEP), (1, VARIATION)))
    path = os.path.join(a.outdir, "BassLines.yml")
    with open(path, "w", newline="\n") as f:
        f.write(f"""PatchData:
  patch_name: BassLines
  description: ''
  module_slugs:
    0: '4msCompany:HubMedium'
    1: '{a.brand}:BassLines'
  int_cables: []
  mapped_ins: []
  mapped_outs: []
  static_knobs:{knobs}
  mapped_knobs:
    - name: ''
      set:{maps}
  midi_maps:
    name: ''
    set: []
  midi_poly_num: 0
""")
    print(path)


if __name__ == "__main__":
    main()
