# Sequencer Lab — Spécifications (v0.3)

# Contexte

Séquenceur mono-piste de 64 pas pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`). On l'édite **par modes** : un pad choisit le mode (note, gate, ratchet…), puis les 16 potards règlent les 16 pas de la page dans ce mode. Le module ne gère pas le MIDI lui-même : on associe ses contrôles à un contrôleur MIDI (16 potards, 8 pads, 4 flèches) avec **MIDI-MAP** dans Rack, ou avec les MIDI maps du MetaModule.

- Slug et nom : **`SequencerLab`** / **Sequencer Lab**. Statut `dev` dans `modules.json`.
- Description `plugin.json` : *« 64-step sequencer edited by mode with 16 knobs: ratchets, accumulator, probability, mutation, slide, in-scale transpose »*. Tags : `Sequencer`, `Quantizer`, `Random`, `Clock generator`.
- Aucun nom de marque de contrôleur dans le nom, le slug ou sur la façade. Le guide pourra donner un exemple de réglage pour un contrôleur du commerce.
- Organisation : `src/SequencerLab.cpp` (module + widget + écran), `src/SequencerLabEngine.hpp` (moteur de séquence, sans dépendance à Rack), `src/SequencerLabControl.hpp` (couche contrôleur : modes, pickup, appuis courts/longs ; sans dépendance à Rack), `src/SequencerLabLayout.hpp` (généré avec le SVG par `tools/SequencerLab/make_panel.py`).
- Tests hors Rack : `tests/SequencerLab_test.cpp` (moteur et couche contrôleur).
- Rien n'alloue dans `process()`. Les contrôles sont lus toutes les 32 trames.
- Version précédente (v0.2, MIDI en dur pour un contrôleur précis, sorties LEDs, 12 potards globaux, sortie BAR, mode REPEAT) : branche Git locale `sequencerlab-midi`.

# 1. Contrôles et MIDI-MAP

## Pourquoi le module ne réécrit jamais ses potards

MIDI-MAP (Rack) réapplique **en permanence** la dernière valeur CC reçue au paramètre associé (toutes les 32 trames), et ne gère que les CC (pas les notes). Conséquences :

- Les 16 potards sont des **positions** (0 à 127, `round(valeur × 127)`), pas des valeurs : le module ne les modifie jamais. Changer de mode ou de page **n'envoie pas** les positions des potards aux paramètres du nouveau mode (sinon tout serait écrasé) : un potard n'agit que **quand sa position change**.
- Au chargement du patch ou à la création du module, le premier relevé ne fait que mémoriser les positions.
- Le pickup (§ 7) est géré par le module.
- Les pads et les flèches doivent envoyer des **CC en mode momentané** (127 à l'appui, 0 au relâchement). Sur un contrôleur dont les pads envoient des notes, les reconfigurer (logiciel de l'éditeur du contrôleur). C'est aussi ce que demande l'export des MIDI maps vers le MetaModule.
- Conseillé : désactiver **Smooth CC** dans MIDI-MAP (sinon la position glisse sur ~1/30 s et passe par des valeurs intermédiaires).
- Pas de retour LEDs vers le contrôleur.

## Contrôles du module

| Contrôle | Rôle |
|---|---|
| Potards 1–8 (rangée du haut) | pas 1–8 de la page, ou réglages globaux 1–8 |
| Potards 9–16 (rangée du bas) | pas 9–16 de la page, ou réglages globaux 9–16 |
| Pads 1–8 (avec LED) | choix du mode d'édition |
| ◀ ▶ | page précédente / suivante |
| ▲ | octave + (court) / Run-Stop (long) |
| ▼ | octave − (court) / Reset (long) |

Les potards de la façade n'ont pas de valeur propre (ni réinitialisés ni randomisés par Rack) ; leur info-bulle montre le paramètre et la valeur éditée dans le mode courant.

**Appui court / long** : seuil **400 ms**.
- Pads : l'action a lieu **dès l'appui** (passage immédiat au mode). Au relâchement, si l'appui a duré au moins 400 ms, on revient au mode qui était sélectionné avant. Un appui court laisse donc le nouveau mode sélectionné, un appui long le rend temporaire.
- Un deuxième pad pressé pendant qu'un premier est maintenu remplace le mode temporaire ; au relâchement du dernier pad, on revient au mode sélectionné.
- Flèches : l'action courte a lieu **au relâchement** si l'appui a duré moins de 400 ms. L'action longue a lieu **dès que** les 400 ms sont atteintes, bouton toujours enfoncé. Appuis longs ◀ et ▶ seuls : aucune action (voir les combinaisons ci-dessous).

**LEDs des pads** : vert = mode sélectionné, ambre = mode temporaire ; à l'arrêt, le pad du mode sélectionné clignote.

## Combinaisons (64 pas)

| Geste | Action |
|---|---|
| ◀ maintenu + pad X | remet aux valeurs par défaut les **64 pas** du mode X |
| ▶ maintenu + pad X | randomise les **64 pas** du mode X |
| ◀ + ▶ ensemble | annule la dernière remise à zéro / randomisation ; une deuxième fois la refait (redo) |

- X est le pad appuyé, pas forcément le mode affiché ; le mode sélectionné et la page ne changent pas. Le pad GLOBAL n'a pas d'effet dans une combinaison.
- Une flèche utilisée dans une combinaison ne change pas de page au relâchement (même tenue plus de 400 ms).
- Si X est le mode en cours d'édition, ses potards sont décrochés (pickup).
- Annulation sur un niveau : la sauvegarde est prise avant chaque remise à zéro, randomisation ou initialisation complète ; les éditions faites ensuite au potard sont perdues si on annule. Non enregistrée avec le patch.
- L'écran confirme pendant 1,2 s : nom du mode, RESET / RANDOM / UNDO / REDO, ou NOTHING TO UNDO.
- À la souris (impossible de tenir deux boutons) : **clic droit sur ◀** = menu « Reset a mode » (liste des 7 modes) + Undo/Redo, **clic droit sur ▶** = « Randomize a mode » + Undo/Redo. Le menu du module propose aussi ces actions pour le mode courant.
- Façade : « PAGE » entre ◀ et ▶, « INIT » sous ◀, « RAND » sous ▶ (rappel des combinaisons).

Randomisation (pensée pour rester musicale) :

| Mode | Tirage |
|---|---|
| NOTE | degré au hasard entre −1 et +1 octave (−N … +N) |
| GATE | 10 % TIE, sinon 4/16 à 16/16 |
| RATCH | 1, et 6 % de 2 ; jamais 3 ni 4 |
| ACCUM | 70 % de 0, sinon ±1 à ±4 |
| PROB | 70 % de 100 %, 20 % de 50 à 90 %, 10 % de 1/2, 1/3 ou 1/4 |
| MUTATE | 70 % de 0, sinon 10 à 40 % |
| SLIDE | 75 % de 0, sinon 20 à 60 % |

# 2. Modes d'édition

Les modes 1 à 7 éditent un paramètre **par pas** : les 16 potards règlent les 16 pas de la **page d'édition** (page 1 = pas 1–16, 2 = 17–32, 3 = 33–48, 4 = 49–64 ; ◀ ▶ changent de page, sans boucler). Le mode 8 édite les réglages globaux. Les pas hors de la plage jouée (First…Last) restent éditables.

## Correspondance position → valeur

Une valeur discrète à N positions se calcule à partir de la position (0–127) :
- **unipolaire** : `idx = floor(pos × N / 128)` ;
- **bipolaire** (valeur centrale à l'index c) : 0–63 → `idx = round(pos × c / 63)`, 64–127 → `idx = c + round((pos − 64) × (N − 1 − c) / 63)`. Les positions 63 et 64 donnent toutes deux la valeur centrale.

## Paramètres par pas

| Pad | Mode (écran) | Valeurs | Défaut | Potard |
|---|---|---|---|---|
| 1 | **NOTE** | degré de la gamme, de −2 à +2 octaves (4N + 1 positions pour une gamme de N notes) | 0 (tonique) | bipolaire, centre = tonique |
| 2 | **GATE** | 17 paliers : TIE, puis 1/16 … 16/16 | 8/16 (50 %) | bipolaire, centre = 50 %, à gauche jusqu'à TIE, à droite jusqu'à 100 % (legato) |
| 3 | **RATCH** | 1 à 4 | 1 | unipolaire |
| 4 | **ACCUM** | −4 … +4 | 0 | bipolaire, centre = 0 |
| 5 | **PROB** | 0 %, 10 % … 100 %, puis 1/2 … 1/8 (18 positions) | 100 % | bipolaire, centre = 100 % |
| 6 | **MUTATE** | 0 % à 100 % par pas de 5 % | 0 % | unipolaire |
| 7 | **SLIDE** | 0 % à 100 % par pas de 10 % | 0 % | unipolaire |

- **NOTE** : stockée en degrés de la gamme ; changer de gamme ou de tonique conserve le contour mélodique.
- **GATE TIE** : le pas ne déclenche pas de nouvelle note ; la note précédente continue (gate et hauteur). Ratchet, accumulation, mutation et slide sont ignorés sur un pas TIE.
- **ACCUM a** : à chaque passage joué du pas, la note monte (a > 0) ou descend (a < 0) d'un degré de la gamme de plus, jusqu'à |a| degrés, puis revient à la note d'origine. Ex. a = +3 sur un do en do majeur : do, ré, mi, fa, do, ré… ; a = −2 : do, si, la, do, si… Chaque pas a son propre compteur, remis à zéro par Reset et quand a = 0. Un pas qui ne joue pas (PROB) ne fait pas avancer son compteur.
- **PROB 0 %** : pas **muté** (silence). Les valeurs 1/N ne jouent le pas qu'au passage 1, N + 1, 2N + 1… de la boucle (§ 4).
- **MUTATE p** : à chaque fois que le pas est joué, avec la probabilité p, la note est remplacée par une note de la gamme à ±A degrés de la note (0 exclu), `A = max(1, round(p × N))`.
- **SLIDE s** : glissement en arrivant sur ce pas, depuis la note précédente, en ligne droite (en volts), sur `s × durée d'un pas`. Le gate de la note précédente est prolongé jusqu'à ce pas (legato). Ignoré si le pas précédent était muet.

