# TAPE 8 — Guide utilisateur

**Module : Tape 8** · 77 HP · VCV Rack 2 seulement · magnétophone 8 pistes avec timeline

<p align="center"><img src="img/Tape8_panel.png" alt="Façade de Tape 8 dans VCV Rack" width="1386"></p>

Tape 8 permet de construire un morceau entier dans Rack. On enregistre jusqu'à **huit pistes stéréo**,
ensemble ou une par une, pendant que les autres jouent. Les prises deviennent des clips, posés sur une grille
de mesures, que l'on déplace, coupe, copie et mixe.

Une ligne peut aussi contenir un [groupe de 8 pistes](#groupes-de-8-pistes) : tout SeqFM, SeqTwine ou SeqSampler, piste par
piste, par un seul câble.

C'est Tape 8 qui donne le tempo : il pilote les séquenceurs du patch, et tout reste aligné.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire la façade](#lire-la-façade)
3. [Synchroniser les séquenceurs](#synchroniser-les-séquenceurs)
4. [Changer de pattern pendant le morceau](#changer-de-pattern-pendant-le-morceau)
5. [Enregistrer](#enregistrer)
6. [Monter les clips](#monter-les-clips)
7. [Boucler, et refaire un passage](#boucler-et-refaire-un-passage)
8. [Mixer](#mixer)
9. [Automatiser le mixage](#automatiser-le-mixage)
10. [Groupes de 8 pistes](#groupes-de-8-pistes)
11. [Importer et exporter](#importer-et-exporter)
12. [Où sont les fichiers](#où-sont-les-fichiers)
13. [Entrées et sorties](#entrées-et-sorties)
14. [Menu](#menu)
15. [En cas de problème](#en-cas-de-problème)

## Premiers pas

1. Relier **CLK** et **RST** (en haut à droite) aux séquenceurs du patch, et **MASTER** à la carte son.
2. Relier une voix à **IN L** de la piste 1, et à **IN R** si elle est stéréo.
3. Régler **TEMPO**, puis armer la piste avec son bouton **R** rouge. On entend son entrée.
4. Appuyer sur le grand bouton **REC** : après le décompte, l'enregistrement commence au début d'une mesure.
5. Appuyer sur **STOP** : la prise se termine à la fin de la mesure en cours, et le clip apparaît.
6. Désarmer la piste 1, armer la piste 2, recommencer : la piste 1 joue pendant que la 2 s'enregistre.

<p align="center"><img src="img/Tape8_patch.png" alt="Patch d'exemple : une voix s'enregistre sur la piste 1" width="1000"></p>

Dans cet exemple, CLK et RST pilotent un séquenceur (câbles jaunes), la voix entre dans IN L de la piste 1 (câble rouge),
et MASTER va vers la carte son (câbles violets).

## Lire la façade

<p align="center"><img src="img/Tape8_zones.png" alt="Façade de Tape 8, avec ses neuf zones numérotées" width="1386"></p>

| Zone | Contenu |
|---|---|
| 1 | transport : START, STOP, PLAY, REC, AUTO, LOOP, métronome (CLICK) et décompte (COUNT-IN) |
| 2 | position, durée, tempo, état ; à droite, le réglage du tempo |
| 3 | entrées des huit pistes |
| 4 | règle : zone de boucle en haut, numéros de mesure, marqueurs de pattern et tête de lecture en bas |
| 5 | les pistes : leurs clips, et leur nom à droite |
| 6 | grille et commandes de montage, vue d'ensemble du morceau |
| 7 | armement, mute, solo et mixage de chaque piste, et vumètre |
| 8 | niveau des retours d'effet et de la sortie |
| 9 | entrées et sorties communes |

**Une ligne = une piste**, dans le sens du signal : entrées à gauche, clips au centre, puis nom, boutons et mixage à
droite. Les boutons **R**, **M** et **S** arment la piste, la coupent ou l'isolent. Les autres entrées et sorties
sont dans la colonne tout à droite ; les sorties ont leur nom en orange.

En haut, l'afficheur donne la position (mesure, temps, double croche), la durée, le tempo et l'état, et le pattern demandé
aux séquenceurs s'il y a des [marqueurs](#changer-de-pattern-pendant-le-morceau). Quand il
reste moins d'une heure d'enregistrement sur le disque, `REC LEFT` (ou `MIN LEFT`) indique combien de minutes.

À côté de RET 1, RET 2 et MASTER, un vumètre stéréo montre le niveau **après** le potard. Il passe à l'orange à
partir de −3 dB, et au rouge pendant deux secondes au-delà de ±10 V : le son sature alors à la carte son.

Le vumètre à droite de chaque ligne montre le niveau de la piste **avant** le mixage. Il passe au rouge si
l'entrée dépasse ±10 V, la limite de l'enregistrement.

Les petits boutons à courbe et le bouton **AUTO** servent à [automatiser le mixage](#automatiser-le-mixage).

## Synchroniser les séquenceurs

- **CLK** envoie des doubles croches. Le menu propose aussi les noires, les croches et 24 impulsions par noire.
- **RST** envoie une impulsion au départ, 2 ms avant la première horloge : les séquenceurs jouent leur pas 1
  au premier temps.
- **RUN** reste à 10 V pendant la lecture.
- Pendant le décompte, aucune horloge n'est envoyée.
- Après une **pause** (PLAY pendant la lecture), la reprise continue sans RESET.

**À savoir :** en partant de la mesure 17, les séquenceurs jouent quand même leur pas 1. Cela ne gêne pas un motif
court qui tourne en boucle. Une longue séquence qui évolue doit être enregistrée depuis son début.

## Changer de pattern pendant le morceau

Des marqueurs **P1** à **P8**, posés sur la règle, disent aux séquenceurs quel pattern jouer à partir de cet endroit.
Relier la sortie **PATTERN** à l'entrée **PAT** de SeqFM, SeqTwine, SeqSampler ou SeqTracker, en plus de CLK, RST et RUN.

<p align="center"><img src="img/Tape8_patterns.png" alt="Marqueurs P1, P2, P1 et P3 sur la règle, et menu du clic droit" width="824"></p>

Les marqueurs sont dans la bande des **numéros de mesure**, sous la zone de boucle :

| Geste | Effet |
|---|---|
| Clic droit dans la bande | ajoute un marqueur : choisir P1 à P8 |
| Clic droit sur un marqueur | change son numéro, ou le supprime |
| Glisser un marqueur | le déplace ; posé sur un autre, il le remplace |
| Clic sur un marqueur | place la tête dessus |

Ils suivent la grille choisie avec **SNAP** ; avec SNAP sur Off, ou avec Alt, ils avancent par doubles croches. Tout s'annule avec
**Ctrl+Z**. Un marqueur reste à sa mesure quand on déplace des clips ou quand on change le tempo.

- Le changement tombe **exactement sur le marqueur** : toutes les pistes de tous les séquenceurs reliés passent sur ce
  pattern et repartent du pas 1.
- Quand on part du milieu du morceau, ou quand la boucle tourne, Tape 8 envoie le pattern en vigueur à cet endroit.
- Entre deux marqueurs, on peut changer de pattern à la main sur un séquenceur. Le marqueur suivant ou le prochain départ reprend
  la main.
- Deux marqueurs de suite avec le même numéro ne relancent rien.
- Avant le premier marqueur, rien n'est demandé : les séquenceurs gardent leurs patterns.

La sortie donne 1 V pour P1, 2 V pour P2, jusqu'à 8 V pour P8, et 0 V sans marqueur. Laisser CLK sur les doubles croches :
avec une horloge plus lente, le nouveau pattern attendrait l'impulsion suivante.

## Enregistrer

- **REC à l'arrêt** : part du début de la mesure où se trouve la tête, après le décompte choisi avec
  **COUNT-IN** (0, 1 ou 2 mesures).
- **REC pendant la lecture** : l'enregistrement commence à la mesure suivante, sans rien arrêter.
- **STOP** : termine à la fin de la mesure et revient au point de départ. Un **second appui** coupe tout de suite.
  **À l'arrêt**, STOP ramène la tête au début du morceau, ou de la boucle si LOOP est allumé.
- **REC pendant une prise** : termine la prise à la fin de la mesure, et la lecture continue.
- **Armer ou désarmer une piste pendant une prise** : la piste entre dans l'enregistrement, ou en sort, à la
  prochaine ligne de la grille choisie avec **SNAP** (tout de suite si SNAP est sur Off). Son bouton clignote en
  attendant ; un nouvel appui annule. Si plus aucune piste n'est armée, la lecture continue et REC reste prêt.
- Une prise **remplace** ce qui se trouve sous elle sur sa piste. L'ancien fichier reste sur le disque, et
  **Ctrl+Z** ramène l'ancien clip.
- Le mixage n'est pas enregistré dans les prises : volume, mute et effets restent modifiables ensuite. Pour l'inclure,
  voir [Enregistrer le mix sur une piste](#enregistrer-le-mix-sur-une-piste).

**Tempo verrouillé.** Dès qu'il y a un clip, TEMPO ne bouge plus, car l'audio n'est pas étiré. Le menu permet de
changer le tempo quand même : les clips restent sur leur mesure, mais gardent leur durée.

**Entendre l'entrée.** Par défaut, une piste armée fait entendre son entrée dès qu'aucun clip n'y joue : à l'arrêt,
pendant l'enregistrement, et aussi pendant la lecture, avant, entre et après ses clips. Un clic droit sur le nom de
la piste permet de choisir toujours ou jamais.

**Mono ou stéréo.** Une prise est stéréo si **IN L et IN R** sont branchées. Avec un seul câble, elle est mono : le côté
droit d'une source stéréo n'est alors pas enregistré. En haut à droite d'un clip, un rond signale une prise mono, deux
ronds une prise stéréo.

**Synthé externe.** Un son qui passe par la carte son arrive en retard. Le menu de la piste, *Input arrives late*,
recale les prises suivantes.

### Enregistrer le mix sur une piste

Une piste armée **sans câble** sur IN L et IN R enregistre le mix. Cela permet de réunir plusieurs pistes en une seule,
avec leurs volumes, pans, automations et effets. `ARMED: MIX` apparaît alors sous son nom.

<p align="center"><img src="img/Tape8_record_mix.png" alt="DRONE, PAD et LEAD en solo, enregistrées ensemble sur la piste 8" width="1000"></p>

1. Mettre en solo les pistes à réunir, ou couper les autres.
2. Armer une piste sans câble, puis appuyer sur **REC**. Laisser tourner un peu à la fin, pour garder la traîne des effets.
3. Couper les pistes d'origine et enlever les solos. La nouvelle prise est stéréo et alignée sur elles.

À savoir :

- Le mix est pris **avant le potard MASTER**, et sans le métronome. Si le vumètre de la piste passe au rouge, baisser les
  volumes des pistes réunies.
- La piste qui enregistre ne s'entend pas elle-même : son ancien contenu n'est pas dans le mix.
- Les entrées que l'on entend en direct sont enregistrées aussi.
- Laisser ses départs **AUX à zéro** : les effets sont déjà dans la prise et s'entendraient deux fois. Un message le
  signale.

## Monter les clips

Rien n'est jamais modifié dans les fichiers audio : tout s'annule avec **Ctrl+Z**.

<p align="center"><img src="img/Tape8_clip_menu.png" alt="Menu du clic droit sur un clip sélectionné" width="560"></p>

| Geste | Effet |
|---|---|
| Clic sur un clip | le sélectionne ; Maj + clic en ajoute ou en retire un |
| Clic dans le vide | place la tête à cet endroit, sur la grille, à l'arrêt ou en lecture ; désélectionne les clips |
| Glisser dans le vide | sélectionne une zone |
| Glisser un clip | le déplace, aussi d'une piste à l'autre |
| Ctrl + glisser | le copie |
| Glisser un bord | rogne ou rallonge, dans la limite de ce qui a été enregistré. Le bord s'éclaire quand on peut le saisir, d'un côté ou de l'autre |
| Glisser un rond blanc, en haut du clip sélectionné | fondu d'entrée ou de sortie ; zoomer si le clip est trop étroit pour les montrer |
| Alt pendant un geste | ignore la grille |
| Clic droit sur un clip | **volume** (−∞ à +12 dB) et [**transposition**](#transposer-un-clip), pour toute la sélection ; renommer, scinder à cet endroit, dupliquer, supprimer, enlever les fondus. Voir aussi [volume perçu et clips réunis](#volume-perçu-et-clips-réunis) |

| Touche ou bouton | Effet |
|---|---|
| Espace | lecture, pause |
| X ou SPLIT | scinde à la tête les clips sélectionnés, ou tous si aucun ne l'est |
| Ctrl+C, Ctrl+X, Ctrl+V | copie, coupe, colle à la tête |
| L | place la boucle autour des clips sélectionnés, et allume LOOP |
| Ctrl+D ou DUP | duplique juste après |
| Suppr ou DEL | supprime de la timeline |
| Ctrl+A | sélectionne tout (après un clic dans la timeline) |
| SNAP | choisit la grille : 4 mesures, mesure, temps, double croche, aucune |

Ces touches agissent quand le pointeur est **sur l'écran** de Tape 8. Ailleurs sur la façade, ce sont les
raccourcis de Rack : Suppr supprime alors le module.

D'autres touches agissent sur **toute la façade**. Chacune allume ou éteint, comme un clic sur le bouton :

| Touche | Effet |
|---|---|
| S, M, R | solo, mute ou armement de la piste sous le pointeur : son nom, ses clips, ses boutons ou ses potards |
| Z | [agrandit](#agrandir-une-piste) la piste sous le pointeur, ou revient aux huit pistes ; sur un [groupe](#groupes-de-8-pistes), l'ouvre |
| A | revient à toutes les lignes, d'un groupe ouvert ou d'une piste agrandie |
| Échap | revient d'un niveau : de la piste agrandie, puis du groupe ouvert |
| 1, 2, 3, 0, 4 | montre l'[automation](#automatiser-le-mixage) de AUX 1, AUX 2, PAN, VOL ou Mute ; aussi sur le pavé numérique |
| 7, 8 (pavé numérique) | REC, AUTO |
| Ctrl+L | LOOP |

**Ctrl+S** enregistre le patch, comme partout dans Rack.

Un clip posé remplace ce qu'il recouvre ; ce qui dépasse reste. Une modification faite pendant la lecture
s'entend après un court instant.

**Se déplacer.** Clic dans la règle ou dans le vide : place la tête, sauf pendant un enregistrement. Molette sur la règle : zoom. Maj + molette : défilement. En bas à
droite, la vue d'ensemble du morceau : glisser pour se déplacer, molette pour zoomer. **FOLLOW** fait suivre la tête.

### Agrandir une piste

**Double-cliquer sur le nom d'une piste**, ou appuyer sur **Z** au-dessus d'elle, lui donne tout l'écran, avec son automation si elle est affichée. Une prise
stéréo montre alors ses deux ondes, gauche et droite.

<p align="center"><img src="img/Tape8_zoom.png" alt="La piste PAD agrandie, avec ses ondes gauche et droite" width="817"></p>

- Un clic sur un autre nom passe à cette piste.
- Un nouveau double-clic, ou Z, revient aux huit pistes.
- Tant qu'une piste est agrandie, les gestes et les touches n'agissent que sur elle.

Un **clic droit** sur un nom ouvre le menu de la piste : nom, couleur, écoute de l'entrée.

### Volume perçu et clips réunis

Ces commandes sont dans le menu du clic droit sur un clip.

**Others as loud as this clip** règle le volume des autres clips sélectionnés pour qu'on les entende aussi fort que
celui sur lequel on a cliqué. La mesure suit la sensibilité de l'oreille (norme LUFS) et ignore les silences. Seul le
volume des clips change : les écarts à l'intérieur d'un clip restent. Un clip trop faible s'arrête à +12 dB, et un
message le signale.

**Join clips, from the first to the last** réunit des clips d'une piste en un seul :

1. cliquer sur le premier clip, puis Maj + clic sur le dernier ;
2. clic droit, puis *Join clips*.

Tout ce qui se trouve entre les deux est pris. Volumes, fondus et transpositions sont inclus, et les trous deviennent
du silence. Le résultat est un nouveau fichier `…_JOINED.wav` ; les prises d'origine sont conservées, et l'automation ne
change pas. **Split back** rend les clips d'origine, à l'endroit où se trouve le clip réuni, même après avoir rouvert le patch.
S'il est transposé, il doit d'abord revenir à 0.

### Transposer un clip

Clic droit sur un clip, puis **Transpose** : de −12 à +12 demi-tons. **Fine** ajoute jusqu'à 50 centièmes en plus ou
en moins. Le calcul commence quand on relâche le réglage ; l'afficheur en montre l'avancement, et l'ancien son
joue en attendant. La transposition est ensuite écrite devant le nom du clip, par exemple `+7`.

**Transpose method** choisit la manière :

| Méthode | Durée du clip | Pour |
|---|---|---|
| **Balanced** (par défaut) | ne change pas | la plupart des sons |
| **Smooth** | ne change pas | nappes, drones, accords ; adoucit les attaques |
| **Hits** | ne change pas | rythmes et basses simples ; attaques intactes |
| **Tape** | plus grave = plus long, plus aigu = plus court | l'effet d'une bande que l'on ralentit ou accélère |

- L'enregistrement d'origine n'est jamais modifié. Chaque changement repart de lui : essayer plusieurs hauteurs
  n'abîme pas le son, et 0 le ramène tel quel.
- Avec Tape, un clip qui s'allonge s'arrête au clip suivant. Son bord peut être tiré plus tard.
- Un clip de plus de 5 minutes doit d'abord être scindé.
- Pendant un enregistrement, le calcul attend la fin de la prise.
- Chaque hauteur crée un fichier `…_PITCH.wav` dans le dossier du morceau. *Move unused takes* range ceux qui ne
  servent plus.

## Boucler, et refaire un passage

La zone de boucle est la barre **tout en haut de la règle** :

<p align="center"><img src="img/Tape8_loop.png" alt="Boucle de 12 mesures autour des trois clips sélectionnés" width="817"></p>

| Geste | Effet |
|---|---|
| Glisser un bord | change la longueur |
| Glisser le milieu | déplace la zone, sans changer sa longueur |
| Glisser à côté, dans le vide | trace une nouvelle zone |
| Double-clic sur la zone | allume ou éteint LOOP |
| Touche L | entoure les clips sélectionnés, et allume LOOP |

La zone suit la grille choisie avec **SNAP**. Avec SNAP sur Off, ou avec Alt, elle avance par doubles croches. Elle peut
être changée pendant la lecture.

**À savoir :** si la zone ne dure pas un nombre entier de mesures, les séquenceurs se décalent à chaque tour. *RESET when
the loop turns*, dans le menu, les fait repartir avec elle.

Avec LOOP allumé, **REC n'enregistre que la zone** :

- à l'arrêt, une tête placée avant la zone donne de l'élan : les anciens clips jouent, l'enregistrement commence
  au début de la zone, et tout s'arrête à la fin ;
- pendant la lecture en boucle, l'enregistrement prend le prochain tour complet, et la boucle continue avec la
  nouvelle prise.

## Mixer

| Commande | Effet |
|---|---|
| VOL (orange) | volume, −∞ à +6 dB |
| PAN (vert) | panoramique ; balance sur une piste stéréo |
| AUX 1 (bleu), AUX 2 (violet) | départs vers les effets |
| M, S | mute, solo ; plusieurs solos possibles |
| RET 1, RET 2 | niveau des retours |
| MASTER | niveau de la sortie |

Relier **AUX 1 SEND** à une réverbe et sa sortie à **AUX 1 RETURN**, par exemple. Les départs suivent le volume de
la piste ; le menu permet de les prendre avant. Mute et solo agissent aussi sur les départs, pas sur les retours.

Toutes ces commandes sont des paramètres Rack ordinaires : MIDI-Map permet de les piloter avec un contrôleur.

Pour mixer dans un autre module, **TRACKS (POLY)** sort les huit pistes avant le mixage, sur deux câbles
polyphoniques, gauche et droite.

## Automatiser le mixage

VOL, PAN, AUX 1, AUX 2 et Mute peuvent changer tout seuls pendant le morceau. Chaque piste a une courbe par
commande.

<p align="center"><img src="img/Tape8_automation.png" alt="Courbes de volume affichées sur les pistes" width="990"></p>

- **Sans courbe**, le potard commande. Il est représenté par des tirets.
- **Avec une courbe**, c'est elle qui commande. Le potard tourne avec elle et porte un point blanc.

### Voir les courbes

Cliquer sur le petit bouton à courbe, au-dessus de VOL, PAN, AUX 1, AUX 2 ou M, ou utiliser les touches **0** à **4**. Les clips passent en gris et les
courbes apparaissent. Un nouveau clic ramène aux clips. Un contour vif signale qu'au moins une piste est
automatisée.

**Plusieurs courbes à la fois.** Quand une piste est [agrandie](#agrandir-une-piste), chaque bouton ou touche ajoute ou
retire une courbe. Chacune a sa bande, avec sa couleur, son nom et sa valeur, et se modifie comme d'habitude. En
revenant aux huit pistes, seule la dernière affichée reste.

<p align="center"><img src="img/Tape8_bands.png" alt="Quatre automations de la même piste : AUX 1, PAN, VOL et Mute" width="990"></p>

### Enregistrer un mouvement

1. Allumer **AUTO**, puis lancer PLAY ou REC. Il n'est pas nécessaire d'armer la piste.
2. Tourner un potard : le mouvement remplace la courbe tant que le geste dure.
3. Relâcher : l'ancienne courbe reprend. S'il n'y a plus rien après, la dernière valeur reste.

À savoir :

- Chaque clic sur **M** écrit un changement, valable jusqu'au changement suivant.
- En boucle, chaque tour ne réécrit que ce qui est touché.
- Un geste = un seul **Ctrl+Z**.
- **AUTO éteint**, bouger un potard automatisé s'entend, puis la courbe reprend. Rien n'est écrit.
- AUTO est toujours éteint à l'ouverture d'un patch.

**Avec un contrôleur (MIDI-Map)**, le geste se termine une demi-seconde après le dernier mouvement. Le menu permet
de le prolonger jusqu'à STOP. Le potard agit dès qu'on le touche, sans saut, même s'il n'est pas à la position de
la courbe.

### Corriger à la main

| Geste | Effet |
|---|---|
| Clic dans le vide | ajoute un point ; la tête se place alors depuis la règle |
| Glisser un point | le déplace, entre ses deux voisins ; sa valeur s'affiche |
| Maj en glissant | réglage fin de la valeur |
| Alt en glissant | ignore la grille et l'attraction vers 0 dB ou le centre |
| Glisser dans le vide | sélectionne des points, sur une ou plusieurs pistes ou bandes |
| Suppr ou DEL | efface les points sélectionnés |
| Double-clic sur un point | l'efface |
| Clic droit sur un point | taper la valeur exacte, ou l'effacer |
| Clic droit ailleurs | simplifie la courbe, ou l'efface dans la zone de boucle ou sur toute la piste |

Pour **Mute**, glisser trace un passage coupé, ou le rouvre si l'on part d'un passage coupé. Un clic fait de même
sur une case de la grille.

**Alléger une courbe.** Clic droit, puis **Simplify** : plus le réglage est haut, moins il reste de points, et plus la
courbe est lisse. Elle se dessine pendant le réglage, avec le nombre de points. Quand plusieurs points sont
sélectionnés, eux seuls sont simplifiés.

<p align="center"><img src="img/Tape8_simplify.png" alt="La même courbe avec 75 points, puis simplifiée à 21 points" width="800"></p>

SPLIT, DUP, copier et coller n'agissent que sur les clips : ils sont inactifs tant qu'une courbe est affichée.

### Quand on déplace un clip

L'automation placée sous un clip le suit quand on le déplace, le copie ou le duplique. Elle remplace celle de
l'arrivée. Elle reste en place quand on supprime le clip, le coupe ou enregistre par-dessus. Le menu permet de ne
jamais la déplacer.

## Groupes de 8 pistes

Un groupe enregistre séparément les huit pistes de SeqFM, SeqTwine ou SeqSampler, par **un seul câble**, sur une seule ligne
de Tape 8. On peut avoir jusqu'à **trois groupes**, sur n'importe quelles lignes ; les autres restent des pistes normales.

<p align="center"><img src="img/Tape8_group.png" alt="Trois groupes, SEQFM, SEQTWINE et SAMPLER, sur les lignes 1 à 3 ; un passage de SEQTWINE est sélectionné" width="1000"></p>

### Créer un groupe

1. Relier la sortie **MULTI** du séquenceur à **IN L** d'une ligne **sans clip**. La ligne devient un groupe et prend le nom
   du séquenceur. IN R ne sert pas.
2. Retirer les câbles de sa sortie principale : sinon, on l'entend deux fois.
3. Armer la ligne avec **R** et enregistrer comme d'habitude.

- Le volume d'un groupe neuf est à **−9 dB**, car huit pistes ensemble sont souvent trop fortes.
- Une piste restée silencieuse pendant toute la prise ne laisse ni clip, ni fichier.
- Débrancher le câble ne change rien : le groupe et ses clips restent.
- Un clic droit sur le nom permet aussi de créer un groupe, ou de revenir à une piste normale. La ligne doit être vide.
- Un groupe n'enregistre pas le mix : armé sans câble, il affiche `NO INPUT`.

### Ouvrir un groupe

**Double-cliquer sur son nom**, ou appuyer sur **Z** au-dessus de lui. Ses pistes A à H occupent les huit lignes, avec leurs
boutons, leurs potards et leurs vumètres. **‹ ALL**, au-dessus des noms, ou la touche **A** ramène à toutes les lignes.

<p align="center"><img src="img/Tape8_group_open.png" alt="Le groupe SEQTWINE ouvert : ses pistes A à H, avec un clip par piste" width="1000"></p>

- Chaque piste se monte, se mixe et s'automatise comme une piste normale. Double-clic sur son nom, ou Z : elle s'agrandit.
- Pour refaire une seule piste, n'armer que celle-là. Sur le groupe fermé, **R** est alors à moitié allumé.
- **S** dans un groupe ne coupe que les autres pistes de ce groupe.
- Quand des pistes du groupe sont coupées ou en solo, **M** ou **S** du groupe fermé est à moitié allumé, comme **R**.
- Ouvrir ou fermer pendant un enregistrement ne coupe rien.
- **Contrôleur MIDI** : les potards et boutons associés aux lignes 1 à 8 suivent la vue. Groupe ouvert, ils règlent ses pistes
  A à H. Changer de vue ne change aucune valeur, et le potard agit sans saut. Faire l'association avec tous les groupes fermés.

### Monter un groupe fermé

Les clips des huit pistes qui se chevauchent forment **un bloc**, qui se manie comme un clip :

| Geste | Effet |
|---|---|
| Déplacer, copier, dupliquer, supprimer, scinder | les huit pistes ensemble |
| Glisser un bord | rogne tout ce qui dépasse ; ne rallonge que les clips qui touchent ce bord |
| Glisser un rond blanc | fondu des clips qui touchent ce bord |
| Clic droit : volume, transposition | tous les clips montent ou descendent d'autant ; le volume affiché est celui du plus fort |
| Glisser ou coller sur un autre groupe | A sur A, B sur B… |

- Un bloc remplace ce qu'il recouvre, sur les huit pistes.
- Il ne va pas sur une piste normale. Pour en sortir un clip : ouvrir le groupe, **Ctrl+C**, revenir à toutes les lignes, puis
  **Ctrl+V** avec la souris sur la piste voulue. Cela marche aussi dans l'autre sens.

### Mixer un groupe

Les huit pistes sont mixées, puis passent par AUX, PAN, VOL, M et S de la ligne. Baisser le groupe baisse aussi les départs de
ses pistes. Le groupe a ses courbes d'automation, et chacune de ses pistes a les siennes : les deux s'ajoutent.

Le vumètre d'un groupe montre son niveau **après VOL**. Il passe au rouge si le mix du groupe, ou l'une de ses entrées,
dépasse ±10 V. Sur **TRACKS (POLY)**, le canal de la ligne est le mix de ses huit pistes.

## Importer et exporter

- **Importer** : déposer des fichiers WAV sur une piste, ou passer par le menu. Ils sont copiés dans le dossier du
  morceau et convertis à sa fréquence. Leur tempo n'est pas adapté.
  Plusieurs fichiers déposés ensemble sur un groupe fermé vont sur ses pistes A, B, C…
- **Exporter le mix** : le morceau est joué une fois, du début à la fin, et la sortie MASTER est enregistrée avec
  les effets et leur traîne, automation comprise. C'est en temps réel. Le message `CLIPPED` signale un mix trop fort : baisser
  MASTER et recommencer. STOP interrompt.
- **Exporter les pistes** : un fichier par piste, tous de même longueur depuis la mesure 1, avant le mixage, donc
  sans automation. Un groupe donne un fichier par piste. C'est rapide, et prêt pour un autre logiciel.

## Où sont les fichiers

- Le **patch** contient les clips, le montage et le mixage.
- L'**audio** est dans un dossier à part, créé à la première prise dans le dossier utilisateur de Rack. *Open audio
  folder*, dans le menu, l'ouvre.
- **Pour copier un morceau sur un autre ordinateur, il faut copier les deux**, puis utiliser *Locate audio folder*.
- **Tape 8 ne supprime jamais une prise**, sauf le fichier vide d'une piste de groupe restée silencieuse. *Move unused takes* déplace celles qui ne servent plus dans un
  sous-dossier `unused`.
- Huit pistes stéréo à 48 kHz prennent environ 140 Mo par minute ; un groupe aussi.
- Un fichier est limité à 2 Go : environ deux heures en stéréo à 48 kHz.

## Entrées et sorties

| Entrée | Rôle |
|---|---|
| IN L, IN R | entrées des pistes ; mono si une seule est branchée ; sans câble, la piste enregistre le mix |
| PLAY IN, REC IN | impulsions, comme un appui sur le bouton |
| AUX 1 et 2 RETURN | retours des effets ; mono si seule L est branchée |

| Sortie | Rôle |
|---|---|
| CLK, RST, RUN | synchronisation des séquenceurs |
| PATTERN | pattern des séquenceurs : 1 V = P1 … 8 V = P8, 0 V = aucun |
| AUX 1 et 2 SEND | départs vers les effets |
| TRACKS (POLY) | les huit pistes avant le mixage |
| MASTER | mix, retours et métronome |

## Menu

Clic droit sur la façade, en dehors de l'écran.

<p align="center"><img src="img/Tape8_menu.png" alt="Réglages de Tape 8 dans le menu du module" width="581"></p>

- **Tempo** : change le tempo même s'il est verrouillé, à l'arrêt.
- **Time signature** : 2/4 à 7/4, pour tout le morceau.
- **Clock output** : cadence de CLK.
- **Recording stops** : à la fin de la mesure, ou tout de suite.
- **RESET when the loop turns** : relance les séquenceurs à chaque tour de boucle.
- **AUX 1 / 2 send** : après ou avant le volume.
- **Automation follows the clips** : l'automation suit les clips déplacés ou copiés.
- **Automation from a MIDI knob ends** : une demi-seconde après le dernier mouvement, ou à STOP.
- **Remove all automation** : efface toutes les courbes, après confirmation.
- **Import, Export** : voir [Importer et exporter](#importer-et-exporter).
- **Audio folder** : ouvrir, choisir ou retrouver le dossier, déplacer les prises inutilisées.
- **Remove all clips** : vide la timeline et libère le tempo. Les fichiers restent.

## En cas de problème

| Message ou symptôme | Que faire |
|---|---|
| `ARM A TRACK FIRST` | armer au moins une piste avec son bouton R |
| `AUX OPEN ON THIS TRACK` | cette piste enregistre le mix, effets compris : mettre ses AUX à zéro pour ne pas les entendre deux fois |
| `SET RACK TO … kHz` | le morceau a été enregistré à une autre fréquence : la choisir dans *Engine > Sample rate* |
| Clip hachuré, `MISSING` | le fichier est introuvable : *Locate audio folder* |
| `TRANSPOSE FAILED` | le fichier d'origine est introuvable, ou le disque est plein |
| `NOT JOINED` | un fichier est introuvable, ou le disque est plein |
| `THE CLIPS OF A GROUP ONLY GO INTO A GROUP` | un bloc ne va pas sur une piste normale : voir [Monter un groupe fermé](#monter-un-groupe-fermé) |
| `OPEN THE GROUP FIRST…` | un clip normal ne se pose pas sur un groupe fermé : l'ouvrir, puis coller sur l'une de ses pistes |
| `NO INPUT` | groupe armé sans câble sur IN L |
| `DISK SLOW` | le disque ne suit pas : des trous dans le son, mais jamais de décalage |
| Une piste armée joue son clip, pas son entrée | c'est normal là où elle a un clip ; clic droit sur son nom, *Hear the input*, *Always* |
| Le son est doublé | la voix est aussi reliée directement à la carte son : ne garder que MASTER |
