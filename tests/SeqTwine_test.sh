#!/bin/bash
# SeqTwine tests: compiles the Twine DSP once (objects kept in build/seqtwine_test/obj), then
# tests/SeqTwine_test.cpp, and runs it with the arguments given (-v, render <folder>, cpu).
#   ./tests/SeqTwine_test.sh [-v | cpu | render <folder>]
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd); cd "$ROOT"
B=build/seqtwine_test; mkdir -p $B/obj
JOBS=${JOBS:-8}
FLAGS="-std=gnu++11 -O2 -DTEST -Wno-unused-local-typedefs"
SRCS="$(find twine/dsp -name '*.cc') twine/src/PaletteVoice.cpp twine/src/twine_engines.cpp twine/src/generated_syx_banks.cpp"
for f in $SRCS; do
  o=$B/obj/$(echo "$f" | tr '/' '_').o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ twine/src/PaletteVoice.hpp -nt "$o" ]; then
    ( g++ $FLAGS -Itwine/dsp -Itwine/src -c "$f" -o "$o" 2> "$o.err" || { echo "compilation failed: $f"; head -20 "$o.err"; exit 1; } ) &
    while [ "$(jobs -r | wc -l)" -ge "$JOBS" ]; do sleep 0.1; done
  fi
done
wait
OBJS=$(for f in $SRCS; do echo $B/obj/$(echo "$f" | tr '/' '_').o; done)
for o in $OBJS; do [ -f "$o" ] || { echo "missing object: $o"; exit 1; }; done
g++ -std=c++11 -O2 -I src tests/SeqTwine_test.cpp $OBJS -o $B/seqtwine_test
exec $B/seqtwine_test "$@"
