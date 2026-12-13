#!/usr/bin/env python3
"""Genere generated_syx_banks.hpp/.cpp a partir des fichiers .syx de syx/.

Regles (voir cahier des charges v4, section 4) :
  * jusqu'a 12 banques de 32 patchs DX7 (4096 octets chacune) ;
  * tri alphabetique "naturel" (2_ avant 10_) ;
  * un prefixe NN_ (1 a 12) reserve l'emplacement NN ;
  * un fichier multi-banques occupe des emplacements consecutifs ;
  * emplacement sans fichier -> banque vide (kBankLoaded[i] == false).

Formats acceptes :
  * k x 4104 octets : dumps DX7 "32 voix" (F0 43 0n 09 20 00 + 4096 + checksum + F7)
  * k x 4096 octets : donnees brutes de k banques

Python 3.6+, aucune dependance externe.
"""
import argparse
import os
import re
import sys

MAX_BANKS = 12   # = kFmBankCount de src/PaletteVoice.hpp
PATCHES_PER_BANK = 32
VOICE_BYTES = 128
BANK_BYTES = PATCHES_PER_BANK * VOICE_BYTES        # 4096
SYSEX_BANK_BYTES = BANK_BYTES + 8                  # 4104
NAME_OFFSET = 118
NAME_LEN = 10
BANK_NAME_MAX = 31
SOURCE_NAME_MAX = 63
MAX_FILE_BYTES = MAX_BANKS * SYSEX_BANK_BYTES


class GenError(Exception):
    """Erreur bloquante (conflit d'emplacements, etc.)."""


def natural_key(text):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r'(\d+)', text)]


def dx7_checksum(data):
    return (-sum(data)) & 0x7F


