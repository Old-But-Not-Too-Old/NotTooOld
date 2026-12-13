#!/bin/bash
# Compile l'arbre Twine (DSP fige + adaptateur, sans Twine.cpp qui exige Rack) sur l'hote en
# C++11 et lance les tests. Variables : BUILD_DIR, EXTRA_FLAGS, JOBS.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd); cd "$ROOT"
B=${BUILD_DIR:-build/host}; JOBS=${JOBS:-$(nproc 2>/dev/null || echo 4)}
mkdir -p $B/obj
INC="-Idsp -Isrc"
FLAGS="-std=c++11 -O2 -DTEST -Wall -Wno-unused-local-typedefs $EXTRA_FLAGS"
SRCS="$(find dsp -name '*.cc') $(ls src/*.cpp | grep -v 'src/Twine.cpp')"
for f in $SRCS; do
  o=$B/obj/$(echo "$f" | tr '/' '_').o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "${REBUILD:-0}" = 1 ]; then
    ( g++ $FLAGS $INC -c "$f" -o "$o" 2> "$o.err" || { echo "ECHEC compilation $f"; head -20 "$o.err"; exit 1; } ) &
    while [ "$(jobs -r | wc -l)" -ge "$JOBS" ]; do sleep 0.1; done
  fi
done
wait
OBJS=$(for f in $SRCS; do echo $B/obj/$(echo "$f" | tr '/' '_').o; done)
for o in $OBJS; do [ -f "$o" ] || { echo "objet manquant : $o"; exit 1; }; done
for t in voice_test dsp_smoke test_logic; do g++ $FLAGS $INC tests/host/$t.cpp $OBJS -o $B/$t; done
echo "--- test_logic";  $B/test_logic
echo "--- voice_test";  $B/voice_test
echo "--- dsp_smoke";   $B/dsp_smoke
