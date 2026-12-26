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
- **8 boucles** indépendantes, de 120 s au plus : overdub, vitesse de −2× à +2×, bouclage en fondu ;
- des boucles **calées sur l'horloge**, qui rattrapent un appui un peu en retard ;
- 3 départs **AUX** stéréo, avant ou après le fader ;
- 8 effets à tenir ou à verrouiller : ROLL, TAPE, GATE, DRIVE, CRUSH, FILTER, DELAY, EQ, plus **FREEZE** ;
- 4 **LFO** à deux destinations chacun, dont on voit l'action à l'écran ;
- 8 **presets** qui rappellent toute la console d'un geste.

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
| **24 potards** | La page affichée : 7 pages (§ 6) |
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
| **RECORD ARM** | arrêtent, relancent ou effacent les **boucles** (§ 5.2). La page LOOP s'ouvre en même temps |

- **Appui court** : le mode reste.
- **Bouton tenu** : mode temporaire. Au relâchement, le mode précédent revient (et la page précédente, pour
  RECORD ARM). Exemple : restez en MUTE, tenez DEVICE, lancez un ROLL, relâchez : vous êtes de nouveau en
  MUTE.

Un effet tenu s'arrête quand on lâche **son** bouton, même si le mode a changé entre-temps.

### 3.2 Des potards sans saut de valeur

Un même potard sert à 7 pages : sa position ne correspond donc pas toujours à la valeur affichée. LiveDesk
ne fait **jamais sauter** une valeur, et n'a pas de zone morte : le réglage bouge dès que le potard bouge,
et le rejoint au fil du mouvement. Les deux arrivent en butée ensemble ; à partir de là, ils sont alignés.

Les faders suivent la même règle, après le chargement d'un patch ou le rappel d'un preset. Pour réaligner
un fader d'un coup, poussez-le en butée.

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
- **Les effets n'agissent que sur MAIN.** Pendant un ROLL ou un FREEZE, les AUX continuent sans changement.

Chaque sortie a un **limiteur doux**, transparent jusqu'à 7 V.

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
- **Durée maximale** : 120 s. À la limite, l'enregistrement s'arrête et la lecture commence.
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

### 5.3 Boucles calées sur l'horloge

Le menu *Loops start and end on* choisit sur quoi les boucles se calent :

| Choix | Début, fin et reprise |
|---|---|
| **Auto** (défaut) | à la mesure si CLOCK est branchée, libres sinon |
| **Free** | tout de suite, à l'appui |
| **Beat** | au prochain temps |
| **Bar** | à la prochaine mesure (4 temps) |

- Le bouton **clignote** pendant l'attente. Un nouvel appui annule la demande.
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

**▲ ▼** passent d'une page à l'autre ; **SHIFT + bouton du bas 1 à 7** y va directement. Sur les pages 1 à 4
et 7, une colonne = une voie, juste au-dessus de son fader.

| Page | Rangée 1 | Rangée 2 | Rangée 3 |
|---|---|---|---|
| **1 SEND** | AUX1 | AUX2 | AUX3 |
| **2 LOOP** | SPEED | FDBK | MIX |
| **3 EQ** | HIGH | MID | LOW |
| **4 CHAN** | GAIN | PAN | SEAM |
| **5 FX** | 1er réglage de chaque effet | 2e réglage de chaque effet | FADE, MIX, –, –, AUX1, AUX2, AUX3, MAST |
| **6 LFO** | SPD, WAVE | DEST, DEP (1) | DEST, DEP (2) |
| **7 FILT** | CUT | RES | TYPE |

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

La hauteur change avec la vitesse, comme sur une bande : 0,5× = une octave plus bas. **SHIFT + bouton du
bas 8** ramène toutes les boucles à 1×.

Cette page affiche aussi la longueur de chaque boucle en secondes.

### 6.3 EQ : trois bandes par voie

<p align="center"><img src="img/LiveDesk_screen_eq.png" alt="Page EQ" width="480"></p>

| Potard | Bande |
|---|---|
| **HIGH** | aigus, au-dessus de 4 kHz environ |
| **MID** | médiums, autour de 1 kHz |
| **LOW** | graves, sous 200 Hz environ |

