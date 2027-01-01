# TAPE 8 CV — Guide utilisateur

**Module : Tape 8 CV** · 77 HP · VCV Rack 2 seulement · automations en CV, à placer sous [Tape 8](Tape8.md)

<p align="center"><img src="img/Tape8CV_panel.png" alt="Façade de Tape 8 CV dans VCV Rack" width="1386"></p>

Tape 8 CV envoie des automations aux autres modules du patch : ouvrir un filtre au fil du morceau, faire monter le
feedback d'un delay, déclencher une enveloppe à la mesure 17. Les courbes se dessinent à la souris, ou s'enregistrent en
tournant un potard ou en branchant un CV.

Il offre **8 pistes de 4 CV**, soit 32 sorties. Il suit la position, le tempo, la boucle et le zoom de Tape 8, sans aucun
câble entre les deux.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire la façade](#lire-la-façade)
3. [Pistes, noms et plages](#pistes-noms-et-plages)
4. [Afficher les courbes](#afficher-les-courbes)
5. [Dessiner une courbe](#dessiner-une-courbe)
6. [Copier, coller, dupliquer](#copier-coller-dupliquer)
7. [Enregistrer un potard](#enregistrer-un-potard)
8. [Enregistrer un CV externe](#enregistrer-un-cv-externe)
9. [Raccourcis clavier](#raccourcis-clavier)
10. [Menu](#menu)
11. [En cas de problème](#en-cas-de-problème)

## Premiers pas

1. Placer Tape 8 CV juste **sous Tape 8**. Le bandeau affiche `LINKED TO TAPE 8`.
2. Relier une sortie **CV OUT** à l'entrée CV d'un module, par exemple la coupure d'un filtre. La piste et le CV prennent
   d'eux-mêmes le nom du module et de l'entrée.
3. Cliquer dans la piste pour poser un point, puis un autre plus loin.
4. Appuyer sur **PLAY**, ou sur la barre d'espace : la sortie suit la courbe.

<p align="center"><img src="img/Tape8CV_patch.png" alt="Tape 8 CV sous Tape 8 ; le CV A de la piste BASS règle la coupure d'un filtre" width="1150"></p>

**À savoir :** les CV agissent sur les modules qui jouent en direct. Un son déjà enregistré dans Tape 8 garde les réglages
qu'il avait pendant la prise.

## Lire la façade

<p align="center"><img src="img/Tape8CV_zones.png" alt="Façade de Tape 8 CV, avec ses huit zones numérotées" width="1386"></p>

| Zone | Contenu |
|---|---|
| 1 | bandeau : Tape 8 relié, état de la lecture, puis nom, plage et tension du CV sous le pointeur |
| 2 | règle : boucle et tête de lecture de Tape 8 |
| 3 | les courbes, avec à droite le nom de la piste et celui du CV au premier plan |
| 4 | grille, annulation, copier-coller, vue d'ensemble du morceau |
| 5 | entrées CV à enregistrer (IN), et le CV qui reçoit un câble mono (TO) |
| 6 | armement de l'entrée (R), et niveau des quatre CV de chaque piste |
| 7 | potards des quatre CV ; au-dessus, les boutons qui affichent leurs courbes |
| 8 | sorties : A, B, C, D de chaque piste |

Un clic dans la règle déplace la tête de Tape 8. La molette sur la règle zoome, et Maj + molette fait défiler : les deux
écrans bougent ensemble. La zone de boucle se règle sur Tape 8.

## Pistes, noms et plages

**Les pistes sont indépendantes de celles de Tape 8.** Un instrument peut n'en utiliser aucune, ou plusieurs ; un effet aussi.

- **Nom de la piste** : celui du module où va son premier câble. Clic droit sur le nom pour en taper un autre, ou changer la
  couleur.
- **Nom d'un CV** : celui de l'entrée où il est branché. Clic droit sur la courbe, le potard ou la sortie pour en taper un
  autre. Un nom effacé revient à celui du câble.

Le même menu choisit la **plage** du CV :

| Plage | Usage courant |
|---|---|
| 0-10 V (au départ), 0-5 V, 0-1 V | la plupart des réglages |
| +/-5 V, +/-1 V | un réglage qui va des deux côtés de sa position |
| GATE | ouvrir, fermer, déclencher : 0 ou 10 V |

Changer la plage garde la forme de la courbe.

- **Sans courbe**, le potard donne la tension. Il est représenté par des tirets.
- **Avec une courbe**, c'est elle qui commande. Le potard tourne avec elle et porte un point blanc.
- **À l'arrêt**, la sortie donne la valeur à la position de la tête : le son est déjà réglé avant PLAY.

## Afficher les courbes

Les boutons à courbe **A**, **B**, **C** et **D** ajoutent ou retirent un CV de l'écran, pour les huit pistes. Un contour vif
signale qu'il contient au moins une courbe. Maj + clic affiche ce CV seul.

Plusieurs CV se dessinent l'un sur l'autre, chacun dans sa couleur. Celui du **premier plan** est le plus net, et son nom est
écrit à droite. Pour en faire passer un autre devant : saisir un de ses points, ou clic droit sur sa courbe, puis *Bring to
front*.

Tourner un potard affiche aussi son CV, qui reste ensuite à l'écran.

**Double-cliquer sur le nom d'une piste**, ou appuyer sur **Z** au-dessus d'elle, l'agrandit à tout l'écran, avec une bande par
CV. Un nouveau double-clic, Z ou `ALL` ramène les huit pistes.

<p align="center"><img src="img/Tape8CV_zoom.png" alt="La piste BASS agrandie : CUTOFF, RES, DRIVE et un gate" width="1083"></p>

## Dessiner une courbe

| Geste | Effet |
|---|---|
| Clic dans la piste | ajoute un point au CV du premier plan |
| Glisser un point | le déplace entre ses voisins ; sa tension s'affiche |
| Maj en glissant | réglage fin de la tension |
| Alt en glissant | ignore la grille |
| Double-clic sur un point | le supprime |
| Maj + clic sur un point | l'ajoute à la sélection, ou l'en retire |
| Suppr ou DEL | supprime les points sélectionnés |
| Clic droit sur un point | tension exacte, ou suppression |
| Clic droit ailleurs | menu de la courbe |

Les points se calent sur la grille choisie avec **SNAP**. Deux points au même endroit font un saut. Sur les plages
+/-5 V et +/-1 V, un point est attiré par 0 V. Tout s'annule avec **Ctrl+Z**.

Le menu de la courbe contient **Simplify**, qui réduit le nombre de points, et de quoi effacer la courbe, en entier ou dans la
zone de boucle.

<p align="center"><img src="img/Tape8CV_menu.png" alt="Menu du clic droit sur une courbe" width="648"></p>

**Gates :** glisser trace un passage ouvert, ou le referme en partant d'un passage ouvert. Un clic change une seule case de la
grille.

## Copier, coller, dupliquer

**Glisser dans le vide** sélectionne une zone, sur une ou plusieurs pistes. Sur un gate, glisser avec **Maj**.

La zone prend **toutes les courbes affichées**. Pour n'en copier ou n'en effacer qu'une, l'afficher seule.

<p align="center"><img src="img/Tape8CV_zone.png" alt="Quatre mesures sélectionnées sur les pistes BASS et DRONE, avec les CV A et B" width="1083"></p>

| Commande | Effet |
|---|---|
| Ctrl+C, ou COPY | copie la zone |
| Ctrl+V | colle à la tête de lecture, à partir de la piste sous le pointeur |
| PASTE | colle à la tête de lecture, sur les pistes d'origine |
| Ctrl+D | duplique juste après la zone ; à répéter pour une suite |
| Suppr, ou DEL | supprime les points de la zone, et ses passages de gate |
| Échap | désélectionne |

- Coller **remplace** ce qui se trouve à l'arrivée, sur la même durée. Le reste ne change pas.
- A va sur A, B sur B, etc. Un CV sans courbe ne modifie pas l'arrivée.
- Dans la vue agrandie, le collage va sur la piste affichée.
- Ces raccourcis agissent quand le pointeur est sur l'écran.

## Enregistrer un potard

1. Allumer **AUTO** sur Tape 8 (touche 8 du pavé numérique), puis appuyer sur PLAY. REC n'est pas nécessaire.
2. Tourner un potard : le mouvement remplace la courbe tant que dure le geste. Il se dessine en blanc.
3. Relâcher : l'ancienne courbe reprend. S'il n'y avait pas de suite, la dernière valeur reste.

- **Avec un contrôleur**, par le module MIDI-Map de Rack, le geste finit une demi-seconde après le dernier mouvement. Le
  [menu](#menu) peut le prolonger jusqu'à STOP.
- **En boucle**, chaque tour remplace seulement ce qui est touché.
- **AUTO éteint**, tourner un potard s'entend pendant le geste, puis la courbe reprend. Rien n'est écrit.

## Enregistrer un CV externe

Pour garder le mouvement d'un LFO, d'une enveloppe ou d'un séquenceur, puis le retoucher.

1. Brancher le CV sur l'entrée **IN** d'une piste.
2. Câble mono : choisir avec **TO** le CV qui le reçoit. Câble polyphonique : les canaux 1 à 4 vont à A, B, C et D.
3. Allumer le bouton **R** de la piste, puis AUTO et PLAY sur Tape 8.
4. Arrêter la lecture, ou éteindre R ou AUTO.

<p align="center"><img src="img/Tape8CV_record.png" alt="Un LFO s'enregistre dans la piste TRACK 8 ; la prise en cours est en blanc" width="1150"></p>

- Pendant l'écriture, la sortie suit l'entrée.
- L'entrée est limitée à la plage du CV. Un LFO qui va de −5 à +5 V demande donc la plage +/-5 V. Un gate s'ouvre au-dessus de
  1 V.
- En boucle, chaque tour remplace le précédent, et s'annule séparément.
- R est toujours éteint à l'ouverture d'un patch.
- La courbe s'écarte d'au plus 0,5 % de la plage. C'est bien pour un réglage, mais **pas pour des notes** : sur 10 V, cela peut
  dépasser un demi-ton.

## Raccourcis clavier

Ils agissent quand le pointeur est sur Tape 8 CV, et commandent aussi Tape 8.

| Touche | Effet |
|---|---|
| Espace | lecture, pause |
| 7, 8 (pavé numérique) | REC, AUTO |
| Ctrl+L | LOOP |
| 1, 2, 3, 0 | affiche ou masque A, B, C, D |
| 4 | les quatre CV, ou un seul |
| Z | agrandit la piste sous le pointeur, ou revient aux huit |
| A, Échap | revient aux huit pistes |
| R | arme l'entrée de la piste |
| Ctrl+A, après un clic dans l'écran | sélectionne tout ce qui est affiché |

## Menu

Clic droit sur la façade :

- **Automation from a MIDI knob ends** : une demi-seconde après le dernier mouvement, ou à STOP.
- **Follow** : le Tape 8 à suivre, s'il y en a plusieurs dans le patch. Au départ, le plus proche.

Plusieurs Tape 8 CV peuvent suivre le même Tape 8, pour plus de 32 CV.

## En cas de problème

| Problème | Solution |
|---|---|
| `NO TAPE 8 IN THIS PATCH` | ajouter un Tape 8 ; les courbes sont conservées, et les sorties gardent leur dernière valeur |
| `UPDATE TAPE 8` | mettre à jour le plugin NotTooOld : ce Tape 8 est trop ancien |
| Rien ne s'écrit | AUTO doit être allumé sur Tape 8, et la lecture en marche ; pour un CV externe, R aussi |
| Le CV enregistré est coupé en bas ou en haut | choisir une plage plus large avant d'enregistrer |
| Un clic ajoute un point à la mauvaise courbe | il va au CV du premier plan : l'afficher seul avec Maj + clic sur son bouton |
| Les courbes ne suivent pas un clip déplacé | c'est normal : elles restent à leur mesure. Copier la zone, puis la coller au nouvel endroit |
| L'effet est trop fort ou trop faible | régler la plage, ou l'atténuateur de CV du module qui reçoit |