## Mode 8 : réglages globaux (GLOBAL)

| Potard | Réglage | Valeurs | Défaut |
|---|---|---|---|
| 1 | FIRST | 1–64 | 1 |
| 2 | LAST | 2–64 | 16 |
| 3 | SHIFT | 0–63 | 0 |
| 4 | DIRECTION | Forward, Reverse, Ping-Pong, Ping-Pong doublé, Random, Brownian | Forward |
| 5–8 | ATT 1–4 | atténuverteurs −100 % … +100 % (bipolaire) | 0 % |
| 9 | TEMPO / DIV | § 3 (127 positions, centre = 120 BPM / ×1) | 120 BPM / ×1 |
| 10 | ROOT | C … B | C |
| 11 | SCALE | 27 gammes (§ 5) | Major |
| 12 | TRANSPOSE | −7 … +7 degrés de la gamme (bipolaire) | 0 |
| 13–16 | DEST 1–4 | destinations des modulations (§ 6) | Off |

- **FIRST > LAST** : la plage est lue dans l'autre sens. Longueur L = |LAST − FIRST| + 1.
- **SHIFT** : décalage non destructif du départ de la lecture : pas joué = `FIRST + ((position + SHIFT) mod L)`.
- **Ping-Pong** : 1 2 3 4 3 2 1 2… ; **Ping-Pong doublé** : 1 2 3 4 4 3 2 1 1 2… ; **Random** : pas tiré au hasard dans la plage ; **Brownian** : −1, 0 ou +1 au hasard, avec rebouclage.
- **TRANSPOSE** : transposition générale **dans la gamme** (en degrés), appliquée à toutes les notes ; on reste toujours dans la gamme.
- Le **swing** est dans le menu (§ 12).

