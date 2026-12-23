# SeqSampler — Spécifications (v0.4 : V1 + retours d'essai — gestes de GridTrig, 7 patterns, potards à rattrapage, gammes, MUTA, TRSP, SOLO / MUTE de GridTrig, sauvegarde temporaire, mode REC, potards sur toutes les pistes, LFO ; conforme au code)

# Contexte

Groovebox à **8 pistes de samples stéréo** avec séquenceur 64 pas et *parameter locks*, pour VCV Rack 2 et le 4ms MetaModule (même code source, cf. `CLAUDE.md`). Ligne directrice : se rapprocher des possibilités du Digitakt (mk1) d'Elektron, adaptées à deux contrôleurs MIDI pilotés **en dur** par le module (comme GridTrig) :

- **grille** : Novation Launchpad Mini MK1 (64 pads + 16 boutons ronds, LED bicolores) — séquence, pistes, modes ;
- **potards** : Novation LaunchControl mk1 (16 potards, 8 pads à LED, 4 flèches) — pages de paramètres, *parameter locks* ;
- un **écran** sur la façade : forme d'onde, paramètres, verrous.

- Slug et nom : **`SeqSampler`** / **SeqSampler**. Statut **`dev` définitivement** : module propre au matériel de l'auteur, **jamais publié** (pas de passage en release, pas de guide sur le site ; un guide brouillon reste possible).
- Description : *« Eight-track stereo sample groovebox with parameter locks, played on an 8x8 grid and a 16-knob MIDI controller »*. Tags : `Sampler`, `Sequencer`, `Drum`, `MIDI`. Catégorie `sources`.
- Aucun nom de marque dans le nom, le slug ou sur la façade (le code peut chercher « Launchpad » / « Launch Control » dans le nom des périphériques).
- Organisation prévue :
  - `src/SeqSampler.cpp` : module, widget, écran, ports MIDI, threads de chargement / écriture ;
  - `src/SeqSamplerSeq.hpp` : séquenceur, repris par **copie adaptée** de `GridTrigEngine.hpp` (GridTrig reste inchangé) ;
  - `src/SeqSamplerControl.hpp` : couche contrôleurs (MIDI entrant → actions, LED des deux contrôleurs) ;
  - `src/SeqSamplerVoice.hpp` : voix (lecture, filtre, enveloppes, LFO), `src/SeqSamplerFx.hpp` : delay, reverb ;
  - `src/SeqSamplerPool.hpp` : pool de samples, lecture / écriture WAV (code de Recorder) ;
  - `src/SeqSamplerLayout.hpp` : généré avec le SVG par `tools/SeqSampler/make_panel.py`.
  Aucune de ces briques hors `SeqSampler.cpp` ne dépend de Rack.
- Tests : `tests/SeqSampler_test.cpp` (séquenceur, verrous, contrôleurs en MIDI simulé, voix, mesure CPU).
- Aucune allocation dans `process()` ; chargement et écriture des fichiers hors du thread audio.

# 1. Les deux contrôleurs

## 1.1 Identification par canal MIDI

Le module trie les messages entrants **par canal**, quel que soit le port d'arrivée :

| Contrôleur | Canal | Réglage |
|---|---|---|
| Launchpad Mini MK1 | 1 | fixe |
| LaunchControl mk1 | 9 | **template d'usine 1** (les templates utilisateur 1–8 sont sur les canaux 1–8 : interdits, le 1 entrerait en collision) |

Le module peut imposer le template au démarrage par SysEx (`F0 00 20 29 02 0A 77 08 F7`, template 8 = usine 1 — **à vérifier au prototype**).

**Collisions en sortie** (sortie fusionnée vers les deux contrôleurs) : quasi nulles même si un contrôleur ignorait le canal. Les LED des pads du LaunchControl (notes 9–12, 25–28) tombent sur des colonnes ≥ 9 inexistantes de la grille ; ses flèches (CC 114–117) ne touchent pas les CC 104–111 du Launchpad. Seule la remise à zéro (CC 0 = 0) est commune, et elle n'est envoyée qu'à l'ajout / au retrait du module.

## 1.2 Branchement

- **VCV Rack** : deux entrées MIDI (*Grid input*, *Knobs input*) et deux sorties (*Grid output (LEDs)*, *Knobs output (LEDs)*), chacune avec son périphérique, sélection automatique d'après le nom (« launchpad », « launch control »). Les deux entrées alimentent le même tri par canal : on peut aussi choisir deux fois le H4MIDI (contrôleurs fusionnés). Envoi MIDI par un thread séparé, comme GridTrig (≈ 1 ms bloquant par message sous Windows).
- **MetaModule** : un seul port USB hôte. Les deux contrôleurs sont branchés sur l'interface **CME H4MIDI WC**, elle-même branchée sur le MetaModule. Le module reçoit tout le MIDI entrant (`MidiInput`, avec canal et n° de câble USB) et envoie par une seule file (`MidiOutput`, un message par échantillon audio : largement suffisant). Routage du H4MIDI (HxMIDI Tools) : les deux contrôleurs fusionnés sur le port 1 vers l'USB, et l'USB vers les deux contrôleurs.
- **Points à vérifier au prototype** (§ 10, étape 0) : alimentation de l'ensemble par le MetaModule (sinon hub alimenté ou H4MIDI alimenté à part) ; le MetaModule voit-il les messages de tous les câbles USB du H4MIDI.
- **Vérifié dans Rack (2026-12-22)** : les deux contrôleurs fusionnés par le H4MIDI (entrées sur `H4MIDI-WC 1`, sorties sur `H4MIDI-WC 2`), triés par canal, LED des deux ; le Launchpad ignore les messages du canal 9 (test du canal : pad éteint). Attention : le H4MIDI peut remapper les canaux (HxMIDI Tools) ; le LaunchControl doit arriver sur le canal 9.

## 1.3 Messages

**Launchpad Mini MK1** : identique à GridTrig (`GridTrig_Specs.md` § 1) — grille note `16 × ligne + colonne`, A–H notes 8, 24, …, 120, boutons 1–8 CC 104–111, couleur = `16 × vert + rouge + 12`, clignotement 4 Hz.

