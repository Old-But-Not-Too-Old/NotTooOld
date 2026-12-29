# FM-LAB — Guide utilisateur

**Module : FM-LAB** · 30 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/FMLab_panel.png" alt="Façade de FM-LAB dans VCV Rack" width="540"></p>

FM-LAB est une **voix de synthèse FM complète**, pensée d'abord pour les **drones et les sons qui évoluent**. Quatre oscillateurs se modulent entre eux, puis le son passe par un overdrive, un filtre et un ampli.

La synthèse FM a la réputation d'être compliquée. Ici, les réglages sont regroupés pour rester jouables :

- **huit algorithmes** dessinés sur la façade ;
- **deux modulations**, A et B, avec une enveloppe et un niveau chacune ;
- un grand bouton **BRIGHT**, qui va du son pur au son riche ;
- **dix entrées CV** avec atténuverteur, pour faire vivre un son tenu ;
- **douze presets** pour commencer.

Sans rien brancher sur GATE, FM-LAB sonne en continu.

FM-LAB s'inspire de la voix FM du **Digitone** d'Elektron. C'est une réalisation indépendante, ni affiliée à Elektron ni approuvée par Elektron ; le nom n'est cité que pour indiquer l'inspiration.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Comprendre A, B1, B2, C, X et Y](#2-comprendre-a-b1-b2-c-x-et-y)
3. [Les algorithmes](#3-les-algorithmes)
4. [Le timbre](#4-le-timbre)
5. [Les modulations A et B](#5-les-modulations-a-et-b)
6. [Drive et filtre](#6-drive-et-filtre)
7. [Ampli et drones](#7-ampli-et-drones)
8. [Entrées et sorties](#8-entrées-et-sorties)
9. [Presets](#9-presets)
10. [Recettes](#10-recettes)
11. [Menu contextuel](#11-menu-contextuel)
12. [Dépannage](#12-dépannage)
13. [Caractéristiques](#13-caractéristiques)
14. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez **OUT** sur votre mixeur. Le son est tenu tout de suite, car rien n'est branché sur GATE.
2. Tournez **BRIGHT** : à gauche, un sinus pur ; à droite, un son de plus en plus riche.
3. Montez **LEVEL** de la modulation **B** vers 35 %, puis parcourez les huit positions d'**ALGO**.
4. Ajoutez un peu de **DETUNE** (10 à 20 %) : le son se met à battre lentement.
5. Branchez un LFO lent sur l'entrée **BRIGHT** et ouvrez l'atténuverteur placé au-dessus.

Pour jouer des notes, branchez aussi **V/OCT** et **GATE**.

Si vous vous perdez dans les réglages, repartez d'un [preset](#9-presets), ou faites un clic droit > *Initialize*.

---

## 2. Comprendre A, B1, B2, C, X et Y

**A, B1, B2 et C sont quatre oscillateurs.** Selon l'algorithme, chacun joue l'un de ces rôles, ou les deux :

- **porteuse** : on l'entend ;
- **modulateur** : il déforme le son d'un autre oscillateur, ce qui ajoute des harmoniques.

**X et Y sont deux sorties d'écoute**, pas des oscillateurs. Chaque algorithme envoie certains oscillateurs sur X et d'autres sur Y. Le bouton **MIX** dose les deux : tout à gauche, on n'entend que X ; tout à droite, que Y.

Sur la façade, la couleur de chaque carré indique son rôle :

| Dessin | Signification |
|---|---|
| carré **orange** | on l'entend sur X |
| carré **blanc** | on l'entend sur Y |
| carré **vide** | on ne l'entend pas, il module seulement |
| trait | l'oscillateur du dessus module celui du dessous |
| petite boucle sur le côté | c'est surtout sur lui qu'agit FEEDBACK |

B1 et B2 forment un groupe : ils partagent la même enveloppe et le même LEVEL B.

---

## 3. Les algorithmes

<p align="center"><img src="img/FMLab_algos.png" alt="Les huit algorithmes dessinés sur la façade" width="540"></p>

Ce tableau dit ce que règlent LEVEL A et LEVEL B dans chaque algorithme. « A → C » se lit « A module C ».

| ALGO | LEVEL A | LEVEL B | Boucle | Caractère |
|---|---|---|---|---|
| **1** | A → C | B2 → B1 et B1 → C | A | polyvalent, riche |
| **2** | A → C | B2 → B1 | B2 | deux sons indépendants, un sur X et un sur Y |
| **3** | A → C, B2 et B1 | volume de B2 sur X | A | orgue, accords |
| **4** | A → C | B2 → B1 et B1 → A | B2 | quatre oscillateurs en pile : dur, grondant |
| **5** | A → C | B2 → B1, B1 → A et B2 → A | B1 | dense, textures |
| **6** | A → C et A → B1 | B2 → C et B2 → B1 | A | métal, nappes |
| **7** | A → C, et volume de A sur X | B2 → B1, et volume de B2 sur Y | A | doux, additif |
| **8** | A → C | volume de B2 sur X et de B1 sur Y | B1 | couches séparées |

Changer d'algorithme se fait en fondu, sans coupure : on peut le faire pendant un drone.

Dans l'algorithme 8, Y reste muet tant que LEVEL B est à 0.

---

## 4. Le timbre

### RATIO C, A, B1 et B2

Chaque ratio multiplie la note jouée : à 2, l'oscillateur joue une octave au-dessus, à 0,5 une octave en dessous.

- **Ratios entiers** (1, 2, 3…) : son harmonique, qui reste juste.
- **Ratios à virgule** (1,25 ; 2,75 ; 3,5…), disponibles sur A : son métallique ou de cloche.
- Le ratio d'une **porteuse** change la note entendue ; celui d'un **modulateur** change surtout la couleur.

A dispose de 36 valeurs (par 0,25 jusqu'à 5, par 0,5 jusqu'à 10, puis par 1 jusqu'à 16). C, B1 et B2 en ont 19 : 0,25, 0,5, 0,75, puis de 1 à 16.

### HARM

Au centre, les oscillateurs sont des sinus. En s'éloignant du centre, l'onde s'enrichit progressivement : orgue, carré, puis dent de scie.

- **Vers la gauche**, HARM agit sur **C**. C'est toujours audible sur X.
- **Vers la droite**, il agit sur **A** et **B1**. L'effet dépend donc de LEVEL A et LEVEL B.

### DETUNE

Désaccorde A vers le haut et B2 vers le bas.

- **De 0 à 50 %** : un décalage de 0 à 3 Hz, qui donne un battement lent. Il garde la même vitesse dans le grave et dans l'aigu.
- **Au-delà** : un désaccord de plus en plus net, jusqu'à environ un demi-ton. Le son devient trouble, puis métallique.

### FEEDBACK

L'oscillateur se module lui-même. L'effet est fort sur celui qui porte la boucle : le son devient brillant, puis granuleux en fin de course. Il est plus doux sur C et sur la porteuse de Y, qui tirent vers la dent de scie.

Dans les algorithmes 2, 4, 5 et 8, la boucle est sur B1 ou B2 : montez LEVEL B pour obtenir l'effet fort. Dans le 2 et le 8, tournez aussi MIX vers Y.

### BRIGHT

Multiplie LEVEL A et LEVEL B ensemble, de 0 à 200 %. Au centre, on entend les niveaux tels qu'ils sont réglés. C'est le bouton à jouer en direct, un peu comme la coupure d'un filtre.

Dans les algorithmes 3, 7 et 8, il agit aussi sur le volume des oscillateurs dosés par LEVEL A ou LEVEL B.

---

## 5. Les modulations A et B

Chaque modulation a un niveau et une enveloppe, relancée au début de chaque note.

| Bouton | Rôle |
|---|---|
| **ATTACK** | temps de montée, de 5 ms à 30 s |
| **DECAY** | temps de descente vers END, de 20 ms à 30 s |
| **END** | niveau final, tenu jusqu'à la note suivante |
| **LEVEL** | profondeur de la modulation |

- **END à 100 %** (par défaut) : la modulation reste constante après l'attaque.
- **END bas** : le son est brillant au début de la note, puis s'adoucit.
- **ATTACK long** : le timbre s'ouvre peu à peu.

L'enveloppe suit son cours même si la note est relâchée. Une LED montre sa position.

Sans câble sur GATE, les enveloppes sont ignorées : les modulations restent à leur LEVEL.

---

## 6. Drive et filtre

L'overdrive est placé **avant** le filtre : on peut donc saturer franchement, puis adoucir.

| Bouton | Rôle |
|---|---|
| **DRIVE** | saturation chaude, à volume à peu près constant. À 0, le son n'est pas touché. |
| **CUTOFF** | fréquence de coupure, de 20 Hz à 20 kHz |
| **RES** | résonance |
| **TYPE** | **LP24** (passe-bas 24 dB/octave), **LP12** (plus doux) ou **HP12** (passe-haut) |
| **ENV** | effet de l'enveloppe sur la coupure, ±8 octaves |
| **ATTACK**, **DECAY** | temps de l'enveloppe du filtre. Elle revient toujours à CUTOFF. |

En passe-bas, CUTOFF à fond retire le filtre du trajet : le son n'est pas modifié.

Par défaut, la coupure suit la note à 50 %. Cela se règle dans le [menu contextuel](#11-menu-contextuel).

---

## 7. Ampli et drones

| Bouton | Rôle |
|---|---|
| **ATTACK** | de 5 ms à 30 s |
| **DECAY** | descente vers SUSTAIN, de 20 ms à 30 s |
| **SUSTAIN** | niveau tenu |
| **RELEASE** | extinction, de 50 ms à 30 s, puis **∞** en butée |

Il y a deux façons de tenir un drone :

- **Sans câble sur GATE** : le son est permanent. V/OCT change la note.
- **Avec GATE et RELEASE sur ∞** : la première note démarre le drone, qui reste tenu une fois la touche relâchée. Les notes suivantes changent la hauteur et relancent les enveloppes A, B et filtre, sans couper le son.

Pour arrêter un drone tenu par ∞, baissez RELEASE : il s'éteint à la vitesse choisie.

---

## 8. Entrées et sorties

### Entrées

| Entrée | Rôle |
|---|---|
| **V/OCT** | hauteur, 1 V par octave. 0 V donne Do4 (C4), décalé par **OCTAVE** et **TUNE** (±6 demi-tons). |
| **GATE** | déclenche les notes au-dessus de 1 V. Sans câble, le son est permanent. |
| **VEL** | vélocité de 0 à 10 V : volume, et plus légèrement brillance |
| dix **CV** | s'ajoutent au bouton du même nom, selon leur atténuverteur |

Atténuverteur au centre, la CV n'a pas d'effet ; à gauche, elle est inversée. À fond, ±5 V couvrent la moitié de la course du bouton de chaque côté, sauf CUTOFF, qui suit 1 octave par volt.

| CV | Idée pour un drone |
|---|---|
| **BRIGHT** | le mouvement principal, avec un LFO très lent |
| **LEVEL A**, **LEVEL B** | deux LFO de vitesses différentes : le timbre ne se répète presque jamais |
| **RATIO A** | change de timbre par paliers ; idéal avec un séquenceur. À fond, 1 V fait avancer de 3 à 4 crans. |
| **HARM** | transforme la forme d'onde |
| **DETUNE** | accélère et ralentit le battement |
| **FEEDBACK** | du son pur au grain |
| **MIX** | passe d'une porteuse à l'autre |
| **DRIVE** | fait respirer la saturation |
| **CUTOFF** | fait respirer le filtre |

### Sorties

| Sortie | Contenu |
|---|---|
| **OUT** | le son complet : MIX, drive, filtre et ampli |
| **X**, **Y** | chaque porteuse seule, après l'ampli, sans drive ni filtre |

La LED de OUT passe au rouge quand le limiteur de sortie agit.

---

## 9. Presets

Clic droit sur le module > *Preset*.

| Preset | Caractère |
|---|---|
| **Dark Breath** | drone sombre, légèrement saturé |
| **Slow Choir** | nappe douce, presque vocale |
| **Glass Organ** | orgue clair |
| **Iron Wind** | drone métallique et instable |
| **Deep Rumble** | grondement très grave |
| **Warm Fifths** | nappe chaude sur une quinte |
| **Hollow Pipes** | tuyaux, son creux |
| **Noise Tide** | marée granuleuse, ouverture lente du filtre |
| **Opening Pad** | nappe dont le timbre s'ouvre à chaque note |
| **Bowed Metal** | métal frotté |
| **Solid Bass** | basse ronde, notes courtes |
| **Soft Keys** | clavier électrique doux |

Dark Breath, Iron Wind, Deep Rumble et Noise Tide ont RELEASE sur ∞ : après la première note, ils restent tenus.

Dans tous les presets, les atténuverteurs de BRIGHT, LEVEL A, LEVEL B, DRIVE et CUTOFF sont déjà entrouverts. Branchez un LFO lent sur l'une de ces entrées : le son bouge aussitôt.

**Enregistrer vos sons** : clic droit > *Preset* > *Save as*. Ils apparaissent ensuite dans le même menu.

---

## 10. Recettes

### Un drone qui évolue tout seul
1. Partez du preset **Dark Breath**, sans câble sur GATE.
2. Branchez trois LFO très lents (10 à 40 secondes par cycle, de vitesses différentes) sur **LEVEL A**, **LEVEL B** et **CUTOFF**.
3. Réglez l'ampleur avec les atténuverteurs. Finissez par une reverb longue.

### Un drone en stéréo
Choisissez l'algorithme **2** ou **6**, avec un peu de DETUNE. Envoyez **X** à gauche et **Y** à droite de votre mixeur, dans deux filtres ou deux effets différents.

### Une ligne de notes liées
Branchez V/OCT et GATE, mettez **RELEASE** sur ∞, puis un ATTACK de 1 à 3 s sur les modulations A et B, avec END vers 30 %. Chaque note change la hauteur et rouvre le timbre, sans silence.

### Un timbre par pas
Branchez une piste de CV d'un séquenceur sur **RATIO A** et ouvrez son atténuverteur. Le timbre change à chaque pas, et la note ne bouge pas si A est un modulateur (carré vide).

### Une basse
Partez de **Solid Bass**. Raccourcissez le DECAY des modulations pour plus de claquant, montez DRIVE pour plus de corps.

---

## 11. Menu contextuel

| Option | Choix |
|---|---|
| **Filter key tracking** | suivi de la note par le filtre : 0, 50 (par défaut) ou 100 % |
| **Phase on a new note** | *Reset if the sound was off* (par défaut) : attaques identiques, sans clic sur une note tenue ; *Always free* : attaques légèrement différentes à chaque fois |
| **Quality** | *HQ* (par défaut), plus propre dans l'aigu, ou *Eco (MetaModule)*, plus léger |

---

## 12. Dépannage

| Problème | À vérifier |
|---|---|
| Pas de son | Un câble sur GATE sans note, ou SUSTAIN à 0. Dans l'algorithme 8 avec MIX vers Y, montez LEVEL B. |
| Le son ne s'arrête jamais | Rien n'est branché sur GATE, ou RELEASE est sur ∞. |
| LEVEL B ne change rien | Dans l'algorithme 2, LEVEL B n'agit que sur Y : tournez MIX vers Y. Vérifiez aussi que END B n'est pas à 0. |
| HARM s'entend peu | Vers la droite, il faut que LEVEL A ou LEVEL B soit monté. |
| FEEDBACK s'entend peu | Montez le LEVEL de l'oscillateur qui porte la boucle (voir [les algorithmes](#3-les-algorithmes)). |
| Le son n'est plus juste | Remettez RATIO C sur 1 et baissez DETUNE sous 50 %. |
| Le son est trop dur | Baissez BRIGHT, puis CUTOFF. |

---

## 13. Caractéristiques

- Voix monophonique. Un câble polyphonique n'est lu que sur son premier canal.
- Niveau nominal ±5 V, limité en douceur au-dessus de 8,5 V sur OUT.
- Suréchantillonnage ×2 en qualité HQ, jusqu'à 80 kHz de fréquence d'échantillonnage.
- Processeur : environ 1 % d'un cœur sur un PC récent.

---

## Annexe : 4ms MetaModule

FM-LAB fonctionne de la même façon sur le MetaModule : même façade, mêmes réglages, mêmes algorithmes.

<p align="center"><img src="img/FMLab_mm_module.png" alt="FM-LAB sur l'écran du MetaModule" width="342"></p>

- **Presets** : ouvrez le menu d'actions du module, puis **Presets**. Les douze presets d'usine s'y chargent. Vos propres réglages se gardent en enregistrant le patch.
- **Qualité** : le module démarre en **Eco**, plus léger pour le processeur. Un patch fait dans VCV Rack avec la qualité par défaut s'ouvre aussi en Eco.
- **Les 12 potards du MetaModule** : un bon choix pour les drones est BRIGHT, ALGO, RATIO A, RATIO B1, HARM, DETUNE, FEEDBACK, MIX, LEVEL A, LEVEL B, DRIVE et CUTOFF.
- **Avec un séquenceur ou un clavier** : pensez à RELEASE sur ∞ pour garder le son entre les notes.
