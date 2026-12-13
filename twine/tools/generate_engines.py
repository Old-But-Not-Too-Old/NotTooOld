#!/usr/bin/env python3
"""Genere le registre de moteurs de Twine a partir du catalogue Plaits Palette.

Sorties (dans --out-dir) :
  plaits/dsp/engine_config.h   registre des moteurs (inclus par plaits/dsp/voice.h)
  twine_engines.hpp / .cpp     noms, familles et tailles de banques pour l'interface

Entrees : --catalog (engines_catalog.json), --order (classic_engines.txt, optionnel),
          --exclude (fichier supplementaire d'exclusions, ex. profil MetaModule).
Python 3.6+, aucune dependance externe.
"""
import argparse
import json
import math
import os
import sys

MAX_ENGINES = 128          # EngineMask : 4 mots de 32 bits (voir patch 0003)
BANK_SIZE = 8
FM_ENGINE_ID = 'dx7-bank-a'
FM_IDS = ('dx7-bank-a', 'dx7-bank-b', 'dx7-bank-c')


class GenError(Exception):
    pass


def read_list(path):
    """Lit une liste d'identifiants : '#' commentaire, '-id' = exclusion."""
    wanted, excluded = [], set()
    if not path or not os.path.isfile(path):
        return wanted, excluded
    with open(path, encoding='utf-8') as f:
        for raw in f:
            line = raw.split('#', 1)[0].strip()
            if not line:
                continue
            if line.startswith('-'):
                excluded.add(line[1:].strip())
            else:
                wanted.append(line)
    return wanted, excluded


def load_catalog(path):
    with open(path, encoding='utf-8') as f:
        data = json.load(f)
    by_id = {}
    for e in data['engines']:
        by_id[e['id']] = e
    return data, by_id


def select(catalog_order, by_id, order_path, exclude_path, warnings):
    wanted, excluded = read_list(order_path)
    _, excluded2 = read_list(exclude_path)
    # le fichier d'exclusion supplementaire peut aussi etre une simple liste d'ids
    extra_ids, _ = read_list(exclude_path)
    excluded |= excluded2 | set(extra_ids)

    result, seen = [], set()
    for eid in wanted + catalog_order:
        if eid in seen:
            if eid in wanted and wanted.count(eid) > 1 and eid not in catalog_order:
                raise GenError("moteur en double dans la liste : %s" % eid)
            continue
        if eid not in by_id:
            raise GenError("moteur inconnu : %s" % eid)
        if eid in FM_IDS:
            if eid in wanted:
                warnings.append("%s : moteur FM ignore (mode FM separe)" % eid)
            seen.add(eid)
            continue
        seen.add(eid)
        if eid in excluded:
            continue
        result.append(eid)
    for eid in excluded:
        if eid not in by_id:
            warnings.append("exclusion d'un moteur inconnu : %s" % eid)
    return result


def f(x):
    return '%.9gf' % x if ('.' in '%.9g' % x or 'e' in '%.9g' % x) else '%.1ff' % x


def mask_words(indices):
    words = [0, 0, 0, 0]
    for i in indices:
        words[i >> 5] |= 1 << (i & 31)
    return '{ { %s } }' % ', '.join('0x%08xu' % w for w in words)


def c_str(s):
    out = []
    for c in s:
        if c in '\\"?':
            out.append('\\' + c)
        elif 32 <= ord(c) <= 126:
            out.append(c)
        else:
            out.append(' ')
    return '"' + ''.join(out) + '"'


