# Clap — Spécifications (v0.3, DSP calibré)

# Contexte

Module de synthèse de clap (claquement de mains) pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- SDK VCV Rack 2.6.x, SDK MetaModule 2.4.x, C++11.
- Composants standards uniquement (RoundBlackKnob, Trimpot, CKSS, CKSSThree, bouton poussoir, PJ301M, LEDs). Pas de widget NanoVG custom.
- Même organisation que Kick1 : `src/Clap.cpp` (collage Rack) + `src/ClapDsp.hpp` (DSP pur C++, sans dépendance Rack, testable hors Rack) + `src/ClapLayout.hpp` (généré avec le SVG).
- Slug et nom : **`Clap`** / **Clap**. Description `plugin.json` : *« Analog-style hand clap, classic 80s drum machine character »* (pas de « 909 », « TR » ni « Roland » : marques déposées).

# Principes généraux, résultats attendus

1. **Son par défaut = TR-909, le plus fidèle possible.** Tous les potentiomètres en position par défaut (Init / double-clic) doivent restituer le clap de la TR-909 : même nombre d'impacts, même espacement, même forme d'enveloppe, même couleur de filtre, même rapport salve/queue, même durée de queue. C'est le critère d'acceptation n°1 (cf. « Calibrage »).
2. **Module souple autour de cette référence.** Chaque élément du modèle est réglable pour aller vers d'autres sonorités : clap sec type 808, clap « foule », bruit accordé, effets (flam long, nappe de bruit).
3. **Jouable en modulation** : CV sur les paramètres principaux, entrée d'accent, entrée de choke.
4. **Mono, une seule sortie audio.**
5. **Léger en CPU** : 1 générateur de bruit + 2 filtres biquad + enveloppes. Aucune allocation dans `process()`.

# Modèle sonore

```
 Bruit A ─► BP (Tone, Reso)                      ─► VCA ◄─ Env. salve ─┐
                                                                         ├─► Mix ─► Drive ─► Level ─► OUT
 Bruit B ─► BP (Tone × 0.745, Reso × 1.2) ─► HP  ─► VCA ◄─ Env. queue ─┘
```

