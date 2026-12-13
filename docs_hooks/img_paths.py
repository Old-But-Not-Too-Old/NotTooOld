"""Hook MkDocs : corrige les <img src="img/..."> écrits en HTML brut dans les guides.

MkDocs réécrit les chemins des images Markdown, pas ceux du HTML brut. Or chaque
page est servie dans son propre dossier (Duet.md → /Duet/, Duet.en.md → /en/Duet/),
si bien que "img/x.png", juste sur GitHub, ne l'est plus sur le site. On le remplace
par un chemin relatif vers le dossier img/ de la racine du site.
"""
import re

_SRC = re.compile(r'(<img\b[^>]*?\bsrc=")img/')


def on_page_content(html, page, config, files):
    depth = page.url.count("/")          # "" → 0, "Duet/" → 1, "en/Duet/" → 2
    return _SRC.sub(r"\g<1>" + "../" * depth + "img/", html)
