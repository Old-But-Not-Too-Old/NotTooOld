# GROOVE DRUMS — Guide utilisateur

**Module : Groove Drums** · 24 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule))

<p align="center"><img src="img/GrooveDrums_panel.png" alt="Façade de Groove Drums dans VCV Rack" width="432"></p>

Groove Drums est un **séquenceur de rythmes** qui joue des motifs de batterie classiques de **house** et de **techno**. Il pilote cinq voix : grosse caisse (**kick**), caisse claire (**snare**), **clap**, charleston fermée (**CH**) et charleston ouverte (**OH**). Il ne produit pas de son : ses sorties de gate et d'accent déclenchent vos modules de batterie.

On choisit un **style**, puis pour chaque instrument une **variante** plus ou moins chargée. Le bouton **VARIATION** ajoute des ornements, des petites mutations et des fills, sans jamais perdre le motif d'origine. **HUMANIZE** décale légèrement les coups pour un jeu moins mécanique.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [La façade](#2-la-façade)
3. [Horloge et tempo](#3-horloge-et-tempo)
4. [Styles et variantes](#4-styles-et-variantes)
5. [Variation et fills](#5-variation-et-fills)
6. [Humanize](#6-humanize)
7. [Shift, Len et Gate](#7-shift-len-et-gate)
8. [Sorties](#8-sorties)
9. [Idées d'utilisation](#9-idées-dutilisation)
10. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez les sorties **GATE** de KICK, SNARE et CLAP, et **CH GATE** / **OH GATE** de HATS, sur les entrées de déclenchement de vos modules de batterie.
2. Sans horloge branchée, Groove Drums joue tout de suite à **124 BPM** (bouton **TEMPO**).
3. Tournez **STYLE** pour changer de genre ; le changement se fait au début de la mesure suivante.
4. Tournez les boutons **VARIANT** de chaque instrument pour un motif plus simple ou plus chargé. L'infobulle de Rack affiche le nom de la variante.
5. Montez **VARIATION** sur un ou deux instruments pour faire vivre le rythme.

---

## 2. La façade

- **MASTER** (à gauche) : TEMPO et la LED d'horloge, STYLE, HUMANIZE, RATE ; les entrées STYLE (CV) et FILL ; dans le cadre du bas, les entrées CLOCK et RESET.
- **KICK, SNARE, CLAP** : une colonne par instrument, avec sa LED d'activité, VARIANT, VARIATION, SHIFT, LEN, GATE, l'entrée VAR CV, et en bas les sorties GATE et ACCENT.
- **HATS** : la même colonne, avec deux LED (CH et OH) et quatre sorties : CH GATE, OH GATE, CH ACC, OH ACC. Les deux charlestons partagent les mêmes réglages.

---

## 3. Horloge et tempo

- **Sans horloge externe**, Groove Drums suit son horloge interne, réglée par **TEMPO** (30 à 240 BPM, défaut 124).
- **Avec une horloge sur CLOCK**, TEMPO ne sert plus. Si l'horloge s'arrête, le séquenceur s'arrête aussi (il ne repasse pas sur son horloge interne).
- **RATE** indique ce que représente une impulsion de l'horloge externe (un « pas » = une double croche) :

| RATE | Une impulsion vaut | Usage |
|---|---|---|
| /4 | 1/4 de pas | horloge à 16 impulsions par noire |
| /2 | 1/2 pas | horloge en triples croches |
| **x1** (défaut) | 1 pas | horloge en doubles croches |
| x2 | 2 pas | horloge en croches |
| x3 | 3 pas | horloge en croches pointées |
| x4 | 4 pas | horloge en noires (un « beat ») |
| /6 | 1/6 de pas | horloge à 24 impulsions par noire (24 ppqn, DIN sync, MIDI) |

Avec x2, x3 et x4, les pas intermédiaires sont placés en mesurant l'intervalle entre deux impulsions.

- **RESET** : un trigger ramène le séquenceur au début de la mesure. Le pas suivant (immédiatement avec l'horloge interne, à la prochaine impulsion avec une horloge externe) est le premier temps.
- La **LED d'horloge** clignote à chaque pas.

---

## 4. Styles et variantes

**STYLE** choisit l'un des cinq styles. L'entrée **STYLE** (CV) s'ajoute au bouton : **2,5 V = un style de plus**. Un changement de style prend effet au début de la mesure suivante.

Chaque instrument a **4 variantes** par style, de la plus sobre (1) à la plus chargée (4), choisies avec son bouton **VARIANT**.

| Style | Variantes Kick | Snare | Clap | Hats |
|---|---|---|---|---|
| **1. Deep House** | Four, Pickup, Lazy, Skip | Soft back, Rim synco, Ghosted, Rim 3-3-2 | Backbeat, Flam, Late, Pushed | Open only, Eighths, Shuffle, Sparse open |
| **2. Classic House** | Four, Pickup, Jack, Push | Backbeat, Tail, Ghost 16, Chicago | Backbeat, Flam, 3-and, Tail | 909 16ths, Closed 8ths, Offbeat acc, Open 8ths |
| **3. Tech House** | Four, Ghosted, Rolling, Bounce | Backbeat, Pre-ghost, Ghost roll, Push | Backbeat, Long, Synco, Triple | Rolling 16, Shuffle, Groove, Sizzle |
| **4. Minimal Techno** | Four, Ghosted, Drop 14, Syncopated | Rim offbeat, Rim 3-3-2, Tick, Backbeat | Soft back, Beat 4, Offset, Sparse 32 | Offbeat tick, 16ths soft, Open off, Polymeter 3 |
| **5. Techno** | Four, Rumble, Drive, Pound | Backbeat, Ghost, Roll 32, Offbeat | Backbeat, Flam, Synco, Every beat | Offbeat open, 16th drive, 16th + open, Ride-ish |

Les motifs font une mesure (16 pas) ou deux (32 pas). Pour les charlestons, une OH et une CH sur le même pas donnent une OH ; une CH coupe l'OH en cours (sa sortie de gate retombe).

---

## 5. Variation et fills

Chaque motif contient des coups **accentués**, des coups **normaux** et des **ornements** (ghost notes), qui ne sont joués qu'avec de la variation. **VARIATION** (0 à 100 %) agit par paliers :

| VARIATION | Ce qui se passe |
|---|---|
| 0 % | Le motif exact, sans ornement. |
| 1 à 33 % | Les ornements apparaissent, de plus en plus souvent. Les accents bougent un peu. |
| 34 à 66 % | En plus, des **mutations** ponctuelles propres à chaque instrument (environ une par mesure vers 66 %), puis retour au motif à la mesure suivante. |
| 67 à 100 % | En plus, des **fills** sur la dernière mesure de chaque groupe de 4 mesures, plus marqués toutes les 8 mesures. |

Les mutations restent dans le langage de chaque instrument :

- **Kick** : anticipation en fin de mesure, double coup, suppression d'un coup hors temps (le premier temps n'est jamais supprimé).
- **Snare / Clap** : flam avant le contretemps, ghost note voisine, roulement de 2 à 4 doubles croches en fin de mesure.
- **Hats** : OH déplacée d'une double croche, paire de CH ajoutée, CH supprimée, accent déplacé.

Le motif ne dérive jamais : chaque mesure est recalculée à partir du motif de base.

L'entrée **VAR CV** s'ajoute au bouton VARIATION : **±5 V = ±100 %**.

**Entrée FILL** : un trigger force un grand fill sur tous les instruments, quelle que soit la valeur de VARIATION. S'il arrive pendant la première moitié de la mesure, le fill joue à la fin de cette mesure ; sinon, à la fin de la mesure suivante.

**Graine** : les variations sont tirées au hasard, mais de façon reproductible : la même mesure rejoue les mêmes variations. Le menu contextuel (clic droit) **New variation seed** tire une autre série de variations. La graine est enregistrée avec le patch.

---

## 6. Humanize

**HUMANIZE** (0 à 100 %, commun à tous les instruments) retarde légèrement chaque coup, au hasard. À 100 %, le retard va au plus jusqu'à :

| Voix | Retard maximum |
|---|---|
| Kick | 1,5 ms (le kick reste serré) |
| Snare, Clap | 5 ms, avec une tendance à jouer un peu en arrière |
| CH, OH | 8 ms |

Les coups ne sont jamais avancés, seulement retardés. À fort Humanize, quelques accents changent aussi de place (un coup accentué peut perdre son accent, un contretemps peut en gagner un), sauf le kick du premier temps.

---

## 7. Shift, Len et Gate

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **SHIFT** | −15 à +15 pas | 0 | Décale le motif dans le temps. +1 : tout arrive une double croche plus tard. |
| **LEN** | Auto, 1 à 64 pas | Auto | Longueur du cycle. Auto : la longueur du motif (16 ou 32). Plus court : seuls les premiers pas du motif tournent en boucle. Différente de 16 : l'instrument se décale par rapport à la mesure (polyrythmie). |
| **GATE** | 5 à 95 % d'un pas | 25 % | Durée des gates de l'instrument. |

Exemple de polyrythmie : LEN 12 sur les hats pendant que le kick reste en Auto (16).

---

## 8. Sorties

Chaque voix a deux sorties, à 10 V quand elles sont actives :

- **GATE** : un gate à chaque coup, de la durée réglée par GATE.
- **ACCENT** : un gate de même durée, uniquement sur les coups accentués. Branchez-le sur l'entrée d'accent de votre module de batterie.

Les LED d'activité s'allument à chaque coup.

---

## 9. Idées d'utilisation

- **Batterie complète** : KICK GATE vers un module de grosse caisse, CLAP GATE et CLAP ACCENT vers TRIG et ACC d'un clap, CH GATE / OH GATE et CH ACC / OH ACC vers une paire de charlestons avec entrée d'accent.
- **Morceau qui évolue** : un LFO très lent ou un séquenceur de CV sur l'entrée STYLE, et un LFO sur VAR CV des hats.
- **Fills à la main** : un bouton poussoir (ou un trigger toutes les 16 mesures) sur FILL.
- **Synchronisation** : l'horloge d'une boîte à rythmes ou d'un séquenceur MIDI en 24 ppqn sur CLOCK (RATE /6), son départ sur RESET.

---

## Annexe : 4ms MetaModule

- Groove Drums fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, mêmes motifs.
- La commande **New variation seed** passe par le menu du module, si votre version du firmware MetaModule l'affiche. La graine est enregistrée dans le patch : un patch préparé dans VCV Rack la conserve.
