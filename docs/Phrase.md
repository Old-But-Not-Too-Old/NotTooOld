# PHRASE LAB — Guide utilisateur

**Module : Phrase** · 28 HP · VCV Rack 2 et 4ms MetaModule

<p align="center"><img src="img/Phrase_panel.png" alt="Façade de Phrase Lab dans VCV Rack" width="504"></p>

Phrase Lab génère automatiquement des **phrases musicales** : une mélodie et un rythme, toujours « qui sonnent », dans la gamme et la plage de notes que tu choisis. Il ne s'agit pas de notes tirées au hasard : la mélodie suit des règles (mouvement conjoint, notes stables sur les temps forts, cadence finale, répétition de motifs) et le rythme est choisi dans une banque de motifs connus (binaires et ternaires).

La phrase dure de 1 à 8 mesures de 4 temps. Tu peux la régénérer, la faire évoluer, la transposer, la transformer en direct, ou verrouiller une mesure pour la travailler seule.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Vue d'ensemble du panneau](#2-vue-densemble-du-panneau)
3. [Tempo et transport](#3-tempo-et-transport)
4. [Longueur de boucle et mesure en cours](#4-longueur-de-boucle-et-mesure-en-cours)
5. [Générer une phrase](#5-générer-une-phrase)
6. [Gamme, tonalité et plage de notes](#6-gamme-tonalité-et-plage-de-notes)
7. [Transposition](#7-transposition)
8. [Évolution de la mélodie](#8-évolution-de-la-mélodie)
9. [Rythme](#9-rythme)
10. [Skip et Humanize](#10-skip-et-humanize)
11. [Freeze : travailler une seule mesure](#11-freeze--travailler-une-seule-mesure)
12. [Sorties](#12-sorties)
13. [Exemples de patchs](#13-exemples-de-patchs)
14. [Annexes](#14-annexes)
15. [Installation et compilation](#15-installation-et-compilation)
16. [Questions fréquentes](#16-questions-fréquentes)

---

## 1. Démarrage rapide

1. Branche la sortie **PITCH** sur l'entrée V/Oct d'un oscillateur et la sortie **GATE** sur une enveloppe (ADSR/VCA).
2. Sans rien brancher sur **IN**, le module joue tout seul au tempo du potard **BPM** (120 par défaut).
3. Choisis une **SCALE** et une **ROOT** : les LEDs indiquent le choix.
4. Appuie sur **BOTH** : une nouvelle phrase (mélodie + rythme) est générée.
5. Règle **MIN** et **MAX** pour la hauteur des notes, **BARS** pour la longueur de la boucle.
6. Joue avec **EVOLVE**, **SKIP**, **LEGATO** et **HUMAN** pour animer la phrase.

> Par défaut le switch **NOW / LOOP** est sur **LOOP** : une régénération demandée attend le début de la boucle suivante. Passe-le sur **NOW** pour que tout soit immédiat.

---

## 2. Vue d'ensemble du panneau

Le panneau est organisé en bandes, de haut en bas :

| Bande | Contenu |
|---|---|
| **Tempo / transport** | IN, LED de tempo, BPM + affichage, RESET, OUT, boutons **-** **FREEZE** **+**, BARS, LEDs de longueur de boucle (vertes) et de mesure en cours (jaunes) |
| **GENERATE / SCALE** | Boutons et entrées NOTES, RHYTHM, BOTH ; switch NOW/LOOP ; potard SCALE et liste des 24 gammes |
| **ROOT** | Potard ROOT, 12 LEDs de notes, entrée TRANSPOSE |
| **MELODY** | MIN, MAX, EVOLVE (chacun avec ATT et entrée CV) |
| **RHYTHM / OUT** | Switch TER/BIN, CROSS, VARY, LEGATO, HUMAN, SKIP (+ ATT et CV) ; sorties PITCH, GATE, DOWN, EOL |

Tous les noms (gammes, notes, nombre de mesures, tempo) sont affichés par des **LEDs** et des chiffres à 7 segments : aucun écran texte n'est nécessaire, ce qui garantit la lisibilité sur le MetaModule.

---

## 3. Tempo et transport

Le module fonctionne en **maître** ou en **esclave**, selon qu'un câble est branché sur **IN** ou non.

### Maître (rien sur IN)
- Le potard **BPM** règle le tempo interne, de **30 à 300 BPM**.
- La sortie **OUT** émet un trig à chaque noire : tu peux synchroniser d'autres modules dessus.
- L'affichage à 3 chiffres montre le tempo.

### Esclave (câble sur IN)
- **IN** attend **un trig par noire** (comme un métronome).
- Le tempo est mesuré entre deux fronts montants et **le potard BPM est ignoré**. L'affichage montre le tempo mesuré.
- La synchronisation est rapide : la 1re noire démarre la lecture, le tempo est connu dès la 2e, et **un changement de tempo de plus de 8 % est suivi immédiatement**. Un tempo stable est lissé légèrement pour absorber le jitter.
- Si les trigs s'arrêtent plus de **2,5 secondes**, le module se met en pause (LEDs de mesure éteintes, gate coupé) et repart dès qu'un trig revient.
- **OUT** renvoie les trigs de noire (utile pour chaîner).

> Si ton horloge externe est plus rapide qu'une pulsation par noire (16es, 24 ppqn…), divise-la avant **IN** — par exemple avec une sortie de division du **Pamela's New Workout** réglée sur la noire.

### LED de tempo
La grosse LED rouge clignote à chaque noire, en maître comme en esclave.

### RESET
Un trig sur **RESET** ramène la lecture au **début de la boucle** (mesure 1, temps 1) :
- en maître, le redémarrage est immédiat ;
- en esclave, il a lieu à la prochaine noire reçue ;
- le **Freeze est désactivé** (voir §11).

---

## 4. Longueur de boucle et mesure en cours

- Le potard **BARS** règle la longueur de la boucle de **1 à 8 mesures**. La rangée de **8 LEDs vertes** (chiffres 1 à 8) indique la valeur choisie : une seule LED allumée.
- La rangée de **8 LEDs jaunes** juste en dessous indique **la mesure en cours de lecture**.
- Toutes les mesures sont à **4 temps** (4/4).
- Les 8 mesures sont toujours générées : si tu augmentes BARS ensuite, des mesures existantes sont déjà prêtes.
- Quand la boucle recommence, la sortie **EOL** émet un trig.

---

## 5. Générer une phrase

### Les trois déclencheurs
| Bouton / entrée | Effet |
|---|---|
| **NOTES** | Régénère la **mélodie** (le rythme reste le même) |
| **RHYTHM** | Régénère le **rythme** (la mélodie reste la même) |
| **BOTH** | Régénère les deux |

Chaque bouton a une entrée jack associée (front montant, seuil environ 2 V). Tu peux donc régénérer la phrase depuis un gate, un clock divisé, un bouton externe, un séquenceur…

La mélodie et le rythme sont indépendants : tu peux garder un rythme que tu aimes et chercher d'autres notes, et inversement.

### Le switch NOW / LOOP
- **NOW** : la régénération est appliquée **immédiatement**.
- **LOOP** : elle est mémorisée et appliquée **au début de la boucle suivante** (pendant le Freeze : à la prochaine répétition de la mesure).

Ce switch s'applique aussi aux changements de **ROOT**, **SCALE**, **MIN** et **MAX** sur la phrase en cours (voir §6).

### Ce qui est utilisé à la génération
Au moment où la phrase est (re)générée, le module lit : ROOT, SCALE, MIN/MAX (avec leurs CV), le switch TER/BIN, CROSS, VARY et BARS.

### Règles de la mélodie
- Les notes sont toujours **dans la gamme** et **dans la plage MIN–MAX**.
- Les mouvements sont surtout **conjoints** ; les sauts sont limités (3 degrés de gamme au maximum entre deux notes voisines).
- Les **temps forts** tombent sur des notes stables (tonique, tierce, quinte).
- Chaque mesure suit un **contour en arche**.
- La forme est du type **A A' B A** : un motif, sa variation, un contraste, puis le retour du motif.
- La **dernière mesure** de la boucle se termine sur la **tonique** (7 fois sur 10) ou sur la **quinte**.
- La phrase débute sur une tonique située vers le milieu de la plage.

---

## 6. Gamme, tonalité et plage de notes

### SCALE
Le potard **SCALE** choisit parmi **24 gammes**. Le nom s'affiche par une LED à côté de la liste (3 colonnes de 8, lues de haut en bas). La liste complète et les intervalles sont en annexe A.

### ROOT
Le potard **ROOT** choisit la tonalité parmi 12 notes (C, C#, D… B). La LED correspondante s'allume sous le nom de la note.

### MIN et MAX
- **MIN** et **MAX** fixent la note la plus grave et la plus aiguë possibles, de **C1 à C8** (notes MIDI 24 à 108).
- Chaque potard a un **ATT** (atténuverteur, de −100 % à +100 %) et une entrée **CV** : la CV agit à **1 V par octave**, multipliée par ATT.
- Si MIN est supérieur à MAX, les deux valeurs sont échangées.
- Le module impose **au moins une octave** d'écart, pour que la mélodie ait assez de notes.
- Le nom de la note s'affiche dans l'infobulle de Rack (survol du potard).

### Changer ces réglages sur la phrase en cours
Tu n'as pas besoin de régénérer pour entendre l'effet de **MIN, MAX, SCALE et ROOT** : la phrase s'adapte en lecture.

- **Plage** : les notes sont remises à l'échelle sur la nouvelle plage. Décaler MIN et MAX ensemble translate la phrase ; resserrer la plage compresse les intervalles.
- **ROOT** : la phrase est transposée vers la nouvelle tonalité par le chemin le plus court (de −5 à +6 demi-tons), en restant dans la gamme.
- **SCALE** : chaque note est « calée » sur la **note la plus proche** de la nouvelle gamme (en cas d'égalité, la note la plus basse).
- Si une note sort de la plage, elle est repliée à l'octave.

La phrase d'origine n'est jamais modifiée : **si tu reviens aux réglages de départ, tu retrouves exactement la mélodie de départ**.

> Passer d'une gamme de 7 notes à une pentatonique peut faire tomber plusieurs notes sur la même hauteur, donc créer des répétitions : c'est normal avec « la note la plus proche ».

Avec le switch sur **NOW**, ces changements sont immédiats. Avec **LOOP**, ils sont appliqués au début de la boucle suivante.

---

## 7. Transposition

L'entrée **TRANSPOSE** (bande ROOT) transpose la phrase en cours de lecture, par exemple depuis un clavier.

- Elle est en **1 V/octave** : 1/12 V = 1 demi-ton.
- Le décalage est **toujours recalé dans la gamme** : la transposition ne sort jamais de la gamme choisie.
- La valeur est lue **au début de chaque note** (la hauteur ne glisse pas pendant une note tenue).
- Elle agit **toujours immédiatement**, quelle que soit la position du switch NOW/LOOP.
- Elle s'applique après le repli dans la plage : une phrase transposée peut donc dépasser MIN/MAX.
- Le décalage est limité à ±5 octaves.

---

## 8. Évolution de la mélodie

Le potard **EVOLVE** (0 à 100 %, avec **ATT** et **CV**) fait évoluer les notes de la phrase **sans la regénérer**.

- Chaque note possède une valeur de seuil fixe et une **note alternative** (la voisine à 1 ou 2 degrés dans la gamme). Une note évolue si le seuil est inférieur à la valeur d'EVOLVE.
- Plus EVOLVE monte, plus la mélodie change. Les notes alternatives respectent la gamme et la plage.
- **À 0 %, tu retrouves exactement la mélodie de départ.**
- La **CV** s'ajoute au potard sur une échelle de 0 à 10 V pour 0 à 100 % (multipliée par ATT).

Astuce : moduler EVOLVE avec un LFO lent donne une mélodie qui « respire ».

---

## 9. Rythme

### Une mesure, une grille
Chaque mesure est construite sur l'une de deux grilles :

| Grille | Pas par mesure | Sensation |
|---|---|---|
| **Binaire** (BIN) | 16 pas (doubles-croches) | carrée, 4 pas par temps |
| **Ternaire** (TER) | 12 pas (croches de triolet) | roulante, 3 pas par temps |

Une mesure ternaire dure exactement le même temps qu'une mesure binaire : on peut donc les mélanger.

Le motif de chaque mesure est choisi dans une **banque de rythmes connus** : 15 motifs binaires et 11 ternaires, classés en familles (pulsation, syncopes et clave, rythmes « moteur », rythmes aérés). La liste est en annexe B.

### Réglages
- **Switch TER / BIN** : grille de base. **TER** = position haute, **BIN** = position basse.
- **CROSS** (0–100 %) : probabilité qu'une mesure utilise **l'autre grille** que celle choisie. En BIN avec CROSS à 30 %, environ une mesure sur trois passera en ternaire.
- **VARY** (0–100 %) : probabilité que **deux mesures voisines aient des rythmes différents**.
  - **0 %** : toutes les mesures ont le même rythme.
  - **Jusqu'à 50 %** : les changements restent proches (même famille ou densité semblable), l'ensemble reste musical.
  - **Au-delà de 50 %** : tous les motifs sont possibles, jusqu'à l'expérimental.
- **LEGATO** : durée du gate. De 10 % de la durée d'un pas (notes très courtes) à 100 % (notes liées).
  - Vers le maximum, les notes sont **liées** : le gate reste haut entre deux notes, ce qui ne redéclenche pas les enveloppes (utile avec un glide).

Ces réglages sont lus au moment de la génération du rythme (sauf LEGATO, actif en continu).

---

## 10. Skip et Humanize

### SKIP
Le potard **SKIP** (0–100 %, avec **ATT** et **CV**) fait **disparaître des notes** du rythme, sans régénérer.

- Les notes les **moins utiles au rythme** disparaissent d'abord (les pas faibles, loin des temps forts) ; le premier temps de la mesure est conservé le plus longtemps.
- Plus SKIP monte, plus il y a de silences ; à 100 %, tout est silencieux.
- **À 0 %, tu retrouves exactement le rythme de départ.**

### HUMAN (Humanize)
Le potard **HUMAN** (0–100 %) rend le jeu moins mécanique :
- chaque pas peut être **légèrement en retard** (jusqu'à environ un tiers de la durée d'un pas) ; le premier pas de chaque mesure reste plus précis ;
- la **longueur du gate** varie légèrement (sauf en legato complet, pour garder les notes liées).

À 0 %, le jeu est parfaitement régulier.

---

## 11. Freeze : travailler une seule mesure

Le bouton **FREEZE** (milieu de la bande tempo) boucle sur **la mesure en cours**. Sa LED rouge indique l'état.

### Utilisation
1. Appuie sur **FREEZE** pendant que la mesure souhaitée joue : elle se répète en boucle.
2. Appuie à nouveau pour reprendre la lecture normale de la phrase.

Le Freeze n'a d'effet qu'une fois la lecture démarrée.

### Changer de mesure : boutons « - » et « + »
Pendant le Freeze, **-** et **+** (de part et d'autre de FREEZE) choisissent **la mesure à boucler**.
- La mesure choisie **démarre à la fin de la mesure en cours** (pas de coupure en plein milieu).
- En attendant, la LED jaune de la mesure choisie s'allume **faiblement** ; la LED de la mesure qui joue reste **pleine**.
- Les boutons tournent dans les limites de la boucle (de 1 à BARS, en boucle).
- Hors Freeze, ils n'ont aucun effet.

### Régénérer une seule mesure
Pendant le Freeze, **NOTES**, **RHYTHM** et **BOTH** ne régénèrent que **la mesure gelée** (ou la mesure choisie avec -/+ si elle est en attente) ; le reste de la phrase ne bouge pas. Hors Freeze, ils régénèrent toute la phrase, comme d'habitude.

- La nouvelle mélodie reprend la gamme et la plage avec lesquelles la phrase a été générée ; les changements de ROOT/SCALE/MIN/MAX sont appliqués en lecture comme d'habitude.
- Un nouveau rythme pour une mesure est toujours **différent** du rythme actuel de cette mesure (proche ou lointain selon VARY).
- Avec le switch sur **LOOP**, la régénération de la mesure est appliquée **à la prochaine répétition** ; sur **NOW**, elle est immédiate.

### Particularités
- Pendant le Freeze, **EOL n'émet pas de trig** (la boucle ne se termine plus).
- **RESET** désactive le Freeze.
- L'état du Freeze n'est pas sauvegardé dans le patch : le module redémarre toujours « dégelé ».

---

## 12. Sorties

| Sortie | Signal |
|---|---|
| **PITCH** | Hauteur de la note, en **1 V/octave** (**C4 = 0 V**). Elle reste sur la dernière note pendant les silences. |
| **GATE** | Gate 0/10 V. Sa durée dépend de LEGATO et de HUMAN. |
| **DOWN** | Hauteur de la **première note jouée de chaque mesure**, maintenue jusqu'à la mesure suivante (idéal pour une basse ou une note de pédale). Si le premier temps est un silence (SKIP), c'est la première note effectivement jouée. |
| **EOL** | Trig de 10 ms au **début de chaque boucle** (End Of Loop). Absent pendant le Freeze. |
| **OUT** (bande tempo) | Trig de 10 ms à chaque noire. |

---

## 13. Exemples de patchs

**Séquence mélodique de base**
`PITCH` → VCO (V/Oct) · `GATE` → ADSR → VCA. Choisis une gamme, appuie sur **BOTH** jusqu'à trouver une phrase qui te plaît, puis laisse jouer.

**Synchronisation avec un séquenceur de tempo**
Règle une sortie du Pamela's New Workout sur une noire, branche-la sur **IN**. Le module suit le tempo ; l'affichage indique la valeur mesurée.

**Jouer sur un clavier**
`CV (V/Oct) du clavier` → **TRANSPOSE**. La phrase se transpose dans la gamme selon les touches jouées.

**Phrase vivante**
LFO lent → **CV d'EVOLVE** (ATT à +100 %) et un autre LFO → **CV de SKIP** (ATT faible).

**Basse + lead**
`PITCH` → VCO lead. `DOWN` → VCO basse (une note par mesure, sur le temps 1).

**Changer à chaque boucle**
`EOL` → entrée **BOTH** (switch sur **NOW**) : une nouvelle phrase à chaque boucle. Avec le switch sur **LOOP**, un clock lent sur **NOTES** ou **RHYTHM** change la phrase à la boucle suivante.

**Chercher la bonne mesure**
Active **FREEZE**, parcours les mesures avec **-** et **+**, puis régénère **seulement** celle qui ne te plaît pas avec **NOTES**, **RHYTHM** ou **BOTH**. Désactive le Freeze pour réentendre la phrase complète.

---

## 14. Annexes

### A. Les 24 gammes

| # | Nom affiché | Intervalles (demi-tons depuis la tonique) |
|---|---|---|
| 1 | Major | 0 2 4 5 7 9 11 |
| 2 | Minor | 0 2 3 5 7 8 10 |
| 3 | Harm Min | 0 2 3 5 7 8 11 |
| 4 | Mel Min | 0 2 3 5 7 9 11 |
| 5 | Dorian | 0 2 3 5 7 9 10 |
| 6 | Phrygian | 0 1 3 5 7 8 10 |
| 7 | Lydian | 0 2 4 6 7 9 11 |
| 8 | Mixolyd | 0 2 4 5 7 9 10 |
| 9 | Locrian | 0 1 3 5 6 8 10 |
| 10 | Pent Maj | 0 2 4 7 9 |
| 11 | Pent Min | 0 3 5 7 10 |
| 12 | Blues | 0 3 5 6 7 10 |
| 13 | Whole Tone | 0 2 4 6 8 10 |
| 14 | Hungar Min | 0 2 3 6 7 8 11 |
| 15 | Phryg Dom | 0 1 4 5 7 8 10 |
| 16 | Dbl Harm | 0 1 4 5 7 8 11 |
| 17 | Neapol Min | 0 1 3 5 7 8 11 |
| 18 | Hirajoshi | 0 2 3 7 8 |
| 19 | In-Sen | 0 1 5 7 10 |
| 20 | Iwato | 0 1 5 6 10 |
| 21 | Yo | 0 2 5 7 9 |
| 22 | Kumoi | 0 2 3 7 9 |
| 23 | Persian | 0 1 4 5 6 8 11 |
| 24 | Romanian | 0 2 3 6 7 9 10 |

Les gammes 1 à 12 couvrent les modes classiques, les pentatoniques et le blues ; la 13 est la gamme par tons ; les gammes 14 à 17 et 23 à 24 apportent des couleurs d'Europe de l'Est, des Balkans et du Moyen-Orient ; les gammes 18 à 22 sont japonaises.

### B. Banque de rythmes

`x` = note, `.` = silence. Chaque motif commence toujours par une note sur le premier temps.

**Binaires (16 pas, 4 par temps)**

| Famille | Motifs |
|---|---|
| Pulsation | `x...x...x...x...` · `x.......x.......` · `x.x.x.x.x.x.x.x.` · `x...x.x.x...x.x.` · `x.x.x...x.x.x...` |
| Syncopes / clave | `x..x..x.x..x..x.` · `x.....x.x.....x.` · `x..x..x...x.x...` · `x..x...x..x.x...` |
| Moteur | `xxxxxxxxxxxxxxxx` · `x.xxx.xxx.xxx.xx` · `xxx.xxx.xxx.xxx.` |
| Aéré | `x...............` · `x.......x...x...` · `x...x...x.......` |

**Ternaires (12 pas, 3 par temps)**

| Famille | Motifs |
|---|---|
| Pulsation | `x..x..x..x..` |
| Syncopes | `x.xx.xx.xx.x` · `x..x.xx..x.x` · `x.xx..x.xx..` · `x.....x..x.x` · `x..x..xxx...` |
| Moteur | `xxxxxxxxxxxx` · `xxxx..xxxx..` · `xx.xx.xx.xx.` |
| Aéré | `x.....x.....` · `x...........` |

### C. Étapes de lecture (en bref)

- Une mesure = 4 temps. Chaque temps = 4 pas (binaire) ou 3 pas (ternaire).
- À chaque pas, si le motif contient une note, elle est jouée sauf si SKIP la supprime.
- La hauteur vient de la phrase, puis passe par l'évolution (EVOLVE), l'adaptation en direct (ROOT, SCALE, MIN, MAX) et enfin la transposition externe.

### D. Valeurs par défaut

| Réglage | Valeur |
|---|---|
| BPM | 120 |
| BARS | 4 |
| NOW / LOOP | LOOP |
| ROOT / SCALE | C / Major |
| MIN / MAX | C3 (48) / C5 (72) |
| ATT (tous) | 0 % |
| EVOLVE, CROSS, VARY, HUMAN, SKIP | 0 % |
| LEGATO | 50 % |
| TER / BIN | BIN |

---

## 15. Installation et compilation

### Contenu du projet
```
PhraseLab/
├── plugin.json        manifeste du plugin
├── Makefile           compilation VCV Rack
├── CMakeLists.txt     compilation MetaModule
├── res/Phrase.svg     panneau
├── src/               code du module
└── tools/             générateur de panneau, test du moteur
```

### VCV Rack 2
Place le dossier dans `Rack-SDK/plugins/` (ou ajuste `RACK_DIR`), puis lance `make` (et `make install`). Le code est compatible C++11.

### MetaModule
Place le dossier à côté de `metamodule-plugin-sdk`, puis compile avec CMake en suivant la procédure du SDK. Le `CMakeLists.txt` fourni est une base : compare-le avec l'exemple du SDK (chemins, dossier des ressources).

### Modifier le panneau
Les positions de tous les composants sont définies dans `tools/make_panel.py`. Après modification, lance `python3 tools/make_panel.py` : il régénère `res/Phrase.svg` et `src/PanelLayout.hpp` (positions utilisées par le code). Tout le texte du panneau est dessiné en tracés vectoriels, sans police.

### Tester le moteur de génération
```
g++ -std=c++11 -Wall -Isrc tools/test_engine.cpp -o test && ./test
```
Le test vérifie notamment que toutes les notes restent dans la gamme et la plage, que l'adaptation en direct est réversible, et que la régénération d'une mesure ne touche pas les autres.

---

## 16. Questions fréquentes

**Le module ne joue pas.**
Si un câble est branché sur **IN**, le module attend des trigs (un par noire). Débranche-le pour utiliser le tempo interne.

**Le tempo affiché ne correspond pas à mon horloge.**
**IN** attend une impulsion par noire. Si ton horloge est plus rapide, divise-la.

**J'ai changé SCALE ou ROOT mais rien ne se passe.**
Vérifie le switch : sur **LOOP**, le changement est appliqué au début de la boucle suivante. Passe sur **NOW** pour un effet immédiat.

**J'ai appuyé sur NOTES en Freeze et rien n'a changé.**
Le switch est probablement sur **LOOP** : la mesure est régénérée à sa prochaine répétition.

**FREEZE ne répond pas.**
Il faut que la lecture ait démarré (au moins une noire jouée). Après un RESET, il faut attendre la noire suivante.

**La mélodie a des notes répétées après un changement de gamme.**
C'est normal : en passant à une gamme plus pauvre en notes, plusieurs notes se rangent sur la même note la plus proche. Régénère les notes pour une mélodie construite directement dans la nouvelle gamme.

**Le gate ne retombe jamais.**
LEGATO est à son maximum : les notes sont liées et le gate reste haut entre deux notes consécutives. Baisse LEGATO pour des notes détachées.

**Où est sauvegardée ma phrase ?**
Dans le patch : la phrase complète (notes, rythmes, réglages utilisés à la génération) est restaurée au rechargement. L'état du Freeze n'est pas sauvegardé.
