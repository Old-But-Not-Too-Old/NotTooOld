# HOLDFX — Guide utilisateur

**Module : HoldFX** · 24 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo

<p align="center"><img src="img/HoldFX_panel.png" alt="Façade de HoldFX dans VCV Rack" width="432"></p>

HoldFX réunit **huit effets simples à jouer en direct**. Chaque effet a un bouton et deux potards : il agit tant qu'on tient le bouton, et s'en va quand on le relâche. On peut en tenir plusieurs à la fois.

Il est pensé pour deux façons de jouer :

- **les drones** : avec **FADE**, les effets s'installent et disparaissent en plusieurs secondes ; avec **LATCH**, ils restent en place, mains libres ; **FREEZE** fige le son en nappe ;
- **les parties rythmiques** : avec FADE au minimum, les effets claquent net, et **QUANT** les cale sur l'horloge.

Placez-le en fin de chaîne, ou juste avant une reverb. Sans effet actif, il laisse passer le son sans le modifier.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [La façade](#2-la-façade)
3. [Jouer les effets](#3-jouer-les-effets)
4. [Les effets](#4-les-effets)
5. [Tempo et horloge](#5-tempo-et-horloge)
6. [MIX et niveau de sortie](#6-mix-et-niveau-de-sortie)
7. [Recettes](#7-recettes)
8. [Utiliser un contrôleur MIDI](#8-utiliser-un-contrôleur-midi)
9. [Bon à savoir](#9-bon-à-savoir)
10. [Caractéristiques](#10-caractéristiques)
11. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez votre son sur **IN L** (et **IN R** s'il est stéréo), puis **OUT L** et **OUT R** vers votre mixeur.
2. Maintenez le bouton **FILTER** : le son s'assombrit. Relâchez : il revient.
3. Tournez **FADE** vers les trois quarts de sa course (environ 1,5 s) et recommencez : le filtre se ferme et se rouvre tout seul, lentement.
4. Cliquez sur **LATCH**, puis sur **FILTER** et **DELAY** : les deux effets restent actifs. Tournez leurs potards.
5. Cliquez de nouveau sur **LATCH** : tout se relâche, en douceur.

À la souris, LATCH est le moyen le plus simple de combiner plusieurs effets. Avec un contrôleur MIDI, il suffit de tenir plusieurs boutons.

---

## 2. La façade

| Zone | Contrôles |
|---|---|
| Huit colonnes | une par effet : deux potards, le bouton, l'entrée **GATE** |
| À droite | **FADE** (grand bouton), puis **TAP**, **FREEZE**, **QUANT** et **LATCH** |
| En bas | **IN L**, **IN R**, **CLOCK** ; **MIX CV**, **MIX** ; **OUT L**, **OUT R** (cadre orange) |

Un repère orange marque les potards dont le centre est une position neutre.

**Couleur des boutons d'effet** (et de FREEZE) :

| LED | État |
|---|---|
| éteinte | effet inactif |
| verte | tenu, ou déclenché par son entrée GATE |
| orange | verrouillé par LATCH |
| verte, clignotement rapide | attend la prochaine double croche (QUANT), ou assez de son enregistré |
| vert faible | l'effet est en train de sortir, ou les échos du DELAY s'éteignent |

---

## 3. Jouer les effets

### Tenir, verrouiller, déclencher

- **Tenir** : l'effet dure tant que le bouton est enfoncé.
- **LATCH** : quand il est allumé, chaque bouton devient un interrupteur (un appui = actif, un autre = coupé).
    - Allumer LATCH pendant qu'on tient des boutons **verrouille ces effets** : on peut lâcher.
    - Éteindre LATCH **relâche tous les effets verrouillés** d'un coup.
- **Entrées GATE** : l'effet est actif tant que la tension est haute (au-dessus de 1 V). Un séquenceur peut donc jouer les effets. Les gates fonctionnent avec ou sans LATCH, et éteindre LATCH ne les coupe pas.

### FADE — net ou progressif

FADE règle la durée d'entrée **et** de sortie des effets, de **5 ms à 10 s**. Au minimum (défaut), les effets sont immédiats.

Ce qui évolue pendant le fondu dépend de l'effet :

| Effet | Pendant le fondu |
|---|---|
| **FILTER** | la fréquence glisse du neutre jusqu'à votre réglage : le balayage se fait tout seul |
| **EQ** | les graves et les aigus montent ou descendent progressivement |
| **GATE** | le hachage se creuse peu à peu |
| **DELAY** | le son entre progressivement dans le delay |
| **ROLL, DRIVE, CRUSH, FREEZE** | fondu entre le son direct et l'effet |
| **TAPE** | à l'entrée, c'est son potard TIME qui règle le glissement ; FADE n'agit qu'à la sortie |

Relâcher avant la fin du fondu fait repartir l'effet en arrière depuis là où il en est : un appui bref avec un FADE long donne une touche légère.

### QUANT — rester en rythme

QUANT allumé, le départ de **ROLL**, **TAPE** et **GATE** attend la prochaine double croche. Un appui trop court n'est pas perdu : l'effet joue alors pendant une double croche. Le relâchement, lui, est immédiat.

Les autres effets partent toujours tout de suite.

---

## 4. Les effets

Les effets s'enchaînent dans l'ordre de la façade, de gauche à droite. FREEZE est placé avant tous les autres.

### FREEZE — figer le son

Transforme le son de l'instant en **nappe continue**, qui dure tant que l'effet est actif. Comme il est en tête de chaîne, vous pouvez ensuite filtrer, hacher ou saturer cette nappe.

FREEZE puise dans les deux dernières secondes : ce qui vient de sonner compte autant que l'instant de l'appui. Pour figer un autre son, relâchez, attendez la fin du fondu, puis appuyez de nouveau.

### ROLL — LEN / PITCH

Répète en boucle le **dernier fragment** joué. La répétition commence dès l'appui.

- **LEN** : longueur de la boucle, de 1/64 à 1 mesure (défaut 1/16). La raccourcir pendant la boucle fait un roulement qui accélère.
- **PITCH** : hauteur ajoutée **à chaque répétition**, de −4 à +4 demi-tons. Au centre, la hauteur ne change pas. Le décalage s'arrête à deux octaves.

### TAPE — TIME / SPEED

Ralentit ou inverse la lecture, comme une bande.

- **TIME** : durée du glissement, de 50 ms à 10 s (défaut 1 s).
- **SPEED** : la vitesse à atteindre.
    - **Au centre** : arrêt complet, le son descend jusqu'au silence.
    - **À gauche** : lecture à l'envers.
    - **À droite** : jusqu'à la demi-vitesse, une octave plus bas.

On peut tenir l'effet aussi longtemps qu'on veut : la lecture revient régulièrement vers le son récent, par un fondu. À fond à droite, TAPE donne donc une version continue du son à l'octave inférieure.

### GATE — DIV / SHAPE

Hache le son en rythme, sans le répéter.

- **DIV** : durée d'un cycle, de 4 mesures à 1/32 (défaut 1/8). Les cycles longs donnent un trémolo très lent.
- **SHAPE** : de l'ondulation douce (à gauche) à la coupure franche (à droite).

### DRIVE — DRIVE / TONE

- **DRIVE** : quantité de saturation. Le volume est compensé : il reste à peu près constant.
- **TONE** : adoucit les aigus après la saturation, de 800 Hz à 20 kHz.

### CRUSH — RATE / BITS

Dégradation numérique. Vers la droite, **les deux potards dégradent davantage**.

- **RATE** : baisse la fréquence d'échantillonnage, jusqu'à 200 Hz.
- **BITS** : baisse la résolution, de 16 à 2 bits.

### FILTER — FREQ / RESO

Deux filtres sur un seul potard.

- **FREQ** : au centre, neutre. Vers la gauche, **passe-bas** (le son s'assombrit) ; vers la droite, **passe-haut** (le son s'allège).
- **RESO** : accentue la fréquence de coupure.

### DELAY — TIME / FDBK

Delay **ping-pong** : les échos alternent entre la gauche et la droite, en commençant à gauche.

- **TIME** : temps entre deux échos, de 1/32 à 1 mesure, avec triolets et valeurs pointées (défaut : croche pointée). Le changer en cours de route ne fait pas glisser la hauteur.
- **FDBK** : nombre de répétitions. À 0 %, un seul écho.

Au relâchement, le son n'entre plus dans le delay, mais les **échos s'éteignent naturellement**. À 100 %, ils ne s'éteignent plus : baissez FDBK pour les arrêter.

### EQ — LOW / HIGH

Égaliseur à deux bandes, **±15 dB** chacune, neutre au centre : **LOW** pour les graves (sous 200 Hz environ), **HIGH** pour les aigus (au-dessus de 3 kHz environ). Par défaut, LOW est au minimum : le bouton allège les graves dès le premier appui.

Placé en dernier, il agit aussi sur les échos du DELAY.

---

## 5. Tempo et horloge

ROLL, GATE, DELAY et QUANT suivent le tempo. La LED de **TAP** bat à la noire.

- **Sans horloge** : tapez le tempo sur **TAP**, au moins deux fois, de 30 à 300 BPM (défaut 120). Il est enregistré avec le patch.
- **Avec une horloge** sur **CLOCK** : le module la suit et TAP est ignoré. Si l'horloge s'arrête, le dernier tempo est conservé.

Clic droit › ***CLOCK input: one pulse is*** indique ce que vaut une impulsion : **1/16** (défaut), 1/8, 1/4 ou 24 PPQN.

Une durée de ROLL ou de DELAY qui dépasse 4 secondes (1 mesure sous 60 BPM) est divisée par deux : elle reste en rythme.

---

## 6. MIX et niveau de sortie

**MIX** dose l'ensemble des effets par rapport au son d'entrée : à gauche (**DRY**) le son d'origine, à droite (**WET**, défaut) le son traité. Sans effet actif, il ne change rien.

**MIX CV** s'ajoute au potard : 10 V = 100 %. Avec MIX à 0, une enveloppe ou un LFO de 0 à 10 V fait entrer tous les effets d'un même geste. Une tension négative réduit MIX.

Aux positions intermédiaires, le son direct reste présent sous les effets : GATE creuse le son sans le couper, TAPE à l'arrêt ne va pas jusqu'au silence, et FREEZE pose sa nappe sous le jeu qui continue.

Un **limiteur doux** protège la sortie quand on cumule saturation, résonance et feedback. Il n'agit qu'au-dessus de 7 V.

---

## 7. Recettes

| Idée | Réglages |
|---|---|
| **Drone qui se fige** | FADE 2 à 4 s, LATCH, **FREEZE**. Changez ensuite le son d'entrée, puis relâchez : la nappe se fond dans le nouveau son. |
| **Vague de filtre** | FADE 5 à 10 s, **FILTER** à gauche vers 25 %, RESO 40 %. Tenez, relâchez : la vague se fait seule. |
| **Octave souterraine** | **TAPE**, SPEED à fond à droite, TIME 2 s, MIX vers 50 % : le son d'origine et son octave inférieure ensemble. |
| **Trémolo géant** | **GATE**, DIV 1 ou 2 mesures, SHAPE à gauche, LATCH. |
| **Mémoire à l'envers** | **TAPE**, SPEED à fond à gauche, avec **DELAY** (FDBK 60 %). |
| **Roulement** | QUANT, FADE au minimum, **ROLL** en 1/8, puis LEN vers 1/32 ; PITCH légèrement à droite pour monter. |
| **Break** | **TAPE** au centre, TIME 0,5 à 1 s, relâché sur le premier temps. |
| **Effets séquencés** | un séquenceur de gates sur **GATE** de ROLL, CRUSH et DELAY. |

Pour les drones, une **reverb après HoldFX** prolonge les coupures de GATE, ROLL et TAPE. Placée avant, elle est elle-même hachée, figée ou ralentie : c'est plus radical.

---

## 8. Utiliser un contrôleur MIDI

La façade suit le plan d'un contrôleur à 16 potards, 8 pads et 4 flèches. HoldFX ne lit pas le MIDI lui-même : associez ses contrôles avec le module **MIDI-MAP** de VCV Rack (cliquez sur une case de MIDI-MAP, touchez un contrôle de HoldFX, puis bougez celui du contrôleur).

1. Associez les **16 potards**, dans le même ordre.
2. Associez les **8 pads** aux huit effets, et les **4 flèches** : haut = TAP, bas = LATCH, gauche = FREEZE, droite = QUANT.
3. MIDI-MAP n'utilise que les messages **CC** : réglez les pads et les flèches du contrôleur en CC, **mode momentané** (127 à l'appui, 0 au relâchement).
4. Dans le menu de MIDI-MAP, désactivez **Smooth CC** : sinon LEN, DIV et TIME passent par toutes les valeurs intermédiaires.

FADE et MIX n'ont pas de place attitrée : réglez-les à la souris, ou associez-les à un autre contrôleur. Le module ne renvoie rien vers les LEDs du contrôleur : l'état des effets se lit sur la façade.

**Exemple : Novation Launch Control (mk1).** Ses 16 potards, 8 pads et 4 flèches correspondent à la façade. Dans le logiciel Novation Components, dans un template *User*, réglez les pads sur des messages CC en mode momentané. HoldFX est une réalisation indépendante, ni affiliée à Novation ni approuvée par elle ; tout contrôleur équivalent convient.

---

## 9. Bon à savoir

- **Enregistré avec le patch** : tous les réglages, le tempo, LATCH, QUANT et les effets verrouillés. Le son en mémoire ne l'est pas : **ROLL et FREEZE reviennent donc éteints**.
- **Juste après le chargement**, ROLL et FREEZE attendent d'avoir enregistré assez de son ; leur bouton clignote.
- **Une seule entrée branchée** (IN L) : elle alimente les deux côtés. Le delay reste en ping-pong.
- **Entrées polyphoniques** : seul le premier canal est utilisé.
- **Bypass de Rack** (clic droit › Bypass, ou Ctrl+E) : IN L passe vers OUT L et IN R vers OUT R. Laissez IN R branchée si vous avez besoin des deux sorties.

---

## 10. Caractéristiques

| | |
|---|---|
| Format | 24 HP, VCV Rack 2 |
| Entrées audio / sorties | 2 / 2 (IN R non branchée reprend IN L) |
| Autres entrées | CLOCK, GATE × 8, MIX CV |
| FADE | 5 ms à 10 s |
| Tempo | 30 à 300 BPM (TAP) |
| Boucle de ROLL, temps de DELAY | 4 s au maximum |
| FILTER | passe-bas 20 kHz à 40 Hz, passe-haut 20 Hz à 8 kHz, 12 dB/octave |
| EQ | ±15 dB à 200 Hz et 3 kHz |
| Limiteur | transparent jusqu'à 7 V, plafond à 10,5 V |
| Mémoire | environ 7 Mo à 48 kHz |

---

## Annexe : 4ms MetaModule

HoldFX fonctionne de la même façon sur le MetaModule : même façade, mêmes effets, mêmes réglages.

<p align="center"><img src="img/HoldFX_mm_module.png" alt="HoldFX sur l'écran du MetaModule, effets verrouillés" width="342"></p>

- **Avec un contrôleur MIDI** : faites les associations dans VCV Rack avec MIDI-MAP (voir [Utiliser un contrôleur MIDI](#8-utiliser-un-contrôleur-midi)), puis exportez-les avec le patch. Seules les associations CC sont reprises.
- **Les 12 potards du MetaModule** sont une bonne place pour **FADE** et **MIX**.
- **Sans contrôleur** : verrouillez les effets voulus dans VCV Rack avec LATCH (sauf ROLL et FREEZE, qui ne sont pas conservés), puis transférez le patch ; ou branchez des gates sur les entrées GATE.
- **Résolution de CLOCK** : elle se règle dans **Options**, en bas de la liste des paramètres du module.
- **Processeur** : un effet inactif ne consomme presque rien. Si le patch est chargé, évitez de cumuler trop d'effets à la fois.
- **Mémoire** : environ 7 Mo à 48 kHz, 14 Mo à 96 kHz. Si elle manque, le module laisse passer le son sans effet.
