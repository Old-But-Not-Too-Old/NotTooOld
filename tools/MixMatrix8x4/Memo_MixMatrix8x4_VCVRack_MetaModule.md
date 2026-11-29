# Mémo — Développer un module VCV Rack + MetaModule (Mix Matrix 8x4)

Récapitulatif de la session : commandes, pièges rencontrés, état du projet.
Environnement : Windows, shell **MSYS2 MINGW64**, projet `MonPlugin`.

> Les commandes marquées **(à vérifier)** viennent de mes connaissances générales, pas de ce que tu as exécuté pendant la session. Les autres ont été utilisées ou observées chez toi.

---

## 1. Arborescence utilisée

```
C:\DevModulaire\
├── Rack-SDK\                       SDK VCV Rack
├── metamodule-plugin-sdk\          SDK MetaModule
├── arm-gnu-toolchain-...\          compilateur ARM (arm-none-eabi), déjà dans le PATH du shell
└── MonPlugin\                      ton projet
    ├── Makefile                    build VCV Rack
    ├── CMakeLists.txt              build MetaModule
    ├── plugin.json                 manifeste (utilisé par les deux)
    ├── src\
    │   ├── plugin.hpp / plugin.cpp
    │   ├── MixMatrix8x4.cpp        le module
    │   └── MixTest.cpp             module de diagnostic (voir §9)
    ├── res\                        SVG (Rack) + PNG (MetaModule)
    └── build\                      sortie du build MetaModule (.mmplugin)
```

Dans le shell MSYS2, `C:\` s'écrit `/c/` :
```bash
cd /c/DevModulaire/MonPlugin
```

## 2. Environnement et vérifications

Ouvre toujours le shell **MSYS2 MINGW64** (pas PowerShell, sauf pour la conversion des PNG, voir §6).

Vérifier que les outils sont visibles :
```bash
which make gcc cmake ninja jq python3 arm-none-eabi-gcc
make --version
cmake --version
arm-none-eabi-gcc --version
```

Installation des outils sous MSYS2 **(à vérifier, ce que tu as installé peut différer)** :
```bash
pacman -Syu
pacman -S git make tar unzip zip jq python \
          mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
