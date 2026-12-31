# Tape8 — Spécifications (v1.1, conforme au code)

# Contexte

Magnétophone 8 pistes avec timeline, pour construire un morceau entier dans VCV Rack, en enregistrant les pistes ensemble ou une par une, puis en montant les clips sur une grille de mesures.

- Slug **`Tape8`**, nom **Tape 8**. Statut `dev`.
- **VCV Rack seulement** (`vcv_only`) : ni la mémoire ni l'écran du MetaModule ne s'y prêtent.
- 77 HP (entrées et sorties dans une colonne à droite depuis le 2026-12-30). Les quatre étapes sont codées ; reste la validation par l'utilisateur.

| Fichier | Rôle |
|---|---|
| `src/Tape8.cpp` | module, façade et timeline à la souris |
| `src/Tape8Song.hpp` | clips, règles de montage, grille ; sans dépendance à Rack |
| `src/Tape8Engine.hpp` | enregistrement et lecture sur disque, horloge ; sans dépendance à Rack |
| `src/Tape8Mix.hpp` | mixage ; sans dépendance à Rack |
| `src/Tape8File.hpp` | import (conversion de fréquence) et export des pistes ; sans dépendance à Rack |
| `src/Tape8Disk.cpp` | place libre sur le disque |
| `src/Tape8Layout.hpp` | généré avec la façade |

Repris de `RecorderEngine.hpp` : tampon sans verrou, lecture et écriture WAV, vumètre. `makeWavHeader` y a reçu un nombre de voies facultatif (stéréo par défaut), pour les prises mono.

# Maquette

![Maquette de Tape 8](img/Tape8_mockup.png)

Dessin d'origine. La façade réelle et `src/Tape8Layout.hpp` sont générés par `tools/Tape8/make_panel.py`. Une couleur par colonne de potards : AUX 1 bleu, AUX 2 violet, PAN vert, VOL orange ; RET 1 et RET 2 reprennent celles des AUX, MASTER celle de VOL.

**Une ligne = une piste**, dans le sens du signal : entrées à gauche, clips au centre, mixage à droite. En haut le transport, en bas les prises communes.

# Décisions

| Sujet | Choix |
|---|---|
| Pistes | 8, stéréo ; mono si seule IN L est branchée au début de la prise |
| Montage | non destructif : aucun geste ne modifie un fichier audio |
| Audio | WAV 24 bits sur disque, hors du fichier de patch |
| Tempo | un seul par morceau, donné par le module ; pas de time-stretch |
| Nouvelle prise sur un clip | elle le remplace à cet endroit ; l'ancien fichier reste sur le disque |
| Pilotage | souris et clavier |

# Commandes

## Transport

| Commande | Effet |
|---|---|
| START | tête de lecture à la mesure 1 |
| PLAY | lit à partir de la tête ; nouvel appui : pause sur place |
| STOP | arrête et revient au point de départ de la lecture ; à l'arrêt, revient au début du morceau, ou de la boucle si LOOP est allumé |
| REC | enregistre toutes les pistes armées, et lit les autres |
| LOOP | répète la zone de boucle |
| CLICK | métronome, sur MASTER OUT seulement, jamais enregistré dans une piste |
| COUNT-IN | décompte de 0, 1 ou 2 mesures avant REC |
| TEMPO | 30 à 300 BPM, par pas de 0,01 ; clic droit pour taper la valeur |

