# SeqSampler — Spécifications (v0.6 : V1 + retours d'essai — gestes de GridTrig, 8 patterns, potards à rattrapage, gammes, MUTA, TRSP, SOLO / MUTE de GridTrig, sauvegarde temporaire, mode REC, potards sur toutes les pistes, LFO ; V3 : pool mono, sampling ; ajouts de SeqFM / SeqTwine : ACCU, retour des pas aux réglages de la piste, ▼ + potard, DIR, condition 1ST, chaînes, arpégiateur, copie de pas, réinitialisation / hasard d'une page ; v0.7 : page FLTR, pages dans l'ordre de SeqFM / SeqTwine (pad 3 = FX, vide) ; conforme au code)

# Contexte

Groovebox à **8 pistes de samples** (mono depuis la V3) avec séquenceur 64 pas et *parameter locks*, pour VCV Rack 2 et le 4ms MetaModule (même code source, cf. `CLAUDE.md`). Ligne directrice : se rapprocher des possibilités du Digitakt (mk1) d'Elektron, adaptées à deux contrôleurs MIDI pilotés **en dur** par le module (comme GridTrig) :

- **grille** : Novation Launchpad Mini MK1 (64 pads + 16 boutons ronds, LED bicolores) — séquence, pistes, modes ;
- **potards** : Novation LaunchControl mk1 (16 potards, 8 pads à LED, 4 flèches) — pages de paramètres, *parameter locks* ;
- un **écran** sur la façade : forme d'onde, paramètres, verrous.

- Slug et nom : **`SeqSampler`** / **SeqSampler**. Statut **`dev` définitivement** : module propre au matériel de l'auteur, **jamais publié** (pas de passage en release, pas de guide sur le site). Guide brouillon `docs/SeqSampler.md` / `.en.md` (visible avec `mkdocs serve`), figures générées par `tools/SeqSampler/make_doc_figures.py` (grilles, contrôleur de potards, maquettes d'écran fidèles à `SeqSamplerDisplay`) : à régénérer et à mettre à jour quand les gestes, les LED ou l'écran changent.
- Description : *« Eight-track sample groovebox with parameter locks and in-module sampling, played on an 8x8 grid and a 16-knob MIDI controller »*. Tags : `Sampler`, `Sequencer`, `Drum`, `MIDI`. Catégorie `sources`.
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
- ▼ maintenu + potard : le réglage s'applique à tous les pas du pattern joué (§ 2.4). (Historique : ▼ était un embrayage, potards ignorés ; remplacé.)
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

- 8 pistes A–H, **8 patterns** (1–8) par piste (changement à la fin de la boucle, immédiat à l'arrêt), plage de pas STRT–END par pattern (défaut 1–16), solo et mute exclusifs sur une piste.
- **Gamme** (SCAL, page SETUP, globale) : les 27 gammes de SequencerLab (Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog (approx.), Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor). Degré 0 = hauteur d'origine du sample (corrigée par TUNE / FINE). NOTE, TRSP, le mode CLAVIER, les notes aléatoires et MUTA comptent en **degrés de la gamme** (comme SequencerLab) : changer de gamme réharmonise la mélodie (Major → Minor : la tierce devient mineure). En Chromatic, degré = demi-ton (patchs antérieurs inchangés).
- Hauteur d'un déclenchement : `degré = NOTE + TRSP (+ mutation)`, converti en demi-tons dans la gamme, limité à ±60.
- **État** d'un pas, comme GridTrig : éteint, PAS (joue toujours), FILL (joue seulement en Fill), SANS FILL (joue seulement hors Fill) ; deux bits N (hors Fill) et F (en Fill). Un pas est **actif** (vue PAS) s'il joue hors Fill.
- Par pas aussi : **NOTE** (±24 degrés, affichée en demi-tons), **VEL**, **LEN** (1/8 à 64 pas, INF), **PROB** (0–100 %), **COND** (---, 1:2, 2:2, 1:3…4:4), **RTRG** (1 à 8 déclenchements dans le pas, longueur divisée d'autant), **MICR**, **MUTA** (0–100 % : à chaque passage, avec cette probabilité, la note est remplacée par un degré voisin, jusqu'à une octave au-dessus ou en dessous à 100 % ; tirée une fois par passage, les retrigs gardent la même note ; la note écrite ne change pas), et les **verrous** (§ 3). Un pas qui s'allume prend les valeurs TRIG de la piste.
- Conditions a:b : jouées quand `boucle mod b = a − 1` (compteur de boucles remis à 0 au PLAY et à chaque changement de pattern). Le Fill est regardé **au moment où le pas joue**.
- Une piste est **en Fill** si le Fill continu est en marche (1 + 2), si elle est tenue en Fill temporaire (2 + A–H) ou si son bouton A–H est tenu en mode FILL (§ 5).
- Une piste est **monophonique** : un nouveau déclenchement coupe la voix précédente avec un fondu de 64 échantillons (1,3 ms).

## 2.4 Ajouts communs avec SeqFM et SeqTwine

Le séquenceur et la couche contrôleur des trois modules sont alignés (mêmes gestes, mêmes pages) pour qu'on n'ait qu'une façon de jouer à retenir. `SeqSamplerSeq.hpp` est dérivé de `SeqFMSeq.hpp` (au namespace près), avec ce qui est propre au sampler : paramètres de sample par piste (`samp[]`), défauts des paramètres de sample. Les ajouts sont décrits dans `SeqFM_Specs.md` § 2 bis : **ACCU** (TRIG, potard 15), **pads maintenus + 1** / **A–H + 1** (retour des pas aux réglages de la piste, sauf NOTE), **A–H + 2** (effacement des trigs, l'ancien A–H + 1), **▼ maintenu + potard** (tous les pas), **DIR** (TRIG, potard 16), **condition 1ST**, **chaînes de patterns**, **arpégiateur** et **page ARP** (2ᵉ appui sur le pad TRIG), **copie de pas** (pad tenu + autres pads tapés), **pad de page + ◄ / ►** (réinitialisation / hasard de la page ; hors du hasard : VOL, LEV, SMPL, STRT, END, SPD ; SMPL hors de la réinitialisation aussi). Différences :

- **pas de SLID** (pas de glissando pour un lecteur de samples) : le potard 14 de TRIG reste vide, pour que ACCU (15) et DIR (16) gardent leur place ; `Trig.slide` est toujours faux ;
- ▼ + potard sur un paramètre de son : pages SRC (SMPL compris : un seul sample pour toute la piste), AMP et LFO ; pas sur MIX ni dans la vue SAMPLING ;
- arpège : chaque note relance le sample (piste monophonique) ; NLEN agit comme LEN, c'est-à-dire avec HOLD = NOTE ; les notes suivant la première ne redéclenchent pas les LFO (`cont`) ;
- un pad de page en vue SAMPLING sort vers la vue SAMPLES et affiche la page (inchangé) ; le pad TRIG y bascule ensuite TRIG ↔ ARP comme ailleurs.

Tests : `tests/SeqGroove_additions.inc`, inclus aussi par `tests/SeqSampler_test.cpp`, avec `SND_PAGE` / `SND_P1` / `SND_P2` / `SLOT_P` = `PG_SRC` / `P_TUNE` / `P_FINE` / `P_SMPL`.