def emit_config(ids, by_id):
    n = len(ids)
    fm = by_id[FM_ENGINE_ID]
    engines = [by_id[i] for i in ids] + [fm]
    total = len(engines)

    def beh(e):
        return e['source'].get('behavior', 'standard')

    headers, members, regs = [], [], []
    seen_members = set()
    for e in engines:
        src, pp = e['source'], e['postProcessing']
        if src['member'] in seen_members:
            raise GenError("membre partage inattendu : %s" % src['member'])
        seen_members.add(src['member'])
        headers.append('#include "%s"' % src['header'])
        members.append('%s %s;' % (src['className'], src['member']))
        regs.append('(registry).RegisterInstance(&%s, %s, %s, %s);' % (
            src['member'], 'true' if pp['alreadyEnveloped'] else 'false',
            f(pp['outGain']), f(pp['auxGain'])))

    def idx(pred):
        return [i for i, e in enumerate(engines) if pred(e)]

    speech = idx(lambda e: beh(e) == 'speech')
    lpc = idx(lambda e: beh(e) == 'lpc-words')
    natural = idx(lambda e: beh(e) == 'natural-speech')
    chip = idx(lambda e: beh(e) == 'chiptune')
    resonator = idx(lambda e: e['id'] in ('inharmonic-string', 'modal-resonator'))
    nat_member = next((engines[i]['source']['member'] for i in natural), '')

    L = []
    A = L.append
    A('// FICHIER GENERE par scripts/generate_engines.py - NE PAS MODIFIER.')
    A('// Registre Twine : %d moteurs classiques + 1 moteur FM 6-op (indice %d).' % (n, n))
    A('#ifndef PLAITS_DSP_ENGINE_CONFIG_H_')
    A('#define PLAITS_DSP_ENGINE_CONFIG_H_')
    A('')
    A('#include <stdint.h>')
    A('')
    A('#define PLAITS_HAS_TERRAIN_BANK 0')
    A('#define PLAITS_WAVE_TERRAIN_FACTORY_MASK 0xff')
    A('#define PLAITS_HAS_WAVETABLE_BANK 0')
    A('#define PLAITS_WAVETABLE_FACTORY_MASK 0x07')
    A('#define PLAITS_HAS_CUSTOM_WAVE_LINES 0')
    A('#ifndef PLAITS_BUILD_ENABLE_SYNC_INPUT')
    A('#define PLAITS_BUILD_ENABLE_SYNC_INPUT 0')
    A('#endif')
    A('')
    A('#define PLAITS_ENGINE_COUNT %d' % total)
    A('#define TWINE_CLASSIC_ENGINE_COUNT %d' % n)
    A('#define TWINE_FM_ENGINE_INDEX %d' % n)
    A('')
    L.extend(headers)
    A('')
    A('#define PLAITS_HAS_SPEECH_ENGINE %d' % (1 if speech else 0))
    A('#define PLAITS_HAS_LPC_WORDS_ENGINE %d' % (1 if lpc else 0))
    A('#define PLAITS_HAS_NATURAL_SPEECH_ENGINE %d' % (1 if natural else 0))
    if natural:
        A('#define PLAITS_NATURAL_SPEECH_ENGINE_MEMBER %s' % nat_member)
    A('#define PLAITS_HAS_CHIPTUNE_ENGINE %d' % (1 if chip else 0))
    A('#define PLAITS_HAS_USER_DATA_BANK 0')
    A('#define PLAITS_HAS_USER_DATA_BANK_OVERRIDE 0')
    A('#define PLAITS_HAS_CUSTOM_MODEL_DATA 0')
    A('')
    A('#define PLAITS_ENGINE_MEMBERS \\')
    A(' \\\n'.join('  ' + m for m in members))
    A('')
    A('#define PLAITS_REGISTER_ENGINES(registry) do { \\')
    for r in regs:
        A('  %s \\' % r)
    A('} while (0)')
    A('')
    A('namespace plaits {')
    A('')
    A('// Jusqu\'a 128 moteurs (patch 0003 : voice.cc n\'utilise plus de masques 32 bits).')
    A('struct EngineMask { uint32_t w[4]; };')
    A('inline bool TwineMaskHas(const EngineMask& m, int i) {')
    A('  return i >= 0 && i < 128 && ((m.w[i >> 5] >> (i & 31)) & 1u) != 0;')
    A('}')
    A('')
    A('static const EngineMask kSpeechEngineMask = %s;' % mask_words(speech))
    A('static const EngineMask kLPCWordsEngineMask = %s;' % mask_words(lpc))
    A('static const EngineMask kNaturalSpeechEngineMask = %s;' % mask_words(natural))
    A('static const EngineMask kChiptuneEngineMask = %s;' % mask_words(chip))
    A('static const EngineMask kResonatorEnvelopeEngineMask = %s;' % mask_words(resonator))
    A('#define PLAITS_RESONATOR_ENVELOPE_ENGINE_MASK (::plaits::kResonatorEnvelopeEngineMask)')
    A('')
    A('}  // namespace plaits')
    A('')
    A('#endif  // PLAITS_DSP_ENGINE_CONFIG_H_')
    A('')
    return '\n'.join(L)


