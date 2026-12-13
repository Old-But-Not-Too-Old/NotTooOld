#!/usr/bin/env python3
"""Compose une banque DX7 (32 voix, .syx de 4104 octets) a partir de banques existantes.

Usage :
  python3 compose_bank.py list  <fichier.syx|dossier> [...] [--find TEXTE]
  python3 compose_bank.py build <recette.txt> -o <sortie.syx> [--src DOSSIER]

list   affiche les sons (numero + nom) de chaque banque ; --find filtre sur le nom.
build  lit une recette : une ligne par son, dans l'ordre de la banque produite (32 max) :

    # commentaire
    DX01.syx 5                 # 5e son de DX01.syx (numerotation 1..32)
    DX02.syx "E.PIANO 1"       # son designe par son nom (casse et espaces multiples ignores)
    VARIOUS03.syx 12 = MYBASS  # renomme le son (10 caracteres max)
    big_multi.syx 40           # fichier multi-banques : 33..64 = 2e banque, etc.

  Chemins relatifs : au dossier --src s'il est donne, sinon au dossier de la recette.
  Moins de 32 lignes : les emplacements restants recoivent "INIT VOICE".

Formats lus : k x 4104 octets (dump DX7 32 voix) ou k x 4096 octets (donnees brutes).
Le fichier produit est un dump DX7 standard (lisible par Twine, Dexed, un DX7...).
Python 3.6+, aucune dependance externe.
"""
import argparse
import os
import re
import shlex
import sys

VOICE = 128
BANK = 32 * VOICE           # 4096
SYX_BANK = BANK + 8         # 4104
NAME_OFF, NAME_LEN = 118, 10


def checksum(data):
    return (-sum(data)) & 0x7F


def init_voice():
    """Voix "INIT VOICE" du DX7, format packed 128 octets."""
    v = bytearray()
    for op in range(6):  # stocke OP6 en premier : OP1 = dernier
        v += bytes([99, 99, 99, 99, 99, 99, 99, 0,  # EG rates / levels
                    39, 0, 0, 0,                    # break point C3, depths, curves
                    7 << 3,                         # rate scaling 0, detune 7 (centre)
                    0,                              # AMS, velocity
                    99 if op == 5 else 0,           # output level
                    1 << 1,                         # ratio, coarse 1
                    0])                             # fine
    v += bytes([99, 99, 99, 99, 50, 50, 50, 50])    # pitch EG
    v += bytes([0, 1 << 3, 35, 0, 0, 0, 1 | (3 << 4), 24])
    v += b"INIT VOICE"
    assert len(v) == VOICE
    return bytes(v)