# 3. Parameter locks

- **Poser un verrou** : maintenir un ou plusieurs pads de pas sur la grille (mode PAS) et tourner un potard : le paramètre prend, **pour ces pas seulement**, la valeur affichée + delta. Plusieurs pads tenus : même delta appliqué à chacun (chaque pas part de sa propre valeur).
- Tenir un pad éteint et tourner un potard allume le pas (comme sur le Digitakt).
- **Effacer** : pad maintenu + ◄ = verrous de la page affichée pour ce pas ; pad maintenu + ► = tous les verrous du pas.
- Paramètres verrouillables (V1) : les 16 des pages SRC et AMP, dont **SMPL** (verrou de sample = *sound lock*). Ensuite : LFO (§ 4.1) et FLTR (§ 4.2), 39 en tout. Les paramètres de la page TRIG sont des paramètres **du pas** lui-même. Les pages FX, MIX et SETUP ne sont pas verrouillables ; sur TRIG, la rangée basse (piste) ignore les pads tenus.
- Appui bref sur un pas éteint : il s'allume à l'appui ; sur un pas allumé : il s'éteint au relâchement, sauf si un potard l'a modifié pendant le maintien.
- Stockage sans allocation : table fixe `pattern × pas × paramètre` d'octets par piste, 255 = pas de verrou (8 × 8 × 64 × 16 = 64 Ko).
- La rotation (§ 5) déplace les verrous avec les pas ; la copie de pattern les copie.
- Au déclenchement d'un pas, la voix prend les valeurs de la piste remplacées par les verrous du pas ; elles restent jusqu'au déclenchement suivant.

# 4. Pages de paramètres (LaunchControl)

Les **8 pads** du LaunchControl choisissent la page ; les **16 potards** règlent les 16 paramètres de la page pour la piste sélectionnée (rangée haute = 1–8, rangée basse = 9–16). Sans pad de grille tenu : valeurs de la piste ; pad(s) tenu(s) : verrous (§ 3).

