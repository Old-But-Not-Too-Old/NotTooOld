# TWIN ECHO — Guide utilisateur

**Module : Twin Echo** · 22 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · écho à bande stéréo pour séquences rythmiques

<p align="center"><img src="img/TwinEcho_panel.png" alt="Façade de Twin Echo dans VCV Rack" width="396"></p>

Twin Echo est un écho stéréo à **deux lignes**, une à gauche et une à droite, chacune avec son temps. Tout se joue dans
leur relation : liées par un rapport rythmique, libres, séparées ou renvoyées de l'une à l'autre en ping-pong. **Trois
têtes de lecture** multiplient les échos, un **drive** et deux **filtres** les transforment à chaque répétition, et
l'écran montre où ils tombent. **8 scènes** gardent chacune leurs réglages, à rappeler à la main ou depuis Tape 8.

Il s'inspire des échos à bande à trois têtes des années 1970, comme le Space Echo RE-201 de Roland, et de leurs versions
logicielles stéréo, comme le Delay Tape-201 d'Arturia ; l'affichage des échos doit beaucoup au Replika XT de Native
Instruments. C'est une réalisation indépendante, ni affiliée à ces marques ni approuvée par elles.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire l'écran](#lire-lécran)
3. [Les temps](#les-temps)
4. [Les têtes](#les-têtes)
5. [La stéréo : CROSS, WIDTH et OFFSET](#la-stéréo--cross-width-et-offset)
6. [La boucle : FEEDBACK, DRIVE et filtres](#la-boucle--feedback-drive-et-filtres)
7. [Les 8 scènes](#les-8-scènes)
8. [Recettes](#recettes)
9. [Entrées et sorties](#entrées-et-sorties)
10. [Menu et presets](#menu-et-presets)
11. [En cas de problème](#en-cas-de-problème)
12. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## Premiers pas

1. Relier une séquence courte (basse, accords, percussions) à **IN L**, et à **IN R** si elle est stéréo. Relier **OUT L**
   et **OUT R** à la table de mixage.
2. Brancher l'horloge du patch, en **doubles croches**, sur **CLOCK**. Les échos tombent à la croche pointée.
3. Monter **CROSS** à fond : les échos alternent entre la gauche et la droite.
4. Tourner **RATIO** : la ligne de droite change de temps par rapport à la gauche, et le ping-pong se met à boiter.
5. Allumer la tête **2**, puis la **3**.
6. Appuyer sur les boutons **1 à 8**, sous l'écran : chacun rappelle une autre scène.

## Lire l'écran

| Zone | Contenu |
|---|---|
| **En haut** | Temps réel de chaque ligne (L en bleu, R en orange), **LINK** et son rapport ou `FREE`, tempo (`MS` sans horloge) |
| **Barre claire à gauche** | Le son d'origine |
| **Au-dessus de l'axe** | Les échos de gauche |
| **En dessous** | Les échos de droite |
| **En bas** | FEEDBACK (en rouge à partir de 100 %), CROSS ou `PING-PONG`, têtes allumées. Quand on tourne un potard : son nom et sa valeur. Quand on rappelle une scène : son numéro |

La **position** d'une barre est l'instant de l'écho, sa **hauteur** son niveau. Les filtres s'y voient, un peu plus à chaque
répétition : **HIGH CUT assombrit** la barre entière, **LOW CUT la vide par le pied**, le long de l'axe. Les barres **s'allument** quand une attaque du son d'entrée arrive à cet écho ; un son tenu les
éclaire très peu.

<p align="center"><img src="img/TwinEcho_separate.png" alt="Écran : deux échos indépendants, 1/8D à gauche et 1/8 à droite" width="480"></p>

*Deux lignes indépendantes : croche pointée à gauche, croche à droite, CROSS à 0 %.*

Avec une horloge, les lignes verticales marquent les temps, et l'écran couvre 1, 2 ou 4 mesures selon la longueur des
échos.

## Les temps

| Commande | Rôle |
|---|---|
| **TIME L** | Temps de la ligne de gauche |
| **TIME R** | Temps de la ligne de droite, **quand LINK est éteint** |
| **LINK** | Allumé : la droite suit la gauche |
| **RATIO** | Temps de droite = TIME L × rapport, **quand LINK est allumé** : 1:2, 2:3, 3:4, 1:1, 4:3, 3:2, 2:1 |

Le réglage qui n'agit pas le dit à l'écran (`NO EFFECT`). Il garde sa valeur : on la retrouve en changeant LINK.

**Avec une horloge**, TIME L et TIME R choisissent une division, de la plus courte à la plus longue :

1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8 · 1/4T · 1/8D · 1/4 · 1/2T · 1/4D · 1/2 · 1/2D · 1/1

**D** = pointée (*dotted*), **T** = triolet. Une ligne dure 4 secondes au plus : à tempo lent, une division trop longue est
divisée par deux, pour rester dans le rythme. L'écran donne le temps réellement joué.

**Sans horloge**, les temps vont de 20 ms à 2 s.

**RATIO garde les deux lignes en rythme** quand on tourne TIME L. À partir d'une division droite :

| RATIO | Ligne de droite |
|---|---|
| **3:2** | La même division, pointée |
| **2:3** | La même, en triolet |
| **3:4** | La division juste en dessous, pointée (1/4 donne 1/8D) |

### Changer de temps en jouant

Au menu, *When a time changes* :

- **Tape** (défaut) : la bande accélère ou ralentit, et la hauteur des échos glisse pendant une demi-seconde environ ;
- **Clean** : passage direct au nouveau temps, sans glissement.

## Les têtes

Chaque ligne a trois têtes, à **1, 2 et 3 fois** son temps. Toutes les combinaisons sont possibles ; la dernière tête
allumée ne peut pas s'éteindre.

| Têtes | Échos avec un temps de 1/16 |
|---|---|
| **1** | À la double croche |
| **2** | À la croche |
| **1 + 2** | À la double croche, puis à la croche, et leurs répétitions entre les deux |
| **1 + 3** | À la double croche et à la croche pointée : plus syncopé |
| **1 + 2 + 3** | Un tissu serré. Baisser FEEDBACK si tout se brouille |

<p align="center"><img src="img/TwinEcho_heads.png" alt="Écran : trois têtes, 1/16D à gauche et 1/16 à droite" width="480"></p>

*Les trois têtes, LINK éteint, 1/16D à gauche et 1/16 à droite, CROSS à 50 % : deux temps simples donnent un rythme serré.*

Les têtes allumées repassent toutes dans la boucle. Le niveau est compensé : en ajouter une ne fait ni monter le volume, ni
partir la boucle plus tôt.

## La stéréo : CROSS, WIDTH et OFFSET

**CROSS** renvoie chaque ligne dans l'autre.

| CROSS | Effet |
|---|---|
| **0 %** | Deux échos indépendants, un par côté |
| **50 %** | Chaque écho se partage entre les deux lignes : leurs deux rythmes se mêlent |
| **100 %** | Vrai ping-pong : l'entrée part à gauche, en mono, et les échos alternent |

Avec LINK à 1:1, le ping-pong est parfaitement régulier. Avec deux temps différents, il boite : premier écho à gauche après
TIME L, deuxième à droite après TIME L + TIME R, et ainsi de suite.

<p align="center"><img src="img/TwinEcho_pingpong.png" alt="Écran : ping-pong régulier" width="48%"> <img src="img/TwinEcho_limping.png" alt="Écran : ping-pong boiteux, rapport 3:4" width="48%"></p>

*CROSS à 100 %. À gauche, LINK 1:1 : ping-pong régulier. À droite, LINK 3:4 : il boite.*

**WIDTH** règle la largeur des échos : 0 % en mono, 100 % normale, 200 % élargie. Si les deux lignes jouent exactement la
même chose (source mono, mêmes temps, CROSS et OFFSET à 0), il n'y a rien à élargir et WIDTH ne change rien.

**OFFSET** retarde un côté, jusqu'à 30 ms : la gauche si on tourne à gauche, la droite si on tourne à droite. Quelques
millisecondes suffisent à élargir une source mono. Le décalage ne s'accumule pas d'un écho à l'autre.

## La boucle : FEEDBACK, DRIVE et filtres

Le son repasse par ces réglages à chaque répétition : leur effet s'accumule.

| Commande | Rôle |
|---|---|
| **FEEDBACK** | Nombre de répétitions. Sous 100 %, les échos finissent toujours par s'éteindre. Au-dessus, ils s'entretiennent seuls |
| **DRIVE** | Saturation de bande. Le volume est compensé : on règle la couleur, pas le niveau |
| **LOW CUT** | Retire les graves, de 20 Hz à 1 kHz. Vers 200 Hz, les échos laissent la place au kick et à la basse |
| **HIGH CUT** | Retire les aigus, de 500 Hz à 18 kHz. À fond à droite (`open`), le filtre est hors circuit |
| **FLUTTER** | Instabilité de la bande : la hauteur des échos ondule. Discret au début de la course, franchement usé à fond (un peu plus d'un quart de ton). S'entend surtout sur des sons tenus |

<p align="center"><img src="img/TwinEcho_highcut.png" alt="Écran : HIGH CUT bas, les barres s'assombrissent" width="48%"> <img src="img/TwinEcho_lowcut.png" alt="Écran : LOW CUT haut, les barres se vident par le pied" width="48%"></p>

*Le même ping-pong, filtré. À gauche, HIGH CUT à 1,2 kHz : chaque écho est plus sombre que le précédent. À droite, LOW CUT à 500 Hz : chaque écho est plus mince.*

**MIX** dose le son direct et les échos. À 100 %, il ne reste que les échos : c'est le réglage pour un départ d'effet
(*send*) d'une table de mixage.

**Au-dessus de 100 % de FEEDBACK**, le niveau reste borné : vers 12 V sans DRIVE, bien plus bas avec. Pour arrêter,
baisser FEEDBACK, ou *Clear the tape* au menu.

**Un écho propre** : DRIVE et FLUTTER à 0, LOW CUT au minimum, HIGH CUT à fond à droite. Chaque répétition est alors une
copie fidèle du son d'origine, seulement moins forte.

## Les 8 scènes

Une scène contient tous les réglages du son : temps, LINK, RATIO, têtes, stéréo et boucle. **MIX est commun aux huit**, pour
qu'un changement de scène ne dérègle pas le mixage.

| Geste | Effet |
|---|---|
| **Appui court** sur 1 à 8 | Rappelle la scène, au relâchement du bouton |
| **Appui long** | Copie les réglages actuels dans cette scène, sans quitter celle qui joue |

Le bouton vert est celui de la scène jouée. **Un potard tourné est enregistré tout de suite** dans cette scène, et les
potards se placent d'eux-mêmes quand on en change. Pour garder une version avant de la modifier, la copier d'abord dans une
autre scène.

Au changement, **les échos en cours continuent** avec les nouveaux réglages. Si les temps sont différents, ils glissent ou
passent net, selon [le menu](#changer-de-temps-en-jouant).

### Depuis Tape 8 ou une tension

Entrée **SCENE** : **1 V = scène 1 … 8 V = scène 8**. Relier la sortie **PATTERN** de **Tape 8** suffit pour que ses
marqueurs changent aussi l'écho.

Une nouvelle valeur agit tout de suite. Entre deux changements, on peut choisir une autre scène à la main.

## Recettes

Avec une horloge. Les réglages qui ne sont pas cités restent à leur valeur de départ.

| Usage | Réglages |
|---|---|
| **Croche pointée** sur une basse | Le réglage de départ |
| **Ping-pong propre** | TIME L 1/8, CROSS 100 %, FEEDBACK 60 %, et l'écho propre ci-dessus |
| **Ping-pong boiteux** | TIME L 1/4, RATIO 3:4, CROSS 100 %, FEEDBACK 60 % |
| **Percussions tressées** | LINK éteint, TIME L 1/16D, TIME R 1/16, têtes 1 + 2 + 3, CROSS 50 %, LOW CUT 150 Hz |
| **Dub** | FEEDBACK 80 %, DRIVE 60 %, LOW CUT 250 Hz, HIGH CUT 2 kHz. Monter FEEDBACK à la main sur une note |
| **Élargir un son mono** | TIME L 1/32, FEEDBACK 15 %, OFFSET 14 ms, WIDTH 160 % |

**À moduler** : une gate sur **FEEDBACK** pour n'allonger les échos que sur certains pas ; un LFO lent sur **CROSS** pour
passer de deux échos séparés au ping-pong ; une enveloppe sur **HIGH CUT**.

## Entrées et sorties

| Entrées | |
|---|---|
| **IN L**, **IN R** | Audio. Sans IN R, la gauche sert des deux côtés |
| **CLOCK** | Horloge. Si elle s'arrête, le dernier tempo est gardé |
| **SCENE** | 1 V = scène 1 … 8 V = scène 8. Agit quand la valeur change |
| **TIME** | Déplace les deux temps, par divisions avec une horloge |
| **FDBK**, **CROSS**, **HI CUT**, **MIX** | S'ajoutent au potard |

Pour TIME, FDBK, CROSS, HI CUT et MIX, −5 à +5 V couvrent la course entière d'un potard, et 1 V en vaut un dixième.

| Sorties | |
|---|---|
| **OUT L**, **OUT R** | Son direct et échos, selon MIX |

En bypass, les entrées passent directement vers les sorties.

## Menu et presets

- *CLOCK input: one pulse is* : double croche (défaut), croche, noire, 24 PPQN.
- *When a time changes* : Tape ou Clean.
- *Clear the tape* : efface tous les échos en cours.
- **Presets d'usine** : 14, prévus pour jouer avec une horloge. Un preset se charge dans la **scène jouée**, sans
  toucher aux sept autres. Ils ne changent ni MIX ni le menu : on peut les essayer en
  insert comme en départ d'effet. *Edge of Feedback* s'entretient tout seul : baisser FEEDBACK pour l'arrêter.
- **Initialize** remet les 8 scènes de départ.

## En cas de problème

| Symptôme | Cause probable |
|---|---|
| Échos trop lents ou trop rapides, de deux à quatre fois | L'horloge n'envoie pas des doubles croches : régler *CLOCK input* dans le menu |
| TIME R ne fait rien | LINK est allumé : c'est RATIO qui agit |
| RATIO ne fait rien | LINK est éteint |
| WIDTH ne fait rien | Les deux côtés sont identiques : monter CROSS, ou décaler OFFSET |
| La hauteur glisse quand on change de temps | C'est le mode Tape : choisir Clean au menu |
| Les échos ne s'arrêtent plus | FEEDBACK est à 100 % ou plus, CV compris |
| Une entrée stéréo devient mono à gauche | CROSS est à fond : c'est le principe du ping-pong |
| Un réglage a changé dans une scène | Un potard tourné y est enregistré aussitôt : copier la scène ailleurs avant d'essayer |
| Le son direct est entendu deux fois | Twin Echo est sur un départ d'effet : mettre MIX à 100 % |

## Annexe : 4ms MetaModule

Twin Echo existe aussi pour le 4ms MetaModule, avec le même son, les mêmes réglages et les mêmes presets.

<p align="center"><img src="img/TwinEcho_mm_play.png" alt="Écran de Twin Echo sur le MetaModule" width="480"></p>

Capture du simulateur du MetaModule. Pour afficher l'écran seul, en grand : dans la liste des éléments du module,
**Displays > Display 0**.

- **Potards conseillés** : le module a 12 potards, autant que le MetaModule ; tout tient dans un knobset. Pour n'en prendre
  que quelques-uns : TIME L, RATIO, CROSS, FEEDBACK, HIGH CUT et MIX.
- **Boutons conseillés** (contrôleur MIDI ou boutons associés) : les 8 scènes, LINK et les trois têtes.
- Un changement de scène déplace les potards **du module**. Un potard du MetaModule associé à l'un d'eux reste physiquement
  où il était : au premier mouvement, il reprend la main.
- **Mémoire** : les deux bandes occupent environ 4,6 Mo à 48 kHz, et le double à 96 kHz.
