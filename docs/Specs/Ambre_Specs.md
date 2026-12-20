# Ambre — Spécifications (v0.5)

# Contexte

Voix d'oscillateurs d'esprit analogique, **monophonique** : deux VCO à forme d'onde **morphable**, qui se modulent l'un l'autre, puis un filtre et un ampli, chacun avec son enveloppe. Pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- Nom **Ambre**, slug `Ambre` (disponibilité dans la bibliothèque VCV à vérifier).
- Organisation habituelle : `src/Ambre.cpp` (collage Rack) + `src/AmbreEngine.hpp` (DSP pur C++11, testable hors Rack) + `src/AmbreLayout.hpp` (généré avec le SVG par `tools/Ambre/make_panel.py`).
- Inspiration : une voix du synthétiseur Analog Four d'Elektron. On reprend les **réglages** de sa section oscillateurs ; on ne reprend ni son nom, ni sa façade, ni ses sons d'usine. Le guide citera l'inspiration, avec la mention d'indépendance prévue par `CLAUDE.md`.
- Description : *« Two analog-style oscillators with morphing waveforms, sub-oscillators and cross FM, into a drive, a multimode filter and a VCA, each with its own envelope »*.

# Principes

1. **L'essentiel de la section oscillateurs de l'original**, un bouton par fonction, sans page ni menu pour le son.
2. **WAVE est un bouton continu** : les quatre ondes de l'original, précédées d'un sinus, sont cinq repères sur une même course.
3. **Les deux oscillateurs se modulent l'un l'autre** en FM, dans les deux sens.
4. **Drones d'abord** : sans GATE, l'ampli reste ouvert et le son est continu. Avec GATE, RELEASE en butée tient la note indéfiniment. Les modulations lentes viennent de LFO externes, sur les CV.
5. **Un seul filtre**, mais qui couvre les types des deux filtres de l'original.

# Chemin du signal

```
V/OCT ─► OSC 1 ──┬─ + SUB 1 ──► OSC 1 (sortie)
          ▲ │    │
       FM │ │ FM ├─► NIVEAUX ─► FILTRE + DRIVE ─► AMPLI ─► OUT
          │ ▼    │      ▲            ▲              ▲
V/OCT ─► OSC 2 ──┤    BRUIT      ENV FILTRE    ENV AMPLI × VEL
                 └─ + SUB 2 ──► OSC 2 (sortie)
```

# Correspondance avec l'original

| Original | Ambre |
|---|---|
| TUN, FIN, TRK, LEV | OCT + TUNE, FINE, KBT, LEVEL |
| DET (décalage en hertz) | retiré : trop proche de FINE à l'usage |
| WAV (4 ondes) | **WAVE, continu**, avec un sinus en plus |
| PW | CV SHAPE, sans bouton |
| SUB (arrêt, 4 formes) | SUB : identique, plus un niveau par sub |
| Bruit : S&H, COL, LEV | COLOR (les deux réunis), NOISE |
| Filtre ladder + filtre multimode + overdrive | **un** filtre à 8 types + DRIVE bipolaire |
| EnvF : ADSR, SHP, DEP, deux destinations au choix | ADSR, CURVE, ENV, et deux destinations fixes : WAVE et SHAPE |
| Ampli : ATK, DEC, SUS, REL, VOL | identiques (SHP : CURVE, commun aux deux enveloppes) |
| — | **Ajouts** : FM dans les deux sens, 9 CV avec atténuverteurs |
| SPD, PWM, sync, AM, bend, slide, vibrato, TRG, entrée externe, retour du filtre, enveloppe 2, LFO 1 et 2, pan, effets | écartés (cf. § Écarté) |

# La forme d'onde morphable

**WAVE** parcourt cinq ondes, rangées de la plus douce à la plus creuse, sans saut ni position morte :

```
  0 %         25 %         50 %          75 %         100 %
 SINUS ──── TRIANGLE ──── SCIE ──── TRANSISTOR ──── PULSE
```

**SHAPE** (−100 à +100 %, piloté par sa CV et par ENV > SHAPE, sans bouton) déforme l'onde à toutes les positions de WAVE. Au centre, chaque onde a sa forme classique.

