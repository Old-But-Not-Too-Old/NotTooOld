# SEQUENCER LAB — Guide utilisateur

**Module : Sequencer Lab** · 28 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · séquenceur 64 pas

<p align="center"><img src="img/SequencerLab_panel.png" alt="Façade de Sequencer Lab dans VCV Rack" width="504"></p>

Sequencer Lab est un séquenceur mélodique mono-piste de 64 pas, pensé pour être joué avec un contrôleur MIDI
à 16 potards et 8 pads. On l'édite **par modes** : un pad choisit ce que l'on règle (note, durée de gate,
ratchets, accumulation, probabilité, mutation, slide ou réglages globaux), puis les 16 potards règlent
les 16 pas de la page affichée dans ce mode.

Les notes restent toujours dans la gamme choisie (27 gammes), même transposées, mutées ou modulées. Trois
sorties de hauteur donnent la note, sa tierce et sa quinte dans la gamme.

## Façade

<p align="center"><img src="img/SequencerLab_controls.png" alt="Potards, pads et flèches" width="504"></p>

| Élément | Rôle |
|---|---|
| **Écran** | Valeurs des 16 pas de la page dans le mode choisi, frise des 64 pas, tempo, gamme (voir [L'écran](#lécran)) |
| **Potards 1 à 16** | Rangée du haut = pas 1 à 8 de la page, rangée du bas = pas 9 à 16. En mode GLOBAL : les 16 réglages globaux |
| **Pads NOTE … GLOBAL** | Choix du mode d'édition. LED verte = mode sélectionné, ambre = mode temporaire ; à l'arrêt, elle clignote |
| **▲ (OCT+ / RUN)** | Appui court : octave + 1. Appui long : Run / Stop |
| **▼ (OCT− / RST)** | Appui court : octave − 1. Appui long : retour au premier pas (Reset) |
| **◀ ▶ (PAGE)** | Page précédente / suivante (pas 1–16, 17–32, 33–48, 49–64) |
| **◀ maintenue + pad (INIT)** | Remet à zéro les 64 pas du mode de ce pad (voir [Raccourcis](#raccourcis-boutons-maintenus)) |
| **▶ maintenue + pad (RAND)** | Randomise les 64 pas du mode de ce pad |
| **◀ + ▶ ensemble** | Annule la dernière remise à zéro ou randomisation |

<p align="center"><img src="img/SequencerLab_io.png" alt="Entrées et sorties" width="504"></p>

| Entrées | |
|---|---|
| **CLOCK** | Horloge externe. Non branchée, le module utilise son horloge interne (TEMPO) |
| **RESET** | Front montant : la lecture repart du premier pas |
| **TRANSP** | Transposition dans la gamme : −5 V … +5 V = −2 … +2 octaves |
| **MOD 1 à 4** | Modulations, −5 V … +5 V, chacune vers une destination au choix (mode GLOBAL) |

| Sorties | |
|---|---|
| **V/OCT** | Hauteur de la note jouée (C4 = 0 V), avec le slide |
| **3RD** | La tierce dans la gamme (2 degrés au-dessus) |
| **5TH** | La quinte dans la gamme (4 degrés au-dessus) |
| **GATE** | 0 / 10 V, avec les ratchets |

3RD et 5TH suivent la gamme : en do majeur, un do donne mi et sol, un ré donne fa et la. Avec les trois
sorties sur trois oscillateurs, on obtient des accords à trois sons qui restent dans la tonalité.

## Premiers pas

1. Brancher **V/OCT** et **GATE** sur une voix (oscillateur + enveloppe). Le module joue tout de suite à
   120 BPM : 16 pas en do majeur, tous sur la tonique.
2. Appuyer sur le pad **NOTE** et tourner les potards : chaque potard change la note d'un pas.
3. Appuyer sur **GLOBAL** : le potard 11 choisit la gamme, le potard 10 la tonique, le potard 9 le tempo,
   le potard 2 le dernier pas joué (pour une boucle de 8, 12 ou 64 pas).
4. Revenir sur **GATE**, **RATCH**, **PROB**… pour ajouter des notes liées, des répétitions, du hasard.

À la souris, les potards de la façade se comportent comme ceux d'un contrôleur : ils n'ont pas de valeur
propre, ils agissent **quand on les tourne**. Pour jouer avec un vrai contrôleur, voir
[Utiliser un contrôleur MIDI](#utiliser-un-contrôleur-midi).

## Les modes d'édition

Un **appui court** sur un pad sélectionne le mode. Un **appui long** (plus de 0,4 s) le rend
**temporaire** : on règle quelques valeurs pendant que le pad est tenu, et au relâchement on revient au
mode précédent. Le nom du mode est alors suivi d'une étoile.

![Mode GATE temporaire](img/SequencerLab_screen_temporary.png)

Les 16 potards règlent toujours les 16 pas de la **page** affichée (P1/4 à P4/4) ; ◀ ▶ changent de page.
Les pas hors de la boucle jouée restent éditables (ils sont affichés en plus sombre).

### NOTE

![Mode NOTE](img/SequencerLab_screen_note.png)

Note du pas, en degrés de la gamme, de −2 à +2 octaves autour de la tonique (potard au centre = tonique).
L'écran affiche le nom de la note (tonique, octave et transposition comprises). La note étant stockée en
degrés, changer de gamme ou de tonique garde la forme de la mélodie.

### GATE

![Mode GATE](img/SequencerLab_screen_gate.png)

Durée de la note, en 16 paliers de 1/16 (6 %) à 16/16 (100 %), 50 % au centre.

- **100 %** : la note est liée à la suivante (legato, pas de nouvelle attaque si le pas suivant joue).
- Tout à gauche, **TIE** : le pas ne rejoue pas de note, la note précédente continue (même hauteur, gate
  tenu). Une suite de pas TIE fait une note longue. Dans les autres modes, un pas TIE est signalé par un
  petit trait en bas à gauche de sa case.

### RATCH (ratchets)

![Mode RATCH](img/SequencerLab_screen_ratchet.png)

1 à 4 notes répétées dans la durée du pas (traits verticaux). Chaque répétition dure
`gate × durée du pas / nombre de ratchets`.

### ACCUM (accumulation)

![Mode ACCUM](img/SequencerLab_screen_accum.png)

De −4 à +4, centre = 0 (pas d'effet). À chaque fois que le pas est joué, sa note monte d'un degré de la
gamme de plus, jusqu'à N degrés, puis revient à la note d'origine :

- **+3** sur un do en do majeur : do, ré, mi, fa, do, ré, mi, fa…
- **−2** : do, si, la, do, si, la…

Chaque pas a son propre compteur ; RESET les remet tous à zéro. Un pas qui ne joue pas (probabilité) ne
fait pas avancer son compteur. Le décalage du pas en cours s'affiche en bas de l'écran (`ACC +2`).
Quelques pas en accumulation sur des longueurs différentes donnent des mélodies qui évoluent sur de longs
cycles.

### PROB (probabilité)

![Mode PROB](img/SequencerLab_screen_prob.png)

Chance que le pas joue. Centre = 100 % ; à gauche, de 90 % à 0 % par pas de 10 % ; à droite, des
conditions de cycle **1/2 … 1/8** : le pas ne joue qu'une fois tous les N passages de la boucle (1/3 = au
1er, 4e, 7e passage…). Un pas à **0 %** est muet : il est barré d'une croix rouge dans tous les modes.

### MUTATE

![Mode MUTATE](img/SequencerLab_screen_mutate.png)

De 0 à 100 % : à chaque passage, avec cette probabilité, la note est remplacée par une autre note de la
gamme proche de l'originale (jusqu'à une octave au-dessus ou en dessous à 100 %). La note écrite ne change
pas : la mélodie varie sans se perdre. Le bas de l'écran affiche `~` quand le pas en cours est muté.

### SLIDE

![Mode SLIDE](img/SequencerLab_screen_slide.png)

De 0 à 100 % : glissement de hauteur **en arrivant** sur ce pas, depuis la note précédente, sur une
fraction de la durée du pas. Le gate de la note précédente est prolongé : les deux notes sont liées, sans
nouvelle attaque (comme le slide d'une ligne de basse acide).

### GLOBAL

Voir [Le mode GLOBAL](#le-mode-global).

## L'écran

- **En-tête** : mode (avec `*` s'il est temporaire), page, ▶ (Run) ou ■ (Stop), tempo (ou `EXT` et la
  division quand CLOCK est branchée), octave si elle n'est pas à 0, tonique et gamme.
- **Matrice 8 × 2** : la disposition des potards. Le pas joué est en surbrillance.
- **Frise** : les 64 pas en 4 groupes. La boucle jouée en carrés pleins, le reste en pointillés, la page
  éditée encadrée, le pas joué en clair.
- **Bas** : numéro du pas joué, décalage d'accumulation, PICKUP ou JUMP.

### Fenêtre de valeur et pickup

Quand on tourne un potard, une fenêtre montre le pas, le mode et la valeur en grand pendant une seconde.

![Fenêtre de valeur](img/SequencerLab_screen_popup.png)

Après un changement de mode ou de page, les potards d'un contrôleur ne sont plus à la position des valeurs
affichées. Pour ne rien écraser, un potard ne modifie rien tant qu'il n'a pas **rejoint** la valeur
(**pickup**) : la fenêtre indique alors **PICKUP** et des flèches qui montrent dans quel sens tourner ; le
cadre rouge est la position du potard. Dès que le potard passe sur la valeur, il la reprend.

![Pickup : tourner vers la droite pour rejoindre la valeur](img/SequencerLab_screen_pickup.png)

Dans le menu, **Jump** désactive le pickup : la valeur saute à la position du potard dès qu'il bouge.

## Le mode GLOBAL

![Mode GLOBAL](img/SequencerLab_screen_global.png)

Les 16 potards règlent les réglages de la séquence. Sur l'écran, chaque valeur est précédée (en gris) du
numéro du potard qui la règle.

| Potard | Réglage | Valeurs |
|---|---|---|
| 1 | **FIRST** | Premier pas de la boucle (1 à 64) |
| 2 | **LAST** | Dernier pas de la boucle (2 à 64) ; si FIRST > LAST, la boucle est lue à l'envers |
| 3 | **SHIFT** (`SH`) | Décale le point de départ dans la boucle (0 à 63), sans toucher aux pas |
| 4 | **DIR** | Forward, Reverse, Ping-Pong (1 2 3 4 3 2…), Ping-Pong x2 (1 2 3 4 4 3 2 1 1…), Random, Brownian (un pas en avant, en arrière ou sur place au hasard) |
| 5 à 8 | **ATT 1 à 4** | Atténuverteurs des entrées MOD 1 à 4 (−100 % … +100 %) |
| 9 | **TEMPO** | 30 à 300 BPM, 120 au centre. Avec CLOCK branchée : /8, /4, /3, /2, x1, x2, x3, x4, x8 |
| 10 | **ROOT** | Tonique (C à B) |
| 11 | **SCALE** | Gamme (27 gammes, voir plus bas) |
| 12 | **TRANSPOSE** (`TR`) | Transposition générale dans la gamme, −7 à +7 degrés |
| 13 à 16 | **DEST 1 à 4** | Destination des modulations MOD 1 à 4 |

- La boucle FIRST–LAST apparaît sur la frise ; le tempo pulse à la noire.
- `TR +2(+9)` : la valeur entre parenthèses est la transposition totale, quand une modulation ou l'entrée
  TRANSP s'y ajoute.
- `OCT` (octave, flèches ▲ ▼) et `SW` (swing, menu) sont rappelés en gris : ils se règlent ailleurs.
- **M1 à M4** : destination, atténuverteur et niveau de la modulation en direct.

**Gammes** : Chromatic, Major, Minor, Harm. minor, Mel. minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major penta, Minor penta, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog
(approximation en 12 demi-tons), Chinese, Hungarian minor, Hungarian major, Ukrainian dorian, Phrygian
dominant, Double harmonic, Neapolitan minor.

## Raccourcis (boutons maintenus)

Les flèches ◀ et ▶ servent aussi de touches de fonction : on **maintient** la flèche, puis on appuie sur un
pad. L'action porte sur **les 64 pas** du mode de ce pad (pas forcément le mode affiché). Les inscriptions
INIT et RAND sous les flèches le rappellent.

| Geste | Action |
|---|---|
| **◀ maintenue + pad** | **INIT** : remet les 64 pas de ce mode aux valeurs par défaut (notes sur la tonique, gate 50 %, 1 ratchet, accumulation 0, probabilité 100 %, mutation et slide 0) |
| **▶ maintenue + pad** | **RAND** : tire au hasard les 64 pas de ce mode |
| **◀ + ▶ ensemble** | **UNDO** : annule la dernière remise à zéro ou randomisation. Une deuxième fois : **REDO** |

![Confirmation d'une randomisation](img/SequencerLab_screen_random.png)

- L'écran confirme l'action pendant un peu plus d'une seconde.
- Le mode affiché et la page ne changent pas ; la flèche relâchée ne change pas de page.
- Le pad GLOBAL est sans effet dans un raccourci (le tempo et la gamme ne sont jamais tirés au hasard).
- L'annulation porte sur une seule action. Si l'on a retouché des pas au potard après une
  randomisation, l'annulation efface aussi ces retouches.

La randomisation est dosée pour rester musicale :

| Mode | Valeurs tirées |
|---|---|
| NOTE | entre une octave en dessous et une octave au-dessus de la tonique |
| GATE | 10 % de TIE, sinon de 25 à 100 % |
| RATCH | presque toujours 1, quelques 2 |
| ACCUM | 70 % de 0, sinon de ±1 à ±4 |
| PROB | 70 % de 100 %, sinon de 50 à 90 % ou 1/2 à 1/4 |
| MUTATE | 70 % de 0, sinon de 10 à 40 % |
| SLIDE | 75 % de 0, sinon de 20 à 60 % |

Astuce : randomiser NOTE plusieurs fois de suite jusqu'à trouver une phrase intéressante, puis
randomiser PROB et MUTATE pour la faire vivre ; UNDO revient au tirage précédent.

**À la souris**, on ne peut pas tenir deux boutons. Un **clic droit sur ◀** ouvre un menu *Reset a mode*
avec la liste des modes, un **clic droit sur ▶** un menu *Randomize a mode* ; les deux proposent aussi
Undo / Redo. Le menu du module (clic droit sur la façade) propose les mêmes actions pour le mode affiché.

## Horloge, Run, Reset

- Un pas = une double croche (4 pas par noire).
- **Horloge interne** (CLOCK non branchée) : potard 9 du mode GLOBAL, 30 à 300 BPM, 120 au centre.
- **Horloge externe** : le potard 9 devient une division / multiplication. Ce que vaut une impulsion se
  règle dans le menu (*CLOCK input*) : 1 pas (défaut), 1 croche, 1 noire ou 24 PPQN. Les multiplications
  s'appuient sur l'intervalle mesuré entre deux impulsions.
- **Run / Stop** : appui long sur ▲. À l'arrêt, le gate est bas et la LED du mode clignote. L'état est
  enregistré avec le patch.
- **Reset** : entrée RESET ou appui long sur ▼. La lecture repart du premier pas de la boucle, les
  compteurs d'accumulation et de probabilité 1/N repartent à zéro.
- **Swing** (menu) : de 50 % (sans swing) à 75 % ; retarde un pas sur deux.

## Modulations et transposition

**MOD 1 à 4** : chaque entrée (−5 V … +5 V) est multipliée par son atténuverteur (potards 5 à 8 du mode
GLOBAL) et envoyée vers une destination (potards 13 à 16) :

| Destination | Effet à pleine modulation (±5 V, ATT ±100 %) |
|---|---|
| NOTE | ±2 octaves, en degrés de la gamme |
| GATE | ±16 paliers (ne descend pas jusqu'à TIE) |
| RATCH | ±3 ratchets |
| ACCUM | ±4 |
| PROB | ±100 % (les conditions 1/N ne sont pas modulées) |
| MUTA | ±100 % |
| SLIDE | ±100 % |
| FIRST, LAST, SHIFT | ±63 pas |
| TRANS | ±7 degrés |

La modulation s'applique à tous les pas, et elle est lue au début de chaque pas : une note ne change pas
en cours de route. Plusieurs modulations vers la même destination s'additionnent.

**Transposition**, trois façons de transposer **sans sortir de la gamme** :

- le potard 12 du mode GLOBAL (−7 à +7 degrés) ;
- une modulation vers TRANS ;
- l'entrée **TRANSP** : −5 V … +5 V = −2 … +2 octaves. Un degré vaut 5 V divisés par deux fois le nombre de
  notes de la gamme, soit environ 0,36 V pour une gamme de 7 notes. Elle s'ajoute aux deux autres.

Pour transposer en demi-tons (en sortant de la gamme), changer la tonique (potard 10) ; pour changer
d'octave, utiliser ▲ ▼.

## Utiliser un contrôleur MIDI

Sequencer Lab ne lit pas le MIDI lui-même : on associe ses contrôles à ceux du contrôleur avec le module
**MIDI-MAP** de VCV Rack (cliquer sur une case de MIDI-MAP, toucher un contrôle du module, puis bouger le
potard ou le bouton du contrôleur).

1. Associer les **16 potards** du module aux 16 potards du contrôleur, dans le même ordre (rangée du haut
   = 1 à 8).
2. Associer les **8 pads** et les **4 flèches**. MIDI-MAP n'utilise que les messages **CC** : régler les
   pads et les boutons du contrôleur pour qu'ils envoient des CC **en mode momentané** (127 à l'appui, 0 au
   relâchement), sinon les appuis longs et les raccourcis ne fonctionnent pas.
3. Dans le menu de MIDI-MAP, désactiver **Smooth CC** : sinon la valeur d'un potard glisse et passe par
   des valeurs intermédiaires.

Le module ne déplace jamais ses potards : changer de mode ne renvoie pas les positions des potards vers
les nouvelles valeurs, et le [pickup](#fenêtre-de-valeur-et-pickup) évite les sauts. Le module n'envoie
rien vers le contrôleur (pas de retour sur ses LEDs) : l'état des modes se lit sur l'écran et sur les LEDs
des pads de la façade.

**Exemple : Novation Launch Control (mk1).** Ses 16 potards, 8 pads et 4 flèches correspondent exactement
à la façade. Dans le logiciel Novation Components, dans un template *User*, régler les pads sur des
messages CC en mode momentané (par défaut, ils envoient des notes), puis faire les associations dans
MIDI-MAP. Sequencer Lab est une réalisation indépendante, ni affiliée à Novation ni approuvée par elle ;
tout contrôleur qui offre 16 potards et 12 boutons en CC convient.

## Menu

| Entrée | Rôle |
|---|---|
| *Knobs after a mode / page change* | **Pickup** (défaut) ou **Jump** |
| *CLOCK input* | Valeur d'une impulsion de CLOCK : 1 pas, 1 croche, 1 noire, 24 PPQN |
| *Swing* | 50 % (off), 54, 58, 62, 66, 70, 75 % |
| *Edited page follows the playhead* | La page affichée suit le pas joué |
| *Reset / Randomize the current mode* | Comme ◀ / ▶ + pad, pour le mode affiché |
| *Undo / Redo* | Comme ◀ + ▶ |
| *Initialize the sequence* | Remet tous les modes à leurs valeurs par défaut sur les 64 pas (annulable) |

La séquence (64 pas de chaque mode), les réglages globaux, l'octave, le swing, le mode, la page et l'état
Run / Stop sont enregistrés avec le patch.

## Annexe : 4ms MetaModule

Sequencer Lab existe aussi pour le 4ms MetaModule, avec la même façade et un écran adapté à celui du MetaModule.

- **Sans contrôleur**, le module joue la séquence enregistrée dans le patch : on peut la composer dans
  VCV Rack, puis transférer le patch.
- **Avec un contrôleur MIDI** branché au MetaModule : faire les associations dans VCV Rack avec MIDI-MAP
  (voir [Utiliser un contrôleur MIDI](#utiliser-un-contrôleur-midi)), puis les exporter avec le patch
  vers le MetaModule (seules les associations CC sont reprises, d'où les pads réglés en CC).
- Les potards du MetaModule peuvent aussi être associés aux 16 potards du module dans un knobset ; ils
  agissent quand on les tourne, avec le pickup.
- L'écran du module se lit mieux en ouvrant le module en grand sur l'écran du MetaModule. Il reprend
  celui de VCV Rack avec un texte plus gros et des couleurs propres : valeurs en jaune, informations
  secondaires en orange, numéros de potards en gris clair, pas hors plage et modulations coupées en gris
  foncé. La page GLOBAL est réorganisée en lignes, l'octave passe dans le bas de l'écran, et la fenêtre
  de valeur ou de confirmation remplace le contenu de l'écran au lieu de s'afficher par-dessus.
- Les raccourcis demandent deux boutons tenus en même temps : ils passent par le contrôleur MIDI (les menus
  de clic droit n'existent pas sur le MetaModule).

### L'écran sur le MetaModule

Captures du simulateur du MetaModule (rendu identique au matériel). Le module en plein écran :

<p align="center"><img src="img/SequencerLab_mm_module.png" alt="Sequencer Lab en plein écran sur le MetaModule" width="480"></p>

Pour afficher l'écran seul, en grand : dans la liste des éléments du module, **Displays > Display 0**.
Voici cette vue dans chaque mode, avec la même séquence (plage 1-12 : les pas 13 à 16 sont en gris foncé ;
pas 6 muet ; octave +1) :

<table>
<tr>
<td align="center"><img src="img/SequencerLab_mm_NOTE.png" alt="Écran du MetaModule : NOTE" width="320"><br>NOTE</td>
<td align="center"><img src="img/SequencerLab_mm_GATE.png" alt="Écran du MetaModule : GATE (fenêtre de valeur : potard 1 tourné, pas encore rattrapé)" width="320"><br>GATE (fenêtre de valeur : potard 1 tourné, pas encore rattrapé)</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_RATCHET.png" alt="Écran du MetaModule : RATCHET" width="320"><br>RATCHET</td>
<td align="center"><img src="img/SequencerLab_mm_ACCUM.png" alt="Écran du MetaModule : ACCUM" width="320"><br>ACCUM</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_PROB.png" alt="Écran du MetaModule : PROB" width="320"><br>PROB</td>
<td align="center"><img src="img/SequencerLab_mm_MUTATE.png" alt="Écran du MetaModule : MUTATE" width="320"><br>MUTATE</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_SLIDE.png" alt="Écran du MetaModule : SLIDE" width="320"><br>SLIDE</td>
<td align="center"><img src="img/SequencerLab_mm_GLOBAL.png" alt="Écran du MetaModule : GLOBAL" width="320"><br>GLOBAL</td>
</tr>
</table>
