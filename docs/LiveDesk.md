# LIVEDESK — Guide utilisateur

**Module : LiveDesk** · 28 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · console de set live, jouée sur un contrôleur MIDI

<p align="center"><img src="img/LiveDesk_panel.png" alt="Façade de LiveDesk dans VCV Rack" width="504"></p>

LiveDesk réunit dans un seul module ce qu'il faut pour jouer un set : une **console de 8 voies**, un
**looper par voie**, trois départs auxiliaires, un filtre et un égaliseur par voie, **huit effets à tenir**
sur le mix, un FREEZE et quatre LFO.

Le module se joue **entièrement sur un contrôleur MIDI**, qu'il pilote lui-même (il allume chaque LED) :
le **Novation Launch Control XL, première génération**, avec ses 24 potards, 8 faders et 24 boutons.
LiveDesk est une réalisation indépendante, ni affiliée à Novation ni approuvée par la marque.

Une règle simple guide l'ensemble : **ce qui sert à tout moment ne change jamais de place**. Les faders
sont toujours les volumes, la rangée de boutons du bas toujours les boucles. Seuls les potards et la
rangée de boutons du haut changent de rôle.

Au programme :

- 8 voies : **4 stéréo et 4 mono**, avec gain, filtre, EQ 3 bandes, mute, solo, volume et panoramique ;
- **8 boucles** indépendantes, de 180 s au plus : overdub, vitesse de −2× à +2×, bouclage en fondu ;
- des boucles **calées sur l'horloge**, qui rattrapent un appui un peu en retard ;
- 3 départs **AUX** stéréo, avant ou après le fader ;
- 8 effets à tenir ou à verrouiller : ROLL, TAPE, GATE, DRIVE, CRUSH, FILTER, DELAY, EQ, plus **FREEZE** ;
- 4 **LFO** à deux destinations chacun, dont on voit l'action à l'écran ;
- une page **MAST** pour adapter les quatre sorties à la salle : filtres, limiteur, graves en mono, et un **DUCK** ;
- 8 **presets** qui rappellent toute la console d'un geste, et 8 autres pour chaque page de potards.

## Sommaire

