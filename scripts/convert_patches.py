#!/usr/bin/env python3
"""Passe les modules publiés d'un patch de NotTooOld_dev à NotTooOld.

    python3 scripts/convert_patches.py <fichier ou dossier>...            liste ce qui changerait
    python3 scripts/convert_patches.py --write <fichier ou dossier>...    convertit

À lancer après la publication d'un module : NotTooOld_dev ne le contient plus. Les modules encore en
dev ne changent pas. Fichiers : .vcv, .vcvs, .vcvm (Rack) et .yml (MetaModule). L'original est gardé à
côté, avec l'extension .bak. Python 3.14 (MSYS2) : compression.zstd.
"""
import io
import json
import os
import re
import shutil
import sys
import tarfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEV, REL = "NotTooOld_dev", "NotTooOld"


def released():
    with open(os.path.join(ROOT, "modules.json"), encoding="utf-8") as f:
        return {m["slug"] for m in json.load(f)["modules"] if m["status"] == "release"}


def change_json(data, slugs):
    """Patch, sélection ou preset : (nouveau JSON, modules changés)"""
    d = json.loads(data)
    done = []
    for m in d.get("modules", [d]):
        if m.get("plugin") == DEV and m.get("model") in slugs:
            m["plugin"] = REL
            done.append(m["model"])
    return json.dumps(d, indent=1, ensure_ascii=False).encode("utf-8"), done


def change_file(p, slugs):
    with open(p, "rb") as f:
        data = f.read()
    if p.endswith(".yml"):
        done = []

        def sub(m):
            if m.group(1) not in slugs:
                return m.group(0)
            done.append(m.group(1))
            return REL + ":" + m.group(1)
        text = re.sub(DEV + r":(\w+)", sub, data.decode("utf-8"))
        return text.encode("utf-8"), done
    if data[:4] != b"\x28\xb5\x2f\xfd":
        return change_json(data, slugs)
    from compression import zstd    # .vcv : archive tar compressée (patch.json et données des modules)
    out, done = io.BytesIO(), []
    with tarfile.open(fileobj=io.BytesIO(zstd.decompress(data))) as src, tarfile.open(fileobj=out, mode="w", format=src.format) as dst:
        for t in src:
            body = src.extractfile(t).read() if t.isfile() else None
            if t.isfile() and os.path.basename(t.name) == "patch.json":
                body, done = change_json(body, slugs)
                t.size = len(body)
            dst.addfile(t, io.BytesIO(body) if body is not None else None)
    return zstd.compress(out.getvalue()), done


def main():
    args = [a for a in sys.argv[1:] if a != "--write"]
    write = "--write" in sys.argv
    if not args:
        sys.exit(__doc__)
    slugs, files = released(), []
    for a in args:
        if os.path.isdir(a):
            for d, _, names in os.walk(a):
                files += [os.path.join(d, n) for n in names if n.endswith((".vcv", ".vcvs", ".vcvm", ".yml"))]
        else:
            files.append(a)
    for p in sorted(files):
        try:
            data, done = change_file(p, slugs)
        except Exception as e:
            print("illisible, ignoré : %s (%s)" % (p, e))
            continue
        if not done:
            continue
        print("%s : %s" % (p, ", ".join(sorted(set(done)))))
        if write:
            if os.path.exists(p + ".bak"):
                print("  ignoré : %s.bak existe déjà" % p)
                continue
            shutil.copy2(p, p + ".bak")
            with open(p, "wb") as f:
                f.write(data)


if __name__ == "__main__":
    main()
