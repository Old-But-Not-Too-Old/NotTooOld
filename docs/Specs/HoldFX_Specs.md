# HoldFX — Spécifications (v0.4, ajout de MIX ; conforme au code ; calibrage à l'écoute à faire)

# Contexte

Multi-effet stéréo à jouer en direct, pour VCV Rack 2 et le 4ms MetaModule (même code source, cf. `CLAUDE.md`). Huit effets simples en série, chacun avec **un bouton et deux potards** : l'effet est actif tant qu'on tient le bouton, et plusieurs effets peuvent être tenus ensemble. Usage visé : **drones**, avec des passages rythmiques. Les effets doivent donc pouvoir entrer et sortir lentement, rester tenus longtemps sans défaut, et aussi claquer net en rythme. Le module se place **en fin de chaîne**, dans un patch où d'autres modules tournent déjà : il doit rester léger. Il n'a pas de reverb ; on utilise un module dédié à côté.

- Slug et nom : **`HoldFX`** / **HoldFX**. Statut `dev` dans `modules.json`, catégorie `effects`.
- Description : *« Eight hold-to-play stereo effects in series: roll, tape, gate, drive, crush, filter, ping-pong delay, EQ; plus freeze, slow fades and latch for drones »*. Tags : `Effect`, `Delay`, `Distortion`, `Filter`, `Equalizer`.
- La façade suit le plan d'un contrôleur à 16 potards, 8 pads et 4 flèches. Aucun nom de marque de contrôleur dans le nom, le slug ou sur la façade ; le guide pourra donner un exemple de réglage.
- Organisation :
  - `src/HoldFX.cpp` : module et widget ;
  - `src/HoldFxDsp.hpp` : les effets et la chaîne ;
  - `src/HoldFxControl.hpp` : appuis, LATCH, QUANT, horloge, fondus ;
  - `src/HoldFxLayout.hpp` : généré avec le SVG par `tools/HoldFX/make_panel.py`.
- Les deux en-têtes DSP et contrôle sont sans dépendance à Rack, et testés par `tests/HoldFX_test.cpp`.
- Aucune allocation dans `process()`.

Les valeurs marquées *(à calibrer)* sont des points de départ, à ajuster à l'écoute.

# 1. Contrôles

| Contrôle | Rôle |
|---|---|
| Potards 1–8 (rangée du haut) | premier paramètre des effets 1 à 8 |
| Potards 9–16 (rangée du bas) | second paramètre des effets 1 à 8 |
| Pads 1–8 (avec LED) | activent les effets 1 à 8 |
| ▲ **TAP** (avec LED) | tap tempo ; la LED bat à la noire |
| ▼ **LATCH** (avec LED) | bascule : les pads deviennent des interrupteurs |
| ◀ **FREEZE** (avec LED) | fige le son ; se joue comme un pad |
| ▶ **QUANT** (avec LED) | bascule : cale le départ des effets rythmiques sur la double croche |
| **FADE** | durée d'entrée et de sortie des effets ; sans équivalent sur le contrôleur visé |
| **MIX** (avec entrée CV) | dosage global entre le son d'entrée et les effets (§ 4) ; défaut 100 % ; sans équivalent sur le contrôleur visé |

Les boutons sont momentanés et le module ne réécrit jamais ses paramètres : MIDI-MAP réapplique en permanence la dernière valeur CC reçue. Les états LATCH, QUANT et « effet verrouillé » sont internes au module.

## Activation d'un effet

Un effet est **demandé** si au moins une de ces conditions est vraie :
- LATCH est éteint et son pad est tenu ;
- l'effet est verrouillé (LATCH allumé) ;
- son entrée gate est haute.

**LATCH allumé** : chaque appui sur un pad inverse l'état verrouillé de cet effet. **En allumant LATCH**, les effets dont le pad est tenu se verrouillent. **En éteignant LATCH**, tous les verrous tombent : c'est le geste « tout relâcher », et les effets sortent selon FADE. FREEZE suit les mêmes règles, sans entrée gate.

## LEDs des pads

| État | LED |
|---|---|
| inactif | éteinte |
| tenu, ou gate haut | verte |
| verrouillé | ambre |
| en attente du départ (QUANT) | clignote vite |
| en train de sortir, ou queue de DELAY audible | verte faible |