- **TEMPO est verrouillé dès qu'il y a un clip** (`LOCKED` à l'écran). Le menu permet de le changer quand même : les clips gardent leur mesure de départ, l'audio n'est pas étiré.
- Mesure : 4/4 par défaut ; 2/4 à 7/4 par le menu, une seule pour tout le morceau.
- **REC part toujours d'un début de mesure** : celui de la mesure où se trouve la tête.
- **Arrêt de REC** : le premier appui sur STOP finit la mesure en cours, le second coupe tout de suite. Option du menu : toujours couper tout de suite.
- REC sans piste armée : rien ne démarre, l'écran affiche `ARM A TRACK`.
- REC pendant la lecture : l'enregistrement commence à la mesure suivante, sans arrêter la lecture ni décompter.
- **Armer ou désarmer pendant une prise** : la piste entre ou sort à la prochaine ligne de SNAP, son bouton clignote en attendant. Chaque passage donne une prise. Sans piste armée, REC reste allumé et la lecture continue. Un armement après STOP est ignoré.
- **REC avec LOOP allumé n'enregistre que la zone.** À l'arrêt, une tête placée avant la zone donne de l'élan (les anciens clips jouent), et tout s'arrête à la fin de la zone. Pendant la lecture en boucle, l'enregistrement prend le prochain tour complet, et la boucle continue avec la nouvelle prise.
- REC pendant une prise : la termine à la fin de la mesure, la lecture continue.

## Pistes

| Commande | Effet |
|---|---|
| REC | arme la piste |
| M, S | Mute, Solo ; plusieurs Solo possibles |
| AUX 1, AUX 2 | départs, après le volume (option du menu : avant) |
| PAN | panoramique en mono, balance en stéréo ; puissance constante, 0 dB au centre, +3 dB aux extrêmes |
| VOL | −∞ à +6 dB, 0 dB par défaut |

- **Écoute de l'entrée** : une piste armée fait entendre son entrée dès qu'aucun clip n'y joue, aussi en lecture (l'audio reçoit la liste des passages occupés avec les courbes d'automation, `AutoSet::busy`). Menu, par piste : `Auto`, `Always`, `Off`.
- **Piste armée sans câble : elle enregistre le mix** (`Mixer::bus` : retours compris, avant MASTER, sans métronome), toujours en stéréo. Le mix arrive un échantillon après les pistes : la prise est décalée d'autant (`offset` = 1), donc alignée à l'échantillon. La piste reste muette pendant la prise, même si un câble est branché entre-temps. Message si un de ses AUX est ouvert et que le retour est branché.
- L'enregistrement d'une entrée se fait **avant** VOL, PAN, Mute et AUX : une prise ne dépend pas du mixage.
- Solo coupe les autres pistes, pas les retours AUX. Mute coupe aussi les départs AUX.
- Clic droit sur le nom : menu de la piste (nom, couleur, écoute, décalage d'enregistrement). Double-clic : la piste prend tout l'écran ; clic sur un autre nom : change de piste. Les gestes n'agissent alors que sur la piste visible.
- Toutes ces commandes sont des paramètres Rack : elles peuvent déjà être pilotées par un contrôleur avec MIDI-Map.

## Timeline

La souris agit dans l'écran central.

| Geste | Effet |
|---|---|
| Clic dans la règle | place la tête, calée sur la grille |
| Zone de boucle, en haut de la règle | bords : longueur ; milieu : déplacement ; dans le vide : nouvelle zone ; double-clic : LOOP. Suit SNAP, doubles croches au plus fin (positions enregistrées en doubles croches, pour une CLOCK régulière au retour) |
| Molette sur la règle | zoom autour du pointeur |
| Vue d'ensemble, en bas à droite | glisser pour se déplacer, molette pour zoomer |
| Clic dans le vide | place la tête, comme la règle, et désélectionne |
| Clic, Maj + clic, glisser dans le vide | sélectionne un clip, en ajoute un, sélectionne une zone |
| Glisser un clip | le déplace, aussi d'une piste à l'autre |
| Ctrl + glisser | le copie |
| Glisser un bord | rogne ou rallonge, dans la limite de l'audio enregistré ; se saisit à 7 px des deux côtés, et s'éclaire au survol |
| Glisser un rond blanc, en haut | fondu d'entrée ou de sortie (clip d'au moins 44 px) |
| Alt pendant un geste | ignore la grille |
| Clic droit sur un clip | menu : volume de la sélection (−∞ à +12 dB), renommer, scinder ici, dupliquer, supprimer, enlever les fondus |

