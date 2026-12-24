# SEQSAMPLER — Guide utilisateur

**Module : SeqSampler** · 28 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · groovebox à samples, jouée sur deux contrôleurs MIDI

<p align="center"><img src="img/SeqSampler_panel.png" alt="Façade de SeqSampler dans VCV Rack" width="504"></p>

SeqSampler est une **groovebox à 8 pistes de samples** : un séquenceur de 64 pas par piste avec
*parameter locks*, un lecteur de samples par piste, deux LFO par piste, et un **sampler intégré** pour
enregistrer ses propres sons sans quitter le module. Il s'inspire du Digitakt d'Elektron : c'est une
réalisation indépendante, ni affiliée à Elektron ni approuvée par la marque.

Le module se joue **entièrement sur deux contrôleurs MIDI**, qu'il pilote lui-même (il allume chaque
LED) :

- une **grille 8 × 8** à LED bicolores (Novation Launchpad Mini, première génération), sur le canal 1 :
  les pas, les patterns, un clavier, les samples, les modes ;
- un **contrôleur de 16 potards** avec 8 pads et 4 flèches (Novation Launch Control, première
  génération, template d'usine 1), sur le canal 9 : les pages de paramètres.

L'écran du module montre ce que règlent les potards : valeurs, forme d'onde, enveloppe, LFO, niveaux.

Au programme :

- 8 pistes, **7 patterns** par piste, 64 pas, plage de lecture, vitesse et swing par piste ;
- par pas : note, vélocité, longueur, probabilité, condition, retrigs, micro-timing, mutation ;
- **verrous de paramètres** (*parameter locks*) sur les paramètres du sample, de l'enveloppe et des LFO,
  y compris le sample lui-même (*sound lock*) ;
- couche **Fill**, remplissage **euclidien**, rotation, notes aléatoires, solo et mute ;
- mode **CLAVIER** dans une gamme (27 gammes) et mode **REC** pour enregistrer en jouant ;
- un pool de **128 samples**, des **fichiers de pool**, et le **sampling** : enregistrer l'entrée ou le
  mix, rogner, écouter, ranger dans le pool et écrire le fichier WAV.

## Sommaire

1. [Façade](#1-façade)
2. [Mise en route](#2-mise-en-route)
3. [Les deux contrôleurs](#3-les-deux-contrôleurs)
4. [Pistes, patterns et pas](#4-pistes-patterns-et-pas)
5. [La grille : les modes](#5-la-grille--les-modes)
6. [Gestes avec un bouton maintenu](#6-gestes-avec-un-bouton-maintenu)
7. [Le contrôleur de potards](#7-le-contrôleur-de-potards)
8. [Les pages de paramètres](#8-les-pages-de-paramètres)
9. [L'écran](#9-lécran)
10. [Enregistrer en jouant (mode REC)](#10-enregistrer-en-jouant-mode-rec)
11. [Sampling : enregistrer un sample](#11-sampling--enregistrer-un-sample)
12. [Samples, pool et fichiers](#12-samples-pool-et-fichiers)
13. [Menu du module (clic droit)](#13-menu-du-module-clic-droit)
14. [Sorties, horloge et sauvegarde](#14-sorties-horloge-et-sauvegarde)
15. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## 1. Façade

| Élément | Rôle |
|---|---|
| **Écran** | Page affichée, valeurs des 16 potards, messages (§ 9) |
| **MIDI GRID / KNOBS** | LED d'activité : clignotent à chaque message reçu de la grille / des potards |
| **PLAY** | Lecture / arrêt (la LED est allumée pendant la lecture). PLAY repart toujours du début |
| **BPM** | Tempo, 30 à 300 BPM (lié au réglage BPM de la page SETUP : le dernier touché l'emporte) |
| **VOLUME** | Volume principal (lié au réglage MAIN de la page SETUP) |
| **RUN** (entrée) | Gate : niveau haut = lecture, niveau bas = arrêt |
| **CLOCK / RESET / RUN** (sorties) | Horloge (cadence au menu), impulsion au départ de la lecture, gate de lecture (§ 14) |
| **MAIN L / R** | Mix stéréo (±5 V, saturation douce au-delà) |
| **A à H** | Une sortie mono par piste. **Une sortie branchée retire sa piste du mix principal** |
| **SAMPLING IN L / R** | Entrées du sampler (IN L seule = source mono ; ±5 V = pleine échelle) |

Sans contrôleur, le module joue les patterns enregistrés dans le patch (PLAY, RUN, BPM, VOLUME).

## 2. Mise en route

1. **Branchez les deux contrôleurs** en USB, puis ajoutez SeqSampler. Le module choisit tout seul le
   premier périphérique dont le nom contient « Launchpad » pour la grille et « Launch Control » pour les
   potards, en entrée et en sortie. Sinon, choisissez-les dans le menu du module (§ 13).
2. Si les potards ne réagissent pas, choisissez *Select knob template: factory 1 (SysEx)* dans le menu :
   le contrôleur de potards passe sur le template qui envoie sur le canal 9.
3. **Chargez des samples** : menu *Load a folder of samples…*, choisissez un dossier de fichiers WAV.
   Ils remplissent les cases du pool dans l'ordre alphabétique.
4. Appuyez sur le bouton **5** de la grille (mode SAMPLES) : les cases chargées s'allument. Appuyez sur
   une case : elle devient le sample de la piste sélectionnée (A) et on l'entend.
5. Appuyez sur le bouton **1** (mode PAS) et sur quelques pads : ce sont les pas de la piste A.
6. Lancez la lecture : flèche **▲** du contrôleur de potards, bouton PLAY ou entrée RUN.
7. Passez à la piste B avec **B** (à droite de la grille) ou **►**, choisissez-lui un sample, etc.
8. Tournez les potards : page **SRC** (pad 2) pour accorder ou raccourcir le sample, **AMP** (pad 4)
   pour l'enveloppe et le volume.

## 3. Les deux contrôleurs

<p align="center"><img src="img/SeqSampler_fr_controllers.svg" alt="La grille et le contrôleur de potards" width="640"></p>

Le module trie les messages **par canal MIDI**, quel que soit le port d'arrivée : canal 1 = grille,
canal 9 = potards. On peut donc brancher chaque contrôleur sur son port, ou les deux sur une même
interface MIDI qui les fusionne.

**La grille** a 64 pads carrés, 8 boutons ronds au-dessus (**1 à 8**) et 8 à droite (**A à H**) :

- les boutons **1 à 8** choisissent le **mode** de la grille par un appui bref, et servent de
  modificateurs quand on les maintient (§ 6) ;
- les boutons **A à H** sont les 8 pistes ;
- les **pads** montrent ce que le mode demande : les pas de la piste, les patterns, un clavier…

**Le contrôleur de potards** a 16 potards, 8 pads et 4 flèches :

- les **8 pads** choisissent la **page** de paramètres ;
- les **16 potards** règlent les paramètres de cette page (rangée haute = 1 à 8, rangée basse = 9 à 16) ;
- **▲** lance ou arrête la lecture, **▼** est un embrayage, **◄ ►** changent de piste (§ 7).

Les LED sont envoyées par le module à chaque changement, plus un rafraîchissement lent en continu. Si un
contrôleur a été débranché, *Resync controller LEDs* les renvoie toutes.

## 4. Pistes, patterns et pas

- **8 pistes** A à H. Chaque piste joue un sample du pool, avec ses propres réglages (sample, enveloppe,
  LFO, volume, panoramique). Une piste est **monophonique** : un nouveau déclenchement coupe le son
  précédent (fondu très court).
- **7 patterns** par piste. Chaque piste choisit son pattern indépendamment ; un changement de pattern
  attend la fin de la boucle (immédiat à l'arrêt).
- **64 pas** par pattern, joués entre un **pas de début** et un **pas de fin** (par défaut 1 à 16). Le pas
  vaut une double croche au tempo ×1.
- Un pas a un **état** : éteint, **PAS** (joue toujours), **FILL** (joue seulement en Fill),
  **SANS FILL** (se tait en Fill). Un pas est dit actif s'il joue hors Fill.
- Chaque pas a ses **valeurs** (note, vélocité, longueur, probabilité, condition, retrigs, micro-timing,
  mutation : page TRIG, § 8.1) et ses **verrous** : des valeurs de paramètres de la piste propres à ce pas
  (§ 7.2).
- Les notes comptent en **degrés de la gamme** choisie (page SETUP) : changer de gamme réharmonise les
  mélodies. Le degré 0 est la hauteur d'origine du sample. En gamme Chromatic, un degré = un demi-ton.

## 5. La grille : les modes

<p align="center"><img src="img/SeqSampler_fr_modes.svg" alt="Les 8 modes de la grille" width="760"></p>

Un **appui bref** (moins de 0,4 s, sans autre bouton) sur un bouton 1 à 8 choisit le mode, au
relâchement. Un appui bref sur le mode en cours ramène en mode PAS (sauf SAMPLES : il passe aux cases
65–128). Le bouton du mode en cours est orange (REC : rouge), les autres vert faible ; un bouton maintenu
est orange.

### 5.1 PAS (bouton 1)

<p align="center"><img src="img/SeqSampler_fr_view_steps.svg" alt="Mode PAS : couleurs des pas et des pistes" width="700"></p>

Les 64 pads sont les 64 pas de la piste sélectionnée, de gauche à droite puis de haut en bas.

- **Appui sur un pas éteint** : il s'allume (avec les valeurs TRIG par défaut de la piste, § 8.1) ; un
  pas FILL devient PAS.
- **Appui sur un pas allumé** : il s'éteint au relâchement, sauf si un potard a été tourné pendant
  l'appui (on posait un verrou).
- **Pad maintenu + potard** : verrou de paramètre sur ce pas (§ 7.2). On peut tenir plusieurs pads.
- **A–H** : sélection de la piste.

### 5.2 FILL (bouton 2)

<p align="center"><img src="img/SeqSampler_fr_view_fill.svg" alt="Mode FILL" width="700"></p>

La grille montre la **couche Fill** : vert = PAS (joue toujours), orange = FILL (seulement en Fill),
rouge faible = SANS FILL (se tait en Fill).

- **Appui sur un pas qui ne joue pas en Fill** : il y jouera, dès l'appui (un pas éteint devient FILL,
  un pas SANS FILL redevient PAS).
- **Appui sur un pas qui joue en Fill** : il n'y jouera plus, au relâchement (un pas PAS devient SANS
  FILL, un pas FILL s'éteint).
- Pad maintenu + potard : verrous, comme en mode PAS (un pas éteint devient FILL).

Le Fill est en marche pour une piste quand :

- son bouton **A–H est maintenu** en mode FILL (le temps de l'appui ; un appui bref la sélectionne aussi) ;
- le **Fill temporaire** 2 + A–H est tenu (§ 6) ;
- le **Fill continu** 1 + 2 est en marche (toutes les pistes).

Le bouton 2 clignote en orange tant qu'une piste est en Fill. Le Fill est regardé au moment où le pas
joue.

### 5.3 PATTERN (bouton 3)

<p align="center"><img src="img/SeqSampler_fr_view_pattern.svg" alt="Mode PATTERN" width="700"></p>

Chaque **ligne est une piste** (A en haut), les **colonnes 1 à 7 sont ses patterns**.

- **Appui sur un pad** : la piste de cette ligne passera à ce pattern à la fin de sa boucle (tout de suite
  à l'arrêt). Le pattern demandé clignote en orange.
- **Copie** : maintenez un pad de la **colonne 8**, appuyez sur le pattern source (il clignote en rouge),
  puis sur le pattern destination, d'une piste ou d'une autre. Pas, verrous et plage sont copiés, pas les
  réglages de la piste. On peut enchaîner plusieurs copies sans lâcher la colonne 8.
- Depuis n'importe quel mode, **3 maintenu** affiche cette vue ; **3 + un pad de la colonne c** fait
  passer **les 8 pistes** au pattern c (§ 6).

### 5.4 CLAVIER (bouton 4)

<p align="center"><img src="img/SeqSampler_fr_view_keys.svg" alt="Mode CLAVIER en gamme Major" width="700"></p>

La grille devient un clavier qui joue la piste sélectionnée, **uniquement dans les notes de la gamme** :
chaque pad vers la droite monte d'un degré, chaque ligne vers le haut d'environ une quarte (5 demi-tons
en Chromatic, 3 degrés pour une gamme de 7 notes, 2 ou 3 pour 5 ou 6 notes). Le pad en bas à gauche est
une octave sous la hauteur du sample.

- Le ou les pads **orange plein** jouent la hauteur d'origine du sample (TRSP comprise) ; les autres
  toniques sont orange faible.
- La vélocité est celle par défaut de la piste (page TRIG). Avec HOLD = NOTE (page AMP), le son dure
  tant que le pad est appuyé.
- Rien n'est enregistré : pour enregistrer en jouant, voir le mode REC (§ 10).

### 5.5 SAMPLES (bouton 5)

<p align="center"><img src="img/SeqSampler_fr_view_samples.svg" alt="Mode SAMPLES" width="700"></p>

La grille montre les **cases du pool** : 1 à 64, puis 65 à 128 après un nouvel appui sur 5 (le bouton 5
passe au rouge).

- **Appui sur une case chargée** : elle devient le sample de la piste sélectionnée (réglage SMPL) et on
  l'entend.
- **Appui sur une case vide** : elle devient la **case cible** (elle clignote en orange) : le prochain
  sample chargé par *Load a sample for track…* ou rangé par SAVE (§ 11) ira dans cette case. Nouvel appui
  = cible annulée.
- **1 maintenu + case** : **retire le sample du pool**. Le fichier reste sur le disque ; les autres cases
  ne bougent pas ; les pistes qui l'utilisaient deviennent muettes.
- **5 maintenu + 6** : vue SAMPLING (§ 11).

### 5.6 REC (bouton 6)

<p align="center"><img src="img/SeqSampler_fr_view_rec.svg" alt="Mode REC" width="700"></p>

Le mode REC enregistre ce qu'on joue pendant la lecture : la grille est le clavier de la piste
sélectionnée, **A–H sont des pads de batterie** (chacun joue et enregistre sa propre piste). Détails au
§ 10.

### 5.7 SOLO et MUTE (boutons 7 et 8)

La grille montre les pas, comme en mode PAS. Les boutons A–H mettent les pistes en **solo** (mode 7) ou
en **mute** (mode 8) : appuyez sur une ou plusieurs pistes ensemble, le changement se fait au relâchement
de la dernière. Depuis un autre mode, **7 / 8 maintenu + A–H** fait la même chose sans changer de mode.

| Vue | A–H |
|---|---|
| SOLO | vert = en solo, rouge faible = mutée, orange = appuyée ou marquée |
| MUTE | rouge = mutée, vert faible = en solo, orange = appuyée ou marquée |
| autres modes | vert = sélectionnée, rouge (faible si non sélectionnée) = mutée, vert faible = solo, orange bref = la piste joue, orange clignotant = Fill |

## 6. Gestes avec un bouton maintenu

On **maintient** un bouton (marque blanche, 1) **puis** on appuie sur un autre (marque bleue, 2). Un
bouton qui a servi de modificateur ne change pas de mode au relâchement.

<p align="center"><img src="img/SeqSampler_fr_gestures_held.svg" alt="Gestes : boutons 1, 2, 3 maintenus" width="760"></p>

<p align="center"><img src="img/SeqSampler_fr_gestures_held2.svg" alt="Gestes : boutons 3, 5, 6, 7, 8 maintenus" width="760"></p>

| Geste | Action |
|---|---|
| **1 + 1er pad** | pas de début du pattern joué (le pas de fin suit s'il était avant) |
| **1 + pads suivants** | pas de fin, compté par rapport au premier pad |
| **1 + A–H** | **efface la piste** : 7 patterns, réglages de la piste, mute et solo |
| **A–H + 1** | **efface les trigs** du pattern joué de cette piste (pas, valeurs, verrous) ; plage et réglages gardés |
| **1 + 2** | **Fill continu** marche / arrêt, toutes les pistes |
| **2 + pad n** | **euclidien** : n pas répartis régulièrement sur la plage, à partir du pas de début (en mode FILL : dans la couche Fill) |
| **2 + 1 / 2 + 3** | **rotation** d'un pas vers la gauche / la droite, avec valeurs et verrous |
| **2 + A–H** | **Fill temporaire** de ces pistes, jusqu'au relâchement de 2 |
| **3 + pad de la colonne c** | **les 8 pistes** passent au pattern c (fin de boucle) |
| **3 + 1** | **sauvegarde temporaire** des 8 pistes (pattern joué, réglages des pistes) |
| **3 + 2** | **rappel** de la sauvegarde temporaire (« NOTHING SAVED » s'il n'y en a pas) |
| **5 + 6** | vue **SAMPLING** (entrer / sortir) |
| **1 + case** (mode SAMPLES) | retire le sample du pool |
| **6 + A–H** | **notes aléatoires** dans la gamme sur les pas allumés de ces pistes (à une octave au plus) |
| **7 / 8 + A–H** | pistes marquées, **solo / mute** basculé au relâchement de 7 / 8 |

L'ordre compte : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche ; **3 puis 2** = rappel,
**2 puis 3** = rotation à droite ; **1 puis A–H** efface toute la piste, **A–H puis 1** seulement ses
trigs. La sauvegarde temporaire n'est pas enregistrée dans le patch : elle sert à essayer des changements
et à revenir en arrière (comme le *temp save* du Digitakt, pour toutes les pistes).

## 7. Le contrôleur de potards

<p align="center"><img src="img/SeqSampler_fr_launchcontrol.svg" alt="Le contrôleur de potards et ses LED" width="760"></p>

- **Pads 1 à 8** : la page affichée (TRIG, SRC, FLTR, AMP, LFO, FX, MIX, SETUP). FLTR et FX ne sont
  pas encore réalisées : leur pad reste éteint (message « NOT YET »).
- **▲** : lecture / arrêt (vert pendant la lecture).
- **▼ maintenu** : embrayage (§ 7.1).
- **◄ ►** : piste précédente / suivante ; avec un pad de pas maintenu, effacement des verrous (§ 7.2).

### 7.1 Des potards sans saut de valeur

Les potards servent à toutes les pages et à toutes les pistes : leur position ne correspond donc pas à la
valeur affichée. SeqSampler ne fait **jamais sauter** une valeur : seul le mouvement compte, et la valeur
rejoint la position du potard au fil du mouvement. En tournant vers le haut, ce qui reste à la valeur
jusqu'à son maximum est réparti sur la course qui reste au potard : la valeur arrive à son maximum en même
temps que le potard arrive en butée. À partir de là, potard et valeur sont alignés jusqu'au prochain
changement de page.

**Embrayage** : tant que **▼** est maintenu, les potards ne changent rien. Pratique pour remettre un potard
au milieu de sa course avant un réglage fin.

### 7.2 Verrous, et réglage de toutes les pistes

<p align="center"><img src="img/SeqSampler_fr_knob_gestures.svg" alt="Gestes entre la grille et le contrôleur de potards" width="760"></p>

- **Pad de pas maintenu + potard** : un **verrou** (*parameter lock*). Le paramètre prend, pour ce pas
  seulement, une autre valeur que celle de la piste. Plusieurs pads tenus : chacun reçoit la même
  variation à partir de sa propre valeur. Un pas éteint qu'on tient en tournant un potard s'allume.
- Le pas verrouillé s'allume en **orange** sur la grille ; à l'écran, la case du paramètre est **pleine
  orange**. Les pads de page qui contiennent un verrou de ce pas s'allument en rouge faible.
- Paramètres verrouillables : pages **SRC** (y compris **SMPL** : un autre sample sur ce pas), **AMP** et
  **LFO**. Les paramètres de la page TRIG appartiennent au pas lui-même (pad tenu = valeur du pas).
- **Pad de pas maintenu + ◄** : efface les verrous de la page affichée pour ce pas ; **+ ►** : tous les
  verrous du pas.
- **Pad de page maintenu + potard** : **toutes les pistes**. La même variation est appliquée aux 8 pistes,
  chacune à partir de sa propre valeur (l'écran affiche « ALL » en rouge). Sur la page MIX, un potard agit
  sur sa colonne de toutes les pistes. Les réglages globaux (SETUP) ne sont pas concernés.

## 8. Les pages de paramètres

Sans pad de grille tenu, les potards règlent la **piste sélectionnée** ; avec un pad de pas tenu, ils
règlent **ce pas** (valeurs TRIG ou verrous). Les noms tiennent en 4 caractères à l'écran ; le nom complet
du dernier potard tourné s'affiche en pied d'écran.

### 8.1 TRIG (pad 1) : le pas et la piste

<p align="center"><img src="img/SeqSampler_screen_trig.svg" alt="Écran de la page TRIG" width="480"></p>

La zone graphique montre les 64 pas comme sur la grille (pas verrouillés en orange, début et fin
soulignés), le pattern joué, la plage, le pattern demandé (« NEXT 2 ») et le pas tenu (« STEP 5 »).

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **NOTE** | note du pas, ±24 degrés de la gamme (affichée en demi-tons) |
| 2 | **VEL** | vélocité (100 = gain 1) |
| 3 | **LEN** | longueur de note : 1/8 à 64 pas, INF |
| 4 | **PROB** | probabilité de jouer, 0 à 100 % |
| 5 | **COND** | condition : `---` (toujours), puis a:b = joue la a-ième boucle sur b (1:2, 2:2, 1:3…4:4) |
| 6 | **RTRG** | retrigs : 1 à 8 déclenchements dans le pas |
| 7 | **MICR** | micro-timing : −23 à +23 quarante-huitièmes de pas |
| 8 | **MUTA** | mutation : à chaque passage, avec cette probabilité, la note est remplacée par un degré voisin (jusqu'à une octave à 100 %) ; la note écrite ne change pas |
| 9 | **SPD** | vitesse de la piste : /8, /4, /3, /2, 2/3, 3/4, x1, 4/3, 3/2, x2, x3, x4 |
| 10 | **SWNG** | swing de la piste, 50 à 75 % (un pas sur deux retardé) |
| 11 | **STRT** | pas de début du pattern joué |
| 12 | **END** | pas de fin du pattern joué |
| 13 | **TRSP** | transposition de la piste, ±24 degrés (aussi pour le clavier) |

Sans pad tenu, la rangée haute règle les **valeurs par défaut** que prennent les pas qu'on allume
ensuite. **LEN** : durée pendant laquelle le son reste au maximum quand HOLD = NOTE (page AMP), divisée
par le nombre de retrigs, puis vient le déclin DEC. Avec DEC = INF (défaut), le son va jusqu'au bout du
sample : LEN n'agit que si DEC est plus court.

### 8.2 SRC (pad 2) : le sample

<p align="center"><img src="img/SeqSampler_screen_src.svg" alt="Écran de la page SRC, pas 5 tenu, trois verrous" width="480"></p>

La zone graphique montre la forme d'onde du sample, la zone jouée (bords verts, le reste assombri), le
début de boucle (orange, en mode LOOP / PING) et la tête de lecture (rouge). Sur l'exemple, le pas 5 est
tenu et a trois verrous (cases pleines).

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **TUNE** | accord, ±24 demi-tons |
| 2 | **FINE** | accord fin, ±50 cents |
| 3 | **PLAY** | lecture : FWD (avant), REV (arrière), LOOP (boucle), PING (boucle aller-retour) |
| 4 | **STRT** | début, en 128es du sample |
| 5 | **LEN** | longueur, en 128es de ce qui reste après le début |
| 6 | **LOOP** | début de la boucle, en 128es de la zone jouée |
| 7 | **BITS** | réduction de résolution : OFF, puis 15 à 1 bits |
| 8 | **SRR** | réduction de fréquence d'échantillonnage : OFF, puis 1 à 127 |
| 9 | **SMPL** | sample de la piste : numéro de case du pool (`---` = aucun) |
| 10 | **LEV** | niveau du sample (100 = gain 1) |

### 8.3 AMP (pad 4) : l'enveloppe et le volume

<p align="center"><img src="img/SeqSampler_screen_amp.svg" alt="Écran de la page AMP" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **ATK** | attaque : 0, puis 2 ms à 10 s |
| 2 | **HOLD** | maintien : NOTE (= longueur LEN du pas, défaut), ou 2 ms à 10 s |
| 3 | **DEC** | déclin : 2 ms à 10 s, INF (le son continue) |
| 4 | **OVER** | overdrive (saturation douce, compensée) |
| 5 | **PAN** | panoramique : L64 … C … R63 |
| 6 | **VOL** | volume de la piste (100 = gain 1) |

Chaque segment du dessin a sa propre largeur : changer HOLD ne change pas l'aspect du déclin. Un trait bleu
sous une case (ici PAN) montre qu'un LFO module ce paramètre, et jusqu'où.

### 8.4 LFO (pad 5) : deux LFO par piste

<p align="center"><img src="img/SeqSampler_screen_lfo.svg" alt="Écran de la page LFO" width="480"></p>

LFO 1 sur la rangée haute, LFO 2 sur la rangée basse. La zone graphique montre un cycle de chaque LFO
(amplitude = profondeur), sa valeur actuelle (point rouge), sa destination et sa vitesse.

| Potard | Nom | Rôle |
|---|---|---|
| 1 / 9 | **SPD** | vitesse : 0,01 à 10 Hz (SYNC = FREE), ou durée d'un cycle au tempo (SYNC = BPM) : 1 à 512 pas, affichée en pas (`1` à `12`), puis en mesures de 16 pas (`1B`, `1.5B`… `32B`) |
| 2 / 10 | **WAVE** | SIN (sinus), TRI (triangle), RND (paliers aléatoires), SRND (aléatoire lissé) |
| 3 / 11 | **DEST** | destination : `---`, TUNE, FINE, STRT, LEN, LOOP, BITS, SRR, LEV, OVER, PAN, VOL, puis la vitesse ou la profondeur de l'autre LFO de la piste : L2SP, L2DP pour LFO 1, L1SP, L1DP pour LFO 2 |
| 4 / 12 | **DEPT** | profondeur, −64 à +63 (négatif = inversé ; ±64 = toute la plage du paramètre) |
| 5 / 13 | **MODE** | FREE (tourne sans arrêt, recalé au PLAY), TRIG (repart à chaque déclenchement), ONE (un seul cycle par déclenchement), HOLD (valeur prise au déclenchement et tenue) |
| 6 / 14 | **FADE** | fondu d'entrée de la modulation après chaque déclenchement : 0, puis 2 ms à 10 s |
| 7 / 15 | **PHAS** | phase de départ, 0 à 360° |
| 8 / 16 | **SYNC** | FREE (Hz) ou BPM (calé sur le tempo) |

TUNE, FINE, BITS, SRR, LEV, OVER, PAN et VOL suivent le LFO pendant le son ; STRT, LEN et LOOP prennent la
valeur du LFO au moment du déclenchement. Deux LFO sur la même destination s'additionnent. Les 16 réglages
LFO sont verrouillables par pas.

Un LFO peut aussi moduler la vitesse (SP) ou la profondeur (DP) de l'autre LFO : LFO 1 sur L2SP fait
accélérer et ralentir LFO 2 ; LFO 1 sur L2DP fait apparaître et disparaître la modulation de LFO 2, même
réglé à DEPT 0. La vitesse modulée varie sans palier (en mode BPM, elle passe d'une durée de cycle à la
suivante). Les deux LFO peuvent se moduler l'un l'autre.

### 8.5 MIX (pad 7) : niveaux et panoramiques

<p align="center"><img src="img/SeqSampler_screen_mix.svg" alt="Écran de la page MIX" width="480"></p>

Ici chaque potard règle **une piste** : rangée haute = niveau de mix des pistes A à H, rangée basse = leur
panoramique (le même que PAN de la page AMP). L'écran montre un vumètre par piste, le niveau de mix (trait
orange), les pistes mutées (lettre rouge) et celles dont la sortie individuelle est branchée (« o » :
elles ne passent plus par MAIN).

### 8.6 SETUP (pad 8) : réglages généraux

<p align="center"><img src="img/SeqSampler_screen_setup.svg" alt="Écran de la page SETUP" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **BPM** | tempo, 30 à 300 |
| 2 | **MAIN** | volume principal |
| 3 | **CLK** | cadence de la sortie CLOCK : 1/16, 1/8, 1/4, 24pq, 48pq |
| 4 | **SCAL** | gamme (27 gammes, nom complet en pied d'écran) |
| 5 | **QUAN** | quantification du mode REC : ON (défaut) / OFF |
| 6 | **CLIK** | niveau du métronome (mode REC et prises du sampler), OFF par défaut |

Gammes : Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog,
Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor.
La zone graphique montre l'occupation du pool (nombre de samples, mémoire utilisée sur 64 Mo) et le nombre
d'images par seconde de l'écran.

## 9. L'écran

<p align="center"><img src="img/SeqSampler_fr_screen_zones.svg" alt="Les quatre zones de l'écran" width="760"></p>

- **En-tête** : piste et pattern (`A1` = piste A, pattern 1), page, état en rouge (« REC », « REC Q »,
  « ALL »), pas tenu (« STEP 5 », « STEP 5+ » pour plusieurs), tempo, lecture (triangle vert) ou arrêt.
- **Zone graphique** : selon la page (§ 8) ou la vue SAMPLING (§ 11).
- **16 cases**, disposées comme les potards, séparées en quatre groupes de quatre : nom en gris, valeur en
  orange. Case pleine orange = verrou du pas tenu ; contour orange = dernier potard tourné.
- **Pied** : numéro et nom du sample de la piste, mode de la grille (ou FILL en rouge) ; messages
  (« LOCKS CLEARED », « LOADING SLOT 012 (5 MORE) », « BAD FILE: … », « POOL FULL »), nom complet de la
  gamme ; nom complet et valeur du dernier potard tourné.

## 10. Enregistrer en jouant (mode REC)

1. Appui bref sur **6** : mode REC. Le bouton 6 est rouge et clignote pendant la lecture ; l'écran affiche
   « REC » (« REC Q » si QUAN = ON).
2. Séquence arrêtée, on peut s'entraîner : les pads jouent sans rien écrire. L'enregistrement commence au
   lancement de la lecture.
3. **Jouez** : la grille est le clavier de la piste sélectionnée (◄ ► pour changer de piste), **A–H** des
   pads de batterie qui jouent chacun leur piste à sa note TRIG par défaut.
4. Chaque frappe est écrite sur le **pas le plus proche** de la tête de lecture de la piste. QUAN = ON :
   exactement sur le pas ; QUAN = OFF : l'écart est gardé dans le micro-timing (MICR). La durée d'appui
   donne la longueur LEN.
5. **Automation** : en lecture, tourner un potard des pages SRC ou AMP pose des verrous sur les pas
   allumés que traverse la tête de lecture, tant qu'il tourne.
6. **Effacer en jouant** : 1 maintenu + A–H efface le pas de cette piste au passage de la tête de lecture,
   tant que A–H est tenu.
7. **Métronome** : réglez CLIK (page SETUP) ; il sonne sur chaque temps pendant la lecture en mode REC
   (aigu sur le premier temps de 4), dans MAIN seulement.

## 11. Sampling : enregistrer un sample

**5 maintenu + 6** ouvre la vue SAMPLING ; le même geste, ou un appui bref sur un bouton de mode, la
referme. La prise en cours est gardée en sortant : on peut aller écouter le pattern et revenir. Le
sampling marche séquence arrêtée ou en lecture (pour enregistrer le mix ou caler une prise sur le tempo).

<p align="center"><img src="img/SeqSampler_fr_view_sampling.svg" alt="La grille en vue SAMPLING" width="700"></p>

Dans la vue SAMPLING, les **16 potards règlent le sampling** quelle que soit la page, les pads de page
sont éteints (un appui sur l'un d'eux quitte la vue et affiche la page), **▲** lance toujours la lecture et
**◄ ►** choisissent la piste qui recevra le sample.

### 11.1 Les potards

<p align="center"><img src="img/SeqSampler_screen_sampling.svg" alt="Écran de la vue SAMPLING" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **SRC** | source : L+R (moyenne des deux entrées ; IN L seule si IN R n'est pas branchée), L, R, MAIN (le mix du module, avant VOLUME : *resampling*) |
| 2 | **GAIN** | gain d'entrée, −24 à +24 dB |
| 3 | **THR** | seuil de départ : OFF, ou −60 à 0 dB |
| 4 | **MON** | niveau d'écoute de l'entrée dans MAIN (0 = coupé ; coupé d'office en source MAIN) |
| 5 | **RLEN** | durée de la prise : FREE (arrêt à la main), ou 1, 2, 4, 8, 16, 32, 64 pas au tempo |
| 6 | **NORM** | normalisation à −0,5 dB au moment de SAVE : OFF / ON |
| 7 | **CLIK** | niveau du métronome pendant la prise (le même réglage que sur la page SETUP) |
| 9 | **STRT** | début de la zone gardée, en 128es de la prise |
| 10 | **SFIN** | début, réglage fin (l'écran zoome sur le repère) |
| 11 | **END** | fin de la zone gardée |
| 12 | **EFIN** | fin, réglage fin (zoom) |

### 11.2 Une prise, pas à pas

1. **Écouter** : l'entrée passe dans MAIN au niveau MON. Le **vumètre** est sur la ligne 8 de la grille
   (−48 à 0 dB, le dernier pad reste rouge 1 s après un écrêtage) et en haut de l'écran, avec le seuil THR
   en trait rouge. Réglez GAIN pour que le son monte franchement sans allumer le rouge.
2. **REC** (pad 1) : avec THR = OFF, la prise commence tout de suite. Avec un seuil, REC **arme** la prise
   (pad 1 clignotant, « ARMED -30dB ») : elle commence quand l'entrée dépasse le seuil, avec les 10 ms
   précédentes pour ne pas couper l'attaque. REC pendant l'armement désarme.
3. **Arrêt** : REC à nouveau, ou automatiquement au bout de RLEN, ou au bout de 30 s (à 48 kHz ; 15 s à
   96 kHz). Pendant la prise, la forme d'onde se remplit en rouge.
4. **Rogner** : STRT / END (grossier) et SFIN / EFIN (fin). Hors de la zone, la forme d'onde est assombrie
   à l'écran et vert faible sur la grille. Quand on tourne SFIN ou EFIN, l'écran **zoome** autour du repère
   (« ZOOM ») pendant 1,5 s.
5. **Écouter le résultat** : **PLAY** (pad 2) joue la zone une fois (nouvel appui = arrêt) ; **PLAY tenu**
   plus de 0,4 s la joue en boucle jusqu'au relâchement. La tête d'écoute est rouge à l'écran et sur la
   grille.
6. **SAVE** (pad 8) : la zone devient un sample (fondus de 2 ms aux bords, normalisation si NORM = ON) :
   - rangé dans la **case cible** si une case vide a été choisie en mode SAMPLES, sinon dans la case qui
     suit le dernier sample du pool (première case libre si c'est la 128 ; « POOL FULL » s'il n'y en a
     plus). Le pied d'écran l'annonce : « SAVE: SLOT 024, TRACK C » ;
   - donné à la **piste sélectionnée**, qui peut le jouer tout de suite ;
   - **écrit en WAV** (mono, 16 bits) dans le dossier d'enregistrement (§ 12.6), sous le nom `SS_001.wav`,
     `SS_002.wav`… ; message « SAVED 024 SS_007 ».
7. **CLEAR** (pad 6) abandonne la prise. REC sur une prise existante en commence une nouvelle.

La prise reste affichée après SAVE : on peut en tirer un deuxième morceau en changeant la zone. La même
zone de la même prise n'est pas sauvée deux fois : SAVE s'éteint et un nouvel appui affiche « ALREADY
SAVED (024) ». Pendant l'écriture, SAVE clignote et l'en-tête montre l'étape (« SAVE WRITE 40% ») ; REC et
CLEAR peuvent être refusés un instant au tout début (« SAVING... »). Si le fichier ne peut pas être écrit
(« WRITE FAILED (SLOT 024) »), le sample reste jouable mais ne sera pas retrouvé à la réouverture du patch.

### 11.3 Métronome

Avec **CLIK** au-dessus de OFF, un clic court sonne sur chaque temps pendant une prise armée ou en cours
(et en mode REC pendant la lecture). Il est ajouté à MAIN **après** l'entrée du sampler : il n'est jamais
enregistré, même en source MAIN. Séquence en lecture, il suit ses temps ; séquence arrêtée, il compte
depuis le début de la prise, au tempo BPM.

## 12. Samples, pool et fichiers

### 12.1 Le pool

Le **pool** est la réserve de samples du module : **128 cases** numérotées, partagées par les 8 pistes.
Une piste joue la case donnée par son réglage **SMPL** (page SRC) ; un verrou de SMPL fait jouer une autre
case sur un pas.

- Formats lus : WAV 16 ou 24 bits entiers, 32 bits flottants, mono ou stéréo (un fichier stéréo est mixé en
  mono), toute fréquence d'échantillonnage.
- Mémoire : **64 Mo** pour tout le pool, soit environ 11 min 40 s de son à 48 kHz. Au-delà, « POOL FULL »
  et les fichiers suivants ne sont pas chargés.
- Les fichiers se chargent en arrière-plan ; une piste dont le sample n'est pas encore là reste muette.
- Le pool n'est **pas** un dossier : chaque case retient le chemin de son propre fichier, et les cases
  peuvent venir de dossiers différents.

### 12.2 Remplir le pool

- *Load a folder of samples…* : les WAV du dossier, par ordre alphabétique, dans les cases libres.
- *Load a sample for track X…* : un fichier, dans la case cible s'il y en a une, sinon dans la première case
  libre ; il devient le sample de la piste sélectionnée.
- SAVE dans la vue SAMPLING (§ 11).
- *Load a pool…* (§ 12.4).

### 12.3 Ranger : case cible, retrait, vidage

- **Case cible** : en mode SAMPLES, appui sur une case vide (elle clignote en orange). Le prochain sample
  chargé pour une piste ou rangé par SAVE y va. C'est ainsi qu'on **remplit un trou** laissé par un retrait.
- **Retirer** un sample : mode SAMPLES, **1 maintenu + case**. Le fichier reste sur le disque, les autres
  cases ne bougent pas.
- **Vider** le pool : *Clear the sample pool*.

### 12.4 Fichiers de pool (.sspool)

Un **fichier de pool** est la liste des cases et de leurs fichiers. Il permet de garder des jeux de
samples (un kit de batterie, les sons d'un morceau) et de les rappeler dans un autre patch.

- *Save the pool…* : écrit le fichier (extension `.sspool` ajoutée si besoin). Rangez-les où vous voulez,
  par exemple dans un dossier `Pools` à côté de vos samples.
- *Load a pool (replaces the pool)…* : vide le pool, puis remet **chaque sample dans sa case d'origine** :
  les pistes, qui désignent des numéros de case, retrouvent leurs sons.

Le patch n'a pas besoin du fichier de pool : il enregistre lui-même le chemin de chaque case. Le fichier de
pool sert seulement à transporter un jeu de samples d'un patch à l'autre.

### 12.5 Racine des samples : des chemins qui voyagent

Par défaut, le patch retient le **chemin complet** de chaque fichier (`D:\Samples\Kicks\k1.wav`). Si les
samples changent de place, ou si le patch est ouvert sur une autre machine, les cases restent vides
(« BAD FILE »).

La **racine des samples** règle ce problème : un fichier situé sous la racine est retenu par son chemin
**relatif à la racine** (`Samples/Kicks/k1.wav`), et retrouvé sous la racine de la machine qui ouvre le
patch. Elle se règle par le menu *Sample root folder (SD card or its copy)…*. C'est un réglage de
l'ordinateur, pas du patch (fichier `SeqSampler.json` du dossier utilisateur de Rack) ; *No sample root*
revient aux chemins complets.

Règles à suivre :

- Choisissez comme racine le **dossier de plus haut niveau** de votre organisation (la racine d'une carte
  SD ou d'une clé USB, par exemple `D:\`), **pas un sous-dossier** comme `D:\Samples` : les chemins relatifs
  commencent à la racine, ils doivent être les mêmes partout.
- Si vous travaillez sur une **copie** de la carte sur l'ordinateur, gardez exactement la même
  organisation de dossiers et choisissez la copie comme racine.
- Les fichiers hors de la racine sont retenus en chemin complet : ils ne voyageront pas.
- Après avoir réglé la racine, **réenregistrez** les patchs et les fichiers de pool faits avant : c'est
  à l'enregistrement que les chemins deviennent relatifs.

Le menu affiche la racine en cours (« none: full paths » sans racine). La marche à suivre complète, de
la carte SD au patch, est dans l'[annexe](#annexe--4ms-metamodule).

### 12.6 Dossier d'enregistrement des prises

Les prises sauvées par SAVE sont écrites dans le **dossier d'enregistrement** :

- celui choisi par *Sample recording folder…* (enregistré dans le patch) ;
- sinon le dossier du dernier chargement (*Record next to the loaded samples* revient à ce choix) ;
- sinon `SeqSampler` dans le dossier utilisateur de Rack.

Le menu affiche le dossier en cours. Placez-le **sous la racine des samples** (par exemple
`D:\Samples\SeqSampler`) pour que les prises voyagent avec le patch. Les noms `SS_nnn.wav` continuent la
numérotation du dossier (plus grand numéro + 1).

## 13. Menu du module (clic droit)

| Option | Rôle |
|---|---|
| *Load a folder of samples…* | charge les WAV d'un dossier dans les cases libres (§ 12.2) |
| *Load a sample for track X…* | charge un fichier pour la piste sélectionnée, dans la case cible ou la première case libre |
| *Clear the sample pool* | vide le pool (les fichiers restent sur le disque) |
| *Save the pool…* | écrit un fichier de pool `.sspool` (§ 12.4) |
| *Load a pool (replaces the pool)…* | remplace le pool par celui du fichier, chaque sample dans sa case |
| *Sample root folder (SD card or its copy)…* | choisit la racine des samples (§ 12.5) ; la ligne suivante l'affiche |
| *No sample root* | revient aux chemins complets |
| *Sample recording folder…* | choisit le dossier où SAVE écrit les prises (§ 12.6) ; la ligne suivante l'affiche |
| *Record next to the loaded samples* | annule ce choix : les prises vont dans le dossier du dernier chargement |
| *Clock output* | cadence de la sortie CLOCK : 1/16 (une impulsion par pas), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Clear track X (patterns and settings)* | efface la piste sélectionnée, comme 1 + A–H |
| *Grid MIDI input* / *Grid MIDI output (LEDs)* | port de la grille, entrée et sortie |
| *Knobs MIDI input* / *Knobs MIDI output (LEDs)* | port du contrôleur de potards, entrée et sortie |
| *Resync controller LEDs* | renvoie toutes les LED (après un rebranchement) |
| *Select knob template: factory 1 (SysEx)* | met le contrôleur de potards sur le template d'usine 1 (canal 9) |

Les deux entrées alimentent le même tri par canal : si une interface MIDI fusionne les deux contrôleurs,
choisissez-la pour la grille et pour les potards.

## 14. Sorties, horloge et sauvegarde

- **Sorties A à H** : le son mono de chaque piste, après l'enveloppe, l'overdrive et le niveau MIX, avant
  le panoramique. **Une sortie branchée retire sa piste de MAIN** : on peut traiter une piste à part sans
  la retrouver en double dans le mix.
- **CLOCK** : impulsions de 5 ms à la cadence choisie (menu *Clock output* ou CLK, page SETUP). **RESET** :
  une impulsion au lancement de la lecture, en même temps que la première impulsion d'horloge. **RUN** :
  gate haute pendant la lecture. De quoi entraîner un autre séquenceur en phase avec SeqSampler.
- **Le patch enregistre** : les pas, verrous et patterns, les réglages des pistes, le tempo et la gamme,
  les chemins des cases du pool (pas l'audio), le dossier d'enregistrement, les ports MIDI, la piste et la
  page affichées, les réglages du sampling. Pas la prise en cours : seuls les samples sauvés par SAVE,
  par leur fichier. À l'ouverture du patch, le pool se recharge en arrière-plan.

## Annexe : 4ms MetaModule

SeqSampler fonctionne de la même façon sur le MetaModule : mêmes contrôleurs, mêmes modes, mêmes pages,
même écran (affiché net quand on ouvre l'écran du module, avec des textes en jaune et orange francs).

### Brancher les deux contrôleurs

Le MetaModule n'a qu'un port USB hôte. Les deux contrôleurs passent par une **interface MIDI USB hôte**
(testé avec la CME H4MIDI WC), elle-même branchée sur le MetaModule :

- dans l'outil de réglage de l'interface (HxMIDI Tools pour la H4MIDI), routez **les deux contrôleurs
  vers le port USB** (fusionnés), et **le port USB vers les deux contrôleurs** (pour les LED) ;
- le contrôleur de potards doit arriver sur le **canal 9** (template d'usine 1, *Select knob template*) et
  la grille sur le canal 1 : ne laissez pas l'interface changer les canaux ;
- vérifiez que l'ensemble est assez alimenté (sinon, interface alimentée à part ou hub alimenté).

Menu du module : *Controllers MIDI input* (choisissez l'interface, ou *All ports*) et *Controllers MIDI
output (LEDs)*. Il n'y a pas de choix automatique des contrôleurs sur le MetaModule.

### Samples sur la carte SD

Sur le MetaModule, la racine des samples est fixe : la carte SD (`sdc:/`), puis la clé USB (`usb:/`). Le
menu l'affiche (*Sample root: sdc:/, then usb:/*). Un chemin relatif enregistré dans le patch est cherché
sur la carte, puis sur la clé.

Pour qu'un patch préparé dans VCV Rack retrouve directement ses samples sur le MetaModule :

1. Rangez les samples **sur la carte SD**, dans un dossier, par exemple `Samples/Kicks`, `Samples/Loops`.
2. Dans Rack, carte SD branchée sur l'ordinateur (lecteur `D:` par exemple), choisissez *Sample root
   folder…* = **la racine de la carte, `D:\`**, et non `D:\Samples`. Vous pouvez aussi travailler sur une
   copie de la carte : même organisation, et la copie comme racine.
3. Chargez les samples et les pools **depuis la carte** (ou sa copie), réglez *Sample recording folder…*
   sur un dossier de la carte (par exemple `D:\Samples\SeqSampler`).
4. Enregistrez le patch : les chemins sont relatifs (`Samples/Kicks/k1.wav`). Copiez le patch sur la carte
   et ouvrez-le sur le MetaModule : il retrouve ses samples.
5. Les patchs et fichiers de pool faits avant d'avoir réglé la racine contiennent des chemins complets :
   rouvrez-les dans Rack et réenregistrez-les.

Les fichiers de pool `.sspool` peuvent être rangés n'importe où sur la carte (par exemple `Samples/Pools`) :
le patch n'en dépend pas, ils servent seulement à charger un jeu de samples par le menu.

### Sampling

- Sans dossier choisi ni sample chargé, les prises sont écrites dans `sdc:/SeqSampler/`.
- Le MetaModule n'a pas d'horloge fiable : les noms sont numérotés (`SS_001.wav`…), sans date.
- L'écriture d'une prise se fait par petites tranches, pour ne pas figer l'appareil ; l'en-tête de
  l'écran montre l'étape (« SAVE WRITE 40% »). Un fichier dont l'écriture a échoué ne peut pas être
  effacé par le MetaModule : supprimez-le depuis un ordinateur.

### Potards du MetaModule

Rien à associer : tout se joue sur les deux contrôleurs. Les potards BPM et VOLUME de la façade peuvent
être associés à des potards du MetaModule comme n'importe quel paramètre.
