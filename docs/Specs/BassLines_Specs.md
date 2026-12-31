# BassLines — Spécifications (v0.3)

# Contexte

Séquenceur de lignes de basse acid, house et techno : on pioche une ligne dans une banque, on la fait varier sans la casser, on la retouche pas à pas. Pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`).

- Slug et nom : **`BassLines`** / **BassLines** . Statut `dev` au départ.
- **Pas de son dans le module** : il pilote une voix séparée (Acid303, Ambre, Twine, FM-LAB…).
- `src/BassLines.cpp` (collage Rack), `src/BassLinesEngine.hpp` (lecture, variations, édition) et `src/BassLinesMidi.hpp` (lecture des `.mid`), sans dépendance à Rack et testables à part ; `src/BassLinesBank.hpp` et `src/BassLinesLayout.hpp`, générés.
- Différence avec Phrase (mélodies tirées au hasard) et SequencerLab (page vide) : on part de lignes déjà bonnes.

# Ce que l'écoute a tranché (2026-12-29)

90 lignes originales écoutées avec le son d'Acid303, seules puis avec batterie.

| Style | Écoutées | Gardées | Jetées | À revoir |
|---|---|---|---|---|
| Acid | 30 | 29 | A13 | |
| House | 30 | 23 | H05, H16, H18, H21, H25, H28 | H07 |
| Techno | 30 | 25 | T06, T14, T27, T30 | T09 |
| **Total** | **90** | **77** | **11** | **2** |

H07 et T09 sont remplacées par deux réécritures chacune (H31, H32, T31, T32) : la banque compte **81 lignes**.

Lecture du tri, sans remarques écrites pour la confirmer :
- l'acid passe presque entier ;
- en house, plusieurs lignes jetées sont celles qui suivent des accords ou jouent une phrase bavarde (Garage, Pianiste, Gospel, Dialogue, Latine). Mais Avenue, Deux accords et Disco, qui changent aussi d'accord, sont gardées : c'est le motif répété qui plaît ;
- en techno, les quatre jetées sont les plus vides, avec des tenues ou des notes isolées. Les roulements et les motifs serrés sont tous gardés.

Pour les prochaines lignes : motif court et répété d'abord, densité moyenne à forte en techno.

# Banque

- Source : `scripts/basslines/lines.txt`, convertie en `src/BassLinesBank.hpp` par `scripts/basslines/make_bank.py`. Noms affichés en anglais, sans accents.
- Chaque ligne a **4 mesures de 16 pas**, en général A B A C. LENGTH choisit 1 (A), 2 (A B) ou 4 mesures.
- Un pas : silence, note ou tenue ; hauteur en demi-tons depuis la tonique ; accent ; glissé vers la note suivante ; vélocité.
- Un glissé ou une tenue ne mène jamais à un silence, quelle que soit la longueur choisie (vérifié par le générateur et par les tests).
- Chaque ligne garde aussi son tempo et sa durée de gate conseillés. Le tempo est seulement affiché, au survol du potard LINE.
- Styles : **ACID, HOUSE, TECHNO, USER**.

# Commandes

## Piocher : 8 patterns
Révision du 2026-12-31, pour jouer avec Tape 8 et les modules Seq* : 8 patterns au lieu de 4 emplacements ; CHAIN, ORDER et BARS supprimés.

| Commande | Effet |
|---|---|
| 8 boutons, sous leur vignette | clic : joue à la mesure suivante ; appui long ou clic droit : affiche sans jouer |
| STYLE (4 boutons), LINE, 1 / 2 / 4 BARS (3 boutons), STEPS (1 à 64) | réglages du pattern **affiché** |

- Boucle de n pas quelconque : elle tourne contre la mesure de 16 pas, que suivent le swing et les changements. Retour à un multiple de 16 : la boucle se recale sur la mesure.

- Le pattern affiché suit celui qu'on entend, sauf pendant l'édition ou après une demande d'affichage.
- Changement à la main : au début de la mesure suivante (options : au pas suivant, à la fin de la boucle). Entrée PAT : tout de suite, au pas 1.
- Chaque pattern garde sa ligne, sa longueur et ses retouches. Tonique, octave, swing et variations sont communs.

## Jouer
| Commande | Effet |
|---|---|
| TEMPO | horloge interne, 30 à 240 BPM ; sans effet si CLOCK est branchée |
| ROOT | tonique, C à B |
| OCTAVE | −2 à +2 |
| GATE | durée des notes, de staccato à presque liée ; au centre, la durée conseillée de la ligne |
| SWING | retard des doubles croches paires, 50 à 75 % |

## Varier sans casser
La ligne d'origine n'est jamais modifiée. **À zéro (ou au centre), on la retrouve exactement.**

| Commande | Effet |
|---|---|
| DENSITY (bipolaire) | à gauche, retire les notes les moins importantes ; à droite, remplit des silences avec la tonique, l'octave ou la note précédente |
| VARIATION | change quelques hauteurs et rythmes, avec des notes **prises dans la ligne elle-même** ; plus on monte, plus il y en a |
| ACCENT (bipolaire) | moins ou plus de pas accentués |
| SLIDE (bipolaire) | moins ou plus de glissés |
| ROTATE | décale la ligne de −8 à +8 pas |
| NEW (bouton et entrée) | nouveau tirage des variations |
| KEEP (bouton) | écrit le résultat dans la ligne en cours d'édition et remet les réglages de variation à zéro |

- Les tirages dépendent d'une graine enregistrée dans le patch : la variation est la même à chaque tour, jusqu'à NEW.
- Importance d'une note, de la plus forte à la plus faible : premier pas, pas accentué, départ ou arrivée d'un glissé, autre note.

## Modifier pas à pas
- **Écran** : toile de 240 × 140 px (règles de `CLAUDE.md`). En lecture : toute la boucle avec ses variations, et les 8 vignettes.
- **Édition à la souris seulement** (Rack) : deux mesures, sans les variations, ouverte jusqu'à DONE. Clic = note, glisser = hauteur ou durée, clic droit = effacer ; lignes ACC, SLD et VEL sous la grille. Aucune commande d'édition en façade ni sur le MetaModule.
- **Bibliothèque** : clic sur le nom, toutes les lignes d'un style sur un écran.
- UNDO : 16 niveaux, un par geste ; couvre aussi KEEP et la copie d'un pattern.
- Modifier une ligne d'usine crée une copie de travail, signalée par un `*` après le nom et enregistrée dans le patch. Changer de ligne garde cette copie jusqu'à la prochaine modification.

## Banque USER et import
- 64 emplacements. « Save to USER » (menu ou bouton) y copie la ligne.
- La banque est enregistrée **dans le patch**, et s'exporte ou s'importe en fichier par le menu (comme les banques de ZoneVCO).
- **Import d'un `.mid`** par le menu, vers la banque USER :
  - calé à la double croche ; 1, 2 ou 4 mesures lues à partir de la première mesure contenant une note ;
  - si le fichier est polyphonique, on garde la note la plus basse ;
  - note qui chevauche la suivante → glissé ; vélocité ≥ 100 → accent ;
  - tonique : la première note, modifiable ensuite.
- Aucun pack du commerce n'est livré avec le plugin : l'import sert aux fichiers de l'utilisateur.

# Entrées et sorties

| Entrée | Rôle |
|---|---|
| CLOCK | doubles croches ; une horloge arrêtée arrête le séquenceur (comme GrooveDrums) |
| RESET | retour au pas 1 |
| RUN | règles de `src/SeqClock.hpp`, communes aux Seq* : pause / reprise si RESET est branchée, sinon départ au pas 1 ; débranchée, le module joue toujours |
| PAT | 1 V = P1 … 8 V = P8 (`src/SeqClock.hpp`) |
| TRANSPOSE | 1 V/oct, lu à chaque note |
| NEW | trigger |
| DENSITY CV, VARIATION CV | ±5 V |

| Sortie | Rôle |
|---|---|
| V/OCT | tient la dernière note pendant les silences |
| GATE | 10 V, reste haut pendant une tenue ou un glissé |
| VELOCITY | 0–10 V, toutes les notes |
| ACCENT | 10 V sur les notes accentuées, 0 V sinon |
| SLIDE | 10 V pendant la note d'arrivée d'un glissé |
| EOC | trigger de fin de boucle |

- **ACCENT est séparée de VELOCITY** : l'entrée ACCENT d'Acid303 est progressive, une vélocité moyenne y accentuerait donc un peu toutes les notes.
- V/OCT, ACCENT et SLIDE sont à jour avant ou en même temps que le front du GATE : Acid303 lit l'accent sur ce front.
- Le glissé est fait par la voix. Option du menu « Slide on V/OCT » : le module glisse lui-même, pour les voix sans entrée SLIDE.

# Tests (`tests/BassLines_test.cpp`)

- Banque : 4 mesures par ligne, pas de glissé ni de tenue vers un silence en 1, 2 et 4 mesures, pas de doublon.
- Variations à zéro : sortie identique à la ligne d'origine, pour toutes les lignes.
- Même graine, même résultat ; DENSITY à gauche ne retire jamais le premier pas de la ligne s'il porte une note.
- Ordre des signaux au front du GATE ; gate tenu pendant les glissés et les tenues.
- Changement de ligne à la mesure ; horloge irrégulière ; RESET en même temps que CLOCK ; pause et reprise n'importe où dans un pas ; entrée PAT.
- Import MIDI : fichiers normaux, polyphoniques, tronqués et invalides.
- Enregistrement puis relecture du patch.

# Étapes

1. Moteur, banque et tests. **Fait.**
2. Façade, écran et module dans Rack (première version, 36 HP, 4 emplacements). **Fait, remplacé par l'étape 6.**
3. Édition à la souris ; banque USER : noms, effacement, export et import en fichier `.basslines`. **Fait.**
4. Import MIDI, par le menu ou en déposant des fichiers sur le module. **Fait.**
5. Guides FR et EN. **Fait.**
6. Version 28 HP à 8 patterns, entrées RUN et PAT, édition dans l'écran (2026-12-31). **Fait, à essayer.**

 Restent l'essai à la main dans Rack et sur le vrai MetaModule (CPU).
