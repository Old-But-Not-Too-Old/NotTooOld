#!/usr/bin/env python3
"""Screens of SeqFM and SeqTwine for their user guides, taken with the MetaModule simulator.

    python3 scripts/mm_sim/SeqGroove_patches.py SeqFM|SeqTwine <patch dir> [--shots] [--only name,name]

Writes one MetaModule patch (.yml) per screen into <patch dir>: a demo song of 8 tracks playing the
factory sounds (read from the module's factory pool by scripts/mm_sim/seqgroove_dump.cpp), with the
knob page and the selected track of that screen; PLAY is mapped to the MetaModule knob A, turned
up by the capture to start the song. With --shots, captures each screen with
scripts/mm_screenshot.py (the simulator must contain the plugin: ./build.sh dev sim) and writes
docs/img/<Module>_screen_<name>.png (the module's display only, 2x); --only: these screens only.
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PY = sys.executable
# PLAY is mapped to the MetaModule knob A: turned up to 1, it presses PLAY (rising edge)
PLAY = "key=a " + " ".join(["key=]"] * 21)

PAGES = {
    "SeqFM": ["TRIG", "SYN1", "SYN2", "FLTR", "AMP", "LFO", "MIX", "SETUP", "ARP"],
    "SeqTwine": ["TRIG", "TWIN", "----", "FLTR", "AMP", "LFO12", "MIX", "SETUP", "ARP", "LFO34"],
}
# sounds of tracks A-H (factory pool names)
SONG = {
    "SeqFM": ["FM BASS", "E-PIANO", "BELL", "SOFT PAD", "DIGI LEAD", "FM KICK", "FM SNARE", "METAL HAT"],
    "SeqTwine": ["VA BASS", "FM E-PIANO", "MODAL BELL", "WAVE PAD", "DUAL LEAD", "ANALOG KICK", "ANALOG SNARE",
                 "ANALOG HAT"],
}
# screens: (file name, page, selected track)
SHOTS = {
    "SeqFM": [("trig", "TRIG", 0), ("syn1", "SYN1", 1), ("syn2", "SYN2", 2), ("fltr", "FLTR", 0), ("amp", "AMP", 3),
              ("lfo", "LFO", 0), ("mix", "MIX", 0), ("setup", "SETUP", 0), ("arp", "ARP", 1)],
    "SeqTwine": [("trig", "TRIG", 0), ("twin", "TWIN", 3), ("twin_fm", "TWIN", 1), ("fltr", "FLTR", 0),
                 ("amp", "AMP", 3), ("lfo12", "LFO12", 0), ("lfo34", "LFO34", 0), ("mix", "MIX", 0),
                 ("setup", "SETUP", 0), ("arp", "ARP", 1)],
}


def factory(mod):
    exe = os.path.join(ROOT, "build", "seqgroove_dump_%s.exe" % mod)
    src = os.path.join(ROOT, "scripts", "mm_sim", "seqgroove_dump.cpp")
    subprocess.check_call(["g++", "-std=gnu++11", "-O1", "-I", os.path.join(ROOT, "src"),
                           "-DSEQ_FM" if mod == "SeqFM" else "-DSEQ_TWINE", src, "-o", exe])
    return json.loads(subprocess.check_output([exe]).decode())


class Song:
    def __init__(self, mod):
        self.mod = mod
        self.f = factory(mod)
        self.ln = self.f["names_of_params"]

    def p(self, long_name):                     # parameter index from its long name
        return self.ln.index(long_name)

    def li(self, long_name):                    # index in the lockable values
        return self.p(long_name) - self.f["first"]

    def step(self, s, note=0, length=4, vel=100, locks=None, st=3, **kv):
        v = list(self.f["step_defaults"])
        v[self.p("Note (scale degrees)")] = 24 + note
        v[self.p("Velocity")] = vel
        v[self.p("Note length (steps)")] = length
        for name, val in kv.items():
            v[self.p(name)] = val
        return {"s": s, "st": st, "v": v, "locks": [[self.li(n), x] for n, x in (locks or [])]}

    def track(self, t, sound, steps, mix=100, mute=False, lfo=None):
        slot = self.f["names"].index(sound)
        params = list(self.f["values"][slot])
        snd = "Sound slot (lock: sound lock)" if self.mod == "SeqFM" else "Pool sound (lock: sound lock)"
        params[self.li(snd)] = slot + 1
        for name, val in (lfo or []):
            params[self.li(name)] = val
        return {"trig": list(self.f["step_defaults"]), "params": params, "mix": mix, "mute": mute,
                "pattern": 0, "patterns": [{"first": 0, "last": 15, "steps": steps}]}

    def state(self, page, selected):
        fm = self.mod == "SeqFM"
        cut, pan, morp = (11, 14, 0) if fm else (8, 12, 5)
        S = self.step
        bass = [S(0, 0, 2), S(3, 0, 1), S(6, 7, 2, locks=[("Filter cutoff", 95)]), S(8, 0, 2),
                S(11, 3, 1, **{"Accumulate (degrees per pass)": 6}), S(14, -2, 2, **{"Probability": 60})]
        keys = [S(0, 7, 12, vel=80), S(8, 9, 6, vel=70)]
        bell = [S(2, 14, 1, vel=70), S(7, 11, 1, vel=60), S(10, 16, 1, vel=70, locks=[("Pan", 30)])]
        pad = [S(0, 2, 15, vel=70)]
        lead = [S(4, 9, 2), S(6, 11, 1, **{"Slide (glide, legato)": 1}), S(12, 7, 3, **{"Condition": 1})]
        kick = [S(s, 0, 1) for s in (0, 4, 8, 12)]
        snare = [S(4, 0, 1), S(12, 0, 1), S(15, 0, 1, vel=60, st=2)]
        hat = [S(s, 0, 1, vel=90 if s % 4 == 2 else 60) for s in range(2, 16, 2)]
        lfo_a = [("LFO 1 speed", 60), ("LFO 1 wave", 1), ("LFO 1 destination", cut), ("LFO 1 depth", 64 + 22),
                 ("LFO 2 speed", 30), ("LFO 2 wave", 3), ("LFO 2 destination", pan), ("LFO 2 depth", 64 + 30)]
        if fm:                                  # the FM BASS sound has no filter: one for the FLTR screen
            lfo_a += [("Filter cutoff", 62), ("Filter resonance", 50), ("Filter envelope amount", 64 + 40),
                      ("Filter decay", 55), ("Overdrive", 24)]
        else:
            lfo_a += [("LFO 3 speed", 20), ("LFO 3 wave", 0), ("LFO 3 destination", 14), ("LFO 3 depth", 64 + 16),
                      ("LFO 4 speed", 8), ("LFO 4 wave", 3), ("LFO 4 destination", morp), ("LFO 4 depth", 64 + 40),
                      ("LFO 4 sync", 1)]
        names = SONG[self.mod]
        steps = [bass, keys, bell, pad, lead, kick, snare, hat]
        tracks = [self.track(t, names[t], steps[t], mix=[100, 80, 70, 75, 85, 110, 95, 70][t],
                             mute=(t == 4), lfo=lfo_a if t == 0 else None) for t in range(8)]
        if page == "ARP":                       # track B arpeggiated: UP, 1/2 step, 2 octaves, 3 offsets
            tracks[1]["arp"] = [1, 2, 1, 9, 2, 12, 14, 16, 12, 12, 12, 12, 12]
        return {"version": 1 if self.mod == "SeqFM" else 2, "selected": selected, "page": PAGES[self.mod].index(page), "mode": 0,
                "scale": 2, "tracks": tracks}


def patch(mod, name, data):
    return f"""PatchData:
  patch_name: {name}
  description: ''
  module_slugs:
    0: '4msCompany:HubMedium'
    1: 'NotTooOld_dev:{mod}'
  int_cables: []
  mapped_ins: []
  mapped_outs: []
  static_knobs: []
  mapped_knobs:
    - name: ''
      set:
        - panel_knob_id: 0
          module_id: 1
          param_id: 0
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
        {json.dumps(data, separators=(",", ":"))}
"""


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in PAGES:
        sys.exit(__doc__)
    mod, out = sys.argv[1], os.path.abspath(sys.argv[2])
    os.makedirs(out, exist_ok=True)
    song = Song(mod)
    only = None
    if "--only" in sys.argv:
        only = sys.argv[sys.argv.index("--only") + 1].split(",")
    shots = [x for x in SHOTS[mod] if only is None or x[0] in only]
    for name, page, sel in shots:
        with open(os.path.join(out, "%s_%s.yml" % (mod, name)), "w", newline="\n") as f:
            f.write(patch(mod, "%s %s" % (mod, name), song.state(page, sel)))
    print("patches written to", out)
    if "--shots" in sys.argv:
        for name, _, _ in shots:
            png = os.path.join(ROOT, "docs", "img", "%s_screen_%s.png" % (mod, name))
            subprocess.check_call([PY, os.path.join(ROOT, "scripts", "mm_screenshot.py"), "--patch-dir", out,
                                   "--patch", "%s_%s.yml" % (mod, name), "--out", png, "--display", "--keys", PLAY,
                                   "--frames", "250", "--crop", "0,26,320,188", "--scale", "2"])


if __name__ == "__main__":
    main()
