# AULA — Guide utilisateur

**Module : AULA** · 24 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo · version 0.1

<p align="center"><img src="img/Aula_panel.png" alt="Façade d’AULA dans VCV Rack" width="432"></p>

AULA est une reverb stéréo algorithmique de 24 HP. Elle propose six espaces, des petites pièces aux plaques et aux nappes ambiantes. Chaque réglage se module en CV, la queue se gèle avec Freeze, et le pré-délai peut se caler sur une horloge.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Vue d'ensemble du panneau](#2-vue-densemble-du-panneau)
3. [Les six modes](#3-les-six-modes)
4. [Réglages principaux](#4-réglages-principaux)
5. [Réglages de couleur](#5-réglages-de-couleur)
6. [Freeze et Clear](#6-freeze-et-clear)
7. [Horloge et synchronisation](#7-horloge-et-synchronisation)
8. [Entrées, sorties et CV](#8-entrées-sorties-et-cv)
9. [Menu contextuel](#9-menu-contextuel)
10. [Idées de patch](#10-idées-de-patch)
11. [Caractéristiques techniques](#11-caractéristiques-techniques)
12. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez votre source dans **IN L**. Pour une source stéréo, utilisez aussi **IN R**. Sans câble, IN R reprend le signal de IN L.
2. Branchez **OUT L** et **OUT R** vers votre mixeur ou votre interface audio.
3. Choisissez un espace avec le bouton **MODE** : la LED correspondante s'allume.
4. Réglez **MIX** (35 % par défaut), puis **DECAY** pour la longueur de la queue et **SIZE** pour la taille de l'espace.

Si AULA est placée sur un bus d'effet (départ/retour), mettez **MIX** à 100 %.

---

## 2. Vue d'ensemble du panneau

Le panneau se lit de haut en bas, en trois zones.

| Zone | Emplacement | Contenu |
| --- | --- | --- |
| **Le son** | En haut | MODE et ses 6 LED, MIX, DECAY, SIZE, PRE-DELAY, LED d'horloge (CLK), bouton CLEAR |
| **La couleur** | Au milieu | EARLY SIZE, EARLY/LATE, DIFFUSION, MOD RATE, MOD DEPTH, WIDTH, LOW CUT, HIGH CUT, BASS MULT, HIGH DAMP, CROSSOVER, bouton FREEZE |
| **Le patch** | En bas | 15 atténuverteurs au-dessus de leurs 15 jacks CV, puis la rangée d'entrées/sorties : IN L, IN R, MODE, FRZ, CLR, CLK, OUT L, OUT R |

Les étiquettes abrégées de la zone patch correspondent à ces réglages :

| Étiquette | Réglage | Étiquette | Réglage |
| --- | --- | --- | --- |
| MIX | Mix | DPTH | Mod Depth |
| DCY | Decay | WDTH | Width |
| SIZE | Size | LO | Low Cut |
| PRE | Pre-delay | HI | High Cut |
| E.SZ | Early Size | BASS | Bass Mult |
| E/L | Early/Late | DAMP | High Damp |
| DIFF | Diffusion | XOVR | Crossover |
| RATE | Mod Rate | | |

---

## 3. Les six modes

| Mode | Caractère | Réflexions précoces | Usage typique |
| --- | --- | --- | --- |
| **Room** | Pièce réaliste, réflexions marquées | Courtes et fortes | Batterie, voix proche, mise en espace discrète |
| **Chamber** | Chambre d'écho dense | Discrètes | Voix, cordes, ambiance de studio vintage |
| **Hall** | Grand espace, montée lente | Espacées | Pads, piano, orchestral |
| **Plate Bright** | Plaque brillante, attaque immédiate | Très faibles | Caisse claire, voix lead |
| **Plate Dark** | Plaque chaude, aigus adoucis | Très faibles | Synthés agressifs, guitares |
| **Ambient** | Nappe large et très lisse, modulation renforcée | Moyennes | Drones, textures, musique générative |

Les modes Room, Chamber, Hall et Ambient reposent sur un réseau de 8 lignes à retard rebouclées (4 en qualité Éco). Les deux modes Plate utilisent une structure de plaque en anneau. En Plate Dark, les aigus au-dessus de 2,5 kHz s'éteignent deux fois plus vite.

**Changer de mode** : la reverb s'éteint en 25 ms, se vide, puis revient en 25 ms avec le nouvel espace. La queue en cours est donc coupée. Le signal sec n'est jamais interrompu. La LED du mode s'allume une fois le changement effectué.

---

## 4. Réglages principaux

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **MIX** | 0 à 100 % | 35 % | Dosage sec/reverb, à puissance constante : le volume perçu reste stable sur toute la course. |
| **DECAY** | 0,1 à 30 s | 1,8 s | Temps pour que la queue perde 60 dB, aux fréquences moyennes. |
| **SIZE** | 0 à 100 % | 50 % | Taille de l'espace (longueur des lignes à retard). |
| **PRE-DELAY** | 0 à 500 ms | 10 ms | Retard avant le début de la reverb. Avec une horloge branchée, le bouton choisit une division rythmique (voir section 7). |

**À savoir sur SIZE** : la taille suit le bouton en douceur, avec environ 100 ms de lissage. Tourner SIZE pendant que la queue sonne fait glisser sa hauteur, un effet utilisable en jeu. Les tailles très faibles en mode Room peuvent sonner métalliques.

**À savoir sur DECAY** : le niveau de la reverb augmente avec la longueur de la queue. Avec un DECAY de plusieurs dizaines de secondes, baissez le MIX ou le niveau d'entrée.

---

## 5. Réglages de couleur

### Réflexions précoces

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **EARLY SIZE** | 0 à 100 % | 50 % | Écartement des premières réflexions : de très serrées à 30 % de leur durée nominale, jusqu'à 150 %. |
| **EARLY/LATE** | 0 à 100 % | 50 % | 0 % = réflexions précoces seules, 100 % = queue seule, 50 % = les deux à égalité. |

### Densité et mouvement

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **DIFFUSION** | 0 à 100 % | 70 % | Densité de l'attaque. Bas : échos distincts. Haut : attaque lisse et diffuse. |
| **MOD RATE** | 0,05 à 5 Hz | 0,5 Hz | Vitesse de la modulation interne. |
| **MOD DEPTH** | 0 à 100 % | 25 % | Amplitude de la modulation (jusqu'à ±2 ms, ±3 ms en Ambient). Adoucit les résonances ; en excès, donne un effet chorus. |
| **WIDTH** | 0 à 200 % | 100 % | Largeur stéréo de la reverb. 0 % = mono, 100 % = naturel, 200 % = élargi. Le signal sec n'est pas touché. |

### Filtres d'entrée

Ces filtres agissent sur le signal qui entre dans la reverb, pas sur le signal sec.

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **LOW CUT** | 20 Hz à 1 kHz | 80 Hz | Retire les graves avant la reverb, pour éviter une queue boueuse. Pente 12 dB/oct. |
| **HIGH CUT** | 1 à 20 kHz | 12 kHz | Retire les aigus avant la reverb. Pente 12 dB/oct. En qualité Éco, il est plafonné à 9,6 kHz (à 48 kHz). |

### Amortissement de la queue

Ces trois réglages façonnent la manière dont la queue s'éteint selon la fréquence. CROSSOVER fixe la frontière entre graves et aigus.

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **CROSSOVER** | 100 Hz à 8 kHz | 800 Hz | Fréquence de séparation entre les deux bandes. |
| **BASS MULT** | 0,5× à 2× | 1× | Multiplie le DECAY sous le crossover. 2× = graves deux fois plus longs ; 0,5× = graves plus courts. |
| **HIGH DAMP** | 0 à 100 % | 40 % | Raccourcit la queue au-dessus du crossover : à 100 %, les aigus durent 10 % du DECAY. |

**Exemple** : avec un DECAY de 4 s, un BASS MULT de 1,5× et un HIGH DAMP de 50 %, les graves durent 6 s et les aigus 2,2 s.

---

## 6. Freeze et Clear

### Freeze

**FREEZE** fige la reverb : la queue tourne indéfiniment sans s'éteindre.

- L'entrée de la reverb est coupée par un fondu de 20 ms : ce que vous jouez ensuite passe en sec, sans s'ajouter à la nappe gelée.
- L'amortissement et la modulation sont suspendus, pour que la nappe reste stable.
- Le **bouton** et l'**entrée FRZ** s'additionnent : le freeze est actif si l'un des deux l'est. La LED du bouton s'allume dans les deux cas.
- Par défaut, l'entrée FRZ fonctionne comme une **gate** : le freeze dure tant que la tension reste haute (au-dessus de 1 V ; elle repasse basse sous 0,1 V).
- Dans le menu, **Freeze input toggles** change le comportement : chaque impulsion inverse alors l'état du freeze. Cet état est sauvegardé avec le patch.

Les réglages restent actifs pendant le freeze : changer MIX, WIDTH ou EARLY/LATE agit sur la nappe gelée.

### Clear

**CLEAR** (bouton ou impulsion sur l'entrée **CLR**) vide la reverb :

1. la sortie de reverb s'éteint en 5 ms ;
2. les mémoires internes sont effacées progressivement, en quelques dizaines de millisecondes ;
3. la reverb revient en 5 ms, vide.

La LED du bouton reste allumée pendant l'opération. Le signal sec continue de passer. Clear est utile pour couper net une longue queue ou un freeze, sur un temps fort par exemple.

---

## 7. Horloge et synchronisation

Branchez une horloge (une impulsion par temps) dans l'entrée **CLK**. La LED **CLK** clignote à chaque impulsion reçue.

**Détection** : AULA mesure l'intervalle entre deux fronts montants et fait la moyenne des trois derniers. Les intervalles acceptés vont de 5 ms à 2 s. Sans impulsion pendant 2 secondes, AULA revient au pré-délai libre.

**Pré-délai synchronisé** : tant que l'horloge est active, le bouton PRE-DELAY choisit l'une de ces dix divisions, du minimum au maximum de sa course :

| 1/32 | 1/16T | 1/16 | 1/8T | 1/8 | 1/8. | 1/4 | 1/4. | 1/2 | 1/1 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |

L'infobulle du bouton affiche la division choisie. Le pré-délai reste plafonné à 500 ms. À 120 BPM, la noire dure exactement 500 ms, et toute division plus longue est ramenée à cette valeur.

**Modulation synchronisée** : l'option **Sync mod rate to clock** du menu cale la modulation sur l'horloge, avec un cycle tous les 1, 2, 4 ou 8 temps. Le bouton MOD RATE est alors ignoré tant que l'horloge est active.

---

## 8. Entrées, sorties et CV

### Audio

| Jack | Niveau | Comportement |
| --- | --- | --- |
| **IN L** | ±5 V nominal | Entrée gauche, ou mono si IN R est libre |
| **IN R** | ±5 V nominal | Reprend IN L quand aucun câble n'est branché |
| **OUT L / OUT R** | ±5 V nominal | Saturation douce au-delà de ±5 V, plafond à ±10 V |

Une composante continue présente à l'entrée est retirée avant la reverb (filtre à 5 Hz). En mode bypass de Rack, les entrées passent directement aux sorties.

### CV des réglages

Chacun des 15 réglages continus possède un jack CV et un atténuverteur.

- Le CV attendu est de **±5 V**.
- L'atténuverteur va de **−100 % à +100 %** ; au centre (0 %), le CV n'a aucun effet.
- La valeur finale est : **position du bouton + CV ÷ 5 V × atténuverteur**, en fraction de la course du bouton, puis limitée aux bornes.
- Avec l'atténuverteur à 100 %, +5 V ajoute une course complète du bouton et −5 V en retire une.

Le CV suit la même courbe que le bouton. Sur DECAY par exemple, +1 V avec l'atténuverteur à 100 % ajoute un cinquième de course, soit un facteur d'environ 3,1 sur le temps de décroissance.

### Contrôles

| Jack | Signal | Effet |
| --- | --- | --- |
| **MODE** | 0 à 10 V | Ajoute un mode tous les 1,67 V à la position du bouton MODE, sans dépasser Ambient. Bouton sur Room : 0 V = Room, 5 V = Plate Bright, 10 V = Ambient. |
| **FRZ** | Gate (seuil 1 V) | Freeze tant que la gate est haute, ou bascule à chaque impulsion (voir section 6). |
| **CLR** | Trigger (seuil 1 V) | Vide la reverb. |
| **CLK** | Impulsions (seuil 1 V) | Horloge pour le pré-délai et la modulation synchronisés. |

Les entrées FRZ et CLR sont lues toutes les 16 échantillons : les impulsions doivent durer au moins 0,5 ms (1 ms est un standard sûr). L'entrée CLK est lue à chaque échantillon.

---

## 9. Menu contextuel

Clic droit sur le module.

| Option | Choix | Effet |
| --- | --- | --- |
| **Quality** | Eco (MetaModule), Standard, High | Niveau de qualité et de coût CPU (voir ci-dessous). Changer de qualité vide la reverb. |
| **Freeze input toggles** | Coché / décoché | L'entrée FRZ inverse l'état du freeze à chaque impulsion, au lieu de suivre une gate. |
| **Sync mod rate to clock** | Off, 1, 2, 4, 8 beats | Cale la modulation sur l'horloge. |
| **Input pad -6 dB** | Coché / décoché | Divise le niveau d'entrée par deux, pour les sources très chaudes. |

Ces options sont enregistrées avec le patch.

### Niveaux de qualité

| Qualité | Lignes à retard | Modulation | Particularité | Par défaut |
| --- | --- | --- | --- | --- |
| **Eco** | 4 | 2 lignes | Queue calculée à demi-fréquence ; bande passante de la reverb limitée vers 10 kHz | — |
| **Standard** | 8 | 4 lignes | — | Oui |
| **High** | 8 | 8 lignes, interpolation plus fine | Modulation la plus douce | — |

En Éco, les réflexions précoces utilisent 8 prises au lieu de 16.

---

## 10. Idées de patch

**Nappe gelée rythmique** — Envoyez un accord dans AULA (mode Hall ou Ambient, DECAY long). Branchez une gate lente dans FRZ : chaque gate fige l'accord du moment. Jouez par-dessus en sec, et déclenchez CLR à la fin de la phrase.

**Pré-délai en rythme** — Branchez l'horloge de votre séquenceur dans CLK et réglez PRE-DELAY sur 1/8. Sur une caisse claire en Plate Bright, l'attaque de la reverb tombe en double-croche décalée.

**Espace qui respire** — Un LFO lent dans le CV de SIZE (atténuverteur à 20 %) fait doucement varier la hauteur de la queue : un effet proche d'un chorus tape.

**Changements de scène** — Un séquenceur pas à pas dans le jack MODE fait passer de Room à Hall au fil des sections du morceau. Chaque changement coupe la queue précédente : placez-les sur les débuts de phrase.

**Queue sombre et longue** — Mode Plate Dark, DECAY 10 s, BASS MULT 0,7×, HIGH DAMP 70 % : une queue longue qui ne masque ni les graves ni les aigus du mix.

**Ducking manuel** — Envoyez une enveloppe inversée de la grosse caisse dans le CV de MIX (atténuverteur négatif) : la reverb s'efface à chaque coup et remonte entre eux.

---

## 11. Caractéristiques techniques

| Élément | Valeur |
| --- | --- |
| Format | 24 HP, stéréo |
| Plateformes | VCV Rack 2 (Windows, macOS Intel et ARM, Linux) |
| Fréquences d'échantillonnage | 44,1 à 192 kHz ; le son reste identique quel que soit le réglage |
| Niveaux audio | ±5 V nominal en entrée et en sortie ; saturation douce jusqu'à ±10 V |
| Jacks | 23 : 2 entrées audio, 2 sorties audio, 15 entrées CV, 4 entrées de contrôle |
| Modes | 6 (Room, Chamber, Hall, Plate Bright, Plate Dark, Ambient) |
| Decay | 0,1 à 30 s, précision ±10 % aux fréquences moyennes |
| Pré-délai | 0 à 500 ms, ou 10 divisions d'horloge |
| Changement de mode | Fondu de sortie 25 ms, vidage, fondu d'entrée 25 ms |
| Lissage des réglages | 10 ms (Size : 100 ms, pré-délai : 20 ms) |
| Mémoire | Environ 1,1 Mo par instance à 48 kHz, 4,6 Mo à 192 kHz |
| Licence | GPL-3.0 ou ultérieure |

---

## Annexe : 4ms MetaModule

Sur le MetaModule, le menu contextuel est accessible par le menu du module.

- La qualité **Eco** est choisie par défaut : elle est conçue pour laisser de la place au reste du patch sur le processeur du MetaModule.
- Prévoyez une ou deux instances d'AULA par patch. Une reverb reste l'un des modules les plus gourmands.
- Si vous entendez des craquements, revenez en Eco ou retirez une instance.
- Les 12 boutons du MetaModule peuvent être assignés à n'importe quel réglage d'AULA, atténuverteurs compris.
- Un patch préparé dans VCV Rack garde ses options (qualité, mode du freeze, sync) en passant sur le MetaModule.
