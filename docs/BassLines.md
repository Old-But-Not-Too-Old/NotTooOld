# BASSLINES — Guide utilisateur

**Module : BassLines** · 28 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · séquenceur de lignes de basse

<p align="center"><img src="img/BassLines_panel.png" alt="Façade de BassLines dans VCV Rack" width="504"></p>

BassLines contient **81 lignes de basse** acid, house et techno. On en place une dans chacun des **8 patterns**,
on passe de l'un à l'autre à la main ou depuis Tape 8, on les fait varier sans jamais perdre l'original, et on les
retouche à la souris, dans l'écran. On peut aussi importer ses propres fichiers MIDI.

Le module ne produit **pas de son** : il pilote la voix de son choix avec des sorties de hauteur, gate,
vélocité, accent et slide.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire l'écran](#lire-lécran)
3. [Les 8 patterns](#les-8-patterns)
4. [Choisir une ligne](#choisir-une-ligne)
5. [Jouer](#jouer)
6. [Varier](#varier)
7. [Éditer dans l'écran](#éditer-dans-lécran)
8. [Lignes USER et fichiers MIDI](#lignes-user-et-fichiers-midi)
9. [Horloge, départ et pause](#horloge-départ-et-pause)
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
3. Tourner **LINE** pour changer de ligne, ou cliquer sur son nom, en haut de l'écran, pour les voir toutes.
   Les boutons **HOUSE** et **TECHNO** changent de style.
4. Appuyer sur le bouton sous la vignette **2** : il clignote, et le pattern 2 démarre à la mesure suivante.
5. Cliquer dans la grille : l'édition s'ouvre. Un clic pose une note, un clic droit l'efface.
6. Fermer avec **DONE**, puis monter doucement **VARIATION**. Revenir à zéro : la ligne est intacte.

## Lire l'écran

| Zone | Contenu |
|---|---|
| **Première ligne** | Pattern affiché (vert s'il joue), style, numéro et nom de la ligne ; tonique et tempo (`EXT` avec une horloge externe). Quand on tourne un potard, son nom et sa valeur s'y affichent |
| **Grille** | Toute la boucle, avec les variations. Orange : note accentuée. Bleu : note normale, plus sombre si elle est douce. Trait blanc : slide. Ligne grise : la tonique. Barre verte et note blanche : le pas joué |
| **Ligne du milieu** | Mesure en cours (ou le pas, `STEP 3/7`, si la boucle ne fait pas 1, 2 ou 4 mesures), ou le pattern joué si on en regarde un autre (`PLAYING P1`) ; ce qui attend (`NEXT P3`), ou `VARIATION` si la ligne est modifiée par les potards |
| **Vignettes** | Les 8 patterns. Fond vert : joué. Cadre blanc : affiché. `A5` : ligne 5 du style ACID. Trait orange en bas : ligne retouchée |

Une étoile après un nom (`Cascade*`) signale aussi une ligne retouchée.

## Les 8 patterns

Chaque pattern contient une ligne, sa longueur et ses retouches. Les boutons sont sous leur vignette, et les vignettes
se cliquent aussi.

| Geste | Effet |
|---|---|
| **Clic** (bouton ou vignette) | Joue ce pattern à la mesure suivante. Un clic sur le pattern joué annule l'attente |
| **Clic droit**, ou **appui long** | Affiche ce pattern **sans le jouer**, pour le préparer pendant qu'un autre tourne |
| **Glisser une vignette** sur une autre | La copie |

Le style, LINE, la longueur et l'édition agissent sur le pattern **affiché**. Les réglages PLAY et VARIATION sont communs
aux 8 patterns.

### Depuis Tape 8 ou une tension

L'entrée **PAT** suit la même règle que SeqFM, SeqTwine, SeqSampler et SeqTracker : **1 V = pattern 1 … 8 V = pattern 8**.
Relier la sortie **PATTERN** de **Tape 8** suffit pour que ses marqueurs P1 à P8 changent aussi la ligne de basse.

- Le pattern demandé part **tout de suite, du pas 1**, sans attendre la mesure.
- Entre deux changements, on peut choisir un autre pattern à la main. Le prochain changement, ou le prochain départ,
  reprend la main.
- 0 V, ou une tension au-delà de 8 V, ne demande rien.

## Choisir une ligne

| Commande | Rôle |
|---|---|
| **ACID, HOUSE, TECHNO, USER** | Le style. Revenir à un style rend la ligne qu'on y avait choisie. USER contient vos lignes, vide au départ |
| **LINE** | La ligne dans ce style |
| **1, 2, 4 BARS** | Longueur de la boucle, en mesures |
| **STEPS** | Longueur au pas près, de 1 à 64. Les trois boutons s'éteignent si ce n'est pas 1, 2 ou 4 mesures |

- **Bibliothèque** : un clic sur le nom de la ligne, en haut de l'écran, montre toutes les lignes. Les onglets
  changent de style, un clic choisit la ligne, **DONE** referme.
- **Longueur** : chaque ligne est écrite sur 4 mesures. En général, la première est le motif, la deuxième une
  variante, la troisième reprend le motif et la quatrième conclut. En 1 mesure, on n'entend que le motif :
  c'est le réglage le plus hypnotique.
- **Boucle impaire** : avec STEPS à 7, par exemple, la ligne tourne sur 7 pas et se décale contre la batterie.
  Le swing et les changements de pattern restent calés sur les mesures de 16 pas. En revenant à 1, 2 ou 4 mesures,
  la ligne se recale sur le temps.
- Un changement de ligne ou de pattern à la main attend **le début de la mesure suivante**, et la nouvelle ligne
  part de son début. Le menu propose aussi *At the next step* (tout de suite, sans perdre sa place dans la
  mesure) et *At the end of the line*.
- La même ligne peut être mise dans deux patterns et retouchée dans un seul.

## Jouer

| Commande | Rôle |
|---|---|
| **TEMPO** | 30 à 240 BPM. Sans effet quand CLOCK est branchée |
| **ROOT** | Tonique. Toutes les lignes suivent |
| **OCTAVE** | −2 à +2 octaves |
| **GATE** | Durée des notes. Au centre : la durée prévue pour la ligne. À gauche : plus sec. À droite : presque lié |
| **SWING** | 50 % (droit) à 75 % : retarde une double croche sur deux |

Ces réglages, comme ceux de VARIATION, sont communs aux 8 patterns.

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
| **KEEP** | Écrit le résultat dans le pattern joué et remet les potards à zéro |

Une variation se répète à l'identique à chaque tour, jusqu'au prochain NEW : elle devient un nouveau motif et
non un hasard permanent. Deux mesures identiques reçoivent les mêmes changements.

**Pour faire évoluer un morceau**, envoyer un trigger lent dans l'entrée **NEW**, avec VARIATION autour de
30 %. **Pour une montée**, moduler **DENSITY** avec un LFO lent ou une enveloppe.

**KEEP** ne touche que les mesures entendues : avec 1 mesure, les mesures 2 à 4 restent d'origine. **UNDO**
annule KEEP, mais ne remet pas les potards où ils étaient.

## Éditer dans l'écran

Un clic dans la grille, ou sur **EDIT**, ouvre l'édition. L'écran montre deux mesures de la ligne affichée, **sans ses
variations**. Elle reste ouverte jusqu'à **DONE**, et reste sur son pattern même si Tape 8 en demande un autre.

<p align="center"><img src="img/BassLines_edit.png" alt="BassLines en édition : grille, lignes ACC, SLD et VEL" width="504"></p>

| Geste | Effet |
|---|---|
| **Clic dans un vide** | Pose une note à cette hauteur |
| **Glisser vers le haut ou le bas** | Change la hauteur, en demi-tons |
| **Glisser vers la droite ou la gauche** | Change la durée. Les notes recouvertes reviennent si on raccourcit dans le même geste |
| **Clic droit** | Efface la note ; en glissant, en efface plusieurs |
| **Ligne ACC** | Clic : accent. Glisser : même réglage sur plusieurs notes |
| **Ligne SLD** | Clic : glisse vers la note suivante. Il faut une note au pas suivant |
| **Ligne VEL** | Clic ou glisser : vélocité |
| **1-2**, **3-4** | Les autres mesures, si la boucle dépasse 32 pas |
| **UNDO** | Annule, jusqu'à 16 gestes, y compris KEEP et la copie d'un pattern |

En haut, l'écran donne le pas et la note sous la souris. On peut éditer en jouant : une retouche s'entend tout de suite.

Les retouches sont enregistrées dans le patch, sans modifier la banque. Un pattern garde les retouches
**d'une seule ligne** : on peut essayer d'autres lignes et revenir, tant qu'on n'en retouche pas une autre.
Pour garder une ligne définitivement, l'enregistrer dans USER.

## Lignes USER et fichiers MIDI

Le style **USER** offre 64 emplacements, enregistrés dans le patch. Tout se passe dans le menu (clic droit
sur la façade) :

- *Save the line to USER* : copie la ligne affichée, avec ses retouches mais sans ses variations.
  Appuyer d'abord sur KEEP pour les inclure.
- *USER lines* : importer, exporter, et pour chaque ligne la renommer, la mettre dans le pattern affiché ou
  l'effacer.
- *Export USER lines…* écrit un fichier `.basslines`, à importer dans un autre patch. L'import **ajoute** les
  lignes, sans remplacer celles qui sont là.

### Importer du MIDI

Choisir *USER lines > Import a MIDI file…*, ou **déposer un ou plusieurs fichiers `.mid` sur le module**.
L'écran indique le numéro reçu (`ADDED: USER 5`). Il reste à appuyer sur USER et à choisir la ligne.

Le fichier est converti ainsi :

- la lecture commence à la première mesure qui contient une note, et prend 1, 2 ou 4 mesures à 4 temps ;
- les notes sont calées à la **double croche** : triolets et notes plus courtes sont approchés ;
- s'il y a plusieurs pistes, la plus grave est gardée, hors batterie ; dans un accord, la note la plus basse ;
- la **première note** devient la tonique, et suit donc ROOT ;
- deux notes qui se **chevauchent** donnent un **slide** ;
- une **vélocité de 100 ou plus** donne un **accent**, sauf si toutes les notes ont la même vélocité.

Avant de partager un patch ou un fichier `.basslines`, vérifier que la licence des fichiers MIDI d'origine le permet.

## Horloge, départ et pause

- **CLOCK non branchée** : horloge interne, réglée par TEMPO.
- **CLOCK branchée** : une impulsion = une double croche. Le menu propose aussi la croche, la noire et
  24 PPQN. Si l'horloge s'arrête, la ligne s'arrête aussi.
- **RESET** : retour au pas 1.
- **RUN non branchée** : le module joue toujours.
- **RUN et RESET branchées ensemble** : RUN devient **pause / reprise**, et seul RESET ramène au pas 1. Après une pause,
  la ligne reprend exactement où elle s'était arrêtée, note tenue comprise.
- **RUN seule** : chaque départ repart du pas 1.

**Avec Tape 8** : relier **CLK**, **RST**, **RUN** et **PATTERN** à CLOCK, RESET, RUN et PAT. Tape 8 envoie un RESET à chaque
départ : si on lance la lecture au milieu d'un pattern, BassLines joue le bon pattern, mais depuis son pas 1.

## Entrées et sorties

| Entrées | |
|---|---|
| **CLOCK** | Horloge |
| **RESET** | Retour au pas 1 |
| **RUN** | Gate : haut = lecture. Pause si RESET est branchée aussi |
| **PAT** | Pattern : 1 V = 1 … 8 V = 8. Agit quand la valeur change, et à chaque départ |
| **TRANSP** | Transposition, 1 V/oct, lue au début de chaque note |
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
| *Choose a line* | Choisir par son nom la ligne du pattern affiché |
| *Copy to* | Copier le pattern affiché dans un autre |
| *Save the line to USER* | Garder la ligne affichée |
| *Undo the last edit* | Annuler la dernière retouche |
| *USER lines* | Importer, exporter, renommer, placer, effacer |
| *Patterns and lines change* | Changements à la main : À la mesure suivante (défaut), au pas suivant, à la fin de la ligne |
| *CLOCK input: one pulse is* | Double croche (défaut), croche, noire, 24 PPQN |
| *Slide on V/OCT* | Pour les voix sans entrée slide |

**Randomize** ne change que les lignes des 8 patterns, dans leur style, et le tirage des variations.
**Initialize** efface les retouches, mais garde les lignes USER.

## Liste des lignes

Au survol de LINE, le tempo conseillé s'affiche à côté du nom.

**ACID** : 1 Clear Pedal · 2 Semitone · 3 Cascade · 4 Three On Four · 5 Rubber · 6 Call Response · 7 Tritone · 8 Droplet · 9 Machine · 10 Spiral · 11 Miniature · 12 Zigzag · 13 Slow Climb · 14 Crack · 15 Nervous · 16 Dorian · 17 Air Pockets · 18 Tailspin · 19 Below Ground · 20 Arabesque · 21 Double Game · 22 Soft Acid · 23 Whiplash · 24 Signal · 25 Seven Steps · 26 Half Steps · 27 The Call · 28 Full Sun · 29 Tightrope

**HOUSE** : 1 Offbeat · 2 Octaves · 3 Deep · 4 Organ · 5 Simple Riff · 6 Filtered · 7 Night · 8 Rebound · 9 Walk · 10 Disco · 11 Velvet · 12 Sway · 13 Heel · 14 Tribal · 15 Avenue · 16 Spring · 17 Two Chords · 18 Almost Nothing · 19 Bouncy · 20 Glide · 21 Cellar · 22 Punctuation · 23 Daybreak · 24 Chromatic · 25 Chromatic Walk

**TECHNO** : 1 Rolling · 2 Gallop · 3 Hammered · 4 Detroit · 5 Five Steps · 6 Hypnosis · 7 Steel · 8 Tension · 9 Piston · 10 Rail · 11 Radar · 12 Chain · 13 Factory · 14 Warehouse · 15 Black Loop · 16 Pendulum · 17 Three Steps · 18 Siren · 19 Heartbeat · 20 Steam · 21 Concrete · 22 Orbit · 23 Seven On Four · 24 Fracture · 25 Turbine · 26 Submarine · 27 Periscope

Quelques-unes tournent contre le kick : *Seven Steps* (acid), *Five Steps* et *Seven On Four* (techno) répètent
un motif de 5 ou 7 pas. À écouter sur 4 mesures.

## En cas de problème

| Symptôme | Cause probable |
|---|---|
| Aucune note | CLOCK est branchée mais l'horloge ne tourne pas (`WAITING FOR CLOCK`), RUN est branchée et à 0 V (`STOPPED`, `PAUSED`), ou la ligne USER choisie est vide (`(empty)`) |
| La ligne joue 2 ou 4 fois trop vite ou trop lentement | L'horloge n'envoie pas des doubles croches : régler *CLOCK input* dans le menu |
| Le style et la longueur ne changent pas ce qu'on entend | L'écran montre un autre pattern (`PLAYING P1`) : cliquer sur le pattern joué |
| Pas de slide | SLIDE n'est pas reliée, ou la voix n'a pas d'entrée slide : activer *Slide on V/OCT* |
| Toutes les notes sont accentuées | VELOCITY est reliée à l'entrée accent : utiliser ACCENT |
| La ligne ne ressemble pas à celle de la banque | Un potard de VARIATION n'est pas à zéro (`VARIATION` à l'écran), ou la ligne est retouchée (étoile) |
| Trop grave ou trop aigu | OCTAVE, ou l'accord de la voix |

## Annexe : 4ms MetaModule

BassLines existe aussi pour le 4ms MetaModule, avec les mêmes lignes et les mêmes réglages.

<p align="center"><img src="img/BassLines_mm_play.png" alt="Écran sur le MetaModule, en lecture" width="480"></p>

Capture du simulateur du MetaModule. Pour afficher l'écran seul, en grand : dans la liste des éléments du
module, **Displays > Display 0**.

- **Édition** : elle se fait à la souris, donc dans VCV Rack seulement. Les retouches suivent le patch.
- **Potards conseillés** pour un knobset de jeu : LINE, DENSITY, VARIATION, ACCENT, SLIDE, GATE, SWING, plus les
  potards de la voix.
- **Boutons conseillés** (contrôleur MIDI ou boutons associés) : les 8 patterns, NEW, KEEP. Un **appui long** sur un
  pattern l'affiche sans le jouer. La copie d'un pattern est dans le menu du module.
- **Fichiers** : l'import et l'export se font sur la carte SD ou une clé USB, un fichier à la fois. Le plus
  simple est de préparer ses lignes USER dans VCV Rack : elles suivent le patch. Le renommage n'existe que
  dans VCV Rack.
- KEEP remet à zéro les potards **du module**. Si un potard du MetaModule est associé à VARIATION, il reste
  physiquement où il était : le ramener à zéro aussi, sinon la variation revient au premier mouvement.