def read_voices(path):
    """Liste des voix (bytes de 128) contenues dans un .syx (une ou plusieurs banques)."""
    with open(path, 'rb') as f:
        raw = f.read()
    n = len(raw)
    banks = []
    if n and raw[0] == 0xF0:
        if n % SYX_BANK:
            raise ValueError("taille %d : pas un multiple de %d" % (n, SYX_BANK))
        for k in range(n // SYX_BANK):
            c = raw[k * SYX_BANK:(k + 1) * SYX_BANK]
            if not (c[1] == 0x43 and (c[2] & 0xF0) == 0 and c[3] == 0x09 and c[4] == 0x20
                    and c[5] == 0x00 and c[-1] == 0xF7):
                raise ValueError("en-tete SysEx DX7 32 voix invalide (bloc %d)" % (k + 1))
            data = c[6:6 + BANK]
            if c[6 + BANK] != checksum(data):
                print("attention : %s, checksum incorrect (bloc %d)" % (path, k + 1), file=sys.stderr)
            banks.append(data)
    else:
        if n == 0 or n % BANK:
            raise ValueError("taille %d : ni SysEx DX7 ni multiple de %d" % (n, BANK))
        banks = [raw[k * BANK:(k + 1) * BANK] for k in range(n // BANK)]
    voices = [bytes(b[i * VOICE:(i + 1) * VOICE]) for b in banks for i in range(32)]
    if any(x > 0x7F for v in voices for x in v):
        raise ValueError("octet > 0x7F : ce n'est pas une banque DX7 32 voix")
    return voices


def voice_name(v):
    return ''.join(chr(c) if 32 <= c <= 126 else ' ' for c in v[NAME_OFF:NAME_OFF + NAME_LEN]).rstrip()


def with_name(v, name):
    name = name[:NAME_LEN]
    if any(not 32 <= ord(c) <= 126 for c in name):
        raise ValueError("nom %r : caracteres ASCII imprimables uniquement" % name)
    return v[:NAME_OFF] + name.ljust(NAME_LEN).encode('ascii')


def syx_files(args):
    for a in args:
        if os.path.isdir(a):
            for f in sorted(os.listdir(a), key=str.lower):
                if f.lower().endswith('.syx'):
                    yield os.path.join(a, f)
        else:
            yield a


def cmd_list(a):
    needle = a.find.lower() if a.find else None
    for path in syx_files(a.paths):
        try:
            voices = read_voices(path)
        except (OSError, ValueError) as e:
            print("%s : ignore (%s)" % (path, e), file=sys.stderr)
            continue
        rows = [(i + 1, voice_name(v)) for i, v in enumerate(voices)
                if needle is None or needle in voice_name(v).lower()]
        if not rows:
            continue
        print("== %s (%d sons)" % (os.path.basename(path), len(voices)))
        if needle is None:  # 4 colonnes
            for r in range(0, len(rows), 4):
                print("  " + "".join("%3d %-12s" % x for x in rows[r:r + 4]))
        else:
            for x in rows:
                print("  %3d %s" % x)


LINE_RE = re.compile(r'^(.*?)\s*(?:=\s*(.*))?$')


def cmd_build(a):
    base = a.src or os.path.dirname(os.path.abspath(a.recipe))
    cache = {}
    out = []
    errors = 0
    with open(a.recipe, encoding='utf-8') as f:
        lines = f.readlines()
    for ln, line in enumerate(lines, 1):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        try:
            body, newname = LINE_RE.match(line).groups()
            parts = shlex.split(body, posix=True)
            if len(parts) != 2:
                raise ValueError("attendu : <fichier.syx> <numero|\"nom\"> [= NOUVEAU_NOM]")
            fname, sel = parts
            path = fname if os.path.isabs(fname) else os.path.join(base, fname)
            if path not in cache:
                cache[path] = read_voices(path)
            voices = cache[path]
            if sel.isdigit():
                idx = int(sel)
                if not 1 <= idx <= len(voices):
                    raise ValueError("son %d hors 1..%d" % (idx, len(voices)))
                v = voices[idx - 1]
            else:
                key = ' '.join(sel.split()).lower()  # espaces multiples ignores
                hits = [v for v in voices if ' '.join(voice_name(v).split()).lower() == key]
                if not hits:
                    raise ValueError("aucun son nomme %r dans %s" % (sel, fname))
                if len(hits) > 1:
                    print("ligne %d : %d sons nommes %r, le premier est pris" % (ln, len(hits), sel),
                          file=sys.stderr)
                v = hits[0]
            if newname:
                v = with_name(v, newname.strip().strip('"'))
            out.append(v)
        except (OSError, ValueError) as e:
            print("ligne %d : %s" % (ln, e), file=sys.stderr)
            errors += 1
    if errors:
        sys.exit("%d erreur(s), rien n'a ete ecrit" % errors)
    if len(out) > 32:
        sys.exit("%d sons dans la recette : 32 maximum" % len(out))
    if len(out) < 32:
        print("%d sons : emplacements %d..32 remplis avec INIT VOICE" % (len(out), len(out) + 1),
              file=sys.stderr)
        out += [init_voice()] * (32 - len(out))
    data = b''.join(out)
    with open(a.output, 'wb') as f:
        f.write(bytes([0xF0, 0x43, 0x00, 0x09, 0x20, 0x00]) + data + bytes([checksum(data), 0xF7]))
    print("ecrit %s :" % a.output)
    for r in range(0, 32, 4):
        print("  " + "".join("%3d %-12s" % (i + 1, voice_name(out[i])) for i in range(r, r + 4)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd')
    p = sub.add_parser('list', help='lister les sons')
    p.add_argument('paths', nargs='+')
    p.add_argument('--find', help='filtrer sur une partie du nom')
    p = sub.add_parser('build', help='assembler une banque depuis une recette')
    p.add_argument('recipe')
    p.add_argument('-o', '--output', required=True)
    p.add_argument('--src', help='dossier des .syx sources (defaut : celui de la recette)')
    a = ap.parse_args()
    if a.cmd == 'list':
        cmd_list(a)
    elif a.cmd == 'build':
        cmd_build(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
