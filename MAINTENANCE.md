# Maintenir NotTooOld

Ce guide explique comment travailler dans le dépôt NotTooOld : compiler les deux plugins, préparer un module, le publier, mettre à jour la documentation et sortir une release.

## Sommaire

- [1. Principe](#1-principe)
- [2. Les fichiers à connaître](#2-les-fichiers-à-connaître)
- [3. Compiler](#3-compiler)
- [4. Ajouter un nouveau module](#4-ajouter-un-nouveau-module)
- [5. Publier un module (dev → release)](#5-publier-un-module-dev--release)
- [6. Sortir une release](#6-sortir-une-release)
- [7. La documentation](#7-la-documentation)
- [8. Changer de version de SDK MetaModule](#8-changer-de-version-de-sdk-metamodule)
- [9. Dépannage](#9-dépannage)

## 1. Principe

Un seul dépôt, un seul arbre de sources, et **deux plugins** construits à partir de lui :

| Plugin | Variante | Contenu | Pour qui |
|---|---|---|---|
| **NotTooOld** | `release` | les modules publiés | les utilisateurs (releases GitHub, site de doc) |
| **NotTooOld_dev** | `dev` | tous les modules, publiés ou non | toi, pour tester |

Les deux plugins s'installent côte à côte dans VCV Rack. Sur le MetaModule, ils apparaissent comme deux marques différentes.

Le statut de chaque module (`release` ou `dev`) est écrit dans **`modules.json`**. C'est le seul endroit à modifier pour changer la liste des modules : un script régénère tout le reste.

## 2. Les fichiers à connaître

**Tu modifies à la main :**

| Fichier | Rôle |
|---|---|
| `modules.json` | liste des modules : statut, nom, description, tags, sources, données du site ; version du plugin |
| `src/<Module>.cpp`, `res/<Module>.svg/.png` | le code et la façade de chaque module |
| `docs/<Module>.md` et `docs/<Module>.en.md` | le guide du module, en français et en anglais |
| `docs/img/<Module>_panel.png` | la capture de la façade (vignette de l'accueil et image du guide) |

**Fichiers générés, à ne jamais modifier à la main** (ils sont réécrits par `python3 scripts/modules.py`) :

- `plugin.json` et `plugin-mm.json` : les manifestes Rack et MetaModule ;
- `src/modules_gen.hpp` : la liste des modules enregistrés dans le plugin ;
- `modules.mk` et `modules.cmake` : les fichiers à compiler ;
- dans `mkdocs.yml`, les blocs entre `# >>> … (généré)` et `# <<< …` : menu du site et liste des brouillons ;
- dans `docs/index.md` et `docs/index.en.md`, les tableaux entre `<!-- modules (généré) -->` et `<!-- /modules -->`.

> **Règle importante :** ce qui est enregistré dans Git correspond toujours à la variante **release**. `./build.sh dev` passe temporairement en dev, puis revient tout seul en release à la fin.

## 3. Compiler

Toutes les commandes se lancent dans le terminal **MSYS2 MINGW64** (celui de VS Code), depuis le dossier du dépôt :

```
cd /c/DevModulaire/NotTooOld
```

### Les commandes

```
./build.sh release            # NotTooOld : VCV Rack + MetaModule
./build.sh dev                # NotTooOld_dev : VCV Rack + MetaModule
```

On peut préciser ce qu'on veut construire :

| Commande | Effet |
|---|---|
| `./build.sh dev rack` | seulement le plugin VCV Rack |
| `./build.sh dev install` | plugin VCV Rack + installation dans ton dossier Rack |
| `./build.sh dev mm` | seulement le plugin MetaModule |
| `./build.sh release install mm` | les deux, avec installation dans Rack |

### Où sont les fichiers produits

Tout arrive dans `dist/` :

- `NotTooOld-2.4.1-win-x64.vcvplugin` et `NotTooOld-v2.4.1.mmplugin` (release) ;
- `NotTooOld_dev-2.4.1-win-x64.vcvplugin` et `NotTooOld_dev-v2.4.1.mmplugin` (dev).

Attention : la partie VCV Rack vide `dist/` avant d'écrire son paquet. Les `.mmplugin` déjà présents sont conservés, mais le `.vcvplugin` de l'autre variante disparaît. Avant une release, lance donc `./build.sh release` en dernier.

### Tester

- **VCV Rack** : après `install`, relance Rack. Il décompresse le nouveau paquet au démarrage. Les modules de dev sont dans la marque *NotTooOld_dev* du navigateur de modules.
- **MetaModule** : copie le `.mmplugin` voulu sur la carte SD ou la clé USB, puis charge-le depuis le menu Plugins.

## 4. Ajouter un nouveau module

1. Écris `src/<Module>.cpp`, avec à la fin :
   ```cpp
   Model* model<Module> = createModel<<Module>, <Module>Widget>("<Module>");
   ```
   Le nom de la variable doit être `model` suivi du slug. Si ce n'est pas possible (slug qui commence par un chiffre, par exemple), ajoute `"model": "nomDeLaVariable"` dans l'entrée `modules.json`.
2. Place la façade dans `res/<Module>.svg` et son export PNG `res/<Module>.png` (utilisé par le MetaModule).
3. Ajoute une entrée dans la liste `"modules"` de `modules.json`, **en statut `dev`**. Le plus simple est de copier une entrée existante :
   ```json
   {"slug": "MonModule", "status": "dev", "name": "Mon Module",
    "description": "Description courte en anglais (affichée dans Rack)",
    "tags": ["Oscillator"],
    "sources": ["src/MonModule.cpp"],
    "doc": {"category": "sources", "hp": 12, "guide": false,
            "fr": "Résumé pour l'accueil du site, en français",
            "en": "Summary for the site home page, in English"}}
   ```
   - `sources` : tous les `.cpp` du module (ajoute par exemple `src/dsp/AulaEngine.cpp` s'il en a besoin) ;
   - `tags` : uniquement des [tags reconnus par VCV Rack](https://vcvrack.com/manual/Manifest#modules-tags) ;
   - `category` : `sources`, `drums`, `modulation`, `effects`, `mixing` ou `tools` (titres définis dans `"categories"`) ;
   - `"vcv_only": true` si le module ne doit pas aller sur le MetaModule (comme 8xScope) ;
   - `"res": [...]` seulement si ses fichiers de façade ne s'appellent pas `res/<slug>.*` (exemple : ErbeFDN).
4. Lance `python3 scripts/modules.py`, puis `./build.sh dev install` pour l'essayer dans Rack.

Un module en dev peut être enregistré dans Git et poussé sur GitHub sans risque : il n'est livré dans aucun paquet NotTooOld, et son guide n'apparaît pas sur le site.

## 5. Publier un module (dev → release)

Quand un module est prêt :

1. **Guide (facultatif mais conseillé)** : vérifie que `docs/<Module>.md` et `docs/<Module>.en.md` existent et sont à jour, et que `"guide": true` est indiqué dans `modules.json`. Sans guide, le module apparaît quand même sur l'accueil du site (vignette et résumé, sans lien).
2. **Capture** : vérifie que `docs/img/<Module>_panel.png` existe (voir [7. La documentation](#7-la-documentation)). Elle sert de vignette sur l'accueil.
3. **Statut** : dans `modules.json`, change `"status": "dev"` en `"status": "release"`.
4. **Régénère** :
   ```
   python3 scripts/modules.py
   ```
5. **Compile et teste les deux plugins** :
   ```
   ./build.sh dev install
   ./build.sh release install
   ```
   Le module doit maintenant apparaître dans *NotTooOld* (et toujours dans *NotTooOld_dev*).
6. **Vérifie le site en local** (facultatif, voir [7.](#7-la-documentation)) : le guide est dans le menu et le module est sur l'accueil.
7. **Enregistre et pousse** :
   ```
   git add -A
   git commit -m "Publish <Module>"
   git push
   ```
   Le site se met à jour tout seul, en une minute environ. Le module sera livré aux utilisateurs à la **prochaine release** (section 6).

> **À savoir :** pour VCV Rack, un module est identifié par `plugin:module`. Un patch qui utilisait `NotTooOld_dev:MonModule` ne retrouvera pas `NotTooOld:MonModule` : dans tes patchs de test, il faudra replacer le module. Évite donc de repasser un module publié en dev : les patchs des utilisateurs le perdraient.

## 6. Sortir une release

1. **Numéro de version** : dans `modules.json`, augmente `"version"`. La règle est `<SDK MetaModule majeur.mineur>.<n° de release>` : avec le SDK 2.4, c'est 2.4.1, puis 2.4.2, 2.4.3…
2. Régénère et construis la release **en dernier** :
   ```
   python3 scripts/modules.py
   ./build.sh release install mm
   ```
   (`install` seul ne construit que le plugin Rack : `mm` ajoute le paquet MetaModule.)
3. Teste dans Rack (et sur le MetaModule si possible).
4. Enregistre et pousse :
   ```
   git add -A
   git commit -m "Version 2.4.2"
   git push
   ```
5. Crée la release GitHub avec les deux paquets de `dist/`, soit sur la page *Releases* du dépôt (bouton *Draft a new release*, tag `v2.4.2`), soit en ligne de commande :
   ```
   gh release create v2.4.2 dist/NotTooOld-2.4.2-win-x64.vcvplugin dist/NotTooOld-v2.4.2.mmplugin \
       --title "NotTooOld 2.4.2" --notes "Nouveaux modules : …"
   ```

Les paquets `NotTooOld_dev` ne vont jamais dans une release.

## 7. La documentation

Le site https://old-but-not-too-old.github.io/NotTooOld/ est construit à partir de `docs/`. Il est republié automatiquement à chaque `git push` qui modifie `docs/`, `mkdocs.yml` ou `docs_hooks/`.

### Modifier un guide

Chaque guide existe en deux langues : **modifie toujours les deux fichiers**, `docs/<Module>.md` (français) et `docs/<Module>.en.md` (anglais). L'en-tête est commun à tous les guides : titre, ligne « Module · N HP · … », capture centrée.

### Prévisualiser en local

Installation, une seule fois :

```
python3 -m venv ~/mkdocs-venv
~/mkdocs-venv/bin/pip install mkdocs-material mkdocs-static-i18n
```

Puis, depuis le dossier du dépôt :

```
~/mkdocs-venv/bin/mkdocs serve
```

et ouvre http://127.0.0.1:8000. La page se recharge à chaque enregistrement. **Les guides des modules en dev y sont visibles** (ce sont des brouillons) ; ils n'apparaissent pas sur le site publié.

Pour vérifier comme le fait GitHub (liens et ancres cassés = erreur) :

```
~/mkdocs-venv/bin/mkdocs build --strict
```

### Faire la capture d'une façade

Rack sait photographier tous les modules d'un plugin. Installe d'abord le plugin à jour (`./build.sh dev install`), puis :

```
S=/c/Users/cybet/AppData/Local/Temp/captures
rm -rf $S && mkdir -p $S/plugins-win-x64
cp /c/Users/cybet/AppData/Local/Rack2/plugins-win-x64/NotTooOld_dev-*.vcvplugin $S/plugins-win-x64/
"/c/Program Files/VCV/Rack2Free/Rack.exe" -u $S -t 2
```

Les images arrivent dans `$S/screenshots/NotTooOld_dev/<Module>.png`. Copie celle du module en `docs/img/<Module>_panel.png`. Dans le guide, la largeur d'affichage de l'image vaut 0,6 × sa largeur en pixels.

## 8. Changer de version de SDK MetaModule

Quand tu passes au SDK MetaModule 2.5 :

1. Mets à jour le SDK dans `C:/DevModulaire/metamodule-plugin-sdk`.
2. Dans `modules.json`, passe la version à **`2.5.0`**.
3. Mets à jour la ligne « Built with … » du `README.md`.
4. `python3 scripts/modules.py`, puis compile et teste les deux variantes.

## 9. Dépannage

| Symptôme | Cause et solution |
|---|---|
| Après un build, `git status` montre `plugin.json` modifié avec le slug `NotTooOld_dev` | Un `./build.sh dev` a été interrompu brutalement. Lance `python3 scripts/modules.py` pour revenir en release. |
| `Cannot create temporary file` | `make` lancé directement depuis un shell dont TMP pointe sur `C:\WINDOWS`. Passe par `./build.sh`, qui règle tout. |
| Un module ajouté compile sous Rack mais pas sous MetaModule, ou n'apparaît pas | Il manque dans `modules.json`, ou une source manque dans son champ `sources`. Corrige, puis `python3 scripts/modules.py`. |
| `source introuvable` ou `guide introuvable` au lancement de `scripts/modules.py` | Un chemin de `sources` est faux, ou `"guide": true` est indiqué alors que `docs/<Module>.md` n'existe pas. |
| Le MetaModule ne montre pas le bon nom de marque ou de description | `plugin-mm.json` manque dans le `.mmplugin`. `build.sh` l'ajoute lui-même, car les scripts Python du SDK ne s'exécutent pas sous Windows : construis toujours avec `./build.sh … mm`. |
| Une image ou un lien casse le site (échec de l'action *Documentation* sur GitHub) | Lance `mkdocs build --strict` en local : le message indique le fichier et le lien en cause. |
| Envie de tout recompiler de zéro | Supprime `build/`, `build-mm/` et `dist/`, puis relance `./build.sh`. |
