#!/usr/bin/env python3
"""MetaModule patch (.yml) for BassLines screenshots in the 4ms simulator (see MAINTENANCE.md).

    python3 scripts/mm_sim/BassLines_patches.py <output dir> [--brand NotTooOld_dev]

Writes BassLines.yml: patterns of a new module, playing. Knob A = LINE, knob B = VARIATION.
"""
import argparse
import os

# parameters: 8 patterns, 4 styles, LINE, 3 lengths, then TEMPO ROOT OCTAVE GATE SWING DENSITY VARIATION ACCENT SLIDE ROTATE NEW KEEP STEPS
LINE, TEMPO, VARIATION = 12, 16, 22


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("outdir")
    ap.add_argument("--brand", default="NotTooOld_dev")
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    # static knobs: every parameter, as normalised values
    d = {p: 0 for p in range(29)}
    d.update({28: 1, LINE: 0.5 / 29, TEMPO: 96 / 210, TEMPO + 1: 9 / 11, TEMPO + 2: .5, TEMPO + 3: .5, TEMPO + 5: .5, TEMPO + 7: .5, TEMPO + 8: .5, TEMPO + 9: .5})
    knobs = "".join(f"\n    - module_id: 1\n      param_id: {p}\n      value: {v:.5f}" for p, v in sorted(d.items()))
    maps = "".join(f"\n        - panel_knob_id: {k}\n          module_id: 1\n          param_id: {p}\n          curve_type: 0\n          min: 0\n          max: 1"
                   for k, p in ((0, LINE), (1, VARIATION)))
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