De **−24 à +9 dB**, neutre au centre. L'EQ agit aussi sur les départs AUX.

### 6.4 CHAN : gain, panoramique, fondu

<p align="center"><img src="img/LiveDesk_screen_chan.png" alt="Page CHAN" width="480"></p>

| Potard | Action |
|---|---|
| **GAIN** | Niveau d'entrée, jusqu'à +12 dB (0 dB au centre). Il est enregistré avec la boucle |
| **PAN** | Panoramique ; sur les voies stéréo, balance gauche / droite |
| **SEAM** | Durée du fondu de bouclage, à régler avant d'enregistrer (§ 5.4) |

### 6.5 FX : les effets et les niveaux de sortie

<p align="center"><img src="img/LiveDesk_screen_fx.png" alt="Page FX" width="480"></p>

Les deux premières rangées règlent les 8 effets : la colonne 1 pour l'effet du bouton 1, et ainsi de suite
(détail au § 7.2). Un effet se règle pendant qu'on l'entend ou à l'avance.

La troisième rangée est commune :

| Colonne | Réglage |
|---|---|
| 1 **FADE** | Durée d'entrée et de sortie des effets, de 5 ms à 10 s |
| 2 **MIX** | Dosage entre le mix d'origine et le mix traité (100 % par défaut) |
| 5, 6, 7 **AUX1, AUX2, AUX3** | Niveau des sorties AUX |
| 8 **MAST** | Niveau de la sortie MAIN |

Les quatre niveaux vont jusqu'à +3 dB.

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

## 7. Jouer les effets

### 7.1 Tenir, verrouiller, caler

En mode **DEVICE**, les 8 boutons du haut jouent les 8 effets, sur le mix entier.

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

**► tenue** : le mix se fige en une **nappe continue**, tirée des deux dernières secondes. FREEZE est placé avant
les huit effets : on peut donc filtrer, hacher ou saturer la nappe. FADE règle aussi son entrée et sa sortie.

FREEZE sert à tenir un accord pendant qu'on prépare la suite : coupez des voies, changez de preset, relancez
des boucles, puis relâchez.

### 7.4 Quelques idées

| Idée | Comment |
|---|---|
| **Transition fondue** | FADE vers 4 s, tenez **►**, rappelez un autre preset, relâchez : la nappe se fond dans le nouveau mix |
| **Vague de filtre** | FADE vers 5 s, effet **FILT** avec FREQ à gauche ; tenez, relâchez : la vague se fait seule |
| **Drone qui respire** | LFO en SRND lent sur **CUT** d'une voie, un autre en SIN sur son **PAN** |
| **Couche d'octave** | la même boucle sur deux voies, la seconde à **SPEED** 0,5× |
| **Reverb seule** | montez un départ AUX, baissez le fader : seul l'effet externe s'entend |
| **Roulement** | QUANT, **ROLL** en 1/8, puis LEN vers 1/32 sans lâcher |

## 8. Les presets

LiveDesk garde **8 presets**. Un preset contient toute la console : les 24 potards de chaque page, les faders, les
mutes, LATCH, QUANT, et trois options du menu (place des AUX et des filtres, calage des boucles).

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

Le menu du module enregistre les 8 presets dans un fichier `.livedesk`, pour les reprendre dans un autre
patch.

## 9. Tous les gestes

<p align="center"><img src="img/LiveDesk_fr_gestures.svg" alt="Les gestes avec un bouton maintenu" width="760"></p>

| Geste | Action |
|---|---|
| **SHIFT** (◄) **+ bouton du bas 1 à 7** | Page de potards directe |
| **SHIFT + bouton du bas 8** | Toutes les boucles à 1× |
| **SHIFT + potard** | Réglage à sa valeur par défaut |
| **SHIFT + DEVICE** | LATCH des effets |
| **SHIFT + MUTE** / **SHIFT + SOLO** | Enlève tous les mutes / tous les solos |
| **SHIFT + RECORD ARM** | QUANT des effets |
| **SHIFT + ►** | TAP tempo |
| **MUTE tenu + bouton du bas 1, 2, 3** | Tous les départs AUX1, AUX2 ou AUX3 à zéro |
| **▲ tenue + bouton du haut** | Enregistre un preset |
| **▼ tenue + bouton du haut** | Rappelle un preset |
| **Mode tenu + bouton du haut** | Mode temporaire |
| **Bouton de boucle tenu 1 s** | Efface la boucle |

