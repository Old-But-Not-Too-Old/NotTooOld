#!/bin/bash
# Compile dx7render.dll (MSYS2 MinGW64). A relancer si le DSP FM de Twine change.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); TW="$HERE/../.."
export PATH=/c/msys64/mingw64/bin:$PATH
g++ -std=gnu++11 -O2 -DTEST -shared -static -static-libgcc -static-libstdc++ \
  -I"$TW/dsp" -I"$TW/src" \
  "$HERE/dx7render.cpp" \
  "$TW/dsp/plaits/dsp/fm/algorithms.cc" "$TW/dsp/plaits/dsp/fm/dx_units.cc" \
  "$TW/dsp/plaits/resources.cc" "$TW/dsp/stmlib/utils/random.cc" "$TW/dsp/stmlib/dsp/units.cc" \
  -o "$HERE/dx7render.dll"
echo "ok : $HERE/dx7render.dll"