| Onde | Effet de SHAPE |
|---|---|
| **SINUS** | le sommet se déplace, avec des flancs arrondis : un sinus penché, jusqu'à 10 % de la période |
| **TRIANGLE** | le sommet se déplace : vers une scie montante d'un côté, descendante de l'autre |
| **SCIE** | une deuxième scie, déphasée de 0 à un cycle entier : effet de deux oscillateurs désaccordés. À ±50 %, une octave au-dessus ; au centre et en butée, scie simple |
| **TRANSISTOR** | largeur d'une pulse dont le haut est en pente, plus mordante et moins creuse que PULSE |
| **PULSE** | largeur d'impulsion ; carré au centre |

- Entre deux repères : fondu des deux ondes voisines, **calculées sur la même phase**. C'est une vraie forme intermédiaire, sans battement.
- Largeur des pulses limitée à 3–97 % : l'original devient muet en butée, ce qui serait gênant pour un drone modulé.
- Niveau compensé selon WAVE et SHAPE.
- WAVE et SHAPE se modulent chacun par l'enveloppe du filtre et par une CV, qui accepte une modulation audio.

# Contrôles (47, dont 9 atténuverteurs)

## Oscillateurs 1 et 2 (2 × 7, identiques)

| Contrôle | Plage | Défaut 1 / 2 | Effet |
|---|---|---|---|
| **OCT** | −3 à +3, cranté | 0 / 0 | octave (0 V = C4) |
| **TUNE** | ±12 demi-tons, cranté | 0 / 0 | accord |
| **FINE** (petit) | ±1 demi-ton | 0 / +3 cents | accord fin, en cents ; léger battement par défaut |
| **KBT** | on / off | on / on | suivi de V/OCT. Sur off, hauteur fixe |
| **WAVE** | 0–100 % | scie / scie | forme d'onde, cf. ci-dessus |
| **FM 2 > 1** / **FM 1 > 2** | 0–100 % | 0 / 0 | FM linéaire à travers zéro par l'autre oscillateur : le timbre change, la note reste juste. Les deux ensemble : FM croisée, du timbre métallique au chaos |
| **SUB** | OFF, −1 OCT, −2 OCT, −2 PULSE, −5TH | OFF / OFF | carré −1 octave, carré −2 octaves, pulse 25 % −2 octaves, pulse 33 % une quinte plus bas. Insensible à WAVE, SHAPE et FM |

Avec SUB sur −5TH, un oscillateur joue déjà une quinte. Les deux ensemble donnent des accords de trois ou quatre notes : par exemple TUNE 1 à +7 avec sub −5TH et TUNE 2 à +3 donnent un accord mineur.

## Niveaux (7)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **OSC 1**, **OSC 2** | 0–100 % | 75 % | niveau de l'oscillateur. Au-delà de 75 %, il pousse le filtre vers la saturation. Un oscillateur muet module toujours l'autre |
| **SUB 1**, **SUB 2** | 0–100 % | 70 % | niveau du sub |
| **NOISE** | 0–100 % | 0 | niveau du bruit |
| **COLOR** | −100 à +100 % | 0 | **blanc** au centre ; à gauche, rose puis rouge ; à droite, échantillonnage-blocage de plus en plus lent (48 kHz à 100 Hz) |
| **VOLUME** | 0–100 % | 80 % | niveau de OUT, sans effet sur la saturation |

## Filtre (6)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **CUTOFF** | 20 Hz – 20 kHz | 20 kHz | coupure |
| **RES** | 0–100 % | 0 | résonance. Sur LP24, jusqu'à l'auto-oscillation, accordée |
| **TYPE** | 8 positions | LP24 | **LP24** (ladder 4 pôles), puis **LP12, LP6, BP, HP6, HP12, NOTCH, PEAK** (multimode 2 pôles) |
| **DRIVE** | −100 à +100 % | 0 | à gauche, saturation douce **dans** le filtre ; à droite, écrêtage **après** le filtre ; au centre, propre. Niveau compensé |
| **KEY** | 0–200 % | 0 | suivi du clavier ; 100 % = la coupure suit la note |
| **ENV** | −100 à +100 % | 0 | profondeur de l'enveloppe, ±8 octaves |

## Enveloppe du filtre (7)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **ATTACK** | 1 ms – 30 s | 5 ms | montée |
| **DECAY** | 5 ms – 30 s | 500 ms | descente vers SUSTAIN |
| **SUSTAIN** | 0–100 % | 0 | niveau tenu |
| **RELEASE** | 5 ms – 30 s | 500 ms | relâchement |
| **CURVE** | 0–100 % | 70 % | des segments linéaires aux segments exponentiels, pour les deux enveloppes |
| **ENV > WAVE** | −100 à +100 % | 0 | action sur WAVE, deux oscillateurs |
| **ENV > SHAPE** | −100 à +100 % | 0 | action sur SHAPE, deux oscillateurs |

