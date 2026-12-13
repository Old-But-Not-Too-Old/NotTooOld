#!/usr/bin/env python3
"""Regenere les fichiers GENERES de Twine (a lancer apres un changement de banques .syx ou de
liste de moteurs). Les sources du DSP (dsp/) sont deja patchees et ne sont pas touchees.

  python3 twine/tools/regenerate.py                       # tools/syx + tools/data/classic_engines.txt
  python3 twine/tools/regenerate.py --syx-dir C:/MesBanques
  python3 twine/tools/regenerate.py --exclude lite.txt    # un id de moteur par ligne

Ecrit : src/generated_syx_banks.{hpp,cpp}, src/twine_engines.{hpp,cpp}, dsp/plaits/dsp/engine_config.h
Python 3.6+."""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def run(cmd):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
    sys.stdout.write(r.stdout)
    if r.returncode != 0:
        raise SystemExit(r.returncode)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--syx-dir', default=os.path.join(HERE, 'syx'))
    ap.add_argument('--order', default=os.path.join(HERE, 'data', 'classic_engines.txt'))
    ap.add_argument('--exclude', default='')
    ap.add_argument('--catalog', default=os.path.join(HERE, 'data', 'engines_catalog.json'))
    a = ap.parse_args()
    src = os.path.join(ROOT, 'src')
    run([sys.executable, os.path.join(HERE, 'generate_syx_banks.py'),
         '--syx-dir', a.syx_dir, '--out-dir', src])
    tmp = tempfile.mkdtemp()
    try:
        run([sys.executable, os.path.join(HERE, 'generate_engines.py'), '--catalog', a.catalog,
             '--order', a.order, '--exclude', a.exclude, '--out-dir', tmp])
        shutil.copyfile(os.path.join(tmp, 'plaits', 'dsp', 'engine_config.h'),
                        os.path.join(ROOT, 'dsp', 'plaits', 'dsp', 'engine_config.h'))
        for n in ('twine_engines.hpp', 'twine_engines.cpp'):
            shutil.copyfile(os.path.join(tmp, n), os.path.join(src, n))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('Termine. Recompiler le plugin.')


if __name__ == '__main__':
    main()
