# AULA LIVE — Guide utilisateur

**Module : AULA Live** · 10 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo · version 0.1

<p align="center"><img src="img/AulaLive_panel.png" alt="Façade d’AULA Live dans VCV Rack" width="180"></p>

AULA Live est une **reverb stéréo algorithmique** pensée pour le jeu en direct. Elle tient en 10 HP, avec six boutons et dix jacks :

- quatre espaces, **Room**, **Hall**, **Plate** et **Ambient**, chacun avec ses propres réglages internes, choisis pour sonner juste sans retouche ;
- une queue réglable de 0,1 à 30 s et une taille d'espace modulable ;
- un seul bouton, **COLOR**, qui teinte la reverb du plus chaud au plus brillant sans changer son volume ;
- un gel de la queue (**FREEZE**) et un effacement instantané (**CLEAR**), pilotables par gate et trigger.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Vue d'ensemble du panneau](#2-vue-densemble-du-panneau)
3. [Les quatre modes](#3-les-quatre-modes)
4. [Réglages](#4-réglages)
5. [Le bouton Color](#5-le-bouton-color)
6. [Freeze et Clear](#6-freeze-et-clear)
7. [Entrées, sorties et CV](#7-entrées-sorties-et-cv)
8. [Menu contextuel](#8-menu-contextuel)
9. [Jouer en direct](#9-jouer-en-direct)
10. [Caractéristiques techniques](#10-caractéristiques-techniques)
11. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez votre source dans **IN L**. Pour une source stéréo, utilisez aussi **IN R**. Sans câble, IN R reprend le signal de IN L.
2. Branchez **OUT L** et **OUT R** vers la suite de votre système.
3. Choisissez un espace avec **MODE**, puis réglez **MIX**, **DECAY** et **SIZE**.
4. Tournez **COLOR** pour assombrir (vers WARM) ou éclaircir (vers BRIGHT) la reverb.

Bouton COLOR au centre, chaque mode sonne avec son réglage de référence : c'est un bon point de départ.

---

## 2. Vue d'ensemble du panneau

| Zone | Contenu |
| --- | --- |
| **En haut** | Bouton MODE au centre ; LED Room et Hall à sa gauche, Plate et Ambient à sa droite |
| **Au milieu** | MIX, DECAY, SIZE, PRE-DELAY, COLOR, bouton FREEZE |
| **En bas, 1re rangée** | Jacks CV : DECAY, SIZE, MIX, COLOR |
| **En bas, 2e rangée** | Jacks FREEZE (gate) et CLEAR (trigger), LED de Clear |
| **En bas, 3e rangée** | IN L, IN R, OUT L, OUT R |

---

## 3. Les quatre modes

| Mode | Caractère | Réflexions précoces | Modulation |
| --- | --- | --- | --- |
| **Room** | Pièce réaliste et proche | Marquées | Moyenne |
| **Hall** | Grand espace, montée lente | Présentes, espacées | Moyenne |
| **Plate** | Plaque, attaque immédiate | Presque absentes | Plus rapide |
| **Ambient** | Nappe large et très lisse | Discrètes | Lente et ample |

Pour une plaque sombre, choisissez **Plate** et tournez COLOR vers WARM.

**Changer de mode coupe la queue** : la reverb s'éteint en 25 ms, se vide, puis revient en 25 ms avec le nouvel espace. Le signal sec n'est jamais interrompu. En live, changez de mode sur un début de phrase plutôt qu'au milieu d'une queue.

---

## 4. Réglages

| Réglage | Plage | Défaut | Effet |
| --- | --- | --- | --- |
| **MIX** | 0 à 100 % | 35 % | Dosage sec/reverb à puissance constante. 100 % sur un bus d'effet. |
| **DECAY** | 0,1 à 30 s | 1,8 s | Durée de la queue (temps pour perdre 60 dB, aux fréquences moyennes). |
| **SIZE** | 0 à 100 % | 50 % | Taille de l'espace. Tourner SIZE pendant que la queue sonne fait glisser sa hauteur. |
| **PRE-DELAY** | 0 à 500 ms | 10 ms | Retard avant la reverb. Pas de CV sur ce réglage. |
| **COLOR** | −100 % (WARM) à +100 % (BRIGHT) | 0 % | Teinte de la reverb (voir section 5). |

Avec un DECAY de plusieurs dizaines de secondes, la reverb devient plus forte : baissez MIX en conséquence.

---

## 5. Le bouton Color

COLOR agit sur sept réglages internes à la fois. Les variations restent modérées : on peut le balayer en direct, ou le moduler, sans casser le son ni provoquer de clic.

| Réglage interne | WARM (−100 %) | Centre (0 %) | BRIGHT (+100 %) | Ce que vous entendez |
| --- | --- | --- | --- | --- |
| Coupe-haut d'entrée | 5 kHz | 12 kHz | 18 kHz | Brillance de la reverb |
| Amortissement des aigus | 75 % | 40 % | 15 % | Les aigus s'éteignent plus ou moins vite |
| Durée des graves | 1,4× | 1× | 0,8× | Queue plus ronde ou plus serrée |
| Coupe-bas d'entrée | 40 Hz | 80 Hz | 160 Hz | Moins de graves envoyés dans la reverb |
| Diffusion | 85 % | 70 % | 60 % | Attaque plus lisse ou plus détaillée |
| Profondeur de modulation | 15 % | 25 % | 40 % | Queue plus stable ou plus vivante |
| Largeur stéréo | 80 % | 100 % | 140 % | Image plus centrée ou plus large |

**Volume constant** : sans correction, le côté WARM sonnerait environ 4 dB plus bas et le côté BRIGHT 2 dB plus haut. AULA Live compense automatiquement : le niveau de la reverb reste le même sur toute la course de COLOR.

**En qualité Eco**, la reverb est limitée vers 10 kHz : sur le côté BRIGHT, l'ouverture du coupe-haut s'arrête vers 9,6 kHz, mais l'amortissement, la largeur et la modulation continuent d'évoluer.

---

## 6. Freeze et Clear

### Freeze

Le bouton **FREEZE** ou une gate sur le jack **FREEZE** fige la reverb : la queue tourne indéfiniment.

- Ce que vous jouez ensuite passe en sec, sans s'ajouter à la nappe gelée.
- Le bouton et le jack s'additionnent : le freeze est actif si l'un des deux l'est. La LED du bouton s'allume dans les deux cas.
- Par défaut, le jack suit une gate (haute au-dessus de 1 V, basse sous 0,1 V). L'option **Freeze input toggles** du menu fait basculer le freeze à chaque impulsion.
- MIX et COLOR restent actifs sur la nappe gelée : COLOR change alors seulement la largeur stéréo et le niveau.

### Clear

Une impulsion sur le jack **CLEAR** vide la reverb : sortie coupée en 5 ms, mémoires effacées en quelques dizaines de millisecondes, retour en 5 ms. La petite LED à côté du jack s'allume pendant l'opération. Il n'y a pas de bouton Clear en façade : envoyez une impulsion sur ce jack depuis un autre module (bouton, séquenceur, horloge).

---

## 7. Entrées, sorties et CV

### Audio

| Jack | Niveau | Comportement |
| --- | --- | --- |
| **IN L** | ±5 V nominal | Entrée gauche, ou mono si IN R est libre |
| **IN R** | ±5 V nominal | Reprend IN L quand aucun câble n'est branché |
| **OUT L / OUT R** | ±5 V nominal | Saturation douce au-delà de ±5 V, plafond à ±10 V |

### CV

Les quatre jacks CV n'ont pas d'atténuverteur. Règle commune : **±5 V déplacent le réglage d'une demi-course** dans un sens ou dans l'autre.

| Jack | Effet de +5 V | Exemple |
| --- | --- | --- |
| **DECAY** | +½ course de DECAY | Bouton au centre : un LFO ±5 V balaie toute la plage de 0,1 à 30 s |
| **SIZE** | +50 % de taille | Bouton à 50 % : ±5 V couvrent 0 à 100 % |
| **MIX** | +50 % de mix | Une enveloppe inversée fait s'effacer la reverb sur les attaques |
| **COLOR** | +100 % de Color | Bouton au centre : ±5 V vont de WARM à BRIGHT |

Pour une modulation plus discrète, réduisez l'amplitude à la source (LFO, séquenceur) ou avec un atténuateur.

### Contrôles

| Jack | Signal | Effet |
| --- | --- | --- |
| **FREEZE** | Gate (seuil 1 V) | Freeze tant que la gate est haute, ou bascule à chaque impulsion |
| **CLEAR** | Trigger (seuil 1 V) | Vide la reverb |

Les impulsions doivent durer au moins 0,5 ms (1 ms est un standard sûr).

---

## 8. Menu contextuel

| Option | Choix | Effet |
| --- | --- | --- |
| **Quality** | Eco (MetaModule), Standard, High | Niveau de qualité et de coût CPU. Standard par défaut. Eco limite la bande passante de la reverb vers 10 kHz et coûte le moins de CPU. Changer de qualité vide la reverb. |
| **Freeze input toggles** | Coché / décoché | Le jack FREEZE bascule l'état à chaque impulsion au lieu de suivre une gate. |
| **Input pad -6 dB** | Coché / décoché | Divise le niveau d'entrée par deux. |

Ces options sont enregistrées avec le patch.

---

## 9. Jouer en direct

Avec six réglages seulement, AULA Live se prête bien au mapping MIDI : chaque réglage peut avoir son bouton physique sur un contrôleur. Par ordre d'utilité : MIX, DECAY, COLOR, SIZE, PRE-DELAY, puis MODE pour les changements de scène. Assignez **FREEZE** à un bouton ou à une gate pour geler un accord à la volée.

**Gestes utiles**

- **Montée** : COLOR de WARM vers BRIGHT et DECAY vers le haut sur quelques mesures, pour ouvrir l'espace avant un refrain.
- **Gel et relance** : FREEZE sur un accord, jouez par-dessus en sec, puis CLEAR sur le temps fort suivant.
- **Respiration** : LFO lent sur le CV de SIZE, avec une faible amplitude, pour un léger effet de chorus.
- **Ducking** : enveloppe inversée de la grosse caisse sur le CV de MIX.

---

## 10. Caractéristiques techniques

| Élément | Valeur |
| --- | --- |
| Format | 10 HP, stéréo |
| Fréquences d'échantillonnage | 44,1 à 192 kHz |
| Niveaux audio | ±5 V nominal ; saturation douce jusqu'à ±10 V |
| Jacks | 10 : 2 entrées audio, 2 sorties audio, 4 entrées CV, 2 entrées de contrôle |
| Modes | 4 (Room, Hall, Plate, Ambient) |
| Decay | 0,1 à 30 s, précision ±10 % aux fréquences moyennes |
| Pré-délai | 0 à 500 ms |
| Lissage des réglages | 10 ms (Size : 100 ms, pré-délai : 20 ms) |
| Mémoire | Environ 1,1 Mo par instance à 48 kHz, 4,6 Mo à 192 kHz |
| Licence | GPL-3.0 ou ultérieure |

---

## Annexe : 4ms MetaModule

AULA Live a été dessinée pour les 12 boutons du MetaModule : ses 6 réglages peuvent tous avoir leur bouton physique, et il en reste 6 pour le reste du patch.

**Mapping suggéré**

| Bouton du MetaModule | Réglage d'AULA Live | Pourquoi |
| --- | --- | --- |
| 1 | MIX | Le geste le plus fréquent |
| 2 | DECAY | Allonger une queue sur une fin de phrase |
| 3 | COLOR | Teinter la reverb en jouant |
| 4 | SIZE | Glissements de hauteur expressifs |
| 5 | PRE-DELAY | Réglage de départ, rarement touché |
| 6 | MODE | Changements de scène |

- **Qualité** : Eco est le réglage par défaut sur le MetaModule. Si votre patch craque, restez en Eco et limitez-vous à une ou deux reverbs.
- **Clear** : il n'y a pas de bouton Clear ; envoyez une impulsion sur le jack CLEAR depuis un autre module ou une entrée du MetaModule.
- **Modulation** : pour une modulation CV plus discrète, réduisez aussi l'amplitude dans le mapping du MetaModule.