def parse_syx(raw, filename, warnings):
    """Retourne la liste des banques (bytes de 4096 octets) contenues dans raw.

    Leve ValueError si le fichier est inutilisable.
    """
    n = len(raw)
    if n == 0:
        raise ValueError("fichier vide")
    if n > MAX_FILE_BYTES:
        raise ValueError("fichier trop gros (%d octets)" % n)

    banks = []
    if raw[0] == 0xF0:
        if n % SYSEX_BANK_BYTES != 0:
            raise ValueError("taille %d : pas un multiple de %d" % (n, SYSEX_BANK_BYTES))
        for k in range(n // SYSEX_BANK_BYTES):
            chunk = raw[k * SYSEX_BANK_BYTES:(k + 1) * SYSEX_BANK_BYTES]
            ok = (chunk[0] == 0xF0 and chunk[1] == 0x43 and (chunk[2] & 0xF0) == 0x00
                  and chunk[3] == 0x09 and chunk[4] == 0x20 and chunk[5] == 0x00
                  and chunk[-1] == 0xF7)
            if not ok:
                raise ValueError("en-tete/terminateur SysEx DX7 invalide (bloc %d)" % (k + 1))
            data = chunk[6:6 + BANK_BYTES]
            if chunk[6 + BANK_BYTES] != dx7_checksum(data):
                warnings.append("%s : checksum incorrect (bloc %d), banque chargee quand meme"
                                % (filename, k + 1))
            banks.append(bytes(data))
    else:
        if n % BANK_BYTES != 0:
            raise ValueError("taille %d : ni SysEx DX7 ni multiple de %d" % (n, BANK_BYTES))
        for k in range(n // BANK_BYTES):
            banks.append(bytes(raw[k * BANK_BYTES:(k + 1) * BANK_BYTES]))

    for k, data in enumerate(banks):
        if any(b > 0x7F for b in data):
            raise ValueError("octet de donnees > 0x7F dans la banque %d" % (k + 1))
    return banks


def patch_names(bank):
    """32 noms de 10 caracteres max (octets 118..127 de chaque voix de 128 octets)."""
    names = []
    for i in range(PATCHES_PER_BANK):
        raw = bank[i * VOICE_BYTES + NAME_OFFSET:i * VOICE_BYTES + NAME_OFFSET + NAME_LEN]
        text = ''.join(chr(c) if 32 <= c <= 126 else ' ' for c in raw)
        names.append(text.rstrip())
    return names


def sanitize_text(text):
    return ''.join(c if 32 <= ord(c) <= 126 else '_' for c in text)


def c_string(text):
    """Litteral C++ sur : echappe \\ " et ? (evite les trigraphes sous -std=c++11)."""
    out = []
    for c in text:
        if c in '\\"?':
            out.append('\\' + c)
        else:
            out.append(c)
    return '"' + ''.join(out) + '"'


PIN_RE = re.compile(r'^(\d{1,2})_(.+)$')


def collect(syx_dir, warnings):
    """Lit les fichiers : [(nom_fichier, slot_epingle|None, nom_affiche, [banques])]."""
    if not os.path.isdir(syx_dir):
        raise GenError("repertoire introuvable : %s" % syx_dir)
    entries = []
    for fname in sorted(os.listdir(syx_dir), key=natural_key):
        full = os.path.join(syx_dir, fname)
        if not os.path.isfile(full) or not fname.lower().endswith('.syx'):
            continue
        with open(full, 'rb') as f:
            raw = f.read()
        try:
            banks = parse_syx(raw, fname, warnings)
        except ValueError as exc:
            warnings.append("%s : ignore (%s)" % (fname, exc))
            continue
        stem = fname[:-4]
        pinned = None
        m = PIN_RE.match(stem)
        if m:
            slot = int(m.group(1))
            if 1 <= slot <= MAX_BANKS:
                pinned = slot
                stem = m.group(2)
            else:
                warnings.append("%s : prefixe %02d hors 1..%d, traite comme non epingle"
                                % (fname, slot, MAX_BANKS))
        entries.append((fname, pinned, sanitize_text(stem), banks))
    return entries


def assign(entries, warnings):
    """Retourne slots[MAX_BANKS] = None | (fichier, nom_banque, bytes)."""
    slots = [None] * MAX_BANKS

    def label(display, idx, count):
        if count == 1:
            return display[:BANK_NAME_MAX]
        suffix = " (%d/%d)" % (idx + 1, count)
        return display[:BANK_NAME_MAX - len(suffix)] + suffix

    pinned_entries = sorted([e for e in entries if e[1] is not None],
                            key=lambda e: (e[1], natural_key(e[0])))
    for fname, pinned, display, banks in pinned_entries:
        start = pinned - 1
        if start + len(banks) > MAX_BANKS:
            raise GenError("%s : %d banque(s) a partir de l'emplacement %d depassent %d"
                           % (fname, len(banks), pinned, MAX_BANKS))
        for k, bank in enumerate(banks):
            if slots[start + k] is not None:
                raise GenError("%s : conflit sur l'emplacement %d (deja pris par %s)"
                               % (fname, start + k + 1, slots[start + k][0]))
            slots[start + k] = (fname, label(display, k, len(banks)), bank)

    for fname, pinned, display, banks in [e for e in entries if e[1] is None]:
        need = len(banks)
        start = None
        for s in range(0, MAX_BANKS - need + 1):
            if all(slots[s + k] is None for k in range(need)):
                start = s
                break
        if start is None:
            warnings.append("%s : pas assez d'emplacements libres, ignore" % fname)
            continue
        for k, bank in enumerate(banks):
            slots[start + k] = (fname, label(display, k, need), bank)
    return slots


def emit_hpp():
    return '''// FICHIER GENERE par scripts/generate_syx_banks.py - NE PAS MODIFIER.
#ifndef FM6_GENERATED_SYX_BANKS_HPP_
#define FM6_GENERATED_SYX_BANKS_HPP_

#include <stdint.h>

namespace fm6banks {

const int kMaxBanks = %d;
const int kPatchesPerBank = %d;
const int kBankBytes = %d;
const int kPatchNameBytes = %d;      // 10 caracteres + '\\0'
const int kBankNameBytes = %d;
const int kSourceNameBytes = %d;

extern const int kLoadedBankCount;                       // nombre d'emplacements non vides
extern const bool kBankLoaded[kMaxBanks];
extern const char kBankNames[kMaxBanks][kBankNameBytes];
extern const char kBankSources[kMaxBanks][kSourceNameBytes];   // fichier d'origine
extern const char kPatchNames[kMaxBanks][kPatchesPerBank][kPatchNameBytes];
extern const uint8_t kBankData[kMaxBanks][kBankBytes];   // 32 voix DX7 packees par banque

}  // namespace fm6banks

#endif  // FM6_GENERATED_SYX_BANKS_HPP_
''' % (MAX_BANKS, PATCHES_PER_BANK, BANK_BYTES, NAME_LEN + 1, BANK_NAME_MAX + 1,
       SOURCE_NAME_MAX + 1)


def emit_cpp(slots):
    L = []
    L.append('// FICHIER GENERE par scripts/generate_syx_banks.py - NE PAS MODIFIER.')
    L.append('#include "generated_syx_banks.hpp"')
    L.append('')
    L.append('namespace fm6banks {')
    L.append('')
    L.append('const int kLoadedBankCount = %d;' % sum(1 for s in slots if s))
    L.append('')
    L.append('const bool kBankLoaded[kMaxBanks] = {%s};'
             % ', '.join('true' if s else 'false' for s in slots))
    L.append('')
    L.append('const char kBankNames[kMaxBanks][kBankNameBytes] = {')
    for s in slots:
        L.append('  %s,' % c_string(s[1] if s else '(empty)'))
    L.append('};')
    L.append('')
    L.append('const char kBankSources[kMaxBanks][kSourceNameBytes] = {')
    for s in slots:
        L.append('  %s,' % c_string(s[0][:SOURCE_NAME_MAX] if s else ''))
    L.append('};')
    L.append('')
    L.append('const char kPatchNames[kMaxBanks][kPatchesPerBank][kPatchNameBytes] = {')
    for s in slots:
        names = patch_names(s[2]) if s else [''] * PATCHES_PER_BANK
        L.append('  {')
        for nm in names:
            L.append('    %s,' % c_string(nm))
        L.append('  },')
    L.append('};')
    L.append('')
    L.append('const uint8_t kBankData[kMaxBanks][kBankBytes] = {')
    for i, s in enumerate(slots):
        data = s[2] if s else bytes(BANK_BYTES)
        L.append('  {  // banque %d : %s' % (i + 1, c_comment(s[1] if s else '(empty)')))
        for off in range(0, BANK_BYTES, 16):
            L.append('    ' + ', '.join('0x%02X' % b for b in data[off:off + 16]) + ',')
        L.append('  },')
    L.append('};')
    L.append('')
    L.append('}  // namespace fm6banks')
    L.append('')
    return '\n'.join(L)


def c_comment(text):
    # un commentaire // finissant par '\' continuerait sur la ligne suivante
    return text.replace('\\', '/')


def write_if_changed(path, content):
    if os.path.isfile(path):
        with open(path, 'r', encoding='utf-8') as f:
            if f.read() == content:
                return False
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(content)
    return True


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--syx-dir', default='syx')
    ap.add_argument('--out-dir', default='build/generated')
    ap.add_argument('--strict', action='store_true',
                    help="traite les avertissements (fichier ignore, checksum) comme des erreurs")
    args = ap.parse_args(argv)

    warnings = []
    try:
        entries = collect(args.syx_dir, warnings)
        slots = assign(entries, warnings)
    except GenError as exc:
        print("ERREUR : %s" % exc, file=sys.stderr)
        return 1

    for w in warnings:
        print("AVERTISSEMENT : %s" % w, file=sys.stderr)
    if args.strict and warnings:
        return 1
    if not any(slots):
        print("AVERTISSEMENT : aucune banque trouvee dans %s (toutes les banques seront vides)"
              % args.syx_dir, file=sys.stderr)

    os.makedirs(args.out_dir, exist_ok=True)
    changed = write_if_changed(os.path.join(args.out_dir, 'generated_syx_banks.hpp'), emit_hpp())
    changed |= write_if_changed(os.path.join(args.out_dir, 'generated_syx_banks.cpp'),
                                emit_cpp(slots))

    for i, s in enumerate(slots):
        print("  banque %2d : %s" % (i + 1, "%s  <- %s" % (s[1], s[0]) if s else "(vide)"))
    print("%d/%d banque(s) ; fichiers %s" % (sum(1 for s in slots if s), MAX_BANKS,
                                              "regeneres" if changed else "inchanges"))
    return 0


if __name__ == '__main__':
    sys.exit(main())