1. [Façade](#1-façade)
2. [Mise en route](#2-mise-en-route)
3. [Le contrôleur](#3-le-contrôleur)
4. [Le chemin du signal](#4-le-chemin-du-signal)
5. [Les boucles](#5-les-boucles)
6. [Les pages de potards](#6-les-pages-de-potards)
7. [Jouer les effets](#7-jouer-les-effets)
8. [Les presets](#8-les-presets)
9. [Tous les gestes](#9-tous-les-gestes)
10. [L'écran](#10-lécran)
11. [Tempo et horloge](#11-tempo-et-horloge)
12. [Menu du module (clic droit)](#12-menu-du-module-clic-droit)
13. [Ce qui est enregistré](#13-ce-qui-est-enregistré)
14. [En cas de problème](#14-en-cas-de-problème)
15. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## 1. Façade

| Élément | Rôle |
|---|---|
| **Écran** | Voies, boucles, potards de la page affichée, messages (§ 10) |
| **LED MIDI** | Clignote à chaque message reçu du contrôleur |
| **Entrées 1 à 4** | Voies stéréo, L et R. Avec L seule, la voie est mono |
| **Entrées 5 à 8** | Voies mono |
| **CLOCK** | Horloge (cadence au menu, § 11) |
| **RESET** | Une impulsion fait de cet instant le temps 1 |
| **MAIN L / R** | Le mix, effets compris |
| **AUX 1, 2, 3 L / R** | Les trois départs, vers vos effets externes |

La façade n'a ni potard ni bouton : sans contrôleur, le module garde les réglages enregistrés dans le
patch et mixe ses entrées.

Les retours de vos effets externes se branchent où vous voulez : sur deux voies libres de LiveDesk (vous
pouvez alors les mettre en boucle), ou plus loin, sur un autre mixeur.

## 2. Mise en route

1. **Branchez le contrôleur** en USB, puis ajoutez LiveDesk. Le module choisit tout seul le périphérique
   dont le nom contient « Launch Control XL », en entrée et en sortie, et le met sur le template d'usine 1.
   Il n'y a rien à programmer dans le contrôleur.
2. **Branchez un son** sur l'entrée 1, et MAIN L / R vers votre sortie audio.
3. **Bougez les faders.** Le contrôleur n'annonce pas la position de ses faders : au premier mouvement, le
   module prend seulement le point de départ, puis le volume suit. Tant qu'un fader n'a pas bougé, il est
   dessiné en contour à l'écran.
4. **Enregistrez une boucle** : appuyez sur le bouton **1 du bas** (il passe au rouge), jouez, appuyez de
   nouveau : la boucle tourne (vert). Un troisième appui superpose une couche (ambre).
5. **Écoutez la boucle seule** : page **2 LOOP** (un appui sur **▼**), troisième potard de la colonne 1
   (**MIX**) à fond à droite. L'instrument est libre pour autre chose.
6. **Tenez un effet** : en mode **DEVICE**, maintenez le bouton **1 du haut** (ROLL), puis relâchez.
7. **Tenez ►** : FREEZE fige le mix en nappe.
8. Quand la console vous plaît, **enregistrez un preset** : maintenez **▲** et appuyez sur un bouton du
   haut.

Avec une horloge sur CLOCK, l'étape 4 change un peu : l'enregistrement commence et finit **à la mesure**
(le bouton clignote pendant l'attente, § 5.3).

## 3. Le contrôleur

<p align="center"><img src="img/LiveDesk_fr_controller.svg" alt="Le contrôleur : potards, faders, boutons" width="760"></p>

| Contrôle | Rôle |
|---|---|
| **8 faders** | Volume des voies 1 à 8, toujours |
| **24 potards** | La page affichée : 8 pages (§ 6) |
| **8 boutons du bas** | La boucle des voies 1 à 8, toujours (§ 5) |
| **8 boutons du haut** | Selon le mode choisi à droite |
| **DEVICE, MUTE, SOLO, RECORD ARM** | Le mode des boutons du haut |
| **▲ ▼** | Appui court : page précédente / suivante. Tenues : presets (§ 8) |
| **◄** | **SHIFT**, à tenir (§ 9) |
| **►** | **FREEZE**, à tenir |

### 3.1 Les modes de la rangée du haut

| Bouton | Les boutons du haut… |
|---|---|
| **DEVICE** (au départ) | jouent les 8 **effets** (§ 7) |
| **MUTE** | coupent les voies |
| **SOLO** | isolent des voies |
| **RECORD ARM** | arrêtent, relancent ou effacent les **boucles** (§ 5.2) |

- **Appui court** : le mode reste. La page de potards ne change pas.
- **Double-clic** : le mode reste et sa page s'ouvre. Un nouveau double-clic ouvre la deuxième page, puis revient à la
  première.
- **Bouton tenu** : mode temporaire. Au relâchement, le mode précédent revient (et la page précédente, pour
  RECORD ARM). Exemple : restez en MUTE, tenez DEVICE, lancez un ROLL, relâchez : vous êtes de nouveau en
  MUTE.

| Double-clic sur… | 1re page | 2e page |
|---|---|---|
| **DEVICE** | FX | LFO |
| **MUTE** | SEND | CHAN |
| **SOLO** | FILT | EQ |
| **RECORD ARM** | LOOP | – |

**RECORD ARM tenu** montre la page LOOP le temps du geste.

Un effet tenu s'arrête quand on lâche **son** bouton, même si le mode a changé entre-temps.

### 3.2 Des potards sans saut de valeur

Un même potard sert à 8 pages : sa position ne correspond donc pas toujours à la valeur affichée. LiveDesk
ne fait **jamais sauter** une valeur, et n'a pas de zone morte : le réglage bouge dès que le potard bouge,
et le rejoint au fil du mouvement. Les deux arrivent en butée ensemble ; à partir de là, ils sont alignés.

Les faders suivent la même règle, après le chargement d'un patch ou le rappel d'un preset. Pour réaligner
un fader d'un coup, poussez-le en butée.

**Une exception : SPEED** (page LOOP). Ce potard n'agit qu'une fois arrivé à la valeur actuelle : une boucle remise à 1×
y reste donc tant que le potard n'a pas atteint 1×. En attendant, un trait blanc montre sa position sous la valeur, et
le bas de l'écran l'écrit (KNOB).

**SHIFT + potard** (tournez-le d'un cran) ramène le réglage à sa valeur par défaut.

### 3.3 Les LED

<p align="center"><img src="img/LiveDesk_fr_leds.svg" alt="Signification des couleurs des LED" width="760"></p>

Sous les potards, chaque rangée a sa couleur : rouge, ambre, vert. La LED est **faible** quand le réglage
est à sa valeur par défaut, **forte** dès qu'il a changé : on repère d'un regard ce qui a été touché. Elle est
éteinte si le potard ne sert à rien dans la page. Sur la page LFO, les couleurs regroupent plutôt les
colonnes : rouge et vert, un LFO sur deux.

## 4. Le chemin du signal

<p align="center"><img src="img/LiveDesk_fr_path.svg" alt="Chemin du signal, d'une entrée aux sorties" width="760"></p>

Quatre conséquences utiles en jouant :

- **La boucle est enregistrée brute**, juste après GAIN. Filtre, EQ, volume, panoramique, départs et LFO
  restent jouables sur une boucle déjà faite.
- **L'entrée est enregistrée même si la voie est coupée** : on prépare une boucle en silence, puis on ouvre
  la voie.
- **Les départs AUX sont pris avant le fader** (PRE). Fader baissé, la voie continue d'alimenter vos effets
  externes : on peut n'en faire entendre que la reverb. Le menu fait passer chaque AUX **après** le
  fader (POST) : il suit alors le volume et le panoramique. MUTE coupe les départs dans les deux cas.
- **Les effets n'agissent que sur MAIN**, et seulement sur les voies choisies (toutes au départ, § 7.4). Pendant un ROLL ou un FREEZE, les AUX continuent sans changement.

Chaque sortie passe ensuite par la page **MAST** (§ 6.8) : niveau, filtres et **limiteur**, réglé sur 7 V au départ. Le
limiteur retarde les quatre sorties de 1,3 ms, toutes de la même façon.

## 5. Les boucles

<p align="center"><img src="img/LiveDesk_fr_loop.svg" alt="Les états d'une boucle et les boutons qui les changent" width="760"></p>

### 5.1 Enregistrer et superposer

Le bouton du bas fait tout, dans tous les modes :

| La boucle est… | Un appui… |
|---|---|
| vide | commence l'enregistrement |
| en enregistrement | fixe la longueur et lance la lecture |
| en lecture | commence l'overdub (on ajoute une couche) |
| en overdub | revient en lecture |
| arrêtée | la relance depuis le début |

- **Effacer** : tenez le bouton **1 s**. Il clignote en rouge, puis la boucle disparaît.
- **Durée maximale** : 180 s. À la limite, l'enregistrement s'arrête et la lecture commence.
- **L'overdub** ajoute l'entrée à la boucle. **FDBK** (page LOOP) règle ce qui reste de l'ancien : 100 %, les
  couches s'ajoutent ; 80 %, les anciennes s'éloignent peu à peu ; 0 %, la nouvelle prise remplace l'ancienne.
  Une saturation douce évite les excès quand les couches s'accumulent.
- **Le bouton s'éteint un instant** à chaque début de boucle (si elle dure au moins 0,6 s) : on voit quand
  elle repart.

### 5.2 Arrêter et relancer (mode RECORD ARM)

En mode **RECORD ARM**, les boutons du haut arrêtent et relancent :

- **appui** : la boucle s'arrête tout de suite ;
- **appui court sur une boucle arrêtée** : elle repart de son début ;
- **bouton tenu 1 s** : elle est effacée.

Tenez RECORD ARM le temps d'un arrêt : au relâchement, vous retrouvez le mode et la page d'avant.

**Toutes les boucles à 1×** : tenez RECORD ARM et appuyez sur le bouton du bas **8**. Tant que RECORD ARM est tenu,
ce bouton est ambre si au moins une boucle n'est pas à 1×. Les boutons du bas 1 à 7 restent ceux des boucles.

### 5.3 Boucles calées sur l'horloge

Le menu *Loops start and end on* choisit sur quoi les boucles se calent :

| Choix | Début, fin et reprise |
|---|---|
| **Auto** (défaut) | à la mesure si CLOCK est branchée, libres sinon |
| **Free** | tout de suite, à l'appui |
| **Beat** | au prochain temps |
| **Bar** | à la prochaine mesure (4 temps) |

- Le bouton **clignote** pendant l'attente. Un nouvel appui annule la demande.
- **Quatre carrés en haut de l'écran** montrent les temps de la mesure ; le premier est jaune. Ils n'apparaissent que si
  les boucles se calent sur l'horloge.
- Quand une boucle attend la mesure, sa case affiche **le nombre de temps restants** (4, 3, 2, 1), sur les pages SEND,
  LOOP, EQ et CHAN.
- **Un appui un peu en retard est rattrapé** : jusqu'à 150 ms après le temps, il compte comme à l'heure. Le
  début qui manque est repris dans une courte mémoire de l'entrée.
- L'**arrêt**, l'**overdub** et l'**effacement** sont toujours immédiats.
- Si vous arrêtez une boucle pendant sa prise, elle garde les mesures (ou les temps) entières déjà jouées.
- À vitesse 1×, la boucle **suit l'horloge** et ne se décale pas, même après une heure. À une autre vitesse,
  elle court librement.
- Il n'y a **pas d'étirement temporel** : si vous changez nettement de tempo, une boucle déjà faite est
  coupée, ou suivie d'un silence jusqu'à sa reprise.

### 5.4 Un bouclage sans couture (SEAM)

Pour qu'un drone boucle sans trou ni clic, LiveDesk continue d'enregistrer un court instant après votre
appui, puis fond cette queue avec le début. **SEAM** (page CHAN) règle la durée du fondu, de 3 ms à 2 s.

- Son rythmé : gardez SEAM court (environ 20 ms, le défaut).
- Nappe ou drone : montez vers 1 ou 2 s.

Le fondu est calculé **à la fin de la prise** : réglez SEAM avant d'enregistrer. Il ne dépasse jamais la
moitié de la boucle.

## 6. Les pages de potards

**▲ ▼** passent d'une page à l'autre ; **SHIFT + bouton du bas 1 à 8** y va directement (la page 8
ne s'ouvre que comme cela). Sur les pages 1 à 4
et 7, une colonne = une voie, juste au-dessus de son fader.

| Page | Rangée 1 | Rangée 2 | Rangée 3 |
|---|---|---|---|
| **1 SEND** | AUX1 | AUX2 | AUX3 |
| **2 LOOP** | SPEED | FDBK | MIX |
| **3 EQ** | HIGH | MID | LOW |
| **4 CHAN** | GAIN | PAN | SEAM |
| **5 FX** | 1er réglage de chaque effet | 2e réglage de chaque effet | FADE, MIX |
| **6 LFO** | SPD, WAVE | DEST, DEP (1) | DEST, DEP (2) |
| **7 FILT** | CUT | RES | TYPE |
| **8 MAST** | LIM, DUCK, SRC, LFO, LCUT × 4 | MONO, –, DPTH, –, HCUT × 4 | TILT, –, REL, –, niveaux AUX1 à 3 et MAIN |

### 6.1 SEND : les départs AUX

<p align="center"><img src="img/LiveDesk_screen_send.png" alt="Page SEND" width="480"></p>

Le niveau envoyé par chaque voie vers AUX1, AUX2 et AUX3, de OFF à +3 dB. Le petit repère sous chaque barre
marque 0 dB. La valeur exacte du dernier potard tourné est écrite en bas de l'écran.

**Tout fermer d'un coup** : tenez **MUTE** et appuyez sur le bouton du bas **1**, **2** ou **3** : tous les départs
AUX1, AUX2 ou AUX3 passent à zéro. Tant que MUTE est tenu, un bouton ambre signale qu'au moins un de ces
départs est ouvert.

### 6.2 LOOP : vitesse, feedback, mélange

<p align="center"><img src="img/LiveDesk_screen_loop.png" alt="Page LOOP" width="480"></p>

| Potard | Action |
|---|---|
| **SPEED** (SPD à l'écran) | Vitesse de −2× à +2×. À gauche du centre, lecture à l'envers ; au centre, STOP. Crans à 0 et à 1× |
| **FDBK** | Ce qui reste de la boucle à chaque passage en overdub (§ 5.1) |
| **MIX** | À gauche (IN), l'entrée seule ; au centre (BOTH), entrée et boucle à plein niveau ; à droite (LOOP), la boucle seule |

La hauteur change avec la vitesse, comme sur une bande : 0,5× = une octave plus bas. **RECORD ARM tenu +
bouton du bas 8** ramène toutes les boucles à 1×.

Cette page affiche aussi la longueur de chaque boucle en secondes.

### 6.3 EQ : trois bandes par voie

<p align="center"><img src="img/LiveDesk_screen_eq.png" alt="Page EQ" width="480"></p>

| Potard | Bande |
|---|---|
| **HIGH** | aigus, au-dessus de 4 kHz environ |
| **MID** | médiums, autour de 1 kHz |
| **LOW** | graves, sous 200 Hz environ |

De **−24 à +9 dB**, neutre au centre. Chaque barre part du centre : vers la gauche, la bande est baissée ; vers la
droite, elle est montée. La valeur exacte du dernier potard tourné est écrite en bas de l'écran. L'EQ agit aussi
sur les départs AUX.

### 6.4 CHAN : gain, panoramique, fondu

<p align="center"><img src="img/LiveDesk_screen_chan.png" alt="Page CHAN" width="480"></p>

| Potard | Action |
|---|---|
| **GAIN** | Niveau d'entrée, jusqu'à +12 dB (0 dB au centre). Il est enregistré avec la boucle |
| **PAN** | Panoramique ; sur les voies stéréo, balance gauche / droite. La barre part du centre, vers le côté choisi |
| **SEAM** | Durée du fondu de bouclage, à régler avant d'enregistrer (§ 5.4) |

### 6.5 FX : les effets

<p align="center"><img src="img/LiveDesk_screen_fx.png" alt="Page FX" width="480"></p>

Les deux premières rangées règlent les 8 effets : la colonne 1 pour l'effet du bouton 1, et ainsi de suite
(détail au § 7.2). Un effet se règle pendant qu'on l'entend ou à l'avance.

La troisième rangée est commune :

| Colonne | Réglage |
|---|---|
| 1 **FADE** | Durée d'entrée et de sortie des effets, de 5 ms à 10 s |
| 2 **MIX** | Dosage entre le mix d'origine et le mix traité (100 % par défaut) |

### 6.6 LFO : quatre modulations

<p align="center"><img src="img/LiveDesk_screen_lfo.png" alt="Page LFO" width="480"></p>

Chaque LFO occupe **deux colonnes** : 1-2 pour le LFO 1, 3-4 pour le LFO 2, etc.

| | Colonne de gauche | Colonne de droite |
|---|---|---|
| Rangée 1 | **SPD** : vitesse | **WAVE** : forme |
| Rangée 2 | **DEST** : 1re destination | **DEP** : sa profondeur |
| Rangée 3 | **DEST** : 2e destination | **DEP** : sa profondeur |

- **SPD** : dans la moitié gauche, la vitesse suit le tempo, d'un cycle en 16 mesures à un cycle par double
  croche. Dans la moitié droite, elle est libre, de 0,01 à 10 Hz.
- **WAVE** : **SIN** (sinus), **TRI** (triangle), **RND** (une valeur au hasard par cycle), **SRND** (hasard
  lissé, qui glisse d'une valeur à l'autre).
- **DEST** : OFF, ou l'un de ces réglages de n'importe quelle voie : VOL, PAN, LOW, MID, HIGH, AUX1, AUX2,
  AUX3, CUT. La nouvelle destination s'applique un court instant après l'arrêt du potard, pour ne pas moduler
  toutes celles qu'on traverse.
- **DEP** : de −100 à +100 %, zéro au centre. À 100 %, le LFO couvre la moitié de la course du réglage, de
  chaque côté. Sur VOL et les AUX, il agit en proportion : un fader ou un départ fermé reste fermé.

Les LFO ne sont jamais relancés : ils tournent en continu, pour des mouvements qui ne se répètent pas à
l'identique.

**Voir l'action d'un LFO** : chaque LFO a sa couleur (**1 cyan, 2 rose, 3 violet, 4 vert-jaune**). Sur les autres
pages, un réglage modulé prend cette couleur et sa barre bouge ; un trait ambre marque la position du
potard. Un réglage visé par plusieurs LFO est blanc. Pour un volume, un trait de couleur bouge le long du
fader.

### 6.7 FILT : un filtre par voie

<p align="center"><img src="img/LiveDesk_screen_filt.png" alt="Page FILT" width="480"></p>

| Potard | Action |
|---|---|
| **CUT** | Fréquence de coupure, de 20 Hz à 20 kHz |
| **RES** | Résonance : accent à la coupure, sans auto-oscillation |
| **TYPE** | **LP24** (passe-bas 24 dB/octave), **LP12** (passe-bas 12 dB), **HP12** (passe-haut 12 dB) |

L'écran dessine la courbe de chaque filtre. Elle bouge si un LFO module CUT, et devient grise quand le
filtre est ouvert (il ne change alors rien au son) ou la voie coupée.

> En **HP12**, « ouvert » veut dire CUT à fond **à gauche**. Si vous passez de LP24 à HP12 avec CUT resté à
> droite, la voie devient presque muette : tournez CUT vers la gauche d'abord.

Le filtre est placé **après la boucle**, pour balayer un son déjà enregistré. L'option de menu *Filters
before the loops (recorded)* le place avant : son mouvement est alors enregistré dans la boucle.

### 6.8 MAST : les quatre sorties

<p align="center"><img src="img/LiveDesk_screen_mast.png" alt="Page MAST" width="480"></p>

Cette page prépare le module pour la salle et la sono. On la règle avant de jouer ; c'est pourquoi **▲ ▼ la sautent** :
seul **SHIFT + bouton du bas 8** l'ouvre.

**Les sorties**, une par colonne : 5 = AUX1, 6 = AUX2, 7 = AUX3, 8 = MAIN.

| Potard | Action |
|---|---|
| **LCUT** (coupe-bas) | Enlève ce qui est sous la fréquence choisie, de 20 Hz à 1 kHz. À fond à gauche : OFF. Pente de 24 dB/octave sur MAIN, 12 sur les AUX |
| **HCUT** (coupe-haut) | Enlève ce qui est au-dessus, de 500 Hz à 20 kHz (12 dB/octave). À fond à droite : OFF |
| **AUX1, AUX2, AUX3, MAIN** | Niveau de la sortie, jusqu'à +3 dB |

**Pour l'ensemble** :

| Potard | Action |
|---|---|
| **LIM** | Plafond du limiteur des quatre sorties, de 1 à 7 V. Au-dessus, le volume baisse tout seul, sans distordre |
| **MONO** | Met en mono les graves de MAIN sous la fréquence choisie, de 40 à 200 Hz. À gauche : OFF |
| **TILT** | Couleur de MAIN : à gauche plus sombre, à droite plus claire (±6 dB) |
| **LFO** | Dose les quatre LFO à la fois, de 0 à 100 % |

**DUCK** : une voie creuse le volume de toutes les autres, par exemple un kick sous des nappes.

| Potard | Action |
|---|---|
| **DUCK** | ON ou OFF. Sur OFF, rien n'est calculé |
| **SRC** | La voie qui commande, de 1 à 8 |
| **DPTH** | Quantité : à 100 %, les autres voies s'effacent |
| **REL** | Temps de retour, de 30 ms à 2 s |

La source agit même **fader fermé** (on n'entend alors que le creux), mais plus si elle est coupée par MUTE. Les départs
AUX des autres voies sont creusés aussi.

En haut de l'écran : les dB retirés par le limiteur, l'action de DUCK, et le niveau de chaque sortie avec le plafond (trait
clair). Une sortie limitée passe au rouge, et la barre rouge à sa droite montre combien.

Quelques réglages de départ :

| But | Réglage |
|---|---|
| Protéger de grosses enceintes des infrabasses | **LCUT** de MAIN vers 30 Hz |
| Des graves solides sur une grande sono | **MONO** vers 120 Hz |
| Une reverb claire, sans basses brouillonnes | **LCUT** de son AUX vers 200 Hz, **HCUT** vers 7 kHz |
| Se protéger d'une erreur de volume | **LIM** vers 5 V |

> Le limiteur agit sur chaque sortie, **avant** votre mixeur externe : il ne protège ni de l'addition des quatre sorties, ni
> d'un effet externe qui s'emballe. Gardez un limiteur en bout de chaîne, sur la sono.

## 7. Jouer les effets

### 7.1 Tenir, verrouiller, caler

En mode **DEVICE**, les 8 boutons du haut jouent les 8 effets, sur toutes les voies ou sur celles que vous
choisissez (§ 7.4).

- **Tenir** : l'effet dure tant que le bouton est enfoncé. On peut en tenir plusieurs.
- **LATCH** (SHIFT + DEVICE) : chaque bouton devient un interrupteur. Les effets tenus à cet instant restent
  en place, mains libres. Éteindre LATCH les relâche tous.
- **QUANT** (SHIFT + RECORD ARM) : le départ de **ROLL**, **TAPE** et **GATE** attend la prochaine double croche. Le
  relâchement reste immédiat.
- **FADE** (page FX) : à 5 ms, les effets claquent net. À plusieurs secondes, ils s'installent et s'en vont
  lentement : idéal sur des drones. Le filtre, par exemple, se balaie alors tout seul.

LATCH et QUANT sont rappelés dans l'en-tête de l'écran (LTCH, QNT), et sur les LED de DEVICE et RECORD ARM
tant que SHIFT est tenu.

### 7.2 Les huit effets

Les effets s'enchaînent dans l'ordre des boutons, de 1 à 8.

| Bouton | Effet | Rangée 1 | Rangée 2 |
|---|---|---|---|
| **1** | **ROLL** : répète le dernier fragment joué | **LEN** : longueur, de 1/64 à 1 mesure | **PTCH** : hauteur ajoutée à chaque répétition, ±4 demi-tons |
| **2** | **TAPE** : ralentit, arrête ou inverse le son, comme une bande | **TIME** : durée du glissement, de 50 ms à 10 s | **SPD** : vitesse visée. Au centre, arrêt ; à gauche, à l'envers ; à droite, jusqu'à la demi-vitesse |
| **3** | **GATE** : hache le son en rythme | **DIV** : durée d'un cycle, de 4 mesures à 1/32 | **SHAP** : de l'ondulation douce à la coupure franche |
| **4** | **DRIV** : saturation, à volume à peu près constant | **DRIV** : quantité | **TONE** : adoucit les aigus |
| **5** | **CRSH** : dégradation numérique | **RATE** : baisse la fréquence d'échantillonnage | **BITS** : baisse la résolution, de 16 à 2 bits |
| **6** | **FILT** : filtre sur tout le mix | **FREQ** : à gauche, passe-bas ; à droite, passe-haut ; au centre, neutre | **RESO** : résonance |
| **7** | **DLAY** : écho qui alterne gauche et droite | **TIME** : temps entre deux échos, de 1/32 à 1 mesure | **FDBK** : nombre de répétitions |
| **8** | **EQ** : graves et aigus du mix | **LOW** : ±15 dB | **HIGH** : ±15 dB |

- Au relâchement du DLAY, les échos s'éteignent naturellement. Avec FDBK à 100 %, ils ne s'éteignent
  plus : baissez FDBK pour les arrêter.
- Une durée de ROLL ou de DLAY qui dépasse 4 s (1 mesure sous 60 BPM) est divisée par deux, pour rester en
  rythme.
- L'effet EQ coupe les graves dès le premier appui avec ses réglages par défaut : pratique pour une transition.

### 7.3 FREEZE

**► tenue** : le mix se fige en une **nappe continue**, tirée des deux dernières secondes. Elle dure aussi longtemps que
vous tenez le bouton, sans répétition régulière. FREEZE est placé avant
les huit effets : on peut donc filtrer, hacher ou saturer la nappe. FADE règle aussi son entrée et sa sortie.

FREEZE sert à tenir un accord pendant qu'on prépare la suite : coupez des voies, changez de preset, relancez
des boucles, puis relâchez.

### 7.4 Choisir les voies qui passent dans les effets

**SHIFT + bouton du haut 1 à 8** met la voie dans les effets ou l'en sort, quel que soit le mode. Une voie hors des
effets rejoint le mix juste après eux : elle reste intacte pendant qu'un effet ou un FREEZE transforme les autres.

<p align="center"><img src="img/LiveDesk_screen_tracks.png" alt="Voies envoyées dans les effets, SHIFT tenu" width="480"></p>

- Tant que **SHIFT** est tenu, les LED du haut montrent le choix : verte = dans les effets, éteinte = hors des effets.
  L'écran le montre aussi, en vert, après un court instant.
- La page **FX** l'affiche en permanence, sous les 8 effets.
- Le choix vaut pour les 8 effets et FREEZE à la fois. Il est enregistré dans les presets de la console.

### 7.5 Quelques idées

| Idée | Comment |
|---|---|
| **Transition fondue** | FADE vers 4 s, tenez **►**, rappelez un autre preset, relâchez : la nappe se fond dans le nouveau mix |
| **Vague de filtre** | FADE vers 5 s, effet **FILT** avec FREQ à gauche ; tenez, relâchez : la vague se fait seule |
| **Drone qui respire** | LFO en SRND lent sur **CUT** d'une voie, un autre en SIN sur son **PAN** |
| **Couche d'octave** | la même boucle sur deux voies, la seconde à **SPEED** 0,5× |
| **Reverb seule** | montez un départ AUX, baissez le fader : seul l'effet externe s'entend |
| **Kick intact** | sortez la voie du kick des effets, puis tenez **►** ou **FILT** : les nappes changent, le kick continue |
| **Roulement** | QUANT, **ROLL** en 1/8, puis LEN vers 1/32 sans lâcher |

## 8. Les presets

LiveDesk a deux sortes de presets : ceux de la **console entière** et ceux d'**une page**.

### 8.1 Les presets de la console

LiveDesk garde **8 presets** de console. Un preset contient toute la console : les 24 potards de chaque page, les faders, les
mutes, les voies envoyées dans les effets, LATCH, QUANT, et trois options du menu (place des AUX et des filtres, calage des boucles).

| Geste | Action |
|---|---|
| **▲ tenue + bouton du haut** | **Enregistre** le preset 1 à 8. Case vide : tout de suite. Case pleine : tenez le bouton **1 s** pour la remplacer |
| **▼ tenue + bouton du haut** | **Rappelle** le preset |

<p align="center"><img src="img/LiveDesk_screen_save.png" alt="Écran d'enregistrement des presets" width="380"> <img src="img/LiveDesk_screen_recall.png" alt="Écran de rappel des presets" width="380"></p>

Le geste marche tout de suite. Si vous tenez la flèche plus de 0,6 s, l'écran et les LED montrent les cases :

- avec **▲** : LED rouge fort = case pleine, rouge faible = vide ;
- avec **▼** : LED verte = case pleine, ambre = dernier preset utilisé, éteinte = vide.

À l'écran, le dernier preset utilisé est ambre dans les deux cas.

Au rappel d'un preset :

- les **boucles ne changent pas** : elles continuent de tourner avec les nouveaux réglages ;
- les solos et les effets verrouillés s'éteignent ;
- la page et le mode affichés restent les mêmes ;
- potards et faders rattrapent leur nouvelle valeur sans saut.

Pour **renoncer** à remplacer un preset, relâchez ▲ avant la fin de la seconde.

### 8.2 Les presets de page

Chaque page de potards a aussi **8 presets à elle** : par exemple 8 réglages d'EQ ou 8 jeux de LFO, à rappeler sans
toucher au reste. Le geste est le même, avec les boutons **du bas** :

| Geste | Action |
|---|---|
| **▲ tenue + bouton du bas** | **Enregistre** les 24 potards de la page affichée. Case pleine : tenez le bouton **1 s** |
| **▼ tenue + bouton du bas** | **Rappelle** ce preset, sur cette page seulement |

- L'écran montre deux rangées de cases : **ALL** pour la console (boutons du haut), et le nom de la page pour ses
  presets (boutons du bas). Les LED du bas suivent les mêmes couleurs que celles du haut.
- Le dernier preset de page utilisé est écrit en haut de l'écran, après le nom de la page : « 3 EQ P2 ».
- Faders, mutes et solos ne changent pas.
- **Page MAST** : ses presets sont vos réglages **par salle**. Les presets de la console n'y touchent pas : aucun saut de
  volume en plein set. À l'inverse, **DUCK** et la dose des **LFO** suivent la musique : ils sont dans les presets de la
  console, pas dans ceux de cette page.
- Rappeler un preset de console n'efface pas les presets de page.

### 8.3 Dans un fichier

Le menu du module enregistre tous les presets, console et pages, dans un fichier `.livedesk`, pour les reprendre dans
un autre patch.

## 9. Tous les gestes

<p align="center"><img src="img/LiveDesk_fr_gestures.svg" alt="Les gestes avec un bouton maintenu" width="760"></p>

| Geste | Action |
|---|---|
| **SHIFT** (◄) **+ bouton du bas 1 à 8** | Page de potards directe |
| **RECORD ARM tenu + bouton du bas 8** | Toutes les boucles à 1× |
| **SHIFT + potard** | Réglage à sa valeur par défaut |
| **SHIFT + DEVICE** | LATCH des effets |
| **SHIFT + MUTE** / **SHIFT + SOLO** | Enlève tous les mutes / tous les solos |
| **SHIFT + RECORD ARM** | QUANT des effets |
| **SHIFT + ►** | TAP tempo |
| **MUTE tenu + bouton du bas 1, 2, 3** | Tous les départs AUX1, AUX2 ou AUX3 à zéro |
| **SHIFT + bouton du haut** | Voie dans les effets, ou hors des effets |
| **▲ tenue + bouton du haut** | Enregistre un preset de la console |
| **▼ tenue + bouton du haut** | Rappelle un preset de la console |
| **▲ tenue + bouton du bas** | Enregistre un preset de la page |
| **▼ tenue + bouton du bas** | Rappelle un preset de la page |
| **Mode tenu + bouton du haut** | Mode temporaire |
| **Double-clic sur un bouton de mode** | Ouvre la page de ce mode, puis la deuxième (§ 3.1) |
| **Bouton de boucle tenu 1 s** | Efface la boucle |

## 10. L'écran

<p align="center"><img src="img/LiveDesk_fr_screen_zones.svg" alt="Les zones de l'écran" width="760"></p>

- **En-tête** : la page (et son dernier preset), le mode des boutons du haut (BTN:FX, BTN:MUTE…), les temps de
  la mesure (§ 5.3), puis SHIFT, LTCH, QNT et FREEZE quand
  ils sont actifs. La ligne juste dessous est le niveau de MAIN.
- **Les 8 voies** : leur numéro, **M** ou **S** (mute, solo), l'état de la boucle, sa position, le vumètre et le fader.
- **Les 24 potards** de la page.
- **Pied** : le dernier réglage touché avec sa valeur, un message, ou les effets actifs. À droite, le dernier
  preset (P1 à P8) et le tempo, précédé de **CLK** s'il vient de l'entrée CLOCK. **NO MIDI** : rien n'a encore
  été reçu du contrôleur.

| Symbole | Boucle |
|---|---|
| **Rond rouge** | en enregistrement ; la barre montre la part de la durée maximale déjà utilisée |
| **Triangle vert** | en lecture ; la barre avance (ou recule, à l'envers) |
| **Rond jaune** | en overdub |
| **Carré gris** | arrêtée |
| rien | vide |

Un symbole qui clignote attend son temps ou sa mesure. Sur la page LOOP, la longueur en secondes prend sa place, dans
la même couleur.

**Vumètres** : vert jusqu'à 5 V, ambre au-dessus, rouge au-delà de 7 V. Celui de MAIN passe aussi au
rouge quand son limiteur travaille : si cela arrive souvent, baissez les faders ou le niveau **MAIN** (page MAST).

## 11. Tempo et horloge

Un seul tempo sert aux boucles, aux LFO et aux effets.

- **Avec CLOCK** : le module suit l'horloge. Indiquez ce que vaut une impulsion dans le menu *CLOCK input* :
  1/16, 1/8, 1/4 ou 24 PPQN. **1/16** suit le plus vite les changements de tempo ; si votre horloge a du swing, préférez
  **1/4**. Vérifiez que le tempo affiché est bien celui de votre horloge. Si l'horloge s'arrête, le dernier tempo continue ; quand elle repart, sa première
  impulsion est le temps 1.
- **Sans CLOCK** : tapez le tempo avec **SHIFT + ►**, au moins deux fois, entre 30 et 300 BPM.
- **Une mesure** compte toujours 4 temps.
- **RESET** fait de l'instant présent le temps 1 d'une mesure, et ramène les boucles calées à leur début.

Si les boucles commencent au mauvais endroit de la mesure, il manque le RESET : reliez celui de votre
séquenceur.

## 12. Menu du module (clic droit)

| Option | Rôle |
|---|---|
| *Recall preset*, *Save to preset* | Les 8 presets de la console, à la souris |
| *Recall preset of page X*, *Save to preset of page X* | Les 8 presets de la page affichée |
| *Channels in the effects* | Voies qui passent dans les effets (§ 7.4) |
| *Save all the presets to a file…*, *Load presets from a file…* | Fichier `.livedesk`. Le chargement remplace tous les presets. Un fichier plus ancien, sans presets de page, laisse ceux-ci en place |
| *Loops start and end on* | Calage des boucles : *Auto*, *Free*, *Beat*, *Bar* (§ 5.3) |
| *Filters before the loops (recorded)* | Place des filtres (§ 6.7) |
| *CLOCK input* | Valeur d'une impulsion (§ 11) |
| *AUX sends* | *AUX n after the fader (post)*, pour chacun des trois (§ 4) |
| *Longest loop: n s* | Information : durée maximale d'une boucle |
| *MIDI monitor on the screen* | Affiche les messages reçus du contrôleur, à la place de la console |
| *Resync controller (template and LEDs)* | Remet le contrôleur sur le bon template et renvoie toutes ses LED |
| *Controller MIDI input*, *Controller MIDI output (LEDs)* | Choix du contrôleur, s'il n'a pas été trouvé tout seul |

## 13. Ce qui est enregistré

| Avec le patch | Perdu à la fermeture |
|---|---|
| Tous les réglages, faders et mutes | **Le contenu des boucles** |
| Les presets de la console et des pages | Les solos |
| Page, mode, tempo, options du menu | Les effets en cours |

Pour garder une boucle, enregistrez-la avec un module d'enregistrement avant de fermer Rack.

## 14. En cas de problème

| Problème | À vérifier |
|---|---|
| **NO MIDI** à l'écran | Le contrôleur est-il choisi dans *Controller MIDI input* ? Un autre logiciel l'utilise-t-il déjà ? |
| Les potards agissent, mais les LED restent éteintes | *Controller MIDI output (LEDs)*, puis *Resync controller* |
| Un potard n'a pas d'effet | *MIDI monitor on the screen* : un message en rouge est inconnu du module, le contrôleur n'est pas sur le bon template. Choisissez *Resync controller* |
| Une voie est muette | Un **M**, ou un **S** sur une autre voie ? Fader fermé ? MIX sur LOOP avec une boucle vide ? Filtre HP12 avec CUT à droite ? |
| La boucle ne démarre pas à l'appui | Elle attend la mesure : choisissez *Beat* ou *Free* (§ 5.3) |
| La boucle « claque » ou creuse à chaque tour | Allongez SEAM **avant** d'enregistrer (§ 5.4) |
| Les échos ne s'arrêtent pas | FDBK de l'effet DLAY à 100 % : baissez-le |

L'écran de contrôle MIDI :

<p align="center"><img src="img/LiveDesk_screen_monitor.png" alt="Moniteur MIDI" width="380"></p>

## Annexe : 4ms MetaModule

LiveDesk fonctionne de la même façon sur le MetaModule : mêmes gestes, mêmes pages, même écran. Les captures
d'écran de ce guide viennent d'ailleurs de son simulateur.

### Brancher le module

LiveDesk est fait pour un MetaModule avec son **expandeur audio** :

| MetaModule | LiveDesk |
|---|---|
| 6 entrées audio + 6 de l'expandeur | les 12 entrées : voies 1 à 4 en stéréo, 5 à 8 en mono |
| Gate In 1 | CLOCK |
| Gate In 2 | RESET |
| 8 sorties audio | MAIN L / R, AUX1, AUX2 et AUX3 L / R |
| Sorties de l'expandeur | libres |

Ces liaisons se font dans le patch, comme pour tout module : c'est la répartition conseillée. Sans expandeur,
le module fonctionne avec 6 entrées.

### Brancher le contrôleur

Le contrôleur se branche **directement sur le port USB** du MetaModule, sans interface MIDI. Il n'est pas choisi
automatiquement : dans le menu du module, réglez *Controller MIDI input* et *Controller MIDI output (LEDs)*
(*All ports* convient en entrée), puis *Resync controller* si les LED restent éteintes.

### Mémoire et longueur des boucles

Huit boucles de 180 s occupent environ 210 Mo, soit plus de 80 % de la mémoire du MetaModule avec LiveDesk seul. Si la mémoire manque, parce que d'autres modules du patch en
utilisent beaucoup, la durée maximale est **réduite automatiquement** : lisez-la dans le menu, *Longest loop*.

### Processeur

Un module tourne sur un seul des deux cœurs du MetaModule. Mesuré sur le MetaModule, LiveDesk
seul dans le patch demande **65 % au plus**, avec les 8 boucles, tous les filtres et tous les LFO en marche. Cette
mesure date d'avant la page MAST, qui en ajoute un peu.
Pour alléger :

- laissez à 0 dB les bandes d'EQ inutiles : elles ne sont pas calculées ;
- laissez ouverts les filtres inutiles (CUT à fond à droite en LP24 et LP12) : même chose ;
- page MAST, laissez sur OFF ce qui ne sert pas (LCUT, HCUT, MONO, DUCK) : rien n'est calculé ;
- évitez de cumuler beaucoup d'effets verrouillés.

### Presets et fichiers

- Les presets sont dans le patch : après en avoir enregistré un au contrôleur, **enregistrez aussi le patch** sur
  le MetaModule, sinon il est perdu à l'extinction.
- Les fichiers `.livedesk` s'ouvrent avec le navigateur du MetaModule (carte SD `sdc:/` par défaut, clé USB
  possible). Ils s'échangent avec VCV Rack : on prépare ses presets sur l'ordinateur, on les joue sur scène.
