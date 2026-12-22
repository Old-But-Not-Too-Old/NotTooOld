# GRIDTRIG — Guide utilisateur

**Module : GridTrig** · 6 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · séquenceur de déclenchements

<p align="center"><img src="img/GridTrig_panel.png" alt="Façade de GridTrig dans VCV Rack" width="108"></p>

GridTrig est un séquenceur de déclenchements (trigs) à **8 pistes de 64 pas**, pensé pour les percussions
et les rythmes. Il n'a aucun potard : **tout se joue sur une grille MIDI 8 × 8** à LED bicolores, du type
Novation Launchpad Mini (première génération). La grille affiche les pas de la piste choisie, et le
module allume lui-même chaque LED en rouge, vert ou orange pour montrer ce qui joue et ce qui est réglé.

Au programme :

- 8 sorties de gate, une par piste, chacune avec sa propre longueur de boucle (polymétrie) et sa vitesse ;
- deux **patterns A et B** par piste, qui s'enchaînent à la fin de la boucle ;
- un mode **Fill** : des pas qui ne jouent que lorsqu'on tient le Fill, d'autres qui se taisent ;
- **swing** par piste, **ratchets** (×2 à ×4), **probabilité** et **conditions** par pas ;
- remplissage **euclidien**, rotation, pas et gates aléatoires, solo et mute.

## 1. Façade

| Élément | Rôle |
|---|---|
| **CLOCK** | Horloge : une impulsion par pas (seuil 1 V) |
| **RESET** | Front montant : l'impulsion d'horloge suivante joue le premier pas de chaque piste |
| **LED MIDI** | Clignote à chaque message reçu du contrôleur |
| **GATES A à H** | Une sortie 0 / 10 V par piste, avec sa LED |

## 2. Mise en route

1. **Branchez le contrôleur** en USB, puis ajoutez GridTrig. Le module choisit tout seul le premier
   périphérique MIDI dont le nom contient « Launchpad », en entrée et en sortie. Pour un autre
   contrôleur, choisissez-le dans le menu du module (clic droit) : *Controller MIDI input* et
   *Controller MIDI output (LEDs)*.
2. **Branchez une horloge** sur CLOCK, à raison d'**une impulsion par pas** (par exemple des doubles
   croches), et si possible un reset sur RESET.
3. **Branchez GATE A** sur un module de percussion.
4. **Appuyez sur des pads** : ils s'allument en vert, ce sont les pas actifs de la piste A. La tête de
   lecture, rouge, parcourt la grille de gauche à droite et de haut en bas.
5. Appuyez sur **B** (à droite de la grille) pour passer à la piste B, et ainsi de suite.

Si les LED ne correspondent plus à l'état du module (contrôleur débranché puis rebranché), elles se
remettent d'elles-mêmes en quelques secondes ; *Resync controller LEDs*, dans le menu, les redessine
tout de suite.

## 3. Le contrôleur

<p align="center"><img src="img/GridTrig_fr_controller.svg" alt="Le contrôleur : boutons 1 à 8 en haut, grille de 64 pas, boutons A à H à droite" width="760"></p>

- **La grille** montre les **64 pas de la piste sélectionnée**, dans l'ordre de lecture : pas 1 à 8 sur la
  première rangée, 9 à 16 sur la deuxième, etc.
- **Les boutons A à H** sont les 8 pistes. Leur rôle dépend du mode (sélectionner, changer de pattern,
  solo, mute…).
