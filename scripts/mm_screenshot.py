#!/usr/bin/env python3
"""Screenshots of the MetaModule screen, taken by the 4ms simulator (./build.sh <variant> sim first).

    python3 scripts/mm_screenshot.py --patch-dir D --patch P.yml --out shot.png [options]

The patch P.yml (MetaModule format) is loaded from the dir D (the simulator's "SD card"), its module
--module (index in module_slugs, default 1) is opened in the module view, then the screen
(320 x 240 px) is captured after --keys and --frames.

Options:
  --fullscreen        open the module full screen (the encoder selects the [ ] icon of the module menu)
  --display           open the module's display full screen (element list: "Displays: Display 0"; works
                      for a module with one display, listed last before "Options"). The display is
                      drawn centred, 320 px wide for a wide display: crop it with --crop
  --keys "..."        simulated input, after --fullscreen: cw, ccw, click, back (encoder), cw:3 (repeat),
                      key=<c> (keyboard key: key=a selects MetaModule knob A, key=] / key=[ turn it by 5 %,
                      the knob must be mapped in the patch)
  --frames N          UI cycles (~10 ms) before the capture (default 60)
  --crop x,y,w,h      keep this rectangle of the screen (pixels of the 320 x 240 screen)
  --scale N           enlarge N times, without smoothing (default 1)

The patch runs during the capture (audio callback started): sequencers play, knobs act.
Simulator: MM_SIM_DIR (default C:/DevModulaire/metamodule/simulator).
"""
import argparse
import os
import subprocess
import sys
import tempfile

from PIL import Image

SIM = os.environ.get("MM_SIM_DIR", "C:/DevModulaire/metamodule/simulator")
FULLSCREEN = "ccw:3 click"  # module view: knob list -> settings -> tools -> full screen icon
DISPLAY = "cw:300 ccw click"  # module view: end of the element list (Options) -> last display -> open it


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--patch-dir", required=True)
    ap.add_argument("--patch", required=True, help="file name in --patch-dir")
    ap.add_argument("--out", required=True, help=".png")
    ap.add_argument("--module", type=int, default=1)
    ap.add_argument("--fullscreen", action="store_true")
    ap.add_argument("--display", action="store_true")
    ap.add_argument("--keys", default="")
    ap.add_argument("--frames", type=int, default=60)
    ap.add_argument("--crop", default="")
    ap.add_argument("--scale", type=int, default=1)
    a = ap.parse_args()

    exe = os.path.join(SIM, "build", "simulator.exe")
    if not os.path.exists(exe):
        sys.exit(f"simulator not found: {exe} (./build.sh dev sim)")
    keys = " ".join(k for k in [FULLSCREEN if a.fullscreen else "", DISPLAY if a.display else "", a.keys] if k)
    with tempfile.TemporaryDirectory() as tmp:
        bmp = os.path.join(tmp, "shot.bmp")
        cmd = [exe, "-s", "build/assets.uimg", "-p", os.path.abspath(a.patch_dir) + "/",
               "--patch", "/" + a.patch, "--page", "moduleview", "--module", str(a.module),
               "--screenshot", bmp, "--screenshot-frames", str(a.frames)]
        if keys:
            cmd += ["--input", keys]
        env = dict(os.environ)
        env["PATH"] = "C:/msys64/mingw64/bin;" + env.get("PATH", "")  # SDL2 and the MinGW runtime
        r = subprocess.run(cmd, cwd=SIM, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                           errors="replace")
        if not os.path.exists(bmp):
            sys.exit("capture failed:\n" + "\n".join(r.stdout.splitlines()[-20:]))
        img = Image.open(bmp).convert("RGB")
    if a.crop:
        x, y, w, h = (int(v) for v in a.crop.split(","))
        img = img.crop((x, y, x + w, y + h))
    if a.scale > 1:
        img = img.resize((img.width * a.scale, img.height * a.scale), Image.NEAREST)
    img.save(a.out)
    print(a.out)


if __name__ == "__main__":
    main()