## Flèches

- ◀ ▶ (court) : page d'édition −1 / +1 (1 à 4). En mode GLOBAL, ne change que la page encadrée sur la frise.
- ▲ ▼ (court) : **OCTAVE** de −3 à +3 (défaut 0), sur les trois sorties de hauteur.
- ▲ (long) : **Run / Stop**. ▼ (long) : **Reset**.

# 3. Horloge, Run, Reset

- **Pas = double croche** (4 pas par noire).
- **Entrée CLOCK non branchée** : horloge interne, TEMPO de 30 à 300 BPM, **120 BPM au centre** (30→120 sur la moitié gauche, 120→300 sur la moitié droite, courbe exponentielle ; 127 positions).
- **Entrée CLOCK branchée** : le même réglage devient une division / multiplication en 9 crans : /8, /4, /3, /2, **×1**, ×2, ×3, ×4, ×8. La multiplication s'appuie sur la période mesurée entre deux impulsions (à la première impulsion, période inconnue : un seul pas).
- Résolution de l'entrée CLOCK (menu) : 1 impulsion = 1 pas (défaut), 1 croche (2 pas), 1 noire (4 pas), 24 PPQN.
- **Swing** (menu, 50 à 75 %) : retarde les pas pairs de `(swing − 50 %) × 2 × durée d'un pas`.
- **Run / Stop** : enregistré avec le patch, Run par défaut. À l'arrêt : gate bas, horloge interne en pause, impulsions externes ignorées.
- **Reset** (entrée RESET, front montant > 1 V, ou appui long ▼) : le prochain pas joué est le premier de la plage (avec SHIFT) ; compteurs de passages et d'accumulation remis à zéro.