# 2. FADE

Chaque effet a une enveloppe `e` de 0 à 1, linéaire, qui met FADE secondes pour un trajet complet. Elle est adoucie par `e²(3 − 2e)`. Si on relâche avant la fin, elle repart de sa valeur courante, sans saut.

- Plage : **5 ms à 10 s**, loi exponentielle. Défaut : 5 ms.
- Ce que pilote l'enveloppe dépend de l'effet :

| Effet | Action de l'enveloppe |
|---|---|
| FREEZE, ROLL | fondu à puissance constante entre le son direct et l'effet |
| TAPE | entrée : fondu fixe de 5 ms, car TIME règle déjà le glissement ; sortie : fondu à puissance constante vers le son direct |
| GATE | profondeur du hachage, de 0 à 100 % |
| DRIVE, CRUSH | fondu linéaire entre le son direct et l'effet (signaux corrélés) |
| FILTER | la coupure glisse du neutre vers la position de FREQ, et la résonance monte avec elle : un FADE long donne un balayage automatique |
| DELAY | niveau d'**envoi** dans l'effet ; la queue n'est jamais coupée |
| EQ | gains des deux bandes, en dB, de 0 à la valeur réglée |

# 3. Tempo, TAP et QUANT

- **CLOCK non branchée** : tempo interne de 30 à 300 BPM, réglé par TAP (moyenne des 4 derniers intervalles ; un écart de plus de 2 s recommence la mesure). Défaut 120 BPM, enregistré avec le patch. Un TAP recale aussi la phase sur la noire.
- **CLOCK branchée** (front montant, seuil 1 V) : la période est mesurée et TAP est ignoré. Si l'horloge s'arrête, le dernier tempo continue.
- Résolution de l'entrée CLOCK (menu) : 1 impulsion = 1 double croche (défaut), 1 croche, 1 noire, 24 PPQN.
- **QUANT allumé** :
  - le départ de ROLL, TAPE et GATE attend la prochaine double croche ;
  - un appui relâché avant ce départ joue quand même, pendant une double croche ;
  - la sortie est immédiate ;
  - la phase de GATE suit l'horloge.
- **QUANT éteint** : départ immédiat ; GATE commence ouvert, à l'instant de l'appui.
- Toute durée synchronisée trop longue pour sa mémoire est divisée par 2 jusqu'à tenir : elle reste en rythme.

# 4. Chaîne audio

```
IN ─► FREEZE ─► ROLL ─► TAPE ─► GATE ─► DRIVE ─► CRUSH ─► FILTER ─► DELAY ─► EQ ─► limiteur ─► MIX ─► OUT
 │                                                                                                  ▲
 └──────────────────────────────── son direct ──────────────────────────────────────────────────────┘
```

L'ordre est celui de la façade, de gauche à droite. FREEZE est en tête : la nappe figée passe dans tous les autres effets. DELAY s'ajoute au son direct, les autres effets le remplacent. EQ est en dernier : il corrige tout le mélange, échos compris.

**Sans aucun effet actif ni queue, la sortie est identique à l'entrée** tant que le signal reste sous le seuil du limiteur.

**Limiteur de sortie** : saturation douce, transparente jusqu'à 7 V, plafond à 10,5 V (`softLimit` de `src/dsp/FastMath.hpp`, 1,0 = 7 V). Toujours actif, sur le son traité.

**MIX** : `sortie = direct + MIX × (traité − direct)`, lissé sur 5 ms. Loi linéaire : sans effet actif, les deux côtés sont le même signal et MIX ne change rien. À 0 %, la sortie est exactement l'entrée, échos compris dans ce qui est coupé ; les effets continuent de tourner. Comme tout est en série, un MIX intermédiaire laisse entendre le son direct sous GATE, TAPE, ROLL et FREEZE.

# 5. Les effets

## FREEZE (flèche ◀)

Transforme le son de l'instant en nappe continue.

