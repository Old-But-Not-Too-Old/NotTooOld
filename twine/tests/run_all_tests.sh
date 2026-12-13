#!/bin/bash
# 1) generateur de banques (Python) ; 2) code genere des fixtures (g++ -std=c++11 -pedantic) ;
# 3) DSP + adaptateur sur l'hote. A lancer depuis n'importe ou.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd); cd "$ROOT"
echo "=== 1/3 generateur de banques (Python)"
python3 -m unittest discover -s tests/py -p 'test_*.py' 2>&1 | tail -4
echo "=== 2/3 code genere a partir des fixtures"
rm -rf build/fixtures build/fixgen; mkdir -p build
python3 -c "import sys; sys.path.insert(0,'tests/py'); import make_fixtures as f; f.write_all('build/fixtures')"
python3 tools/generate_syx_banks.py --syx-dir build/fixtures --out-dir build/fixgen > /dev/null 2>&1
g++ -std=c++11 -Wall -Wextra -pedantic -Ibuild/fixgen tests/host/test_generated_fixture.cpp build/fixgen/generated_syx_banks.cpp -o build/test_generated_fixture
./build/test_generated_fixture
echo "=== 3/3 DSP + adaptateur (hote)"
./tests/host_check.sh