def emit_names(ids, by_id):
    n = len(ids)
    banks = int(math.ceil(n / float(BANK_SIZE)))
    sizes = [min(BANK_SIZE, n - b * BANK_SIZE) for b in range(banks)]
    hpp = '''// FICHIER GENERE par scripts/generate_engines.py - NE PAS MODIFIER.
#ifndef TWINE_GENERATED_ENGINES_HPP_
#define TWINE_GENERATED_ENGINES_HPP_

namespace twine {

const int kClassicEngineCount = %d;
const int kClassicEnginesPerBank = %d;
const int kClassicBankCount = %d;

extern const int kClassicBankSizes[kClassicBankCount];
extern const char* const kClassicEngineIds[kClassicEngineCount];
extern const char* const kClassicEngineNames[kClassicEngineCount];
extern const char* const kClassicEngineFamilies[kClassicEngineCount];

}  // namespace twine

#endif  // TWINE_GENERATED_ENGINES_HPP_
''' % (n, BANK_SIZE, banks)
    L = ['// FICHIER GENERE par scripts/generate_engines.py - NE PAS MODIFIER.',
         '#include "twine_engines.hpp"', '', 'namespace twine {', '']
    L.append('const int kClassicBankSizes[kClassicBankCount] = { %s };' % ', '.join(map(str, sizes)))
    for var, key in (('Ids', 'id'), ('Names', 'name'), ('Families', 'family')):
        L.append('')
        L.append('const char* const kClassicEngine%s[kClassicEngineCount] = {' % var)
        for i in ids:
            L.append('  %s,' % c_str(by_id[i][key]))
        L.append('};')
    L.append('')
    L.append('}  // namespace twine')
    L.append('')
    return hpp, '\n'.join(L)


def write_if_changed(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.isfile(path):
        with open(path, encoding='utf-8') as fh:
            if fh.read() == content:
                return False
    with open(path, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(content)
    return True


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--catalog', default='data/engines_catalog.json')
    ap.add_argument('--order', default='data/classic_engines.txt')
    ap.add_argument('--exclude', default='')
    ap.add_argument('--out-dir', default='build/generated')
    args = ap.parse_args(argv)
    warnings = []
    try:
        data, by_id = load_catalog(args.catalog)
        catalog_order = [e['id'] for e in data['engines']]
        if FM_ENGINE_ID not in by_id:
            raise GenError("moteur FM %s absent du catalogue" % FM_ENGINE_ID)
        ids = select(catalog_order, by_id, args.order, args.exclude, warnings)
        if not ids:
            raise GenError("aucun moteur classique selectionne")
        if len(ids) + 1 > MAX_ENGINES:
            raise GenError("trop de moteurs : %d (max %d)" % (len(ids) + 1, MAX_ENGINES))
        cfg = emit_config(ids, by_id)
        hpp, cpp = emit_names(ids, by_id)
    except (GenError, KeyError, ValueError) as exc:
        print("ERREUR : %s" % exc, file=sys.stderr)
        return 1
    for w in warnings:
        print("AVERTISSEMENT : %s" % w, file=sys.stderr)
    changed = write_if_changed(os.path.join(args.out_dir, 'plaits', 'dsp', 'engine_config.h'), cfg)
    changed |= write_if_changed(os.path.join(args.out_dir, 'twine_engines.hpp'), hpp)
    changed |= write_if_changed(os.path.join(args.out_dir, 'twine_engines.cpp'), cpp)
    print("%d moteurs classiques (%d banques) + FM ; fichiers %s" % (
        len(ids), int(math.ceil(len(ids) / float(BANK_SIZE))), "regeneres" if changed else "inchanges"))
    return 0


if __name__ == '__main__':
    sys.exit(main())