**LaunchControl mk1** (template d'usine 1, canal 9 ; **vérifié dans Rack le 2026-12-22**, via le H4MIDI) :

| Contrôle | Message |
|---|---|
| Potards rangée haute 1–8 | CC 21–28 |
| Potards rangée basse 1–8 | CC 41–48 |
| Pads 1–4 / 5–8 | notes 9–12 / 25–28 (Note On à l'appui, Note Off au relâchement) |
| Flèches ▲ ▼ ◄ ► | CC 114, 115, 116, 117 (127 / 0) |
| LED d'un pad | Note On canal 9, même codage de couleur que le Launchpad |

## 1.4 Potards en mode relatif

Les potards du LaunchControl sont des **potentiomètres à butées**, partagés par toutes les pages : la valeur affichée ne correspond donc pas à la position du potard. Pas de saut de valeur, et **rattrapage progressif** (*value scaling*) : seul le mouvement compte, et la plage qui reste à la valeur dans le sens du mouvement est répartie sur la course qui reste au potard.

- Potard tourné de `r0` à `r1` (CC 0–127), paramètre à `n` valeurs, valeur `v` : en montant, `v ← v + (n − 1 − v) × (r1 − r0) / (127 − r0)` ; en descendant, `v ← v − v × (r0 − r1) / r0`. La valeur atteint sa butée en même temps que le potard ; à partir de là, valeur et potard sont alignés (une course complète = toute la plage, `(n − 1) / 127` valeur par cran) jusqu'au prochain changement de page ou de pas tenu.
- Partie fractionnaire gardée par potard (petits mouvements), remise à zéro à chaque changement de page ou de pads tenus.
- Plusieurs pas tenus : le calcul se fait sur le premier pas tenu ; les autres reçoivent la même variation.
- Historique : V1 en mode relatif pur (`v + delta`) ; abandonné après essai, l'écart entre potard et valeur ne se résorbait jamais.
- **Embrayage** : ▼ maintenu, les mouvements des potards sont ignorés (repositionner un potard sans changer la valeur).
- Le premier CC d'un potard après le démarrage sert seulement de référence (aucun changement).

# 2. Séquenceur

Écrit pour SeqSampler (`SeqSamplerSeq.hpp`), sur les principes de GridTrig. Le temps est compté en pas de base (doubles croches au tempo) et planifié à l'échantillon : chaque pas est **évalué un demi-pas à l'avance** (position, fin de boucle, condition a:b, probabilité), puis joué à son heure exacte (swing, micro-timing, retrigs).

## 2.1 Horloge interne

- **Tempo interne** : 30 à 300 BPM (défaut 120), pas = double croche (4 pas par noire). Réglé sur la page SETUP et par le potard BPM de la façade.
- **PLAY / STOP** : bouton de façade, flèche ▲, entrée RUN (gate : niveau haut = lecture). PLAY repart toujours du pas de début de chaque piste (pas de pause).
- Planification **à l'échantillon près** (nécessaire au micro-timing et aux ratchets) ; les vitesses par piste de GridTrig (`p` pas toutes les `q` pas de base) sont conservées.
- **Swing** par piste (SWNG, 50 à 75 %) : les pas impairs sont retardés de `(2 × swing − 1)` pas. **Micro-timing** par pas (MICR) : −23 à +23 quarante-huitièmes de pas.
- **Vitesse** par piste (SPD) : /8, /4, /3, /2, 2/3, 3/4, x1, 4/3, 3/2, x2, x3, x4 ; un changement prend effet au pas suivant.

## 2.2 Sorties d'horloge

- **CLOCK OUT** : impulsion de 5 ms, résolution au menu : 1/16 (un par pas, défaut, compatible GridTrig), 1/8, 1/4, 24 PPQN, 48 PPQN.
- **RESET OUT** : impulsion de 5 ms au PLAY, émise en même temps que la première impulsion d'horloge (GridTrig : « reset et horloge simultanés jouent le pas de début »).
- **RUN OUT** : gate haute pendant la lecture.

## 2.3 Pistes, patterns, pas

- 8 pistes A–H, **7 patterns** (1–7) par piste (changement à la fin de la boucle, immédiat à l'arrêt), plage de pas STRT–END par pattern (défaut 1–16), solo et mute exclusifs sur une piste.
- **Gamme** (SCAL, page SETUP, globale) : les 27 gammes de SequencerLab (Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog (approx.), Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor). Degré 0 = hauteur d'origine du sample (corrigée par TUNE / FINE). NOTE, TRSP, le mode CLAVIER, les notes aléatoires et MUTA comptent en **degrés de la gamme** (comme SequencerLab) : changer de gamme réharmonise la mélodie (Major → Minor : la tierce devient mineure). En Chromatic, degré = demi-ton (patchs antérieurs inchangés).
- Hauteur d'un déclenchement : `degré = NOTE + TRSP (+ mutation)`, converti en demi-tons dans la gamme, limité à ±60.
- **État** d'un pas, comme GridTrig : éteint, PAS (joue toujours), FILL (joue seulement en Fill), SANS FILL (joue seulement hors Fill) ; deux bits N (hors Fill) et F (en Fill). Un pas est **actif** (vue PAS) s'il joue hors Fill.
- Par pas aussi : **NOTE** (±24 degrés, affichée en demi-tons), **VEL**, **LEN** (1/8 à 64 pas, INF), **PROB** (0–100 %), **COND** (---, 1:2, 2:2, 1:3…4:4), **RTRG** (1 à 8 déclenchements dans le pas, longueur divisée d'autant), **MICR**, **MUTA** (0–100 % : à chaque passage, avec cette probabilité, la note est remplacée par un degré voisin, jusqu'à une octave au-dessus ou en dessous à 100 % ; tirée une fois par passage, les retrigs gardent la même note ; la note écrite ne change pas), et les **verrous** (§ 3). Un pas qui s'allume prend les valeurs TRIG de la piste.
- Conditions a:b : jouées quand `boucle mod b = a − 1` (compteur de boucles remis à 0 au PLAY et à chaque changement de pattern). Le Fill est regardé **au moment où le pas joue**.
- Une piste est **en Fill** si le Fill continu est en marche (1 + 2), si elle est tenue en Fill temporaire (2 + A–H) ou si son bouton A–H est tenu en mode FILL (§ 5).
- Une piste est **monophonique** : un nouveau déclenchement coupe la voix précédente avec un fondu de 64 échantillons (1,3 ms).

# 3. Parameter locks

- **Poser un verrou** : maintenir un ou plusieurs pads de pas sur la grille (mode PAS) et tourner un potard : le paramètre prend, **pour ces pas seulement**, la valeur affichée + delta. Plusieurs pads tenus : même delta appliqué à chacun (chaque pas part de sa propre valeur).
- Tenir un pad éteint et tourner un potard allume le pas (comme sur le Digitakt).
- **Effacer** : pad maintenu + ◄ = verrous de la page affichée pour ce pas ; pad maintenu + ► = tous les verrous du pas.
- Paramètres verrouillables (V1) : les 16 des pages SRC et AMP, dont **SMPL** (verrou de sample = *sound lock*). V2 : FLTR et LFO (§ 4.1). Les paramètres de la page TRIG sont des paramètres **du pas** lui-même. Les pages FX, MIX et SETUP ne sont pas verrouillables ; sur TRIG, la rangée basse (piste) ignore les pads tenus.
- Appui bref sur un pas éteint : il s'allume à l'appui ; sur un pas allumé : il s'éteint au relâchement, sauf si un potard l'a modifié pendant le maintien.
- Stockage sans allocation : table fixe `pattern × pas × paramètre` d'octets par piste, 255 = pas de verrou (8 × 7 × 64 × 16 = 56 Ko).
- La rotation (§ 5) déplace les verrous avec les pas ; la copie de pattern les copie.
- Au déclenchement d'un pas, la voix prend les valeurs de la piste remplacées par les verrous du pas ; elles restent jusqu'au déclenchement suivant.

# 4. Pages de paramètres (LaunchControl)

Les **8 pads** du LaunchControl choisissent la page ; les **16 potards** règlent les 16 paramètres de la page pour la piste sélectionnée (rangée haute = 1–8, rangée basse = 9–16). Sans pad de grille tenu : valeurs de la piste ; pad(s) tenu(s) : verrous (§ 3).

| Pad | Page | Rangée haute (1–8) | Rangée basse (9–16) |
|---|---|---|---|
| 1 | **TRIG** (pas) | NOTE (±24 degrés), VEL, LEN, PROB, COND, RTRG, MICR, MUTA | piste : SPD (vitesse), SWNG, STRT, END (plage du pattern), TRSP (transposition ±24 degrés), — |
| 2 | **SRC** | TUNE (±24), FINE, PLAY (avant, arrière, boucle, boucle aller-retour), STRT, LEN, LOOP (début de boucle), BITS, SRR | SMPL (sample de la piste), LEV (gain d'entrée), — |
| 3 | **FLTR** | FREQ, RESO, TYPE (LP / BP / HP), ENV (profondeur ±), ATK, DEC, SUS, REL | — |
| 4 | **AMP** | ATK, HOLD (0 = NOTE : longueur du pas), DEC (127 = INF), OVER (overdrive), PAN, VOL, DLY (envoi, V2), REV (envoi, V2) | — |
| 5 | **LFO** (§ 4.1) | LFO 1 : SPD, WAVE, DEST, DEPT, MODE, FADE, PHAS, SYNC | LFO 2 : mêmes paramètres |
| 6 | **FX** (global) | DELAY : TIME, FDBK, PING, WIDTH, HPF, LPF, —, LEV | REVERB : PRE, SIZE, DAMP, HPF, LPF, —, —, LEV |
| 7 | **MIX** | niveaux des pistes A–H dans le mix (MIX, distinct de VOL) | PAN des pistes A–H (le même que sur AMP) |
| 8 | **SETUP** | BPM, MAIN (volume), CLK (résolution CLOCK OUT), SCAL (gamme, 4 lettres ; nom complet en pied d'écran), QUAN (quantification du mode REC, ON par défaut) | SAMPLING (V3, § 7) |

- Sans pad de grille tenu, la page TRIG règle les **valeurs par défaut** des pas qu'on allume ensuite (comme le Digitakt), MUTA compris.
- **LEN** (longueur de note) : durée pendant laquelle l'enveloppe d'amplitude reste au maximum quand HOLD = NOTE (défaut), divisée par le nombre de retrigs ; ensuite vient le déclin DEC. Avec DEC = INF (défaut) le son continue jusqu'à la fin du sample (ou indéfiniment en boucle) : LEN n'a alors d'effet que si DEC < INF. Si HOLD ≠ NOTE, LEN est ignorée. LEN = INF : maintien sans fin. Un nouveau déclenchement de la piste coupe toujours la note précédente (fondu de 1,3 ms). Même logique que le Digitakt.
- **TRSP** : transposition de la piste en degrés de la gamme (les notes restent dans la gamme) ; réglage de piste, non verrouillable, s'applique aussi au mode CLAVIER. Distinct de TUNE (page SRC), qui accorde le sample en demi-tons.
- Les noms tiennent en 4 caractères (contrainte de l'écran, § 6). Lois : temps d'enveloppe 0 puis 2 ms à 10 s (exponentiel) ; VEL, VOL, LEV, MIX, MAIN : 100 = gain 1 ; STRT / LEN / LOOP en 128es de la longueur ; BITS : OFF puis 15 à 1 bits ; SRR : OFF puis maintien de 1 + SRR/4 échantillons ; OVER : gain 1 + 0,12 × OVER dans une saturation douce, compensé.
- **Toutes les pistes** : **pad de page maintenu + potard** (le pad de la page affichée, ou un autre, qui l'affiche) : la même variation sur les 8 pistes, chacune à partir de sa propre valeur (valeurs de piste et valeurs TRIG par défaut ; sur MIX, le potard d'une piste agit sur la même colonne de toutes les pistes ; STRT / END : plage du pattern joué de chaque piste). Les pas tenus sont ignorés, les réglages globaux (SETUP) aussi. Écran : « ALL » en rouge dans l'en-tête, « ALL nom : valeur » en pied.
- Pages V2 (FLTR, FX) : pad éteint, sélection refusée avec le message « NOT YET (V2) ».
- **LED des pads** : page affichée orange plein, autres pages vert faible, pages non encore réalisées éteintes ; pad(s) de grille tenu(s) : pages contenant au moins un verrou pour ces pas en rouge faible.
- **Flèches** : ▲ PLAY / STOP ; ▼ embrayage (§ 1.4) ; ◄ ► piste précédente / suivante (sans pad tenu) ou effacement des verrous (pad tenu, § 3).

## 4.1 Page LFO (fait)

Deux LFO **par piste**, lents, pour moduler les paramètres de la piste. Page LFO (pad 5) : LFO 1 sur la rangée haute, LFO 2 sur la rangée basse, mêmes paramètres. Les quatre premiers potards de chaque rangée (groupe de gauche) sont l'essentiel, les quatre suivants (groupe de droite) les compléments.

| Potard | Nom | Valeurs | Rôle |
|---|---|---|---|
| 1 / 9 | **SPD** | 128 | vitesse. SYNC = FREE : 0,01 à 10 Hz, exponentiel (défaut 0,5 Hz). SYNC = BPM : 16 durées de cycle en pas (1 pas = une double croche) : 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 256, 512 (affiché `16` ou, à partir d'une mesure, `1B`, `2B`… ; 8 crans de potard par durée) |
| 2 / 10 | **WAVE** | 4 | forme : SIN (sinus), TRI (triangle), RND (aléatoire par paliers : nouvelle valeur à chaque cycle), SRND (aléatoire lissé : passage en douceur d'une valeur à la suivante, courbe en cosinus) |
| 3 / 11 | **DEST** | 12 | destination : `---` (aucune, défaut), TUNE, FINE, STRT, LEN, LOOP, BITS, SRR, LEV, OVER, PAN, VOL ; avec la page FLTR, ajoutés à la fin de la liste : FREQ, RESO (et la profondeur d'enveloppe ENV) |
| 4 / 12 | **DEPT** | 128 | profondeur, **bipolaire** : −64 à +63 (défaut 0 = sans effet ; négatif = modulation inversée). À ±64, le LFO balaie toute la plage du paramètre de part et d'autre de sa valeur : c'est l'atténuateur qui limite l'effet |
| 5 / 13 | **MODE** | 4 | FREE (défaut : tourne sans arrêt ; phase remise à PHAS au PLAY, donc calée sur la séquence), TRIG (repart de PHAS à chaque déclenchement de la piste), ONE (un seul cycle par déclenchement, puis reste sur sa dernière valeur), HOLD (la valeur du LFO, qui tourne librement, est prise au déclenchement et tenue jusqu'au suivant) |
| 6 / 14 | **FADE** | 128 | fondu d'entrée de la modulation après chaque déclenchement de la piste : 0 = sans fondu (défaut), puis 2 ms à 10 s (même loi que les enveloppes) ; vaut pour tous les modes |
| 7 / 15 | **PHAS** | 128 | phase de départ, 0 à 360° (128 crans), utilisée par FREE (au PLAY), TRIG et ONE |
| 8 / 16 | **SYNC** | 2 | FREE (Hz, défaut) ou BPM (durées de SPD calées sur le tempo) |

- **Calcul** : à la cadence de contrôle (tous les 32 échantillons, ~1,5 kHz), jamais dans la boucle par échantillon. Valeur du LFO ∈ [−1, 1] × fondu ; modulation du paramètre = `LFO × DEPT / 64 × (nombre de valeurs − 1)`, en crans du paramètre, ajoutée à la valeur jouée (valeur de piste ou verrou du pas), puis bornée à la plage du paramètre. Deux LFO sur la même destination s'additionnent.
- **Destinations continues** (suivies pendant le son, recalculées à la cadence de contrôle pour la voix en cours) : TUNE, FINE (rapport de lecture), BITS, SRR, LEV, OVER, PAN, VOL, et FREQ / RESO du filtre. **Destinations prises au déclenchement** (comme sur le Digitakt) : STRT, LEN, LOOP — la valeur du LFO au moment du déclenchement ; les modifier en cours de lecture ferait sauter la tête de lecture.
- Hasard (RND, SRND) : un générateur par LFO, graine tirée au démarrage du module.
- **Verrous** : les 16 paramètres LFO sont verrouillables, pris au déclenchement comme les autres (ex. : DEPT ou DEST différents sur un pas). La table de verrous passe de 16 à 32 paramètres par pas (plus 8 pour FLTR) : 8 × 7 × 64 × 40 octets ≈ 140 Ko, à vérifier sur le MetaModule.
- Sauvegarde temporaire (3 + 1) et effacement de piste (1 + A–H) incluent les réglages LFO. Pad de page maintenu + potard : même réglage LFO sur toutes les pistes (§ 4).
- **Écran** (zone graphique de la page LFO) : les deux formes d'onde l'une sous l'autre, largeur = un cycle, amplitude proportionnelle à DEPT (inversée si négative), point sur la phase courante (voix en cours), destination et vitesse en clair à droite (`LFO1 TUNE 0.50Hz`). Cases : valeurs sur 4 caractères (`0.50`, `1B`, `SRND`, `TUNE`, `-32`) ; nom long en pied.
- Une destination de page affichée (SRC, AMP) modulée par un LFO : la case du paramètre montre la valeur réglée, et un trait sous la case, du bord gauche jusqu'à la valeur modulée, la suit en direct.
- **CPU** (mesuré, `tests/SeqSampler_test.cpp`) : pire cas, 16 LFO actifs et 8 voix modulées en continu ≈ 0,16 % du temps réel sur PC ; un LFO sans destination ou à DEPT 0 ne calcule pas sa valeur. La vitesse en Hz et le temps de fondu ne sont recalculés (puissances) que quand leur réglage change : les recalculer à chaque tick doublait le coût. Le rapport de lecture (TUNE / FINE modulés) demande une puissance de 2 par voix et par tick. À mesurer sur le MetaModule ; si besoin, option Eco : LFO calculés un tick sur quatre.
- Code : `src/SeqSamplerLfo.hpp` (`Lfo`, `TrackLfos` : réglages résolus avec les verrous du dernier pas déclenché, modulation, valeurs prises au déclenchement), `Voice::modulate` (paramètres continus recalculés depuis les valeurs du déclenchement + modulation).
- Tests : formes (bornes, période en Hz et en pas au tempo), modes (FREE calé au PLAY, TRIG, ONE, HOLD), fondu, profondeur bipolaire et bornage, destinations continues vs prises au déclenchement, verrous LFO, sauvegarde JSON.

# 5. Grille (Launchpad)

Couche contrôleur écrite pour SeqSampler (`SeqSamplerControl.hpp`), avec les gestes de GridTrig (`GridTrig_Specs.md` § 3) pour la plage, le Fill, l'euclidien et la rotation. Les réglages de pas de GridTrig (probabilité, ratchet, gate, vitesse, swing) sont sur la page TRIG.

## 5.1 Appui bref, maintien

- **Appui bref** sur 1–8 (relâché en moins de 0,4 s, sans autre appui entre les deux, ni pad ou A–H déjà tenu) : choisit le mode, **au relâchement**. Un appui bref sur le mode en cours ramène en mode PAS (sauf SAMPLES : bascule cases 1–64 / 65–128).
- **Maintien** : 1 et 2 sont des modificateurs (§ 5.3) ; un bouton utilisé comme modificateur ne change pas de mode.

## 5.2 Modes

| Bouton | Mode | Grille | A–H |
|---|---|---|---|
| 1 | **PAS** | 64 pas de la piste ; appui = allume (un pas FILL devient PAS), relâchement = éteint un pas actif ; maintien = verrous | sélection |
| 2 | **FILL** | couche Fill : appui = met le bit F, relâchement = l'enlève ; maintien = verrous (un pas éteint devient FILL) | Fill de la piste **tant que le bouton est tenu** ; appui bref = sélection aussi |
| 3 | **PATTERN** | ligne t = piste t, colonnes 1–7 = patterns 1–7 ; colonne 8 tenue = copie (§ 5.4) | sélection |
| 4 | **CLAVIER** | **seulement les notes de la gamme** : colonne +1 degré, ligne ≈ une quarte (`round(5n/12)` degrés pour une gamme de n notes : 5 en Chromatic, 3 pour 7 notes, 2 ou 3 pour 5–6 notes), pad en bas à gauche une octave sous la hauteur du sample ; **pad(s) de la hauteur d'origine du sample** (avec TUNE = 0, TRSP comprise) orange plein, autres toniques orange faible ; HOLD = NOTE : le son ne dure que pendant l'appui (puis DEC ; DEC = INF : il continue, comme avec LEN) ; joue la piste sélectionnée (avec sa TRSP, vélocité = VEL par défaut de la piste) | sélection |
| 5 | **SAMPLES** | 64 cases du pool (nouvel appui sur 5 : cases 65–128, bouton rouge) ; case chargée vert faible, sample de la piste orange ; appui = choisit le sample de la piste et le pré-écoute | sélection |
| 6 | **REC** (§ 5.6) | clavier de la piste sélectionnée, comme CLAVIER ; joué en lecture = enregistré | **pads de batterie** : chaque bouton joue sa piste (note TRIG par défaut) et l'enregistre ; la piste se choisit par ◄ ► |
| 7 | **SOLO** | comme PAS | pistes appuyées ensemble, solo basculé au relâchement de la dernière |
| 8 | **MUTE** | comme PAS | pistes appuyées ensemble, mute basculé au relâchement de la dernière |

## 5.3 Boutons 1 et 2 maintenus

| Geste | Action |
|---|---|
| 1 maintenu + 1er pad | pas de début du pattern joué de la piste sélectionnée ; le pas de fin suit s'il était avant |
| 1 maintenu + pads suivants | pas de fin, compté par rapport au 1er pad (inversés si besoin : début = le plus petit) |
| 1 maintenu + A–H | **efface la piste** : 7 patterns, réglages de la piste et des pas par défaut, mute / solo désactivés. En mode REC : efface les pas de la piste au passage de la tête de lecture tant que A–H est tenu (§ 5.6) |
| A–H maintenu + 1 | **efface les trigs** du pattern joué de ces pistes (pas, valeurs, verrous) ; plage et réglages gardés. L'ordre compte : 1 puis A–H efface toute la piste |
| 1 maintenu + 2 | **Fill continu** marche / arrêt, toutes les pistes |
| 2 maintenu + pad n | **euclidien** : n pas répartis sur la plage, le 1er sur le pas de début ; dans la couche de la vue (mode FILL : couche Fill ; sinon couche principale). Couche principale : pas choisis → PAS, autres pas actifs → éteints, pas FILL gardés. Couche Fill : seulement sur les pas non actifs, choisis → FILL, autres → éteints |
| 2 maintenu + 1 / 3 | **rotation** d'un pas vers la gauche / la droite des pas de la plage, avec leurs réglages et leurs verrous |
| 2 maintenu + A–H | **Fill temporaire** de ces pistes jusqu'au relâchement de 2 |
| 3 maintenu (grille : vue PATTERN) + pad de la colonne c ≤ 7 (n'importe quelle ligne) | **les 8 pistes** passent au pattern c (fin de boucle, immédiat à l'arrêt), dans tous les modes |
| 3 maintenu + 1 | **sauvegarde temporaire** des 8 pistes : pattern joué de chaque piste (pas, verrous, plage) et réglages de la piste (valeurs TRIG par défaut, SPD, SWNG, TRSP, SRC, AMP, MIX) ; pas le tempo, la gamme, mute / solo ; non enregistrée dans le patch |
| 3 maintenu + 2 | **rappel** : chaque piste retrouve son contenu sauvegardé et redemande le pattern sauvegardé (« NOTHING SAVED » sans sauvegarde). Comme le *temp save / reload* du Digitakt, pour toutes les pistes |
| 6 maintenu + A–H | **notes aléatoires** dans la gamme sur les pas allumés du pattern joué de ces pistes, à une octave au plus de la hauteur du sample (±n degrés) |
| 7 / 8 maintenu + A–H | pistes **marquées** (orange ; nouvel appui = démarquée), solo / mute basculé au **relâchement** de 7 / 8, sans changer de mode ; A–H montrent la vue SOLO / MUTE tant que le bouton est tenu |

Les gestes 1 / 2 + pads valent dans les vues de pas (PAS, FILL, SOLO, MUTE). Attention à l'ordre, comme sur GridTrig : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche ; **3 puis 2** = rappel, **2 puis 3** = rotation à droite.

## 5.4 Patterns et copie

- Mode PATTERN, pad (piste t, colonne c ≤ 7) : la piste t joue le pattern c à la fin de sa boucle (tout de suite à l'arrêt).
- **Copie** : tenir un pad de la colonne 8, appuyer sur le pattern source puis sur le pattern destination (n'importe quelle piste : copie d'une piste à l'autre possible). Pas, verrous et plage sont copiés ; pas les réglages de la piste. Le pad source clignote en rouge en attendant la destination ; on peut enchaîner plusieurs copies sans lâcher la colonne 8.
- LED : pattern joué vert (clignotant si un autre est demandé), pattern demandé orange clignotant, pattern non vide orange faible, vide éteint (« vide ? » recalculé pour 4 patterns par mise à jour des LED : le faire pour les 56 à chaque fois coûtait 1,2 % de CPU) ; colonne 8 rouge faible (rouge tenue).

## 5.5 LED

- Vue PAS : pas actif vert, **orange avec verrou(s)**, vert faible avec condition, probabilité < 100 % ou MUTA > 0 ; pas de début et de fin inactifs orange faible ; pas hors plage éteints ; tête de lecture rouge (rouge faible sur un pas qui ne joue pas) ; pad tenu rouge.
- Vue FILL : PAS vert, FILL orange, SANS FILL rouge faible ; début / fin orange faible ; tête de lecture et pad tenu rouges.
- A–H (couleurs de GridTrig) : piste en Fill orange clignotant ; **piste mutée rouge** (rouge faible si elle n'est pas sélectionnée) ; sinon piste choisie verte, solo vert faible, orange bref quand la piste joue. Vue SOLO (mode 7 ou 7 tenu) : solo vert, mutée rouge faible, marquée / appuyée orange. Vue MUTE (mode 8 ou 8 tenu) : mutée rouge, solo vert faible, marquée / appuyée orange.
- 3 tenu : la grille montre la vue PATTERN (colonne 8 éteinte hors mode PATTERN).
- Boutons 1–8 : mode actif orange (REC : rouge, clignotant pendant la lecture), autres modes vert faible, bouton tenu orange ; 2 clignote en orange dès qu'une piste est en Fill.

## 5.6 Mode REC (enregistrement en direct)

- Appui bref sur 6 : mode REC (bouton 6 rouge, clignotant pendant la lecture ; écran : « REC » en rouge dans l'en-tête, « REC Q » si QUAN = ON). 6 maintenu + A–H reste « notes aléatoires ».
- Séquence arrêtée : REC armé, les pads jouent sans rien écrire ; l'enregistrement commence au PLAY.
- **Grille** : clavier de la piste sélectionnée (mêmes notes et LED que CLAVIER, NOTE limitée à ±24 degrés). **A–H** : pads de batterie, note TRIG par défaut de la piste ; pas de sélection (◄ ► choisissent la piste). VEL = VEL par défaut de la piste (le Launchpad Mini MK1 n'envoie pas de vélocité).
- **Placement** : chaque piste suit sa tête de lecture (SPD, plage). La frappe va sur le pas le plus proche — le dernier pas évalué, puisque les pas sont évalués un demi-pas à l'avance. QUAN = ON (défaut) : sur le pas ; OFF : l'écart va dans MICR (±23/48, swing compris).
- Le pas écrit prend les valeurs TRIG par défaut de la piste (état PAS, même en Fill), la note jouée ; ses verrous sont gardés. Ses déclenchements déjà planifiés pour ce passage sont annulés : une frappe juste avant un pas ne le fait pas rejouer, il rejoue à la boucle suivante.
- **LEN** = durée d'appui du pad, arrondie à la valeur de LEN la plus proche (hors INF). Le son joué en direct suit aussi l'appui quand HOLD = NOTE (comme en CLAVIER).
- **Automation** : en lecture, un potard des pages SRC / AMP pose des verrous sur les pas allumés que traverse la tête de lecture tant qu'il tourne (dernier CC il y a moins de 0,15 s) ; il part de la valeur du pas courant. La valeur de piste ne change pas. Autres pages : comportement habituel. Avec un pad de page maintenu, le potard agit sur toutes les pistes (§ 4), sans automation.
- **Effacement** : 1 maintenu + A–H : efface (pas et verrous) le pas le plus proche de la piste à chaque passage, tant que A–H est tenu.

# 6. Écran

Toile virtuelle de **240 × ~140** unités (= pixels de l'écran MetaModule pour cet affichage), dessinée avec les mêmes aides et les **mêmes règles MetaModule que SequencerLab** (`src/SequencerLab.cpp`, `SequencerLabDisplay` ; `SequencerLab_Specs.md` § 8) : pas de `nvgScale()`, texte ≥ 10 px, texte toujours au-dessus des formes, couleurs de texte jaune / orange / gris / noir pur sur le MetaModule.

Disposition :
- **En-tête** (1 ligne) : piste et pattern (`A2`), page, « STEP 12 » en inverse quand un pad de grille est tenu (au centre ; sur la page TRIG, à gauche sous l'en-tête), BPM, symbole PLAY / STOP.
- **Zone graphique** selon la page :
  - SRC : **forme d'onde** du sample (min / max par colonne, précalculés au chargement et à chaque changement de sample, jamais dans `process()`), repères STRT, LEN, LOOP, tête de lecture ;
  - FLTR / AMP : tracé de l'enveloppe (et de la courbe du filtre pour FLTR) ; chaque segment a sa propre largeur, tirée de sa seule valeur (attaque et maintien jusqu'à 72 unités, déclin jusqu'à 90) : modifier HOLD ne change pas l'aspect du déclin (la V1 normalisait la durée totale, ce qui liait les segments) ;
  - LFO : forme des deux LFO, phase courante, destination et vitesse (§ 4.1) ;
  - MIX : 8 vumètres ;
  - TRIG : les 64 pas **en 8 × 8 comme sur la grille**, cases de 7 unités, centrés en haut de l'écran (x 92–148, y 1–57, entre la page à gauche et le BPM à droite), mêmes couleurs que les LED (vue PAS ou FILL), début / fin soulignés ; à gauche le pas tenu et l'état du Fill, à droite le pattern, la plage et le pattern demandé ;
  - SETUP / SAMPLING : vumètre d'entrée et forme d'onde en cours d'enregistrement (V3).
- **Grille 2 × 8 cases** calquée sur les potards (28 × 19 unités) : nom sur 4 caractères (gris), valeur (orange) ; **case pleine orange si le pas tenu a un verrou** sur ce paramètre. Une **croix** sépare les quatre groupes de 4 potards (comme sur le LaunchControl).
- **Pied** : nom du sample de la piste, mode de la grille ou FILL ; 2e ligne à droite, toujours : **nom complet de la gamme** (orange, gris en Chromatic) ; à gauche, par priorité : message temporaire (1,2 s : « LOCKS CLEARED », « NOT YET (V2) »…), chargement (« LOADING 12/40 »), erreur (« POOL FULL », « BAD FILE: nom »), nom long du dernier paramètre tourné.
- Zones FLTR et SAMPLING non écrites (pages V2 / V3) ; la page SETUP montre l'occupation du pool et les images par seconde.
- Le coût de dessin sur le MetaModule (forme d'onde de 240 colonnes en particulier) est mesuré dès le prototype.

# 7. Samples

## 7.1 Pool

- **128 cases**, samples **stéréo** (ou mono, deux fois moins de place), stockés en entiers 16 bits à leur fréquence d'origine, lus avec interpolation (rapport de fréquence + TUNE / NOTE).
- **Mémoire totale du pool : 64 Mo** ≈ 5 min 50 s en stéréo 48 kHz (≈ 11 min en mono). Au-delà : « POOL FULL », les fichiers suivants ne sont pas chargés.
- Formats : WAV 16 / 24 bits entiers et 32 bits flottants, mono ou stéréo, toute fréquence.
- **Chargement d'un dossier** (menu du module ; MetaModule : `async_open_dir`) : les WAV du dossier par ordre alphabétique remplissent les cases libres ; aussi « Load sample into slot » pour une case. Chargement dans un **thread** (Rack : `std::thread` ; MetaModule : tâches asynchrones du SDK, `docs/async-threads.md`) ; une piste dont le sample n'est pas encore chargé reste muette.
- Le patch enregistre le **chemin de chaque case** (pas les données audio) ; au chargement du patch, le pool est rechargé en arrière-plan.

## 7.2 Voix (par piste)

Lecture (mode, début, longueur, boucle, bit / sample-rate reduction) → filtre multimode 12 dB (SVF) avec enveloppe ADSR → enveloppe d'amplitude AHD (+ maintien pendant LEN) → overdrive → panoramique et volume → envois delay / reverb → mix. Deux LFO par piste (§ 4.1 ; destinations : paramètres des pages SRC, FLTR, AMP).

## 7.3 Sampling (V3)

- Sources : IN L+R, IN L (mono), **resampling** (sortie principale du module), une piste.
- Déclenchement : manuel (flèche ou pad de la page SAMPLING) ou au **seuil** ; durée max 30 s ; monitoring de l'entrée.
- Rognage début / fin aux potards sur la forme d'onde, normalisation facultative, puis rangement dans une case libre et **écriture WAV** dans un dossier choisi (`SS_001.wav`…), par un thread (code de Recorder). Le patch référence le fichier écrit.

# 8. Entrées, sorties, façade

- Façade 28 HP générée par `tools/SeqSampler/make_panel.py` (`res/SeqSampler.svg/.png`, `src/SeqSamplerLayout.hpp`) : écran 120 × 70 mm en haut, rangée PLAY, BPM, VOLUME, RUN, CLOCK, RESET, RUN, MAIN L / R, puis rangée des 8 sorties A–H et LED GRID / KNOBS. BPM et VOLUME de la façade et ceux de la page SETUP restent liés : le dernier touché l'emporte.
- Contrôles : PLAY / STOP (bouton à LED), BPM, VOLUME ; LED d'activité MIDI GRID et KNOBS. Sans contrôleur, le module joue les patterns enregistrés.
- Entrées : RUN (gate), IN L, IN R (V3).
- Sorties : MAIN L, MAIN R (±5 V, saturation douce au-delà) ; **8 sorties individuelles** A–H ; CLOCK (impulsions de 5 ms au plus, cadence de la page SETUP : 1/16, 1/8, 1/4, 24 ou 48 PPQ), RESET (impulsion au PLAY), RUN (gate).
- **Sortie individuelle** : mono (L+R)/2, après l'enveloppe d'amplitude, l'overdrive et le niveau MIX de la piste, avant le panoramique et les envois ; **branchée, la piste quitte le mix principal et les effets** (point ouvert : sorties individuelles stéréo, au prix de 8 prises de plus).
- Pas de câbles polyphoniques (compatibilité MetaModule).

# 9. Sauvegarde, menu

- Patch : pas, verrous, paramètres des pistes, FX, tempo, chemins du pool, ports MIDI, piste / page sélectionnées.
- Menu : ports MIDI (4), Load folder, Load sample into slot, Clear pool, résolution CLOCK OUT, dossier d'enregistrement (V3).

# 10. Étapes

0. **Prototype matériel** : H4MIDI sur le MetaModule, tri par canal, LED envoyées aux deux contrôleurs, messages du LaunchControl (§ 1.3) ; écran 240 × 140 avec une forme d'onde sur le MetaModule (coût CPU).
1. **V1 lecture** : pool (chargement d'un dossier), 8 voix stéréo (pages TRIG, SRC, AMP), séquenceur à tempo interne, sorties d'horloge, verrous, pages MIX et SETUP, écran, sorties individuelles, tests et mesure CPU sur le MetaModule.
2. **V2** : FLTR, FX (delay, reverb sur les briques `src/dsp/`), *sound locks* (mode REC et LFO : faits).
3. **V3** : sampling (§ 7.3).

## 10.1 V1 (code actuel)

Fichiers : `SeqSamplerParams.hpp` (paramètres, lois, pages), `SeqSamplerSeq.hpp` (séquenceur), `SeqSamplerLfo.hpp` (LFO), `SeqSamplerPool.hpp` (pool, chargement WAV en tranches dans un fil séparé, crêtes pour l'écran), `SeqSamplerVoice.hpp` (voix), `SeqSamplerControl.hpp` (contrôleurs, LED), `SeqSampler.cpp` (module, écran, menu, sauvegarde JSON : pistes, patterns, verrous, chemins des samples). Tests hors Rack : `tests/SeqSampler_test.cpp` (319 vérifications ; mesure CPU : 8 voix ≈ 0,8 % du temps réel sur PC).

Menu : charger un dossier de samples (WAV triés par nom dans les cases libres), charger un sample pour la piste choisie, vider le pool, cadence de CLOCK, effacer la piste, ports MIDI, *Resync controller LEDs*, *Select knob template*.

Protocole :
1. Rack : charger un dossier ; SAMPLES (5) → choisir un sample par piste ; PAS (1) → allumer des pas ; ▲ = PLAY.
2. Pages TRIG / SRC / AMP / MIX / SETUP (pads 1, 2, 4, 7, 8 du LaunchControl) : valeurs et dessins à l'écran.
3. Pad tenu + potard → verrou (pas orange, case pleine) ; pad tenu + ◄ = efface les verrous de la page, ► = tous les verrous du pas.
4. Gestes de GridTrig (§ 5.3) : plage (1 + pads), euclidien (2 + pad), rotation (2 + 1 / 3), Fill continu (1 + 2), Fill temporaire (2 + A–H), mode FILL (couche Fill, A–H tenus) ; effacer une piste (1 + A–H).
5. PATTERN (3) : 7 patterns, copie par la colonne 8, 3 + pad = toutes les pistes ; 3 + 1 / 3 + 2 = sauvegarde / rappel temporaire ; CLAVIER (4) dans la gamme ; SOLO (7), MUTE (8), 7 / 8 + A–H depuis un autre mode ; sorties CLOCK / individuelles.
5b. SETUP : SCAL (nom complet en pied d'écran) ; TRIG : MUTA, TRSP ; 6 + A–H = notes aléatoires.
5c. REC (6) : frappes A–H et clavier en lecture, QUAN ON / OFF, LEN = durée d'appui, automation SRC / AMP, 1 + A–H = effacement ; pad de page maintenu + potard = toutes les pistes ; A–H + 1 = trigs effacés.
6. Potards : après un changement de page, la valeur rejoint le potard sans saut, alignés à la butée.
7. Enregistrer le patch, le rouvrir : patterns, verrous et samples rechargés (patchs V1 relus : pas allumés → PAS, conditions FILL / !FILL → états FILL / SANS FILL).
8. MetaModule (plus tard) : même protocole, images par seconde et CPU.

## 10.2 Prototype de l'étape 0 (remplacé par la V1)

Code de l'époque : `src/SeqSampler.cpp` + `src/SeqSamplerProbe.hpp` (supprimé). Pas de séquenceur : le module trie et affiche ce qu'il reçoit, renvoie des LED, joue un sample de test synthétique (1,5 s stéréo).

- **Écran** : en-tête (couleur des 8 pads du LaunchControl, 4 flèches, CLUTCH, images par seconde et temps de dessin moyen) ; forme d'onde du sample de test avec tête de lecture ; 16 cases de potards (valeur relative, barre, trait gris = position physique du potard) ; 3 derniers messages (`G` grille, `K` potards, `?` autre canal ; `uN` = câble USB, MetaModule seulement) ; compteurs par source.
- **Grille** : pad tenu = vert et joue le sample (hauteur selon le pad) ; boutons 1–8 et A–H basculent rouge / vert.
- **LaunchControl** : potards en mode relatif, ▼ = embrayage, ▲ = joue le sample ; pads : appui = éteint → rouge → orange → vert.
- **Menu** : ports MIDI (Rack : grille et potards séparés, sélection automatique « launchpad » / « launch control » ; MetaModule : un seul port « Controllers ») ; *Resync controller LEDs* ; *Select knob template: factory 1 (SysEx)* ; *Grid channel test* (allume le pad en haut à gauche de la grille par un message **canal 9** : s'il s'allume, la grille ignore le canal) ; colonnes (240 / 120 / 60) et façon de dessiner la forme d'onde.

Protocole :
1. Rack, contrôleurs en direct : chaque contrôleur compté dans sa source, LED des deux, potards relatifs, embrayage.
2. Rack, contrôleurs via le H4MIDI (même périphérique pour les deux ports) : idem, aucun message en double.
3. *Grid channel test* : le pad doit rester éteint.
4. *Select knob template* : le LaunchControl passe sur le template d'usine 1 (messages `K`, pas `?`).
5. MetaModule + H4MIDI : idem 1 ; noter les câbles `uN` affichés pour chaque contrôleur ; alimentation stable.
6. MetaModule : images par seconde et temps de dessin pour chaque façon de dessiner la forme d'onde, sample en lecture (pad tenu).

Résultats sur le simulateur MetaModule (PC, indicatif) : 39 images/s, 1,0 ms (lignes) / 0,4 ms (polygone rempli).

# 11. Points ouverts

- Pas aléatoires de GridTrig non repris (6 + A–H = notes aléatoires).
- Tonique de la gamme : aucune (degré 0 = hauteur du sample, accordée par TUNE).
- Sorties individuelles stéréo (V1 : mono).
- Budget CPU sur le MetaModule (8 voix stéréo + filtre + 2 LFO + reverb) : option « Eco » si nécessaire.

# 12. Hors périmètre

Sorties de notes CV / pistes MIDI, banques de patterns et mode chaîne (song), polyphonie par piste, time-stretch, découpage en tranches (idée pour plus tard).