| Touche ou bouton | Effet |
|---|---|
| Espace | PLAY / pause |
| X, `SPLIT` | scinde à la tête les clips sélectionnés, ou tous ceux qu'elle traverse si aucun ne l'est |
| Ctrl+C, Ctrl+X, Ctrl+V | copie, coupe, colle à la tête, sur les pistes d'origine |
| Ctrl+D, `DUP` | duplique la sélection juste après elle, à la prochaine ligne de la grille |
| L | boucle autour de la sélection, et allume LOOP |
| Suppr, `DEL` | supprime de la timeline, pas du disque |
| Ctrl+Z, Ctrl+Maj+Z, `UNDO`, `REDO` | annule, rétablit |
| `SNAP` | grille : 4 mesures, mesure, temps, double croche, libre |
| `FOLLOW` | la vue suit la tête, page par page |

- **Une piste n'a jamais deux clips superposés.** Un clip posé, collé ou enregistré remplace ce qu'il recouvre ; ce qui dépasse de part et d'autre reste.
- Tout geste de montage s'annule, y compris une prise. L'historique est celui de Rack : Ctrl+Z et `UNDO` suivent donc l'ordre de toutes les actions du patch, réglages compris.
- Pendant un enregistrement, les pistes qui enregistrent ne se modifient pas.
- **Touches de toute la façade** (`panelKey`) : S, M, R (solo, mute, armement de la piste sous le pointeur), Z (zoom, ou retour aux 8 pistes), 1, 2, 3, 0, 4 (automation AUX 1, AUX 2, PAN, VOL, Mute ; par position sur le clavier, donc sans Maj en AZERTY), 7 et 8 du pavé numérique (REC, AUTO), Ctrl+L (LOOP). Ctrl+S reste à Rack, qui le prend avant les modules.
- **Raccourcis de l'écran** : quand le pointeur est sur l'écran, Tape 8 garde ces touches pour lui. En particulier, Suppr sans clip sélectionné ne doit rien faire, au lieu de supprimer le module.

# Entrées et sorties

| Prise | Rôle |
|---|---|
| IN L, IN R (× 8) | entrées des pistes ; un câble polyphonique est sommé |
| PLAY, REC | triggers, comme un appui sur les boutons |
| CLOCK | doubles croches ; menu : noires, croches, 24 PPQN |
| RESET | trigger au départ de la lecture |
| RUN | 10 V pendant la lecture et l'enregistrement |
| PATTERN | pattern en vigueur : 1 V = P1 … 8 V = P8, 0 V = aucun marqueur avant |
| AUX 1 et 2 SEND, RETURN | stéréo ; un retour où seule L est branchée est mono |
| TRACKS (POLY) L, R | les 8 pistes avant le mixage, sur 8 canaux |
| MASTER OUT | mix, retours et métronome |

RET 1, RET 2 et MASTER règlent les niveaux des retours et de la sortie.

## Synchronisation des séquenceurs
- Au départ, après un arrêt ou un déplacement de la tête : RUN et RESET, puis **2 ms plus tard** le premier CLOCK, exactement au début de la mesure. Beaucoup de séquenceurs ignorent une horloge arrivée en même temps qu'un RESET.
- **Marqueurs de pattern** (`Mark`, position en doubles croches) : dans `Song`, l'annulation et le patch (`patterns`), confiés au thread audio par `AutoSet`. PATTERN change 2 ms avant le marqueur, comme RESET, et de même au retour de boucle (`followMarks`). Côté Seq* (`seqclock::Transport`) : une nouvelle valeur met toutes les pistes sur le pattern et arme le pas 1 pour l'impulsion suivante ; tout départ et tout RST le remettent.
- Reprise après une pause : pas de RESET, les séquenceurs continuent.
- Pas d'horloge pendant le décompte : les séquenceurs partent au premier temps enregistré.
- Déplacer la tête pendant la lecture : silence de 2 ms, RESET, puis reprise.
- Au retour de boucle : pas de RESET par défaut, option du menu.
- **Limite** : en partant de la mesure 17, les séquenceurs jouent leur pas 1. Sans effet sur un motif court dont la longueur divise 16 mesures ; une séquence longue doit être enregistrée depuis son début.

# Audio