- **Les boutons 1 à 8** ont deux usages :
    - **appui bref** (moins de 0,4 s, sans toucher à rien d'autre) : choisit un **mode** ;
    - **maintenu** : sert de **modificateur** le temps du maintien (par exemple 1 maintenu + pads = plage
      de lecture).

Les LED utilisent trois couleurs, rouge, vert et orange, chacune en **plein** ou **faible**. Certaines
**clignotent** : elles sont dessinées à moitié dans les figures de ce guide.

## 4. Pistes, pas et patterns

Chaque **piste** a deux **patterns**, A et B ; un seul joue à la fois. Un pattern contient :

- **64 pas**, chacun avec son **état** (voir ci-dessous), sa **longueur de gate** (10 à 100 %, 50 % par
  défaut), sa **condition** (jouer à chaque boucle, ou une boucle sur 2, 3 ou 4), sa **probabilité** (20 à
  100 %) et son **ratchet** (1 à 4 déclenchements dans le pas) ;
- sa **plage de lecture** : un pas de début et un pas de fin (1 et 64 par défaut). La piste boucle sur
  cette plage ; des pistes de longueurs différentes se décalent les unes par rapport aux autres
  (polymétrie).

Sont propres à la piste, et communs à A et B : la **vitesse**, le **swing**, le **solo** et le **mute**.

Un pas a quatre **états**, selon qu'il joue en temps normal et quand la piste est **en Fill** :

| État | Joue normalement | Joue en Fill |
|---|---|---|
| éteint | non | non |
| **PAS** | oui | oui |
| **FILL** | non | oui |
| **SANS FILL** | oui | non |

Un pas est dit **actif** s'il joue normalement (PAS ou SANS FILL). Toutes les éditions portent sur le
**pattern en cours de lecture** de la piste.

## 5. Les modes (boutons 1 à 8)

<p align="center"><img src="img/GridTrig_fr_modes.svg" alt="Les huit modes et la couleur de leur bouton" width="800"></p>

Un appui bref sur un bouton 1 à 8 choisit son mode ; **un seul mode est actif à la fois** et son bouton
est allumé dans sa couleur. Un nouvel appui bref sur le bouton du mode actif ramène au mode **PAS**.
Les gestes avec un bouton maintenu ([section 6](#6-gestes-avec-un-bouton-maintenu)) fonctionnent dans
tous les modes.

| Bouton | Mode | Les pads… | Les boutons A–H… |
|---|---|---|---|
| 1 | **PAS** (au démarrage) | activent / désactivent les pas | sélectionnent la piste |
| 2 | **FILL** | règlent les pas de Fill | maintenus : mettent la piste en Fill ; appui bref : sélection |
| 3 | **PATTERN** | comme en mode PAS | font passer la piste de A à B ou de B à A, et l'affichent |
| 4 | **VITESSE** | règlent vitesse et swing | sélectionnent la piste |
| 5 | **RATCHET** | règlent les ratchets | sélectionnent la piste |
| 6 | **GATE** | règlent les longueurs de gate | sélectionnent la piste |
| 7 | **SOLO** | comme en mode PAS | mettent en solo / retirent le solo |
| 8 | **MUTE** | comme en mode PAS | mutent / démutent |

Un pad agit **au relâchement** (sauf en mode VITESSE, où il agit à l'appui) : cela permet de le
maintenir pour régler le pas ([section 7](#7-régler-un-pas-pad-maintenu)).

### 5.1 PAS (bouton 1)

<p align="center"><img src="img/GridTrig_fr_view_steps.svg" alt="Mode PAS : couleurs de la grille et des boutons A à H" width="720"></p>

- Un pad allume (vert) ou éteint le pas. Un pas FILL sur lequel on appuie devient un pas PAS.
- Le **début** et la **fin** de la plage sont toujours visibles : rouges s'ils sont actifs, orange sinon.
  Les pas hors plage sont éteints.
- Un pas actif avec une condition ou une probabilité est en **vert faible**.
- La **tête de lecture** est rouge sur un pas inactif, orange sur un pas actif.
- Les pas FILL n'apparaissent pas dans ce mode.

### 5.2 FILL (bouton 2)

<p align="center"><img src="img/GridTrig_fr_view_fill.svg" alt="Mode FILL : couleurs des quatre états de pas" width="720"></p>

- Un pad sur un pas éteint en fait un pas **FILL** (orange), et inversement.
- Un pad sur un pas actif en fait un pas **SANS FILL** (rouge faible) : il se taira pendant le Fill.
  Nouvel appui : il redevient PAS.
- **Maintenir un bouton A–H** met cette piste en Fill **immédiatement**, tant qu'il est tenu ; plusieurs
  pistes à la fois sont possibles. Le bouton clignote en orange.
- **Un appui bref** sur A–H (moins de 0,4 s) sélectionne la piste. S'il tombe un pas de Fill pendant ce
  bref appui, il joue.

Voir aussi [Fill](#82-fill) pour les autres façons de lancer un Fill.

### 5.3 PATTERN (bouton 3)

- Appuyer sur un bouton A–H **sélectionne la piste** (la grille l'affiche) et lui fait **changer de
  pattern** au relâchement : A → B ou B → A.
- Les boutons appuyés **ensemble** forment un groupe : toutes les pistes du groupe changent quand on lâche
  le dernier bouton.
- Le changement a lieu **à la fin de la boucle** de la piste (voir [Patterns A et B](#81-patterns-a-et-b)).
  En attendant, le bouton clignote entre vert et orange.
- Couleurs de A–H : **vert** = pattern A joué, **orange** = pattern B joué ; la piste affichée clignote
  dans sa couleur.

### 5.4 VITESSE (bouton 4)

<p align="center"><img src="img/GridTrig_fr_menu_rate.svg" alt="Menu vitesse et swing" width="760"></p>

La grille devient le menu de vitesse et de swing de la piste sélectionnée ; les boutons A–H changent de
piste sans quitter le menu.

- **Rangée 1** : ÷8, ÷4, ÷3, ÷2, **×1**, ×2, ×3, ×4.
- **Rangée 2** : ×2/3, ×3/4, ×3/2, ×4/3.
- **Rangée 4** : swing de la piste, de 50 % (aucun) à 75 %.
- **Rangée 5** : le même swing pour les 8 pistes ; la valeur est en rouge si toutes les pistes l'ont.

Le même menu s'affiche le temps d'un maintien du bouton 4, sans changer de mode. Détails dans
[Vitesse et swing](#83-vitesse-et-swing).

### 5.5 RATCHET (bouton 5)

<p align="center"><img src="img/GridTrig_fr_view_ratchet.svg" alt="Mode RATCHET : couleurs de ×1 à ×4" width="720"></p>

Un pad sur un pas qui joue (normalement ou en Fill) fait tourner son ratchet : ×1 → ×2 → ×3 → ×4 → ×1.
Un pas ×3 donne trois déclenchements rapprochés dans la durée du pas. Les pas éteints ne réagissent pas.

### 5.6 GATE (bouton 6)

<p align="center"><img src="img/GridTrig_fr_view_gate.svg" alt="Mode GATE : couleurs des longueurs de gate" width="720"></p>

Un pad sur un pas qui joue fait tourner sa longueur de gate : 20 → 40 → 60 → 80 → 100 → 20 %. La couleur
montre le niveau de 20 % le plus proche (la valeur par défaut, 50 %, s'affiche comme 60 %). Les pas
éteints ne réagissent pas.

### 5.7 SOLO et MUTE (boutons 7 et 8)

- Un bouton A–H met la piste en solo (mode SOLO) ou la mute (mode MUTE), ou l'inverse si elle l'était
  déjà, **au relâchement**.
- Les boutons appuyés **ensemble** forment un groupe : chaque piste du groupe bascule quand on lâche le
  dernier bouton. Pratique pour couper ou rétablir plusieurs pistes exactement en même temps.
- Une piste ne peut pas être à la fois en solo et mutée : la mettre en solo retire son mute, et
  inversement.
- S'il y a au moins un solo, seules les pistes en solo jouent.
- Dans ces deux modes, A–H ne sélectionnent pas de piste : passez dans un autre mode pour cela. Les pads
  éditent toujours la piste sélectionnée.

### 5.8 Les boutons A–H selon le mode

<p align="center"><img src="img/GridTrig_fr_tracks.svg" alt="Couleurs des boutons A à H dans chaque mode" width="820"></p>

## 6. Gestes avec un bouton maintenu

On **maintient** un bouton (en blanc dans les figures), **puis** on appuie sur les autres (en bleu).
L'ordre compte : **bouton puis pad** = modificateur ; **pad puis bouton** = réglage du pas
([section 7](#7-régler-un-pas-pad-maintenu)).

<p align="center"><img src="img/GridTrig_fr_gestures_held.svg" alt="Gestes avec les boutons 1, 2 et 3 maintenus" width="840"></p>

<p align="center"><img src="img/GridTrig_fr_gestures_held2.svg" alt="Gestes avec les boutons 4 à 8 maintenus, et avec un bouton A à H maintenu" width="840"></p>

| Geste | Action |
|---|---|
| **1** + 1er pad | Pas de **début** de la plage. Si la fin était avant, elle suit |
| **1** + pads suivants | Pas de **fin** ; s'il est avant le premier pad, les deux sont inversés. Pour ne changer que la fin : 1 + pas de début actuel, puis la nouvelle fin |
| **1** + A–H | **Réinitialise la piste** : patterns A et B effacés, plage 1–64, pattern A, solo et mute retirés, vitesse ×1, swing 50 %. La lecture continue à sa place |
| **1** puis **2** | **Fill continu** sur toutes les pistes : marche / arrêt |
| **2** + pad n | **Euclidien** : n pas répartis le plus régulièrement possible sur la plage, le premier sur le pas de début. En mode FILL, écrit des pas de Fill sur les pas libres |
| **2** + **1** / **2** + **3** | **Rotation** des pas de la plage d'un pas vers la gauche / la droite, avec tous leurs réglages |
| **2** + A–H | **Fill temporaire** sur ces pistes, jusqu'au relâchement de 2 |
| **3** + pads | **Menu des patterns** ([section 8.1](#81-patterns-a-et-b)) |
| **3** + A–H | Marque les pistes (un nouvel appui démarque) ; elles changent de pattern au relâchement de 3 |
| **4** + pads | Menu **vitesse et swing**, le temps du maintien |
| **4** + A–H | Choisit la piste réglée dans le menu |
| **5** + A–H | **Longueurs de gate aléatoires** (10 à 100 %) sur les 64 pas |
| **6** + A–H | **Pas aléatoires** : chaque pas actif avec une chance sur trois environ (en mode FILL : pas de Fill) |
| **7** + A–H | Marque les pistes ; solo / fin de solo au relâchement de 7 |
| **8** + A–H | Marque les pistes ; mute / démute au relâchement de 8 |
| A–H + **4** | Vitesse ×1 |
| A–H + **5** | Longueurs de gate fixes, 50 % |

- Un bouton maintenu ne change pas la piste sélectionnée quand on appuie sur A–H (sauf 4).
- Attention à l'ordre : **1 puis 2** lance le Fill continu, **2 puis 1** fait une rotation.
- « A–H + 4 » et « A–H + 5 » ne marchent que dans les modes où A–H sélectionnent (PAS, VITESSE, RATCHET,
  GATE), pour éviter les fausses manœuvres en mode MUTE ou SOLO.
- Le remplissage euclidien est ponctuel : il réécrit les pas, qu'on retouche ensuite à la main ; il n'est
  pas recalculé si la plage change.

## 7. Régler un pas (pad maintenu)

<p align="center"><img src="img/GridTrig_fr_gestures_pad.svg" alt="Gestes avec un pad maintenu" width="840"></p>

On maintient un pad, **puis** on appuie sur un bouton :

| Geste | Action |
|---|---|
| pad + **1** à **5** | **Probabilité** que le pas joue : 20, 40, 60, 80, 100 %. Le pas joue alors à chaque boucle |
| pad + **6**, **7**, **8** | **Condition** : le pas joue une boucle sur 2, 3 ou 4 (probabilité remise à 100 %). La même condition à nouveau : chaque boucle |
| pad + A–H | **Empiler** : même action qu'un appui sur ce pad, mais sur la piste A–H, sans la sélectionner. Pour poser un pas sur plusieurs pistes d'un coup |

<p align="center"><img src="img/GridTrig_fr_step_edit.svg" alt="Pad maintenu : les boutons 1 à 8 et A à H montrent les réglages du pas" width="760"></p>

- Après **0,3 s** de maintien (ou dès qu'on presse un bouton), les boutons 1 à 8 montrent le réglage du
  pas : la probabilité en orange, ou la condition en rouge. Les boutons A–H montrent les pistes qui ont
  ce pas. Un appui bref sur un pad ne change donc rien à ces LED.
- Probabilité et condition s'excluent : un pas a l'une ou l'autre.
- L'action « empiler » suit le mode : en mode FILL, elle pose un pas de Fill ; en mode RATCHET, elle fait
  tourner le ratchet, etc.
- Un pad maintenu puis relâché sans appuyer sur un bouton agit normalement.

## 8. Détails

### 8.1 Patterns A et B

<p align="center"><img src="img/GridTrig_fr_menu_pattern.svg" alt="Menu des patterns" width="760"></p>

Le **menu des patterns** s'affiche tant que le bouton 3 est maintenu :

| Pad | Action |
|---|---|
| **A** (pad 1) | Toutes les pistes passent en A |
| **B** (pad 2) | Toutes les pistes passent en B |
| **C1** (pad 57) | Copie le pattern joué de la piste sélectionnée dans son autre pattern |
| **C8** (pad 58) | Même copie pour les 8 pistes |
| **X** (pad 64) | Efface l'autre pattern de la piste sélectionnée |

- Un changement de pattern a lieu quand la piste **revient à son pas de début** : la boucle en cours se
  termine, puis le nouveau pattern part de son propre début. Pas de rupture de rythme.
- Les conditions repartent de zéro : la première boucle du nouveau pattern joue toutes ses conditions.
- Après un reset, ou avant la première horloge, le changement est immédiat.
- Demander deux fois le changement avant la fin de la boucle l'annule.
- Le bouton 3 clignote tant qu'un changement est en attente.

**Exemple** : construisez A ; maintenez 3 et appuyez sur C1 (copie dans B) ; maintenez 3, appuyez sur la
piste, lâchez 3 : B part à la fin de la boucle, et vous le modifiez en l'écoutant.

### 8.2 Fill

Une piste est en Fill quand l'une de ces commandes est active :

- **mode FILL**, bouton A–H maintenu (cette piste) ;
- **2 maintenu + A–H** (ces pistes, jusqu'au relâchement de 2), dans n'importe quel mode ;
- **1 puis 2** : Fill continu sur toutes les pistes, jusqu'au prochain 1 puis 2.

En Fill, une piste joue ses pas PAS et FILL et se tait sur ses pas SANS FILL. Le passage en Fill agit dès
le pas suivant. Le bouton 2 clignote dès qu'une piste est en Fill.

### 8.3 Vitesse et swing

- **Vitesse** : une piste joue **p pas toutes les q impulsions** d'horloge, régulièrement répartis.
  ÷4 joue un pas toutes les 4 horloges, ×3/2 trois pas toutes les deux horloges. Les pistes lentes
  restent calées sur les autres : une piste ÷4 joue aux horloges 1, 5, 9… comptées depuis le reset.
  Un changement de vitesse prend effet au groupe d'horloges suivant.
- **Swing** : un pas sur deux est retardé. À 75 %, il est joué à mi-chemin entre sa place et le pas
  suivant. Pour une piste ×1, le swing suit l'horloge : toutes les pistes à la même vitesse swinguent
  ensemble, même avec des longueurs impaires. Une piste ×2 swingue en subdivisions deux fois plus fines.
  La gate et les ratchets d'un pas suivent sa durée réelle (plus longue pour le premier pas de la paire,
  plus courte pour le second).

### 8.4 Ratchets, gates, probabilité, conditions

- Un pas **×N** donne N déclenchements régulièrement répartis sur sa durée ; chacun dure la longueur de
  gate du pas, divisée par N.
- La **longueur de gate** est une fraction de la durée du pas (période d'horloge, vitesse et swing
  compris). Deux pas consécutifs à 100 % sont séparés par un creux de 1 ms, pour que le module suivant
  voie deux déclenchements.
- La **probabilité** est tirée à chaque passage ; la **condition** compte les boucles de la piste depuis
  le reset (ou le dernier changement de pattern). Une condition « une boucle sur 2 » joue à la 1re, la
  3e, la 5e boucle…
- Condition et probabilité valent pour le pas entier, ratchets compris.

### 8.5 Horloge et reset

- CLOCK attend **une impulsion par pas** à la vitesse ×1. Le module mesure la période entre deux
  impulsions pour régler la durée des gates, des ratchets et du swing ; tant qu'il n'a pas vu deux
  impulsions, il prend 0,125 s.
- Après un front sur RESET, l'impulsion d'horloge suivante joue le **premier pas** de chaque piste. Les
  changements de pattern en attente sont appliqués tout de suite.
- Si on raccourcit la plage pendant la lecture et que la tête se retrouve en dehors, la piste repart du
  pas de début.

## 9. Menu et sauvegarde

Menu du module (clic droit) :

| Entrée | Rôle |
|---|---|
| **Controller MIDI input** | Pilote et périphérique MIDI d'où viennent les appuis (tous les canaux) |
| **Controller MIDI output (LEDs)** | Pilote et périphérique MIDI vers lequel partent les LED (canal 1) |
| **Resync controller LEDs** | Redessine toutes les LED du contrôleur |

- Sont enregistrés avec le patch : les deux patterns de chaque piste, le pattern joué, la vitesse, le
  swing, le solo et le mute, la piste sélectionnée et les ports MIDI.
- Ne sont pas enregistrés : le mode (le module démarre en mode PAS), le Fill et les changements de
  pattern en attente.
- *Initialize* (menu du module) efface toutes les pistes.
- Le module n'envoie que les LED qui changent, au plus une toutes les 2 ms (le débit que le contrôleur
  accepte), et renvoie aussi une LED toutes les 50 ms pour retrouver l'affichage après un rebranchement.

## Annexe : 4ms MetaModule

GridTrig fonctionne de la même façon sur le MetaModule : même grille, mêmes modes, mêmes couleurs (c'est
le module qui envoie les couleurs, pas les associations MIDI du MetaModule).

- **Branchement** : le contrôleur se branche sur le port USB du MetaModule.
- **Ports MIDI** : dans le menu du module, choisissez l'entrée (*USB*, *TRS*, *DIN5* ou *All ports*)
  et la sortie des LED. Le choix automatique du contrôleur n'existe que dans VCV Rack : préparez le patch
  dans Rack ou réglez les ports sur le MetaModule.
- **Patch** : les pas, patterns et réglages enregistrés dans VCV Rack sont repris tels quels.
- **Pas de potard** : il n'y a rien à associer aux potards du MetaModule, tout se joue sur le contrôleur.