## 10. L'écran

<p align="center"><img src="img/LiveDesk_fr_screen_zones.svg" alt="Les zones de l'écran" width="760"></p>

- **En-tête** : la page, le mode des boutons du haut (BTN:FX, BTN:MUTE…), puis SHIFT, LTCH, QNT et FREEZE quand
  ils sont actifs. La ligne juste dessous est le niveau de MAIN.
- **Les 8 voies** : leur numéro, **M** ou **S** (mute, solo), l'état de la boucle, sa position, le vumètre et le fader.
- **Les 24 potards** de la page.
- **Pied** : le dernier réglage touché avec sa valeur, un message, ou les effets actifs. À droite, le dernier
  preset (P1 à P8) et le tempo, précédé de **CLK** s'il vient de l'entrée CLOCK. **NO MIDI** : rien n'a encore
  été reçu du contrôleur.

| État affiché | Boucle |
|---|---|
| **REC** | en enregistrement ; la barre montre la part de la durée maximale déjà utilisée |
| **PLY** | en lecture ; la barre avance (ou recule, à l'envers) |
| **DUB** | en overdub |
| **STP** | arrêtée |
| rien | vide |

Un état qui clignote attend son temps ou sa mesure.

**Vumètres** : vert jusqu'à 5 V, ambre au-dessus, rouge au-delà de 7 V. Si celui de MAIN est souvent rouge, le
limiteur travaille : baissez **MAST** (page FX) ou les faders.

## 11. Tempo et horloge

Un seul tempo sert aux boucles, aux LFO et aux effets.

- **Avec CLOCK** : le module suit l'horloge. Indiquez ce que vaut une impulsion dans le menu *CLOCK input* :
  1/16, 1/8, 1/4 ou 24 PPQN. Si l'horloge s'arrête, le dernier tempo continue ; quand elle repart, sa première
  impulsion est le temps 1.
- **Sans CLOCK** : tapez le tempo avec **SHIFT + ►**, au moins deux fois, entre 30 et 300 BPM.
- **RESET** fait de l'instant présent le temps 1 d'une mesure, et ramène les boucles calées à leur début.

Si les boucles commencent au mauvais endroit de la mesure, il manque le RESET : reliez celui de votre
séquenceur.

## 12. Menu du module (clic droit)

| Option | Rôle |
|---|---|
| *Recall preset*, *Save to preset* | Les 8 presets, à la souris |
| *Save the 8 presets to a file…*, *Load 8 presets from a file…* | Fichier `.livedesk`. Le chargement remplace les 8 presets |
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
| Les 8 presets | Les solos |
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

Huit boucles de 120 s occupent environ 138 Mo. Si la mémoire manque, parce que d'autres modules du patch en
utilisent beaucoup, la durée maximale est **réduite automatiquement** : lisez-la dans le menu, *Longest loop*.

### Processeur

Un module tourne sur un seul des deux cœurs du MetaModule. D'après des mesures faites sur ordinateur,
LiveDesk devrait demander **environ 30 % en usage normal**, et un peu plus de 50 % avec tout en marche à la
fois. Ce sont des **estimations**, pas encore des mesures sur le MetaModule. Pour alléger :

- laissez à 0 dB les bandes d'EQ inutiles : elles ne sont pas calculées ;
- laissez ouverts les filtres inutiles (CUT à fond à droite en LP24 et LP12) : même chose ;
- évitez de cumuler beaucoup d'effets verrouillés.

### Presets et fichiers

- Les presets sont dans le patch : après en avoir enregistré un au contrôleur, **enregistrez aussi le patch** sur
  le MetaModule, sinon il est perdu à l'extinction.
- Les fichiers `.livedesk` s'ouvrent avec le navigateur du MetaModule (carte SD `sdc:/` par défaut, clé USB
  possible). Ils s'échangent avec VCV Rack : on prépare ses presets sur l'ordinateur, on les joue sur scène.
