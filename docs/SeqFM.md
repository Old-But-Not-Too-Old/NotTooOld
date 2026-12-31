# SEQFM — Guide utilisateur

**Module : SeqFM** · 28 HP (53 grille ouverte) · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · groovebox FM, jouée à la souris ou sur deux contrôleurs MIDI

<p align="center"><img src="img/SeqFM_panel.png" alt="SeqFM dans VCV Rack, grille ouverte" width="954"></p>

SeqFM est une **groovebox FM à 8 pistes** : un séquenceur de 64 pas par piste avec *parameter locks*,
une voix de synthèse FM à 4 opérateurs par piste, suivie d'un overdrive, d'un filtre et d'une enveloppe
d'amplitude, et deux LFO par piste. Les réglages d'une voix forment un **son**, rangé dans un pool de
128 sons qu'on charge sur une piste ou qu'on pose sur un seul pas. SeqFM s'inspire du Digitone
d'Elektron : c'est une réalisation indépendante, ni affiliée à Elektron ni approuvée par la marque.

Le module se joue **à la souris** ([§ 3](#à-la-souris-et-au-clavier)) ou, plus à l'aise en direct,
**sur deux contrôleurs MIDI** qu'il pilote lui-même (il allume chaque LED) :

- une **grille 8 × 8** à LED bicolores (Novation Launchpad Mini, première génération), sur le canal 1 :
  les pas, les patterns, un clavier, le pool de sons, les modes ;
- un **contrôleur de 16 potards** avec 8 pads et 4 flèches (Novation Launch Control, première
  génération, template d'usine 1), sur le canal 9 : les pages de paramètres.

L'écran du module montre ce que règlent les potards : valeurs, algorithme FM, enveloppes, filtre, LFO,
niveaux.

Au programme :

- 8 pistes, **8 patterns** par piste, 64 pas, plage et **sens de lecture**, vitesse et swing par
  piste, **chaînes de patterns** ;
- par pas : note, vélocité, longueur, probabilité, condition, retrigs, micro-timing, mutation, slide et
  **accumulation** (une note qui monte à chaque passage) ;
- **verrous de paramètres** (*parameter locks*) sur tous les paramètres de la voix et des LFO, y compris
  le son entier (*sound lock*) ;
- couche **Fill**, remplissage **euclidien**, rotation, notes aléatoires, solo et mute ;
- un **arpégiateur** par piste, sur la note des pas ou sur les pads du clavier ;
- mode **CLAVIER** dans une gamme (27 gammes) et mode **REC** pour enregistrer en jouant ;
- une voix FM par piste : 8 algorithmes, 4 opérateurs, deux enveloppes de modulation, overdrive,
  filtre 24 ou 12 dB, enveloppe ADSR, glissando ;
- un **pool de 128 sons** nommés, 64 sons d'usine (dont deux batteries), des fichiers de pool et un pool par défaut.

## Sommaire

1. [Façade](#1-façade)
2. [Mise en route](#2-mise-en-route)
3. [Les deux contrôleurs](#3-les-deux-contrôleurs), et [la souris](#à-la-souris-et-au-clavier)
4. [Pistes, patterns et pas](#4-pistes-patterns-et-pas)
5. [La grille : les modes](#5-la-grille--les-modes)
6. [Gestes avec un bouton maintenu](#6-gestes-avec-un-bouton-maintenu)
7. [Le contrôleur de potards](#7-le-contrôleur-de-potards)
8. [La voix et les pages de paramètres](#8-la-voix-et-les-pages-de-paramètres)
9. [L'écran](#9-lécran)
10. [Enregistrer en jouant (mode REC)](#10-enregistrer-en-jouant-mode-rec)
11. [Les sons et le pool](#11-les-sons-et-le-pool)
12. [Menu du module (clic droit)](#12-menu-du-module-clic-droit)
13. [Sorties, horloge et sauvegarde](#13-sorties-horloge-et-sauvegarde)
14. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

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
| **CLK / RST / RUN** (entrées) | Pour suivre un autre module : horloge, retour au pas 1, gate de lecture (§ 13) |
| **PAT** (entrée) | Choisit le pattern de toutes les pistes : 1 V = pattern 1 … 8 V = pattern 8 (§ 13) |
| **CLK / RST / RUN** (sorties) | Horloge (cadence au menu), impulsion au retour au pas 1, gate de lecture (§ 13) |
| **A à H** | Une sortie mono par piste. **Une sortie branchée retire sa piste du mix principal** |
| **MAIN L / R** | Mix stéréo (±5 V, saturation douce au-delà) |
| **MULTI** | Les huit pistes sur un seul câble polyphonique de 16 canaux : A gauche, A droite, B gauche… H droite, pour les enregistrer ou les mixer séparément. Après le niveau et le panoramique de la page MIX, avant VOLUME. **La brancher ne change rien au mix principal** |

Les contrôleurs ne sont pas obligatoires : tout se fait aussi à la souris (§ 3).

## 2. Mise en route

**Sans contrôleur**, sautez les étapes 1 et 2 et cliquez sur **OPEN GRID** : la grille s'ouvre avec les mêmes
boutons. *Appuyer* = clic, *maintenir* ou *garder appuyé* = clic droit, *tourner un potard* = glisser sa case sur
l'écran (§ 3).

1. **Branchez les deux contrôleurs** en USB, puis ajoutez SeqFM. Le module choisit tout seul le premier
   périphérique dont le nom contient « Launchpad » pour la grille et « Launch Control » pour les potards,
   en entrée et en sortie. Sinon, choisissez-les dans le menu du module (§ 12).
2. Si les potards ne réagissent pas, choisissez *Select knob template: factory 1 (SysEx)* dans le menu :
   le contrôleur de potards passe sur le template qui envoie sur le canal 9.
3. Appuyez sur le bouton **5** de la grille (mode SONS) : les cases du pool qui contiennent un son
   s'allument (64 sons d'usine au départ : toute la première page). Appuyez sur une case : son son est
   chargé sur la piste sélectionnée (A) et on l'entend.
4. Appuyez sur le bouton **1** (mode PAS) et sur quelques pads : ce sont les pas de la piste A.
5. Lancez la lecture : flèche **▲** du contrôleur de potards, bouton PLAY ou entrée RUN.
6. Passez à la piste B avec **B** (à droite de la grille) ou **►**, chargez-lui un son, posez des pas.
7. Tournez les potards : page **SYN1** (pad 2) pour le timbre FM, **FLTR** (pad 4) pour le filtre,
   **AMP** (pad 5) pour l'enveloppe et le volume.
8. Quand un son vous plaît, rangez-le dans une case vide du pool (mode SONS, page 2 : nouvel appui sur 5, § 11).

## 3. Les deux contrôleurs

<p align="center"><img src="img/SeqFM_fr_controllers.svg" alt="La grille et le contrôleur de potards" width="640"></p>

Le module trie les messages **par canal MIDI**, quel que soit le port d'arrivée : canal 1 = grille,
canal 9 = potards. On peut donc brancher chaque contrôleur sur son port, ou les deux sur une même
interface MIDI qui les fusionne.

**La grille** a 64 pads carrés, 8 boutons ronds au-dessus (**1 à 8**) et 8 à droite (**A à H**) :

- les boutons **1 à 8** choisissent le **mode** de la grille par un appui bref, et servent de
  modificateurs quand on les maintient (§ 6) ;
- les boutons **A à H** sont les 8 pistes ;
- les **pads** montrent ce que le mode demande : les pas de la piste, les patterns, un clavier, le pool…

**Le contrôleur de potards** a 16 potards, 8 pads et 4 flèches :

- les **8 pads** choisissent la **page** de paramètres : TRIG, SYN1, SYN2, FLTR, AMP, LFO, MIX, SETUP ; un
  **2ᵉ appui sur TRIG** affiche la page **ARP** (l'arpégiateur), un 3ᵉ revient à TRIG ;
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

<p align="center"><img src="img/SeqFM_unfolded.png" alt="SeqFM, grille ouverte dans VCV Rack" width="716"></p>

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
| charger un son | clic sur **5 SOUNDS**, puis sur une case |
| ranger le son de la piste | clic sur **5 SOUNDS**, puis sur une case vide ; sur une case pleine : clic droit sur **6**, puis clic |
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

- **8 pistes** A à H. Chaque piste a sa voix FM et son son (les réglages des pages SYN1 à LFO). Une
  piste est **monophonique** : un nouveau déclenchement reprend la voix (sans clic) ; avec SLID, la note
  glisse vers la suivante.
- **8 patterns** par piste. Chaque piste choisit son pattern indépendamment ; un changement de pattern
  attend la fin de la boucle (immédiat à l'arrêt).
- Une piste peut **enchaîner plusieurs patterns** (chaîne, § 5.3), une boucle chacun, et parcourir
  ses pas dans un autre **sens** : à l'envers, en aller-retour, au hasard (DIR, § 8.1).
- **64 pas** par pattern, joués entre un **pas de début** et un **pas de fin** (par défaut 1 à 16). Le pas
  vaut une double croche au tempo ×1.
- Un pas a un **état** : éteint, **PAS** (joue toujours), **FILL** (joue seulement en Fill),
  **SANS FILL** (se tait en Fill). Un pas est dit actif s'il joue hors Fill.
- Chaque pas a ses **valeurs** (note, vélocité, longueur, probabilité, condition, retrigs, micro-timing,
  mutation, slide, accumulation : page TRIG, § 8.1) et ses **verrous** : des valeurs de paramètres de
  la voix propres à ce pas (§ 7.2).
- Les notes comptent en **degrés de la gamme** choisie (page SETUP) : changer de gamme réharmonise les
  mélodies. Le degré 0 est la note de la piste : do 4, plus l'accord TUNE (page SYN1) et la
  transposition TRSP. En gamme Chromatic, un degré = un demi-ton.

## 5. La grille : les modes

<p align="center"><img src="img/SeqFM_fr_modes.svg" alt="Les 8 modes de la grille" width="760"></p>

Un **appui bref** (moins de 0,4 s, sans autre bouton) sur un bouton 1 à 8 choisit le mode, au
relâchement. Un appui bref sur le mode en cours ramène en mode PAS (sauf SONS : il passe aux cases
65–128). Le bouton du mode en cours est orange (REC : rouge), les autres vert faible ; un bouton maintenu
est orange.

### 5.1 PAS (bouton 1)

<p align="center"><img src="img/SeqFM_fr_view_steps.svg" alt="Mode PAS : couleurs des pas et des pistes" width="700"></p>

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

<p align="center"><img src="img/SeqFM_fr_view_fill.svg" alt="Mode FILL" width="700"></p>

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

<p align="center"><img src="img/SeqFM_fr_view_pattern.svg" alt="Mode PATTERN" width="700"></p>

Chaque **ligne est une piste** (A en haut), les **colonnes 1 à 8 sont ses patterns**.

- **Appui sur un pad** : la piste de cette ligne passera à ce pattern à la fin de sa boucle (tout de suite
  à l'arrêt). Le pattern demandé clignote en orange.
- **Copie** : maintenez **2**, appuyez sur le pattern source (il clignote en rouge), puis sur le pattern
  destination, d'une piste ou d'une autre. Pas, verrous et plage sont copiés, pas le son de la piste. On peut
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

<p align="center"><img src="img/SeqFM_fr_view_keys.svg" alt="Mode CLAVIER en gamme Major" width="700"></p>

La grille devient un clavier qui joue la piste sélectionnée, **uniquement dans les notes de la gamme** :
chaque pad vers la droite monte d'un degré, chaque ligne vers le haut d'environ une quarte (5 demi-tons
en Chromatic, 3 degrés pour une gamme de 7 notes, 2 ou 3 pour 5 ou 6 notes). Le pad en bas à gauche est
une octave sous la note de la piste.

- Le ou les pads **orange plein** jouent la note de la piste (degré 0, TRSP comprise) ; les autres
  toniques sont orange faible.
- La vélocité est celle par défaut de la piste (page TRIG). Le son dure tant que le pad est appuyé, puis
  l'enveloppe passe au relâchement (REL, page AMP).
- Si l'**arpégiateur** de la piste est en marche (page ARP, § 8.9), les pads tenus ne sonnent plus
  directement : leurs notes (8 au plus) sont arpégées au tempo tant qu'un pad reste tenu, lecture lancée
  ou non. Un pad ajouté ou relâché change les notes sans relancer l'arpège. Pendant ce temps, les pas de
  la piste se taisent.
- Rien n'est enregistré : pour enregistrer en jouant, voir le mode REC (§ 10).

### 5.5 SONS (bouton 5)

<p align="center"><img src="img/SeqFM_fr_view_sounds.svg" alt="Mode SONS" width="700"></p>

La grille montre les **cases du pool de sons** : 1 à 64, puis 65 à 128 après un nouvel appui sur 5 (le
bouton 5 passe au rouge). Le son de la piste sélectionnée est orange, les autres cases pleines vert
faible.

- **Appui sur une case pleine** : son son est **chargé sur la piste** sélectionnée et on l'entend
  (0,3 s, à la note de la piste).
- **Appui sur une case vide** : le son de la piste y est **rangé** (§ 11.3).
- **6 maintenu + case** : range le son de la piste dans cette case, **en remplaçant** ce qui s'y
  trouvait (les cases vides s'allument en rouge faible tant que 6 est tenu).
- **1 maintenu + case** : **vide la case**.

Le détail du pool, des fichiers et des sons d'usine est au § 11.

### 5.6 REC (bouton 6)

<p align="center"><img src="img/SeqFM_fr_view_rec.svg" alt="Mode REC" width="700"></p>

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

<p align="center"><img src="img/SeqFM_fr_gestures_held.svg" alt="Gestes : plage, retour aux réglages de la piste, effacements, Fill, euclidien, rotation" width="760"></p>

<p align="center"><img src="img/SeqFM_fr_gestures_held2.svg" alt="Gestes : Fill temporaire, patterns, sauvegarde temporaire, pool, notes aléatoires, solo et mute" width="760"></p>

| Geste | Action |
|---|---|
| **1 + 1er pad** | pas de début du pattern joué (le pas de fin suit s'il était avant) |
| **1 + pads suivants** | pas de fin, compté par rapport au premier pad |
| **pas tenu + autres pas** | **copie du pas tenu** sur les pas tapés : état, valeurs TRIG (note comprise) et verrous ; leurs réglages sont écrasés (§ 5.1) |
| **pads de pas + 1** | **ces pas reprennent les réglages de la piste** : verrous effacés, valeurs TRIG = celles de la piste, **sauf NOTE** (« STEP RESET ») |
| **1 + A–H** | **efface la piste** : 8 patterns, son et réglages de la piste, mute et solo |
| **A–H + 1** | **tous les pas** du pattern joué reprennent les réglages de la piste, comme ci-dessus ; les pas restent posés (« STEPS RESET: A ») |
| **A–H + 2** | **efface les trigs** du pattern joué de cette piste (pas, valeurs, verrous) ; plage et son gardés |
| **1 + 2** | **Fill continu** marche / arrêt, toutes les pistes |
| **2 + pad n** | **euclidien** : n pas répartis régulièrement sur la plage, à partir du pas de début (en mode FILL : dans la couche Fill) |
| **2 + 1 / 2 + 3** | **rotation** d'un pas vers la gauche / la droite, avec valeurs et verrous |
| **2 + A–H** | **Fill temporaire** de ces pistes, jusqu'au relâchement de 2 |
| **2 + pads** (mode PATTERN) | **copie** : pattern source, puis destination (§ 5.3) |
| **1 + pad** (mode PATTERN) | **efface** ce pattern (§ 5.3) |
| **3 + pad de la colonne c** | **les 8 pistes** passent au pattern c (fin de boucle) |
| **3 + 1** | **sauvegarde temporaire** des 8 pistes (pattern joué, son et réglages des pistes) |
| **3 + 2** | **rappel** de la sauvegarde temporaire (« NOTHING SAVED » s'il n'y en a pas) |
| **6 + case** (mode SONS) | range le son de la piste dans la case, en remplaçant son contenu |
| **1 + case** (mode SONS) | vide la case |
| **6 + A–H** | **notes aléatoires** dans la gamme sur les pas allumés de ces pistes (à une octave au plus) |
| **7 / 8 + A–H** | pistes marquées, **solo / mute** basculé au relâchement de 7 / 8 |

L'ordre compte : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche ; **3 puis 2** = rappel,
**2 puis 3** = rotation à droite ; **1 puis A–H** efface toute la piste, **A–H puis 1** remet seulement
ses pas aux réglages de la piste, **A–H puis 2** efface ses trigs ; **1 puis un pad** règle la plage,
**un pad puis 1** remet ce pas aux réglages de la piste.

« Reprendre les réglages de la piste » sert après des essais de verrous : le pas rejoue le son de la
piste tel qu'il est maintenant, avec la vélocité, la longueur, la probabilité… réglées sur la page TRIG
sans pad tenu. La note est gardée : la mélodie ne bouge pas. La sauvegarde temporaire n'est pas
enregistrée dans le patch : elle sert à essayer des changements et à revenir en arrière (comme le
*temp save* des machines Elektron, pour toutes les pistes).

## 7. Le contrôleur de potards

<p align="center"><img src="img/SeqFM_fr_launchcontrol.svg" alt="Le contrôleur de potards et ses LED" width="760"></p>

- **Pads 1 à 8** : la page affichée (TRIG, SYN1, SYN2, FLTR, AMP, LFO, MIX, SETUP).
- **2ᵉ appui sur le pad 1 (TRIG)** : page **ARP** (pad rouge) ; encore un : retour à TRIG. La page change
  au relâchement, et pas si un potard a été tourné pendant l'appui (pad tenu + potard = toutes les
  pistes, § 7.2).
- **▲** : lecture / arrêt (vert pendant la lecture).
- **▼ maintenu + potard** : le réglage s'applique à tous les pas de la piste (§ 7.3).
- **◄ ►** : piste précédente / suivante ; avec un pad de pas maintenu, effacement des verrous (§ 7.2) ;
  avec un pad de page maintenu, réinitialisation / hasard de la page (§ 7.4).

### 7.1 Des potards sans saut de valeur

Les potards servent à toutes les pages et à toutes les pistes : leur position ne correspond donc pas à la
valeur affichée. SeqFM ne fait **jamais sauter** une valeur : seul le mouvement compte, et la valeur
rejoint la position du potard au fil du mouvement. En tournant vers le haut, ce qui reste à la valeur
jusqu'à son maximum est réparti sur la course qui reste au potard : la valeur arrive à son maximum en même
temps que le potard arrive en butée. À partir de là, potard et valeur sont alignés jusqu'au prochain
changement de page.

### 7.2 Verrous, et réglage de toutes les pistes

<p align="center"><img src="img/SeqFM_fr_knob_gestures.svg" alt="Gestes entre la grille et le contrôleur de potards" width="760"></p>

- **Pad de pas maintenu + potard** : un **verrou** (*parameter lock*). Le paramètre prend, pour ce pas
  seulement, une autre valeur que celle de la piste. Plusieurs pads tenus : chacun reçoit la même
  variation à partir de sa propre valeur. Un pas éteint qu'on tient en tournant un potard s'allume.
- Le pas verrouillé s'allume en **orange** sur la grille ; à l'écran, la case du paramètre est **pleine
  orange**. Les pads de page qui contiennent un verrou de ce pas s'allument en rouge faible.
- Paramètres verrouillables : pages **SYN1** (y compris **SND** : un autre son du pool sur ce pas, § 11.4),
  **SYN2**, **FLTR**, **AMP** et **LFO**. Les paramètres de la page TRIG appartiennent au pas lui-même
  (pad tenu = valeur du pas).
- **Pad de pas maintenu + ◄** : efface les verrous de la page affichée pour ce pas ; **+ ►** : tous les
  verrous du pas. **Pad maintenu + 1** (grille) remet en plus ses valeurs TRIG à celles de la piste (§ 6).
- **Pad de page maintenu + potard** : **toutes les pistes**. La même variation est appliquée aux 8 pistes,
  chacune à partir de sa propre valeur (l'écran affiche « ALL » en rouge). Sur la page MIX, un potard agit
  sur sa colonne de toutes les pistes. Les réglages globaux (SETUP) et SND ne sont pas concernés.

### 7.3 Régler tous les pas d'un coup (▼ + potard)

Tant que **▼** est maintenu, un potard agit sur **tous les pas du pattern joué** de la piste
sélectionnée (« ALL STEPS: VEL » en pied d'écran) :

- **page TRIG**, paramètre de pas (NOTE, VEL, LEN, PROB, COND, RTRG, MICR, MUTA, SLID, ACCU) : la valeur
  de la piste se règle comme d'habitude, et elle est **écrite sur tous les pas posés** (pas FILL
  compris), en écrasant leurs propres valeurs. Exemple : ▼ + VEL pour donner la même vélocité à toute
  une ligne de charley, ▼ + NOTE pour ramener une mélodie sur une seule note ;
- **pages de son** (SYN1, SYN2, FLTR, AMP, LFO) : la valeur de la piste se règle, et **les verrous de
  ce paramètre sont effacés sur tous les pas**. Exemple : ▼ + CUT reprend la main sur la coupure de
  toute la piste quand des pas avaient leur propre coupure ;
- avec un **pad de page maintenu en plus**, la même chose sur les 8 pistes ;
- les autres paramètres (SPD, SWNG, DIR, ARP, MIX, SETUP…) se règlent normalement. Des pads de pas tenus en même
  temps sont ignorés, et restent allumés.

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
- Le hasard laisse de côté la plage (STRT, END), la vitesse (SPD), le volume (VOL) et le son (SND) ;
  la réinitialisation ne laisse de côté que SND (◄ sur TRIG remet donc aussi la plage à 1–16 et la
  vitesse à x1). Pages MIX et SETUP : ni l'un ni l'autre (« MIX: NO RANDOM HERE »).
- Pas d'annulation : pour pouvoir revenir en arrière, faire une sauvegarde temporaire avant (3 + 1), puis
  la rappeler (3 + 2).

## 8. La voix et les pages de paramètres

Chaque piste a sa voix :

```
FM 4 opérateurs ─► OVERDRIVE ─► FILTRE ─► AMPLI (ADSR) ─► VOL, PAN, MIX
   (SYN1, SYN2)       (FLTR)      (FLTR)      (AMP)          (AMP, MIX)
```

Sans pad de grille tenu, les potards règlent la **piste sélectionnée** ; avec un pad de pas tenu, ils
règlent **ce pas** (valeurs TRIG ou verrous). Les noms tiennent en 4 caractères à l'écran ; le nom complet
du dernier potard tourné s'affiche en pied d'écran.

### 8.1 TRIG (pad 1) : le pas et la piste

<p align="center"><img src="img/SeqFM_screen_trig.png" alt="Écran de la page TRIG" width="480"></p>

La zone graphique montre les 64 pas comme sur la grille (pas verrouillés en orange, début et fin
soulignés, tête de lecture), le pattern joué, la plage, le pattern demandé (« NEXT 2 ») et le pas tenu
(« STEP 5 »).

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **NOTE** | note du pas, ±24 degrés de la gamme (affichée en demi-tons) |
| 2 | **VEL** | vélocité : jusqu'à 100, agit sur la brillance (profondeur de modulation) et le niveau ; au-dessus, sur le niveau seulement |
| 3 | **LEN** | longueur de note (durée du gate) : 1/8 à 64 pas, INF (jusqu'à la note suivante) |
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
| 14 | **SLID** | slide : ON = la note glisse depuis la précédente (temps GLID, page AMP), et ne relance pas les enveloppes si la précédente sonne encore (legato) |
| 15 | **ACCU** | accumulation, −4 à +4 (voir plus bas) |
| 16 | **DIR** | sens de lecture de la piste : FWD, REV, PEND, RND, DRNK (voir plus bas) |

Sans pad tenu, les potards 1 à 8, 14 et 15 règlent les **valeurs par défaut** que prennent les pas qu'on
allume ensuite (et ▼ + potard les écrit sur tous les pas, § 7.3).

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

### 8.2 SYN1 (pad 2) : le timbre FM

<p align="center"><img src="img/SeqFM_screen_syn1.png" alt="Écran de la page SYN1 : algorithme 2" width="480"></p>

La voix a **quatre oscillateurs**, A, B1, B2 et C. Selon l'**algorithme**, chacun est :

- **porteuse** : on l'entend ;
- **modulateur** : il déforme le son d'un autre oscillateur, ce qui ajoute des harmoniques.

Les porteuses sont envoyées sur deux sorties d'écoute, **X** et **Y**, que MIX dose. La zone graphique
dessine l'algorithme : un carré **orange** s'entend sur X, un carré **blanc** sur Y, un carré **vide**
module seulement ; un trait relie un modulateur (au-dessus) à ce qu'il module ; la petite boucle marque
l'oscillateur qui porte le feedback (rappelé en haut à droite : « FB:B2 »). Sous l'algorithme : les
ratios, la barre de mix X / Y.

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **ALGO** | algorithme, 1 à 8 (tableau ci-dessous) ; le changement se fait en fondu |
| 2 | **C** | ratio de C : 0,25, 0,5, 0,75, puis 1 à 16 |
| 3 | **A** | ratio de A : par 0,25 jusqu'à 5, par 0,5 jusqu'à 10, puis 11 à 16 (les ratios à virgule donnent des sons de cloche) |
| 4 | **B1** | ratio de B1 (comme C) |
| 5 | **B2** | ratio de B2 (comme C) |
| 6 | **HARM** | harmoniques, ±64 : au centre, des sinus ; vers la gauche, l'onde de C s'enrichit (orgue, carré, dent de scie) ; vers la droite, celle de A et B1 |
| 7 | **DTUN** | désaccord de A (vers le haut) et B2 (vers le bas) : battement lent jusqu'à 64, puis désaccord net jusqu'à environ un demi-ton |
| 8 | **FDBK** | feedback : l'oscillateur marqué d'une boucle se module lui-même (brillant, puis granuleux) |
| 9 | **MIX** | dosage X / Y : 0 = X seul, 127 = Y seul |
| 10 | **BRIG** | brillance : multiplie les niveaux de modulation A et B (64 = 100 %, 127 ≈ 200 %) ; le potard à jouer en direct |
| 11 | **TUNE** | accord de la piste, ±36 demi-tons autour de do 4 |
| 12 | **FINE** | accord fin, ±50 cents |
| 13 | **SND** | son du pool de la piste (case 1 à 128, `---` = aucun) ; avec un pad tenu : verrou de son (§ 11) |

Chaque ratio multiplie la note jouée. Le ratio d'une porteuse change la note entendue ; celui d'un
modulateur change surtout la couleur. Les ratios entiers restent harmoniques. « A → C » se lit « A module
C » :

| ALGO | Modulation A (LEV A) | Modulation B (LEV B) | Feedback | Caractère |
|---|---|---|---|---|
| **1** | A → C | B2 → B1 et B1 → C | A | polyvalent, riche |
| **2** | A → C | B2 → B1 | B2 | deux sons indépendants, un sur X et un sur Y |
| **3** | A → C, B2 et B1 | volume de B2 sur X | A | orgue, accords |
| **4** | A → C | B2 → B1 et B1 → A | B2 | quatre oscillateurs en pile : dur, grondant |
| **5** | A → C | B2 → B1, B1 → A et B2 → A | B1 | dense, textures |
| **6** | A → C et A → B1 | B2 → C et B2 → B1 | A | métal, nappes |
| **7** | A → C, et volume de A sur X | B2 → B1, et volume de B2 sur Y | A | doux, additif |
| **8** | A → C | volume de B2 sur X et de B1 sur Y | B1 | couches séparées |

Dans les algorithmes 2, 4, 5 et 8, le feedback est sur B1 ou B2 : montez le niveau de la modulation B
(page SYN2) pour l'entendre fort ; dans le 2 et le 8, tournez aussi MIX vers Y. Dans l'algorithme 8, Y
reste muet tant que la modulation B est à 0.

### 8.3 SYN2 (pad 3) : les modulations A et B

<p align="center"><img src="img/SeqFM_screen_syn2.png" alt="Écran de la page SYN2" width="480"></p>

Les deux modulations de l'algorithme ont chacune un **niveau** et une **enveloppe**, relancée à chaque
note : modulation A sur la rangée haute (potards 1 à 4), modulation B à droite (potards 5 à 8). La zone
graphique dessine les deux enveloppes et leur niveau en direct (barre rouge).

| Potard | Nom | Rôle |
|---|---|---|
| 1 / 5 | **ATK** | attaque de l'enveloppe : 0,5 ms à 30 s |
| 2 / 6 | **DEC** | descente vers END : 0,5 ms à 30 s |
| 3 / 7 | **END** | niveau final, tenu jusqu'à la note suivante (127 = la modulation reste à son niveau) |
| 4 / 8 | **LEV** | profondeur de la modulation (ce qu'elle module dépend de l'algorithme) |

END bas : le son est brillant au début de la note, puis s'adoucit (piano électrique, cloche, basse
« pluck »). ATK long : le timbre s'ouvre peu à peu. L'enveloppe suit son cours même après la fin de la
note.

### 8.4 FLTR (pad 4) : overdrive et filtre

<p align="center"><img src="img/SeqFM_screen_fltr.png" alt="Écran de la page FLTR" width="480"></p>

L'overdrive est placé **avant** le filtre : on peut saturer franchement, puis adoucir. La zone graphique
montre la courbe de réponse du filtre (coupure en trait vertical) et, à droite, l'enveloppe du filtre.

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **CUT** | coupure, 20 Hz à 20 kHz (en passe-bas, à fond, le filtre est retiré du trajet) |
| 2 | **RES** | résonance |
| 3 | **TYPE** | LP24 (passe-bas 24 dB/octave), LP12 (plus doux), HP12 (passe-haut) |
| 4 | **ENV** | effet de l'enveloppe du filtre sur la coupure, ±64 (jusqu'à ±8 octaves) |
| 5 | **FATK** | attaque de l'enveloppe du filtre |
| 6 | **FDEC** | descente de l'enveloppe du filtre (elle revient toujours à CUT) |
| 7 | **KTRK** | suivi de clavier : la coupure suit la note (64 ≈ 50 %, 127 = 100 %) |
| 8 | **DRIV** | overdrive : saturation chaude, à volume à peu près constant (0 = pas d'overdrive) |

### 8.5 AMP (pad 5) : l'enveloppe et le volume

<p align="center"><img src="img/SeqFM_screen_amp.png" alt="Écran de la page AMP" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **ATK** | attaque : 0,5 ms à 30 s |
| 2 | **DEC** | décroissance vers SUS |
| 3 | **SUS** | niveau de maintien, tenu tant que la note dure (LEN) |
| 4 | **REL** | relâchement après la fin de la note ; INF (127) = le son reste au niveau SUS jusqu'à la note suivante (nappes, drones) |
| 5 | **PAN** | panoramique : L64 … C … R63 (le même que sur la page MIX) |
| 6 | **VOL** | volume de la piste |
| 7 | **GLID** | temps du glissando des pas SLID |

La zone graphique dessine l'ADSR avec la durée de la note (« GATE 1 » = LEN d'un pas) et, à droite, le
niveau de la voix en direct.

### 8.6 LFO (pad 6) : deux LFO par piste

<p align="center"><img src="img/SeqFM_screen_lfo.png" alt="Écran de la page LFO" width="480"></p>

LFO 1 sur la rangée haute, LFO 2 sur la rangée basse. La zone graphique montre un cycle de chaque LFO
(amplitude = profondeur), sa valeur actuelle (point rouge), sa destination et sa vitesse.

| Potard | Nom | Rôle |
|---|---|---|
| 1 / 9 | **SPD** | vitesse : 0,01 à 10 Hz (SYNC = FREE), ou durée d'un cycle au tempo (SYNC = BPM) : 1 à 512 pas, affichée en pas (`1` à `12`), puis en mesures de 16 pas (`1B`, `1.5B`… `32B`) |
| 2 / 10 | **WAVE** | SIN (sinus), TRI (triangle), RND (paliers aléatoires), SRND (aléatoire lissé) |
| 3 / 11 | **DEST** | destination : `---`, TUNE, FINE, RATA (ratio A), HARM, DTUN, FDBK, MIX, BRIG, ALEV, BLEV (niveaux des modulations A et B), CUT, RES, DRIV, PAN, VOL, puis la vitesse ou la profondeur de l'autre LFO : L2SP, L2DP pour LFO 1, L1SP, L1DP pour LFO 2 |
| 4 / 12 | **DEPT** | profondeur, −64 à +63 (négatif = inversé ; ±64 = toute la plage du paramètre) |
| 5 / 13 | **MODE** | FREE (tourne sans arrêt, recalé au PLAY), TRIG (repart à chaque note de la piste), ONE (un seul cycle par note), HOLD (valeur prise à la note et tenue) |
| 6 / 14 | **FADE** | fondu d'entrée de la modulation après chaque note : 0, puis jusqu'à 30 s |
| 7 / 15 | **PHAS** | phase de départ, 0 à 360° |
| 8 / 16 | **SYNC** | FREE (Hz) ou BPM (calé sur le tempo) |

Les destinations suivent le LFO pendant le son. Deux LFO sur la même destination s'additionnent. Les 16
réglages LFO sont verrouillables par pas et font partie du son.

Un LFO peut aussi moduler la vitesse (SP) ou la profondeur (DP) de l'autre LFO : LFO 1 sur L2SP fait
accélérer et ralentir LFO 2 ; LFO 1 sur L2DP fait apparaître et disparaître la modulation de LFO 2, même
réglé à DEPT 0. La vitesse modulée varie sans palier (en mode BPM, elle passe d'une durée de cycle à la
suivante). Les deux LFO peuvent se moduler l'un l'autre.

Un trait bleu sous une case d'une autre page (ici sous CUT, page FLTR) montre qu'un LFO module ce
paramètre, et jusqu'où.

### 8.7 MIX (pad 7) : niveaux et panoramiques

<p align="center"><img src="img/SeqFM_screen_mix.png" alt="Écran de la page MIX" width="480"></p>

Ici chaque potard règle **une piste** : rangée haute = niveau de mix des pistes A à H, rangée basse = leur
panoramique (le même que PAN de la page AMP). L'écran montre un vumètre par piste, le niveau de mix (trait
orange), les pistes mutées (lettre rouge, ici E) et celles dont la sortie individuelle est branchée (« o » :
elles ne passent plus par MAIN).

### 8.8 SETUP (pad 8) : réglages généraux

<p align="center"><img src="img/SeqFM_screen_setup.png" alt="Écran de la page SETUP" width="480"></p>

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **BPM** | tempo, 30 à 300 |
| 2 | **MAIN** | volume principal |
| 3 | **CLK** | cadence de la sortie CLK : 1/16, 1/8, 1/4, 24pq, 48pq |
| 4 | **SCAL** | gamme (27 gammes, nom complet en pied d'écran) |
| 5 | **QUAN** | quantification du mode REC : ON (défaut) / OFF |
| 6 | **CLIK** | niveau du métronome en mode REC, OFF par défaut |

Gammes : Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog,
Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor.
La zone graphique montre le nombre de sons du pool, la qualité de calcul (menu *Quality*, § 12), le
nombre de voix qui sonnent et le nombre d'images par seconde de l'écran.

### 8.9 ARP (2ᵉ appui sur le pad 1) : l'arpégiateur

<p align="center"><img src="img/SeqFM_screen_arp.png" alt="Écran de la page ARP" width="480"></p>

Chaque piste a un **arpégiateur**, réglé sur la page ARP : un 2ᵉ appui sur le pad TRIG l'affiche (pad
rouge), un 3ᵉ revient à TRIG. Avec MODE sur autre chose que OFF, un pas qui joue ne donne plus une note
mais un **arpège de sa note**, qui dure la longueur du pas (LEN ; INF : jusqu'au pas suivant de la
piste). En mode CLAVIER, ce sont les pads tenus qui sont arpégés (§ 5.4).

| Potard | Nom | Rôle |
|---|---|---|
| 1 | **MODE** | OFF, UP (montant), DOWN (descendant), CYCL (montant puis descendant, sans répéter les extrémités), SHUF (chaque cycle dans un ordre au hasard, chaque note une fois), RND (au hasard) |
| 2 | **SPD** | durée d'une note de l'arpège, en pas de la piste : 1/4 à 8 (1/2 = deux notes par pas) ; suit la vitesse SPD de la piste |
| 3 | **RNGE** | étendue, 1 à 4 octaves : les notes sont reprises à chaque octave au-dessus |
| 4 | **NLEN** | longueur de chaque note, 5 à 100 % de sa durée ; à 100 %, la note tient jusqu'à la suivante : avec SLID sur le pas, l'arpège joue legato et glisse d'une note à l'autre |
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
- La vélocité, les verrous et le verrou de son du pas valent pour toutes les notes de son arpège. Les LFO
  en mode TRIG ne repartent qu'à la première note. ACCU, MUTA et TRSP décalent tout l'arpège.
- Les réglages ARP appartiennent à la piste : pas de verrou par pas. Pad TRIG tenu + potard = toutes les
  pistes (§ 7.2). Ils font partie de la sauvegarde temporaire et du patch.
- L'écran montre les 16 premières notes de l'arpège d'une seule note (celle du pas tenu, sinon la note de
  la piste), de la plus grave en bas à la plus aiguë en haut ; la note qui reprend OFS1 est en orange. En
  SHUF et RND, l'ordre montant est dessiné en grisé (« RANDOM ORDER »). « PLAYING » ou « KEYS » s'affiche
  en rouge pendant qu'un arpège joue.

## 9. L'écran

<p align="center"><img src="img/SeqFM_fr_screen_zones.svg" alt="Les quatre zones de l'écran" width="760"></p>

- **En-tête** : piste et pattern (`A1` = piste A, pattern 1), page, état en rouge (« REC », « REC Q »,
  « ALL »), pas tenu (« STEP 5 », « STEP 5+ » pour plusieurs), tempo, lecture (triangle vert) ou arrêt.
- **Zone graphique** : selon la page (§ 8).
- **16 cases**, disposées comme les potards, séparées en quatre groupes de quatre : nom en gris, valeur en
  orange. Case pleine orange = verrou du pas tenu ; contour orange = dernier potard tourné ; trait bleu =
  modulé par un LFO.
- **Pied** :
  - le son de la piste : numéro de case et nom (`001 FM BASS`), suivi de **`*`** si les réglages de la
    piste ne sont plus ceux de la case (on a tourné un potard depuis le chargement) ; avec un pas tenu qui
    porte un verrou de son, « LOCK 004 BELL » ;
  - le mode de la grille (ou FILL en rouge) ;
  - les messages (« A: 003 E-PIANO », « A SAVED TO 065 », « SLOT 065 CLEARED », « STEP RESET », « TRACK A: CHAIN 1-3 »,
    « ALL STEPS: VEL », « TRIGS CLEARED: A », « FACTORY SOUNDS LOADED »…) et le nom complet de la gamme ;
  - le nom complet et la valeur du dernier potard tourné.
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
5. **Automation** : en lecture, tourner un potard d'une page de son (SYN1, SYN2, FLTR, AMP, LFO) pose des
   verrous sur les pas allumés que traverse la tête de lecture, tant qu'il tourne.
6. **Effacer en jouant** : 1 maintenu + A–H efface le pas de cette piste au passage de la tête de lecture,
   tant que A–H est tenu.
7. **Métronome** : réglez CLIK (page SETUP) ; il sonne sur chaque temps pendant la lecture en mode REC
   (aigu sur le premier temps de 4), dans MAIN seulement.

## 11. Les sons et le pool

### 11.1 Son de la piste, pool

Un **son** est l'ensemble des réglages d'une voix : les pages SYN1, SYN2, FLTR, AMP et LFO (52 valeurs),
avec un nom de 16 caractères au plus. Le **pool** contient **128 cases** de sons, partagées par les 8
pistes.

- **Charger** un son sur une piste **copie** ses valeurs dans la piste : on peut ensuite tout retoucher
  sans changer la case. Le réglage **SND** (page SYN1) retient la case d'où vient le son ; le pied de
  l'écran ajoute `*` quand la piste a été retouchée.
- **Ranger** le son d'une piste copie ses valeurs dans une case.
- Le pool est enregistré **dans le patch** : un patch ouvert ailleurs retrouve ses sons.

### 11.2 Charger un son

- **Mode SONS** (bouton 5) : appui sur une case pleine. Le son est chargé sur la piste sélectionnée et
  joué 0,3 s.
- **Potard SND** (page SYN1), sans pad tenu : parcourt le pool, chaque case pleine rencontrée est chargée
  sur la piste.

### 11.3 Ranger un son, vider une case

- **Mode SONS, appui sur une case vide** : le son de la piste y est rangé (« A SAVED TO 065 »). Il garde
  le nom du son dont il vient, sinon il s'appelle « USER 065 ». SND de la piste désigne alors cette case.
- **6 maintenu + case** : range le son de la piste dans une case, **même pleine** (son contenu est
  remplacé). Pratique pour mettre à jour un son qu'on vient de retoucher : 6 + sa propre case.
- **1 maintenu + case** : vide la case (« SLOT 065 CLEARED »). Les pistes qui en venaient gardent leurs
  réglages.
- **Renommer** : menu du module, champ *Rename sound nnn (track X), then Enter* : il renomme la case du
  son de la piste sélectionnée.

### 11.4 Verrou de son (sound lock)

Pad de pas maintenu + **SND** : le pas joue **un autre son du pool** (« LOCK 004 BELL » en pied d'écran),
le temps de ce pas. Les verrous propres du pas restent prioritaires sur ce son : on peut verrouiller un son
de cloche sur un pas et, en plus, sa coupure. Une batterie entière peut ainsi tenir sur une seule piste :
grosse caisse, caisse claire et charley d'usine verrouillés sur des pas différents.

### 11.5 Sons d'usine, fichiers de pool, pool par défaut

- **64 sons d'usine**, qui remplissent la première page de la grille (une rangée par famille à partir
  de la case 26). *Factory sounds (replaces the pool)* les remet (en remplaçant tout le pool).

  | Cases | Sons |
  |---|---|
  | 1–13 | FM BASS, ACID FM, E-PIANO, BELL, PLUCK, SOFT PAD, ORGAN, BRASS, DIGI LEAD, FM KICK, FM SNARE, METAL HAT, WOOD TOM |
  | 14–25 | 12 drones et nappes : DARK BREATH, SLOW CHOIR, GLASS ORGAN, IRON WIND, DEEP RUMBLE, WARM FIFTHS, HOLLOW PIPES, NOISE TIDE, OPENING PAD, BOWED METAL, SOLID BASS, SOFT KEYS |
  | 26–32 | basses : SUB BASS, DX BASS, SLAP BASS, PICK BASS, ROLLING BASS, WOBBLE BASS, DRONE BASS |
  | 33–40 | batterie 1 : PUNCH KICK, SNARE, CLAP, CLOSED HAT, OPEN HAT, LOW TOM, MID TOM, HI TOM |
  | 41–48 | batterie 2 : BOOM KICK, HARD KICK, RIM SHOT, SNAP SNARE, RIDE, CRASH, SHAKER, COWBELL |
  | 49–56 | percussions et lames : CONGA, CLAVE, WOOD BLOCK, MARIMBA, KALIMBA, GLOCK, VIBES, STEEL DRUM |
  | 57–64 | claviers, leads, nappes, drones : HARP, CLAV, SQUARE LEAD, FM FLUTE, GLASS PAD, WARM STRINGS, DARK DRONE, SHIMMER DRONE |

  Les cases vides sont alors en page 2 (65–128, nouvel appui sur 5) : c'est là qu'on range ses propres
  sons, ou dans une case de la page 1 qu'on a vidée.

  **Batteries.** Les sons de batterie se règlent comme les autres et suivent NOTE (toms et congas
  accordables). Deux recettes y servent :

  - **chute de hauteur** (kicks, toms, CONGA, corps de SNARE) : le LFO 1 (TRI, 10 Hz, mode TRIG, départ en
    haut) module TUNE et le LFO 2, immobile, fait tomber la vitesse du LFO 1 (destination SPD de l'autre
    LFO) avec son FADE. Le LFO 1 freine et s'arrête : la hauteur part de TUNE + DEPT du LFO 1 et retombe
    sur TUNE. DEPT du LFO 1 règle l'ampleur de la chute, FADE du LFO 2 sa durée (au-delà d'environ
    0,17 s, la hauteur finit sous TUNE). Ces sons utilisent donc leurs deux LFO ;
  - **bruit** (caisses claires, clap, charleys, cymbales, shaker) : l'algorithme 5 avec les quatre
    opérateurs désaccordés (DTUN haut), FDBK au maximum et LEVEL A / B élevés. Quand les enveloppes A et
    B retombent, le bruit redevient le sinus de C : c'est le corps de la caisse claire.
  Pour un clap en plusieurs claquements, ajoutez des retrigs (RTRG) sur son pas.
- **Fichiers de pool** (`.sfmpool`) : *Save the sound pool…* écrit le pool dans un fichier ; *Load a sound
  pool (replaces the pool)…* le recharge, chaque son dans sa case d'origine (les pistes, qui désignent des
  cases, retrouvent leurs sons). Pour garder des jeux de sons d'un morceau à l'autre.
- **Pool par défaut** : *Save the pool as the default of new modules* enregistre le pool actuel comme
  point de départ de tout nouveau SeqFM (fichier `SeqFM_default.sfmpool` du dossier utilisateur de Rack).
  *Forget the default pool (factory sounds)* revient aux sons d'usine. Les modules déjà présents dans des
  patchs gardent leur propre pool.

## 12. Menu du module (clic droit)

| Option | Rôle |
|---|---|
| *Save the sound pool…* | écrit un fichier de pool `.sfmpool` (§ 11.5) |
| *Load a sound pool (replaces the pool)…* | remplace le pool par celui du fichier, chaque son dans sa case |
| *Factory sounds (replaces the pool)* | remplace le pool par les 64 sons d'usine |
| *Save the pool as the default of new modules* | pool de départ des nouveaux modules |
| *Forget the default pool (factory sounds)* | les nouveaux modules repartent des sons d'usine |
| *Rename sound nnn (track X), then Enter* | renomme la case du son de la piste sélectionnée (16 caractères, majuscules) |
| *Quality* | **HQ** (suréchantillonnage ×2, contrôle fin : le défaut) ou **Eco (MetaModule)** : deux fois moins de calcul, aigus un peu moins propres sur les sons très brillants |
| *Clock input* | cadence attendue sur l'entrée CLK : 1/16 (une impulsion par pas) ou 24 PPQN |
| *Clock output* | cadence de la sortie CLK : 1/16 (une impulsion par pas), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Clear track X (patterns and sound)* | efface la piste sélectionnée, comme 1 + A–H |
| *Grid MIDI input* / *Grid MIDI output (LEDs)* | port de la grille, entrée et sortie |
| *Knobs MIDI input* / *Knobs MIDI output (LEDs)* | port du contrôleur de potards, entrée et sortie |
| *Resync controller LEDs* | renvoie toutes les LED (après un rebranchement) |
| *Controller slot (knob template)* | slot 1 à 8 : template d'usine (canal 9 à 16) qui donne les contrôleurs à ce module (§ 3) |
| *Select knob template: factory n (SysEx)* | met le contrôleur de potards sur le template du slot (d'usine 1, canal 9, par défaut) et donne les contrôleurs à ce module |

Les deux entrées alimentent le même tri par canal : si une interface MIDI fusionne les deux contrôleurs,
choisissez-la pour la grille et pour les potards.

## 13. Sorties, horloge et sauvegarde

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

- **Sorties A à H** : le son mono de chaque piste, après le filtre, l'enveloppe et le niveau MIX, avant le
  panoramique. **Une sortie branchée retire sa piste de MAIN** : on peut traiter une piste à part sans la
  retrouver en double dans le mix.
- **CLK** : impulsions de 5 ms au plus, à la cadence choisie (menu *Clock output* ou CLK, page SETUP). **RST** :
  une impulsion à chaque retour au pas 1, en même temps que la première impulsion d'horloge. **RUN** : gate
  haute pendant la lecture.
- **Voix** : une voix par piste, soit 8 voix. Une voix dont le son est fini ne calcule plus rien : le coût
  dépend du nombre de pistes qui sonnent en même temps.
- **Le patch enregistre** : les pas, verrous et patterns, les sons et réglages des pistes (sens de
  lecture, arpégiateur et chaîne compris), le tempo et la
  gamme, le pool de sons, la qualité, les ports MIDI, la piste et la page affichées.

## Annexe : 4ms MetaModule

SeqFM fonctionne de la même façon sur le MetaModule : mêmes contrôleurs, mêmes modes, mêmes pages, même
écran (affiché net quand on ouvre l'écran du module, avec des textes en jaune et orange francs). Les
captures d'écran de ce guide viennent d'ailleurs du MetaModule.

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

### Calcul et polyphonie

- La qualité est **Eco** par défaut (*Quality*) : la voix FM n'est pas suréchantillonnée et les
  enveloppes, LFO et filtres sont recalculés toutes les 32 échantillons.
- **6 voix au plus** sonnent en même temps : les 8 pistes jouent toujours, mais quand une 7e piste
  démarre une note alors que 6 sonnent déjà, la voix la plus faible (enveloppe la plus basse, note déjà
  relâchée de préférence) s'éteint en 2 ms. L'écran SETUP affiche « VOICES SOUNDING n/6 ». Avec des sons
  courts (batterie, basse), la limite ne s'entend pas ; avec des nappes longues (REL = INF), préférez
  des relâchements plus courts.
- Ordre de grandeur : le processeur monte vers 70 % quand plusieurs pistes sonnent en même temps.

### Sons et fichiers

- Le pool voyage dans le patch : un patch préparé dans VCV Rack retrouve tous ses sons sur le MetaModule.
- *Save the sound pool…* et *Load a sound pool…* ouvrent le navigateur de fichiers du MetaModule (carte SD
  `sdc:/` par défaut, clé USB possible).
- Le pool par défaut et le renommage des sons n'existent que dans VCV Rack : préparez et nommez vos sons
  dans Rack, puis enregistrez un fichier de pool ou le patch.

### Potards du MetaModule

Rien à associer : tout se joue sur les deux contrôleurs. Les potards BPM et VOLUME de la façade peuvent
être associés à des potards du MetaModule comme n'importe quel paramètre.
