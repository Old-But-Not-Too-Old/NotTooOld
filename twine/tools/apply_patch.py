#!/usr/bin/env python3
"""Applique un patch unifie (-p1) dans un dossier. Remplace `patch` s'il est absent.
Usage : apply_patch.py <dossier> <fichier.patch>
Echoue (code 1) si le contexte ne correspond pas exactement. Python 3.6+."""
import os
import re
import sys

HUNK = re.compile(r'^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@')


def parse(text):
    files, cur = [], None
    lines = text.split('\n')
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.startswith('--- ') and i + 1 < len(lines) and lines[i + 1].startswith('+++ '):
            name = lines[i + 1][4:].split('\t')[0].strip()
            name = name.split('/', 1)[1] if '/' in name else name   # -p1
            cur = {'name': name, 'hunks': []}
            files.append(cur)
            i += 2
            continue
        m = HUNK.match(l)
        if m and cur is not None:
            old_n = int(m.group(2)) if m.group(2) is not None else 1
            new_n = int(m.group(4)) if m.group(4) is not None else 1
            h = {'start': int(m.group(1)), 'lines': []}
            i += 1
            o = n = 0
            while i < len(lines) and (o < old_n or n < new_n):
                t = lines[i]
                if t.startswith('\\'):
                    i += 1
                    continue
                tag, body = (t[:1] or ' '), t[1:]
                if tag == '-':
                    o += 1
                elif tag == '+':
                    n += 1
                else:
                    o += 1
                    n += 1
                    tag = ' '
                h['lines'].append((tag, body))
                i += 1
            cur['hunks'].append(h)
            continue
        i += 1
    return files


def apply(root, patch_path):
    with open(patch_path, encoding='utf-8', newline='') as f:
        files = parse(f.read().replace('\r\n', '\n'))
    if not files:
        raise SystemExit('patch vide ou illisible : %s' % patch_path)
    for fp in files:
        path = os.path.join(root, fp['name'])
        with open(path, encoding='utf-8', newline='') as f:
            raw = f.read()
        crlf = '\r\n' in raw
        src = raw.replace('\r\n', '\n').split('\n')
        out, pos = [], 0
        for h in fp['hunks']:
            old = [b for t, b in h['lines'] if t in ' -']
            new = [b for t, b in h['lines'] if t in ' +']
            want = h['start'] - 1
            found = None
            for delta in sorted(range(-60, 61), key=abs):   # tolere un decalage de lignes
                s = want + delta
                if s >= pos and s >= 0 and src[s:s + len(old)] == old:
                    found = s
                    break
            if found is None:
                raise SystemExit('ECHEC : %s, hunk @@ -%d : contexte introuvable (version de plaits differente ?)'
                                 % (fp['name'], h['start']))
            out.extend(src[pos:found])
            out.extend(new)
            pos = found + len(old)
        out.extend(src[pos:])
        text = '\n'.join(out)
        if crlf:
            text = text.replace('\n', '\r\n')
        with open(path, 'w', encoding='utf-8', newline='') as f:
            f.write(text)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    apply(sys.argv[1], sys.argv[2])