- Mémoire stéréo de 2 s, enregistrée en permanence et figée à l'appui.
- Lecture par deux grains qui se recouvrent (environ 1 s *(à calibrer)*), départs tirés au hasard dans la mémoire, mêmes positions à gauche et à droite.
- Autour de chaque départ, une recherche de corrélation (étalée sur 384 échantillons) choisit la position la mieux en phase avec le grain en cours, et les gains du fondu en tiennent compte. Sans cela, un son tenu pulserait à chaque fondu. TAPE fait de même pour ses sauts.
- L'enregistrement reprend quand la sortie est finie. Un nouvel appui pendant la sortie reprend la même nappe.

## 1. ROLL — LEN / PITCH

Répète en boucle le dernier fragment reçu.

- **LEN** : 1/64, 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4, 1/2, 1 mesure. Défaut 1/16.
- **PITCH** : de −4 à +4 demi-tons **par répétition**, par demi-demi-ton, centre = 0. Le décalage cumulé s'arrête à ±2 octaves. Défaut 0. La durée d'une répétition ne change pas : seule la vitesse de lecture change, en rebouclant dans le fragment si nécessaire.
- Le fragment est celui qui **précède** le départ : la répétition commence donc tout de suite.
- Changer LEN pendant la boucle agit à la répétition suivante, sur la fin du même fragment (accélération de roulement).
- **Raccord** : la fin de la boucle se fond dans le son qui précédait le fragment, sur `min(LEN / 8, 50 ms)` *(à calibrer)*. L'attaque du fragment reste intacte, et les boucles longues n'ont pas de clic.
- Un appui pendant le fondu de 5 ms d'une relance attend la fin de ce fondu.
- **Mémoire** : deux banques stéréo de 4 s (plus la marge du raccord). L'une joue, l'autre continue d'enregistrer, pour pouvoir relancer ROLL aussitôt. S'il n'y a pas encore assez de son enregistré, on réutilise le fragment précédent ; s'il n'y en a pas, le son direct passe en attendant.

## 2. TAPE — TIME / SPEED

Change la vitesse de lecture, comme une bande qu'on ralentit ou qu'on inverse.

- **TIME** : durée du glissement de la vitesse normale à la vitesse visée, 50 ms à 10 s, loi exponentielle. Défaut 1 s.
- **SPEED** : vitesse visée. À gauche −1 (arrière), au centre **0 (stop)**, à droite +0,5 (une octave plus bas). Linéaire par moitié, avec un cran au centre. Défaut 0.
- **Tenue illimitée** : lire moins vite que le direct accumule du retard. Quand il dépasse 2 s, la lecture saute vers le son récent avec un fondu de 200 ms *(à calibrer)*. La demi-vitesse et l'arrière peuvent donc rester tenus.
- À l'approche de l'arrêt, le niveau descend à zéro (`|vitesse| < 0,05`), pour ne pas laisser de tension continue en sortie.
- Au relâchement, retour au son direct selon FADE.
- Mémoire stéréo de 2,7 s, distincte de celle de ROLL : TAPE doit enregistrer la sortie de ROLL.

## 3. GATE — DIV / SHAPE

Hache le son en direct, sans le répéter.

