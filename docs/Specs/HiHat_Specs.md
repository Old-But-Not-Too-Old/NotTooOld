# HiHat — Spécifications (v0.2, DSP calibré)

# Contexte

Module de hi-hat (charleston fermée **CH** + ouverte **OH**) pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- SDK VCV Rack 2.6.x, SDK MetaModule 2.4.x, C++11.
- Composants standards uniquement (RoundBlackKnob, RoundSmallBlackKnob, CKSS, VCVButton, PJ301M, LEDs). Pas de widget NanoVG custom.
- Même organisation que Clap : `src/HiHat.cpp` (collage Rack) + `src/HiHatDsp.hpp` (DSP pur C++, sans dépendance Rack, testable hors Rack) + `src/HiHatLayout.hpp` (généré avec le SVG).
- Slug et nom : **`HiHat`** / **Hi-Hat**. Description `plugin.json` : *« Closed + open hi-hat, classic 80s drum machine character, with choke »* (pas de « 909 », « TR » ni « Roland » : marques déposées).

# Principes généraux, résultats attendus

1. **Son par défaut = hi-hats TR-909, le plus fidèle possible.** Tous les potentiomètres en position par défaut (Init / double-clic) doivent restituer la CH et l'OH de la TR-909 : mêmes partiels métalliques, même couleur spectrale, même forme d'enveloppe, même grain numérique. C'est le critère d'acceptation n°1 (cf. « Calibrage »).
2. **Aucun échantillon embarqué.** Sur la 909, les hi-hats sont des échantillons 6 bits en ROM (propriété de Roland). Le module ne contient ni ne lit aucun échantillon : le son est **synthétisé** à partir d'un modèle dont les paramètres ont été mesurés sur des enregistrements (fréquences et niveaux de partiels, enveloppes, spectre).
3. **Les paramètres classiques d'un hi-hat** : TUNE, DECAY, LEVEL par son, VÉLOCITÉ par son (CV), ACCENT commun, plus des réglages de couleur (TONE, METAL, GRIT) pour sortir du 909.
4. **Comportement 909 de la paire** : une frappe CH coupe (« choke ») l'OH en cours. Désactivable.
5. **Trois sorties** : CH, OH, MIX (CH + OH).
6. **Léger en CPU** (cible MetaModule) : aucune allocation dans `process()`, une voix inactive ne coûte rien.

# Mesures sur la 909 (références)

Six enregistrements dans `tools/Hihat/` (44,1 kHz / 24 bits, mono), **non distribués** (`/tools` est hors dépôt et hors paquets `dist/` / `.mmplugin`) :