## Ampli (4)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **ATTACK** | 1 ms – 30 s | 5 ms | montée |
| **DECAY** | 5 ms – 30 s | 500 ms | descente vers SUSTAIN |
| **SUSTAIN** | 0–100 % | 100 % | niveau tenu |
| **RELEASE** | 5 ms – 30 s, puis **∞** en butée | 300 ms | relâchement. Sur ∞, la note reste tenue après GATE ; baisser RELEASE la laisse s'éteindre |

## Modulation externe (9 atténuverteurs, −100 à +100 %, défaut 0)

**WAVE 1, WAVE 2, SHAPE 1, SHAPE 2, FM 2 > 1, FM 1 > 2, CUTOFF, FILT ENV** (profondeur de l'enveloppe du filtre)**, DRIVE.** Un atténuverteur au-dessus de chaque jack. À 100 %, ±5 V balaient ±50 % de la course du bouton ; CUTOFF : ±5 octaves.

# Entrées et sorties

**Entrées (12)** : **V/OCT** ; **GATE** (seuil 1 V, hystérésis ; déclenche les deux enveloppes) ; **VEL** (0–10 V, volume ; non branché : pleine vélocité) ; les 9 CV.

**Sorties (4)**

| Jack | Contenu |
|---|---|
| **OUT** | voix complète, après l'ampli, ±5 V nominal |
| **OSC 1**, **OSC 2** | chaque oscillateur avec son sub, avant le mélange, sans leur LEVEL ni l'ampli : toujours audibles. Pour un drone stéréo, les passer chacun dans un filtre externe : brutes, leur aigu reste constant et s'entend comme un grésillement quand la voix est sombre (retour d'écoute) |
| **ENV** | enveloppe du filtre, 0–10 V, pour moduler un autre module |

Un câble polyphonique n'est lu que sur son premier canal.

**GATE non branché (drone)** : ampli ouvert, enveloppe du filtre tenue à SUSTAIN.

# Menu contextuel

- WAVE : continu (défaut) / cranté sur les cinq ondes.
- Enveloppes : repartent de leur valeur courante (défaut) / de zéro (avec une descente de 1 ms, sans clic).
- Dérive analogique : off / légère (défaut, environ ±1,5 cent, indépendante par oscillateur) / marquée.
- Qualité : HQ (suréchantillonnage ×2) / Eco. Défaut : HQ dans Rack, Eco sur MetaModule (à revoir après mesure).

# DSP

- **Sinus** : le triangle passé dans `sin(πx/2)`, avec ses propres sommets.
- **Autres ondes** : linéaires par morceaux, donc anticrénelage par corrections de saut et de pente (BLEP / BLAMP 4 points, `src/dsp/Blep.hpp`, partagé avec Duet). Le fondu WAVE pondère les corrections de chaque onde. Décimateur `src/dsp/HalfBand47.hpp`, partagé avec FM-LAB.
- **Modulation rapide de SHAPE et de WAVE** : un front déplacé par la modulation doit être daté sur sa position réelle ; un saut de WAVE s'ajoute à la forme, il ne crée pas de rupture.
- **FM** : chaque oscillateur entend l'échantillon précédent de l'autre, continu supprimé ; la déviation suit la note du modulateur, pas sa propre FM. La hauteur moyenne ne bouge donc pas, même en FM croisée (mesuré < 0,01 cent à 40 %).
- **Ladder LP24** : 4 pôles à topologie préservée, saturation `tanh` approchée, résonance un peu plus forte dans l'aigu, comme l'original. Filtres 2 pôles : SVF de `GreaseDsp.hpp`.
- **Changement de TYPE** : fondu de 10 ms ; hors fondu, un seul filtre est calculé.
- **Ampli** : enveloppe calculée à chaque échantillon, puis deux pôles de lissage de 0,5 ms contre les clics. Quand elle est à zéro, le filtre n'est plus calculé ; les oscillateurs gardent leur phase et ne sont rendus que si OSC 1 ou OSC 2 est branché.
- **Réglages** lissés ; coefficients du filtre recalculés tous les 8 échantillons. Aucune allocation dans `process()`. Bruit, sub et FM non calculés quand ils sont à zéro et que leur sortie n'est pas branchée.

# Critères d'acceptation

| Mesure | Cible |
|---|---|
| Justesse, dérive coupée, C1 à C8 | < 1 cent |
| Balayage complet de WAVE, SHAPE à 0 | < 2 dB RMS d'écart, aucun saut |
| Balayage complet de WAVE × SHAPE | < 6 dB RMS d'écart, jamais muet |
| Repliement, scie et pulse à C6, HQ | < −70 dB (mesuré −90 dB) |
| Repliement, FM à 50 %, C6, HQ | < −50 dB (mesuré −84 dB) |
| Repliement, DRIVE à fond à gauche, C6, HQ | < −50 dB (mesuré −59 dB) |
| FM à 0 | oscillateurs strictement indépendants |
| FM 40 %, un sens ou croisée | < 3 cents d'erreur |
| Auto-oscillation LP24, KEY 100 % | < 10 cents d'erreur sur 4 octaves |
| DRIVE, d'une butée à l'autre | < 3 dB RMS d'écart |
| Modulations audio et réglages extrêmes | ni NaN, ni explosion |
| Redéclenchement, changement de TYPE | sans clic audible |
| RELEASE ∞, GATE relâché 60 s | niveau inchangé |
| CPU Rack, HQ | < 2 % d'un cœur (mesuré 1,1 % par défaut, 1,4 % tout ouvert ; Eco : 0,6 et 0,8 %) |
| CPU MetaModule | à mesurer, cible < 20 % |

Tests hors Rack : `tests/Ambre_test.cpp`, avec un mode `render` pour écouter (balayage de WAVE, FM croisée, bruit, drones).

# Panneau

**32 HP** (`tools/Ambre/make_panel.py`), de haut en bas :
1. **OSC 1** puis **OSC 2**, deux bandes identiques : accord, KBT, WAVE en grand bouton avec les cinq ondes dessinées autour, FM, SUB. À droite, tous les **niveaux**, chacun sur la ligne de son oscillateur ;
2. **filtre** (CUTOFF en grand), puis les deux **enveloppes** l'une au-dessus de l'autre (F et A) ;
3. en bas, les entrées, les 9 atténuverteurs au-dessus de leurs jacks, les sorties sur fond inversé.

Repères de SUB et TYPE en blanc. KBT : interrupteur étroit propre au module (`res/Ambre_switch_0/1`).

LED : une par enveloppe, GATE (allumée aussi en mode drone), OUT (rouge quand le limiteur agit).

# MetaModule : mapping conseillé des 12 boutons

WAVE 1, WAVE 2, FM 2 > 1, FM 1 > 2, FINE 2, SUB 1, SUB 2 (niveaux), CUTOFF, RES, ENV, DRIVE, VOLUME.

# Étapes

1. **(moteur et tests faits)** Moteur + tests + rendus WAV (`ambre_test render <dossier>`). Écoute : SHAPE validé, FM et basse acide très appréciés .
2. **(fait)** Façade et module Rack, statut `dev`, puis simplification de 69 à 47 contrôles (v0.4), OCT à la place de DETUNE (v0.5).
3. Mesures sur MetaModule, réglage du mode Eco.
4. **(fait)** Guide FR et EN ; 14 presets d'usine, dont 8 drones (`tools/Ambre/make_presets.py`).

# Écarté de la v1

Présents jusqu'à la v0.3, retirés à l'usage : LFO internes, boutons SHAPE, sync et METAL, AM, RETRIG, GLIDE, BEND, vibrato, fondu du bruit, entrée EXT et retour du filtre, CV PITCH et SYNC. Code archivé dans `tools/Ambre/ambre_v0.3_69_controles.zip`.

Jamais prévus : deuxième filtre en série, LFO et enveloppe assignables, effets, pan, polyphonie, synchronisation des LFO à une horloge.

# Décisions (décembre 2026)

- Ampli intégré, avec son enveloppe.
- Façade simplifiée après essai : 47 contrôles au lieu de 69 (v0.4).
- Nom : Ambre.

# Référence

*Analog Four MKII User Manual*, OS 1.51C (Elektron), § 4, § 14 et annexe A, consulté en décembre 2026 : https://elektron.se/wp-content/uploads/2024/09/Analog-Four-MKII-User-Manual_ENG_OS1.51C_220204-1.pdf. Référence de travail uniquement. La loi exacte de la sync, la pente de l'onde TRANSISTOR et les courbes de saturation n'y sont pas données : ce sont nos interprétations.