- **DIV** (durée d'un cycle) : 4 mesures, 2 mesures, 1 mesure, 1/2, 1/2T, 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32. Défaut 1/8.
- **SHAPE** : de 0 (sinusoïde, trémolo) à 1 (carré, flancs de 1 ms). Cycle ouvert à 50 %. Défaut 0,5.

## 4. DRIVE — DRIVE / TONE

- **DRIVE** : gain de 0 à 36 dB dans une saturation douce, avec compensation du niveau *(à calibrer)*. Défaut 40 %.
- **TONE** : passe-bas après saturation, 800 Hz à 20 kHz. Défaut 70 %.
- Anti-repliement par ADAA du premier ordre, **sans suréchantillonnage** (formule de `src/GreaseDsp.hpp`), pour ménager le CPU.

## 5. CRUSH — RATE / BITS

Vers la droite, le son est **plus dégradé** pour les deux potards.

- **RATE** : fréquence d'échantillonnage, de celle du moteur à 200 Hz, loi exponentielle. Défaut : environ 6 kHz.
- **BITS** : 16 à 2 bits, valeur continue, pleine échelle ±10 V. Défaut 12 bits.
- Le repliement est voulu : pas de filtre.

## 6. FILTER — FREQ / RESO

- **FREQ** : centre = neutre (zone morte de ±3 %). À gauche, passe-bas de 20 kHz à 40 Hz ; à droite, passe-haut de 20 Hz à 8 kHz. Défaut : passe-bas vers 800 Hz.
- **RESO** : Q de 0,6 à 12, sans auto-oscillation. Défaut 30 %. Le niveau baisse un peu quand Q monte (`Q^-0,25`, 5 dB au plus), pour ménager le limiteur.
- Filtre à variable d'état TPT, 12 dB/oct, stéréo. Coefficients recalculés par bloc de 16 échantillons et interpolés.

## 7. DELAY — TIME / FDBK

**Ping-pong** stéréo, neutre : ni modulation, ni saturation audible, ni assombrissement des répétitions.

- **TIME** : 1/32, 1/16T, 1/16, 1/8T, 1/16P, 1/8, 1/4T, 1/8P, 1/4, 1/2T, 1/4P, 1/2, 1 mesure (T = triolet, P = pointé). Défaut 1/8P.
- **FDBK** : 0 à 100 %. Défaut 45 %. C'est l'atténuation d'un écho au suivant ; à 0 %, un seul écho.
- **Structure** : l'entrée est sommée en mono et envoyée dans la ligne gauche ; la ligne gauche alimente la droite, et la droite revient dans la gauche. Premier écho à gauche après TIME, deuxième à droite après 2 × TIME.
- À 100 %, les échos ne s'éteignent plus : il faut baisser FDBK pour les arrêter. Un écrêtage doux dans la boucle, transparent au niveau nominal, empêche l'emballement.
- Changer TIME ou le tempo : fondu de 30 ms entre l'ancien et le nouveau temps, **sans glissement de hauteur**. Un écart de moins de 0,3 % (gigue d'horloge) est ignoré.
- Mémoire : 4 s par ligne.

## 8. EQ — LOW / HIGH

Égaliseur 2 bandes : alléger les graves, ouvrir ou assombrir l'ensemble.

- **LOW** : plateau grave à 200 Hz *(à calibrer)*, ±15 dB, centre = neutre. Défaut −15 dB (allège les graves dès le premier appui).
- **HIGH** : plateau aigu à 3 kHz *(à calibrer)*, ±15 dB, centre = neutre. Défaut 0 dB.
- Biquads de `src/dsp/Biquad.hpp`, stéréo. Coefficients recalculés par bloc de 16 échantillons, seulement quand un gain change.
- Deux gains à 0 dB : son inchangé.

# 6. Entrées et sorties

| Entrées | |
|---|---|
| IN L, IN R | audio ; R non branchée reprend L |
| CLOCK | § 3 |
| MIX CV | ajoutée au potard MIX, ±10 V = ±100 % |
| GATE 1–8 | activent les effets 1 à 8 (haut > 1 V, bas < 0,1 V) |

| Sorties | |
|---|---|
| OUT L, OUT R | audio |

Entrées monophoniques (canal 1). Pas d'entrées CV pour les 16 potards des effets. Bypass de Rack : IN L → OUT L, IN R → OUT R.

# 7. Panneau (24 HP)

```
┌──────────────────────────────────────────────────────────────────────────┐
│                                HoldFX                                    │
│  LEN    TIME   DIV    DRIVE  RATE   FREQ   TIME   LOW                    │
│  (1)    (2)    (3)    (4)    (5)    (6)    (7)    (8)          (FADE)    │
│  PITCH  SPEED  SHAPE  TONE   BITS   RESO   FDBK   HIGH                   │
│  (9)    (10)   (11)   (12)   (13)   (14)   (15)   (16)         ▲ TAP     │
│                                                           ◀ FREEZE QUANT ▶│
│  [1]    [2]    [3]    [4]    [5]    [6]    [7]    [8]          ▼ LATCH   │
│  ROLL   TAPE   GATE   DRIVE  CRUSH  FILTER DELAY  EQ                     │
│   o      o      o      o      o      o      o      o       (gates 1–8)   │
│  IN L  IN R   CLOCK                  MIX CV  (MIX)       OUT L   OUT R   │
└──────────────────────────────────────────────────────────────────────────┘
```

