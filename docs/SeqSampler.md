# SEQSAMPLER — Guide utilisateur

**Module : SeqSampler** · 28 HP (53 grille ouverte) · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · groovebox à samples, jouée à la souris ou sur deux contrôleurs MIDI

<p align="center"><img src="img/SeqSampler_panel.png" alt="SeqSampler dans VCV Rack, grille ouverte" width="954"></p>

SeqSampler est une **groovebox à 8 pistes de samples** : un séquenceur de 64 pas par piste avec
*parameter locks*, un lecteur de samples par piste, deux LFO par piste, et un **sampler intégré** pour
enregistrer ses propres sons sans quitter le module. Il s'inspire du Digitakt d'Elektron : c'est une
réalisation indépendante, ni affiliée à Elektron ni approuvée par la marque.

Le module se joue **à la souris** ([§ 3](#à-la-souris-et-au-clavier)) ou, plus à l'aise en direct,
**sur deux contrôleurs MIDI** qu'il pilote lui-même (il allume chaque LED) :

- une **grille 8 × 8** à LED bicolores (Novation Launchpad Mini, première génération), sur le canal 1 :
  les pas, les patterns, un clavier, les samples, les modes ;
- un **contrôleur de 16 potards** avec 8 pads et 4 flèches (Novation Launch Control, première
  génération, template d'usine 1), sur le canal 9 : les pages de paramètres.

L'écran du module montre ce que règlent les potards : valeurs, forme d'onde, enveloppe, LFO, niveaux.

Au programme :

- 8 pistes, **8 patterns** par piste, 64 pas, plage et **sens de lecture**, vitesse et swing
  par piste, **chaînes de patterns** ;
- par pas : note, vélocité, longueur, probabilité, condition, retrigs, micro-timing, mutation ;
- **verrous de paramètres** (*parameter locks*) sur les paramètres du sample, du filtre, de l'enveloppe
  et des LFO, y compris le sample lui-même (*sound lock*) ;
- **accumulation** (ACCU) : une note qui monte d'un degré à chaque passage ;
- un **arpégiateur** par piste, sur la note des pas ou sur les pads du clavier ;
- couche **Fill**, remplissage **euclidien**, rotation, notes aléatoires, solo et mute ;
- mode **CLAVIER** dans une gamme (27 gammes) et mode **REC** pour enregistrer en jouant ;
- un pool de **128 samples**, des **fichiers de pool**, et le **sampling** : enregistrer l'entrée ou le
  mix, rogner, écouter, ranger dans le pool et écrire le fichier WAV.

## Sommaire

1. [Façade](#1-façade)
2. [Mise en route](#2-mise-en-route)
3. [Les deux contrôleurs](#3-les-deux-contrôleurs), et [la souris](#à-la-souris-et-au-clavier)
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
| **A à H** (à gauche de l'écran) | piste : clic = sélection, clic droit = mute ; le petit numéro est celui de son pattern (§ 3) |
| **TAKE CONTROLLERS** | donne les contrôleurs MIDI à ce module (§ 3) |
| **OPEN GRID** | ouvre la grille à droite du module, pour jouer à la souris (§ 3) |
| **MIDI GRID / KNOBS** | LED d'activité : clignotent à chaque message reçu de la grille / des potards |
| **PLAY** | Lecture / arrêt (la LED est allumée pendant la lecture). PLAY repart toujours du début |
| **BPM** | Tempo, 30 à 300 BPM (lié au réglage BPM de la page SETUP : le dernier touché l'emporte) |
| **VOLUME** | Volume principal (lié au réglage MAIN de la page SETUP) |
| **CLK / RST / RUN** (entrées) | Pour suivre un autre module : horloge, retour au pas 1, gate de lecture (§ 14) |
| **PAT** (entrée) | Choisit le pattern de toutes les pistes : 1 V = pattern 1 … 8 V = pattern 8 (§ 14) |
| **CLK / RST / RUN** (sorties) | Horloge (cadence au menu), impulsion au retour au pas 1, gate de lecture (§ 14) |
| **MAIN L / R** | Mix stéréo (±5 V, saturation douce au-delà) |
| **MULTI** | Les huit pistes sur un seul câble polyphonique de 16 canaux : A gauche, A droite, B gauche… H droite, pour les enregistrer ou les mixer séparément. Après le niveau et le panoramique de la page MIX, avant VOLUME. **La brancher ne change rien au mix principal** |
| **A à H** | Une sortie mono par piste. **Une sortie branchée retire sa piste du mix principal** |
| **SAMPLING IN L / R** | Entrées du sampler (IN L seule = source mono ; ±5 V = pleine échelle) |

Les contrôleurs ne sont pas obligatoires : tout se fait aussi à la souris (§ 3).

## 2. Mise en route

**Sans contrôleur**, sautez les étapes 1 et 2 et cliquez sur **OPEN GRID** : la grille s'ouvre avec les mêmes
boutons. *Appuyer* = clic, *maintenir* ou *garder appuyé* = clic droit, *tourner un potard* = glisser sa case sur
l'écran (§ 3).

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
8. Tournez les potards : page **SRC** (pad 2) pour accorder ou raccourcir le sample, **AMP** (pad 5)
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

- les **8 pads** choisissent la **page** de paramètres ; un **2ᵉ appui sur TRIG** affiche la page
  **ARP** (l'arpégiateur), un 3ᵉ revient à TRIG ;
- les **16 potards** règlent les paramètres de cette page (rangée haute = 1 à 8, rangée basse = 9 à 16) ;
- **▲** lance ou arrête la lecture, **▼ + potard** règle tous les pas d'un coup, **◄ ►** changent de
  piste (§ 7).

Les LED sont envoyées par le module à chaque changement, plus un rafraîchissement lent en continu. Si un
contrôleur a été débranché, *Resync controller LEDs* les renvoie toutes.

**Plusieurs modules, les mêmes contrôleurs.** Un autre module du plugin qui utilise ces deux contrôleurs
peut être dans le même patch : donnez à chacun un *Controller slot* différent (menu). Le slot est le
numéro du template d'usine du contrôleur de potards : **Factory maintenu + pad 1** donne les deux
contrôleurs au module du slot 1, **Factory + pad 2** à celui du slot 2, etc. La grille suit. Le module
qui perd les contrôleurs continue de jouer ; les pads qu'il tenait sont relâchés. L'écran affiche le slot
(**S1**, **S2**…) : en vert, le module a les contrôleurs ; en gris, un autre slot les a. Un template *User*
ne change rien à la grille, mais les potards n'agissent plus. *Select knob template* donne les contrôleurs
au module depuis son menu.

### À la souris et au clavier

Les contrôleurs ne sont pas obligatoires : tous les gestes de ce guide se font aussi à la souris, avec les
mêmes boutons. Le bouton **OPEN GRID**, à droite de l'écran, ouvre la grille ; **CLOSE GRID** la referme. Les
modules de droite sont poussés, puis ramenés à leur place.

<p align="center"><img src="img/SeqSampler_unfolded.png" alt="SeqSampler, grille ouverte dans VCV Rack" width="716"></p>

**Une seule règle : clic = appuyer, clic droit = maintenir.** Ce qui est tenu reste tenu (cadre blanc)
jusqu'au clic suivant dessus. **Échap** lâche tout. Lâcher un pas tenu ne l'efface pas.

| Pour… | À la souris |
|---|---|
| poser ou retirer un pas | clic sur son pad |
| verrouiller des réglages sur un pas | clic droit sur le pas, puis glisser les cases des potards |
| copier un pas | clic droit sur le pas, puis clic sur la destination |
| choisir une piste, la muter | clic, clic droit sur **A à H**, à gauche de l'écran |
| tourner un potard | glisser sa case vers le haut ou le bas ; **Ctrl** = réglage fin ; double-clic = valeur par défaut (pas tenu : retire le verrou) |
| changer de page | clic sur les onglets en bas de l'écran ; second clic sur **TRIG** = page ARP |
| régler toutes les pistes (pad de page tenu) | clic droit sur l'onglet, puis glisser |
| régler tous les pas (▼) | clic sur **ALL**, glisser, puis clic sur **ALL** |
| changer de mode | clic sur **1 à 8**, en haut de la grille |
| remplissage euclidien | clic droit sur **2**, puis clic sur un pad |
| choisir un sample | clic sur **5 SAMPLES**, puis sur une case |
| enregistrer un sample (vue SAMPLING, § 11) | clic droit sur **5**, clic sur **6** ; clic droit sur PLAY = lecture en boucle |
| tenir une note (KEYS) | clic droit sur le pad |
| enchaîner des patterns (PATTERN) | clic droit sur le premier, clic sur le dernier |
| copier un pattern | mode PATTERN : clic droit sur **2**, clic sur la source, puis sur la destination ; clic sur **2** pour finir |
| effacer un pattern | mode PATTERN : clic droit sur **1**, clic sur le pattern ; clic sur **1** pour finir |

- **Volet fermé**, on garde les pistes et leurs mutes, les pages et les cases des potards ; sur la page TRIG, le
  petit plan des 64 pas se clique aussi.
- **Au clavier**, la souris sur le module : **1 à 8** pour les boutons du haut, **A à H** pour les pistes. Une
  touche gardée appuyée vaut un bouton maintenu.
- La **ligne d'aide**, en bas du volet, dit ce que fera un clic à l'endroit pointé.
- La lecture se lance avec **PLAY**, sur la façade. Le menu du module s'ouvre par un clic droit sur la façade
  ou sur une case de potard.

**Avec les contrôleurs.** Souris et contrôleurs marchent en même temps. Quand plusieurs modules se partagent
les contrôleurs, un clic sur **TAKE CONTROLLERS** les donne à ce module : son cadre devient vert et le bouton
affiche **CONTROLLERS HERE**. Les autres modules restent jouables à la souris, et ce qu'elle tient reste tenu
quand les contrôleurs partent.

## 4. Pistes, patterns et pas

- **8 pistes** A à H. Chaque piste joue un sample du pool, avec ses propres réglages (sample, enveloppe,
  LFO, volume, panoramique). Une piste est **monophonique** : un nouveau déclenchement coupe le son
  précédent (fondu très court).
- **8 patterns** par piste. Chaque piste choisit son pattern indépendamment ; un changement de pattern
  attend la fin de la boucle (immédiat à l'arrêt).
- Une piste peut **enchaîner plusieurs patterns** (chaîne, § 5.3), une boucle chacun, et parcourir
  ses pas dans un autre **sens** : à l'envers, en aller-retour, au hasard (DIR, § 8.1).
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
  l'appui (on posait un verrou) ou si un autre bouton a servi.
- **Pad maintenu + potard** : verrou de paramètre sur ce pas (§ 7.2). On peut tenir plusieurs pads.
- **Pads maintenus + 1** : ces pas reprennent les réglages de la piste (§ 6).
- **Pad maintenu + appui bref sur d'autres pas** : ces pas deviennent une **copie** du premier (état,
  valeurs TRIG, note comprise, et verrous), en écrasant leurs réglages (« STEP 5 COPIED TO 7 »). La
  copie se fait au relâchement de chaque pas tapé, et pas si un potard a tourné pendant son appui : pour
  poser un même verrou sur plusieurs pas, on les tient tous en tournant le potard.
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

Chaque **ligne est une piste** (A en haut), les **colonnes 1 à 8 sont ses patterns**.

- **Appui sur un pad** : la piste de cette ligne passera à ce pattern à la fin de sa boucle (tout de suite
  à l'arrêt). Le pattern demandé clignote en orange.
- **Copie** : maintenez **2**, appuyez sur le pattern source (il clignote en rouge), puis sur le pattern
  destination, d'une piste ou d'une autre. Pas, verrous et plage sont copiés, pas les réglages de la piste. On peut
  enchaîner plusieurs copies sans lâcher 2.
- **Effacement** : maintenez **1** et appuyez sur un pattern : il redevient vide. Il n'y a pas d'annulation, sauf si
  vous aviez fait une sauvegarde temporaire de ce pattern (3 + 1, § 6).
- **Chaîne** : maintenez un pad, puis appuyez sur un autre pad **de la même ligne** : la piste enchaîne
  les patterns compris entre les deux, une boucle chacun (« TRACK A: CHAIN 1-3 »). Elle commence par le
  pad tenu, puis monte et revient au plus petit. Les patterns de la chaîne sont en vert faible, et l'écran
  TRIG affiche « CHAIN 1-3 ». Au lancement de la lecture, la chaîne repart de son plus petit pattern. Un
  appui simple sur un pad de la ligne, ou 3 + une colonne, annule la chaîne.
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
- Si l'**arpégiateur** de la piste est en marche (page ARP, § 8.8), les pads tenus ne sonnent plus
  directement : leurs notes (8 au plus) sont arpégées au tempo tant qu'un pad reste tenu, lecture lancée
  ou non. Un pad ajouté ou relâché change les notes sans relancer l'arpège. Pendant ce temps, les pas de
  la piste se taisent.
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

<p align="center"><img src="img/SeqSampler_fr_gestures_held.svg" alt="Gestes : plage, retour aux réglages de la piste, effacements, Fill, euclidien, rotation" width="760"></p>

<p align="center"><img src="img/SeqSampler_fr_gestures_held2.svg" alt="Gestes : Fill temporaire, patterns, sauvegarde temporaire, sampling, pool, notes aléatoires, solo et mute, copie" width="760"></p>

| Geste | Action |
|---|---|
| **1 + 1er pad** | pas de début du pattern joué (le pas de fin suit s'il était avant) |
| **1 + pads suivants** | pas de fin, compté par rapport au premier pad |
| **pas tenu + autres pas** | **copie du pas tenu** sur les pas tapés : état, valeurs TRIG (note comprise) et verrous ; leurs réglages sont écrasés (§ 5.1) |
| **pads de pas + 1** | **ces pas reprennent les réglages de la piste** : verrous effacés, valeurs TRIG = celles de la piste, **sauf NOTE** (« STEP RESET ») |
| **1 + A–H** | **efface la piste** : 8 patterns, réglages de la piste, mute et solo |
| **A–H + 1** | **tous les pas** du pattern joué reprennent les réglages de la piste, comme ci-dessus ; les pas restent posés (« STEPS RESET: A ») |
| **A–H + 2** | **efface les trigs** du pattern joué de cette piste (pas, valeurs, verrous) ; plage et réglages gardés |
| **1 + 2** | **Fill continu** marche / arrêt, toutes les pistes |
| **2 + pad n** | **euclidien** : n pas répartis régulièrement sur la plage, à partir du pas de début (en mode FILL : dans la couche Fill) |
| **2 + 1 / 2 + 3** | **rotation** d'un pas vers la gauche / la droite, avec valeurs et verrous |
| **2 + A–H** | **Fill temporaire** de ces pistes, jusqu'au relâchement de 2 |
| **2 + pads** (mode PATTERN) | **copie** : pattern source, puis destination (§ 5.3) |
| **1 + pad** (mode PATTERN) | **efface** ce pattern (§ 5.3) |
| **3 + pad de la colonne c** | **les 8 pistes** passent au pattern c (fin de boucle) |
| **3 + 1** | **sauvegarde temporaire** des 8 pistes (pattern joué, réglages des pistes) |
| **3 + 2** | **rappel** de la sauvegarde temporaire (« NOTHING SAVED » s'il n'y en a pas) |
| **5 + 6** | vue **SAMPLING** (entrer / sortir) |
| **1 + case** (mode SAMPLES) | retire le sample du pool |
| **6 + A–H** | **notes aléatoires** dans la gamme sur les pas allumés de ces pistes (à une octave au plus) |
| **7 / 8 + A–H** | pistes marquées, **solo / mute** basculé au relâchement de 7 / 8 |

L'ordre compte : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche ; **3 puis 2** = rappel,
**2 puis 3** = rotation à droite ; **1 puis A–H** efface toute la piste, **A–H puis 1** remet seulement
ses pas aux réglages de la piste, **A–H puis 2** efface ses trigs ; **1 puis un pad** règle la plage,
**un pad puis 1** remet ce pas aux réglages de la piste.

« Reprendre les réglages de la piste » sert après des essais de verrous : le pas rejoue la piste telle
qu'elle est maintenant (sample, enveloppe, LFO), avec la vélocité, la longueur, la probabilité… réglées
sur la page TRIG sans pad tenu. La note est gardée : la mélodie ne bouge pas. La sauvegarde temporaire
n'est pas enregistrée dans le patch : elle sert à essayer des changements et à revenir en arrière
(comme le *temp save* du Digitakt, pour toutes les pistes).

## 7. Le contrôleur de potards

<p align="center"><img src="img/SeqSampler_fr_launchcontrol.svg" alt="Le contrôleur de potards et ses LED" width="760"></p>

- **Pads 1 à 8** : la page affichée (TRIG, SRC, FX, FLTR, AMP, LFO, MIX, SETUP). FX n'est pas encore
  réalisée : son pad reste éteint (message « NOT YET »).
- **2ᵉ appui sur le pad 1 (TRIG)** : page **ARP** (pad rouge) ; encore un : retour à TRIG. La page change
  au relâchement, et pas si un potard a été tourné pendant l'appui (pad tenu + potard = toutes les
  pistes, § 7.2).
- **▲** : lecture / arrêt (vert pendant la lecture).
- **▼ maintenu + potard** : le réglage s'applique à tous les pas de la piste (§ 7.3).
- **◄ ►** : piste précédente / suivante ; avec un pad de pas maintenu, effacement des verrous (§ 7.2) ;
  avec un pad de page maintenu, réinitialisation / hasard de la page (§ 7.4).

### 7.1 Des potards sans saut de valeur

Les potards servent à toutes les pages et à toutes les pistes : leur position ne correspond donc pas à la
valeur affichée. SeqSampler ne fait **jamais sauter** une valeur : seul le mouvement compte, et la valeur
rejoint la position du potard au fil du mouvement. En tournant vers le haut, ce qui reste à la valeur
jusqu'à son maximum est réparti sur la course qui reste au potard : la valeur arrive à son maximum en même
temps que le potard arrive en butée. À partir de là, potard et valeur sont alignés jusqu'au prochain
changement de page.

### 7.2 Verrous, et réglage de toutes les pistes

<p align="center"><img src="img/SeqSampler_fr_knob_gestures.svg" alt="Gestes entre la grille et le contrôleur de potards" width="760"></p>

- **Pad de pas maintenu + potard** : un **verrou** (*parameter lock*). Le paramètre prend, pour ce pas
  seulement, une autre valeur que celle de la piste. Plusieurs pads tenus : chacun reçoit la même
  variation à partir de sa propre valeur. Un pas éteint qu'on tient en tournant un potard s'allume.
- Le pas verrouillé s'allume en **orange** sur la grille ; à l'écran, la case du paramètre est **pleine
  orange**. Les pads de page qui contiennent un verrou de ce pas s'allument en rouge faible.
- Paramètres verrouillables : pages **SRC** (y compris **SMPL** : un autre sample sur ce pas), **FLTR**,
  **AMP** et **LFO**. Les paramètres de la page TRIG appartiennent au pas lui-même (pad tenu = valeur du pas).
- **Pad de pas maintenu + ◄** : efface les verrous de la page affichée pour ce pas ; **+ ►** : tous les
  verrous du pas. **Pad maintenu + 1** (grille) remet en plus ses valeurs TRIG à celles de la piste (§ 6).
- **Pad de page maintenu + potard** : **toutes les pistes**. La même variation est appliquée aux 8 pistes,
  chacune à partir de sa propre valeur (l'écran affiche « ALL » en rouge). Sur la page MIX, un potard agit
  sur sa colonne de toutes les pistes. Les réglages globaux (SETUP) ne sont pas concernés.

### 7.3 Régler tous les pas d'un coup (▼ + potard)

Tant que **▼** est maintenu, un potard agit sur **tous les pas du pattern joué** de la piste
sélectionnée (« ALL STEPS: VEL » en pied d'écran) :

- **page TRIG**, paramètre de pas (NOTE, VEL, LEN, PROB, COND, RTRG, MICR, MUTA, ACCU) : la valeur de la
  piste se règle comme d'habitude, et elle est **écrite sur tous les pas posés** (pas FILL compris), en
  écrasant leurs propres valeurs. Exemple : ▼ + VEL pour donner la même vélocité à toute une ligne de
  charley, ▼ + NOTE pour ramener une mélodie sur une seule note ;
- **pages SRC, FLTR, AMP et LFO** : la valeur de la piste se règle, et **les verrous de ce paramètre sont
  effacés sur tous les pas**. Exemple : ▼ + SMPL redonne à toute la piste un seul sample quand des pas
  avaient le leur, ▼ + TUNE reprend la main sur l'accord de toute la piste ;
- avec un **pad de page maintenu en plus**, la même chose sur les 8 pistes ;
- les autres paramètres (SPD, SWNG, DIR, ARP, MIX, SETUP…) se règlent normalement. Des pads de pas tenus
  en même temps sont ignorés, et restent allumés.

### 7.4 Réinitialiser une page ou la tirer au hasard (pad de page + ◄ / ►)

Avec un **pad de page maintenu**, **◄** remet les paramètres de la page affichée à leurs **valeurs par
défaut**, **►** leur donne des **valeurs au hasard** (« LFO RANDOM: TRACK A »). Le pad ne sert alors que
de modificateur : la page ne change pas (le pad TRIG ne bascule pas vers ARP).

- Sans pas tenu : les réglages de la **piste sélectionnée**, elle seule (pas les 8 pistes, contrairement
  à pad de page + potard).
- Avec des **pads de pas tenus** : ces pas seulement (« LFO RANDOM: 2 STEPS »). Pages de son : ◄ efface
  leurs verrous de la page, ► leur pose des **verrous au hasard**. Page TRIG : ◄ leur redonne les valeurs
  TRIG de la piste (la note est gardée), ► tire leurs valeurs au hasard. Les réglages propres à la piste
  (SPD, SWNG, TRSP, DIR, ARP) ne sont pas touchés.
- Le hasard laisse de côté la plage (STRT, END), la vitesse (SPD), le volume (VOL, LEV) et le sample (SMPL) ;
  la réinitialisation ne laisse de côté que SMPL (◄ sur TRIG remet donc aussi la plage à 1–16 et la
  vitesse à x1). Pages MIX et SETUP : ni l'un ni l'autre (« MIX: NO RANDOM HERE »).
- Pas d'annulation : pour pouvoir revenir en arrière, faire une sauvegarde temporaire avant (3 + 1), puis
  la rappeler (3 + 2).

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
| 5 | **COND** | condition : `---` (toujours), puis a:b = joue la a-ième boucle sur b (1:2, 2:2, 1:3…4:4), ou `1ST` = seulement à la première boucle (depuis le lancement ou le dernier changement de pattern) |
| 6 | **RTRG** | retrigs : 1 à 8 déclenchements dans le pas |
| 7 | **MICR** | micro-timing : −23 à +23 quarante-huitièmes de pas |
| 8 | **MUTA** | mutation : à chaque passage, avec cette probabilité, la note est remplacée par un degré voisin (jusqu'à une octave à 100 %) ; la note écrite ne change pas |
| 9 | **SPD** | vitesse de la piste : /8, /4, /3, /2, 2/3, 3/4, x1, 4/3, 3/2, x2, x3, x4 |
| 10 | **SWNG** | swing de la piste, 50 à 75 % (un pas sur deux retardé) |
| 11 | **STRT** | pas de début du pattern joué |
| 12 | **END** | pas de fin du pattern joué |
| 13 | **TRSP** | transposition de la piste, ±24 degrés (aussi pour le clavier) |
| 15 | **ACCU** | accumulation, −4 à +4 (voir plus bas) |
| 16 | **DIR** | sens de lecture de la piste : FWD, REV, PEND, RND, DRNK (voir plus bas) |

Le potard 14 est libre. Sans pad tenu, les potards 1 à 8 et 15 règlent les **valeurs par défaut** que
prennent les pas qu'on allume ensuite (et ▼ + potard les écrit sur tous les pas, § 7.3). **LEN** : durée
pendant laquelle le son reste au maximum quand HOLD = NOTE (page AMP), divisée par le nombre de retrigs,
puis vient le déclin DEC. Avec DEC = INF (défaut), le son va jusqu'au bout du sample : LEN n'agit que si
DEC est plus court.

**ACCU (accumulation)** : chaque fois que le pas joue, sa note monte d'un degré de la gamme de plus,
jusqu'à N degrés, puis revient à sa note. Avec +3 sur un do en do majeur : do, ré, mi, fa, do, ré, mi,
fa… ; avec −2 : do, si, la, do, si, la… Chaque pas a son propre compteur :

- il avance quand le pas joue vraiment : un pas écarté par sa probabilité ou sa condition, ou un pas FILL
  hors Fill, ne le fait pas avancer ; une piste en mute, si (la mélodie reprend où elle en serait) ;
- les retrigs d'un même passage jouent la même note ;
- l'arrêt / relance de la lecture (et RST) remet tous les compteurs à zéro, comme un changement de
  pattern de la piste ;
- l'écart s'ajoute à NOTE avant la transposition et la mutation.

Quelques pas en accumulation, sur des longueurs différentes et avec des plages de pattern différentes,
donnent des mélodies qui évoluent sur de longs cycles.

**DIR (sens de lecture)** : l'ordre dans lequel la piste parcourt sa plage (STRT à END).

- **FWD** : du pas de début au pas de fin (par défaut) ; **REV** : du pas de fin au pas de début ;
- **PEND** : aller-retour, sans répéter les extrémités (1 2 3 4 3 2 1 2…) ;
- **RND** : un pas de la plage au hasard, à chaque pas ;
- **DRNK** : marche au hasard : le pas suivant une fois sur deux, le précédent ou le même pas une fois sur
  quatre chacun (la plage boucle sur elle-même).

Une **boucle** dure toujours autant de pas que la plage en compte (en FWD et REV, elle finit sur le
dernier pas de la plage) : c'est elle que comptent les conditions (a:b, 1ST), et c'est à sa fin qu'un
pattern demandé, ou le pattern suivant d'une chaîne, prend le relais.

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

### 8.3 FLTR (pad 4) : le filtre

<p align="center"><img src="img/SeqSampler_screen_fltr.svg" alt="Écran de la page FLTR" width="480"></p>

Un filtre résonant par piste, après l'overdrive et avant l'enveloppe de volume. La zone graphique montre
à gauche la courbe de réponse (20 Hz à 20 kHz) et la coupure, à droite l'enveloppe du filtre.

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **CUT** | fréquence de coupure, 20 Hz à 20 kHz |
| 2 | **RES** | résonance |
| 3 | **TYPE** | LP24 (passe-bas 24 dB/octave, défaut), LP12 (passe-bas 12 dB/octave), HP12 (passe-haut 12 dB/octave) |
| 4 | **ENV** | profondeur de l'enveloppe du filtre, −64 à +64 (±64 = 8 octaves ; négatif : elle ferme le filtre) |
| 5 | **FATK** | attaque de l'enveloppe du filtre : 0, puis 2 ms à 10 s |
| 6 | **FDEC** | déclin de l'enveloppe du filtre : 2 ms à 10 s |
| 7 | **KTRK** | suivi de clavier : à 127, la coupure suit la hauteur jouée (note, TUNE) ; à 0 (défaut), elle reste fixe |

- Par défaut (CUT 20k, LP24, ENV 0), le filtre est grand ouvert et ne change rien au son.
- L'enveloppe repart à chaque déclenchement, chaque note d'un arpège comprise : attaque, puis déclin
  jusqu'à zéro.
- Tous ces réglages sont verrouillables par pas ; CUT et RES peuvent être modulés par les LFO (§ 8.5).
- Près de la coupure, une forte résonance fait beaucoup monter le niveau : baisser VOL ou LEV au besoin.
- Un filtre grand ouvert (ou un passe-haut à CUT 0) que son enveloppe ne peut pas déplacer n'est pas
  calculé : il ne coûte rien.

### 8.4 AMP (pad 5) : l'enveloppe et le volume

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

### 8.5 LFO (pad 6) : deux LFO par piste

<p align="center"><img src="img/SeqSampler_screen_lfo.svg" alt="Écran de la page LFO" width="480"></p>

LFO 1 sur la rangée haute, LFO 2 sur la rangée basse. La zone graphique montre un cycle de chaque LFO
(amplitude = profondeur), sa valeur actuelle (point rouge), sa destination et sa vitesse.

| Potard | Nom | Rôle |
|---|---|---|
| 1 / 9 | **SPD** | vitesse : 0,01 à 10 Hz (SYNC = FREE), ou durée d'un cycle au tempo (SYNC = BPM) : 1 à 512 pas, affichée en pas (`1` à `12`), puis en mesures de 16 pas (`1B`, `1.5B`… `32B`) |
| 2 / 10 | **WAVE** | SIN (sinus), TRI (triangle), RND (paliers aléatoires), SRND (aléatoire lissé) |
| 3 / 11 | **DEST** | destination : `---`, TUNE, FINE, STRT, LEN, LOOP, BITS, SRR, LEV, OVER, PAN, VOL, puis la vitesse ou la profondeur de l'autre LFO de la piste (L2SP, L2DP pour LFO 1, L1SP, L1DP pour LFO 2), puis CUT, RES (filtre) |
| 4 / 12 | **DEPT** | profondeur, −64 à +63 (négatif = inversé ; ±64 = toute la plage du paramètre) |
| 5 / 13 | **MODE** | FREE (tourne sans arrêt, recalé au PLAY), TRIG (repart à chaque déclenchement), ONE (un seul cycle par déclenchement), HOLD (valeur prise au déclenchement et tenue) |
| 6 / 14 | **FADE** | fondu d'entrée de la modulation après chaque déclenchement : 0, puis 2 ms à 10 s |
| 7 / 15 | **PHAS** | phase de départ, 0 à 360° |
| 8 / 16 | **SYNC** | FREE (Hz) ou BPM (calé sur le tempo) |

TUNE, FINE, BITS, SRR, LEV, OVER, PAN, VOL, CUT et RES suivent le LFO pendant le son ; STRT, LEN et LOOP
prennent la valeur du LFO au moment du déclenchement. Deux LFO sur la même destination s'additionnent. Les
16 réglages LFO sont verrouillables par pas.

Un LFO peut aussi moduler la vitesse (SP) ou la profondeur (DP) de l'autre LFO : LFO 1 sur L2SP fait
accélérer et ralentir LFO 2 ; LFO 1 sur L2DP fait apparaître et disparaître la modulation de LFO 2, même
réglé à DEPT 0. La vitesse modulée varie sans palier (en mode BPM, elle passe d'une durée de cycle à la
suivante). Les deux LFO peuvent se moduler l'un l'autre.

### 8.6 MIX (pad 7) : niveaux et panoramiques

<p align="center"><img src="img/SeqSampler_screen_mix.svg" alt="Écran de la page MIX" width="480"></p>

Ici chaque potard règle **une piste** : rangée haute = niveau de mix des pistes A à H, rangée basse = leur
panoramique (le même que PAN de la page AMP). L'écran montre un vumètre par piste, le niveau de mix (trait
orange), les pistes mutées (lettre rouge) et celles dont la sortie individuelle est branchée (« o » :
elles ne passent plus par MAIN).

### 8.7 SETUP (pad 8) : réglages généraux

<p align="center"><img src="img/SeqSampler_screen_setup.svg" alt="Écran de la page SETUP" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **BPM** | tempo, 30 à 300 |
| 2 | **MAIN** | volume principal |
| 3 | **CLK** | cadence de la sortie CLK : 1/16, 1/8, 1/4, 24pq, 48pq |
| 4 | **SCAL** | gamme (27 gammes, nom complet en pied d'écran) |
| 5 | **QUAN** | quantification du mode REC : ON (défaut) / OFF |
| 6 | **CLIK** | niveau du métronome (mode REC et prises du sampler), OFF par défaut |

Gammes : Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog,
Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor.
La zone graphique montre l'occupation du pool (nombre de samples, mémoire utilisée sur 64 Mo) et le nombre
d'images par seconde de l'écran.

### 8.8 ARP (2ᵉ appui sur le pad 1) : l'arpégiateur

<p align="center"><img src="img/SeqSampler_screen_arp.svg" alt="Écran de la page ARP" width="480"></p>

Chaque piste a un **arpégiateur**, réglé sur la page ARP : un 2ᵉ appui sur le pad TRIG l'affiche (pad
rouge), un 3ᵉ revient à TRIG. Avec MODE sur autre chose que OFF, un pas qui joue ne donne plus une note
mais un **arpège de sa note**, qui dure la longueur du pas (LEN ; INF : jusqu'au pas suivant de la
piste). Chaque note de l'arpège relance le sample, à sa hauteur. En mode CLAVIER, ce sont les pads tenus
qui sont arpégés (§ 5.4).

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **MODE** | OFF, UP (montant), DOWN (descendant), CYCL (montant puis descendant, sans répéter les extrémités), SHUF (chaque cycle dans un ordre au hasard, chaque note une fois), RND (au hasard) |
| 2 | **SPD** | durée d'une note de l'arpège, en pas de la piste : 1/4 à 8 (1/2 = deux notes par pas) ; suit la vitesse SPD de la piste |
| 3 | **RNGE** | étendue, 1 à 4 octaves : les notes sont reprises à chaque octave au-dessus |
| 4 | **NLEN** | longueur de chaque note, 5 à 100 % de sa durée ; comme LEN (§ 8.1), elle compte avec HOLD = NOTE (page AMP) ; sinon chaque note sonne selon l'enveloppe, jusqu'à la suivante au plus |
| 5 | **LEN** | nombre de décalages utilisés, 1 à 8 |
| 9 à 16 | **OFS1** à **OFS8** | décalages, ±12 degrés de la gamme, ajoutés tour à tour aux notes de l'arpège |

Les notes de départ (la note du pas, ou les pads tenus, du plus grave au plus aigu) sont reprises sur
RNGE octaves, puis jouées dans l'ordre de MODE. À chaque note s'ajoute le décalage suivant : OFS1, OFS2…
jusqu'à OFS<LEN>, puis de nouveau OFS1. Le cycle des notes et celui des décalages n'ont pas forcément la
même longueur : une seule note, UP, RNGE 2 et trois décalages (0, +2, +4) donnent les degrés 0, 9, 4, 7,
2, 11, puis recommencent (dans une gamme de 7 notes, +7 = une octave). C'est le réglage de l'écran
ci-dessus. Avec LEN 1 et OFS1 à 0, l'arpège parcourt simplement les octaves.

- L'arpège part avec le pas (swing et micro-timing compris) et s'arrête à la fin de sa longueur ; la
  dernière note est raccourcie s'il le faut. Un nouveau pas de la piste, ou un retrig, le relance depuis
  le début.
- La vélocité et les verrous du pas (sample compris) valent pour toutes les notes de son arpège. Les LFO
  en mode TRIG ne repartent qu'à la première note. ACCU, MUTA et TRSP décalent tout l'arpège.
- Les réglages ARP appartiennent à la piste : pas de verrou par pas. Pad TRIG tenu + potard = toutes les
  pistes (§ 7.2). Ils font partie de la sauvegarde temporaire et du patch.
- L'écran montre les 16 premières notes de l'arpège d'une seule note (celle du pas tenu, sinon la note de
  la piste), de la plus grave en bas à la plus aiguë en haut ; la note qui reprend OFS1 est en orange. En
  SHUF et RND, l'ordre montant est dessiné en grisé (« RANDOM ORDER »). « PLAYING » ou « KEYS » s'affiche
  en rouge pendant qu'un arpège joue.

## 9. L'écran

<p align="center"><img src="img/SeqSampler_fr_screen_zones.svg" alt="Les quatre zones de l'écran" width="760"></p>

- **En-tête** : piste et pattern (`A1` = piste A, pattern 1), page, état en rouge (« REC », « REC Q »,
  « ALL »), pas tenu (« STEP 5 », « STEP 5+ » pour plusieurs), tempo, lecture (triangle vert) ou arrêt.
- **Zone graphique** : selon la page (§ 8) ou la vue SAMPLING (§ 11).
- **16 cases**, disposées comme les potards, séparées en quatre groupes de quatre : nom en gris, valeur en
  orange. Case pleine orange = verrou du pas tenu ; contour orange = dernier potard tourné.
- **Pied** : numéro et nom du sample de la piste, mode de la grille (ou FILL en rouge) ; messages
  (« LOCKS CLEARED », « LOADING SLOT 012 (5 MORE) », « BAD FILE: … », « POOL FULL », « STEP RESET »,
  « ALL STEPS: VEL », « TRACK A: CHAIN 1-3 »), nom complet de la gamme ; nom complet et valeur du
  dernier potard tourné.
- **Onglets**, sur la dernière ligne : les 8 pages, à cliquer (§ 3). Le nom et la valeur du dernier potard
  tourné s'affichent alors à la place des messages. Les captures d'écran de ce guide n'ont pas ces onglets.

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
5. **Automation** : en lecture, tourner un potard des pages SRC, FLTR, AMP ou LFO pose des verrous sur
   les pas allumés que traverse la tête de lecture, tant qu'il tourne.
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
| *Clock input* | cadence attendue sur l'entrée CLK : 1/16 (une impulsion par pas) ou 24 PPQN |
| *Clock output* | cadence de la sortie CLK : 1/16 (une impulsion par pas), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Clear track X (patterns and settings)* | efface la piste sélectionnée, comme 1 + A–H |
| *Grid MIDI input* / *Grid MIDI output (LEDs)* | port de la grille, entrée et sortie |
| *Knobs MIDI input* / *Knobs MIDI output (LEDs)* | port du contrôleur de potards, entrée et sortie |
| *Resync controller LEDs* | renvoie toutes les LED (après un rebranchement) |
| *Controller slot (knob template)* | slot 1 à 8 : template d'usine (canal 9 à 16) qui donne les contrôleurs à ce module (§ 3) |
| *Select knob template: factory n (SysEx)* | met le contrôleur de potards sur le template du slot (d'usine 1, canal 9, par défaut) et donne les contrôleurs à ce module |

Les deux entrées alimentent le même tri par canal : si une interface MIDI fusionne les deux contrôleurs,
choisissez-la pour la grille et pour les potards.

## 14. Sorties, horloge et sauvegarde

### Jouer seul ou suivre un autre module

Sans câble, le module joue seul, à son tempo. Pour qu'il suive un autre module (un séquenceur du plugin, une
horloge…), reliez les trois sorties **CLK**, **RST** et **RUN** du maître à ses trois entrées du même nom. Les
sorties du module peuvent à leur tour en piloter un troisième, et ainsi de suite.

- **CLK** : l'horloge reçue remplace le tempo interne, qui revient quand on débranche. Une impulsion par double
  croche, ou 24 par noire : menu *Clock input*. Au départ, le module attend la première impulsion. L'écran affiche **EXT**
  à la place du tempo, ou **WAIT** tant que l'horloge n'arrive pas.
- **RUN** : quand la gate monte, la lecture part du pas 1 ; quand elle descend, elle s'arrête. Entre les deux,
  PLAY et ▲ marchent toujours.
- **RST** : retour au pas 1, joué à l'impulsion suivante si CLK est branché.
- **RUN et RST branchés ensemble** : RUN devient **pause / reprise**, et seul RST ramène au début. Après une pause
  du maître, le module reprend là où il en était.

**PAT : le pattern choisi par le maître.** Un magnétophone comme Tape 8, ou toute tension fixe, peut choisir le pattern :
1 V = pattern 1, 2 V = pattern 2, jusqu'à 8 V. Une nouvelle valeur met aussitôt **toutes les pistes** sur ce pattern et repart
du pas 1, sans attendre la fin de la boucle ; les chaînes de patterns sont effacées. Entre deux changements, les patterns restent
libres sur la grille. Chaque départ et chaque RST remettent le pattern demandé. À 0 V, rien n'est demandé.

Le maître et le module doivent avoir la **même cadence** : 1/16 par défaut des deux côtés.

### Sorties et sauvegarde

- **Sorties A à H** : le son mono de chaque piste, après l'enveloppe, l'overdrive et le niveau MIX, avant
  le panoramique. **Une sortie branchée retire sa piste de MAIN** : on peut traiter une piste à part sans
  la retrouver en double dans le mix.
- **CLK** : impulsions de 5 ms au plus, à la cadence choisie (menu *Clock output* ou CLK, page SETUP). **RST** :
  une impulsion à chaque retour au pas 1, en même temps que la première impulsion d'horloge. **RUN** : gate
  haute pendant la lecture.
- **Le patch enregistre** : les pas, verrous et patterns, les réglages des pistes (sens de
  lecture, arpégiateur et chaîne compris), le tempo et la gamme,
  les chemins des cases du pool (pas l'audio), le dossier d'enregistrement, les ports MIDI, la piste et la
  page affichées, les réglages du sampling. Pas la prise en cours : seuls les samples sauvés par SAVE,
  par leur fichier. À l'ouverture du patch, le pool se recharge en arrière-plan.

## Annexe : 4ms MetaModule

SeqSampler fonctionne de la même façon sur le MetaModule : mêmes contrôleurs, mêmes modes, mêmes pages,
même écran (affiché net quand on ouvre l'écran du module, avec des textes en jaune et orange francs).

La souris, le clavier et la grille dépliable (§ 3) n'existent que dans VCV Rack : sur le MetaModule, le module
se joue avec les contrôleurs. La sortie MULTI (16 canaux) n'y existe pas non plus : ses câbles sont limités à 4 canaux.

### Brancher les deux contrôleurs

Le MetaModule n'a qu'un port USB hôte. Les deux contrôleurs passent par une **interface MIDI USB hôte**
(testé avec la CME H4MIDI WC), elle-même branchée sur le MetaModule :

- dans l'outil de réglage de l'interface (HxMIDI Tools pour la H4MIDI), routez **les deux contrôleurs
  vers le port USB** (fusionnés), et **le port USB vers les deux contrôleurs** (pour les LED) ;
- le contrôleur de potards doit arriver sur le **canal 9** (template d'usine 1, ou canal du slot choisi) et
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
