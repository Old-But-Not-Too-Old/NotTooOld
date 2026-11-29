# BREVER - intégration et notes

## 1. Fichiers à copier dans ton plugin

```
src/Brever.cpp            module + widget (collage Rack uniquement)
src/BreverLayout.hpp      GÉNÉRÉ par tools/gen_panel.py (positions en mm)
src/dsp/*.hpp             tout le DSP, sans dépendance à Rack (C++11)
res/Brever.svg            panneau 20 HP (calques Background / Art / Components masqué)
tools/gen_panel.py        régénère le SVG + BreverLayout.hpp (python3 + matplotlib)
test/*.cpp                bancs d'essai hors Rack
```

## 2. Lignes à ajouter dans TON projet existant

`src/plugin.hpp` :
```cpp
extern Model *modelBrever;
```
`src/plugin.cpp`, dans `init(Plugin *p)` :
```cpp
p->addModel(modelBrever);
```
`plugin.json`, dans `"modules"` :
```json
{
  "slug": "Brever",
  "name": "BREVER",
  "description": "Stereo reverb with reverse pre-delay, shimmer and tilt EQ",
  "tags": ["Reverb", "Effect"]
}
```
`Makefile` : rien si tu as `SOURCES += $(wildcard src/*.cpp)`. Le DSP est header-only.

**MetaModule** : ajouter `src/Brever.cpp` aux sources de ta cible CMake, et déposer `res/Brever.svg`
dans le dossier d'assets du plugin, comme pour tes autres modules. Je n'ai pas pu consulter ici le
template CMake / `plugin-mm.json` de ton SDK 2.4.0 : reprends celui de ton projet existant.

## 3. Tests hors Rack (g++ >= 4.8, C++11)

```
cd test
g++ -std=c++11 -O2 test_dsp.cpp  -o test_dsp  && ./test_dsp      # stabilité, NaN, FM audio-rate, horloge, CPU
g++ -std=c++11 -O2 test_rt60.cpp -o test_rt60 && ./test_rt60     # RT60 vs DECAY / SIZE / ABSORB
```
Résultats actuels : tous les tests passent à 44,1 / 48 / 96 kHz. Pire cas (shimmer + modulation
ergodique + reverse + tilt + decay > 1 + FM sur SIZE) : ~95 ns/échantillon sur x86, soit ~0,45 %
d'un coeur à 48 kHz. Sur Cortex-A7 compte un facteur 10 à 20 (donc de l'ordre de 5 à 10 %) :
**ordre de grandeur à confirmer sur le matériel**.

## 4. Mappings (tous dans `BreverCore.hpp`, une seule fois par bloc de 16 échantillons)

| Paramètre | Mapping |
|---|---|
| IN LEVEL | 0..0,75 -> gain 0..1 (unité à 3 h) ; 0,75..1 -> 1..1,5 ; limiteur doux au-delà de 5 V |
| SIZE | longueurs FDN x 2^(6(s-1)) : rapport 64:1. CV non lissé (audio-rate possible) |
| SPEED | 0,5 Hz .. 256 Hz (exp). Horloge externe : ratios 1/48 .. x48, LFO borné à 256 Hz |
| DEPTH | < 0 cyclique (4 phases en quadrature), > 0 ergodique, > 0,75 shimmer +1 oct |
| PRE-DELAY | interne 7..500 ms (reverse : fenêtre 42..500 ms). Externe : 15 ratios 1/12..12/1, bornés à 5,46 s |
| TILT | -1 : graves +12 dB / aigus -24 dB ; +1 : l'inverse (shelves 300 Hz / 3 kHz) |
| ABSORB | 0..0,33 : diffusion (passe-tout 0..0,75) ; 0,33..1 : amortissement 20 kHz -> 800 Hz |
| DECAY | 0..0,85 -> gain de boucle 0..1 ; 0,85..1 -> 1..1,2 (auto-oscillation, saturation douce) |
| MIX | équi-puissance. Avec CV branché : wet = CV/5 V x potard |
| REVERSE | bouton XOR gate (hystérésis 0,5 V / 1,5 V), fondu enchaîné 10 ms |
| OUT R non câblé | OUT L = (L+R) x 0,707 |
| CV OUT | enveloppe du FDN, 0..10 V (échelle : `kEnvToVolts`) |

## 5. Réglages de charge CPU (si besoin sur MetaModule)

- `BREVER_MAX_WINDOW_S` (FdnReverb.hpp, défaut 5,46) : 2,73 divise par 2 la RAM du buffer reverse (2 Mo -> 1 Mo).
- `Core::kBlock` (16) : passer à 32 divise encore le coût des calculs de contrôle.
- Le shimmer ne coûte que si DEPTH > 0,75 ; la saturation interne que si DECAY > ~0,83.
- `-DBREVER_HERMITE` : interpolation cubique des lignes FDN (plus chère, légèrement plus claire).
- Si la queue est trop « granuleuse » : passer le FDN à 8 lignes (Hadamard 8x8).

## 6. Points que je n'ai PAS pu vérifier ici

- Compilation contre le vrai SDK Rack 2.6.6 / MetaModule 2.4.0 : `Brever.cpp` a été contrôlé
  syntaxiquement contre un faux Rack minimal ; le DSP, lui, est compilé et testé en réel.
- Rendu NanoSVG : aucun moteur de rendu SVG disponible ici. `res/preview.png` est un aperçu
  matplotlib approximatif. Le SVG n'utilise que rect/circle/line/path (M L Q C A Z), sans clip-path,
  filtre, dégradé, `<text>` ni CP2A.
- `VCVLightLatch` sur MetaModule : si ton SDK ne le gère pas, remplacer par un bouton à LED supporté
  (le `REVERSE_LIGHT` reste piloté par le module).
- `helper.py` de Rack : il attend un calque nommé `components`; ici le calque s'appelle `Components`
  (id `components`). Si ton script est sensible à la casse, renomme le label dans `gen_panel.py`.
- Les tables `kClockRatios` / `kSpeedRatios` sont définies dans le header : OK tant que seul
  `Brever.cpp` inclut `BreverCore.hpp` (une seule unité de compilation).
