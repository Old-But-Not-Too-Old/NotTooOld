# Seq185 — Spécifications (v0.1)

# Contexte

Séquenceur pas-à-pas à 8 étages pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`), **inspiré du RYK Modular M185** (lui-même héritier du séquenceur 185 du System-100M) : chaque étage joue sa note pendant un **nombre d'impulsions d'horloge** (COUNT, 1 à 8) avec un **mode de gate** propre (8 modes). C'est ce couple COUNT + GATE MODE qui crée des rythmes et des longueurs de boucle variables avec seulement 8 notes.

- SDK VCV Rack 2.6.x, SDK MetaModule 2.4.x, C++11.
- Composants standards uniquement (RoundBlackKnob, RoundSmallBlackKnob, Trimpot, VCVSlider, CKSS / CKSSThree, VCVButton, VCVLightLatch, PJ301M, LEDs). Pas de widget NanoVG custom.
- Même organisation que HiHat / Clap : `src/Seq185.cpp` (collage Rack) + `src/Seq185Engine.hpp` (moteur pur C++, sans dépendance Rack, testable hors Rack) + `src/Seq185Layout.hpp` (généré avec le SVG par `tools/Seq185/make_panel.py`).
- Slug et nom : **`Seq185`** / **Seq 185**. Description `plugin.json` : *« 8-stage pulse-count sequencer: per-stage repeats and gate modes, glide, quantizer, A/B split »* (pas de « RYK » ni « M185 » : marque et nom de produit).

Référence : manuel utilisateur RYK M185 (firmware V4). Le hardware cache beaucoup de fonctions dans des menus (bouton RESET maintenu, PREV/NEXT) ; ici elles deviennent des **commandes en façade** quand elles servent en jeu, sinon des **options du menu contextuel**. Les fonctions MIDI du M185 ne sont pas reprises (hors sujet dans Rack / MetaModule).

# Principes généraux

1. **Le comportement 185 d'abord** : avec les réglages par défaut (Forward, 8 étages, COUNT = 1, GATE = Multi, sans split), c'est un séquenceur 8 pas classique. Toute la richesse vient des curseurs COUNT et GATE MODE, lisibles d'un coup d'œil comme sur le M185.
2. **Tout ce qui se joue en live a une CV** (entrées globales, pas de CV par étage) : longueur, mode de lecture, gate time, portamento, décalage des COUNT, probabilité, transposition, tonique, gamme.
3. **Synchronisation robuste** : horloge externe prioritaire, reset « armé » (la prochaine impulsion joue l'étage 1) pour rester calé sur une boîte à rythmes quand reset et horloge arrivent ensemble.
4. **Léger en CPU** (cible MetaModule) : la logique ne tourne que sur les fronts d'horloge ; par échantillon, seuls le glide (un filtre à un pôle par canal) et le compteur de gate time. Aucune allocation dans `process()`.

# Fonctionnalités

## Étages (×8)

| Contrôle | Type | Plage | Défaut |
|---|---|---|---|
| **PITCH** | petit bouton | 0 à RANGE volts (cf. RANGE), quantifié ou non | 0 V |
| **COUNT** | curseur à crans | 1 à 8 impulsions | 1 |
| **GATE MODE** | curseur à crans | 8 modes (tableau ci-dessous) | Multi |
| **GLIDE** | bouton à verrou + LED verte | on / off | off |
| **AUX** | trimpot | 0 à 10 V (option ±5 V) | 5 V |
| LED d'étage | rouge = étage courant (A et B), jaune = gate haut | | |

### Modes de gate (curseur, du bas vers le haut)

Pour l'impulsion k (0 à COUNT−1) de l'étage :

| # | Mode | Gate |
|---|---|---|
| 0 | **Off** | jamais (silence, la CV change quand même) |
| 1 | **Single** | seulement sur k = 0 |
| 2 | **Multi** | sur chaque impulsion (répétitions / ratchets lents) |
| 3 | **÷2** | sur k = 0, 2, 4, 6 |
| 4 | **÷3** | sur k = 0, 3, 6 |
| 5 | **÷4** | sur k = 0, 4 |
| 6 | **Random / Pattern** | *Random* (défaut) : chaque impulsion a une probabilité PROB d'ouvrir le gate. *Pattern* (option du menu contextuel) : motif de 8 cases éditable dans le menu, case k → gate sur l'impulsion k |
| 7 | **Long** | un seul gate tenu pendant tout l'étage |

- Durée d'un gate (modes 1 à 6) : **GATE TIME** × période d'horloge mesurée (cf. Horloge).
- Mode Long : le gate monte à k = 0 et retombe au GATE TIME de la **dernière** impulsion de l'étage.
- Option **Long gate slur** (menu, défaut off, comme le M185) : en mode Long, le gate n'est pas relâché à la fin de l'étage si l'étage suivant ouvre un gate dès sa première impulsion → note liée. Avec GLIDE sur l'étage suivant : slide « façon 303 ».

## Lecture

| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **STAGES** | 1 à 8 (crans) : dernier étage joué | 8 | **STAGES CV** : 1 V = 1 étage, s'ajoute au bouton |
| **MODE** | Forward, Reverse, Ping-pong, Random (crans) | Forward | **MODE CV** : 0-10 V parcourt les 4 modes (2,5 V par mode), s'ajoute au bouton |
| **FIXED** | interrupteur off / on | off | — |
| **COUNT CV** (entrée seule) | décalage de tous les COUNT, 1 V = 1 impulsion, résultat borné 1..8 | | ±8 V |

- **Forward / Reverse** : étages 1 → STAGES / STAGES → 1.
- **Ping-pong** : 1 → STAGES → 1 sans répéter les extrémités (option menu « Ping-pong repeats ends »).
- **Random** : étage tiré uniformément dans 1..STAGES à chaque changement d'étage (le COUNT et le GATE MODE de l'étage tiré s'appliquent).
- **FIXED** (comme le « Fixed Sequence » du M185) : la boucle dure toujours **STAGES × 4 impulsions** (4 à 32), quels que soient les COUNT ; les 8 étages sont parcourus selon MODE et la séquence repart de l'étage 1 au bout de ce nombre d'impulsions. Idéal pour rester calé sur une boîte à rythmes tout en jouant avec les COUNT.
- Les changements de COUNT / STAGES / MODE sont pris en compte au **prochain changement d'étage** (l'étage en cours finit ses impulsions), sauf si COUNT descend sous l'impulsion courante : l'étage se termine alors à l'impulsion suivante.

## Horloge, transport

| Contrôle | Rôle |
|---|---|
| **CLOCK** (entrée) | horloge externe (Schmitt 0,1 V / 1 V). Branchée, elle remplace l'horloge interne |
| **TEMPO** (bouton) | horloge interne 20 à 300 BPM, 4 impulsions par noire (doubles croches), défaut 120 BPM |
| **RUN** (bouton + entrée) | marche / arrêt. Entrée : trigger = bascule (défaut) ou gate = marche tant que haut (option menu). Arrêté : les impulsions d'horloge sont ignorées, gates bas |
| **RESET** (bouton + entrée) | arme le retour au début : la prochaine impulsion joue l'étage 1 (ou STAGES en Reverse), impulsion 1, répétition 1 du split. Un reset et une horloge sur le même échantillon donnent l'étage 1 |
| **CLOCK** (sortie) | recopie de l'horloge active (interne ou externe), trigger 1 ms, seulement en marche |
| **EOC** (sortie) | trigger 1 ms au début de chaque tour complet (après le dernier étage, après la dernière répétition de B en split série, au bout des STAGES × 4 impulsions en FIXED) |

- Période d'horloge mesurée entre deux impulsions (moyenne glissante sur 2) ; sert au GATE TIME. Avant la 2ᵉ impulsion, période de 125 ms par défaut.
- Option menu **Clock ×2** (comme le M185, pour les horloges 2 PPQ) : une impulsion supplémentaire est générée à mi-période.
- Un gate ne dépasse jamais l'impulsion suivante (relâché 1 ms avant au plus tard), sauf Long et slur.

## Gate time, glide

| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **GATE TIME** | 5 à 95 % de la période d'horloge | 50 % | 1 V = 10 % |
| **PORTA** | 0 à 2 s (loi exponentielle), temps pour parcourir ≈ 1 octave | 100 ms | 1 V = 10 % de la course |

- Le glide ne s'applique qu'en entrant dans un étage dont **GLIDE** est allumé : la CV glisse depuis la valeur précédente (filtre à un pôle, temps constant quelle que soit la distance, comme une portamento analogique).

## Hauteur, quantification

| Contrôle | Plage | Défaut | CV |
|---|---|---|---|
| **RANGE** | interrupteur 3 positions : 1 V, 2 V, 5 V | 2 V | — |
| **SCALE** | 17 crans : Off (non quantifié), Chromatique, Majeur, Mineur, Majeur 6, Mineur 6, Majeur 7, Mineur 7, Iwato, Diminué, Penta majeure, Penta mineure, Dorien, Phrygien, Lydien, Mixolydien, Locrien (liste du M185) | Majeur | **SCALE CV** : 0-10 V parcourt les 17 crans, s'ajoute au bouton |
| **ROOT** | C à B (12 crans) | C | **ROOT CV** : 1 V/oct, 1/12 V = 1 demi-ton (compatible avec la sortie d'un clavier) |
| **TRANSPOSE** (entrée seule) | V/Oct, ajoutée à la sortie | 0 | ±5 V |

- Chaîne : PITCH (0..RANGE V) → quantification sur la gamme décalée de ROOT → + TRANSPOSE → glide → sortie CV.
- Par défaut, TRANSPOSE est ajoutée **après** le quantificateur (transposition chromatique exacte). Option menu **Transpose before quantizer** : la transposition reste dans la gamme.
- 0 V = do (C4). Sortie bornée à ±10 V.

## Split A / B (deuxième canal)

| Contrôle | Plage | Défaut |
|---|---|---|
| **SPLIT** | interrupteur 3 positions : Off, Series, Parallel | Off |
| **SPLIT AT** | 2 à 8 : premier étage de la séquence B | 5 |
| **A REP** | 1 à 8 | 3 |
| **B REP** | 1 à 8 | 1 |

- **Off** : une seule séquence (étages 1..STAGES) sur CV 1 / GATE 1.
- **Series** (structure AAAB du M185) : la séquence A (étages 1..SPLIT AT−1) est jouée A REP fois, puis la séquence B (SPLIT AT..STAGES) B REP fois, le tout en boucle, sur CV 1 / GATE 1. MODE s'applique à l'intérieur de chaque séquence ; en Random, c'est le choix A ou B qui est aléatoire, chaque séquence étant jouée en Forward (comme le M185). Exemple du manuel : SPLIT AT = 5, A REP = 3, B REP = 1 → 1-2-3-4 ×3 puis 5-6-7-8.
- **Parallel** : A (étages 1..SPLIT AT−1) sur CV 1 / GATE 1 et B (SPLIT AT..STAGES) sur CV 2 / GATE 2, simultanément. **B REP multiplie les COUNT de B** (B ralentit : diviseur d'horloge). En Random, A est aléatoire et B joue en Forward. Deux options menu (comme le M185) :
  - **B transposes A** : la CV de B (après quantification, sans TRANSPOSE) s'ajoute à celle de A → B change la tonalité de A (boucle rapide en A, progression lente en B).
  - **B gate resets A** : chaque front montant de GATE 2 remet A au début.
- Si STAGES < SPLIT AT, B est vide : en Series, seule A est jouée ; en Parallel, CV 2 / GATE 2 restent bas.

## Sorties

| Sortie | Contenu |
|---|---|
| **CV 1**, **GATE 1** | séquence principale (A en split Parallel) |
| **CV 2**, **GATE 2** | Split Parallel : séquence B. Sinon (comme le CH2 du M185) : CV 2 = AUX de l'étage courant, GATE 2 = recopie de GATE 1 sur les étages dont AUX ≥ 5 V (sert d'accent) |
| **AUX** | AUX de l'étage courant de A (sans glide). Option menu : glide AUX avec PORTA |
| **CLOCK**, **EOC** | cf. Horloge, transport |

Gates 0 / 10 V. Pas de polyphonie.

## Entrées / sorties (récapitulatif)

- **Entrées (12)** : CLOCK, RESET, RUN, TRANSPOSE, STAGES CV, MODE CV, COUNT CV, GATE TIME CV, PORTA CV, PROB CV, ROOT CV, SCALE CV.
- **Sorties (7)** : CV 1, GATE 1, CV 2, GATE 2, AUX, CLOCK, EOC.
- **PROB** (bouton 0-100 %, défaut 50 %) + **PROB CV** (1 V = 10 %) : probabilité du mode de gate Random.

## Menu contextuel

- Gate mode 6 : **Random** / **Pattern** + éditeur du motif (8 cases à cocher, défaut 1-0-0-1-1-0-0-0, l'exemple du manuel).
- Long gate slur (off).
- Ping-pong repeats ends (off).
- RUN input : Toggle (trigger) / Gate.
- Clock ×2 (off).
- Transpose before quantizer (off).
- AUX range : 0-10 V / ±5 V ; Glide AUX (off).
- Split Parallel : B transposes A (off), B gate resets A (off).
- Sauvegarde dans le patch (`dataToJson`) : options, motif, état RUN. Au chargement, la séquence repart de l'étage 1.

# Contraintes moteur (`src/Seq185Engine.hpp`)

- Classe `seq185::Engine` sans dépendance Rack : `setSampleRate()`, `reset()`, `clock()` (appelé sur front d'horloge), `process()` par échantillon (compteurs de gate, glide), entrées par une struct `seq185::Params` (valeurs déjà additionnées bouton + CV et bornées par le collage).
- Deux « lecteurs » identiques (A et B) : étage courant, impulsion courante, répétition, sens (ping-pong). En Off et Series, seul A tourne et c'est lui qui gère l'enchaînement A/B.
- Aléatoire : xorshift32 interne (pas de `rand()`), graine fixe sauvegardée pour la reproductibilité des tests.
- Quantification : gammes en masques 12 bits, recherche de la note la plus proche (égalité → note inférieure), calcul seulement au changement d'étage ou de ROOT / SCALE / TRANSPOSE (rythme de contrôle, tous les 32 échantillons).
- Gate time en échantillons, recalculé à chaque impulsion ; indépendant du sample rate.

# Tests (hors Rack)

`tests/Seq185Engine_test.cpp`, compilé comme celui de GrooveDrums :
`g++ -std=c++11 -I src tests/Seq185Engine_test.cpp -o seq185_test && ./seq185_test -v`

Cas minimum :
1. Défaut : 8 impulsions → étages 1..8, un gate par impulsion, EOC à la 9ᵉ.
2. COUNT : étages à COUNT 3/1/2 → longueur de boucle 6, enchaînement correct.
3. Chaque mode de gate sur COUNT = 8 (motifs attendus), Long + slur.
4. Directions : Reverse, Ping-pong avec et sans répétition des extrémités, Random (seulement des étages 1..STAGES).
5. FIXED : boucle de STAGES × 4 impulsions quels que soient les COUNT.
6. Split Series (exemple AAAB du manuel) et Parallel (B REP multiplie les COUNT de B, B transposes A, B gate resets A).
7. Reset armé : reset + horloge simultanés → étage 1.
8. Quantificateur : chaque gamme, ROOT, TRANSPOSE avant / après.
`-v` affiche la grille étage / impulsion / gate pour quelques réglages.

# Panneau

**40 HP**, généré par `tools/Seq185/make_panel.py` (Python + Inkscape, même style que HiHat / Clap) : `res/Seq185.svg`, `res/Seq185.png` (MetaModule, 240 px de haut) et `src/Seq185Layout.hpp` (`namespace seq185_layout`). Ne pas éditer ces trois fichiers à la main.

| Zone | Contenu |
|---|---|
| Gauche (≈ 90 mm) : 8 colonnes d'étages | de haut en bas : numéro + LED, PITCH, curseur COUNT (graduations 1-8), curseur GATE MODE (pictogrammes des 8 modes), bouton GLIDE, trimpot AUX |
| Droite haut : transport | TEMPO, boutons RUN et RESET |
| Droite milieu : séquence | STAGES, MODE, FIXED ; GATE TIME, PORTA, PROB ; RANGE, SCALE, ROOT |
| Droite : split | interrupteur SPLIT, SPLIT AT, A REP, B REP |
| Bas droite : CV (2 rangées de 6) | CLOCK, RESET, RUN, TRANSPOSE, STAGES, MODE / COUNT, GATE TIME, PORTA, PROB, ROOT, SCALE |
| Bas droite : sorties (encadré orange) | CV 1, GATE 1, CV 2, GATE 2, AUX, CLOCK, EOC |

À vérifier au premier essai sur MetaModule : rendu et prise en main des curseurs `VCVSlider` à crans et des `VCVLightLatch`. En cas de problème, repli sur des petits boutons à crans (même ParamId, seul le widget change).

# Intégration (5 endroits, cf. `CLAUDE.md`)

1. `src/Seq185.cpp` → `Model* modelSeq185 = createModel<Seq185, Seq185Widget>("Seq185");`
2. `src/plugin.hpp` / `src/plugin.cpp`
3. `plugin.json` et `plugin-mm.json` (tags : `"Sequencer", "Quantizer", "Clock generator"`)
4. `CMakeLists.txt` (ajouter `src/Seq185.cpp` explicitement)
5. `res/Seq185.svg` + `res/Seq185.png`