# 4. Lecture d'un pas

À chaque impulsion de pas (après division, multiplication et swing) :

1. On avance selon la direction. Le compteur de passages augmente quand la lecture revient au début de la plage (Forward, Reverse), à la fin d'un aller-retour (Ping-Pong) ou tous les L pas (Random, Brownian).
2. **Modulations** échantillonnées (§ 6), puis **PROB**. Si le pas ne joue pas : gate bas, la hauteur ne change pas.
3. **TIE** : la note précédente continue.
4. Degré joué : `note + ACCUM + TRANSPOSE (+ modulations) + entrée TRANSP (+ MUTATE)`. Entrée TRANSP : `round(clamp(V / 5, −1, 1) × 2N)` degrés (−5 V … +5 V = −2 … +2 octaves dans la gamme, N notes par octave ; 1 degré = 5 / 2N V, soit ≈ 0,357 V pour une gamme de 7 notes), lue au début de chaque pas et ajoutée après la limite de ±14 degrés du potard 12 et de la modulation.
5. **Sorties de hauteur** (C4 = 0 V, + OCTAVE) :
   - **V/OCT** = degré ;
   - **3RD** = degré + 2 (tierce dans la gamme) ;
   - **5TH** = degré + 4 (quinte dans la gamme).
   Toutes trois suivent le slide. En chromatique, +2 et +4 degrés valent 2 et 4 demi-tons.
6. **Gate** : `r` ratchets dans la durée du pas, chacun de longueur `gate × durée / r` (ramené à 90 % si gate 100 % et r > 1). Gate 100 % avec r = 1 : le gate reste haut jusqu'au pas suivant (legato si ce pas joue).

# 5. Gammes

| # | Nom (écran) | Intervalles |
|---|---|---|
| 1 | Chromatic | 0 1 2 3 4 5 6 7 8 9 10 11 |
| 2 | Major | 0 2 4 5 7 9 11 |
| 3 | Minor | 0 2 3 5 7 8 10 |
| 4 | Harm. minor | 0 2 3 5 7 8 11 |
| 5 | Mel. minor | 0 2 3 5 7 9 11 |
| 6 | Dorian | 0 2 3 5 7 9 10 |
| 7 | Phrygian | 0 1 3 5 7 8 10 |
| 8 | Lydian | 0 2 4 6 7 9 11 |
| 9 | Mixolydian | 0 2 4 5 7 9 10 |
| 10 | Locrian | 0 1 3 5 6 8 10 |
| 11 | Major penta | 0 2 4 7 9 |
| 12 | Minor penta | 0 3 5 7 10 |
| 13 | Blues | 0 3 5 6 7 10 |
| 14 | Whole tone | 0 2 4 6 8 10 |
| 15 | Hirajoshi | 0 2 3 7 8 |
| 16 | In-sen | 0 1 5 7 10 |
| 17 | Iwato | 0 1 5 6 10 |
| 18 | Kumoi | 0 2 3 7 9 |
| 19 | Yo | 0 2 5 7 9 |
| 20 | Pelog (approx.) | 0 1 3 7 8 |
| 21 | Chinese | 0 4 6 7 11 |
| 22 | Hungarian minor | 0 2 3 6 7 8 11 |
| 23 | Hungarian major | 0 3 4 6 7 9 10 |
| 24 | Ukrainian dorian (= roumaine mineure) | 0 2 3 6 7 9 10 |
| 25 | Phrygian dominant (Freygish) | 0 1 4 5 7 8 10 |
| 26 | Double harmonic | 0 1 4 5 7 8 11 |
| 27 | Neapolitan minor | 0 1 3 5 7 8 11 |