- **Salve (burst)** : N impacts à attaque instantanée et décroissance **exponentielle** (pas en dent de scie linéaire : les enregistrements montrent une pente constante en dB, environ -2,5 dB/ms), espacés régulièrement. Cela imite plusieurs mains qui ne frappent pas exactement ensemble.
- **Queue (tail)** : démarre sur le **dernier impact** de la salve (confirmé par les enregistrements : entre les premiers impacts le niveau retombe à -20 dB, aucune queue n'est présente). Elle est la somme de :
  - une « bosse » rapide u/τf·e^(1-u/τf), qui culmine ~6 ms après le dernier impact (deux passe-bas d'ordre 1 en cascade) ;
  - une décroissance exponentielle lente (τ ≈ 50 ms), réglée par DECAY.
- Chaque voie a sa propre source de bruit (bruits indépendants : salve et queue s'additionnent en puissance, comme dans le modèle ajusté).
- **Filtre de queue** : passe-bande suivi d'un passe-haut d'ordre 2 (« voicing »), nécessaire pour reproduire le flanc grave raide de la queue (~16 dB/oct). En mode HP ou LP, ce passe-haut est désactivé.

## Fidélité 909 : valeurs calibrées
Calibrage fait sur deux enregistrements de clap TR-909 (`tools/Clap/Clap 9x9 Color 01.wav` et `02.wav`, 44.1 kHz / 24 bits), par ajustement numérique de l'enveloppe (fenêtres de 2 ms) et du spectre (bandes de 1/3 d'octave). Valeurs dans `namespace clap::cal` de `src/ClapDsp.hpp`.

| Élément | Mesuré sur les références | Valeur par défaut |
|---|---|---|
| Impacts | 4, niveaux égaux (±1 dB) | CLAPS = 4 |
| Espacement | 8 à 12 ms, moyenne 9,75 ms (irrégulier) | SPREAD = 10 ms, régulier |
| Décroissance d'un impact | exponentielle, τ = 3,8 ms | SNAP = 19 ms (= 5τ, temps à -43 dB) |
| Filtre salve | passe-bande 1354 Hz, Q 1,28 (erreur 1,5 dB) | TONE = 1350 Hz, RESO = 1,3 |
| Filtre queue | passe-bande 1006 Hz Q 1,56 + passe-haut 490 Hz Q 0,84 (erreur 0,4 dB) | 0,745 × TONE, Q × 1,2, HP à 0,49 × f queue |
| Queue, bosse rapide | crête 0,253 (≈ -12 dB / impact) à 5,9 ms | τf = 0,118 × τ lente |
| Queue, partie lente | départ 0,237 (≈ -12,5 dB), τ = 50 ms | DECAY = 250 ms (= 5τ, temps à -43 dB) |
| Équilibre salve / queue | celui ci-dessus | MIX = 50 % |
| Accent | non mesuré (pas d'enregistrement accentué) | +6 dB à ACCENT 100 % |

Résultat : l'enveloppe du réglage Init s'écarte de chaque enregistrement de 4,6 à 5,3 dB RMS, autant que les deux enregistrements entre eux (5,4 dB) ; centroïdes et durées à ±15 %.

## Calibrage (critère d'acceptation)
1. Enregistrements de référence d'un clap TR-909 dans `tools/Clap/` : uniquement pour la mesure, **non distribués** avec le plugin (ne pas les ajouter aux paquets `dist/` ni au `.mmplugin`).
2. Script Python (`tools/Clap/analyze.py`, mode d'emploi dans `tools/Clap/README.md`) qui mesure sur la référence et sur le rendu du DSP (`ClapDsp.hpp` compilé en test hors Rack) :
   - instants et amplitudes des pics de la salve (nombre d'impacts, espacement) ;
   - pente de décroissance de chaque impact (-20 dB) et de la queue (-43 dB) ;
   - spectre moyen de la salve et de la queue (fréquence centrale, largeur de bande) ;
   - rapport d'énergie salve / queue.
3. Ajuster les valeurs par défaut jusqu'à des écarts faibles (ordre de grandeur : ±1 ms sur l'espacement, ±10 % sur les décroissances, ±1/3 d'octave sur la fréquence centrale), puis validation à l'oreille en A/B.

# Fonctionnalités

## Déclenchement
- Entrée **TRIG** (Schmitt 0.1 V / 1 V, `dsp::SchmittTrigger`). Un nouveau trig redémarre l'enveloppe (pas de polyphonie ; rampe anti-clic de ~1 ms si la queue sonne encore).
- Entrée **ACCENT** (gate) : si haute au moment du trig, la frappe est accentuée.
- Entrée **CHOKE** (trig) : coupe le son en cours (salve et queue) avec une rampe rapide (~2 ms, sans clic). Usage typique : brancher le trig d'une autre voix pour qu'elle coupe le clap.
- Bouton poussoir **MANUAL** : déclenche à la main (pratique sur MetaModule pour régler sans séquenceur).
- LED à côté de TRIG qui suit l'enveloppe de sortie.

## Section BURST (la salve)
| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **CLAPS** (nombre d'impacts) | 1 à 8 (cranté) | 909 (4) | oui + atténuverteur |
| **SPREAD** (espacement entre impacts) | 2 ms à 40 ms (exponentiel) | 909 (10 ms) | oui + atténuverteur |
| **HUMANIZE** (variation aléatoire du timing et de l'amplitude de chaque impact) | 0-100 % | 0 % | oui + atténuverteur |
| **SNAP** (décroissance de chaque impact, temps à -43 dB) | 2 ms à 60 ms (exponentiel) | 909 (19 ms) | non |

- À HUMANIZE = 0 (défaut, fidèle 909), la salve est identique à chaque frappe. Au-delà, chaque frappe diffère légèrement (plus vivant, effet « foule »).
- Le dernier impact est celui qui enchaîne sur la queue.
- CLAPS = 1 → un seul impact suivi de la queue (clap « mono-main »).

## Section TONE (filtrage)
| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **TONE** (fréquence centrale du filtre de salve) | 300 Hz à 6 kHz (exponentiel) | 909 (1350 Hz) | **V/Oct**, sans atténuverteur |
| **RESO** (Q du filtre de salve) | 0.5 à 8 | 909 (1.3) | non |
| **MODE** (switch 3 positions) | BP / HP / LP | BP | — |

- Le CV TONE en V/Oct permet d'« accorder » le clap, surtout avec RESO élevé (bruit à hauteur définie, joué depuis un séquenceur).
- Le filtre de queue suit TONE (× 0,745) et RESO (× 1,2). MODE s'applique aux deux voies ; le passe-haut de « voicing » de la queue n'est actif qu'en mode BP.

## Section TAIL (queue)
| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **DECAY** (durée de la queue, temps à -43 dB de la partie lente) | 20 ms à 2 s (exponentiel) | 909 (250 ms) | oui + atténuverteur |
| **MIX** (équilibre salve ↔ queue) | 0-100 % | 909 (50 %) | oui + atténuverteur |

- MIX = 0 % : salve seule (sec). 50 % : équilibre 909. 100 % : queue seule, remontée de +9,5 dB pour rester audible (nappe de bruit enveloppée).
- La bosse rapide de la queue suit DECAY (τf = 0,118 × τ lente), pour garder la forme 909 à toutes les durées.

## Section OUTPUT
| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **DRIVE** (saturation douce tanh) | 0-100 % | 0 % | non |
| **ACCENT** (quantité d'accent) | 0-100 % | 100 % (+6 dB) | non |
| **LEVEL** | 0-100 % | 80 % | non |

- **ACCENT** : une frappe accentuée est plus forte (jusqu'à +6 dB). Non calibré faute d'enregistrement accentué : à revoir si on en obtient un (l'accent 909 modifie peut-être aussi la couleur).

## Entrées / sorties (récapitulatif)
- **Entrées (9)** : TRIG, ACCENT, CHOKE, CV CLAPS, CV SPREAD, CV HUMANIZE, V/OCT TONE, CV DECAY, CV MIX.
- **Sortie (1)** : **OUT**, mono, ±5 V nominal.

# Contraintes DSP

- Bruit : xorshift32, pas de `random::normal()` dans la boucle audio. À HUMANIZE = 0, la salve ne dépend d'aucun tirage aléatoire (seul le bruit lui-même est aléatoire).
- Filtres : 3 biquads RBJ (salve BP, queue BP + HP), définis dans `ClapDsp.hpp` ; coefficients recalculés seulement quand TONE/RESO/MODE changent (ou à cadence réduite, ex. tous les 16 échantillons, si modulés par CV).
- Enveloppes : décroissances par multiplication (pas de `exp()` par échantillon) ; la bosse de queue = compteur linéaire × exponentielle.
- Paramètres CLAPS / SPREAD / HUMANIZE lus au moment du trig (la salve en cours n'est pas modifiée) ; TONE, DECAY, MIX suivent le CV en continu.
- Indépendant du sample rate (44.1 → 96 kHz) : toutes les durées en secondes, recalcul sur `onSampleRateChange`.
- Cible CPU MetaModule : du même ordre que Kick1, voire moins.

# Panneau

**10 HP**, généré par `tools/Clap/make_panel.py` (Python + Inkscape) : `res/Clap.svg` (texte converti en contours), `res/Clap.png` (95 × 240 px, MetaModule) et `src/ClapLayout.hpp` (positions en mm, `namespace clap_layout`). Ne pas éditer ces trois fichiers à la main : modifier le script et le relancer.

| Zone | Contenu |
|---|---|
| Rangée 1 (gros boutons) | CLAPS, SPREAD, SNAP |
| Rangée 2 | TONE, RESO, MODE (switch 3 positions : BP en bas, HP, LP en haut) |
| Rangée 3 | DECAY, MIX, LEVEL |
| Rangée 4 (petits boutons) | HUMANIZE, DRIVE, ACCENT, bouton **HIT** (déclenchement manuel) |
| Zone CV | atténuverteur + jack : CLAPS, SPREAD, HUMAN. / DECAY, MIX ; jack V/OCT (TONE) sans atténuverteur |
| Zone I/O | TRIG (+ LED d'enveloppe), ACC, CHOKE, OUT (encadré orange) |

Composants Rack standards : RoundBlackKnob, RoundSmallBlackKnob, Trimpot, CKSSThree, VCVButton, PJ301MPort, SmallLight.

# Presets suggérés
| Preset | Réglage |
|---|---|
| Init (classic 80s clap) | valeurs par défaut = 909 |
| Dry 808-ish | CLAPS 3, SPREAD 8 ms, DECAY court, TONE plus haut |
| Big Room | CLAPS 5, HUMANIZE 40 %, DECAY 600 ms |
| Crowd | CLAPS 8, SPREAD 25 ms, HUMANIZE 100 % |
| Noise Tom | MODE BP, RESO 8, TONE bas, DECAY 400 ms |

# Intégration (5 endroits, cf. `CLAUDE.md`)
1. `src/Clap.cpp` → `Model* modelClap = createModel<Clap, ClapWidget>("Clap");`
2. `src/plugin.hpp` / `src/plugin.cpp`
3. `plugin.json` et `plugin-mm.json`
4. `CMakeLists.txt` (ajouter `src/Clap.cpp` explicitement)
5. `res/Clap.svg` + `res/Clap.png`