## Niveaux
- **0 dBFS = ±10 V** : un signal habituel de ±5 V est enregistré à −6 dBFS et relu à la même tension. Pas de gain d'entrée à régler. Recorder utilise une autre échelle (5 V = −3 dBFS), qui saturerait dès 7 V.
- Au-delà de ±10 V, le signal est écrêté et le vumètre de la piste passe au rouge. RET 1, RET 2 et MASTER ont un vumètre stéréo, après leur potard : orange dès −3 dB, rouge 2 s au-delà de ±10 V.

## Disque

| 8 pistes stéréo, 48 kHz, 24 bits | |
|---|---|
| Débit en écriture | 2,3 Mo/s |
| 5 minutes | 690 Mo |
| 1 heure | 8,3 Go |

- `process()` ne touche jamais au disque. Un thread écrit les prises et prépare la lecture.
- Enregistrement : 10,9 s d'avance en RAM par piste à 48 kHz. Lecture : 2,7 s d'avance, prêtes dès l'arrêt pour que PLAY parte immédiatement. Environ 50 Mo de RAM pour ces tampons.
- Une prise est limitée à 2 Go par fichier : environ 2 h en stéréo à 48 kHz.
- **Modification pendant la lecture** : la suite est préparée dans un second jeu de tampons, puis échangée avec un fondu de 2 ms. Le changement s'entend 0,12 s plus tard.
- Fondu aux bords des clips, pour éviter les clics : 0,25 ms à l'entrée (l'attaque d'un kick reste intacte), 2 ms à la sortie ; aucun fondu entre deux clips qui se suivent dans le même fichier (après une scission).
- **Disque trop lent en lecture** : silence sur la piste concernée, message `DISK SLOW`, sans décaler la suite.
- **Disque trop lent en enregistrement** : les échantillons perdus sont remplacés par du silence, pour garder l'alignement, et l'écran le signale.
- Disque plein : l'enregistrement s'arrête proprement, les prises sont gardées. Le temps restant est affiché sous 60 min (`REC LEFT 45 MIN`).

## Alignement
- Les positions sont en échantillons entiers. Le début de la mesure N est recalculé depuis la mesure 1, jamais ajouté de proche en proche : aucune dérive.
- Un câble Rack retarde d'un échantillon : négligeable, non compensé.
- Pour un synthé externe passant par la carte son : décalage d'enregistrement réglable par piste, en ms (menu).

## Fréquence d'échantillonnage
Fixée par la première prise. Si Rack tourne à une autre fréquence, PLAY et REC sont bloqués et l'écran indique celle à rétablir.

# Enregistrement du projet

- **Clips, noms, couleurs, zone de boucle et mixage : dans le patch.** Rien à sauvegarder à part.
- **Audio : dans un dossier à part**, créé à la première prise : `<dossier utilisateur de Rack>/<plugin>/Tape8/<date>/`. Le menu permet d'en choisir un autre, avant la première prise. Rack compresserait des fichiers placés dans le stockage du patch à chaque sauvegarde.
- Un fichier par piste et par prise : `003_BASS.wav`. Jamais écrasé, même si deux patchs partagent le dossier.
- Les formes d'onde sont calculées pendant la prise et gardées à côté (`.peaks`) ; recalculées si elles manquent. Une prise stéréo a une onde par canal (`TPK2`).
- Dossier déplacé : clips hachurés et muets, menu `Locate audio folder…`.
- `Move unused takes…` déplace les prises absentes de la timeline dans un sous-dossier `unused`, après confirmation. **Tape 8 ne supprime jamais un fichier audio.** L'avertissement précise qu'un autre patch peut utiliser ces prises.
- Plantage de Rack : l'en-tête des WAV est mis à jour toutes les quelques secondes, les prises restent lisibles. Celles que le patch ne connaît pas se récupèrent par l'import de WAV.
- Pour copier un morceau sur un autre ordinateur : le patch **et** son dossier audio.

# Import et export

- **Import** : WAV déposés sur une piste, ou par le menu ; copiés dans le dossier du morceau et convertis à sa fréquence, sans étirement.

