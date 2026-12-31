#!/usr/bin/env python3
"""Génère tout ce qui dépend de la liste des modules, à partir de modules.json.

    python3 scripts/modules.py [release|dev]      (défaut : release)

Variante (plugin) :
    release -> plugin NotTooOld     : modules au statut "release"
    dev     -> plugin NotTooOld_dev : modules au statut "dev" (un module n'est que dans un plugin)

Fichiers écrits pour la variante choisie :
    plugin.json, plugin-mm.json   manifestes Rack et MetaModule
    src/modules_gen.hpp           liste des modèles enregistrés (plugin.cpp / plugin.hpp)
    modules.mk, modules.cmake     sources à compiler (Makefile / CMakeLists.txt)
    presets/<slug>/*.vcvm         presets d'usine des modules de la variante, copiés depuis
                                  presets_src/ avec le slug et la version du plugin (hors Git)

Fichiers du site (identiques pour les deux variantes) :
    mkdocs.yml                    sections nav et draft_docs (entre les marqueurs)
    docs/index.md, index.en.md    tableaux des modules (entre les marqueurs)

L'état enregistré dans Git est celui de la variante release : build.sh dev
regénère la variante dev le temps du build puis revient à release.
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def path(*p):
    return os.path.join(ROOT, *p)


def write(rel, text):
    """Écrit seulement si le contenu change (évite de recompiler pour rien)."""
    p = path(rel)
    old = None
    if os.path.exists(p):
        with open(p, encoding="utf-8", newline="") as f:
            old = f.read()
    if old != text:
        with open(p, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        print("  écrit :", rel)


def replace_block(rel, start, end, body):
    with open(path(rel), encoding="utf-8") as f:
        text = f.read()
    i = text.find(start)
    j = text.find(end, i + len(start)) if i >= 0 else -1
    if i < 0 or j < i:
        sys.exit("marqueurs %r / %r introuvables dans %s" % (start, end, rel))
    write(rel, text[: i + len(start)] + "\n" + body + text[j:])


def dump_json(obj):
    return json.dumps(obj, indent=2, ensure_ascii=False) + "\n"


def model_var(m):
    return m.get("model", "model" + m["slug"])


def title(m):
    return m.get("title", m["name"])


# --------------------------------------------------------------------------- plugin

def gen_plugin(cfg, variant, mods):
    v = cfg["variants"][variant]
    slug = v["slug"]
    site = cfg["site"]

    pj = {
        "slug": slug,
        "name": slug,
        "version": cfg["version"],
        "license": cfg["license"],
        "brand": slug,
        "author": cfg["author"],
        "authorEmail": "",
        "authorUrl": "",
        "pluginUrl": cfg["repo"],
        "manualUrl": site,
        "sourceUrl": cfg["repo"],
        "donateUrl": "",
        "changelogUrl": "",
        "modules": [],
    }
    for m in mods:
        e = {"slug": m["slug"], "name": m["name"], "description": m["description"], "tags": m["tags"]}
        if m.get("keywords"):  # recherche de Rack et de la VCV Library, non affichés
            e["keywords"] = m["keywords"]
        # Seuls les guides des modules publiés sont en ligne.
        if m["doc"].get("guide") and m["status"] == "release":
            e["manualUrl"] = site + m["slug"] + "/"
        pj["modules"].append(e)
    write("plugin.json", dump_json(pj))

    mm = {
        "MetaModuleBrandName": slug,
        "MetaModuleBrandSlug": slug,
        "MetaModuleBrandDisplayName": slug,
        "MetaModulePluginMaintainer": cfg["author"],
        "MetaModulePluginMaintainerUrl": cfg["repo"],
        "MetaModuleDescription": v["mm_description"],
        "MetaModuleIncludedModules": [],
    }
    for m in mods:
        if m.get("vcv_only"):
            continue
        e = {"slug": m["slug"], "name": m["name"], "description": m["description"], "tags": m["tags"]}
        e.update(m.get("mm", {}))
        mm["MetaModuleIncludedModules"].append(e)
    write("plugin-mm.json", dump_json(mm))

    # Modèles enregistrés : X(variable) pour tous, VCV_X pour ceux absents du MetaModule.
    lines = [
        "// Généré par scripts/modules.py depuis modules.json : ne pas éditer.",
        "// Variante : %s (plugin %s)" % (variant, slug),
        "#pragma once",
        "#define NTO_PLUGIN_VARIANT \"%s\"" % variant,
        "#define NTO_MODELS(X, VCV_X) \\",
    ]
    for m in mods:
        lines.append("\t%s(%s) \\" % ("VCV_X" if m.get("vcv_only") else "X", model_var(m)))
    lines.append("\t/* fin */")
    write("src/modules_gen.hpp", "\n".join(lines) + "\n")

    def sources(only_mm):
        out = ["src/plugin.cpp"]
        for m in mods:
            if only_mm and m.get("vcv_only"):
                continue
            for s in m["sources"]:
                if s not in out:
                    out.append(s)
        return out

    # Ressources propres aux modules absents de la variante : non livrées.
    def owned(ms):
        out = set()
        for m in ms:
            for g in m.get("res", ["res/%s.*" % m["slug"]]):
                out.update(os.path.relpath(f, ROOT).replace(os.sep, "/") for f in glob.glob(path(g)))
        return out
    others = [m for m in cfg["modules"] if m not in mods]
    excl = sorted(owned(others) - owned(mods))
    excl_mm = sorted(owned(others + [m for m in mods if m.get("vcv_only")]) - owned([m for m in mods if not m.get("vcv_only")]))

    twine = any(m.get("twine") for m in mods)
    mk = ["# Généré par scripts/modules.py depuis modules.json : ne pas éditer.",
          "NTO_VARIANT := " + variant,
          "NTO_WITH_TWINE := " + ("1" if twine else "0"),
          "SOURCES += \\"]
    mk += ["\t%s \\" % s for s in sources(False)]
    mk += ["", "NTO_RES_EXCLUDE := \\"] + ["\t%s \\" % f for f in excl]
    mk.append("")
    write("modules.mk", "\n".join(mk) + "\n")

    twine_mm = any(m.get("twine") and not m.get("vcv_only") for m in mods)
    cm = ["# Généré par scripts/modules.py depuis modules.json : ne pas éditer.",
          "set(NTO_VARIANT %s)" % variant,
          "set(NTO_SLUG %s)" % slug,
          "set(NTO_VERSION %s)" % cfg["version"],
          "set(NTO_WITH_TWINE %s)" % ("ON" if twine_mm else "OFF"),
          "set(NTO_SOURCES"]
    cm += ["    %s" % s for s in sources(True)]
    cm.append(")")
    cm.append("set(NTO_RES_EXCLUDE")
    cm += ["    %s" % f for f in excl_mm]
    cm.append(")")
    write("modules.cmake", "\n".join(cm) + "\n")


def gen_presets(cfg, variant, mods):
    """presets_src/<slug>/*.vcvm -> presets/<slug>/ (dossier livré par Rack et le MetaModule).

    Rack refuse un preset dont le champ "plugin" n'est pas celui du plugin chargé : il est réécrit
    ici, donc un preset enregistré dans Rack (NotTooOld_dev) se copie tel quel dans presets_src/.
    """
    slug = cfg["variants"][variant]["slug"]
    wanted = set()
    for m in mods:
        for src in sorted(glob.glob(path("presets_src", m["slug"], "*.vcvm"))):
            with open(src, encoding="utf-8") as f:
                p = json.load(f)
            if p.get("model") != m["slug"]:
                sys.exit("preset d'un autre module : " + src)
            p["plugin"] = slug
            p["version"] = cfg["version"]
            rel = "presets/%s/%s" % (m["slug"], os.path.basename(src))
            os.makedirs(path("presets", m["slug"]), exist_ok=True)
            write(rel, dump_json(p))
            wanted.add(os.path.normcase(path(rel)))
    for f in glob.glob(path("presets", "*", "*.vcvm")):  # restes d'une autre variante
        if os.path.normcase(f) not in wanted:
            os.remove(f)
    for d in glob.glob(path("presets", "*")):
        if os.path.isdir(d) and not os.listdir(d):
            os.rmdir(d)


# --------------------------------------------------------------------------- site

INDEX_HEAD = {
    "fr": "| | Module | Description | Largeur |\n|---|---|---|---|",
    "en": "| | Module | Description | Width |\n|---|---|---|---|",
}


def gen_docs(cfg):
    mods = cfg["modules"]
    pages = cfg.get("pages", [])
    cats = cfg["categories"]
    released = [m for m in mods if m["status"] == "release"]
    released_pages = [p for p in pages if p["status"] == "release"]

    # Navigation : guides des modules publiés, par catégorie.
    nav = ["nav:", "  - Accueil: index.md"]
    for c in cats:
        items = [(title(m), m["slug"]) for m in released if m["doc"]["category"] == c["id"] and m["doc"].get("guide")]
        items += [(p["title"], p["page"]) for p in released_pages if p["category"] == c["id"]]
        if items:
            nav.append("  - %s:" % c["fr"])
            nav += ["      - %s: %s.md" % (t, s) for t, s in items]
    replace_block("mkdocs.yml", "# >>> nav (généré)", "# <<< nav", "\n".join(nav) + "\n")

    trans = ["          nav_translations:", "            Accueil: Home"]
    trans += ["            %s: %s" % (c["fr"], c["en"]) for c in cats]
    replace_block("mkdocs.yml", "# >>> nav_translations (généré)", "          # <<< nav_translations",
                  "\n".join(trans) + "\n")

    # Brouillons : guides et images des modules en développement (visibles avec
    # `mkdocs serve`, absents du site publié).
    drafts = []
    all_slugs = [m["slug"] for m in mods]
    for m in mods:
        if m["status"] != "release":
            if m["doc"].get("guide"):
                drafts += ["%s.md" % m["slug"], "%s.en.md" % m["slug"]]
            # toutes les images <Slug>_* du module (capture, illustrations du guide), sauf celles
            # d'un autre module dont le slug prolonge celui-ci (OctoLooper / OctoLooper_ST)
            longer = [s for s in all_slugs if s != m["slug"] and s.startswith(m["slug"] + "_")]
            drafts += sorted("img/" + f for f in os.listdir(path("docs", "img"))
                             if f.startswith(m["slug"] + "_")
                             and not any(f.startswith(s + "_") for s in longer))
    for p in pages:
        if p["status"] != "release":
            drafts += ["%s.md" % p["page"], "%s.en.md" % p["page"]]
            drafts += sorted("img/" + f for f in os.listdir(path("docs", "img")) if f.startswith(p["page"] + "_"))
    replace_block("mkdocs.yml", "# >>> draft_docs (généré)", "# <<< draft_docs",
                  "draft_docs: |\n" + "".join("  %s\n" % d for d in drafts))

    # Pages d'accueil.
    for lang, rel in (("fr", "docs/index.md"), ("en", "docs/index.en.md")):
        out = []
        for c in cats:
            ms = [m for m in released if m["doc"]["category"] == c["id"]]
            ps = [p for p in released_pages if p["category"] == c["id"]]
            if not ms and not ps:
                continue
            out += ["## " + c[lang], ""]
            if ms:
                out.append(INDEX_HEAD[lang])
                for m in ms:
                    d = m["doc"]
                    img = '<img src="img/%s_panel.png" alt="%s" height="90">' % (m["slug"], title(m))
                    name = "[**%s**](%s.md)" % (title(m), m["slug"]) if d.get("guide") else "**%s**" % title(m)
                    out.append("| %s | %s | %s | %d HP |" % (img, name, d[lang], d["hp"]))
                out.append("")
            for p in ps:
                sep = " :" if lang == "fr" else ":"
                out.append("- [**%s**](%s.md)%s %s" % (p["title"], p["page"], sep, p[lang]))
            if ps:
                out.append("")
        replace_block(rel, "<!-- modules (généré) -->", "<!-- /modules -->", "\n".join(out))


def main():
    variant = sys.argv[1] if len(sys.argv) > 1 else "release"
    with open(path("modules.json"), encoding="utf-8") as f:
        cfg = json.load(f)
    if variant not in cfg["variants"]:
        sys.exit("variante inconnue : %s (release ou dev)" % variant)
    if not re.fullmatch(r"\d+\.\d+\.\d+", cfg["version"]):
        sys.exit("version invalide : %s" % cfg["version"])
    seen = set()
    for m in cfg["modules"]:
        if m["slug"] in seen:
            sys.exit("slug en double : " + m["slug"])
        seen.add(m["slug"])
        if m["status"] not in ("release", "dev"):
            sys.exit("statut inconnu pour %s : %s" % (m["slug"], m["status"]))
        for s in m["sources"]:
            if not os.path.exists(path(s)):
                sys.exit("source introuvable pour %s : %s" % (m["slug"], s))
        if m["doc"].get("guide") and not os.path.exists(path("docs", m["slug"] + ".md")):
            sys.exit("guide introuvable : docs/%s.md" % m["slug"])

    mods = [m for m in cfg["modules"] if m["status"] == variant]
    print("Variante %s : %d modules" % (variant, len(mods)))
    gen_plugin(cfg, variant, mods)
    gen_presets(cfg, variant, mods)
    gen_docs(cfg)


if __name__ == "__main__":
    main()
