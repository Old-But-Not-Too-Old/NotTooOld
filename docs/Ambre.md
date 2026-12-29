# AMBRE — Guide utilisateur

**Module : Ambre** · 32 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Ambre_panel.png" alt="Façade d'Ambre dans VCV Rack" width="576"></p>

Ambre est une **voix de synthèse complète**, au son d'esprit analogique. Deux oscillateurs se mélangent, puis le son passe par un filtre, une saturation et un ampli.

Ce qui la distingue :

- une forme d'onde **continue** : un seul bouton va du sinus à l'impulsion, sans saut ;
- une **FM dans les deux sens** : chaque oscillateur peut moduler l'autre, sans câble ;
- un **sub-oscillateur** par oscillateur, dont un réglage à la quinte ;
- un filtre à **huit types** et une saturation placée avant ou après lui ;
- **neuf entrées CV** avec atténuverteur ;
- **quatorze presets** pour commencer.

Sans rien brancher sur GATE, Ambre sonne en continu : c'est le point de départ d'un drone.

Ambre s'inspire d'une voix de l'**Analog Four** d'Elektron. C'est une réalisation indépendante, ni affiliée à Elektron ni approuvée par Elektron ; le nom n'est cité que pour indiquer l'inspiration.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Les oscillateurs](#2-les-oscillateurs)
3. [La FM](#3-la-fm)
4. [Les niveaux et le bruit](#4-les-niveaux-et-le-bruit)
5. [Le filtre](#5-le-filtre)
6. [Les enveloppes](#6-les-enveloppes)
7. [Tenir un drone](#7-tenir-un-drone)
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
2. Mettez **OCT** sur −2 pour les deux oscillateurs.
3. Tournez **WAVE** : sinus à gauche, dent de scie au centre, impulsion à droite.
4. Baissez **CUTOFF** : le son s'assombrit. Montez un peu **RES**.
5. Montez doucement **FM 2 > 1** : le timbre de l'oscillateur 1 s'enrichit.
6. Branchez un LFO lent sur l'entrée **WAVE 1** et ouvrez l'atténuverteur placé au-dessus.

Pour jouer des notes, branchez aussi **V/OCT** et **GATE**.

Si vous vous perdez dans les réglages, repartez d'un [preset](#9-presets), ou faites un clic droit > *Initialize*.

---

## 2. Les oscillateurs

Les sections OSC 1 et OSC 2 sont identiques.

### La hauteur

| Réglage | Rôle |
|---|---|
| **OCT** | octave, de −3 à +3. Sur 0, une tension de 0 V donne Do4 (C4). |
| **TUNE** | ±12 demi-tons, par crans |
| **FINE** | accord fin, ±1 demi-ton. FINE 2 est à +3 cents au départ, ce qui donne un léger battement. |
| **KBT** | suivi du clavier. Vers le haut (ON), l'oscillateur suit V/OCT ; vers le bas, sa hauteur reste fixe. |

### WAVE : la forme d'onde

Le bouton passe par cinq ondes, dessinées autour de lui. Entre deux dessins, on obtient une vraie forme intermédiaire.

| Position | Onde | Caractère |
|---|---|---|
| 0 % | **sinus** | pur, idéal pour la FM |
| 25 % | **triangle** | doux |
| 50 % | **dent de scie** (par défaut) | riche et brillant |
| 75 % | **impulsion inclinée** | mordant |
| 100 % | **impulsion** | creux ; un carré au départ |

### SHAPE : déformer l'onde

SHAPE n'a pas de bouton. Il se commande avec les entrées **SHAPE 1** et **SHAPE 2**, et avec le bouton **> SHAPE** de l'enveloppe du filtre. Au repos, chaque onde garde sa forme classique (ligne du milieu) :

<p align="center"><img src="img/Ambre_waves.png" alt="Les cinq ondes d'Ambre, pour trois valeurs de SHAPE" width="580"></p>

- **Sinus et triangle** : l'onde penche d'un côté ou de l'autre et devient plus brillante.
- **Dent de scie** : une deuxième dent de scie se décale par rapport à la première. Avec un LFO, on croit entendre plusieurs oscillateurs.
- **Impulsions** : la largeur change. C'est la modulation de largeur d'impulsion (PWM) classique.

Un LFO lent sur SHAPE 1 ou SHAPE 2 suffit à donner de la vie à un son tenu.

### SUB : le sub-oscillateur

| Position | Son ajouté |
|---|---|
| **OFF** | aucun |
| **−1** | carré, une octave plus bas |
| **−2** | carré, deux octaves plus bas |
| **−2P** | impulsion étroite, deux octaves plus bas |
| **−5TH** | impulsion, une **quinte** plus bas |

Le sub ne subit ni WAVE, ni SHAPE, ni la FM : il garde la note bien stable, même quand le timbre devient chaotique. Son volume se règle avec **SUB 1** et **SUB 2**, dans la section LEVELS.

---

## 3. La FM

- **FM 2 > 1** : l'oscillateur 2 module l'oscillateur 1.
- **FM 1 > 2** : l'oscillateur 1 module l'oscillateur 2.

La FM change le timbre, mais **la note reste juste**.

- **De 10 à 40 %** avec des sinus ou des triangles : sons doux, ronds, proches du piano électrique ou de l'orgue.
- **Au-delà** : sons brillants, puis métalliques.
- **Rapport entre les deux hauteurs** : une octave ou une quinte donne un son harmonique. Un intervalle quelconque donne un son de cloche ou de métal.
- **Les deux FM ensemble** : les oscillateurs se répondent. Le son devient complexe, puis chaotique. Montez la deuxième très doucement.

Le volume d'un oscillateur n'a pas d'effet sur la FM. Avec OSC 2 à 0, on n'entend plus l'oscillateur 2, mais il module toujours l'oscillateur 1.

---

## 4. Les niveaux et le bruit

| Réglage | Rôle |
|---|---|
| **OSC 1**, **OSC 2** | volume des oscillateurs. Au-dessus des trois quarts, ils poussent le filtre vers la saturation. |
| **SUB 1**, **SUB 2** | volume des sub-oscillateurs. Sans effet si SUB est sur OFF. |
| **NOISE** | volume du bruit |
| **COLOR** | couleur du bruit |
| **VOLUME** | volume général, à la sortie. Il ne change pas le timbre. |

**COLOR** fait plus que filtrer :

- **au centre** : bruit blanc ;
- **vers la gauche** : bruit rose, puis rouge, de plus en plus sombre. Un souffle ou un grondement.
- **vers la droite** : le bruit est échantillonné de plus en plus lentement. Il devient granuleux, puis crépite comme un vieux jeu vidéo.

---

## 5. Le filtre

| Bouton | Rôle |
|---|---|
| **CUTOFF** | fréquence de coupure, de 20 Hz à 20 kHz |
| **RES** | résonance. Sur LP24, le filtre se met à siffler tout seul en fin de course. |
| **TYPE** | type de filtre, voir ci-dessous |
| **DRIVE** | saturation. Au centre, aucune. |
| **KEY** | suivi de la note par le filtre, de 0 à 200 %. À 100 %, la coupure suit exactement le clavier. |
| **ENV** | effet de l'enveloppe du filtre sur la coupure, jusqu'à ±8 octaves |

| TYPE | Effet |
|---|---|
| **LP24** | passe-bas 24 dB/octave, le plus « synthé » ; adapté aux basses |
| **LP12**, **LP6** | passe-bas plus doux |
| **BP** | passe-bande : garde la zone autour de CUTOFF |
| **HP6**, **HP12** | passe-haut : retire le grave |
| **NOTCH** | creuse un trou à CUTOFF ; beau avec une modulation lente |
| **PEAK** | renforce la zone de CUTOFF quand RES monte |

On peut changer de TYPE pendant un son tenu : le passage se fait en fondu, sans clic.

**DRIVE** a deux saturations différentes :

- **vers la gauche**, une saturation douce **dans** le filtre, qui épaissit le son ;
- **vers la droite**, un écrêtage **après** le filtre, plus agressif.

Le volume reste à peu près constant dans les deux cas.

---

## 6. Les enveloppes

La rangée **F** commande le filtre, la rangée **A** commande l'ampli. Une LED montre la position de chacune.

| Bouton | Rôle |
|---|---|
| **ATTACK** | temps de montée, de 1 ms à 30 s |
| **DECAY** | temps de descente vers SUSTAIN, de 5 ms à 30 s |
| **SUSTAIN** | niveau tenu |
| **RELEASE** | temps d'extinction, de 5 ms à 30 s. Sur la rangée A, la butée droite donne **∞**. |
| **CURVE F + A** | courbe des deux enveloppes : régulière à gauche, rapide puis lente à droite |

L'enveloppe du filtre agit sur trois choses, en positif ou en négatif :

- la **coupure**, avec le bouton **ENV** de la section FILTER ;
- la **forme d'onde** des deux oscillateurs, avec **> WAVE** ;
- leur **déformation**, avec **> SHAPE**.

---

## 7. Tenir un drone

Il y a deux façons de tenir un son :

- **Sans câble sur GATE** : le son est permanent. V/OCT change la note.
- **Avec GATE, et RELEASE de la rangée A sur ∞** : la première note démarre le drone, qui reste tenu une fois la touche relâchée. Pour l'arrêter, baissez RELEASE.

**Astuce.** Sans câble sur GATE, l'enveloppe du filtre reste fixée à son **SUSTAIN**. Montez SUSTAIN sur la rangée F : **> SHAPE** devient alors un réglage manuel de SHAPE pour les deux oscillateurs.

---

## 8. Entrées et sorties

### Entrées

| Entrée | Rôle |
|---|---|
| **V/OCT** | hauteur, 1 V par octave |
| **GATE** | déclenche les deux enveloppes au-dessus de 1 V. Sans câble, le son est permanent. |
| **VEL** | vélocité, de 0 à 10 V : volume de la note |
| neuf **CV** | s'ajoutent au réglage du même nom, selon leur atténuverteur |

Atténuverteur au centre, la CV n'a pas d'effet ; à gauche, elle est inversée. À fond, ±5 V couvrent la moitié de la course du bouton de chaque côté, sauf CUTOFF, qui suit 1 octave par volt. Pour SHAPE, ±5 V couvrent toute la déformation.

| CV | Idée |
|---|---|
| **WAVE 1**, **WAVE 2** | deux LFO lents de vitesses différentes : le timbre ne se répète presque jamais |
| **SHAPE 1**, **SHAPE 2** | PWM, effet d'ensemble |
| **FM 2 > 1**, **FM 1 > 2** | du son pur au son métallique ; une enveloppe donne une attaque brillante |
| **CUTOFF** | fait respirer le filtre |
| **FILT ENV** | profondeur de l'enveloppe du filtre : accents, notes plus ou moins ouvertes. Reliez-y la vélocité pour un jeu expressif. |
| **DRIVE** | fait monter et descendre la saturation |

WAVE et SHAPE acceptent aussi un signal audio.

### Sorties

| Sortie | Contenu |
|---|---|
| **OUT** | le son complet |
| **OSC 1**, **OSC 2** | chaque oscillateur avec son sub, **avant** les niveaux OSC, le filtre et l'ampli : ils sonnent en permanence |
| **ENV F** | enveloppe du filtre, de 0 à 10 V, pour moduler un autre module |

La LED de OUT passe au rouge quand le limiteur de sortie agit.

---

## 9. Presets

Clic droit sur le module > *Preset*.

| Preset | Caractère |
|---|---|
| **Amber Glow** | drone chaud et grave, légèrement saturé |
| **Soft Bloom** | FM douce, le timbre ondule lentement |
| **Slow Tide** | FM croisée entre deux sinus, à la quinte |
| **Deep Hum** | bourdonnement très grave et épais |
| **Hollow Fifths** | quintes creuses, proche d'un orgue |
| **Iron Veil** | drone métallique et voilé, inharmonique |
| **Far Storm** | orage lointain : grondement et bruit rouge |
| **Notch Drift** | nappe creusée par un filtre NOTCH mobile |
| **Minor Haze** | accord mineur complet, en nappe |
| **Opening Pad** | nappe qui s'ouvre à chaque note |
| **Acid Line** | basse acide, notes courtes |
| **Round Bass** | basse ronde, avec sub |
| **Soft Keys** | clavier électrique doux |
| **Glass Drops** | gouttes de verre, longues extinctions |

Les huit premiers sont des drones. Ils sonnent sans câble sur GATE. Avec un câble, leur RELEASE sur ∞ les garde tenus après la première note, et l'enveloppe du filtre fait évoluer le timbre à chaque nouvelle note.

Dans tous les presets, les atténuverteurs sont déjà entrouverts. Branchez un LFO lent sur l'une des entrées CV : le son bouge aussitôt.

**Enregistrer vos sons** : clic droit > *Preset* > *Save as*. Ils apparaissent ensuite dans le même menu.

---

## 10. Recettes

Partez à chaque fois d'un module réinitialisé (clic droit > *Initialize*).

### Une FM douce
Mettez **WAVE 1** et **WAVE 2** sur le triangle (25 %), **OCT 1** sur −2, **OCT 2** sur −1 et le niveau **OSC 2** à 0. Montez **FM 2 > 1** vers 40 %. Branchez un LFO très lent sur l'entrée FM 2 > 1 : le son s'ouvre et se referme.

### Une basse acide
1. Branchez V/OCT et GATE depuis un séquenceur. Mettez **OCT 1** sur −2, **WAVE 1** sur 75 % et **OSC 2** à 0.
2. Filtre : LP24, **CUTOFF** vers 200 Hz, **RES** à 80 %, **ENV** à +40 %, **DRIVE** à +30 %.
3. Rangée F : **DECAY** vers 250 ms. Rangée A : **SUSTAIN** à 70 %, **RELEASE** à 50 ms.
4. Tournez CUTOFF pendant que la séquence joue.

### Un drone qui évolue tout seul
Sans câble sur GATE, mettez **OCT 1** sur −2, **OCT 2** sur −1, **SUB 1** (sélecteur) sur −1 et **CUTOFF** vers 900 Hz. Branchez quatre LFO très lents, de vitesses différentes, sur **WAVE 1**, **WAVE 2**, **SHAPE 1** et **CUTOFF**. Ouvrez leurs atténuverteurs entre un quart et la moitié.

### Un drone en FM croisée
Mettez les deux **WAVE** sur le sinus, les deux **OCT** sur −2, **TUNE 2** sur +7 et le sélecteur SUB 1 sur −1. Montez **FM 2 > 1** vers 30 %, puis **FM 1 > 2** entre 10 et 35 %. Adoucissez avec LP12 et CUTOFF vers 1 kHz.

### Un accord mineur avec un seul module
Mettez **TUNE 1** sur +7 avec le sélecteur SUB sur **−5TH**, et **TUNE 2** sur +3. On entend la fondamentale (le sub), la quinte et la tierce mineure. Avec TUNE 2 sur +4, l'accord devient majeur. Montez SUB 1 pour équilibrer.

### Un drone en stéréo
Envoyez **OSC 1** à gauche et **OSC 2** à droite de votre mixeur, chacun **dans un filtre externe**. Ces sorties sont brutes : sans filtre, leur aigu peut s'entendre comme un grésillement constant.

---

## 11. Menu contextuel

| Option | Choix |
|---|---|
| **WAVE knobs** | *Continuous* (par défaut) ou *Stepped* : le bouton saute d'une des cinq ondes à l'autre |
| **Envelopes restart** | à chaque nouvelle note, l'enveloppe repart de sa valeur actuelle (*From the current level*, par défaut) ou de zéro (*From zero*), pour des attaques toujours identiques |
| **Analog drift** | légère instabilité de l'accord, propre à chaque oscillateur : *Off*, *Light* (par défaut) ou *Strong* |
| **Quality** | *HQ* (par défaut), plus propre dans l'aigu, ou *Eco (MetaModule)*, plus léger |

**Randomize** (menu de Rack) change le timbre, mais ni l'accord, ni le volume général, ni l'enveloppe de l'ampli, ni CUTOFF et TYPE.

---

## 12. Dépannage

| Problème | À vérifier |
|---|---|
| Pas de son | Un câble sur GATE sans note, SUSTAIN de la rangée A à 0, ou CUTOFF trop bas. |
| Le son ne s'arrête jamais | Rien n'est branché sur GATE, ou RELEASE de la rangée A est sur ∞. |
| Le son ne bouge pas quand j'ouvre un atténuverteur | Il n'agit qu'avec un câble dans l'entrée placée dessous. |
| ENV, > WAVE ou > SHAPE ne font rien | Sans câble sur GATE, montez SUSTAIN sur la rangée F. |
| SUB 1 ou SUB 2 ne fait rien | Le sélecteur SUB de l'oscillateur est sur OFF. |
| Un oscillateur ne suit pas la note | Son interrupteur KBT est en bas. |
| Les deux oscillateurs battent | C'est FINE 2, à +3 cents par défaut : mettez-le à 0. Pour un accord parfaitement fixe, mettez aussi *Analog drift* sur *Off*. |
| Sifflement aigu | RES est trop haut : en LP24, le filtre oscille en fin de course. |

---

## 13. Caractéristiques

- Voix monophonique. Un câble polyphonique n'est lu que sur son premier canal.
- Niveau nominal ±5 V, limité en douceur au-dessus de 8,5 V.
- Suréchantillonnage ×2 en qualité HQ, jusqu'à 80 kHz de fréquence d'échantillonnage.
- Processeur : environ 1 à 1,5 % d'un cœur sur un PC récent.

---

## Annexe : 4ms MetaModule

Ambre a la même façade et les mêmes réglages sur le MetaModule.

<p align="center"><img src="img/Ambre_mm_module.png" alt="Ambre sur l'écran du MetaModule" width="303"></p>

- **Presets** : ouvrez le menu d'actions du module, puis **Presets**. Les quatorze presets d'usine s'y chargent. Vos propres réglages se gardent en enregistrant le patch.
- **Qualité** : le module démarre en **Eco**, plus léger pour le processeur. Un patch fait dans VCV Rack avec la qualité par défaut s'ouvre aussi en Eco.
- **Les 12 potards du MetaModule** : un bon choix est WAVE 1, WAVE 2, FM 2 > 1, FM 1 > 2, FINE 2, les niveaux SUB 1 et SUB 2, CUTOFF, RES, ENV, DRIVE et VOLUME.
- **Avec un séquenceur ou un clavier** : pensez à RELEASE sur ∞ pour garder le son entre les notes.
