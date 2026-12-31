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
- [8. Le simulateur MetaModule](#8-le-simulateur-metamodule)
- [9. Changer de version de SDK MetaModule](#9-changer-de-version-de-sdk-metamodule)
- [10. Dépannage](#10-dépannage)

## 1. Principe

Un seul dépôt, un seul arbre de sources, et **deux plugins** construits à partir de lui :

| Plugin | Variante | Contenu | Pour qui |
|---|---|---|---|
| **NotTooOld** | `release` | les modules publiés | les utilisateurs (releases GitHub, site de doc) |
| **NotTooOld_dev** | `dev` | seulement les modules en développement | toi, pour tester |

Un module n'est que dans l'un des deux. Les deux plugins s'installent côte à côte dans VCV Rack. Sur le MetaModule, ils apparaissent comme deux marques différentes.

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
./build.sh <variante> [cibles...]
```

La **variante** dit quel plugin construire :

| Variante | Plugin | Contenu |
|---|---|---|
| `release` | NotTooOld | les modules publiés (statut `release` dans `modules.json`) |
| `dev` | NotTooOld_dev | les modules en développement (statut `dev`) |

Les **cibles** disent quoi construire (sans cible : `rack mm`) :

| Cible | Effet |
|---|---|
| `rack` | plugin VCV Rack → `dist/<plugin>-<version>-win-x64.vcvplugin` |
| `install` | comme `rack`, puis copie le paquet dans ton dossier Rack (`%LOCALAPPDATA%/Rack2/plugins-win-x64`) |
| `mm` | plugin MetaModule → `dist/<plugin>-v<version>.mmplugin` |
| `sim` | simulateur MetaModule de 4ms avec le plugin intégré, pour voir l'écran du MetaModule sans le matériel (voir [8. Le simulateur MetaModule](#8-le-simulateur-metamodule)) |

On peut combiner plusieurs cibles, dans l'ordre voulu. Exemples :

| Commande | Effet |
|---|---|
| `./build.sh dev` | NotTooOld_dev pour VCV Rack et MetaModule |
| `./build.sh dev install` | NotTooOld_dev pour VCV Rack, installé dans Rack : le cas courant pour un module en développement |
| `./build.sh release install` | NotTooOld pour VCV Rack, installé dans Rack : pour retoucher un module déjà publié |
| `./build.sh dev mm` | NotTooOld_dev pour le MetaModule seulement |
| `./build.sh dev install mm` | les deux, avec installation dans Rack |
| `./build.sh dev sim` | le simulateur avec NotTooOld_dev |
| `./build.sh release install mm` | NotTooOld complet : c'est la commande d'une release (voir [6.](#6-sortir-une-release)) |

Après un build `dev`, les fichiers générés (`plugin.json`, etc.) reviennent automatiquement en variante release, celle qui est enregistrée dans Git.

### Où sont les fichiers produits

Tout arrive dans `dist/` :

- `NotTooOld-2.4.1-win-x64.vcvplugin` et `NotTooOld-v2.4.1.mmplugin` (release) ;
- `NotTooOld_dev-2.4.1-win-x64.vcvplugin` et `NotTooOld_dev-v2.4.1.mmplugin` (dev).

Attention : la partie VCV Rack vide `dist/` avant d'écrire son paquet. Les `.mmplugin` déjà présents sont conservés, mais le `.vcvplugin` de l'autre variante disparaît. Avant une release, lance donc `./build.sh release` en dernier.

### Tester

- **VCV Rack** : après `install`, relance Rack. Il décompresse le nouveau paquet au démarrage. Les modules de dev sont dans la marque *NotTooOld_dev* du navigateur de modules.
- **MetaModule** : copie le `.mmplugin` voulu sur la carte SD ou la clé USB, puis charge-le depuis le menu Plugins.
- **Simulateur MetaModule** : montre l'écran du MetaModule pixel pour pixel, sans le matériel (voir [8. Le simulateur MetaModule](#8-le-simulateur-metamodule)).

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

### Ajouter des presets d'usine

1. Dans Rack, règle le module, puis clic droit > *Preset* > *Save as*.
2. Copie le fichier `.vcvm` dans `presets_src/<Module>/`, avec un numéro devant pour l'ordre du menu : `13_Mon Drone.vcvm`.
3. Recompile (`./build.sh dev install mm`).

Les presets sont alors proposés par Rack (clic droit > *Preset*) et par le MetaModule (menu du module > *Presets*). Le dossier `presets/` est généré : ne pas y travailler. Le MetaModule ne sait que charger ces presets ; pour garder un réglage fait dessus, il faut enregistrer le patch.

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
   Le module doit maintenant apparaître dans *NotTooOld* et ne plus être dans *NotTooOld_dev*.
6. **Vérifie le site en local** (facultatif, voir [7.](#7-la-documentation)) : le guide est dans le menu et le module est sur l'accueil.
7. **Enregistre et pousse** :
   ```
   git add -A
   git commit -m "Publish <Module>"
   git push
   ```
   Le site se met à jour tout seul, en une minute environ. Le module sera livré aux utilisateurs à la **prochaine release** (section 6).

> **À savoir :** pour VCV Rack, un module est identifié par `plugin:module`. Un patch qui utilisait `NotTooOld_dev:MonModule` ne retrouvera pas `NotTooOld:MonModule` : après la publication, tes patchs de test sont à convertir. `python3 scripts/convert_patches.py <dossier>` liste ceux qui changeraient ; avec `--write`, il les convertit et garde chaque original en `.bak` (ferme d'abord le patch dans Rack). Évite donc de repasser un module publié en dev : les patchs des utilisateurs le perdraient.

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

Rack sait photographier tous les modules d'un plugin. Installe d'abord les plugins à jour (`./build.sh dev install` ou `./build.sh release install`, selon le module), ferme Rack, puis :

```
S=/c/Users/cybet/AppData/Local/Temp/captures
rm -rf $S && mkdir -p $S/plugins-win-x64
cp /c/Users/cybet/AppData/Local/Rack2/plugins-win-x64/NotTooOld*.vcvplugin $S/plugins-win-x64/
"/c/Program Files/VCV/Rack2Free/Rack.exe" -u $S -t 2
```

Les images arrivent dans `$S/screenshots/<plugin>/<Module>.png`. Copie celle du module en `docs/img/<Module>_panel.png`. Dans le guide, la largeur d'affichage de l'image vaut 0,6 × sa largeur en pixels.

### Faire des captures de l'écran du MetaModule

Elles se font avec le simulateur : voir [8. Le simulateur MetaModule](#8-le-simulateur-metamodule). Dans un guide, elles vont dans l'annexe MetaModule, sous le nom `docs/img/<Module>_mm_<écran>.png`.

## 8. Le simulateur MetaModule

4ms fournit, avec le code du firmware, un **simulateur** du MetaModule : un programme Windows qui affiche les mêmes pixels que le vrai écran et fait tourner les patchs. On y intègre notre plugin, ce qui permet de :

- voir l'écran d'un module tel qu'il sera sur le MetaModule, sans copier le plugin sur la carte SD ;
- faire des captures d'écran propres pour la documentation.

### Installer le simulateur (une seule fois)

Dans le terminal MSYS2 MINGW64 :

```
/c/msys64/usr/bin/pacman -S --needed mingw-w64-x86_64-SDL2
cd /c/DevModulaire
git clone --branch firmware-v2.4.2 --depth 1 https://github.com/4ms/metamodule.git
cd metamodule && git submodule update --init --recursive --depth 1
git apply /c/DevModulaire/NotTooOld/scripts/mm_sim/simulator-windows.patch
```

Le simulateur est alors dans `C:/DevModulaire/metamodule/simulator` (environ 1 Go). Le correctif `scripts/mm_sim/simulator-windows.patch` est indispensable sous Windows (lecture des fichiers, édition de liens du plugin) et ajoute deux choses utiles aux captures : le patch joue pendant la capture, et on peut simuler les touches du clavier.

### Compiler le simulateur avec le plugin

```
./build.sh dev sim        # avec NotTooOld_dev (pour un module en dev)
./build.sh release sim    # avec NotTooOld (pour un module publié)
```

La première compilation prend une vingtaine de minutes ; ensuite, seul ce qui a changé est recompilé. **Recompile après chaque modification d'un module**, sinon le simulateur montre l'ancienne version.

### Faire les captures d'un module

**1. Préparer un patch MetaModule (`.yml`)** qui contient le module, réglé comme on veut le montrer (mode, page, séquence…). Trois façons :

- dans VCV Rack, avec le module **MetaModule Hub** (plugin 4ms MetaModule) et ton module, enregistrer le patch au format MetaModule (`.yml`) ;
- copier un patch `.yml` depuis la carte SD du MetaModule ;
- l'écrire avec un script, pour en produire plusieurs d'un coup (exemple : `scripts/mm_sim/SequencerLab_patches.py`, un patch par mode de Sequencer Lab ; l'état du module est le JSON de `dataToJson()`, dans `vcvModuleStates`).

Le slug du module dans le patch doit être celui de la variante compilée : `NotTooOld_dev:<Module>` après `./build.sh dev sim`, `NotTooOld:<Module>` après `./build.sh release sim`.

Range le ou les `.yml` dans un dossier, par exemple `/c/Users/cybet/AppData/Local/Temp/patchs`.

**2. Faire une première capture, sans recadrage**, pour voir ce qu'on obtient :

```
python3 scripts/mm_screenshot.py --patch-dir /c/Users/cybet/AppData/Local/Temp/patchs \
    --patch Mon_patch.yml --display --scale 2 --out essai.png
```

Ouvre `essai.png`. Selon l'option choisie :

| Option | Ce qui est capturé |
|---|---|
| (aucune) | la vue du module, avec la liste de ses éléments à droite |
| `--fullscreen` | le module entier en plein écran (comme l'icône `[ ]` du MetaModule) |
| `--display` | l'écran du module seul, agrandi (comme **Displays > Display 0** dans la liste des éléments) |

`--display` suppose que le module n'a qu'un écran, en fin de liste (cas des modules NotTooOld). L'écran est centré : un écran large occupe toute la largeur (320 pixels), avec du noir au-dessus et en dessous.

**3. Recadrer.** Repère sur `essai.png` le rectangle utile, puis ajoute `--crop x,y,largeur,hauteur`. Les valeurs sont en pixels de l'écran du MetaModule (320 × 240), **avant** agrandissement : divise par 2 ce que tu mesures sur une image faite avec `--scale 2`. Pour un écran affiché avec `--display`, si le module dessine un écran de L × H mm (plus large que 4/3) : largeur 320, hauteur 320 × H / L, y = (240 − hauteur) / 2. Exemple, Sequencer Lab (128 × 46 mm) : `--crop 0,62,320,116`.

**4. Capturer pour de bon**, avec `--scale 2` (image deux fois plus grande, sans flou ; dans le guide, l'afficher à la moitié de sa largeur) :

```
python3 scripts/mm_screenshot.py --patch-dir /c/Users/cybet/AppData/Local/Temp/patchs \
    --patch Mon_patch.yml --display --crop 0,62,320,116 --scale 2 --out docs/img/<Module>_mm_<écran>.png
```

**Autres options** (`python3 scripts/mm_screenshot.py -h` pour toutes) :

- `--keys "..."` simule des actions après l'ouverture : `cw` / `ccw` (tourner l'encodeur), `click`, `back`, répétées avec `cw:3` ; `key=<touche>` pour le clavier du simulateur : `key=a` sélectionne le potard A du MetaModule, `key=]` / `key=[` le tournent de 5 %. Pour qu'un potard du MetaModule agisse sur le module, il doit être associé dans le patch (`mapped_knobs`). Exemple : la fenêtre de valeur de Sequencer Lab, `--keys "key=a key=] key=] key=]"`.
- `--frames N` : temps d'attente avant la capture (N × 10 ms, 60 par défaut). Le patch joue pendant ce temps (un séquenceur avance).
- `--module N` : le module à ouvrir, numéro dans `module_slugs` du patch (0 = le Hub ; 1 par défaut).

Exemple complet, Sequencer Lab :

```
python3 scripts/mm_sim/SequencerLab_patches.py /c/Users/cybet/AppData/Local/Temp/sl
python3 scripts/mm_screenshot.py --patch-dir /c/Users/cybet/AppData/Local/Temp/sl --patch SequencerLab_NOTE.yml \
    --display --crop 0,62,320,116 --scale 2 --out docs/img/SequencerLab_mm_NOTE.png
```

### Utiliser le simulateur à la main

On peut aussi l'ouvrir dans une fenêtre et le piloter au clavier, depuis **PowerShell** :

```
cd C:\DevModulaire\metamodule\simulator
$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH
.\build\simulator.exe -s build/assets.uimg -p C:/Users/cybet/AppData/Local/Temp/patchs/
```

Les patchs du dossier `-p` sont dans le volume « SD Card ». Clavier : flèches gauche / droite = encodeur, flèche bas ou Entrée = clic, flèche haut ou Retour arrière = bouton retour ; `a`…`f` et `u`…`z` choisissent un potard, `[` / `]` le tournent.

**Ouvrir un patch `.yml` que tu as déjà**, par exemple `D:\Patchs\MonPatch.yml` :

```
.\build\simulator.exe -s build/assets.uimg -p D:/Patchs/ --patch /MonPatch.yml --page moduleview --module 1
```

- `-p` : le dossier qui contient le `.yml` (barres `/`, barre finale) ; il sert de carte SD.
- `--patch` : le chemin **depuis la racine de ce dossier** (`/MonPatch.yml`), pas un chemin Windows complet.
- `--page moduleview --module 1` : ouvre directement le module n° 1 de `module_slugs` (0 = le Hub). Sans ces deux options, on arrive sur la vue du patch.
- Le slug du module dans le `.yml` doit correspondre à la variante compilée (`NotTooOld_dev:<Module>` après `./build.sh dev sim`, `NotTooOld:<Module>` après `./build.sh release sim`), sinon le module est signalé manquant.
- Lancer la commande depuis PowerShell : le terminal MSYS2 transforme `--patch /x.yml` en chemin Windows. Pour une capture plutôt qu'une fenêtre, le script Python prend les mêmes informations : `python3 scripts/mm_screenshot.py --patch-dir D:/Patchs --patch MonPatch.yml --out essai.png`.

## 9. Changer de version de SDK MetaModule

Quand tu passes au SDK MetaModule 2.5 :

1. Mets à jour le SDK dans `C:/DevModulaire/metamodule-plugin-sdk`.
2. Dans `modules.json`, passe la version à **`2.5.0`**.
3. Mets à jour la ligne « Built with … » du `README.md`.
4. `python3 scripts/modules.py`, puis compile et teste les deux variantes.
5. Simulateur : reclone le firmware à la version correspondante (tag `firmware-v2.5.x`, voir [8.](#8-le-simulateur-metamodule)), réapplique `scripts/mm_sim/simulator-windows.patch` (à adapter s'il ne s'applique plus), puis `./build.sh dev sim`.

## 10. Dépannage

| Symptôme | Cause et solution |
|---|---|
| Après un build, `git status` montre `plugin.json` modifié avec le slug `NotTooOld_dev` | Un `./build.sh dev` a été interrompu brutalement. Lance `python3 scripts/modules.py` pour revenir en release. |
| `Cannot create temporary file` | `make` lancé directement depuis un shell dont TMP pointe sur `C:\WINDOWS`. Passe par `./build.sh`, qui règle tout. |
| Un module ajouté compile sous Rack mais pas sous MetaModule, ou n'apparaît pas | Il manque dans `modules.json`, ou une source manque dans son champ `sources`. Corrige, puis `python3 scripts/modules.py`. |
| `source introuvable` ou `guide introuvable` au lancement de `scripts/modules.py` | Un chemin de `sources` est faux, ou `"guide": true` est indiqué alors que `docs/<Module>.md` n'existe pas. |
| Le MetaModule ne montre pas le bon nom de marque ou de description | `plugin-mm.json` manque dans le `.mmplugin`. `build.sh` l'ajoute lui-même, car les scripts Python du SDK ne s'exécutent pas sous Windows : construis toujours avec `./build.sh … mm`. |
| Une image ou un lien casse le site (échec de l'action *Documentation* sur GitHub) | Lance `mkdocs build --strict` en local : le message indique le fichier et le lien en cause. |
| Envie de tout recompiler de zéro | Supprime `build/`, `build-mm/` et `dist/`, puis relance `./build.sh`. |