- Une colonne par effet : deux potards, le pad, l'entrée gate. Pads larges, faciles à viser à la souris.
- Les potards à crans (LEN, DIV, TIME du delay) sont des paramètres discrets ; leur info-bulle affiche la division. Les autres affichent l'unité réelle (Hz, s, %, bits).
- Pas d'écran.
- Boutons lumineux à **trois** couleurs (RVB) : le MetaModule n'affiche pas correctement ceux à deux couleurs.

# 8. Contraintes DSP et critères d'acceptation

**CPU (MetaModule, 48 kHz)**. Le module partage le processeur avec le reste du patch. Budgets proposés, à confirmer après la première mesure :

| Cas | Budget |
|---|---|
| aucun effet actif | ≤ 3 % |
| un seul effet actif, quel qu'il soit | ≤ 8 % |
| les 8 effets et FREEZE ensemble | ≤ 25 % |

- Un effet dont l'enveloppe est à 0 n'est pas calculé. DELAY s'endort quand sa queue passe sous −80 dB. Les enregistrements de FREEZE, ROLL et TAPE, eux, restent permanents.
- Les mesures se font sur le **matériel** : le simulateur ne renseigne pas sur la charge réelle.

**Mémoire** (48 kHz, `float`) : FREEZE 1 Mo, ROLL 3,1 Mo, TAPE 1 Mo, DELAY 1,5 Mo, soit **environ 6,7 Mo** ; le double à 96 kHz. Tout est alloué au constructeur ou au changement de fréquence d'échantillonnage. Si la mémoire manque, le module laisse passer le son sans effet.

**Tests hors Rack** (`tests/HoldFX_test.cpp`) :
- sortie identique à l'entrée sans effet actif ;
- pas de saut d'échantillon anormal à l'entrée, à la sortie et à la relance de chaque effet, sur une sinusoïde, avec FADE au minimum ;
- division exacte des durées de ROLL, GATE et DELAY, et bon canal pour chaque écho ;
- TAPE tenu 60 s à chaque vitesse : pas de clic ni de tension continue ;
- DELAY à 100 % de FDBK pendant 60 s : sortie bornée, pas de NaN ;
- les 8 effets au maximum avec une entrée de ±10 V : sortie sous 10,5 V ;
- règles de LATCH, QUANT et des gates ;
- mode `render` pour écouter chaque effet sur un fichier WAV.

# 9. Contrôleur MIDI

Le module ne gère pas le MIDI lui-même : on associe ses contrôles avec **MIDI-MAP** dans Rack, puis on exporte les associations avec le patch vers le MetaModule.

- Pads et flèches réglés en **CC, mode momentané** (127 à l'appui, 0 au relâchement), dans un template du contrôleur. Un template par module permet de piloter aussi Sequencer Lab avec le même contrôleur.
- **Smooth CC** désactivé, pour que les potards à crans ne passent pas par les divisions intermédiaires.
- Pas de retour sur les LEDs du contrôleur : l'état se lit sur la façade.
- FADE : à la souris, ou sur un potard du MetaModule.

# 10. Sauvegarde et menu

Enregistrés avec le patch : potards, LATCH, QUANT, effets verrouillés, tempo, résolution de CLOCK. Le son en mémoire ne l'est pas : ROLL et FREEZE ne sont donc **pas** reverrouillés au chargement.

Menu contextuel : résolution de l'entrée CLOCK (§ 3). Sur le MetaModule, il apparaît sous « Options ».

# 11. Étapes

1. Couche de contrôle (activation, LATCH, FADE, horloge, QUANT) et ses tests.
2. Les effets, un par un, avec tests et rendus WAV.
3. Façade et module complet en statut `dev`, essai dans Rack.
4. Essai sur le MetaModule avec le contrôleur, mesure du CPU, calibrage à l'écoute.
5. Guides FR et EN.

# 12. Hors v1 (idées pour la suite)

- Lecture directe du contrôleur MIDI, sans MIDI-MAP, avec pads éclairés selon l'état des effets.
- Effets de remplacement par emplacement : flanger, ring modulator.
- Entrées CV pour quelques potards, entrée RESET pour caler les cycles de GATE de plusieurs mesures.
