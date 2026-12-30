# SEQTRACKER — Guide utilisateur

**Module : SeqTracker** · 28 HP (53 grille ouverte) · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · séquenceur CV / gate à 8 pistes dans l'esprit d'un tracker, joué à la souris ou sur deux contrôleurs MIDI

<p align="center"><img src="img/SeqTracker_panel.png" alt="Façade de SeqTracker dans VCV Rack" width="504"></p>

SeqTracker est un **séquenceur à 8 pistes** qui écrit la musique ligne par ligne, comme un tracker : une
note, une vélocité, une longueur, une probabilité et deux **commandes** par ligne (répétitions, glissés,
conditions, notes au hasard, sauts…). Il ne produit pas de son : chaque piste a deux sorties, pour piloter
une voix, une percussion ou deux modulations. Il s'inspire du Tracker de Polyend (remplissage, mode
Performance) et du NerdSEQ de XOR Electronics (patterns indépendants, CV / gate) : c'est une réalisation
indépendante, ni affiliée à ces marques ni approuvée par elles.

**Pas besoin de connaître les trackers.** Et contrairement à eux, **rien ne défile** : l'écran montre
8 lignes fixes, et c'est la tête de lecture qui descend.

Le module se joue **à la souris** ([§ 3.4](#34-à-la-souris-et-au-clavier)) ou, plus à l'aise en direct, sur
**deux contrôleurs MIDI**, dont il allume lui-même les LED :

- une **grille 8 × 8** (Novation Launchpad Mini, première génération), sur le canal 1 ;
- un **contrôleur de 16 potards** (Novation Launch Control, première génération, template d'usine 1), sur
  le canal 9.

Au programme :

- 8 pistes × **8 patterns** × **64 lignes** ; longueur, vitesse, swing et sens de lecture par piste ;
- trois types de piste : **NOTE** (V/oct et gate), **DRUM** (trig et vélocité), **MOD** (deux CV) ;
- **20 commandes**, deux par ligne, dont 8 qui lisent les entrées CV ;
- **GEN**, un générateur qu'on écoute pendant qu'on le règle, et **MAGIC**, qui remplit une piste au hasard ;
- **PERF**, des effets joués avec les pads, qui ne modifient jamais les patterns ;
- clavier dans la gamme, enregistrement pas à pas ou en direct, métronome ;
- chaînes de patterns, **morceau** de 64 étapes, **64 presets** dans le patch, 16 niveaux d'annulation.

## Sommaire

1. [Façade](#1-façade)
2. [Mise en route](#2-mise-en-route)
3. [Les deux contrôleurs](#3-les-deux-contrôleurs), et [la souris](#34-à-la-souris-et-au-clavier)
4. [Les mots du tracker](#4-les-mots-du-tracker)
5. [L'écran](#5-lécran)
6. [Écrire : les vues LINE et TRCK](#6-écrire--les-vues-line-et-trck)
7. [Les commandes FX1 et FX2](#7-les-commandes-fx1-et-fx2)
8. [Les pages de potards TRCK, ROW et SETUP](#8-les-pages-de-potards-trck-row-et-setup)
9. [Patterns et chaînes : la vue PATT](#9-patterns-et-chaînes--la-vue-patt)
10. [Clavier et enregistrement : la vue KEYS](#10-clavier-et-enregistrement--la-vue-keys)
11. [Le générateur : la vue GEN](#11-le-générateur--la-vue-gen)
12. [Jouer en direct : la vue PERF](#12-jouer-en-direct--la-vue-perf)
13. [Le morceau : la vue SONG](#13-le-morceau--la-vue-song)
14. [Les presets](#14-les-presets)
15. [Annuler, effacer, copier, muter](#15-annuler-effacer-copier-muter)
16. [Entrées, sorties et métronome](#16-entrées-sorties-et-métronome)
17. [Menu et sauvegarde](#17-menu-et-sauvegarde)
18. [Aide-mémoire et questions courantes](#18-aide-mémoire-et-questions-courantes)
19. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## 1. Façade

| Élément | Rôle |
|---|---|
| **Écran** | lignes, réglages des 16 potards, messages (§ 5) |
| **1 à 8** (à gauche de l'écran) | piste : clic = sélection, clic droit = mute ; le petit numéro est celui de son pattern (§ 3.4) |
| **TAKE CONTROLLERS** | donne les contrôleurs MIDI à ce module (§ 3.4) |
| **OPEN GRID** | ouvre la grille à droite du module, pour jouer à la souris (§ 3.4) |
| **PLAY** | lecture / arrêt ; la lecture repart du début |
| **BPM** | tempo, 30 à 300 (le même réglage que BPM de la page SETUP) |
| **MIDI GRID / KNOBS** | LED : un message arrive de la grille / des potards |
| **CLK**, **RST**, **RUN**, **FILL** | entrées d'horloge, de retour au début, de lecture et de Fill (§ 16) |
| **CV 1 à 8** | entrées lues par les commandes `CV1` à `CV8` (§ 7.6) |
| **X1–X8**, **Y1–Y8** | deux sorties par piste ; leur rôle dépend du type de la piste (§ 4.2) |
| LED au-dessus des sorties | type de la piste : verte NOTE, rouge DRUM, orange MOD |
| **CLK**, **RST**, **RUN** (à droite) | sorties d'horloge, de retour au début et de lecture (§ 16.2) |
| **CLICK** | sortie audio du métronome (§ 16.3) |

Les contrôleurs ne sont pas obligatoires : tout se fait aussi à la souris (§ 3.4).

## 2. Mise en route

**Sans contrôleur**, sautez le branchement et cliquez sur **OPEN GRID** : la grille s'ouvre avec les mêmes
boutons. *Appuyer* = clic, *maintenir* ou *garder appuyé* = clic droit, *tourner un potard* = glisser sa case sur
l'écran (§ 3.4).

1. **Branchez les contrôleurs**, puis ajoutez SeqTracker. Dans VCV Rack, il choisit tout seul les
   périphériques dont le nom contient « Launchpad » et « Launch Control ». Sinon, choisissez-les dans le menu
   du module (§ 17). Si les potards ne font rien, choisissez aussi *Select knob template: factory 1 (SysEx)*.
2. **Câblez une voix** : X1 vers l'entrée V/oct d'un oscillateur, Y1 vers le gate de son enveloppe.
3. **Posez des lignes** : appuyez sur quelques pads de la première colonne. Chaque pad est une ligne de la
   piste 1, de haut en bas.
4. **Lancez la lecture** avec **▲** du contrôleur de potards. La tête de lecture rouge descend.
5. **Changez une note** : gardez un pad appuyé et tournez le **potard 1** (NOTE). Le potard 2 règle la
   vélocité, le 3 la longueur, le 4 la probabilité.
6. **Ajoutez une commande** : pad appuyé, tournez le **potard 5** (FX1) jusqu'à `RTR`, puis le **potard 6**
   (VAL1) sur 4 : la note se répète 4 fois.
7. **Une percussion** : bouton **2** au-dessus de la grille (piste 2), pad **2** du contrôleur de potards
   (page TRCK), potard 1 (TYPE) sur `DRUM`. X2 donne le trig, Y2 la vélocité. Revenez à la page LINE avec le
   pad 1.
8. **Laissez le module proposer** : gardez **E** appuyé et pressez **3**. La piste 3 se remplit au hasard
   (MAGIC). Recommencez jusqu'à ce que cela plaise ; **G** (appui bref) revient en arrière.
9. **Choisissez une gamme** : pad **4** (SETUP), potard 2 (SCAL) et potard 3 (ROOT). Tout ce qui est écrit
   suit.

## 3. Les deux contrôleurs

<p align="center"><img src="img/SeqTracker_fr_controllers.svg" alt="La grille et le contrôleur de potards" width="700"></p>

### 3.1 La grille

- Les boutons **1 à 8**, en haut, sont les **pistes**, chacune au-dessus de sa colonne. Un appui sélectionne.
- Les boutons **A à F**, à droite, choisissent la **vue**. Un **appui bref** (moins de 0,4 s) y reste ; un
  bouton **tenu** agit seulement pendant l'appui.
- **G** et **H** annulent et rétablissent (appui bref), effacent et copient (tenus).

| Bouton | Appui bref | Tenu |
|---|---|---|
| **A** LINE | 8 pistes, 8 lignes (§ 6.1) | le **plan** : choisir une piste et une page (§ 6.3) |
| **B** TRCK | les 64 lignes d'une piste (§ 6.2) | B + pad : dernière ligne du pattern (LAST) |
| **C** PATT | les patterns (§ 9) | C + pad : les 8 pistes passent à cette rangée de patterns |
| **D** KEYS | clavier ; encore D : enregistrement (§ 10) | clavier le temps de l'appui |
| **E** GEN | générateur ; encore E : nouveau tirage (§ 11) | E + 1–8 : MAGIC sur cette piste |
| **F** PERF | effets joués aux pads ; encore F : tout arrêter (§ 12) | effets le temps de l'appui ; F + 1–8 : mute |
| **G** UNDO | annuler | G + pad, ou G + 1–8 : effacer (§ 15) |
| **H** REDO | rétablir | H + source + destination : copier (§ 15) |

### 3.2 Les potards

<p align="center"><img src="img/SeqTracker_fr_launchcontrol.svg" alt="Le contrôleur de potards et ses LED" width="760"></p>

| Élément | Rôle |
|---|---|
| **16 potards** | les réglages de la page affichée ; l'écran en montre les 16 cases, dans le même ordre |
| Pad 1 **LINE** | la ligne tenue, ou les valeurs des nouvelles lignes (§ 6.4) |
| Pad 2 **TRCK** | les réglages de la piste (§ 8.1) |
| Pad 3 **ROW** | une rangée de lignes sur les 8 pistes (§ 8.2) |
| Pad 4 **SETUP** | tempo, gamme, horloge, enregistrement, métronome (§ 8.3) |
| Pad 5 | libre |
| Pad 6 **SONG** | le morceau ; encore : ON / OFF (§ 13) |
| Pad 7 **FILL** | tenu : Fill (§ 7.3) |
| Pad 8 **PRESETS** | les presets (§ 14) |
| **▲** | lecture / arrêt |
| **▼** tenu + potard | règle toutes les lignes remplies du pattern (§ 6.4) |
| **◄ ►** | page de 8 lignes précédente / suivante ; dans la vue KEYS : octave |
| **◄ + ►** ensemble | **FOLW** : la page suit, ou ne suit pas, la lecture (§ 5.1) |

Les vues PATT, GEN, PERF et SONG affichent leurs propres réglages sur les potards. On en sort avec une autre
vue (A à F) ou avec un des pads 1 à 4, et on retrouve la page d'avant.

**Pas de saut de valeur.** Les potards servent à plusieurs pages : leur position ne correspond pas forcément à
la valeur affichée. Seul le mouvement compte ; la valeur rejoint la position du potard au fil de la course.
Pour atteindre une extrémité, allez jusqu'à la butée.

### 3.3 Les gestes avec les potards

<p align="center"><img src="img/SeqTracker_fr_knob_gestures.svg" alt="Gestes avec le contrôleur de potards" width="760"></p>

### 3.4 À la souris et au clavier

Les contrôleurs ne sont pas obligatoires : tous les gestes de ce guide se font aussi à la souris, avec les mêmes
boutons. Le bouton **OPEN GRID**, à droite de l'écran, ouvre la grille ; **CLOSE GRID** la referme. Les modules
de droite sont poussés, puis ramenés à leur place.

<p align="center"><img src="img/SeqTracker_unfolded.png" alt="SeqTracker, grille ouverte dans VCV Rack" width="716"></p>

**Une seule règle : clic = appuyer, clic droit = garder appuyé.** Ce qui est tenu reste tenu (cadre blanc)
jusqu'au clic suivant dessus. **Échap** lâche tout. Lâcher une ligne tenue ne l'efface pas.

| Pour… | À la souris |
|---|---|
| poser ou effacer une ligne | clic sur son pad, ou directement sur l'écran |
| régler une ligne | clic droit sur la ligne, puis glisser les cases des potards |
| régler plusieurs lignes ensemble | clic droit sur chacune, puis glisser |
| choisir une piste, la muter | clic, clic droit sur **1 à 8**, à gauche de l'écran |
| tourner un potard | glisser sa case vers le haut ou le bas ; **Ctrl** = réglage fin ; double-clic = valeur par défaut |
| changer de vue | clic sur **LINE** à **PERF**, à droite de la grille |
| changer de page de potards | clic sur **LINE**, **TRCK**, **ROW**, **SETUP**, sous la grille |
| annuler, rétablir | clic sur **UNDO**, **REDO** |
| effacer | clic droit sur **UNDO**, puis clic sur les lignes, les patterns ou les pistes du haut |
| copier | clic droit sur **REDO**, clic sur la source, puis sur la destination |
| MAGIC | clic droit sur **GEN**, puis clic sur une piste du haut |
| tenir une note (KEYS) ou un effet (PERF) | clic droit sur le pad |
| enchaîner des patterns (PATT) | clic droit sur le premier, clic sur le dernier |
| régler toutes les lignes du pattern (▼) | clic sur **ALL**, glisser, puis clic sur **ALL** |
| page suivie ou non (◄ + ►) | clic droit sur **<**, puis clic sur **>** |

- **Volet fermé**, on garde les pistes et leurs mutes, les lignes de l'écran et les cases des potards. Les pads de
  la vue KEYS et les pages de potards demandent la grille ouverte.
- **Au clavier**, la souris sur le module : **1 à 8** pour les pistes, **A à H** pour les boutons de droite. Une
  touche gardée appuyée vaut un bouton tenu.
- La **ligne d'aide**, en bas du volet, dit ce que fera un clic à l'endroit pointé.
- Le menu du module s'ouvre par un clic droit sur la façade ou sur une case de potard.

**Avec les contrôleurs.** Souris et contrôleurs marchent en même temps. Quand plusieurs modules se partagent les
contrôleurs (§ 17), un clic sur **TAKE CONTROLLERS** les donne à ce module : son cadre devient vert et le bouton
affiche **CONTROLLERS HERE**. Les autres modules restent jouables à la souris, et ce qu'elle tient reste tenu quand
les contrôleurs partent.

## 4. Les mots du tracker

### 4.1 Ligne, pattern, page

- Une **ligne** est un pas du séquenceur. À vitesse ×1, elle dure une double croche.
- Un **pattern** est une suite de lignes d'**une** piste. Il se lit de la ligne 1 à la ligne **LAST** (16 au
  départ, 64 au plus), puis recommence. Chaque piste a 8 patterns, sans lien avec ceux des autres.
- Une **page** est un groupe de 8 lignes : 1–8, 9–16, 17–24…

Chaque ligne contient :

| Colonne | Contenu |
|---|---|
| **NOTE** | vide, une note, ou `OFF` (coupe le gate en cours) |
| **VEL** | vélocité, 0 à 127 |
| **LEN** | longueur de la note, en lignes |
| **PROB** | probabilité de jouer, 0 à 100 % |
| **FX1, VAL1** | première commande et sa valeur |
| **FX2, VAL2** | deuxième commande et sa valeur |

Les notes sont enregistrées en **degrés de la gamme** : changer SCAL ou ROOT réharmonise tout, sans rien
réécrire.

### 4.2 Les trois types de piste

Le type se règle avec TYPE (page TRCK). Il change le nom des colonnes, à l'écran comme sur les potards :

| Type | Première colonne | Deuxième | LEN | Sortie X | Sortie Y |
|---|---|---|---|---|---|
| **NOTE** | **NOTE** : note ou `OFF` | **VEL** | longueur du gate | V/oct (do 4 = 0 V) | gate 10 V |
| **DRUM** | **TRG** : `ON` ou vide | **VEL** | `---` | trig 10 V | vélocité, 0 à 10 V |
| **MOD** | **X** : valeur | **Y** : valeur | `---` | CV | CV |

- **LEN n'agit que sur les pistes NOTE.** Ailleurs, l'écran affiche `---` et le potard 3 ne fait rien. La durée
  du trig DRUM se règle avec TRIG (page TRCK).
- **DRUM** : la vélocité reste sur Y jusqu'au trig suivant.
- **MOD** : une ligne vide garde les valeurs précédentes ; la commande `GLD` remplace la marche par une rampe.
- Changer le type d'une piste ne détruit pas ses lignes : elles sont seulement lues autrement.

## 5. L'écran

<p align="center"><img src="img/SeqTracker_fr_screen_zones.svg" alt="Les quatre zones de l'écran" width="760"></p>

- **Huit colonnes, au même endroit partout** : les pistes, les champs d'une ligne et les potards sont alignés
  entre eux, et avec les colonnes de la grille.
- **En-tête** : quand un potard tourne, son nom complet et sa valeur (« 4 Condition: FIL ») ; sinon les
  messages, ou la piste, le pattern et la page. À droite : `SONG` si le morceau est ON, le tempo, et un
  triangle vert (lecture) ou un carré (arrêt).
- **Mini-carte** : les petits traits sous chaque numéro de piste sont ses pages. Le trait rouge est celle qui
  joue.
- **Lignes** : vert = note, blanc = vélocité DRUM ou valeur MOD, **orange = la ligne porte une commande**, fond
  rouge = tête de lecture, fond orange = ligne tenue.
- **16 cases** : contour vif = dernier potard tourné ; fond orange = valeurs de la ligne tenue.

### 5.1 La page suit-elle la lecture ? (FOLW)

- **OFF** (au départ) : la page affichée est celle qu'on a choisie. On ne voit une tête de lecture que si sa
  piste joue dans cette page.
- **ON** : la page suit la piste sélectionnée, en changeant d'un coup toutes les 8 lignes, jamais en défilant.
  Les flèches ◄ ► restent allumées en vert.

On change avec **◄ et ► ensemble**, avec FOLW (page SETUP) ou au menu.

## 6. Écrire : les vues LINE et TRCK

<p align="center"><img src="img/SeqTracker_fr_gestures_lines.svg" alt="Gestes sur les lignes" width="760"></p>

### 6.1 LINE (A) : les 8 pistes

<p align="center"><img src="img/SeqTracker_fr_view_line.svg" alt="Vue LINE sur la grille" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_line.png" alt="Écran de la vue LINE" width="480"></p>

Une colonne = une piste, une rangée = une ligne de la page affichée.

- **Pad vide** : pose une ligne, avec la dernière note utilisée sur cette piste et les valeurs des nouvelles
  lignes (§ 6.4).
- **Pad rempli** : vide la ligne au relâchement, sauf si un potard a tourné pendant l'appui.
- **Pad tenu + potards** : règle la ligne.
- À l'arrêt, un pad fait entendre sa ligne. L'appui sélectionne aussi la piste.
- Une ligne posée après LAST est gardée mais ne joue pas (message « AFTER THE LAST LINE »).

L'écran ne montre qu'une information par piste : la note (NOTE), la vélocité (DRUM) ou la valeur X (MOD).

### 6.2 TRCK (B) : une piste entière

<p align="center"><img src="img/SeqTracker_fr_view_track.svg" alt="Vue TRCK sur la grille" width="700"></p>

La grille montre les **64 lignes** de la piste sélectionnée. **Chaque colonne est une page** : on lit la
première de haut en bas, puis la suivante. Les gestes sont ceux de la vue LINE. L'écran affiche toutes les
colonnes de 8 lignes :

<p align="center"><img src="img/SeqTracker_screen_track_note.png" alt="Vue TRCK d'une piste NOTE" width="480"></p>

<p align="center"><img src="img/SeqTracker_screen_track_drum.png" alt="Vue TRCK d'une piste DRUM : TRG, VEL et LEN remplacé par ---" width="480"></p>

<p align="center"><img src="img/SeqTracker_screen_track_mod.png" alt="Vue TRCK d'une piste MOD : X, Y et LEN remplacé par ---" width="480"></p>

**B tenu + pad** : ce pad devient la **dernière ligne** du pattern (il s'allume en orange faible). C'est la
manière la plus rapide de changer la longueur d'une piste. On peut aussi tourner LAST (page TRCK).

### 6.3 Aller à une autre page : le plan (A tenu)

<p align="center"><img src="img/SeqTracker_fr_view_plan.svg" alt="Le plan, bouton A tenu" width="700"></p>

Gardez **A** appuyé : chaque colonne est une piste, chaque rangée une page de 8 lignes. Appuyez sur un pad pour
sélectionner cette piste et afficher cette page. **◄ ►** passent aussi d'une page à l'autre.

### 6.4 La page de potards LINE (pad 1)

<p align="center"><img src="img/SeqTracker_screen_line_new.png" alt="Pad tenu : les valeurs de la ligne sur fond orange" width="480"></p>

| Potard | Nom | Valeurs |
|---|---|---|
| 1 | **NOTE** | vide (`---`), `OFF`, puis 73 degrés de la gamme (±36 autour de la fondamentale) ; DRUM **TRG** : vide ou `ON` ; MOD **X** : vide, puis 0 à 127 (−64 à +63 si la plage est ±5 V) |
| 2 | **VEL** | 0 à 127 ; MOD : **Y**, 0 à 127 (−64 à +63 si la plage est ±5 V) |
| 3 | **LEN** | 1/8, 1/4, 1/2, 3/4, 1, 1.5, 2, 3, 4, 6, 8, 12, 16, 32, 64 lignes, ou `INF` (jusqu'à la note suivante ou un `OFF`) ; DRUM et MOD : `---` |
| 4 | **PROB** | 0 à 100 % : chance que la ligne joue à chaque passage |
| 5 | **FX1** | première commande (§ 7) |
| 6 | **VAL1** | sa valeur |
| 7 | **FX2** | deuxième commande |
| 8 | **VAL2** | sa valeur |
| 9 à 16 | — | libres |

Ce que règlent ces potards dépend de ce qu'on tient :

- **un pad tenu** : cette ligne ;
- **plusieurs pads tenus** : la **même variation** sur chaque ligne (les écarts sont gardés) ; pour FX1 et FX2,
  la même commande partout ;
- **▼ tenu** : la même valeur sur **toutes les lignes remplies** du pattern, et sur les prochaines. Pour VAL1 et
  VAL2, seulement là où la commande est celle affichée ;
- **rien** : les valeurs des **nouvelles lignes** de la piste. Les lignes déjà posées ne changent pas.

**Pour enlever une commande** : pad tenu, potard FX1 (ou FX2) à fond à gauche, sur `---`.

## 7. Les commandes FX1 et FX2

Une commande change la façon dont sa ligne joue. Chaque ligne peut en porter **deux**. On choisit la commande
avec FX1 (ou FX2) et sa valeur avec VAL1 (ou VAL2) ; elle prend d'abord sa valeur de départ. Le nom complet
s'affiche en haut de l'écran.

FX1 et FX2 sont équivalentes : l'ordre ne compte pas, sauf si les deux règlent la même chose (deux répétitions,
par exemple) : FX2 l'emporte alors.

| Commande | Effet | Valeurs | Départ | Pistes |
|---|---|---|---|---|
| `---` | aucune commande | — | — | — |
| **`RTR`** | répète la note | 2 à 16 fois | 4 | NOTE, DRUM |
| **`RUP`** | répète, de plus en plus fort | 2 à 16 fois | 4 | NOTE, DRUM |
| **`RDN`** | répète, de moins en moins fort | 2 à 16 fois | 4 | NOTE, DRUM |
| **`DLY`** | retarde la ligne | 0 à 95 % d'une ligne | 50 | toutes |
| **`GLD`** | glisse vers la note ou les valeurs | 1 à 127 seizièmes de ligne | 16 | NOTE, MOD |
| **`CND`** | condition pour jouer | voir § 7.3 | 1:2 | toutes |
| **`RND`** | note au hasard autour de la note écrite | ±1 à ±14 degrés | 2 | NOTE |
| **`RVL`** | vélocité au hasard autour de la valeur écrite | ±1 à ±127 | 30 | toutes (MOD : Y) |
| **`ACC`** | monte ou descend d'un degré à chaque passage | −8 à +8 | +3 | NOTE |
| **`TRS`** | transpose la suite du pattern | −24 à +24 degrés | 0 | NOTE |
| **`JMP`** | saute à une ligne | 1 à 64 | 1 | toutes |
| **`NXT`** | choisit le pattern suivant | 1 à 8 | 1 | toutes |
| **`CV1`** à **`CV8`** | ajoute une entrée CV | −100 à +100 % | +100 | toutes |

### 7.1 Répéter et retarder : RTR, RUP, RDN, DLY

<p align="center"><img src="img/SeqTracker_fr_commands.svg" alt="Effet des commandes RTR, RUP, RDN, DLY et GLD sur les sorties X et Y" width="760"></p>

- **`RTR n`** : n notes régulières dans la durée de la ligne. `RTR 3` sur une double croche donne un triolet.
- **`RUP n`** : la première répétition est à 25 % de la vélocité écrite, la dernière à 100 %. **`RDN n`** : le
  contraire. Sur une piste NOTE, la vélocité ne se voit qu'avec VGAT, ou par une piste MOD qui la lit
  (SRCX = `VELn`, § 8.1).
- Sur une piste NOTE, chaque répétition est raccourcie pour laisser le gate se refermer. LEN est partagée entre
  les répétitions : `RTR 4` avec LEN 1/2 donne quatre gates d'un huitième de ligne.
- **`DLY n`** : la ligne joue n % plus tard. 50 = au milieu de la ligne ; 5 à 15 donne un léger retard humain.
- **`DLY` et `RTR` ensemble** : les répétitions se partagent le temps qui reste. `DLY 50` + `RTR 2` : deux notes
  dans la deuxième moitié de la ligne.

### 7.2 Glisser : GLD

La valeur est une durée en seizièmes de ligne : `16` = une ligne, `8` = une demi-ligne, `64` = quatre lignes.

- **NOTE** : X glisse de la note précédente à celle-ci. Si le gate est encore haut, il n'est **pas** redéclenché
  (legato). Donnez donc à la note d'avant une longueur LEN d'au moins une ligne (ou `INF`).
- **MOD** : X et Y rejoignent les nouvelles valeurs en rampe. Deux lignes avec `GLD 64` écartées de 4 lignes
  font un triangle continu.
- GLID (page TRCK) donne un glissé à toutes les lignes ; `GLD` le remplace sur sa ligne.

### 7.3 Jouer sous condition : CND

| Valeur | La ligne joue… |
|---|---|
| `1:2`, `2:2` | un passage sur deux : le premier, ou le deuxième |
| `1:3`, `2:3`, `3:3` | le premier, deuxième ou troisième passage sur trois |
| `1:4`, `2:4`, `3:4`, `4:4` | un passage sur quatre |
| `1ST` | seulement au premier passage après le départ ou le changement de pattern |
| `FIL` | seulement pendant le **Fill** |
| `NOF` | seulement **hors** du Fill |

On compte les passages **de la ligne elle-même**. Le **Fill** est en marche tant que le **pad 7** est tenu ou que
l'entrée FILL est haute. Écrivez un roulement avec `CND FIL`, et remplacez-y le motif normal avec `CND NOF` : le
pad 7 passe de l'un à l'autre.

<p align="center"><img src="img/SeqTracker_screen_line_held.png" alt="Une ligne DRUM avec la commande CND FIL" width="480"></p>

**Si la condition ou la probabilité échoue, rien n'agit sur la ligne : ni la note, ni l'autre commande.** On peut
donc rendre une commande conditionnelle : `JMP 1` avec `CND 4:4` ne saute qu'une fois sur quatre. Deux
conditions sur la même ligne doivent être vraies toutes les deux.

### 7.4 Varier : RND, RVL, ACC

- **`RND n`** : à chaque passage, une note tirée entre −n et +n degrés autour de la note écrite, toujours dans
  la gamme. En gamme de 7 notes, `RND 7` va d'une octave en dessous à une octave au-dessus.
- **`RVL n`** : pareil pour la vélocité (de 1 à 127). `RVL 20` suffit à rendre une charley vivante.
- **`ACC n`** : la première fois la note écrite, puis un degré de plus à chaque passage, jusqu'à n, puis retour au
  départ. `ACC +3` donne un cycle de 4 passages : 0, +1, +2, +3. Une valeur négative descend.

### 7.5 Transposer et se déplacer : TRS, JMP, NXT

Ces trois commandes peuvent être posées sur une ligne **sans note**.

- **`TRS n`** : transpose cette ligne et les suivantes de n degrés, jusqu'à la fin du pattern. Une autre `TRS`
  la remplace ; `TRS 0` l'arrête.
- **`JMP n`** : après cette ligne, la piste va à la ligne n. `JMP 1` en ligne 12 raccourcit la boucle à
  12 lignes ; avec une condition, la boucle change de longueur de temps en temps.
- **`NXT n`** : à la fin du pattern, la piste passe au pattern n. Pour un pattern qui n'en appelle un autre
  qu'une fois sur quatre : `NXT 2` + `CND 4:4`.

### 7.6 Lire les entrées CV : CV1 à CV8

`CV1` lit l'entrée CV 1, et ainsi de suite. La valeur est la quantité ajoutée, de −100 à +100 % (négative =
inversée). La tension est lue **au moment où la ligne joue** (chaque répétition la relit) :

| Piste | À +100 % |
|---|---|
| **NOTE** | transpose dans la gamme : 1 V = une octave |
| **DRUM** | ajoute de la vélocité : 5 V = 127 |
| **MOD** | ajoute les volts à X |

Deux commandes CV sur une ligne s'additionnent. Exemples : un clavier sur CV 1 et `CV1 +100` sur toutes les
lignes d'une basse (▼ tenu) pour la transposer ; un LFO sur CV 2 et `CV2 +30` sur une charley pour en faire
respirer la vélocité.

### 7.7 Quelques combinaisons

| Pour obtenir | FX1 | FX2 |
|---|---|---|
| un roulement montant avant la reprise, en Fill | `RUP 6` | `CND FIL` |
| une note qui change une fois sur deux | `RND 3` | `CND 2:2` |
| une basse façon « acid » | `GLD 6` | `ACC +2` |
| un trig légèrement en retard, à vélocité variable | `DLY 8` | `RVL 20` |
| une boucle cassée tous les 4 tours | `JMP 5` | `CND 4:4` |
| une mélodie qui monte d'une tierce en fin de pattern | `TRS +2` | — |

## 8. Les pages de potards TRCK, ROW et SETUP

### 8.1 TRCK (pad 2) : la piste sélectionnée

<p align="center"><img src="img/SeqTracker_screen_page_trck.png" alt="Page TRCK d'une piste NOTE" width="480"></p>

| Potard | Nom | Rôle et valeurs | Pistes |
|---|---|---|---|
| 1 | **TYPE** | `NOTE`, `DRUM`, `MOD` (§ 4.2) | toutes |
| 2 | **RATE** | vitesse : `/8` `/4` `/3` `/2` `2/3` `3/4` `x1` `4/3` `3/2` `x2` `x3` `x4`. `/2` = lignes deux fois plus longues ; `3/2` = triolets de doubles croches | toutes |
| 3 | **SWNG** | swing, 50 (aucun) à 75 % : retarde une ligne sur deux ; 66 = ternaire | toutes |
| 4 | **LAST** | dernière ligne du pattern joué, 1 à 64 | toutes |
| 5 | **DIR** | sens de lecture : `FWD` vers le bas, `REV` vers le haut, `PEND` aller-retour, `RND` au hasard, `DRNK` « ivre » : une ligne en avant, en arrière ou sur place | toutes |
| 6 | **TRSP** | transposition, ±24 degrés de la gamme | NOTE |
| 7 | **GLID** | glissé de toutes les lignes, 0 à 127 seizièmes de ligne | NOTE, MOD |
| 8 | **VGAT** | `ON` : la hauteur du gate suit la vélocité, de 5 à 10 V | NOTE |
| 9 | **SRCX** | source de la sortie X (voir ci-dessous) | MOD |
| 10 | **SRCY** | source de la sortie Y | MOD |
| 11 | **RNGX** | plage de X : `0-5V`, `0-10`, `+-5V` | MOD |
| 12 | **RNGY** | plage de Y : mêmes valeurs | MOD |
| 13 | **TRIG** | durée du trig : 1, 2, 5, 10, 20, 50 ou 100 ms | DRUM |

**Sources d'une piste MOD (SRCX, SRCY)** :

| Valeur | La sortie donne |
|---|---|
| `LINE` | la valeur écrite dans les lignes (au départ) |
| `VEL1` à `VEL8` | la vélocité de la piste 1 à 8, dans la plage choisie |
| `CLK` | l'horloge, une impulsion par ligne de base |
| `RST` | une impulsion au départ de la lecture |
| `RUN` | haute pendant la lecture |

Une piste NOTE n'a pas de sortie de vélocité, ses deux jacks étant pris par V/oct et gate. Deux solutions :
**VGAT**, si votre enveloppe ou votre VCA suit la hauteur du gate ; ou une piste **MOD** avec SRCX = `VEL1` et
SRCY = `VEL2`, qui sort la vélocité de deux pistes NOTE.

**Potards sans effet** : un réglage qui ne concerne pas le type de la piste reste affiché et garde sa valeur,
mais n'agit pas.

### 8.2 ROW (pad 3) : une rangée sur les 8 pistes

<p align="center"><img src="img/SeqTracker_screen_page_row.png" alt="Page ROW, un pad de la ligne 5 tenu" width="480"></p>

Tenez **un pad** : les potards règlent la **même ligne sur les 8 pistes**, sans déplacer les doigts. En haut, la
note de chaque piste (`NT1`… ; `TG` sur DRUM, `X` sur MOD) ; en bas, sa vélocité (`VL1`… ; `Y` sur MOD). C'est la
page pour écrire un accord ou régler un temps fort. Sans pad tenu, ces potards règlent les valeurs des nouvelles
lignes de chaque piste.

### 8.3 SETUP (pad 4) : réglages généraux

<p align="center"><img src="img/SeqTracker_screen_page_setup.png" alt="Page SETUP" width="480"></p>

| Potard | Nom | Rôle et valeurs |
|---|---|---|
| 1 | **BPM** | tempo, 30 à 300 |
| 2 | **SCAL** | gamme, 27 choix (ci-dessous) |
| 3 | **ROOT** | fondamentale, C à B |
| 4 | **FOLW** | `ON` : la page suit la lecture (§ 5.1) |
| 5 | **CLKI** | entrée CLK : `LINE` = une impulsion par ligne, `24PQ` = 24 impulsions par noire |
| 6 | **STEP** | enregistrement pas à pas : lignes à avancer après chaque note, 0 à 16 (§ 10.2) |
| 7 | **QUAN** | enregistrement en direct : `ON` = sur la ligne la plus proche, `OFF` = l'écart est gardé (§ 10.3) |
| 9 | **METR** | métronome : `OFF`, `REC` (en enregistrement), `PLAY` (en lecture simple), `BOTH` (§ 16.3) |
| 10 | **MVOL** | volume du métronome, 0 à 100 % |

| Gammes | |
|---|---|
| 12 notes | `CHRO` Chromatic |
| 7 notes | `MAJ` Major, `MIN` Minor, `HARM` Harmonic minor, `MELO` Melodic minor, `DOR` Dorian, `PHRY` Phrygian, `LYD` Lydian, `MIXO` Mixolydian, `LOCR` Locrian, `HUMI` Hungarian minor, `HUMA` Hungarian major, `UKRD` Ukrainian dorian, `PDOM` Phrygian dominant, `DHRM` Double harmonic, `NEAP` Neapolitan minor |
| 6 notes | `BLUE` Blues, `WHOL` Whole tone |
| 5 notes | `PMAJ` Major pentatonic, `PMIN` Minor pentatonic, `HIRA` Hirajoshi, `INSN` In-sen, `IWAT` Iwato, `KUMO` Kumoi, `YO` Yo, `PELO` Pelog, `CHIN` Chinese |

Un **degré** est une note de la gamme : en Major, +7 degrés = une octave ; en Chromatic, +12.

## 9. Patterns et chaînes : la vue PATT

<p align="center"><img src="img/SeqTracker_fr_view_pattern.svg" alt="Vue PATT sur la grille" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_pattern.png" alt="Écran de la vue PATT" width="480"></p>

Une colonne = une piste, une rangée = un pattern. L'écran donne la longueur de chaque pattern ; `16x4` signifie
16 lignes, jouées 4 fois dans une chaîne.

<p align="center"><img src="img/SeqTracker_fr_gestures_patterns.svg" alt="Gestes sur les patterns" width="760"></p>

- **Appui sur un pad** : la piste passera à ce pattern **à la fin de sa boucle** (tout de suite à l'arrêt). La
  demande part au relâchement.
- **C tenu + pad** : les 8 pistes passent à cette rangée, chacune à la fin de sa boucle. Ce geste marche depuis
  toutes les vues.
- **Chaîne** : tenez un pad, appuyez sur un autre de la **même colonne**. La piste joue tous les patterns entre
  les deux, puis recommence. Un appui simple dans la colonne annule la chaîne.

| Potard | Nom | Rôle |
|---|---|---|
| 1 à 8 | **REP** | pour chaque piste : nombre de fois que ce pattern est joué dans une chaîne, x1 à x16 |
| 9 à 16 | **LAST** | pour chaque piste : dernière ligne du pattern, 1 à 64 |

Ces potards règlent le **pattern joué** ; **pad tenu**, ils règlent ce pattern-là sans le lancer et sans casser la
chaîne. REP n'agit que dans une chaîne.

## 10. Clavier et enregistrement : la vue KEYS

### 10.1 Jouer

<p align="center"><img src="img/SeqTracker_fr_view_keys.svg" alt="Vue KEYS, piste NOTE" width="700"></p>

La grille joue la piste sélectionnée, **seulement dans la gamme**. Vers la droite : un degré. Vers le haut :
environ une quarte. Les pads orange sont les fondamentales. **◄ ►** changent d'octave (±3). La note dure tant que
le pad est appuyé, même si la piste est mutée.

<p align="center"><img src="img/SeqTracker_fr_view_keys_drum.svg" alt="Vue KEYS, piste DRUM" width="700"></p>

- Piste **DRUM** : les rangées sont 8 vélocités, la plus forte en haut.
- Piste **MOD** : 64 valeurs de X, de la plus basse (en bas à gauche) à la plus haute (en haut à droite).

**D tenu** donne le clavier le temps de l'appui, depuis une autre vue.

### 10.2 Enregistrer pas à pas (à l'arrêt)

<p align="center"><img src="img/SeqTracker_screen_rec_step.png" alt="Enregistrement pas à pas, curseur sur la ligne 7" width="480"></p>

1. Affichez la page de départ, puis appuyez sur **D** (KEYS) et encore sur **D** : le bouton devient rouge.
2. Jouez : chaque note s'écrit au **curseur** (cadre rouge), qui avance de **STEP** lignes (page SETUP). Avec
   STEP 2, on pose une note toutes les deux lignes ; avec STEP 0, le curseur ne bouge pas.
3. **G tenu + un pad** : un silence ; la ligne est vidée et le curseur avance.
4. **D** encore : fin de l'enregistrement. Quitter la vue l'arrête aussi.

### 10.3 Enregistrer en direct (pendant la lecture)

Mêmes gestes, lecture lancée : le bouton D clignote. La durée d'appui devient LEN.

- **QUAN ON** : la note va sur la ligne la plus proche.
- **QUAN OFF** : l'écart est gardé dans une commande `DLY`, si l'une des deux colonnes FX est libre.

Un enregistrement entier s'annule d'un seul appui sur **G**. Le métronome aide à partir en place (§ 16.3).

## 11. Le générateur : la vue GEN

GEN remplit une piste à votre place, selon des règles réglées par 10 potards. **On entend et on voit le résultat
en tournant**, et rien n'est définitif.

<p align="center"><img src="img/SeqTracker_fr_view_gen.svg" alt="Vue GEN sur la grille" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_gen.png" alt="Écran de la vue GEN, piste 8 remplie au hasard" width="480"></p>

Les lignes générées portent un trait orange à l'écran.

### 11.1 S'en servir

1. **E** : vue GEN. Rien n'est encore écrit.
2. **Choisissez la piste** : boutons 1–8. **Tenez-en plusieurs** pour viser plusieurs pistes à la fois. Un pad de la
   grille choisit aussi sa piste, sans rien écrire.
3. **Tournez DENS** : le pattern se remplit. Continuez avec les autres potards.
4. **E** encore : un **nouveau tirage** avec les mêmes réglages. Recommencez jusqu'à trouver.
5. **Quittez la vue** pour garder, ou appuyez sur **G** pour revenir au pattern de départ.

Pour enrichir, changez **WHAT** et recommencez : d'abord les notes, puis les vélocités, puis les commandes. Chaque
étape s'annule séparément.

### 11.2 Les potards

| Potard | Nom | Question | Valeurs |
|---|---|---|---|
| 1 | **WHER** | où écrire ? | `RAND`, `EUCL`, `EVRY`, `BLCK`, `EMPT`, `FULL` (§ 11.3) |
| 2 | **DENS** | combien ? | dépend de WHER ; une valeur retenue pour chacun |
| 3 | **ROT** | décalé de combien ? | 0 à 63 lignes vers le bas |
| 4 | **WHAT** | écrire quoi ? | `NOTE`, `VEL`, `LEN`, `PROB`, `FX1`, `FX2` (§ 11.4) |
| 5 | **HOW** | avec quelles valeurs ? | `CNST`, `RAMP`, `TRI`, `RAND`, `WALK` (§ 11.5) |
| 6 | **LOW** | de… | dépend de WHAT ; une plage retenue pour chacun |
| 7 | **HIGH** | …à | idem |
| 8 | **CMD** | quelle commande ? | `ANY` ou une commande ; seulement avec WHAT = FX1 ou FX2 (§ 11.6) |
| 9 | **SPAN** | sur quelle étendue ? | `PAGE` : la page affichée ; `PATT` : tout le pattern, jusqu'à LAST |
| 10 | **REPL** | remplacer ce qui existe ? | 0 à 100 % des lignes déjà écrites ; à 0, GEN ne fait que compléter |

### 11.3 WHER, DENS et ROT : où écrire

<p align="center"><img src="img/SeqTracker_fr_gen_where.svg" alt="Résultat des six choix de WHER sur 16 lignes" width="760"></p>

| WHER | Lignes choisies | DENS |
|---|---|---|
| **`RAND`** | au hasard | 0 à 100 % des lignes |
| **`EUCL`** | rythme euclidien : réparties le plus régulièrement possible | nombre de notes, 0 à 64 |
| **`EVRY`** | une ligne toutes les n | intervalle n, 0 à 32 (0 = aucune) |
| **`BLCK`** | n lignes pleines, n lignes vides, et ainsi de suite | taille n, 0 à 32 |
| **`EMPT`** | seulement les lignes **vides**, au hasard : complète sans toucher au reste | 0 à 100 % des lignes vides |
| **`FULL`** | seulement les lignes **qui ont une note**, au hasard : change les notes, garde le rythme | 0 à 100 % des lignes remplies |

- **Le tirage est stable** : monter DENS ajoute des lignes sans déplacer les autres, la baisser les retire dans
  l'ordre inverse. On cherche donc la bonne densité sans perdre ce qu'on a trouvé.
- Avec `RAND`, `EUCL`, `EVRY` et `BLCK`, **les lignes non choisies sont vidées**, sauf celles que REPL protège.
  Pour ne rien perdre : REPL à 0, ou WHER = `EMPT`.
- `EMPT` ne sert qu'à poser des notes (WHAT = NOTE).

### 11.4 WHAT, LOW et HIGH : quoi écrire

| WHAT | Écrit | LOW et HIGH | Au départ |
|---|---|---|---|
| **`NOTE`** | des notes ; `TRG` sur DRUM (des trigs), `X` sur MOD (des valeurs) | notes de la gamme (NOTE), 0 à 127 (MOD), sans effet sur DRUM | la fondamentale à +12 degrés |
| **`VEL`** | la vélocité (`Y` sur MOD) | 0 à 127 | 60 à 127 |
| **`LEN`** | la longueur ; `---` et sans effet sur DRUM et MOD | 1/8 à 64 lignes | 1/4 à 2 |
| **`PROB`** | la probabilité | 0 à 100 % | 40 à 100 |
| **`FX1`** | la première commande | 0 à 100 % de la plage de la commande | 0 à 100 |
| **`FX2`** | la deuxième commande | idem | 0 à 100 |

- `VEL`, `LEN`, `PROB`, `FX1` et `FX2` ne s'écrivent que sur les lignes **qui ont déjà une note**.
- Les notes posées prennent la vélocité, la longueur, la probabilité et les commandes des nouvelles lignes
  (§ 6.4).
- Pour WHAT = `VEL`, `LEN` ou `PROB`, prenez WHER = `FULL` et DENS = 100 pour toucher toutes les notes.

### 11.5 HOW : quelles valeurs

<p align="center"><img src="img/SeqTracker_fr_gen_how.svg" alt="Les cinq choix de HOW" width="760"></p>

| HOW | Valeurs |
|---|---|
| **`CNST`** | toujours LOW |
| **`RAMP`** | de LOW, sur la première ligne, à HIGH, sur la dernière ; pour descendre, réglez LOW plus haut que HIGH |
| **`TRI`** | de LOW à HIGH au milieu, puis retour |
| **`RAND`** | au hasard entre LOW et HIGH |
| **`WALK`** | marche au hasard : chaque valeur est proche de la précédente ; donne des mélodies plus chantantes que `RAND` |

### 11.6 Générer des commandes : FX1, FX2 et CMD

<p align="center"><img src="img/SeqTracker_screen_gen_fx.png" alt="GEN avec WHAT = FX1 et CMD = ANY" width="480"></p>

Avec WHAT = `FX1` ou `FX2`, l'écran affiche toutes les colonnes de la piste.

- **CMD = `ANY`** : une commande tirée au hasard pour chaque ligne, dans des bornes musicales :

| Commande tirée | Valeurs | Pistes |
|---|---|---|
| `RTR` | 2 à 4 | NOTE, DRUM |
| `RUP`, `RDN` | 2 à 6 | NOTE, DRUM |
| `DLY` | 10 à 60 % | toutes |
| `GLD` | 4 à 32 | NOTE, MOD |
| `RND` | ±1 à ±5 | NOTE |
| `RVL` | ±11 à ±61 | toutes |
| `ACC` | +1 à +4 | NOTE |

- **CMD = une commande** : elle seule, sur **toute** sa plage. LOW et HIGH choisissent la partie utilisée, en %. Par
  exemple `RTR` va de 2 à 16 : LOW 0 et HIGH 20 donnent 2 à 5 répétitions.
- Les lignes non choisies perdent la commande de cette colonne (sauf avec `FULL`) : baisser DENS les
  retire. DENS à 0 avec WHER = `RAND` efface donc toutes les commandes de la colonne.

### 11.7 MAGIC : tout au hasard

**E tenu + 1–8**, depuis n'importe quelle vue : le pattern joué de cette piste est réécrit au hasard, notes,
vélocités, longueurs, quelques probabilités et quelques commandes compris, dans des bornes musicales et dans la
gamme. Les réglages de GEN ne changent pas. **G** revient en arrière.

### 11.8 Recettes

| Pour obtenir | Réglages |
|---|---|
| une charley régulière | DRUM, `EVRY` 2, WHAT `TRG` |
| puis ses accents | `FULL` 100, WHAT `VEL`, HOW `RAND`, LOW 40, HIGH 110 |
| une basse euclidienne | `EUCL` 5, WHAT `NOTE`, HOW `WALK`, LOW et HIGH sur une octave grave |
| garder un rythme, changer la mélodie | `FULL` 100, WHAT `NOTE`, puis **E** |
| quelques roulements | `RAND` 15, WHAT `FX1`, CMD `RTR`, LOW 0, HIGH 20 |
| une montée sur 64 lignes | MOD, LAST 64, `EVRY` 4, WHAT `X`, HOW `RAMP`, puis `FULL` 100, WHAT `FX1`, CMD `GLD`, HOW `CNST`, LOW 50 |
| ajouter des notes sans rien perdre | `EMPT`, DENS 10 à 30 |

## 12. Jouer en direct : la vue PERF

<p align="center"><img src="img/SeqTracker_fr_view_perf.svg" alt="Vue PERF sur la grille" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_perf.png" alt="Écran de la vue PERF : REPEAT tenu, ROLL verrouillé" width="480"></p>

**Chaque colonne est un effet, chaque rangée une valeur.** L'effet dure tant que le pad est tenu. Au relâchement,
la piste reprend **là où elle serait sans l'effet** : on ne perd jamais la mesure. PERF ne modifie **jamais** les
patterns.

| Col. | Effet | Rangées 1 à 8 | Ce qu'il fait |
|---|---|---|---|
| 1 | **RPT** | 16, 8, 6, 4, 3, 2, 1, 1/2 lignes | boucle les dernières lignes entendues ; plus court = plus haché |
| 2 | **ORD** | voir ci-dessous | change l'ordre de lecture |
| 3 | **TRSP** | +2 oct., +1 oct., +4, +2, −2, −4 degrés, −1 oct., −2 oct. | transpose |
| 4 | **THIN** | 90, 80, 70, 60, 50, 35, 20, 10 % | ne laisse passer qu'une partie des lignes |
| 5 | **ROLL** | 2, 3, 4, 6, 8, 12, 16, au hasard | répète chaque note |
| 6 | **GATE** | 5, 10, 25, 50, 75, 100, 200 % d'une ligne, tenue | impose la longueur des notes |
| 7 | **SPD** | /4, /2, 2/3, 3/4, 4/3, 3/2, ×2, ×4 | change la vitesse |
| 8 | **RND** | ±1, 2, 3, 4, 5, 7, 10, 14 degrés | décale chaque note au hasard, dans la gamme |

**Les ordres (colonne 2)**, sur une boucle de 8 lignes :

| Rangée | Nom | Ordre |
|---|---|---|
| 1 | `REV` | à l'envers : 8 7 6 5 4 3 2 1 |
| 2 | `PEND` | aller-retour : 1 2 … 7 8 7 … 2 |
| 3 | `RND` | au hasard |
| 4 | `DRNK` | en avant, en arrière ou sur place |
| 5 | `EVOD` | lignes paires puis impaires : 2 4 6 8 1 3 5 7 |
| 6 | `ENDS` | des deux bouts vers le milieu : 1 8 2 7 3 6 4 5 |
| 7 | `SWAP` | échangées deux à deux : 2 1 4 3 6 5 8 7 |
| 8 | `TWCE` | chaque ligne deux fois : 1 1 2 2 3 3… |

**Quelles pistes ?** Les boutons **1 à 8** choisissent les pistes touchées (allumées en vert). Au départ, toutes.

**Combiner** : plusieurs colonnes agissent ensemble. Dans une même colonne, le dernier pad appuyé l'emporte ; en le
relâchant, on revient au précédent.

**Verrouiller** : **F tenu + pad** garde l'effet sans le doigt (rouge). Le même geste, ou un simple appui sur ce
pad, le libère.

**Tout arrêter** : **F** (appui bref), ou quitter la vue.

**Le temps d'un geste** : depuis une autre vue, **F tenu** affiche PERF ; les effets s'arrêtent quand on relâche F.

| Potard | Nom | Rôle |
|---|---|---|
| 1 à 8 | **TH1–TH8** | part des lignes jouées de chaque piste, 0 à 100 % : un « fondu » par raréfaction |
| 9 à 16 | **TR1–TR8** | transposition de chaque piste, ±24 degrés |

Ces potards agissent sur toutes les pistes, touchées ou non, et reviennent à 100 % et 0 en quittant PERF.

À savoir :

- TRSP et RND n'agissent que sur les pistes NOTE, comme GATE ; ROLL sur NOTE et DRUM ; RPT, ORD, THIN et SPD sur
  toutes.
- RPT, ORD et SPD commencent et s'arrêtent sur une ligne : comptez jusqu'à une ligne et demie après l'appui.
- **C tenu + pad** marche aussi dans PERF, pour changer les patterns des 8 pistes.

## 13. Le morceau : la vue SONG

<p align="center"><img src="img/SeqTracker_fr_view_song.svg" alt="Vue SONG sur la grille" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_song.png" alt="Écran de la vue SONG, étape 2 en cours" width="480"></p>

Un morceau est une suite de **64 étapes**. Chaque étape joue **une rangée de patterns** (le même numéro sur les
8 pistes) un certain nombre de fois : `2x3` = patterns 2, trois fois.

1. **Pad 6** : vue SONG.
2. **Appuyez sur un pad vide** pour poser une étape ; **pad tenu**, réglez PATT et REP. Un appui sur une étape
   remplie l'enlève.
3. **Pad 6** encore : morceau **ON**. À l'arrêt, il commence avec la lecture ; pendant la lecture, à la mesure
   suivante (16 lignes). Le pad 6 **clignote dans toutes les vues** tant qu'il est ON, et l'écran affiche `SONG`.
4. **Pad d'une étape tenu + ▲** : joue à partir de cette étape.

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **PATT** | rangée de patterns, 1 à 8, de l'étape tenue ou des prochaines |
| 2 | **REP** | nombre de fois, x1 à x16 |
| 3 | **SONG** | morceau ON / OFF |
| 4 | **BPM** | tempo |

- Une « fois » dure le **pattern non vide le plus long** de la rangée ; les pistes plus courtes bouclent.
- À chaque étape, toutes les pistes repartent de leur première ligne. Les étapes vides sont sautées, et le morceau
  boucle.
- Le morceau remplace les chaînes. Un pattern demandé à la main joue jusqu'à l'étape suivante.
- **G + pad** efface une étape, **H + source + destination** en copie une. UNDO ne couvre pas les étapes.

## 14. Les presets

<p align="center"><img src="img/SeqTracker_fr_view_presets.svg" alt="Vue PRESETS sur la grille" width="700"></p>

Le **pad 8** affiche 64 presets. Un preset contient presque tout : patterns, réglages des pistes, valeurs des
nouvelles lignes, mutes, chaînes, morceau, tempo, gamme et fondamentale. Il ne contient pas l'entrée d'horloge,
FOLW, les réglages de GEN, le métronome ni les ports MIDI.

| Geste | Action |
|---|---|
| **H tenu + pad** | sauver ; sur un preset déjà rempli, appuyez une deuxième fois pour confirmer |
| **Pad** | rappeler : tout de suite à l'arrêt, **à la prochaine mesure** en lecture (le pad clignote) |
| **Pad encore**, avant la mesure | rappeler tout de suite, sans perdre la position |
| **G tenu + pad**, deux fois | effacer ce preset |
| **G** (appui bref) | annuler un rappel en attente ; sinon, revenir à l'état d'avant le dernier rappel |
| **H** (appui bref) | remettre le preset qu'on vient de quitter ainsi |
| **G tenu + pad 8**, deux fois | **repartir de zéro** : tout effacer sauf les presets |

<p align="center"><img src="img/SeqTracker_screen_presets_ask.png" alt="Confirmation avant de remplacer le preset 4" width="480"></p>

- Un rappel **remplace** ce qui n'est pas sauvé (**G** le rend) et vide l'historique d'annulation.
- Pour commencer un nouveau morceau après une sauvegarde : **H + pad**, puis **G tenu + pad 8, deux fois**. En
  lecture, l'effacement se fait à la mesure suivante.
- **Les presets sont dans le patch** : sauvez le patch pour les garder. La commande *Initialize* de Rack **efface
  aussi les presets**.

## 15. Annuler, effacer, copier, muter

**Annuler** : **G** (appui bref) revient en arrière, **H** rétablit, jusqu'à 16 actions. Une action est un pad tenu
avec tous ses réglages, un tour de potard, une passe de GEN, un MAGIC ou un enregistrement entier. L'annulation
porte sur les lignes, LAST et REP ; pas sur les réglages de piste, le morceau ni les valeurs des nouvelles lignes.

| Vue | G tenu (effacer) | H tenu (copier) |
|---|---|---|
| LINE, TRCK | G + pad : la ligne | H + ligne source + destination, même sur une autre piste |
| PATT | G + pad : le pattern (LAST revient à 16) | H + pattern source + destination ; **C + H** : la rangée entière |
| KEYS en REC, à l'arrêt | G + pad : un silence | — |
| SONG | G + pad : l'étape | H + étape source + destination |
| PRESETS | G + pad, deux fois : le preset | H + pad : sauver |
| toutes | **G + 1–8** : les lignes du pattern joué de la piste (LAST est gardée) | — |

La source d'une copie clignote en rouge ; tant que H est tenu, on peut copier vers plusieurs destinations.

**Muter** : **F tenu + 1–8**, depuis n'importe quelle vue. Le bouton d'une piste mutée est rouge. La piste
continue d'avancer en silence.

## 16. Entrées, sorties et métronome

### 16.1 Entrées

| Entrée | Rôle |
|---|---|
| **CLK** | horloge externe ; débranchée, le tempo est BPM. Une impulsion par ligne ou 24 par noire (CLKI, page SETUP) |
| **RST** | toutes les pistes reviennent au début |
| **RUN** | gate haute = lecture, basse = arrêt, ou pause si RST est branché |
| **FILL** | gate haute = Fill, comme le pad 7 (§ 7.3) |
| **CV 1–8** | ±5 V, lues par les commandes `CV1` à `CV8` (§ 7.6) ; sans commande, elles ne font rien |

**Jouer seul ou suivre un autre module.** Sans câble, le module joue seul, à son tempo. Pour qu'il suive un autre module (un séquenceur du plugin, une
horloge…), reliez les trois sorties **CLK**, **RST** et **RUN** du maître à ses trois entrées du même nom. Les
sorties du module peuvent à leur tour en piloter un troisième, et ainsi de suite.

- **CLK** : l'horloge reçue remplace le tempo interne, qui revient quand on débranche. Une impulsion par double
  croche, ou 24 par noire : CLKI, page SETUP, ou menu *Clock input*. Au départ, le module attend la première impulsion. L'écran affiche **EXT**
  à la place du tempo, ou **WAIT** tant que l'horloge n'arrive pas.
- **RUN** : quand la gate monte, la lecture part de la ligne 1 ; quand elle descend, elle s'arrête. Entre les deux,
  PLAY et ▲ marchent toujours.
- **RST** : retour à la ligne 1, joué à l'impulsion suivante si CLK est branché.
- **RUN et RST branchés ensemble** : RUN devient **pause / reprise**, et seul RST ramène au début. Après une pause
  du maître, le module reprend là où il en était.

Le maître et le module doivent avoir la **même cadence** : 1/16 par défaut des deux côtés.

### 16.2 Sorties

Voir le § 4.2 pour X et Y selon le type. Les trois sorties de droite pilotent d'autres
modules : **CLK** (cadence au menu *Clock output*), **RST** (une impulsion à chaque retour à la ligne 1) et **RUN**
(haute pendant la lecture). Une piste MOD peut aussi sortir ces signaux : SRCX ou SRCY sur `CLK`, `RST` ou `RUN`.

### 16.3 Métronome

La sortie **CLICK** donne un clic à chaque temps (4 lignes), plus aigu à chaque mesure (16 lignes). Branchez-la dans
votre mélangeur : elle est séparée des pistes.

| METR | Le métronome sonne |
|---|---|
| `OFF` | jamais |
| `REC` (au départ) | en lecture, quand l'enregistrement est en marche |
| `PLAY` | en lecture, hors enregistrement |
| `BOTH` | toujours en lecture |

Le volume se règle avec MVOL (page SETUP) ou au menu. À l'arrêt, donc en saisie pas à pas, il se tait.

## 17. Menu et sauvegarde

| Option (clic droit) | Rôle |
|---|---|
| *Clock input* | une impulsion par ligne, ou 24 PPQN |
| *Clock output* | cadence de la sortie CLK : 1/16 (une impulsion par ligne), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Metronome (CLICK output)* | éteint, en enregistrement, en lecture, les deux |
| *Metronome volume* | 10 à 100 % |
| *Page follows the playback* | FOLW |
| *Clear track n (patterns and settings)* | efface la piste sélectionnée : 8 patterns et réglages |
| *Clear everything but the presets* | repartir de zéro (§ 14) |
| *Grid / Knobs MIDI input* et *output (LEDs)* | ports de la grille et des potards |
| *Resync controller LEDs* | renvoie toutes les LED, après un rebranchement |
| *Controller slot (knob template)* | slot 1 à 8 : template d'usine (canal 9 à 16) qui donne les contrôleurs à ce module (voir ci-dessous) |
| *Select knob template: factory n (SysEx)* | met le Launch Control sur le template du slot et donne les contrôleurs à ce module |

Le module trie les messages par canal, quel que soit le port : canal 1 = grille, canal 9 = potards. Si une
interface MIDI réunit les deux contrôleurs, choisissez-la pour les deux.

**Plusieurs modules, les mêmes contrôleurs.** Un autre module du plugin qui utilise ces deux contrôleurs
peut être dans le même patch : donnez à chacun un *Controller slot* différent (menu). Le slot est le
numéro du template d'usine du contrôleur de potards : **Factory maintenu + pad 1** donne les deux
contrôleurs au module du slot 1, **Factory + pad 2** à celui du slot 2, etc. La grille suit. Le module
qui perd les contrôleurs continue de jouer ; les pads qu'il tenait sont relâchés. L'écran affiche le slot
(**S1**, **S2**…) : en vert, le module a les contrôleurs ; en gris, un autre slot les a. Un template *User*
ne change rien à la grille, mais les potards n'agissent plus. *Select knob template* donne les contrôleurs
au module depuis son menu.

**Le patch enregistre** les patterns, réglages, chaînes, morceau, presets, réglages de GEN et du métronome, ports
MIDI. Il n'enregistre pas l'historique d'annulation.

## 18. Aide-mémoire et questions courantes

| Je veux… | Geste |
|---|---|
| régler une ligne | pad tenu + potard |
| régler toutes les lignes | ▼ tenu + potard |
| changer la longueur du pattern | B tenu + pad |
| changer de page | ◄ ►, ou A tenu + pad |
| suivre la lecture | ◄ + ► |
| remplir au hasard | E tenu + 1–8 |
| revenir en arrière | G |
| effacer une ligne / un pattern | G tenu + pad / G tenu + 1–8 |
| copier | H tenu + source + destination |
| changer les 8 patterns à la fois | C tenu + pad |
| muter | F tenu + 1–8 |
| un Fill | pad 7 tenu |
| sauver un preset | pad 8, puis H tenu + pad |

- **Les pads ou les potards ne font rien.** Vérifiez les ports au menu ; les LED MIDI GRID et KNOBS doivent
  clignoter. Pour les potards : *Select knob template*. Après un rebranchement : *Resync controller LEDs*.
- **Une ligne ne joue pas.** Elle est après LAST, sa probabilité est basse, sa condition n'est pas remplie, ou la
  piste est mutée (bouton rouge).
- **Un pad s'éteint quand je le relâche.** C'est normal sur une ligne remplie. Pour seulement la régler, tournez un
  potard pendant l'appui. Pour la regarder, prenez la vue TRCK. **G** la rend.
- **Le glissé ne s'entend pas.** La note d'avant est trop courte : LEN d'au moins une ligne.
- **La vélocité n'a pas d'effet sur ma voix.** Voir VGAT et SRCX (§ 8.1).
- **La lecture ne se voit pas sur la grille.** Elle est sur une autre page : ◄ + ► pour la suivre.
- **Mon pattern ne change pas.** Il attend la fin de la boucle ; ou le morceau est ON (pad 6 clignotant) et reprend
  la main à l'étape suivante.

## Annexe : 4ms MetaModule

SeqTracker fonctionne de la même façon sur le MetaModule : mêmes contrôleurs, mêmes vues, même écran.

La souris, le clavier et la grille dépliable (§ 3.4) n'existent que dans VCV Rack : sur le MetaModule, le module
se joue avec les contrôleurs.

### Brancher les deux contrôleurs

Le MetaModule a un seul port USB hôte. Les deux contrôleurs passent donc par une **interface MIDI USB hôte** (par
exemple la CME H4MIDI WC) :

- routez **les deux contrôleurs vers le port USB**, et **le port USB vers les deux contrôleurs** (pour les LED) ;
- gardez les canaux : 1 pour la grille, 9 pour les potards (template d'usine 1, ou canal du slot choisi) ;
- si rien ne répond, débranchez et rebranchez l'interface, et vérifiez son alimentation.

Au menu du module : *Controllers MIDI input* et *Controllers MIDI output (LEDs)*. Il n'y a pas de choix automatique.
Après un rebranchement, *Resync controller LEDs* rallume les LED.

### Entrées et sorties

Avec 8 pistes complètes, il faut 16 sorties, donc un expandeur. Sans lui, associez seulement les pistes utilisées
aux sorties du MetaModule. CLK et RST peuvent aller sur les deux entrées Gate In, ce qui laisse les autres
entrées libres pour les CV et FILL.

### Presets

Les presets sont dans le patch : **sauvez le patch sur le MetaModule** pour les garder. Un patch préparé dans VCV
Rack les retrouve sur le MetaModule.