| Fichier | Son | Remarque |
|---|---|---|
| `HHC 9x9 Clean 02.wav` | CH | référence CH principale |
| `HHC 9x9 MPC 05.wav` | CH | même échantillon (corrélation 0,76), decay plus long |
| `HHC 9x9 MPC 02.wav` | CH | même échantillon **ré-échantillonné ×0,892** (≈ −2 demi-tons) : tous les pics décalés du même rapport |
| `HHO 9x9 Clean.wav` | OH | coupé vers 200 ms (fondu de l'enregistrement) |
| `HHO 9x9 Color 01.wav` | OH | decay le plus long |
| `HHO 9x9 Color 02.wav` | OH | accord +0,7 % |

Constats (outils `tools/Hihat/analyze.py` et `fit_partials.py`) :
- **CH et OH sont deux échantillons différents** (partiels distincts, corrélation faible) : deux tables de partiels.
- **Son tonal, métallique** : 24 partiels inharmoniques stables d'un enregistrement à l'autre, émergeant de 9 à 22 dB du bruit. CH : pics principaux 4622, 6284, 5450, 5345, 7943 Hz. OH : 1442 Hz dominant, puis 7466, 3734, 3537, 6644 Hz.
- **Spectre global** : plat de 4 à 12 kHz, environ −12 dB entre 300 Hz et 2,5 kHz, −10 dB à 16 kHz. Centroïde 4,2 à 7,4 kHz.
- **Enveloppe CH** : quasi exponentielle, −0,3 à −0,46 dB/ms (≈ 150 ms jusqu'à −60 dB pour Clean 02).
- **Enveloppe OH** : plateau d'environ 20 ms, puis −0,09 à −0,18 dB/ms selon le réglage DECAY de l'enregistrement.
- **Décroissance propre des partiels** relative à l'ensemble faible (±0,05 dB/ms), sauf les partiels graves de la CH (−0,15 dB/ms à 597 Hz).
- **Transitoire** : les 10 premières ms ont plus de bas-médium (300-400 Hz à −8 dB au lieu de −18 dB ensuite).
- **TUNE = vitesse de lecture** : la version MPC 02 montre que transposer un hat 909 revient à multiplier toutes les fréquences par le même rapport. C'est la loi retenue pour TUNE.

# Modèle sonore

Une voix par son (CH, OH), même structure, tables calibrées différentes :

```
 Partiels (24 sinus, freq × TUNE, décroissance propre) ─┐
 Bruit blanc ─► HP ─► LP (fréquences × TUNE)            ├─► × env. « échantillon » ─► GRIT (quantif. 6 bits,
 Clic (bruit, τ ≈ 1-2 ms) ──────────────────────────────┘                              option S&H horloge × TUNE)
                                                                                       ─► VCA (hold + exp, DECAY)
                                                                                       ─► TONE (LP / HP) ─► × vélocité × accent × LEVEL ─► sortie
```

- **Source** : somme des partiels (table `hihat::cal`, amplitudes et décroissances relatives mesurées) + bruit filtré (couleur et proportion calibrées) + clic d'attaque. Le dosage partiels ↔ bruit est le réglage **METAL**.
- **Déterministe comme une ROM** : phases initiales des partiels fixes et graine du bruit réinitialisée à chaque frappe. Deux frappes identiques donnent exactement le même son (comme la lecture d'un échantillon). Un nouveau trig redémarre la voix (comme la 909).
- **Grain numérique (GRIT)** : quantification de la source à N bits **avant** le VCA, comme le DAC de la 909 : plus la source décroît, plus elle utilise peu de pas et plus le grain s'entend dans la queue. Défaut = 6 bits. Au-delà, réduction de l'horloge d'échantillonnage (sample & hold à une horloge × TUNE, sans anti-repliement, comme un vieux sampler).
- **Enveloppe** : la décroissance totale (réglée par DECAY) est répartie entre la source (décroissance naturelle de l'« échantillon », plafonnée à une valeur calibrée) et le VCA (le reste). Quand la source atteint −18 dB (`cal::SRC_FLOOR`), elle ne décroît plus et le VCA prend toute la pente : un DECAY long garde un grain 6 bits régulier au lieu de passer sous le dernier pas du quantificateur et de s'arrêter net. Phase de maintien (hold) calibrée au début : 3 ms CH, 8,6 ms OH.
- **TUNE** multiplie les fréquences des partiels, les filtres du bruit et l'horloge GRIT (loi « vitesse de lecture »). La durée n'est **pas** modifiée par TUNE (elle reste réglée par DECAY, contrairement à un sampler).

# Fonctionnalités

## Déclenchement
- Entrées **CH TRIG** et **OH TRIG** (Schmitt 0,1 V / 1 V).
- Boutons poussoirs **CH** et **OH** : déclenchement manuel (pratique sur MetaModule).
- **CHOKE** (interrupteur 2 positions, défaut ON = 909) : une frappe CH coupe l'OH en cours avec une rampe de ~2 ms (sans clic). OFF : les deux sons se superposent. Trigs CH et OH sur le même échantillon avec CHOKE ON : la CH l'emporte (l'OH est déclenchée puis coupée aussitôt, comme sur la 909).
- LED à côté de chaque bouton, suivant l'enveloppe du son.

## Vélocité et accent
- Entrées **CH VEL** et **OH VEL** (0 à 10 V), lues au moment du trig. **Non branchée = 10 V = frappe 909 normale** (le son par défaut).
- Effet de la vélocité v (0..1) : gain = v^1,5 (≈ −27 dB à v = 0,1) et son plus sombre aux faibles vélocités (fréquence du passe-bas TONE × (0,35 + 0,65·v), ≈ −1,5 octave à v = 0). À v = 1 aucun effet : son 909 exact.
- Entrée **ACCENT** (gate, commune) : si haute au moment du trig, la frappe est accentuée de 0 à +6 dB selon le bouton **ACCENT** (défaut 100 % = +6 dB, comme Clap). Non calibré (pas d'enregistrement accentué).

## Contrôles par son (CH et OH)
| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **TUNE** | −12 à +12 demi-tons (continu) | 0 (909) | **V/Oct**, s'ajoute au bouton |
| **DECAY** (temps jusqu'à −60 dB) | CH : 20 ms à 1 s ; OH : 60 ms à 4 s (exponentiel) | 909 : CH 162 ms, OH 357 ms | oui, 1 V = 10 % de la course |
| **LEVEL** | 0-100 % | 80 % | non |

## Contrôles communs
| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **TONE** | −100 % à +100 % | 0 (909, neutre) | < 0 : passe-bas de 20 kHz à 1,5 kHz (plus sombre) ; > 0 : passe-haut de 20 Hz à 6 kHz (plus fin) |
| **METAL** | 0-100 % | 50 % (909) | < 50 % : moins de partiels, plus de bruit (souffle type hats analogiques) ; > 50 % : plus de partiels, plus « cloche » |
| **GRIT** | 0-100 % | 50 % (909 = 6 bits) | 0 % : source propre (flottant) ; 0 → 50 % : 16 → 6 bits ; 50 → 100 % : 6 → 3 bits et horloge de la pleine fréquence à 8 kHz × TUNE |
| **ACCENT** | 0-100 % | 100 % (+6 dB) | quantité d'accent |

## Entrées / sorties (récapitulatif)
- **Entrées (9)** : CH TRIG, OH TRIG, CH VEL, OH VEL, ACCENT, CH TUNE (V/Oct), OH TUNE (V/Oct), CH DECAY CV, OH DECAY CV.
- **Sorties (3)** : **CH**, **OH**, **MIX** (CH + OH après LEVEL, choke appliqué), mono, ±5 V nominal.

# Contraintes DSP

- Partiels : oscillateurs en quadrature (rotation complexe, 4 multiplications), renormalisés au rythme de contrôle ; partiels au-dessus de 0,45 × fs coupés. Amplitudes relatives mises à jour au rythme de contrôle.
- Bruit : xorshift32 (graine réinitialisée à chaque frappe). Filtres : biquads RBJ, coefficients recalculés seulement quand TUNE / TONE changent (rythme de contrôle, tous les 16 échantillons).
- Enveloppes : décroissance par multiplication (pas de `exp()` par échantillon).
- TUNE et DECAY suivent le CV en continu ; vélocité, accent lus au trig.
- Indépendant du sample rate (44,1 → 96 kHz) : toutes les durées en secondes, recalcul sur changement de fréquence d'échantillonnage.
- Coût : 2 voix × (24 partiels + 2 biquads de bruit + 2 biquads TONE). Une voix éteinte (sous −90 dB) ne calcule rien.

# Calibrage (critère d'acceptation)

1. Valeurs dans `namespace hihat::cal` de `src/HiHatDsp.hpp` ; tables de partiels produites par `tools/Hihat/fit_partials.py`.
2. `tools/Hihat/hihat_render.cpp` (compilé hors Rack) : tests automatiques + rendu WAV d'un réglage.
3. `tools/Hihat/analyze.py ref.wav rendu.wav` compare : enveloppe (fenêtres 2 ms), temps à −20 / −40 dB, pentes, bandes de tiers d'octave sur 0-10 / 10-40 / 40-150 ms, centroïde.
4. Tolérances visées : écart d'enveloppe et de bandes du même ordre que l'écart entre deux enregistrements de référence du même son ; pics des partiels à ±0,5 %.
5. Validation finale à l'oreille en A/B.

## Valeurs calibrées (décembre 2026)

`chCal()` / `ohCal()` dans `src/HiHatDsp.hpp` ; tables `CH_PARTIALS` / `OH_PARTIALS` (24 partiels chacune) dans `hihat::cal`.

| Élément | CH | OH |
|---|---|---|
| Référence d'enveloppe | Clean 02 | Color 02 |
| Références de spectre | Clean 02, MPC 05 | Clean, Color 01, Color 02 |
| Partiels / bruit (RMS) | 1 / 1,02 | 1 / 1,09 |
| Bruit : HP, LP (Q) | 6594 Hz (0,66), 4554 Hz (0,54) : bosse large vers 5 kHz | 4391 Hz (0,34), 10,1 kHz (0,50) |
| Plancher blanc sous le bruit | 0,255 | 0,423 |
| Clic : niveau, τ, BP (Q) | 0,665, 1,36 ms, 188 Hz (0,55) | 0,437, 2,3 ms, 814 Hz (0,80) |
| Hold | 3 ms | 8,6 ms |
| Décroissance naturelle de la source | 0,12 dB/ms | 0,09 dB/ms |
| DECAY par défaut (−60 dB) | 162 ms | 357 ms |
| Niveau source → quantificateur | pic ≈ 0,95 pleine échelle (pas d'écrêtage) | idem |

## Résultats

Écarts moyens (|dB|) entre le rendu et les enregistrements, avec `analyze.py` :

| Rendu | Référence | Enveloppe | Bandes 0-10 / 10-40 / 40-150 ms |
|---|---|---|---|
| CH Init | Clean 02 | 1,7 dB | 3,3 / 2,2 / 2,8 dB |
| CH DECAY 205 ms | MPC 05 | 4,2 dB | 3,0 / 2,4 / 2,3 dB |
| CH TUNE −2, DECAY 125 ms | MPC 02 (ré-échantillonné) | 2,5 dB | 3,4 / 2,7 / 3,6 dB |
| OH Init | Color 02 | 1,2 dB | 2,3 / 2,6 / 2,5 dB |
| OH DECAY 600 ms | Color 01 | 4,9 dB | 2,3 / 3,1 / 3,4 dB |
| *(entre références)* | CH Clean 02 / MPC 05 | *8,2 dB* | *3,0 / 2,9 dB* |
| *(entre références)* | OH, 3 paires | *4,6 à 11,8 dB* | *1,0 à 3,1 dB* |

Les écarts de spectre sont du même ordre que ceux qui séparent les enregistrements entre eux : critère atteint. Les trois autres enregistrements sont reproduits avec les seuls boutons DECAY et TUNE, ce qui valide aussi la loi « vitesse de lecture » de TUNE.
Reste à faire : validation à l'oreille en A/B, et calibrage de l'accent si l'on obtient des frappes accentuées.

CPU : 0,44 % d'un cœur de PC de bureau avec les deux voix actives (≈ 90 ns par échantillon), voix éteintes gratuites.

# Panneau

**12 HP**, généré par `tools/Hihat/make_panel.py` (Python + Inkscape) : `res/HiHat.svg` (texte converti en contours), `res/HiHat.png` (MetaModule, 240 px de haut) et `src/HiHatLayout.hpp` (positions en mm, `namespace hihat_layout`). Ne pas éditer ces trois fichiers à la main.

| Zone | Contenu |
|---|---|
| Colonne gauche (CH) | TUNE, DECAY, LEVEL, bouton CH + LED |
| Colonne centrale (commun) | TONE, METAL, GRIT, ACCENT (petit), interrupteur CHOKE |
| Colonne droite (OH) | TUNE, DECAY, LEVEL, bouton OH + LED |
| Zone CV | V/OCT CH, DECAY CH, DECAY OH, V/OCT OH ; VEL CH, ACC, VEL OH |
| Zone I/O | CH TRIG, OH TRIG ; sorties CH, OH, MIX (encadré orange) |

Même style visuel que Clap (fond sombre, titre orange, zones CV / I/O en bas).

# Presets suggérés
| Preset | Réglage |
|---|---|
| Init (classic 80s hats) | valeurs par défaut = 909 |
| Long open | OH DECAY 600 ms (≈ « HHO Color 01 ») |
| Tight | CH DECAY 60 ms, OH DECAY 200 ms, TONE +20 % |
| Lo-fi | GRIT 85 %, TUNE −3 |
| Analog-ish | METAL 15 %, GRIT 0 %, TONE −15 % |
| Bells | METAL 100 %, OH DECAY 2 s, TUNE −7 |

# Intégration (5 endroits, cf. `CLAUDE.md`)
1. `src/HiHat.cpp` → `Model* modelHiHat = createModel<HiHat, HiHatWidget>("HiHat");`
2. `src/plugin.hpp` / `src/plugin.cpp`
3. `plugin.json` et `plugin-mm.json`
4. `CMakeLists.txt` (ajouter `src/HiHat.cpp` explicitement)
5. `res/HiHat.svg` + `res/HiHat.png`