- **Mix** : le morceau est joué une fois en temps réel et MASTER OUT est enregistré en WAV, avec la traîne des effets ; STOP interrompt, `CLIPPED` signale un mix trop fort. Les effets des AUX passent par des câbles Rack : un export accéléré ne les contiendrait pas.
- **Pistes séparées** : un WAV par piste depuis la mesure 1, tous de même longueur, avant mixage. Plus rapide que le temps réel.

# Hors de la v1

Time-stretch, changements de tempo ou de mesure en cours de morceau, gestion de plusieurs prises superposées, synchronisation sur une horloge externe, clips MIDI ou CV, contrôleur MIDI dédié.

# Tests (`tests/Tape8_test.cpp`)

28 groupes, lançables en parallèle avec chacun son dossier (`-d <dossier> <groupe>`) :

| Groupes | Ce qui est vérifié |
|---|---|
| `grid`, `tempo` | grille sans dérive, changement de tempo |
| `place`, `edit`, `live` | règles de montage, annulation, modification pendant la lecture |
| `trip`, `overdub`, `delay`, `monitor` | aller-retour, prises successives alignées, décalage d'entrée, écoute |
| `arm` | pistes armées et désarmées pendant une prise, au hasard, pour chaque grille et avec des entrées en retard : tout reste aligné à l'échantillon |
| `gain` | volume des clips ; STOP à l'arrêt |
| `clock`, `stop`, `punch`, `loop` | RUN, RESET et CLOCK, arrêts, enregistrement dans la zone, boucle |
| `slow`, `errors` | disque lent simulé, dossier impossible à créer, fichier ou forme d'onde absents, autre fréquence, fermeture pendant une prise |
| `fine` | boucle en doubles croches : lecture, horloge, enregistrement de la zone |
| `group`, `loud` | groupes et retour aux clips d'origine ; mesure LUFS |
| `channels`, `simplify` | onde par canal ; simplification des courbes |
| `curves`, `auto`, `pitch` | automation ; transposition |
| `bounce` | mix enregistré sur une piste : identique à l'échantillon près, effets compris, sans métronome ni ancien contenu |
| `mix`, `files` | niveaux et départs, import et export |

`soak [minutes] [vitesse] [dossier] [groupes 0..3]` : 8 lignes stéréo enregistrées puis relues sur la durée ; une ligne avec un groupe compte 8 pistes.

# Prochaines étapes (décidées le 2026-12-29)

1. **Automation** : codée, voir [Tape8_Automation_Specs.md](Tape8_Automation_Specs.md). Groupes de 8 pistes : [Tape8_Groups_Specs.md](Tape8_Groups_Specs.md).
2. **Pitch par clip** : codé (`src/Tape8Pitch.hpp`). ±12 demi-tons et centièmes ; Balanced par défaut, Smooth, Hits et Tape au choix. Version calculée depuis la prise d'origine dans un nouveau WAV ; le clip garde le lien vers l'origine.

3. **Retours du 2026-12-30** : codés.
   - *Others as loud as this clip* : volume des autres clips de la sélection réglé sur le clip du clic droit (LUFS, ITU-R BS.1770-4, fondus compris, +12 dB au plus).
   - *Group / Ungroup* : du premier au dernier clip sélectionné d'une piste, écrits dans un WAV `_GROUP`. Le clip garde ses clips d'origine (`Clip::parts`), enregistrés dans le patch. Au-delà de 0 dBFS, le fichier est écrit plus bas et le volume du clip compense (`partsGain`).
   - *Simplify* : Douglas-Peucker sur la courbe ou les points sélectionnés, aperçu pendant le réglage.
4. **Deuxième lot du 2026-12-30** : codé. Raccourcis de la façade, clic dans le vide, plusieurs automations en zoom, enregistrement du mix.

# Reste à valider par l'utilisateur

- Une vraie session, à l'oreille : 8 pistes stéréo pendant 10 min sur la carte son.
- Import par dépôt de fichiers et fenêtres de choix de fichier ou de dossier (non testables automatiquement).
- Décalage d'un synthé externe.
- Disque plein : codé, mais jamais provoqué par un test.
- Lisibilité de la façade à 100 % de zoom (1 155 px de large).