| Pad | Page | Rangée haute (1–8) | Rangée basse (9–16) |
|---|---|---|---|
| 1 | **TRIG** (pas) | NOTE (±24 degrés), VEL, LEN, PROB, COND (dont 1ST), RTRG, MICR, MUTA | piste : SPD (vitesse), SWNG, STRT, END (plage du pattern), TRSP (transposition ±24 degrés), —, ACCU (valeur de pas), DIR (§ 2.4) |
| 1 (2ᵉ appui) | **ARP** (piste) | MODE, SPD, RNGE, NLEN, LEN, —, —, — | OFS1 à OFS8 (§ 2.4) |
| 2 | **SRC** | TUNE (±24), FINE, PLAY (avant, arrière, boucle, boucle aller-retour), STRT, LEN, LOOP (début de boucle), BITS, SRR | SMPL (sample de la piste), LEV (gain d'entrée), — |
| 3 | **FX** (global) | DELAY : TIME, FDBK, PING, WIDTH, HPF, LPF, —, LEV | REVERB : PRE, SIZE, DAMP, HPF, LPF, —, —, LEV |
| 4 | **FLTR** (§ 4.2) | CUT, RES, TYPE (LP24 / LP12 / HP12), ENV (±64 = ±8 octaves), FATK, FDEC, KTRK, — | — |
| 5 | **AMP** | ATK, HOLD (0 = NOTE : longueur du pas), DEC (127 = INF), OVER (overdrive), PAN, VOL, DLY (envoi, V2), REV (envoi, V2) | — |
| 6 | **LFO** (§ 4.1) | LFO 1 : SPD, WAVE, DEST, DEPT, MODE, FADE, PHAS, SYNC | LFO 2 : mêmes paramètres |
| 7 | **MIX** | niveaux des pistes A–H dans le mix (MIX, distinct de VOL) | PAN des pistes A–H (le même que sur AMP) |
| 8 | **SETUP** | BPM, MAIN (volume), CLK (résolution CLOCK OUT), SCAL (gamme, 4 lettres ; nom complet en pied d'écran), QUAN (quantification du mode REC, ON par défaut), CLIK (niveau du métronome, OFF par défaut ; même réglage que dans la vue SAMPLING) | — (le sampling a sa propre vue, § 7.3) |

- Sans pad de grille tenu, la page TRIG règle les **valeurs par défaut** des pas qu'on allume ensuite (comme le Digitakt), MUTA compris.
- **LEN** (longueur de note) : durée pendant laquelle l'enveloppe d'amplitude reste au maximum quand HOLD = NOTE (défaut), divisée par le nombre de retrigs ; ensuite vient le déclin DEC. Avec DEC = INF (défaut) le son continue jusqu'à la fin du sample (ou indéfiniment en boucle) : LEN n'a alors d'effet que si DEC < INF. Si HOLD ≠ NOTE, LEN est ignorée. LEN = INF : maintien sans fin. Un nouveau déclenchement de la piste coupe toujours la note précédente (fondu de 1,3 ms). Même logique que le Digitakt.
- **TRSP** : transposition de la piste en degrés de la gamme (les notes restent dans la gamme) ; réglage de piste, non verrouillable, s'applique aussi au mode CLAVIER. Distinct de TUNE (page SRC), qui accorde le sample en demi-tons.
- Les noms tiennent en 4 caractères (contrainte de l'écran, § 6). Lois : temps d'enveloppe 0 puis 2 ms à 10 s (exponentiel) ; VEL, VOL, LEV, MIX, MAIN : 100 = gain 1 ; STRT / LEN / LOOP en 128es de la longueur ; BITS : OFF puis 15 à 1 bits ; SRR : OFF puis maintien de 1 + SRR/4 échantillons ; OVER : gain 1 + 0,12 × OVER dans une saturation douce, compensé.
- **Toutes les pistes** : **pad de page maintenu + potard** (le pad de la page affichée, ou un autre, qui l'affiche) : la même variation sur les 8 pistes, chacune à partir de sa propre valeur (valeurs de piste et valeurs TRIG par défaut ; sur MIX, le potard d'une piste agit sur la même colonne de toutes les pistes ; STRT / END : plage du pattern joué de chaque piste). Les pas tenus sont ignorés, les réglages globaux (SETUP) aussi. Écran : « ALL » en rouge dans l'en-tête, « ALL nom : valeur » en pied.
- Page V2 (FX) : pad éteint, sélection refusée avec le message « NOT YET (V2) ».
- **LED des pads** : page affichée orange plein, autres pages vert faible, pages non encore réalisées éteintes ; pad(s) de grille tenu(s) : pages contenant au moins un verrou pour ces pas en rouge faible.
- **Flèches** : ▲ PLAY / STOP ; ▼ maintenu + potard = tous les pas (§ 2.4) ; ◄ ► piste précédente / suivante (sans pad tenu) ou effacement des verrous (pad tenu, § 3).

## 4.1 Page LFO (fait)

Deux LFO **par piste**, lents, pour moduler les paramètres de la piste. Page LFO (pad 6) : LFO 1 sur la rangée haute, LFO 2 sur la rangée basse, mêmes paramètres. Les quatre premiers potards de chaque rangée (groupe de gauche) sont l'essentiel, les quatre suivants (groupe de droite) les compléments.

| Potard | Nom | Valeurs | Rôle |
|---|---|---|---|
| 1 / 9 | **SPD** | 128 | vitesse. SYNC = FREE : 0,01 à 10 Hz, exponentiel (défaut 0,5 Hz). SYNC = BPM : 16 durées de cycle en pas (1 pas = une double croche) : 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 256, 512 (affiché `16` ou, à partir d'une mesure, `1B`, `2B`… ; 8 crans de potard par durée) |
| 2 / 10 | **WAVE** | 4 | forme : SIN (sinus), TRI (triangle), RND (aléatoire par paliers : nouvelle valeur à chaque cycle), SRND (aléatoire lissé : passage en douceur d'une valeur à la suivante, courbe en cosinus) |
| 3 / 11 | **DEST** | 16 | destination : `---` (aucune, défaut), TUNE, FINE, STRT, LEN, LOOP, BITS, SRR, LEV, OVER, PAN, VOL, puis la vitesse / profondeur de l'autre LFO : **L2SP, L2DP** (LFO 1), **L1SP, L1DP** (LFO 2) (§ 4.1, modulation croisée), puis **CUT, RES** (filtre, § 4.2 ; ajoutés à la fin pour garder les valeurs des patchs) |
| 4 / 12 | **DEPT** | 128 | profondeur, **bipolaire** : −64 à +63 (défaut 0 = sans effet ; négatif = modulation inversée). À ±64, le LFO balaie toute la plage du paramètre de part et d'autre de sa valeur : c'est l'atténuateur qui limite l'effet |
| 5 / 13 | **MODE** | 4 | FREE (défaut : tourne sans arrêt ; phase remise à PHAS au PLAY, donc calée sur la séquence), TRIG (repart de PHAS à chaque déclenchement de la piste), ONE (un seul cycle par déclenchement, puis reste sur sa dernière valeur), HOLD (la valeur du LFO, qui tourne librement, est prise au déclenchement et tenue jusqu'au suivant) |
| 6 / 14 | **FADE** | 128 | fondu d'entrée de la modulation après chaque déclenchement de la piste : 0 = sans fondu (défaut), puis 2 ms à 10 s (même loi que les enveloppes) ; vaut pour tous les modes |
| 7 / 15 | **PHAS** | 128 | phase de départ, 0 à 360° (128 crans), utilisée par FREE (au PLAY), TRIG et ONE |
| 8 / 16 | **SYNC** | 2 | FREE (Hz, défaut) ou BPM (durées de SPD calées sur le tempo) |

- **Calcul** : à la cadence de contrôle (tous les 32 échantillons, ~1,5 kHz), jamais dans la boucle par échantillon. Valeur du LFO ∈ [−1, 1] × fondu ; modulation du paramètre = `LFO × DEPT / 64 × (nombre de valeurs − 1)`, en crans du paramètre, ajoutée à la valeur jouée (valeur de piste ou verrou du pas), puis bornée à la plage du paramètre. Deux LFO sur la même destination s'additionnent.
- **Modulation croisée** (destinations LxSP / LxDP, communes à SeqSampler, SeqFM et SeqTwine) : même loi, en crans de SPD ou DEPT (± 127 à DEPT ±64), ajoutée au réglage du LFO visé puis bornée à 0–127. Un LFO ne se vise pas lui-même (sa destination serait prise) : chaque LFO propose les autres LFO de la piste, dans l'ordre (`lfoDestParam(k, d)`). Calculée avec les valeurs du LFO au tick de contrôle précédent (≈ 0,7 ms) : l'ordre des LFO est indifférent et les boucles (LFO 1 ↔ LFO 2) restent stables. SPD modulé est fractionnaire : la vitesse en Hz vient d'une table de 128 valeurs (`lfoHz`), interpolée linéairement, sans `pow` à la cadence de contrôle ; en SYNC = BPM, la durée de cycle la plus proche. Pas une destination de la voix (ne rend pas la modulation « continue »).
- **Destinations continues** (suivies pendant le son, recalculées à la cadence de contrôle pour la voix en cours) : TUNE, FINE (rapport de lecture), BITS, SRR, LEV, OVER, PAN, VOL, et FREQ / RESO du filtre. **Destinations prises au déclenchement** (comme sur le Digitakt) : STRT, LEN, LOOP — la valeur du LFO au moment du déclenchement ; les modifier en cours de lecture ferait sauter la tête de lecture.
- Hasard (RND, SRND) : un générateur par LFO, graine tirée au démarrage du module.
- **Verrous** : les 16 paramètres LFO sont verrouillables, pris au déclenchement comme les autres (ex. : DEPT ou DEST différents sur un pas). La table de verrous passe de 16 à 32 paramètres par pas, puis 39 avec FLTR : 8 × 8 × 64 × 39 octets ≈ 160 Ko.
- Sauvegarde temporaire (3 + 1) et effacement de piste (1 + A–H) incluent les réglages LFO. Pad de page maintenu + potard : même réglage LFO sur toutes les pistes (§ 4).
- **Écran** (zone graphique de la page LFO) : les deux formes d'onde l'une sous l'autre, largeur = un cycle, amplitude proportionnelle à DEPT (inversée si négative), point sur la phase courante (voix en cours), destination et vitesse en clair à droite (`LFO1 TUNE 0.50Hz`). Cases : valeurs sur 4 caractères (`0.50`, `1B`, `SRND`, `TUNE`, `-32`) ; nom long en pied.
- Une destination de page affichée (SRC, AMP) modulée par un LFO : la case du paramètre montre la valeur réglée, et un trait sous la case, du bord gauche jusqu'à la valeur modulée, la suit en direct.
- **CPU** (mesuré, `tests/SeqSampler_test.cpp`) : pire cas, 16 LFO actifs et 8 voix modulées en continu ≈ 0,16 % du temps réel sur PC ; un LFO sans destination ou à DEPT 0 ne calcule pas sa valeur. Le temps de fondu n'est recalculé (puissance) que quand son réglage change ; la vitesse en Hz vient d'une table (plus de puissance, même modulée). Le rapport de lecture (TUNE / FINE modulés) demande une puissance de 2 par voix et par tick. À mesurer sur le MetaModule ; si besoin, option Eco : LFO calculés un tick sur quatre.
- Code : `src/SeqSamplerLfo.hpp` (`Lfo`, `TrackLfos` : réglages résolus avec les verrous du dernier pas déclenché, modulation, valeurs prises au déclenchement), `Voice::modulate` (paramètres continus recalculés depuis les valeurs du déclenchement + modulation).
- Tests : formes (bornes, période en Hz et en pas au tempo), modes (FREE calé au PLAY, TRIG, ONE, HOLD), fondu, profondeur bipolaire et bornage, destinations continues vs prises au déclenchement, verrous LFO, sauvegarde JSON.

## 4.2 Page FLTR (fait)

Filtre de SeqFM / FM-LAB (mêmes lois), dans `SeqSamplerVoice.hpp`, après l'overdrive et avant l'enveloppe d'amplitude.

| Potard | Nom | Valeurs | Rôle |
|---|---|---|---|
| 1 | **CUT** | 128 (défaut 127) | coupure, 20 Hz à 20 kHz, exponentielle (`cutLog2`) |
| 2 | **RES** | 128 (défaut 0) | résonance : amortissement `k = kmin + (0,04 − kmin) × r(2 − r)` |
| 3 | **TYPE** | LP24, LP12, HP12 | SVF à intégration trapézoïdale : LP24 = deux étages (Butterworth d'ordre 4 à RES 0 : k 0,7654 puis 1,8478, la résonance sur le premier), LP12 / HP12 = un étage (k 1,4142 à RES 0) |
| 4 | **ENV** | −64…+64 (défaut 0) | profondeur de l'enveloppe : ±8 octaves |
| 5 | **FATK** | 128 (défaut 0) | attaque, `envTime` (linéaire) |
| 6 | **FDEC** | 128 (défaut 64) | déclin exponentiel jusqu'à 0,001 en `envTime` |
| 7 | **KTRK** | 128 (défaut 0) | suivi de la hauteur (note + TUNE + FINE, bornée à −8…+6 octaves), 127 = 1 octave par octave |

- Verrouillables (ajoutés à la fin des verrouillables, après les LFO : les patchs gardent leurs index) ; CUT et RES sont des destinations des LFO (continues). Coupure = CUT + ENV × enveloppe + KTRK, bornée à 8 Hz…46 kHz et à 0,45 × fs.
- **Cadence de contrôle** : enveloppe et coefficients tous les 32 échantillons (`kFilterCtrl`), coefficients rampés linéairement entre deux (g et les deux `a = 1 / (1 + g(g + k))`) : pas de division ni de `tan` par échantillon.
- **Contournement** : pas de calcul quand le filtre est ouvert (LP : coupure + part négative de l'enveloppe > 19 kHz ; HP : < 21 Hz sans enveloppe positive) ; `fUsed` faux (ouvert et enveloppe incapable de le fermer) : seule l'enveloppe avance. Entrée et sortie de la zone ouverte : fondu sec / filtré sur 32 échantillons ; à l'entrée, l'état du filtre part du signal (LP : `ic2 = x`). Test : 200 Hz balayé par un LFO dans et hors de la zone ouverte, plus grand écart entre échantillons = celui du sinus seul.
- L'enveloppe repart à chaque déclenchement (chaque note d'arpège comprise). Pas de compensation de la résonance (comme SeqFM) : à RES 120, ×12 environ sur un sinus à la coupure.
- **CPU** (PC, `tests/SeqSampler_test.cpp`) : 8 voix filtres ouverts 0,33 % du temps réel, LP24 + RES + ENV 0,62 %. Estimation MetaModule (rapport PC / MetaModule de SeqFM) : quelques % de plus pour 8 voix filtrées ; pas d'interrupteur global tant que la mesure sur le module ne le demande pas.
- Écran : courbe de réponse (20 Hz–20 kHz, −48…+24 dB) avec la coupure, enveloppe du filtre (hauteur = |ENV|, vers le bas si négative) — repris de SeqFM.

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
| 3 | **PATTERN** | ligne t = piste t, colonnes 1–8 = patterns 1–8 ; 2 tenu = copie, 1 tenu = effacement (§ 5.4) | sélection |
| 4 | **CLAVIER** | **seulement les notes de la gamme** : colonne +1 degré, ligne ≈ une quarte (`round(5n/12)` degrés pour une gamme de n notes : 5 en Chromatic, 3 pour 7 notes, 2 ou 3 pour 5–6 notes), pad en bas à gauche une octave sous la hauteur du sample ; **pad(s) de la hauteur d'origine du sample** (avec TUNE = 0, TRSP comprise) orange plein, autres toniques orange faible ; HOLD = NOTE : le son ne dure que pendant l'appui (puis DEC ; DEC = INF : il continue, comme avec LEN) ; joue la piste sélectionnée (avec sa TRSP, vélocité = VEL par défaut de la piste) | sélection |
| 5 | **SAMPLES** (5 + 6 : vue SAMPLING, § 7.3) | 64 cases du pool (nouvel appui sur 5 : cases 65–128, bouton rouge) ; case chargée vert faible, sample de la piste orange ; appui = choisit le sample de la piste et le pré-écoute ; appui sur une case **vide** = **case cible** (clignote orange ; nouvel appui = annulée) du prochain fichier chargé par le menu ou du prochain SAVE ; **1 maintenu + pad** = retire le sample du pool (le fichier reste sur le disque ; les autres cases ne bougent pas, les pistes qui l'utilisaient deviennent muettes) | sélection |
| 6 | **REC** (§ 5.6) | clavier de la piste sélectionnée, comme CLAVIER ; joué en lecture = enregistré | **pads de batterie** : chaque bouton joue sa piste (note TRIG par défaut) et l'enregistre ; la piste se choisit par ◄ ► |
| 7 | **SOLO** | comme PAS | pistes appuyées ensemble, solo basculé au relâchement de la dernière |
| 8 | **MUTE** | comme PAS | pistes appuyées ensemble, mute basculé au relâchement de la dernière |

## 5.3 Boutons 1 et 2 maintenus

| Geste | Action |
|---|---|
| 1 maintenu + 1er pad | pas de début du pattern joué de la piste sélectionnée ; le pas de fin suit s'il était avant |
| 1 maintenu + pads suivants | pas de fin, compté par rapport au 1er pad (inversés si besoin : début = le plus petit) |
| 1 maintenu + A–H | **efface la piste** : 8 patterns, réglages de la piste et des pas par défaut, mute / solo désactivés. En mode REC : efface les pas de la piste au passage de la tête de lecture tant que A–H est tenu (§ 5.6) |
| pads de pas maintenus + 1 | ces pas **reprennent les réglages de la piste** (verrous effacés, valeurs TRIG de la piste sauf NOTE), « STEP RESET » (§ 2.4) |
| A–H maintenu + 1 | la même chose sur **tous les pas** du pattern joué de ces pistes (les pas restent posés), « STEPS RESET: A » |
| A–H maintenu + 2 | **efface les trigs** du pattern joué de ces pistes (pas, valeurs, verrous) ; plage et réglages gardés. L'ordre compte : 1 puis A–H efface toute la piste, 2 puis A–H = Fill temporaire |
| 1 maintenu + 2 | **Fill continu** marche / arrêt, toutes les pistes |
| 2 maintenu + pad n | **euclidien** : n pas répartis sur la plage, le 1er sur le pas de début ; dans la couche de la vue (mode FILL : couche Fill ; sinon couche principale). Couche principale : pas choisis → PAS, autres pas actifs → éteints, pas FILL gardés. Couche Fill : seulement sur les pas non actifs, choisis → FILL, autres → éteints |
| 2 maintenu + 1 / 3 | **rotation** d'un pas vers la gauche / la droite des pas de la plage, avec leurs réglages et leurs verrous |
| 2 maintenu + A–H | **Fill temporaire** de ces pistes jusqu'au relâchement de 2 |
| 3 maintenu (grille : vue PATTERN) + pad de la colonne c (n'importe quelle ligne) | **les 8 pistes** passent au pattern c (fin de boucle, immédiat à l'arrêt), dans tous les modes |
| 3 maintenu + 1 | **sauvegarde temporaire** des 8 pistes : pattern joué de chaque piste (pas, verrous, plage) et réglages de la piste (valeurs TRIG par défaut, SPD, SWNG, TRSP, SRC, AMP, MIX) ; pas le tempo, la gamme, mute / solo ; non enregistrée dans le patch |
| 3 maintenu + 2 | **rappel** : chaque piste retrouve son contenu sauvegardé et redemande le pattern sauvegardé (« NOTHING SAVED » sans sauvegarde). Comme le *temp save / reload* du Digitakt, pour toutes les pistes |
| 5 maintenu + 6 | vue **SAMPLING** (entrée / sortie), § 7.3 (V3) |
| 1 maintenu + pad (mode SAMPLES) | **retire le sample** de la case (pas du disque) |
| 6 maintenu + A–H | **notes aléatoires** dans la gamme sur les pas allumés du pattern joué de ces pistes, à une octave au plus de la hauteur du sample (±n degrés) |
| 7 / 8 maintenu + A–H | pistes **marquées** (orange ; nouvel appui = démarquée), solo / mute basculé au **relâchement** de 7 / 8, sans changer de mode ; A–H montrent la vue SOLO / MUTE tant que le bouton est tenu |

Les gestes 1 / 2 + pads valent dans les vues de pas (PAS, FILL, SOLO, MUTE). Attention à l'ordre, comme sur GridTrig : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche ; **3 puis 2** = rappel, **2 puis 3** = rotation à droite.

## 5.4 Patterns et copie

- Mode PATTERN, pad (piste t, colonne c) : la piste t joue le pattern c à la fin de sa boucle (tout de suite à l'arrêt).
- **Copie** : tenir le bouton 2, appuyer sur le pattern source puis sur le pattern destination (n'importe quelle piste : copie d'une piste à l'autre possible). Pas, verrous et plage sont copiés ; pas les réglages de la piste. Le pad source clignote en rouge en attendant la destination ; on peut enchaîner plusieurs copies sans lâcher 2.
- **Effacement** : tenir le bouton 1, appuyer sur un pattern.
- **Chaîne** : un pad tenu + un autre pad de la même ligne (§ 2.4) ; patterns de la chaîne en vert faible.
- LED : pattern joué vert (clignotant si un autre est demandé), pattern demandé orange clignotant, pattern non vide orange faible, vide éteint (« vide ? » recalculé pour 4 patterns par mise à jour des LED : le faire pour tous à chaque fois coûtait 1,2 % de CPU).

## 5.5 LED

- Vue PAS : pas actif vert, **orange avec verrou(s)**, vert faible avec condition, probabilité < 100 % ou MUTA > 0 ; pas de début et de fin inactifs orange faible ; pas hors plage éteints ; tête de lecture rouge (rouge faible sur un pas qui ne joue pas) ; pad tenu rouge.
- Vue FILL : PAS vert, FILL orange, SANS FILL rouge faible ; début / fin orange faible ; tête de lecture et pad tenu rouges.
- A–H (couleurs de GridTrig) : piste en Fill orange clignotant ; **piste mutée rouge** (rouge faible si elle n'est pas sélectionnée) ; sinon piste choisie verte, solo vert faible, orange bref quand la piste joue. Vue SOLO (mode 7 ou 7 tenu) : solo vert, mutée rouge faible, marquée / appuyée orange. Vue MUTE (mode 8 ou 8 tenu) : mutée rouge, solo vert faible, marquée / appuyée orange.
- 3 tenu : la grille montre la vue PATTERN.
- Boutons 1–8 : mode actif orange (REC : rouge, clignotant pendant la lecture), autres modes vert faible, bouton tenu orange ; 2 clignote en orange dès qu'une piste est en Fill.

## 5.6 Mode REC (enregistrement en direct)

- Appui bref sur 6 : mode REC (bouton 6 rouge, clignotant pendant la lecture ; écran : « REC » en rouge dans l'en-tête, « REC Q » si QUAN = ON). 6 maintenu + A–H reste « notes aléatoires ».
- Séquence arrêtée : REC armé, les pads jouent sans rien écrire ; l'enregistrement commence au PLAY.
- **Grille** : clavier de la piste sélectionnée (mêmes notes et LED que CLAVIER, NOTE limitée à ±24 degrés). **A–H** : pads de batterie, note TRIG par défaut de la piste ; pas de sélection (◄ ► choisissent la piste). VEL = VEL par défaut de la piste (le Launchpad Mini MK1 n'envoie pas de vélocité).
- **Métronome** : CLIK (page SETUP, ou vue SAMPLING) > 0 → clic sur chaque temps pendant la lecture en mode REC (1,6 kHz sur le 1er temps de 4, 1 kHz sinon), dans MAIN, jamais enregistré.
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
  - SAMPLING (vue de la grille, § 7.3) : forme d'onde de la prise, zone, vumètre d'entrée.
- **Grille 2 × 8 cases** calquée sur les potards (28 × 19 unités) : nom sur 4 caractères (gris), valeur (orange) ; **case pleine orange si le pas tenu a un verrou** sur ce paramètre. Une **croix** sépare les quatre groupes de 4 potards (comme sur le LaunchControl).
- **Pied** : nom du sample de la piste, mode de la grille ou FILL ; 2e ligne à droite, toujours : **nom complet de la gamme** (orange, gris en Chromatic) ; à gauche, par priorité : message temporaire (1,2 s : « LOCKS CLEARED », « NOT YET (V2) »…), chargement (« LOADING 12/40 »), erreur (« POOL FULL », « BAD FILE: nom »), nom long du dernier paramètre tourné.
- Zone FLTR non écrite (page V2) ; la page SETUP montre l'occupation du pool et les images par seconde.
- Le coût de dessin sur le MetaModule (forme d'onde de 240 colonnes en particulier) est mesuré dès le prototype.

# 7. Samples

## 7.1 Pool

- **128 cases**, samples **mono** (V3 ; V1–V2 : stéréo), stockés en entiers 16 bits à leur fréquence d'origine, lus avec interpolation (rapport de fréquence + TUNE / NOTE). Un fichier stéréo est mixé en mono au chargement ((L + R) / 2).
- **Mémoire totale du pool : 64 Mo** ≈ 11 min 39 s à 48 kHz. Au-delà : « POOL FULL », les fichiers suivants ne sont pas chargés.
- Formats lus : WAV 16 / 24 bits entiers et 32 bits flottants, mono ou stéréo, toute fréquence.
- Chaque case garde le **chemin complet** de son fichier (et son nom pour l'écran) ; le dernier dossier chargé est retenu (`lastDir`, enregistré dans le patch). Les cases d'un pool peuvent venir de dossiers différents ; un fichier déplacé ou renommé laisse sa case vide (« BAD FILE »).
- **Racine des samples** : un fichier situé sous la racine est enregistré (patch, fichier de pool, `lastDir`, dossier d'enregistrement) par son **chemin relatif à la racine** (`Samples/Kicks/k.wav`), les autres par leur chemin complet. Rack : menu « Sample root folder (SD card or its copy)… », réglage de la machine (fichier `SeqSampler.json` du dossier utilisateur Rack, pas dans le patch) ; sans racine, chemins complets. MetaModule : `sdc:/`, puis `usb:/`. Au chargement, un chemin relatif est cherché sous chaque racine, puis tel quel. Usage conseillé : les samples sur la carte SD (ou la clé USB), utilisés dans Rack depuis la carte ou une copie de même organisation, choisie comme racine : un patch fait sur PC retrouve ses samples sur le MetaModule.
- **Fichiers de pool** (`.sspool`, texte : `SSPOOL 1` puis une ligne `case<TAB>chemin` par case) : menus « Save the pool… » et « Load a pool (replaces the pool)… » (MetaModule : `async_save_file` / `async_open_file`). Le chargement **remplace tout le pool** et remet chaque sample **dans sa case d'origine** : les pistes (SMPL = numéro de case) retrouvent leurs sons.
- **Retirer un sample** : 1 maintenu + pad en mode SAMPLES (§ 5.2) ; demande sans verrou depuis le fil audio (`requestRemove`, un bit par case), exécutée par le fil de chargement. **Case cible** : un pad vide en mode SAMPLES ; le prochain « Load a sample for track… » ou SAVE la remplit (sans cible : première case libre, ou après le dernier sample pour SAVE).
- **Chargement d'un dossier** (menu du module ; MetaModule : `async_open_dir`) : les WAV du dossier par ordre alphabétique remplissent les cases libres ; aussi « Load sample into slot » pour une case. Chargement dans un **thread** (Rack : `std::thread` ; MetaModule : tâches asynchrones du SDK, `docs/async-threads.md`) ; une piste dont le sample n'est pas encore chargé reste muette.
- Le patch enregistre le **chemin de chaque case** (pas les données audio) ; au chargement du patch, le pool est rechargé en arrière-plan.

## 7.2 Voix (par piste)

Lecture **mono** (mode, début, longueur, boucle, bit / sample-rate reduction) → niveau LEV → overdrive → filtre (§ 4.2) → enveloppe d'amplitude AHD (+ maintien pendant LEN) → panoramique (loi de balance actuelle : centre = plein des deux côtés) et volume → envois delay / reverb → mix stéréo. Deux LFO par piste (§ 4.1 ; destinations : paramètres des pages SRC, FLTR, AMP).

## 7.3 Sampling (V3, fait)

Enregistrer un sample dans le module, comme le menu SAMPLING du Digitakt : écouter l'entrée, enregistrer, rogner début et fin, écouter le résultat, puis le ranger dans le pool et l'écrire en WAV à côté des autres samples.

### Entrée, sortie
- **5 maintenu + 6** (SAMPLES + REC) : vue **SAMPLING** de la grille ; même geste, ou appui bref sur un bouton de mode, pour en sortir. L'enregistrement et la prise en cours sont gardés en sortant (on peut aller écouter le pattern et revenir).
- Le sampling marche **séquenceur arrêté ou en lecture** (pas plus compliqué à faire : la prise se fait dans un tampon à part) ; en lecture, il permet le *resampling* (source MAIN) et de caler une prise sur le tempo (RLEN).
- Pendant la vue SAMPLING, les **16 potards règlent le sampling** quelle que soit la page ; les pads de page du LaunchControl sont éteints, un appui sur l'un d'eux quitte la vue (retour en SAMPLES) et choisit la page. ▲ reste PLAY / STOP, ◄ ► choisissent la piste qui recevra le sample.

### Déroulé
1. **Écoute** : l'entrée choisie (SRC) passe dans MAIN L / R au niveau MON ; vumètre à l'écran et sur la grille.
2. **REC** (pad 1) : THR = OFF → la prise commence tout de suite ; THR réglé → **armé** (pad 1 clignote), la prise commence quand l'entrée dépasse le seuil, avec **10 ms gardées avant** (tampon circulaire) pour ne pas couper l'attaque.
3. **Arrêt** : REC à nouveau, ou automatiquement à la durée RLEN (si réglée, comptée depuis le début de la prise, au tempo du moment), ou tampon plein : **30 s à 48 kHz** (15 s à 96 kHz : le tampon a une taille fixe).
4. **Rognage** : STRT / END (grossier) et SFIN / EFIN (fin) sur la forme d'onde de la prise ; l'écran zoome autour du repère pendant qu'on tourne un potard fin.
5. **Écoute du résultat** : PLAY (pad 2) joue la zone STRT–END une fois, à la hauteur d'origine, directement dans MAIN (voix d'écoute à part, hors pistes) ; nouvel appui = arrêt. Tant que PLAY est tenu plus de 0,4 s : lecture en boucle jusqu'au relâchement.
6. **SAVE** (pad **8**, à l'écart des autres) : la zone est copiée dans le pool, avec fondus de 2 ms aux bords (pas de clic) et normalisation si NORM = ON, puis :
   - rangée dans la **case cible** si une case vide a été choisie en mode SAMPLES, sinon dans la **case qui suit le dernier sample du pool** (case la plus haute occupée + 1 ; si c'est la 128, première case libre ; aucune : « POOL FULL ») ;
   - donnée à la **piste sélectionnée** (SMPL), qui peut la jouer aussitôt ;
   - **écrite en WAV** par le fil de chargement (§ ci-dessous) ; message « SAVED 043 SS_007 » ;
   - la prise reste affichée (on peut en tirer un deuxième morceau) jusqu'à la suivante ou CLEAR ;
   - **pas de doublon** : la même prise avec la même zone n'est pas sauvée deux fois (« ALREADY SAVED (043) », SAVE éteint) tant que son sample est dans le pool ; un nouveau rognage ou une nouvelle prise réactive SAVE.
7. **CLEAR** (pad **6**, près de SAVE, loin de REC / PLAY) : abandonne la prise.

La sauvegarde est faite **par tranches courtes** par le fil de chargement (une tâche asynchrone longue peut figer le MetaModule) : COPY (16 384 trames par tranche), NORM, PEAKS (16 colonnes), FILE (dossier, nom, en-tête), WRITE (4096 trames par `fwrite`, tranche refaite plus tard si la carte n'écrit pas tout, abandon après ~2 s), puis la case est remplie (rechoisie si elle a été prise entre-temps). L'en-tête de l'écran montre l'étape (« SAVE WRITE 40% »), SAVE clignote. REC et CLEAR ne sont refusés que pendant COPY (le fil lit alors la prise) ; un second SAVE attend la fin du premier. REC sur une prise existante en commence une nouvelle (STRT / SFIN remis à 0, END / EFIN à 127) ; REC pendant l'armement désarme.

### Grille (vue SAMPLING)
| Pads | Rôle, LED |
|---|---|
| ligne 1, pad 1 **REC** | rouge faible au repos, rouge clignotant armé, rouge plein en prise |
| ligne 1, pad 2 **PLAY** | vert faible si une prise existe, vert plein en lecture |
| ligne 1, pad 6 **CLEAR** | rouge faible si une prise existe |
| ligne 1, pads 3–5, 7 | sans effet, éteints |
| ligne 1, pad 8 **SAVE** | orange si une prise existe et n'est pas déjà sauvée (même zone), clignotant pendant l'écriture, éteint sinon |
| lignes 2–7 | forme d'onde grossière de la prise : 8 colonnes = 8 tranches, hauteur = crête de la tranche (6 pads) ; vert dans STRT–END, vert faible hors zone, tête de lecture (PLAY) rouge |
| ligne 8 | **vumètre d'entrée** (après GAIN) : −48 à 0 dB sur 8 pads, vert / orange / rouge ; le dernier pad reste rouge 1 s après un écrêtage |

### Potards (vue SAMPLING)
| Potard | Nom | Valeurs | Rôle |
|---|---|---|---|
| 1 | **SRC** | 4 | source : L+R (moyenne des deux entrées ; IN L seule si IN R n'est pas branchée), L, R, MAIN (*resampling* : mix principal avant VOLUME ; écoute coupée, sinon boucle) |
| 2 | **GAIN** | 49 | gain d'entrée −24 à +24 dB (défaut 0) ; ±5 V = pleine échelle |
| 3 | **THR** | 62 | seuil : OFF (défaut), puis −60 à 0 dB |
| 4 | **MON** | 128 | niveau d'écoute de l'entrée dans MAIN (100 = ×1, défaut 100 ; 0 = coupé) ; vue SAMPLING seulement |
| 5 | **RLEN** | 8 | durée de prise : FREE (arrêt manuel, 30 s max, défaut), 1, 2, 4, 8, 16, 32, 64 pas au tempo (prise d'une mesure pile pour un *loop*) |
| 6 | **NORM** | 2 | normalisation à −0,5 dBFS au SAVE : OFF (défaut) / ON |
| 7 | **CLIK** | 128 | **métronome** pendant la prise (armée ou en cours), et en mode REC pendant la lecture (§ 5.6 ; aussi sur la page SETUP) : niveau, OFF (0, défaut) à 127. Clic court sinus (1 kHz, 1,6 kHz sur le 1er temps de 4) dans MAIN, ajouté après l'entrée : jamais enregistré, même en source MAIN. Séquenceur en lecture : sur ses temps ; arrêté : compté depuis le début de la prise (ou de l'armement), au BPM |
| 8 | — | | |
| 9 | **STRT** | 128 | début, en 128es de la prise |
| 10 | **SFIN** | 128 | début fin : 128 crans dans un cran de STRT (soit 16 384 positions : 1,8 ms pour 30 s) |
| 11 | **END** | 128 | fin, en 128es de la prise (toujours après le début) |
| 12 | **EFIN** | 128 | fin fine, comme SFIN |
| 13–16 | — | | |

### Écriture du fichier
- **Dossier** : celui choisi par le menu « Sample recording folder… » (enregistré dans le patch ; le menu affiche le dossier courant, et « Record next to the loaded samples » annule le choix), sinon `lastDir` (dossier du dernier « Load a folder of samples » ou du dernier fichier chargé). Aucun dossier connu : Rack `<dossier utilisateur Rack>/SeqSampler/`, MetaModule `sdc:/SeqSampler/` (créé si besoin par `system::createDirectories`, à vérifier sur le MetaModule).
- **Nom** : `SS_001.wav`, `SS_002.wav`… : plus grand numéro `SS_nnn` du dossier + 1 (même règle que `REC_nnn` de Recorder ; pas de date : le MetaModule n'a pas d'horloge fiable).
- **Format** : WAV mono 16 bits à la fréquence d'échantillonnage du moteur (celle de la prise), comme le pool.
- Écrit par le fil de chargement (Rack : `std::thread` ; MetaModule : `AsyncThread`), en-tête WAV mono propre à SeqSampler (`writeMonoWav`, celui de Recorder est stéréo). La conversion 16 bits est l'inverse exact de la lecture : un WAV relu redonne les mêmes échantillons. La case reçoit le chemin du fichier une fois écrit : le patch le retrouve à la réouverture. Échec d'écriture : le sample reste jouable dans la case, message « WRITE FAILED (SLOT 043) » (il ne sera pas dans le patch ; Rack efface le fichier partiel, le MetaModule n'a pas de fonction pour le faire).

### Écran (vue SAMPLING)
- En-tête : « SAMPLING », état (`MONITOR`, `ARMED -24dB`, `REC 3.2s`, `READY 2.41s` = durée de la zone, `SAVING`), piste de destination (« TO C »), BPM et lecture comme ailleurs.
- Zone graphique : **vumètre d'entrée** sur toute la largeur (y 15–20, −48 à 0 dB, vert / orange au-dessus de −6 dB / rouge 1 s après un écrêtage), trait rouge = seuil THR ; dessous (y 22–56) la forme d'onde de la prise (en cours : elle se remplit de gauche à droite sur 30 s ou RLEN, en rouge), zone STRT–END (hors zone assombri, bords verts), tête d'écoute rouge ; quand SFIN / EFIN tournent (1,5 s) : **zoom** sur 2/128 de la prise autour du repère, échantillon par échantillon (« ZOOM »).
- Cases : les 16 potards ci-dessus. Pied, ligne 1 : « SAVE: SLOT 043, TRACK C » (case qui suivra le dernier sample ; le nom du fichier n'est connu qu'à l'écriture) ; ligne 2 : messages ; ligne 3 : le dossier d'écriture (tronqué au début), ou le dernier potard tourné.

### Mémoire, CPU
- Tampon de prise : 1 440 000 échantillons mono 16 bits (2,9 Mo ; 30 s à 48 kHz), alloué une fois à la construction, jamais dans `process()` ; un changement de fréquence d'échantillonnage efface la prise. Crêtes par blocs de 256 échantillons, tenues pendant la prise (écran, grille). La copie vers le pool (allocation), les fondus, la normalisation, les crêtes du sample et l'écriture sont faites par le fil de chargement (`Pool::doSave`).
- Lecture de samples hors sampling : **aucun coût ajouté** (un test par échantillon). Le passage en mono **allège** les voix (une lecture interpolée au lieu de deux) et double la durée du pool.
- En sampling (vue ouverte, prise en cours ou écoute) : une écriture dans le tampon, une crête pour le vumètre et une voix d'écoute par échantillon : mesuré à 0,18 % du temps réel sur PC (moins qu'une voix) ; hors de ces cas, l'entrée n'est pas lue.

### Code, tests
`SeqSamplerSampling.hpp` (tampon, seuil, pré-roll, vumètre, écoute), `Pool::doSave` / `writeMonoWav` (`SeqSamplerPool.hpp`), vue et potards dans `SeqSamplerControl.hpp` (page `PG_SAMPLING`), réglages globaux `P_SSRC`…`P_SEFIN` enregistrés dans le patch (`sampling`), écran `drawSampling`.
Tests (`testSampling`) : prise manuelle et au seuil (avec les 10 ms d'avant), arrêt à RLEN / tampon plein, rognage grossier + fin, écoute une fois / en boucle, vumètre, noms `SS_nnn`, vue SAMPLING (5 + 6, pads, LED, sortie par 5 + 6 ou un pad de page), sauvegarde (case après la dernière, première libre au bout, POOL FULL, nom suivant, normalisation, fondus, relecture identique du WAV, échec d'écriture), REC refusé pendant l'écriture, SAVE refusé sur la même zone, case cible, retrait d'une case (fichier gardé), chemins relatifs à une racine, écriture / relecture d'un fichier de pool et chargement sous une autre racine ; mixage stéréo → mono au chargement (`testPoolVoice`).

# 8. Entrées, sorties, façade

- Façade 28 HP générée par `tools/SeqSampler/make_panel.py` (`res/SeqSampler.svg/.png`, `src/SeqSamplerLayout.hpp`) : écran 120 × 70 mm en haut, rangée PLAY, BPM, VOLUME, RUN, CLOCK, RESET, RUN, MAIN L / R, puis rangée des 8 sorties A–H et des entrées IN L / R. BPM et VOLUME de la façade et ceux de la page SETUP restent liés : le dernier touché l'emporte.
- Contrôles : PLAY / STOP (bouton à LED), BPM, VOLUME ; LED d'activité MIDI GRID et KNOBS. Sans contrôleur, le module joue les patterns enregistrés.
- Entrées : CLOCK, RESET, RUN (gate), PATTERN (1 V = pattern 1 … 8 V = pattern 8), **IN L, IN R** (V3 : sampling ; IN L seule = source mono ; ±5 V = pleine échelle).
- Façade V3 : prises IN L / IN R dans un cadre gris « SAMPLING IN » sous MAIN ; LED MIDI GRID / KNOBS en haut à droite, à côté du titre ; textes hors écran agrandis (libellés 2,5 mm, légendes et sous-titre 2,2 mm), titre inchangé.
- Sorties : MAIN L, MAIN R (±5 V, saturation douce au-delà) ; **8 sorties individuelles** A–H ; CLOCK (impulsions de 5 ms au plus, cadence de la page SETUP : 1/16, 1/8, 1/4, 24 ou 48 PPQ), RESET (impulsion au PLAY), RUN (gate).
- **Sortie individuelle** : mono, après l'enveloppe d'amplitude, l'overdrive et le niveau MIX de la piste, avant le panoramique et les envois ; **branchée, la piste quitte le mix principal et les effets**.
- **MULTI** (VCV Rack seulement) : un câble polyphonique de 16 canaux, pistes A à H gauche / droite, après le niveau et le panoramique de MIX, avant VOLUME, sans la saturation du mix ni le métronome ; indépendante des sorties A–H, ne retire rien du mix.
- Pas d'autre câble polyphonique (compatibilité MetaModule).

# 9. Sauvegarde, menu

- Patch : pas, verrous, paramètres des pistes (DIR, ARP, chaîne compris), FX, tempo, chemins du pool, ports MIDI, piste / page sélectionnées.
- Menu : ports MIDI (4), Load folder, Load sample for track (case cible, sinon première libre), Clear pool, *Save the pool…*, *Load a pool…*, *Sample root folder…* (Rack ; MetaModule : `sdc:/` puis `usb:/`, affiché), *Sample recording folder…* (§ 7.1, 7.3), résolution CLOCK OUT.
- Patch (V3) : le dossier d'enregistrement ; pas la prise en cours (seuls les samples sauvés, par leur fichier). Chemins relatifs à la racine des samples quand ils sont dessous (§ 7.1).

# 10. Étapes

0. **Prototype matériel** : H4MIDI sur le MetaModule, tri par canal, LED envoyées aux deux contrôleurs, messages du LaunchControl (§ 1.3) ; écran 240 × 140 avec une forme d'onde sur le MetaModule (coût CPU).
1. **V1 lecture** : pool (chargement d'un dossier), 8 voix stéréo (pages TRIG, SRC, AMP), séquenceur à tempo interne, sorties d'horloge, verrous, pages MIX et SETUP, écran, sorties individuelles, tests et mesure CPU sur le MetaModule.
2. **V2** : FLTR, FX (delay, reverb sur les briques `src/dsp/`), *sound locks* (mode REC et LFO : faits).
3. **V3** : pool et voix en mono, entrées IN L / IN R, sampling (§ 7.3) : faits.

## 10.1 V1 (code actuel)

Fichiers : `SeqSamplerParams.hpp` (paramètres, lois, pages), `SeqSamplerSeq.hpp` (séquenceur), `SeqSamplerLfo.hpp` (LFO), `SeqSamplerPool.hpp` (pool, chargement WAV en tranches dans un fil séparé, crêtes pour l'écran), `SeqSamplerVoice.hpp` (voix), `SeqSamplerControl.hpp` (contrôleurs, LED), `SeqSampler.cpp` (module, écran, menu, sauvegarde JSON : pistes, patterns, verrous, chemins des samples). Tests hors Rack : `tests/SeqSampler_test.cpp` (426 vérifications ; mesure CPU : 8 voix mono ≈ 0,6 % du temps réel sur PC, 0,8 % en stéréo avant la V3).

Menu : charger un dossier de samples (WAV triés par nom dans les cases libres), charger un sample pour la piste choisie, vider le pool, cadence de CLOCK, effacer la piste, ports MIDI, *Resync controller LEDs*, *Select knob template*.

Protocole :
1. Rack : charger un dossier ; SAMPLES (5) → choisir un sample par piste ; PAS (1) → allumer des pas ; ▲ = PLAY.
2. Pages TRIG / SRC / AMP / MIX / SETUP (pads 1, 2, 5, 7, 8 du LaunchControl) : valeurs et dessins à l'écran.
3. Pad tenu + potard → verrou (pas orange, case pleine) ; pad tenu + ◄ = efface les verrous de la page, ► = tous les verrous du pas.
4. Gestes de GridTrig (§ 5.3) : plage (1 + pads), euclidien (2 + pad), rotation (2 + 1 / 3), Fill continu (1 + 2), Fill temporaire (2 + A–H), mode FILL (couche Fill, A–H tenus) ; effacer une piste (1 + A–H).
5. PATTERN (3) : 8 patterns, copie avec 2 tenu, effacement avec 1 tenu, 3 + pad = toutes les pistes ; 3 + 1 / 3 + 2 = sauvegarde / rappel temporaire ; CLAVIER (4) dans la gamme ; SOLO (7), MUTE (8), 7 / 8 + A–H depuis un autre mode ; sorties CLOCK / individuelles.
5b. SETUP : SCAL (nom complet en pied d'écran) ; TRIG : MUTA, TRSP ; 6 + A–H = notes aléatoires.
5c. REC (6) : frappes A–H et clavier en lecture, QUAN ON / OFF, LEN = durée d'appui, automation SRC / AMP, 1 + A–H = effacement ; pad de page maintenu + potard = toutes les pistes ; A–H + 2 = trigs effacés (A–H + 1 depuis v0.6 : retour des pas aux réglages de la piste).
5d. SAMPLING (5 + 6) : écoute de IN L / R, REC (manuel, puis au seuil), RLEN, rognage et zoom, PLAY bref / tenu, SAVE (case, piste, fichier SS_nnn dans le dossier), source MAIN pendant la lecture d'un pattern ; patch rouvert : le sample sauvé revient.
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
- Budget CPU sur le MetaModule (8 voix + filtre + 2 LFO + reverb) : option « Eco » si nécessaire.

# 12. Hors périmètre

Sorties de notes CV / pistes MIDI, banques de patterns et mode chaîne (song), polyphonie par piste, time-stretch, découpage en tranches (idée pour plus tard).
