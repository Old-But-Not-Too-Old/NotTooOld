# BASSLINES — Guide utilisateur

**Module : BassLines** · 36 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · séquenceur de lignes de basse

<p align="center"><img src="img/BassLines_panel.png" alt="Façade de BassLines dans VCV Rack" width="648"></p>

BassLines contient **81 lignes de basse** acid, house et techno. On en choisit quatre, on passe de l'une à
l'autre ou on les enchaîne, on les fait varier sans jamais perdre l'original, et on les retouche pas à pas.
On peut aussi importer ses propres fichiers MIDI.

Le module ne produit **pas de son** : il pilote la voix de son choix avec des sorties de hauteur, gate,
vélocité, accent et slide.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire l'écran](#lire-lécran)
3. [Choisir : les emplacements A à D](#choisir--les-emplacements-a-à-d)
4. [Enchaîner : CHAIN](#enchaîner--chain)
5. [Jouer](#jouer)
6. [Varier](#varier)
7. [Retoucher pas à pas](#retoucher-pas-à-pas)
8. [Lignes USER et fichiers MIDI](#lignes-user-et-fichiers-midi)
9. [Horloge et reset](#horloge-et-reset)
10. [Entrées et sorties](#entrées-et-sorties)
11. [Menu](#menu)
12. [Liste des lignes](#liste-des-lignes)
13. [En cas de problème](#en-cas-de-problème)
14. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## Premiers pas

1. Relier **V/OCT** et **GATE** à une voix. Si elle a des entrées accent et slide, comme **Acid303**,
   relier aussi **ACCENT** et **SLIDE** : c'est ce qui donne leur caractère aux lignes acid.
2. Sans horloge, le module joue tout de suite à **126 BPM**. Pour le synchroniser, brancher une horloge en
   **doubles croches** sur **CLOCK**.
3. Tourner **LINE** sur la rangée **A** pour changer de ligne, et **STYLE** pour passer à la house ou à la techno.
4. Appuyer sur **B** : son bouton clignote, et la ligne B démarre à la mesure suivante.
5. Appuyer sur **CHAIN** : les quatre lignes s'enchaînent toutes seules.
6. Monter doucement **VARIATION**. Revenir à zéro : la ligne d'origine est intacte.

## Lire l'écran

<p align="center"><img src="img/BassLines_screen.png" alt="Écran de BassLines" width="520"></p>

| Zone | Contenu |
|---|---|
| **Première ligne** | Style, numéro et nom de la ligne jouée ; tonique et tempo (`EXT` avec une horloge externe). Quand on tourne un potard, son nom et sa valeur s'y affichent |
| **Grille** | Toute la boucle, avec les variations. Orange : note accentuée. Bleu : note normale. Trait blanc : slide. Ligne grise : la tonique. Blanc : le pas joué |
| **Ligne du milieu** | Mesure en cours, ordre de la chaîne, et à droite ce qui attend (`NEXT B`) ou `VARIATION` si la ligne est modifiée par les potards |
| **Bas** | Les quatre emplacements. `L4 B8` : LENGTH = 4 mesures, BARS = 8 mesures ; `B-` : sauté par la chaîne |

Une étoile après un nom (`Cascade*`) signale une ligne retouchée.

## Choisir : les emplacements A à D

Chaque rangée a ses propres commandes :

| Commande | Rôle |
|---|---|
| **PLAY** | Joue cet emplacement. Vert : en cours. Orange clignotant : en attente. Un nouvel appui sur l'emplacement en cours annule l'attente |
| **STYLE** | ACID, HOUSE, TECHNO ou USER (vos lignes, vide au départ) |
| **LINE** | La ligne dans ce style |
| **LENGTH** | 1, 2 ou 4 mesures |
| **BARS** | Durée dans la chaîne : OFF, 1, 2, 4, 8 ou 16 mesures |

- **LENGTH** : chaque ligne est écrite sur 4 mesures. En général, la première est le motif, la deuxième une
  variante, la troisième reprend le motif et la quatrième conclut. En 1 mesure, on n'entend que le motif :
  c'est le réglage le plus hypnotique.
- Un changement d'emplacement ou de ligne attend **le début de la mesure suivante**, et la nouvelle ligne
  part de son début. Le menu propose aussi *At the next step* (tout de suite, sans perdre sa place dans la
  mesure) et *At the end of the line*.
- Pour choisir une ligne par son nom : clic droit, *Slot A: choose a line*. On peut aussi faire un clic
  droit sur LINE et taper un numéro.
- La même ligne peut être mise dans deux emplacements et retouchée dans un seul.

## Enchaîner : CHAIN

Avec **CHAIN** allumé, chaque emplacement joue pendant **BARS** mesures, puis laisse la place au suivant.
Ceux qui sont sur OFF sont sautés.

**Exemple :** A = 8, B = 4, C = OFF, D = 4 donne 8 mesures de A, 4 de B, 4 de D, puis retour à A.

- **BARS plus long que LENGTH** : la ligne se répète.
- **BARS plus court que LENGTH** : la ligne est coupée. Pratique pour une relance d'une mesure.
- **Appuyer sur PLAY** pendant la chaîne : elle saute à cet emplacement et continue de là. S'il est sur
  OFF, il joue sa ligne une fois.

| ORDER | Résultat avec les quatre emplacements |
|---|---|
| **ABCD** | A, B, C, D, A… |
| **ABACAD** | A revient entre chaque : A, B, A, C, A, D… Si A est sur OFF, comme ABCD |
| **RND** | Au hasard, jamais deux fois de suite le même |

## Jouer

| Commande | Rôle |
|---|---|
| **TEMPO** | 30 à 240 BPM. Sans effet quand CLOCK est branchée |
| **ROOT** | Tonique. Toutes les lignes suivent |
| **OCTAVE** | −2 à +2 octaves |
| **GATE** | Durée des notes. Au centre : la durée prévue pour la ligne. À gauche : plus sec. À droite : presque lié |
| **SWING** | 50 % (droit) à 75 % : retarde une double croche sur deux |

Ces réglages, comme ceux de la section VARIATION, sont communs aux quatre emplacements.

## Varier

Ces potards transforment la ligne à la volée, sans la modifier. **Au centre (à zéro pour VARIATION), on
retrouve exactement l'original.**

| Commande | Effet |
|---|---|
| **DENSITY** | À gauche : retire des notes, les moins importantes d'abord. À droite : remplit les silences, en gardant les temps (la place du kick) pour la fin |
| **VARIATION** | Change des notes et en décale quelques-unes, en piochant dans les hauteurs de la ligne : elle ne sort donc pas de son climat |
| **ACCENT** | Moins ou plus d'accents |
| **SLIDE** | Moins ou plus de slides |
| **ROTATE** | Décale la ligne de −8 à +8 pas |
| **NEW** | Nouveau tirage : autres notes changées, mêmes réglages. Sans effet si les potards sont à zéro (ROTATE ne dépend pas du tirage) |
| **KEEP** | Écrit le résultat dans l'emplacement joué et remet les potards à zéro |

Une variation se répète à l'identique à chaque tour, jusqu'au prochain NEW : elle devient un nouveau motif et
non un hasard permanent. Deux mesures identiques reçoivent les mêmes changements.

**Pour faire évoluer un morceau**, envoyer un trigger lent dans l'entrée **NEW**, avec VARIATION autour de
30 %. **Pour une montée**, moduler **DENSITY** avec un LFO lent ou une enveloppe.

**KEEP** ne touche que les mesures entendues : en LENGTH = 1, les mesures 2 à 4 restent d'origine. **UNDO**
annule KEEP, mais ne remet pas les potards où ils étaient.

## Retoucher pas à pas

Tourner **STEP** ou cliquer dans la grille ouvre l'**édition** : l'écran montre deux mesures, le pas choisi
en brun, et `EDIT` avec la lettre de l'emplacement. Il s'agit de la ligne **sans ses variations**. Après
8 secondes sans action, l'écran revient à la lecture.

L'édition reste sur l'emplacement où elle a commencé, même si la chaîne passe au suivant.

### Avec les commandes

| Commande | Rôle |
|---|---|
| **STEP** | Pas à modifier (1 à 64) |
| **NOTE** | Monte ou descend la note de ce pas, en demi-tons |
| **ON / OFF** | Ajoute ou retire la note |
| **ACCENT** | Accent |
| **SLIDE** | Glisse vers la note suivante. Il faut une note au pas suivant |
| **TIE** | Prolonge la note précédente |
| **UNDO** | Annule, jusqu'à 16 fois |

### À la souris

| Geste | Effet |
|---|---|
| **Premier clic dans la grille** | Ouvre l'édition à cet endroit, sans rien modifier |
| **Clic dans une colonne** | Pose la note à cette hauteur |
| **Glisser une note verticalement** | Change sa hauteur |
| **Double-clic sur une note** | La retire |
| **Clic droit sur un pas** | Note, accent, slide, tie, vélocité, annulation |
| **Clic sur `BARS 1-2 >`** | Affiche les deux autres mesures |
| **Clic sur `EDIT A [X]`** | Ferme l'édition |
| **Clic sur un nom en bas** | Joue cet emplacement |

Les retouches sont enregistrées dans le patch, sans modifier la banque. Un emplacement garde les retouches
**d'une seule ligne** : on peut essayer d'autres lignes et revenir, tant qu'on n'en retouche pas une autre.
Pour garder une ligne définitivement, l'enregistrer dans USER.

## Lignes USER et fichiers MIDI

Le style **USER** offre 64 emplacements, enregistrés dans le patch. Tout se passe dans le menu (clic droit
sur la façade) :

- *Save the playing line to USER* : copie la ligne jouée, avec ses retouches mais sans ses variations.
  Appuyer d'abord sur KEEP pour les inclure.
- *USER lines* : importer, exporter, et pour chaque ligne la renommer, la mettre dans un emplacement ou
  l'effacer.
- *Export USER lines…* écrit un fichier `.basslines`, à importer dans un autre patch. L'import **ajoute** les
  lignes, sans remplacer celles qui sont là.

### Importer du MIDI

Choisir *USER lines > Import a MIDI file…*, ou **déposer un ou plusieurs fichiers `.mid` sur le module**.
L'écran indique le numéro reçu (`ADDED: USER 5`). Il reste à mettre STYLE sur USER et à choisir la ligne.

Le fichier est converti ainsi :

- la lecture commence à la première mesure qui contient une note, et prend 1, 2 ou 4 mesures à 4 temps ;
- les notes sont calées à la **double croche** : triolets et notes plus courtes sont approchés ;
- s'il y a plusieurs pistes, la plus grave est gardée, hors batterie ; dans un accord, la note la plus basse ;
- la **première note** devient la tonique, et suit donc ROOT ;
- deux notes qui se **chevauchent** donnent un **slide** ;
- une **vélocité de 100 ou plus** donne un **accent**, sauf si toutes les notes ont la même vélocité.

Avant de partager un patch ou un fichier `.basslines`, vérifier que la licence des fichiers MIDI d'origine le permet.

## Horloge et reset

- **CLOCK non branchée** : horloge interne, réglée par TEMPO.
- **CLOCK branchée** : une impulsion = une double croche. Le menu propose aussi la croche, la noire et
  24 PPQN. Si l'horloge s'arrête, la ligne s'arrête aussi.
- **RESET** : retour au premier pas. Avec CHAIN, retour au premier emplacement actif.

## Entrées et sorties

| Entrées | |
|---|---|
| **CLOCK** | Horloge |
| **RESET** | Retour au premier pas |
| **TRANSP** | Transposition, 1 V/oct, lue au début de chaque note |
| **SLOT** | Emplacement : 0 V = A, 1 V = B, 2 V = C, 3 V = D. Agit quand la valeur change |
| **NEW** | Trigger : nouveau tirage |
| **DENSITY**, **VARIATION** | S'ajoutent au potard, 5 V = toute la course |

| Sorties | |
|---|---|
| **V/OCT** | Hauteur. Garde la dernière note pendant les silences |
| **GATE** | 10 V. Reste haut pendant un slide ou un tie |
| **VELOCITY** | 0 à 10 V, pour chaque note |
| **ACCENT** | 10 V sur les notes accentuées, 0 V sinon |
| **SLIDE** | 10 V pendant la note vers laquelle on glisse |
| **EOC** | Impulsion à la fin de la ligne |

**Le slide est fait par la voix**, à partir de SLIDE. Si elle n'a pas d'entrée slide, activer
*Slide on V/OCT* dans le menu : BassLines fait alors glisser lui-même la hauteur.

**VELOCITY ou ACCENT ?** ACCENT ne marque que les notes fortes : c'est la sortie à relier à l'entrée accent
d'une voix acid. VELOCITY convient à un VCA ou à l'ouverture d'un filtre.

## Menu

| Entrée | Rôle |
|---|---|
| *Slot A … D: choose a line* | Choisir une ligne par son nom |
| *Save the playing line to USER* | Garder la ligne jouée |
| *USER lines* | Importer, exporter, renommer, placer, effacer |
| *Slots and lines change* | À la mesure suivante (défaut), au pas suivant, à la fin de la ligne |
| *CLOCK input: one pulse is* | Double croche (défaut), croche, noire, 24 PPQN |
| *Slide on V/OCT* | Pour les voix sans entrée slide |

**Randomize** ne change que les lignes des quatre emplacements et le tirage des variations.
**Initialize** efface les retouches, mais garde les lignes USER.

## Liste des lignes

Au survol de LINE, le tempo conseillé s'affiche à côté du nom.

**ACID** : 1 Clear Pedal · 2 Semitone · 3 Cascade · 4 Three On Four · 5 Rubber · 6 Call Response · 7 Tritone · 8 Droplet · 9 Machine · 10 Spiral · 11 Miniature · 12 Zigzag · 13 Slow Climb · 14 Crack · 15 Nervous · 16 Dorian · 17 Air Pockets · 18 Tailspin · 19 Below Ground · 20 Arabesque · 21 Double Game · 22 Soft Acid · 23 Whiplash · 24 Signal · 25 Seven Steps · 26 Half Steps · 27 The Call · 28 Full Sun · 29 Tightrope

**HOUSE** : 1 Offbeat · 2 Octaves · 3 Deep · 4 Organ · 5 Simple Riff · 6 Filtered · 7 Night · 8 Rebound · 9 Walk · 10 Disco · 11 Velvet · 12 Sway · 13 Heel · 14 Tribal · 15 Avenue · 16 Spring · 17 Two Chords · 18 Almost Nothing · 19 Bouncy · 20 Glide · 21 Cellar · 22 Punctuation · 23 Daybreak · 24 Chromatic · 25 Chromatic Walk

**TECHNO** : 1 Rolling · 2 Gallop · 3 Hammered · 4 Detroit · 5 Five Steps · 6 Hypnosis · 7 Steel · 8 Tension · 9 Piston · 10 Rail · 11 Radar · 12 Chain · 13 Factory · 14 Warehouse · 15 Black Loop · 16 Pendulum · 17 Three Steps · 18 Siren · 19 Heartbeat · 20 Steam · 21 Concrete · 22 Orbit · 23 Seven On Four · 24 Fracture · 25 Turbine · 26 Submarine · 27 Periscope

Quelques-unes tournent contre le kick : *Seven Steps* (acid), *Five Steps* et *Seven On Four* (techno) répètent
un motif de 5 ou 7 pas. À écouter en LENGTH = 4.

## En cas de problème

| Symptôme | Cause probable |
|---|---|
| Aucune note | CLOCK est branchée mais l'horloge ne tourne pas (`WAITING FOR CLOCK`), ou STYLE est sur USER avec un emplacement vide (`(empty)`) |
| La ligne joue 2 ou 4 fois trop vite ou trop lentement | L'horloge n'envoie pas des doubles croches : régler *CLOCK input* dans le menu |
| Pas de slide | SLIDE n'est pas reliée, ou la voix n'a pas d'entrée slide : activer *Slide on V/OCT* |
| Toutes les notes sont accentuées | VELOCITY est reliée à l'entrée accent : utiliser ACCENT |
| La ligne ne ressemble pas à celle de la banque | Un potard de VARIATION n'est pas à zéro (`VARIATION` à l'écran), ou la ligne est retouchée (étoile) |
| Trop grave ou trop aigu | OCTAVE, ou l'accord de la voix |

## Annexe : 4ms MetaModule

BassLines existe aussi pour le 4ms MetaModule, avec les mêmes lignes et les mêmes réglages.

<p align="center"><img src="img/BassLines_mm_play.png" alt="Écran sur le MetaModule, en lecture" width="480"></p>

<p align="center"><img src="img/BassLines_mm_edit.png" alt="Écran sur le MetaModule, en édition" width="480"></p>

Captures du simulateur du MetaModule. Pour afficher l'écran seul, en grand : dans la liste des éléments du
module, **Displays > Display 0**.

- **Édition** : pas de souris, donc STEP, NOTE et les boutons de la section EDIT.
- **Potards conseillés** pour un knobset de jeu : DENSITY, VARIATION, ACCENT, SLIDE, GATE, SWING, LINE A à D,
  plus deux potards de la voix.
- **Boutons conseillés** (contrôleur MIDI ou boutons associés) : PLAY A à D, CHAIN, NEW, KEEP.
- **Fichiers** : l'import et l'export se font sur la carte SD ou une clé USB, un fichier à la fois. Le plus
  simple est de préparer ses lignes USER dans VCV Rack : elles suivent le patch. Le renommage n'existe que
  dans VCV Rack.
- KEEP remet à zéro les potards **du module**. Si un potard du MetaModule est associé à VARIATION, il reste
  physiquement où il était : le ramener à zéro aussi, sinon la variation revient au premier mouvement.
