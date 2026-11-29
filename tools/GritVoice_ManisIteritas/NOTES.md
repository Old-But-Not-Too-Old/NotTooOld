# GritVoice : intégration et réglages

## 1. Intégration dans ton projet

**plugin.hpp**
```cpp
extern Model* modelGritVoice;
```

**plugin.cpp** (dans `init`)
```cpp
p->addModel(modelGritVoice);
```

**plugin.json** (dans `modules`)
```json
{
  "slug": "GritVoice",
  "name": "GritVoice",
  "description": "Voix industrielle percussive : additive / pitch-env / PM + folder + LPF",
  "tags": ["Oscillator", "Waveshaper", "Synth voice"]
}
```

**Build**
- Ajouter `src/GritVoice.cpp` à la liste des sources (Makefile Rack, ou `CMakeLists.txt` du metamodule-plugin-sdk).
- Copier `res/GritVoice.svg` dans le dossier de panels de ton plugin.
- Le MetaModule SDK convertit le SVG du panel pendant le build : à vérifier sur ta chaîne.
- Convertir les `<text>` du SVG en chemins (Inkscape : Chemin > Objet en chemin) avant de builder pour MetaModule, car le texte SVG n'y est pas garanti.
- Ne pas toucher aux flags `-O3`/`-Ofast` : le SDK MetaModule les définit déjà.

## 2. Ce qui est implémenté

| Contrôle | Effet |
|---|---|
| PITCH | ±2 oct (+ V/OCT) |
| MODE | 0 Skin (6 sinus harmoniques, 1/k), 1 Liquid (idem plus clair, avec enveloppe de pitch +3 oct), 2 Metal (2 chaînes PM à 3 opérateurs, ratios inharmoniques) |
| FOLD | Gain du wavefolder triangulaire (et indice PM en Metal) |
| DEPTH | Désaccord pseudo-aléatoire lent par partiel (chorus massif) |
| DECAY | 4 ms à ~2 s, au-delà de 97 % : drone (enveloppe = 1) |
| LPF | SVF 2 pôles, fc = f0 × 2^(7.5·lpf − 1.5), suit le pitch |
| BASH | Bipolaire : enveloppe vers FOLD, DEPTH et LPF |
| CV | 0–10 V = 0–100 % sur FOLD, DEPTH, DECAY, LPF |
| Sorties | AUDIO (±5 V) et ENV (0–10 V) |

Écarts par rapport aux specs :
- Pas d'entrée CV PITCH séparée de V/OCT (redondante).
- La compensation de volume est simplifiée : le folder borne déjà la sortie à ±1, et la compensation est légère.

## 3. Charge CPU

Par échantillon :
- 6 lectures de table interpolées
- 1 folder (floor + abs)
- 1 SVF
- 1 enveloppe

Tous les 16 échantillons : `exp2f` ×2–3, `tanf` ×1 (`expf` seulement quand DECAY change).

Estimation à la louche : quelques cycles par octet de code, donc un coût très faible sur Cortex-A7. **À mesurer sur le hardware** (utiliser le CPU meter du MetaModule).

Leviers si besoin, par ordre d'efficacité :
1. `CTRL_RATE` 16 à 32 ou 64 (`GritDSP.hpp`).
2. `SINE_N` 1024 à 512 (interpolation linéaire, légère perte de pureté, peu audible dans ce contexte).
3. `NUM_PARTIALS` : si tu réduis, adapter aussi `processPM` (qui suppose 2×3).
4. Remplacer `tanf` par une approximation, par exemple `g ≈ x·(1 + x²/3)` pour fc basse. Optimisation à faire après mesure.

## 4. À vérifier à la première compilation

- `CKSSThree` : vérifier que l'orientation du switch correspond à l'ordre Skin / Liquid / Metal du SVG (sinon inverser les labels).
- Que les widgets `RoundBlackKnob`, `PJ301MPort` et `CKSSThree` sont exposés par `componentlibrary.hpp` de ton SDK MetaModule. Sinon, utiliser ceux fournis par le SDK.
- `inline const SineTable gSine` demande C++17 ou plus.

## 5. Évolutions possibles

- Entrée CV pour MODE.
- Reset de phase au trigger, pour des kicks plus constants.
- Oversampling ×2 sur le folder (coûteux ; à tester seulement si l'aliasing gêne).