# 6. Modulations

4 entrées MOD 1–4 (−5 V à +5 V). Chaque modulation a une destination (DEST, potards 13–16 du mode GLOBAL) et un atténuverteur (ATT, potards 5–8).

- Valeur appliquée : `m = clamp(V / 5, −1, 1) × ATT`, ajoutée comme décalage global à la destination (sur tous les pas), puis limitée à la plage du paramètre. Plusieurs modulations vers la même destination s'additionnent.
- Échantillonnée au début de chaque pas.

| Destination (écran) | Décalage pour m = ±1 |
|---|---|
| OFF | — |
| NOTE | ±2 octaves (en degrés) |
| GATE | ±16 paliers (minimum 1/16 : TIE n'est pas atteint par modulation) |
| RATCH | ±3 |
| ACCUM | ±4 |
| PROB | ±100 % (partie en pourcentage ; les conditions 1/N ne sont pas modulées) |
| MUTATE | ±100 % |
| SLIDE | ±100 % |
| FIRST, LAST, SHIFT | ±63 pas |
| TRANS | ±7 degrés (transposition totale limitée à ±14 degrés) |

# 7. Pickup

Après un changement de mode ou de page, la position des potards du contrôleur ne correspond plus aux valeurs éditées.

- Chaque potard est **accroché** ou **décroché**. Tous les potards sont décrochés à chaque changement de mode, et à chaque changement de page hors mode GLOBAL.
- Un potard décroché **ne modifie rien**. Il s'accroche quand la valeur calculée depuis sa position est égale à la valeur stockée, ou quand deux positions successives l'encadrent.
- Pendant qu'on tourne un potard décroché, l'écran indique dans quel sens tourner (§ 8).
- Menu : **Pickup** (défaut) / **Jump** (la valeur saute à la position du potard dès qu'il bouge).

# 8. Écran

Écran graphique NanoVG, environ **128 × 46 mm** sur la façade, dessiné sur une toile virtuelle de **240 × 86** unités mise à l'échelle (≈ la résolution du MetaModule). Ambre sur fond noir, trois niveaux de luminosité ; rouge pour les pas muets et le pickup, vert pour Run. Les coordonnées sont mises à l'échelle par le code (pas de `nvgScale`).

Sur le MetaModule, le texte est dessiné par des étiquettes LVGL (firmware, `nanovg_pixbuf.cc`) : sa position ignore la transformation nanovg, il passe toujours au-dessus des formes, une couleur non grise est affichée à pleine luminosité, et ShareTechMono sous 12 px Rack est agrandi de 1,5. D'où, sur le MetaModule seulement : texte de 10 px minimum ; couleurs de texte jaune (valeurs), orange (informations secondaires), gris clair (n° de potards), gris foncé (pas hors plage, modulation OFF), noir pur sur la case en cours ; corps de l'écran non dessiné sous la fenêtre de valeur et les messages ; page GLOBAL réorganisée en lignes (sans pied de page) ; OCT passe dans le pied de page.

## Pages de pas (modes 1–7)

- **En-tête** : mode (avec `*` s'il est temporaire), page, ▶ ou ■, tempo (ou `EXT×2` et le tempo mesuré), octave, tonique et gamme.
- **Matrice 8 × 2** (disposition des potards). Pas joué : case inversée ; hors plage : atténuée ; muet (PROB 0 %) : grand ╳ ; TIE : trait qui rejoint la case précédente.
- Contenu des cases : NOTE = nom de la note ; GATE = barre (`TIE`) ; RATCH = 1 à 4 traits ; ACCUM = `+3` / `−2` et un petit escalier montant ou descendant ; PROB = `70%` ou `1/3` ; MUTATE = pourcentage et amplitude ; SLIDE = rampe.
- **Frise** des 64 pas en 4 groupes : plage pleine, hors plage en points, page éditée encadrée, pas joué clignotant.
- **Pied** : numéro du pas joué, décalage d'accumulation en cours (`ACC +2`), PICKUP / JUMP.

## Fenêtre de valeur

Quand un potard bouge, une fenêtre remplace la matrice pendant 1 s : pas et mode, valeur en grand, barre. Potard décroché : valeur stockée et flèche **◀◀ PICKUP** / **PICKUP ▶▶** (sens à tourner), avec la position du potard et la valeur à rejoindre.

## Page GLOBAL (mode 8)

Chaque réglage est précédé du **numéro du potard** qui le règle :
- tempo en grand (9), avec un vumètre qui pulse à la noire ;
- tonique (10) et gamme (11), direction (4) ;
- `TR` transposition (12), suivie entre parenthèses de la transposition totale si la modulation ou l'entrée TRANSP la changent (`TR +2(+9)`) ; OCT et SW (swing) en atténué (réglés ailleurs) ;
- plage `1-2` FIRST–LAST et `3 SH` SHIFT, et la frise des 64 pas ;
- M1–M4 : destination (13–16), atténuverteur (5–8) et niveau de modulation en direct.

# 9. Façade, entrées, sorties

**28 HP** (disposition figée par `make_panel.py`) :

```
┌───────────────────────────────────────────────────────┐
│ SEQUENCER LAB                              NotTooOld   │
│ ┌──────────────── ÉCRAN 128 × 46 mm ───────────────┐ │
│ └───────────────────────────────────────────────────┘ │
│  (1) (2) (3) (4) (5) (6) (7) (8)          [▲]         │
│  (9)(10)(11)(12)(13)(14)(15)(16)          [▼]         │
│  [N] [G] [R] [A] [P] [M] [S] [GL]   [◀] PAGE [▶]     │
│                                     INIT     RAND     │
│  CLOCK RESET TRANSP MOD1-4          V/OCT 3RD 5TH GATE│
└───────────────────────────────────────────────────────┘
```

| Entrées | |
|---|---|
| CLOCK | impulsions d'horloge (§ 3) ; non branchée = horloge interne |
| RESET | front montant |
| TRANSP | transposition dans la gamme, −5 V … +5 V = −2 … +2 octaves (§ 4) ; ajoutée après les MOD dans la liste des entrées (les câbles des patchs existants restent en place) |
| MOD 1–4 | −5 V … +5 V |

| Sorties | |
|---|---|
| V/OCT | hauteur de la séquence (avec slide) |
| 3RD | tierce dans la gamme (+2 degrés) |
| 5TH | quinte dans la gamme (+4 degrés) |
| GATE | 0 / 10 V |

# 10. Sauvegarde (patch)

Dans `dataToJson()` : les 7 tableaux de 64 valeurs, les 16 réglages globaux, swing, octave, mode sélectionné, page, Run, options du menu (pickup, résolution d'horloge, page suivie). Les potards ne sont pas des valeurs : rien à restaurer côté paramètres.

# 11. MetaModule

- Pas de gestion MIDI dans le module : associer les 16 potards, les pads et les flèches par les MIDI maps (export depuis MIDI-MAP, CC seulement) ou les 12 boutons du knobset.
- Sans contrôleur, le module joue la séquence enregistrée (Run par défaut).

# 12. Menu contextuel

- Potards après un changement de mode / page : Pickup / Jump.
- Résolution de l'entrée CLOCK.
- Swing : 50 % (off), 54, 58, 62, 66, 70, 75 %.
- Page éditée qui suit la page jouée (désactivé par défaut).
- Réinitialiser / randomiser le mode courant (64 pas), annuler / refaire (mêmes actions que les combinaisons).
- Initialiser la séquence (tous les modes, valeurs par défaut sur les 64 pas ; annulable).

# 13. Hors v0.3 (idées pour la suite)

Plusieurs pistes, mémoires de patterns et chaînage, copier/coller de page, randomisation d'une seule page, accords plus riches que tierce/quinte.

# 14. Points à vérifier sur le matériel

- MIDI-MAP avec pads en CC momentané ; export des maps vers le MetaModule.
- Lisibilité de l'écran sur le MetaModule (taille du texte).
- Charge CPU sur le MetaModule.
