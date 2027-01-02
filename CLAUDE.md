# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Le guide de maintenance destiné à l'utilisateur est `MAINTENANCE.md` (compiler, publier un module, sortir une release, doc). Le garder cohérent avec ce fichier quand une procédure change.

## Projet

Dépôt unique de modules audio qui produit **deux plugins** à partir du même arbre de sources :
- **NotTooOld** (variante `release`) : les modules publiés, livrés aux utilisateurs (releases GitHub, site de doc) ;
- **NotTooOld_dev** (variante `dev`) : seulement les modules en développement, pour les tests. Un module n'est que dans l'un des deux plugins, qui s'installent côte à côte dans Rack.

Chaque plugin cible **deux plateformes avec le même code source** :
- **VCV Rack 2** (Makefile du SDK Rack) → `dist/<slug>-<version>-win-x64.vcvplugin`
- **4ms MetaModule** (CMake + SDK `../metamodule-plugin-sdk`, cross-compilation ARM) → `dist/<slug>-v<version>.mmplugin`

Les modules sont écrits avec l'API Rack (`#include <rack.hpp>`) ; le SDK MetaModule fournit une couche de compatibilité. Le code DSP doit donc rester compatible avec l'embarqué (C++ sans dépendance lourde, pas d'allocation dans `process()`, attention au CPU).

## Liste des modules et statut : `modules.json`

`modules.json` est la source unique : pour chaque module, slug, nom, description, tags, `status` (`release` ou `dev`), sources à compiler, `vcv_only` (8xScope), ressources propres (`res`, défaut `res/<slug>.*`) et données du site (catégorie, HP, résumés FR/EN, `guide`). `python3 scripts/modules.py [release|dev]` génère :
- `plugin.json`, `plugin-mm.json`, `src/modules_gen.hpp` (modèles enregistrés par `plugin.cpp`, externs de `plugin.hpp`), `modules.mk`, `modules.cmake` (sources, Twine, ressources exclues) ;
- dans `mkdocs.yml` les blocs `nav`, `nav_translations` et `draft_docs`, et les tableaux de `docs/index.md` / `docs/index.en.md` (entre marqueurs `# >>> … (généré)` / `<!-- modules (généré) -->`).

Ne jamais éditer ces fichiers ou blocs à la main. **L'état enregistré dans Git est la variante release** : `build.sh dev` regénère en dev le temps du build puis revient à release.

**Publier un module (dev → release)** :
1. guide FR **et** EN à jour s'il en a un (`"guide": true`) ;
2. capture `docs/img/<Slug>_panel.png` présente : c'est la vignette de l'accueil, obligatoire même sans guide (`scripts/modules.py` ne la vérifie pas) ;
3. `status` → `release`, puis `python3 scripts/modules.py` ;
4. `./build.sh dev install` puis `./build.sh release install` ; vérifier que le module est dans NotTooOld et plus dans NotTooOld_dev (log Rack ou captures `-t`) ; convertir les patchs de l'utilisateur, avec son accord : `python3 scripts/convert_patches.py [--write] <dossier>` ; `mkdocs build --strict` ;
5. commit des sources **et** des fichiers générés (seulement si l'utilisateur le demande).

Un module qui passe d'un plugin à l'autre change d'identifiant pour Rack (`plugin:module`) : les patchs qui l'utilisaient sont à convertir (`scripts/convert_patches.py`). Ne pas repasser un module publié en dev sans l'accord explicite de l'utilisateur (les patchs des utilisateurs le perdraient).

Champs d'une entrée : `keywords` (facultatif) = mots de recherche pour Rack et la VCV Library, non affichés ; `tags` = uniquement des tags reconnus par Rack ; `doc.category` ∈ ids de `"categories"` (`sources`, `drums`, `modulation`, `effects`, `mixing`, `tools`) ; `model` si la variable n'est pas `model<Slug>` ; `vcv_only` ; `res` si les fichiers de façade ne sont pas `res/<slug>.*` ; `mm` pour surcharger description/tags côté MetaModule. Les pages hors module (BankComposer) sont dans `"pages"`.

## Versions

Version = `<SDK MetaModule majeur.mineur>.<n° de release>` (champ `version` de `modules.json`, commun aux deux plugins) : `2.4.1` = première release avec le SDK 2.4 ; au passage au SDK 2.5 → `2.5.0`.

**Sortir une release** (créer la release GitHub seulement si l'utilisateur le demande explicitement) :
1. si la version courante a déjà une release (`gh release list`), augmenter `version` dans `modules.json` ; `python3 scripts/modules.py` ;
2. `./build.sh release install mm` **en dernier** : `install` ne construit pas le `.mmplugin`, d'où `mm` ; la partie Rack vide `dist/`, donc un build dev ultérieur effacerait le `.vcvplugin` release ;
3. vérifier le contenu des paquets (module, `plugin-mm.json`, `twine/CREDITS-LICENSES.txt`) et le chargement dans Rack (captures `-t`) ; commit et push ;
4. `gh release create v<v> dist/NotTooOld-<v>-win-x64.vcvplugin dist/NotTooOld-v<v>.mmplugin --target main --title "NotTooOld v<v> — VCV Rack & 4ms MetaModule" --notes-file <notes>` (`gh` n'est pas dans le PATH du shell Bash : `export PATH="/c/Program Files/GitHub CLI:$PATH"`). Jamais les paquets `NotTooOld_dev`.

Notes de release en anglais, sur le modèle de v2.4.1 : versions des SDK (Rack, MetaModule), tableau des modules publiés (nouveaux signalés), corrections, lien vers le site de doc, crédits (Twine : Plaits / Plaits Palette, MIT, réalisation indépendante), installation (Rack : dossier `plugins-win-x64` du dossier utilisateur, *Help > Open user folder* ; MetaModule : carte SD ou clé USB).

## Build

```
./build.sh release [rack|install|mm]    # NotTooOld (défaut : rack mm)
./build.sh dev     [rack|install|mm]    # NotTooOld_dev (modules en dev ; un module publié se teste avec release)
./build.sh dev sim                     # simulateur MetaModule avec le plugin intégré
```
`build.sh` règle PATH, TMP/TEMP et LOCALAPPDATA (voir ci-dessous pourquoi), lance `make` / `make dist` (Rack, objets dans `build/`) et CMake + Ninja (MetaModule, dans `build-mm/`), et copie les paquets dans `dist/`. `install` copie le `.vcvplugin` dans `%LOCALAPPDATA%/Rack2/plugins-win-x64` (pas `make install`, qui relance `make dist` et vide `dist/`).
- Sous Windows, le SDK MetaModule appelle ses scripts `.py` directement ; faute d'association `.py`, ils ne s'exécutent pas, **sans erreur** (la release 2.4.0 n'avait pas de `plugin-mm.json` dans son `.mmplugin`). `build.sh` lance donc lui-même `check_plugin_mm_json.py`, `check_syms.py` et `resolve_element_groups.py`, puis refait l'archive.
- Les paquets ne contiennent que les fichiers de `res/` utiles à la variante (`NTO_RES_EXCLUDE`).
- Si `git status` montre `plugin.json` en slug `NotTooOld_dev` (build dev interrompu), relancer `python3 scripts/modules.py` pour revenir en release avant tout commit.

**Emplacement des outils** (aucun n'est dans le PATH par défaut ; ImageMagick n'est pas installé) :
- `g++`, `make`, `cmake`, `ninja` : `C:/msys64/mingw64/bin` (+ `C:/msys64/usr/bin` pour `make`/`sh`)
- Python 3 : `C:/msys64/mingw64/bin/python3` (à utiliser pour les `make_panel.py`, qui appellent Inkscape) ; le `python` du PATH Windows n'est qu'un raccourci vers le Microsoft Store
- Inkscape 1.x : `C:/Program Files/Inkscape/bin/inkscape.exe` (conversion du texte des panneaux en contours, export PNG MetaModule)
- toolchain ARM : `C:/DevModulaire/arm-gnu-toolchain-15.3.rel2-mingw-w64-i686-arm-none-eabi/bin`
- Rack SDK : `C:/DevModulaire/Rack-SDK` ; SDK MetaModule : `C:/DevModulaire/metamodule-plugin-sdk`
- simulateur MetaModule : clone du firmware 4ms `C:/DevModulaire/metamodule` (tag `firmware-v2.4.2`, correctifs Windows `scripts/mm_sim/simulator-windows.patch` appliqués, SDL2 de MSYS2) ; `./build.sh dev sim` y intègre le plugin, `python3 scripts/mm_screenshot.py` capture l'écran (rendu identique au matériel, patch en marche ; `-h` pour les options). Lancer le simulateur depuis Python ou PowerShell : le Bash convertit l'argument `--patch /x.yml` en chemin Windows. Installation et usage : MAINTENANCE.md § 8
- Depuis le shell Bash de Claude Code, `TMP`/`TEMP` pointent sur `C:\WINDOWS\` (non inscriptible → `Cannot create temporary file`). Pour lancer `make` sans `build.sh`, les passer en variables **de ligne de commande** (un `export` ne suffit pas, make ne les transmet pas), ainsi que `LOCALAPPDATA` (sinon vide) :
```
export PATH=/c/msys64/mingw64/bin:/c/msys64/usr/bin:/c/DevModulaire/arm-gnu-toolchain-15.3.rel2-mingw-w64-i686-arm-none-eabi/bin:$PATH
T=C:/Users/cybet/AppData/Local/Temp; export TMP=$T TEMP=$T
make RACK_DIR=C:/DevModulaire/Rack-SDK TMP=$T TEMP=$T TMPDIR=$T -j8 && make RACK_DIR=C:/DevModulaire/Rack-SDK TMP=$T TEMP=$T TMPDIR=$T dist
```

**Tests** hors Rack (g++, C++11) : Twine → `twine/tests/run_all_tests.sh` ; GrooveDrums → `g++ -std=c++11 -I src tests/GrooveEngine_test.cpp -o groove_test && ./groove_test -v` (`-v` affiche 8 mesures variées par style).
Grease → `g++ -std=c++11 -O2 -I src tests/Grease_test.cpp -o grease_test && ./grease_test` (`-v` : balayages de mesures ; `render <in.wav|acid> <out.wav> [drive=..]` pour écouter).
Duet → `g++ -std=c++11 -O2 -I src tests/Duet_test.cpp -o duet_test && ./duet_test` (`-v` : niveaux par algorithme ; `render <algo 1..20> <param> <out.wav> [lfo=1 sweep=0]` pour écouter).
Recorder → `g++ -std=c++11 -O2 -I src tests/Recorder_test.cpp -o recorder_test && ./recorder_test` (anneau, limiteur, écriture/lecture WAV ; `render <out.wav> [s] [bits] [volts] [limit]`).
TriLogic → `g++ -std=c++11 -O2 -I src tests/TriLogic_test.cpp -o trilogic_test && ./trilogic_test` (`-v` : table bouton → Hz et tracé ASCII des 7 formes).
Pan → `g++ -std=c++11 -O2 -I src tests/Pan_test.cpp -o pan_test && ./pan_test` (`-v` : table de la loi de panoramique).
SequencerLab → `g++ -std=c++11 -O2 -I src tests/SequencerLab_test.cpp -o seqlab_test && ./seqlab_test` (moteur et couche contrôleur, MIDI simulé ; `-v` : loi du bouton TEMPO et séquences jouées).
HoldFX → `g++ -std=c++11 -O2 -I src tests/HoldFX_test.cpp -o holdfx_test && ./holdfx_test` (`-v` : mesures et temps de calcul ; `render <in.wav|drone|beat> <out.wav> fx=<nom> [p1= p2= fade= on= off= bpm= len=]` pour écouter un effet).
FM-LAB → `g++ -std=c++11 -O2 -I src tests/FMLab_test.cpp -o fmlab_test && ./fmlab_test` (`-v` : mesures ; `render <dossier>` : un drone par algorithme et cinq drones animés, en WAV).
Ambre → `g++ -std=c++11 -O2 -I src tests/Ambre_test.cpp -o ambre_test && ./ambre_test` (`-v` : mesures ; groupes lançables séparément, donc en parallèle : `pitch wave alias interact filter env robust`, et `cpu` seul ; `render <dossier> [nom…]` : sons à écouter).
Rumble → `g++ -std=c++11 -O2 -I src tests/Rumble_test.cpp src/dsp/AulaEngine.cpp -o rumble_test && ./rumble_test` (groupes lançables en parallèle : `rules patterns time duck level draws1 draws2 robust`, et `cpu` seul ; `render <dossier> [19..22]` : WAV d'écoute avec le kick de Kick 4).
Twin Echo → `g++ -std=c++11 -O2 -I src tests/TwinEcho_test.cpp -o twinecho_test && ./twinecho_test` (groupes lançables en parallèle : `time cross clean loop stereo change clock screen flutter`, et `cpu` seul ; `screen` compare les échos dessinés au son ; `render <dossier>` : 14 WAV d'écoute). Le module lui-même (scènes, patch, horloge), sans ouvrir Rack : `tests/TwinEchoModule_test.cpp`, lié à libRack (commande en tête du fichier). Écrans MetaModule : `scripts/mm_sim/TwinEcho_patches.py <dossier> --shots`.
Neverb → `g++ -std=c++11 -O2 -I src tests/Neverb_test.cpp -o neverb_test && ./neverb_test` (groupes lançables en parallèle : `decay filter stereo density ring level screen freeze change robust`, et `cpu` seul ; `render <dossier>` : 20 WAV d'écoute). `screen` compare la queue dessinée au son. Le module lui-même, sans ouvrir Rack : `tests/NeverbModule_test.cpp` (commande en tête du fichier). Écrans MetaModule : `scripts/mm_sim/Neverb_patches.py <dossier> --shots`.
GridTrig → `g++ -std=c++11 -O2 -I src tests/GridTrig_test.cpp -o gridtrig_test && ./gridtrig_test` (séquenceur, gestes du contrôleur et envoi des LED, MIDI simulé ; `-v` : grille affichée, vitesses, motifs euclidiens).
SeqSampler → `g++ -std=c++11 -O2 -I src tests/SeqSampler_test.cpp -o seqsampler_test && ./seqsampler_test` (séquenceur, paramètres, verrous, gestes des deux contrôleurs et LED, mode REC, LFO, pool et chargement WAV, voix et filtre, sampling et écriture WAV, ajouts communs avec SeqFM / SeqTwine ; MIDI simulé ; mesures CPU).
SeqFM → `g++ -std=c++11 -O2 -I src tests/SeqFM_test.cpp -o seqfm_test && ./seqfm_test` (paramètres, sons d'usine, verrous de son, couche contrôleur, voix : justesse, retrig sans clic, glide, legato, LFO ; mesures CPU ; `render <dossier>` : un WAV par son d'usine et un pattern de démonstration). Groovebox FM de SeqSampler (même matériel) ; sons d'usine générés par `tools/SeqFM/make_sounds.py` (→ `src/SeqFMFactory.hpp`).
SeqTwine → `./tests/SeqTwine_test.sh` (compile et met en cache les objets Twine dans `build/seqtwine_test/`, puis paramètres, sons d'usine, couche contrôleur, voix Twine : justesse, retrig, moteurs, filtre, LFO, polyphonie ; `-v`, `cpu` : coût par moteur, `render <dossier>`). Groovebox SeqFM à 8 voix Twine (même matériel).
SeqTracker → `g++ -std=c++11 -O2 -I src tests/SeqTracker_test.cpp -o seqtracker_test && ./seqtracker_test` (temps, commandes, horloge externe, gestes, MIDI simulé). Tracker CV / gate (même matériel que les autres Seq*). Son séquenceur et ses gestes lui sont propres (pistes en haut, vues à droite) : les modifications de SeqFM / SeqTwine / SeqSampler ne s'y reportent pas. L'affichage ne défile jamais (pages fixes de 8 lignes). Captures : `scripts/mm_sim/SeqTracker_patches.py <dossier> --shots`.
BassLines → `g++ -std=c++11 -O2 -I src tests/BassLines_test.cpp -o basslines_test && ./basslines_test` (banque, variations, lecture de toutes les lignes, horloge, transport RUN / PAT, édition ; `-v` : lignes et variations). Banque de lignes : `scripts/basslines/lines.txt`, convertie par `python3 scripts/basslines/make_bank.py` en `src/BassLinesBank.hpp` (généré) ; ajouter les lignes à la fin de leur style.
LiveDesk → `g++ -std=c++11 -O2 -I src tests/LiveDesk_test.cpp -o livedesk_test && ./livedesk_test` (pilote du Launch Control XL, gestes, LED, MIDI simulé ; `-v` : texte de chaque réglage) et `g++ -std=c++11 -O2 -I src tests/LiveDeskAudio_test.cpp -o livedesk_audio_test && ./livedesk_audio_test` (son : groupes lançables en parallèle `loop grid sync mix eq filt fx mast`, et `cpu` seul). Console de set live, reste en `dev`.
ZoneVCO → `g++ -std=c++11 -O2 -I src tests/ZoneVCO_test.cpp -o zonevco_test && ./zonevco_test` (`-v` : mesures ; groupes lançables en parallèle : `wave pitch alias click env level robust control random factory`, et `cpu` seul ; `render <dossier>` : WAV à écouter ; `factory <dossier>` : un WAV par son d'usine). VCO à zones, réglé au Launch Control ; réglages du son en JSON, pas en paramètres Rack.
Tape8 → `g++ -std=c++11 -O2 -I src tests/Tape8_test.cpp -o tape8_test && ./tape8_test [-d <dossier>] [groupe…]` (groupes lançables en parallèle, chacun avec son dossier : `grid place trip overdub clock stop punch slow errors tempo monitor edit live loop delay mix files arm gain curves auto pitch fine group loud channels simplify bounce patterns bundles view` ; `bundles` = groupes de 8 pistes, `view` = potards et boutons des lignes quand un groupe est ouvert, `src/Tape8View.hpp` ; `soak [minutes] [vitesse] [dossier] [groupes 0..3]` : 8 lignes stéréo sur la durée, environ 1,4 Go pour 10 min, 5 Go avec 3 groupes ; avec 3 groupes, vitesse 2 au plus : au-delà, Windows vide son cache d'écriture et des échantillons se perdent). Magnétophone 8 pistes avec timeline, VCV Rack seulement ; façade et `src/Tape8Layout.hpp` générés par `tools/Tape8/make_panel.py`.
Tape 8 CV → `g++ -std=c++11 -O2 -Wno-invalid-offsetof -I src tests/Tape8CV_test.cpp -o tape8cv_test && ./tape8cv_test` (plages, noms, lecture et écriture des courbes, prise d'un CV, gates, sorties, disposition de la structure de liaison). Automations en CV, à placer sous Tape8, VCV Rack seulement ; façade et `src/Tape8CVLayout.hpp` générés par `tools/Tape8CV/make_panel.py`, qui lit `src/Tape8Layout.hpp`. Liaison : `src/Tape8Link.hpp`, structure de Tape8 lue par Tape 8 CV, parfois depuis l'autre plugin : ne jamais en changer la disposition sans augmenter `VERSION`. Tape 8 CV se teste donc avec les **deux** plugins installés à jour. Dessin commun aux deux modules : `src/Tape8Ui.hpp`.
SeqFM et SeqTwine ont le même séquenceur et la même couche contrôleur (`*Seq.hpp`, `*Control.hpp`, copiés à l'identique au namespace près) : une modification se fait dans les deux. SeqSampler les suit au plus près (mêmes gestes et pages, pour une seule façon de jouer) : `SeqSamplerSeq.hpp` est dérivé de `SeqFMSeq.hpp` avec ce qui est propre au sampler (paramètres de sample, pas de SLID : potard 14 de TRIG vide), et `SeqSamplerControl.hpp` reçoit les mêmes modifications (il garde la vue SAMPLING et le pool de samples) ; une modification du séquenceur ou des gestes se reporte donc dans les trois. Leurs ajouts communs (ACCU, retour des pas aux réglages de la piste, flèche bas + potard, sens de lecture DIR, condition 1ST, chaînes de patterns, arpégiateur et page ARP, copie de pas, réinitialisation / hasard d'une page) sont testés par `tests/SeqGroove_additions.inc`, inclus par les trois tests (macros `SND_PAGE`, `SND_P1`, `SND_P2`, `SLOT_P` : page et paramètres de son verrouillables du module, case du son / sample).
Partage des contrôleurs entre modules Seq* d'un même patch : `src/CtrlSlot.hpp` (slot = template d'usine du LaunchControl, canaux 9 à 16 ; la grille suit). Dans les quatre modules Seq* ; testé par `tests/SeqSlots.inc` (SeqFM, SeqTwine, SeqSampler) et `tests/SeqTracker_test.cpp`.

Souris et clavier (VCV Rack seulement, tout sous `#if !defined(METAMODULE)`) : dans les quatre modules Seq*. Commun aux quatre : `src/SeqMouseBase.inc` (dépliage, clics, glisser, clavier, bouton des contrôleurs), `src/PanelFold.hpp`, `src/SeqFoldState.hpp`, `src/SeqMouseRing.hpp`. SeqTracker a ses gestes et son volet : `src/SeqTrackerMouse.inc` (dans `Control`), `src/SeqTrackerPanel.inc` (façade ; les lignes de l'écran se cliquent comme les pads) et `src/SeqTrackerKnobPads.inc` (texte partagé avec `midiIn()` pour garder le code MetaModule identique) ; testé dans `tests/SeqTracker_test.cpp`. Commun aux trois autres : `src/SeqMouse.inc` (inclus dans `Control` : clic = appui, clic droit = tenu, mêmes gestes que les contrôleurs), `src/SeqMousePanel.inc` (couche cliquable de la façade, volet de la grille), `src/PanelFold.hpp` (voisins poussés à l'ouverture, ramenés à la fermeture), `src/SeqFoldState.hpp` (volet gardé dans le patch), `src/SeqMouseRing.hpp` (UI → audio) ; ce qui est propre au sampler est sous `#ifdef SEQ_SAMPLING`. Une classe de même nom dans plusieurs `.cpp` doit être dans un namespace anonyme : sinon l'éditeur de liens n'en garde qu'une, sans erreur, et les autres modules lisent n'importe quoi (invisible dans les tests hors Rack : vérifier avec les modules côte à côte dans Rack). Testés par `tests/SeqMouse.inc` (inclus par les tests des trois modules) et `g++ -std=c++11 -O2 -I src tests/PanelFold_test.cpp -o panelfold_test && ./panelfold_test`. Le code MetaModule doit rester inchangé : comparer `arm-none-eabi-objdump -dr` des `.obj` des quatre modules avant / après. Même règle pour le moteur FM (`src/FMLabEngine.hpp`) : les optimisations Rack sont sous `FMLAB_FAST`.

Transport commun aux quatre modules Seq* et à BassLines : `src/SeqClock.hpp` (entrées et sorties CLK / RST / RUN, mêmes règles partout ; RUN + RST branchés = pause / reprise ; entrée PATTERN, 1 V = P1 … 8 V = P8, toutes les pistes au pas 1), testé dans les quatre suites par `tests/SeqClock.inc`. Avec le vrai moteur de Tape8 comme maître (départ, pauses, arrêt) : `g++ -std=c++11 -O2 -I src tests/SeqTape8_test.cpp -o seqtape8_test && ./seqtape8_test`. Toute modification du transport se fait là, pas dans un seul module.

## Ajouter / renommer un module

1. `src/<Module>.cpp` → définit `Model* modelX = createModel<...>("<slug>")` (variable `model<Slug>`, sinon champ `model` dans `modules.json`)
2. une entrée dans `modules.json` (en `dev` au départ), avec ses sources ; puis `python3 scripts/modules.py`
3. presets d'usine (facultatif) : `presets_src/<slug>/NN_Nom.vcvm`, enregistrés depuis Rack tels quels. `scripts/modules.py` les copie dans `presets/` (généré, hors Git) avec le slug de la variante ; Rack et le MetaModule les proposent dans le menu du module.
4. `res/<Module>.svg` (panneau). MetaModule utilise les `.png` du même nom placés à côté des SVG dans `res/`.

## Architecture

- `src/<Module>.cpp` : module + widget Rack (le « collage »). Le DSP lourd est dans des en-têtes séparés, sans dépendance à Rack : `src/*Dsp.hpp`, `src/*DSP.hpp`, `src/*Engine.hpp`, et `src/dsp/` (briques partagées : biquad, delay line, FDN, shimmer, wavetables, FastMath…).
- **Layouts générés** : `src/*Layout.hpp`, `src/*_layout.hpp`, `src/PanelLayout.hpp` (utilisé par Phrase) contiennent les positions en mm des composants, générés avec le SVG du panneau par un script Python (`make_panel.py` / `gen_panel.py`, voir `tools/<Module>/` ou les zips qui s'y trouvent). Ne pas les éditer à la main : modifier le générateur et régénérer SVG + en-tête ensemble.
- `tools/<Module>/` : archives de travail (zips de versions, notes `INTEGRATION.md`, scripts). Non compilé. Hors Git, sauf les générateurs de façade (`make_panel.py`, `gen_panel.py`, et ceux de GridsDrums et 8xScope, nommés dans `.gitignore`).
- `docs/` : guides utilisateur (FR + EN) et spécifications (`docs/Specs/`, en français, hors site).

### Écrans de module (référence : SeqSampler, validé net sur le MetaModule)
Pour un écran dessiné par le module (`Widget::draw`, NanoVG), suivre `SeqSamplerDisplay` (`src/SeqSampler.cpp`) et les règles commentées dans `src/SequencerLab.cpp` :
- **toile virtuelle de 240 px de large = pixels de l'écran MetaModule** quand il affiche l'écran du module (SeqSampler : écran 120 × 70 mm → 240 × 140 ; SequencerLab : 240 × 86). Le générateur de façade donne à `DISPLAY_SIZE` le rapport de la toile ;
- **pas de `nvgScale()`** : les fonctions de dessin (`fillRect`, `line`, `text`…) multiplient elles-mêmes les coordonnées par `S = largeur du widget / 240`. Le MetaModule ignore la transformation pour placer le texte (dessiné par des labels LVGL) ;
- **police `ShareTechMono`, texte d'au moins 10 px** (`fsz()`) : en dessous de 12 px Rack, le MetaModule l'agrandit de 1,5× ;
- **texte toujours au-dessus des formes** sur le MetaModule : ne rien compter cacher sous un aplat ;
- **couleurs de texte franches sur le MetaModule** (`tcol()`) : un texte coloré y est affiché à pleine luminosité, donc orange atténué → orange pur, ambre → jaune, noir → noir pur ; les nuances sombres sont réservées aux formes ;
- dessin en zones fixes (en-tête, zone graphique, cases des potards, pied), sans calcul lourd par image : les formes d'onde sont précalculées (crêtes par colonne ou par bloc), jamais lues échantillon par échantillon hors zoom.

### Aperçu sans module (navigateur de Rack, captures de la VCV Library)
La Library n'accepte ni image ni texte libre : la capture est l'aperçu dessiné quand `module == NULL` (celui de `Rack -t`), les textes viennent de `modules.json`. Un module à écran doit donc y montrer un état parlant. Modules Seq* : `newDemo()` (`src/SeqDemo.inc`, `src/SeqTrackerPanel.inc`) crée un vrai module hors moteur, le joue une fraction de seconde (environ 30 ms de calcul) et le montre volet ouvert ; il appartient au widget, sans fils ni MIDI. Tape8 : `demoSong()`. `Rack -t` donne donc les Seq* ouverts (53 HP) ; ces captures servent aussi en tête de leurs guides et sur l'accueil (`docs/img/Seq*_panel.png`, largeur 954). Lancer `Rack.exe` depuis son dossier d'installation.

### Potards MIDI (référence : modules Seq*)
Quand des potards MIDI absolus servent à plusieurs pages ou pistes, reprendre le rattrapage des Seq* (« value scaling » : `scaled()`, `knob()` et `knobsIn()` dans `src/SeqFMControl.hpp`), pas de saut direct ni de « pickup » (attendre que le potard recroise la valeur) :
- seul le mouvement compte : le potard agit dès le premier mouvement, sans saut. Ce qui reste à la valeur jusqu'à son extrême est réparti sur la course qui reste au potard : les deux arrivent en butée ensemble, puis restent alignés ;
- la première valeur reçue d'un potard ne sert que de position de départ (`raw[]`) ; le reste fractionnaire est gardé d'un message à l'autre (`frac[]`) ;
- inutile avec des encodeurs en mode relatif ; si le module renvoie les valeurs au contrôleur, mettre `raw[]` à la valeur envoyée.

### Site de documentation (GitHub Pages)
- **Bilingue** (plugin `mkdocs-static-i18n`, structure par suffixe) : `docs/<Slug>.md` = français (langue par défaut, à la racine du site), `docs/<Slug>.en.md` = anglais (servi sous `/en/`). Toute modification d'un guide se fait **dans les deux fichiers**. Les ancres des sommaires suivent les titres de chaque langue.
- Un guide par module, nommé d'après le slug ; en-tête commun (titre `# NOM — Guide utilisateur` / `# NAME — User Guide`, ligne `**Module : X** · N HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · …` (EN : `also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule))`), capture `img/<Slug>_panel.png` centrée en HTML brut, largeur = 0,6 × la largeur du PNG). Nouveau guide : créer les deux langues et mettre `"guide": true` dans `modules.json` ; `scripts/modules.py` s'occupe de la navigation, de l'accueil et du `manualUrl` (`https://old-but-not-too-old.github.io/NotTooOld/<Slug>/`, seulement pour les modules publiés ; les autres héritent du `manualUrl` du plugin). Les guides et captures des modules `dev` sont dans `draft_docs` : visibles avec `mkdocs serve`, absents du site publié. Chaque module publié a une capture `docs/img/<Slug>_panel.png` (vignette de l'accueil), même sans guide.
- **Les guides s'adressent d'abord aux utilisateurs de VCV Rack.** Tout ce qui concerne le MetaModule (différences, réglages par défaut, mémoire, carte SD, mapping des 12 boutons, écran…) va dans une dernière section **`## Annexe : 4ms MetaModule`** / **`## Appendix: 4ms MetaModule`**, non numérotée, placée à la fin du guide (et ajoutée au sommaire s'il y en a un). Le corps du guide ne mentionne pas le MetaModule, sauf le nom d'une option tel qu'il apparaît dans l'interface (ex. « Eco (MetaModule) »). L'ancre FR est `#annexe--4ms-metamodule` (deux tirets), l'ancre EN `#appendix-4ms-metamodule`.
- **Inspiration d'un produit existant** : la dire franchement dans l'introduction du guide (« X s'inspire du … de <marque> »), avec la mention qu'il s'agit d'une réalisation indépendante, ni affiliée à la marque ni approuvée par elle. Jamais de nom de marque ou de produit tiers dans le nom du module, sur la façade ou dans le slug (règles d'éthique de la bibliothèque VCV : pas de clone de nom, logo, façade ou disposition sans accord du propriétaire).
- Un guide décrit son module pour lui-même : pas de renvoi vers un module en dev (absent du site), ni de comparaison qui suppose de le connaître.
- Les `<img src="img/...">` en HTML brut sont justes sur GitHub mais pas sur le site (chaque page est servie dans son dossier) : le hook `docs_hooks/img_paths.py` les réécrit à la construction. Ne pas le retirer.
- `mkdocs.yml` (thème Material, `docs/Specs/` exclu du site) ; `.github/workflows/docs.yml` construit (`mkdocs build --strict`, qui vérifie aussi liens et ancres) et publie à chaque push sur `main` touchant `docs/`, `mkdocs.yml` ou `docs_hooks/`. Aperçu local (les brouillons `dev` y sont visibles) : venv `~/mkdocs-venv` (`python3 -m venv ~/mkdocs-venv && ~/mkdocs-venv/bin/pip install mkdocs-material mkdocs-static-i18n`, à créer s'il n'existe pas), puis `~/mkdocs-venv/bin/mkdocs serve` ou `mkdocs build --strict`.
- Captures de l'écran MetaModule : `docs/img/<Slug>_mm_<écran>.png`, faites avec le simulateur (`scripts/mm_screenshot.py`, patchs `.yml` écrits par un script comme `scripts/mm_sim/SequencerLab_patches.py` ; écrans de LiveDesk, avec du son et des boucles de démonstration : `scripts/mm_sim/LiveDesk_screens.py`, qui remplace le simulateur par une version de démonstration : refaire `./build.sh dev sim` après), placées dans l'annexe MetaModule du guide.
- Captures des façades : générées par Rack lui-même, dans un dossier utilisateur temporaire ne contenant que ce plugin (installer le plugin à jour d'abord) :
```
S=<dossier temporaire>; mkdir -p $S/plugins-win-x64 && cp C:/Users/cybet/AppData/Local/Rack2/plugins-win-x64/NotTooOld*.vcvplugin $S/plugins-win-x64/
"/c/Program Files/VCV/Rack2Free/Rack.exe" -u $S -t 2      # → $S/screenshots/<plugin>/<Slug>.png (NotTooOld ou NotTooOld_dev), à copier en docs/img/<Slug>_panel.png
```

### Twine (`twine/`)
Clone Plaits/Palette dans un arbre de sources figé (DSP Plaits/stmlib déjà patché). Intégré via `twine/mk/twine.cmake` (CMake) et `twine/mk/twine_pre.mk` / `twine_post.mk` (Makefile) ; ces fragments ajoutent `-DTEST` (obligatoire) et les includes `twine/dsp`, `twine/src` **uniquement** pour les fichiers Twine.
- `twine/src/generated_*`, `twine/src/twine_engines.*` et `twine/dsp/plaits/dsp/engine_config.h` sont **générés** : pour changer les banques `.syx` ou les moteurs, lancer `python3 twine/tools/regenerate.py [--syx-dir D] [--exclude F]` puis recompiler.
- Voir `twine/README.md`.