```
Le compilateur ARM (`arm-gnu-toolchain-...-arm-none-eabi`) s'installe séparément. Son dossier `bin` doit figurer dans le `PATH` du shell. C'est déjà le cas chez toi, comme le montre ton `PATH`.

Le SDK Rack et le SDK MetaModule sont de simples dossiers à extraire ou cloner, aux chemins ci-dessus. Pour savoir quelle version de chaque SDK tu utilises :
```bash
cd /c/DevModulaire/metamodule-plugin-sdk
git log -1 --format="%h %ad %s"
git tag | tail -5
```

## 3. Déclarer Inkscape dans le PATH

Inkscape est installé sous Windows dans `C:\Program Files\Inkscape\bin\`, mais le shell MSYS2 ne le voit pas par défaut (`which inkscape` ne répond rien).

Pour la session en cours :
```bash
export PATH="/c/Program Files/Inkscape/bin:$PATH"
inkscape --version
```

Pour le rendre permanent, ajoute la ligne `export PATH=...` à la fin de `~/.bashrc`, puis ouvre un nouveau shell :
```bash
echo 'export PATH="/c/Program Files/Inkscape/bin:$PATH"' >> ~/.bashrc
```

## 4. `plugin.json`

Chaque module du plugin y est déclaré dans `"modules"`. **Une virgule est obligatoire entre deux modules**, et il n'y en a pas après le dernier :
```json
"modules": [
  { "slug": "MonModule",    "name": "Mon module",     "description": "", "tags": [] },
  { "slug": "MixMatrix8x4", "name": "Mix Matrix 8x4", "description": "8 in (4 stereo + 4 mono) to master + 3 stereo pre-fader sends", "tags": ["Mixer"] }
]
```
Vérifier que le fichier est valide **avant** de compiler :
```bash
jq . plugin.json
```
Erreur typique : `jq: parse error: Expected separator between values at line N` → une virgule manque autour de la ligne N. Elle est suivie de `SLUG could not be found in manifest`.

## 5. Ajouter un module au projet

1. Le fichier `.cpp` va dans `src/`.
2. `src/plugin.hpp` : `extern Model* modelMixMatrix8x4;`
3. `src/plugin.cpp`, dans `init()` : `p->addModel(modelMixMatrix8x4);`
4. `plugin.json` : ajouter l'entrée (§4).
5. `CMakeLists.txt` (MetaModule) : ajouter le fichier dans `target_sources`. Ton `Makefile` Rack prend `src/*.cpp` automatiquement.

## 6. Compiler la version VCV Rack

```bash
cd /c/DevModulaire/MonPlugin
make clean
make -j4
make install
```
Puis redémarre VCV Rack, et cherche le module dans le navigateur (clic droit dans le rack).

Pièges :
- **`make: Nothing to be done for 'all'`** : make ne voit pas de changement. Force la recompilation avec `touch src/MixMatrix8x4.cpp` puis `make -j4`.
- **Erreur à `strip` pendant `make install`** : ferme complètement VCV Rack, puis relance `make install`. Le fichier `plugin.dll` est probablement verrouillé.
- **Le module ne s'affiche pas ou plante** : regarde `Documents/Rack2/log.txt`.

## 7. Compiler la version MetaModule

### 7.1 Convertir les SVG en PNG (obligatoire)

Le MetaModule n'affiche que des **PNG**. Le SDK ne les génère **pas** pendant le build (il l'indique par un `TODO` dans `plugin.cmake`). C'est ce qui produisait l'erreur **`could not load faceplate image`**.

- Utilise le script du SDK : `metamodule-plugin-sdk/scripts/SvgToPng.py`. Tu l'as lancé depuis **PowerShell**.
- Il a besoin d'Inkscape.
- Les PNG se mettent dans `res/`, à côté des SVG. Ils sont attendus à cet endroit chez toi.
- Les panels doivent faire **240 px de haut** (128,5 mm) avec un fond non transparent. Les knobs et jacks peuvent être transparents.
- Pour voir les options : `python scripts/SvgToPng.py -h`.
- **À refaire à chaque modification d'un SVG** (panel, knobs, sliders).

### 7.2 Configurer et compiler
```bash
cd /c/DevModulaire/MonPlugin
cmake --fresh -B build -G Ninja -DMETAMODULE_SDK_DIR=/c/DevModulaire/metamodule-plugin-sdk
cmake --build build
```
- `--fresh` force cmake à relire la liste des sources. Sinon, supprime le dossier `build`.
- Pour une simple modification d'un `.cpp` : `cmake --build build` suffit.
- Le fichier `.mmplugin` est produit dans `build/` :
  ```bash
  ls -l build/*.mmplugin
  ```
- Copie-le sur la **carte SD** du MetaModule, en remplaçant l'ancien. Vérifie la date du fichier pour être sûr de copier le nouveau.

### 7.3 Contenu de ton `CMakeLists.txt`
```cmake
add_library(MonPlugin STATIC)
target_sources(MonPlugin PRIVATE src/plugin.cpp src/MonModule.cpp src/MixMatrix8x4.cpp)
create_plugin(
    SOURCE_LIB MonPlugin  PLUGIN_NAME MonPlugin
    PLUGIN_JSON ${CMAKE_CURRENT_LIST_DIR}/plugin.json
    SOURCE_ASSETS ${CMAKE_CURRENT_LIST_DIR}/res
    DESTINATION ${CMAKE_CURRENT_LIST_DIR}/build)
```
Chez toi, les assets (PNG) sont lus dans `res/`.

## 8. Générer le panel avec `gen_panel.py`

Le script produit :
- le panel `MixMatrix8x4.svg` et sa version `_preview.svg` avec les composants fantômes ;
- `MixKnob.svg`, `MixTrim1.svg` à `MixTrim3.svg` (knobs) ;
- `MixSliderBg.svg` et `MixSliderHandle.svg` (sliders).

Il nécessite Python avec `matplotlib` (**à vérifier** : `pip install matplotlib`) :
```bash
python3 tools/gen_panel.py res
```
Les positions sont définies en haut du script, et **aussi** dans `namespace layout` de `MixMatrix8x4.cpp`. Les deux doivent rester identiques. N'oublie pas de reconvertir ensuite les SVG en PNG (§7.1), et de **ne pas laisser** `MixMatrix8x4_preview.svg` dans `res/`.

## 9. Le module Mix Matrix 8x4, en bref

- 8 entrées : canaux 1 à 4 stéréo, canaux 5 à 8 mono.
- Chaque canal : gain d'entrée, 3 sends pré-fader, pan (ou balance en stéréo), Mute/Solo, fader, VU.
- Sorties : Master L/R et 3 Sends stéréo, chacun avec son niveau.
- Niveaux Master et Sends : −∞ à +12 dB, 0 dB au centre.
- Tout est un vrai paramètre, donc mappable en MIDI. Mute/Solo sont des boutons latch qui renvoient leur état.
- **Mappage MIDI dans Rack** : module MIDI-Map. Pour les LED du Launch Control XL, configurer les boutons en mode **Toggle** dans Novation Components.
- Les identifiants (`ParamId`, `InputId`, etc.) sont en haut de `MixMatrix8x4.cpp`. Ne les change pas une fois des patchs créés : un patch MetaModule référence les éléments par leur identifiant.

Modes de diagnostic ajoutés :
- `#define MIXMATRIX_TEST_MODE 1` dans `MixMatrix8x4.cpp` : le module recopie simplement l'entrée 1 vers le Master. **À remettre à 0 pour l'usage normal.**
- `MixTest.cpp` : module minimal à 2 entrées et 2 sorties, sans rien d'autre.

## 10. Tableau des erreurs rencontrées

| Symptôme | Cause | Solution |
|---|---|---|
| `jq: parse error … SLUG could not be found` | virgule manquante dans `plugin.json` | corriger puis `jq . plugin.json` |
| `Nothing to be done for 'all'` | fichier remplacé avec une date plus ancienne | `touch src/fichier.cpp` puis `make` |
| Erreur à `strip` pendant `make install` | `plugin.dll` verrouillé par Rack | fermer Rack, relancer `make install` |
| `which inkscape` ne trouve rien | Inkscape absent du PATH MSYS2 | `export PATH="/c/Program Files/Inkscape/bin:$PATH"` |
| `could not load faceplate image` sur MetaModule | pas de PNG de panel | convertir les SVG avec `SvgToPng.py` (§7.1) |
| `cmake --build` ne voit pas un nouveau `.cpp` | fichier absent de `target_sources` | l'ajouter, puis `cmake --fresh -B build …` |

## 11. Problème encore ouvert

**Symptôme :** sur le MetaModule, les sorties physiques de mon module ne sortent aucun son, alors que le VU Master bouge. Le son passe si la fiche est à moitié enfoncée. Câble 3,5 → 6,35 mm, vers une table de mixage.

**Déjà vérifié :**
- Le même câble et les mêmes sorties fonctionnent avec d'autres modules.
- La simple présence du module dans le patch ne gêne pas.
- Le problème persiste avec le module en mode test (recopie directe) et avec l'ajout de `setChannels(1)` et d'une limitation à ±10 V.
- Le problème persiste avec `MixTest`, un module minimal sans paramètres, lumières ni composants maison.
- Ce n'est donc probablement pas le traitement audio ni les composants du module.

**Pistes pour la suite :**
1. Comparer la version du SDK avec celle du firmware (2.4.0) : `git log -1`, `git tag`.
2. Compiler un plugin d'exemple officiel (dépôt `metamodule-plugin-examples` de 4ms) et tester s'il sort du son avec ton câble.
3. Tester une autre destination que la table de mixage (carte son, casque), et vérifier si la voie de la table réagit avec la fiche complètement enfoncée.
4. Signaler le cas à 4ms (forum ou GitHub de `metamodule-plugin-sdk`) avec `MixTest.cpp`, `plugin.json`, `CMakeLists.txt`, le firmware et le symptôme.

##(OK) 12. Optimisations possibles (pas faites) -> OK FAIT AVEC GEMINI

- Ne pas traiter les canaux non branchés.
- Lire les paramètres tous les 16 ou 32 échantillons, avec un lissage des gains.
- Ne pas calculer les sorties Send non branchées.
- Seuil anti-dénormaux sur les VU.
