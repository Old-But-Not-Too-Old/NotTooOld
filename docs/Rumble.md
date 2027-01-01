# RUMBLE — Guide utilisateur

**Module : Rumble** · 28 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · rumble techno pour n'importe quel kick

<p align="center"><img src="img/Rumble_panel.png" alt="Façade de Rumble dans VCV Rack" width="504"></p>

Rumble ajoute à un kick le grondement grave de la techno : ce qui roule entre deux coups, et s'efface quand le kick
frappe. Il le fabrique à partir du kick lui-même, avec une **réverbe** ou un **delay**, ou avec un **synthé** grave qui joue
une ligne de basse. **8 patterns** gardent chacun un son et un fill, à rappeler à la main ou depuis Tape 8.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire l'écran](#lire-lécran)
3. [Les 8 patterns](#les-8-patterns)
4. [Chercher un son : NEW et KEEP](#chercher-un-son--new-et-keep)
5. [Le son](#le-son)
6. [Le duck](#le-duck)
7. [La ligne de basse](#la-ligne-de-basse)
8. [Les fills](#les-fills)
9. [Horloge et départ](#horloge-et-départ)
10. [Entrées et sorties](#entrées-et-sorties)
11. [Menu et presets](#menu-et-presets)
12. [En cas de problème](#en-cas-de-problème)
13. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## Premiers pas

1. Relier la sortie audio du kick à **KICK**, et **MIX** à la table de mixage. MIX contient le kick et le rumble : retirer
   l'ancien câble du kick, sinon il est entendu deux fois.
2. Brancher une horloge en **doubles croches** sur **CLOCK**. Sans elle, le module déduit le tempo des kicks, à raison
   d'un par temps.
3. Appuyer sur les boutons sous l'écran pour écouter les 8 patterns. Chacun démarre à la mesure suivante.
4. Accorder le synthé au kick avec **TUNE**, sur un pattern marqué `SYN`.
5. Appuyer sur **NEW**, sous RUMBLE : un nouveau son arrive à la mesure suivante. S'il plaît, **KEEP** le garde. Sinon,
   NEW encore, ou un clic sur le pattern qui joue pour revenir au son d'avant.

## Lire l'écran

| Zone | Contenu |
|---|---|
| **Première ligne** | Pattern joué, source entendue, groove. Quand on tourne un potard, son nom et sa valeur s'y affichent |
| **Grand graphique** | Une mesure de rumble, double croche par double croche. Repères orange : les temps, où tombe le kick. Courbe blanche : le [duck](#le-duck). Barre verte : la lecture |
| **Tirets en dessous** | La ligne de basse, si la source contient du synthé |
| **Barre horizontale** | Le cycle entre deux fills, une case par mesure. En orange (FILL) ou en rouge (RISE) : le fill |
| **Ligne de texte** | Mesure en cours, ce qui attend (`NEXT P3`, `NEW NEXT BAR`) ou l'essai à garder (`KEEP ?`), et le temps avant le fill |
| **Vignettes** | Les 8 patterns : source principale (`REV`, `DLY`, `SYN`), groove, et un point de couleur s'il y a un fill automatique. Fond vert : joué. Cadre orange : essai en cours |

Un potard qui n'agit pas sur la source entendue le dit après sa valeur : `(NO REVERB)`, `(NO DELAY)`, `(NO SYNTH)`, ou
`(IN FILLS ONLY)`.

## Les 8 patterns

Chaque pattern contient tout le son : source, groove, réglages, duck, ligne de basse et fill. **TUNE**, **LEVEL** et **KICK**
sont communs, pour qu'un changement de pattern ne change ni l'accord ni le mixage.

| Geste | Effet |
|---|---|
| **Clic** (bouton ou vignette) | Joue ce pattern à la mesure suivante. Un second clic annule l'attente |
| **Clic sur le pattern joué** | Abandonne l'essai en cours et revient au son gardé |
| **Appui long** | Copie dans ce pattern **ce qu'on entend**, sans quitter celui qui joue |
| **Glisser une vignette** sur une autre | La copie |

**Un potard tourné est enregistré tout de suite** dans le pattern joué, et les potards se placent d'eux-mêmes quand on en
change. Pour garder une version avant de la modifier, la copier d'abord dans un autre pattern.

### Depuis Tape 8 ou une tension

L'entrée **PAT** suit la même règle que les autres séquenceurs de la collection : **1 V = pattern 1 … 8 V = pattern 8**.
Relier la sortie **PATTERN** de **Tape 8** suffit pour que ses marqueurs changent aussi le rumble.

- Le pattern demandé part **tout de suite**, au début de son cycle de fill, et reste calé sur le kick.
- PAT rappelle toujours la version **gardée** : un essai en cours est abandonné.
- Entre deux changements, on peut choisir un autre pattern à la main. RESET remet celui que PAT demande.

## Chercher un son : NEW et KEEP

Le rumble et son fill se cherchent séparément : on peut garder un bon rumble et continuer à chercher son fill.

| Bouton | Effet |
|---|---|
| **NEW** (RUMBLE) | Tire un nouveau son, joué à la mesure suivante. DUCK AMOUNT, TUNE, les niveaux et le fill ne changent pas |
| **NEW LINE** | Tire seulement une nouvelle ligne de basse |
| **KEEP** (RUMBLE) | Garde le son et la ligne dans le pattern |
| **NEW** (FILL) | Tire un nouveau fill. Le bouton FILL permet de l'entendre sans attendre |
| **KEEP** (FILL) | Garde le fill |

**KEEP est allumé** tant qu'il y a un essai à garder. Pendant un essai du rumble, les potards du son le modifient sans toucher
au pattern : on peut donc le retoucher avant de le garder. AUTO, EVERY et LENGTH, eux, sont toujours enregistrés aussitôt.

**Pour remplir les 8 patterns** : appuyer sur NEW jusqu'à un son qui plaît, puis appui long sur un pattern libre pour
l'y copier, et continuer.

## Le son

**SOURCE** passe de la réverbe au delay, puis au synthé. Entre deux positions, les deux sources se mélangent.

| Commande | Agit sur | Rôle |
|---|---|---|
| **DECAY** | Réverbe | Durée, de 0,4 à 3 s |
| **SIZE** | Réverbe | Taille de l'espace |
| **REPEATS** | Delay | 0 % : répétitions égales. 100 % : chacune est plus faible et plus sombre que la précédente |
| **TONE** | Synthé | De rond (presque un sinus) à riche, pour l'entendre sur de petites enceintes |
| **TUNE** | Synthé | Note de base, de do 0 à do 1. À accorder au kick |
| **DRIVE** | Tout | Saturation |
| **CUTOFF** | Tout | Filtre passe-bas, de 80 à 300 Hz |
| **GATE** | Tout | Longueur de chaque double croche. Plus court : plus haché |

**GROOVE** règle le niveau des 4 doubles croches du temps. Les dessins autour du potard montrent les six formes, et on
passe de l'une à l'autre sans saut :

| Forme | Effet |
|---|---|
| **Flat** | Plein : le rumble roule sans arrêt |
| **Rising** | Monte vers le kick suivant. Le rumble classique |
| **Gallop** | Deuxième et quatrième doubles croches |
| **Syncopated** | Appui sur la troisième |
| **Offbeat** | La troisième seule, à contretemps |
| **End of beat** | Les deux dernières |

**LEVEL** règle le rumble, **KICK** le niveau du kick dans MIX. Le rumble suit le niveau du kick reçu, et les sources sont
ramenées au même volume.

## Le duck

À chaque kick, le volume du rumble tombe, attend un instant, puis remonte : le grave du kick reste net.

| Commande | Rôle |
|---|---|
| **AMOUNT** | De combien il tombe. 100 % : silence sous le kick. 0 % : pas de duck |
| **RELEASE** | Temps de remontée, de 50 à 300 ms. Long, il mange aussi la première double croche |

**Il s'entend surtout avec le groove Flat.** Les autres formes ne jouent rien sur le kick : le duck n'y a presque rien à
baisser, sauf avec un RELEASE long. C'est normal si AMOUNT semble sans effet.

La sortie **DUCK** donne l'enveloppe (10 V sous le kick). Inversée, dans un VCA, elle fait pomper une basse ou une nappe
avec le rumble.

## La ligne de basse

Le synthé joue une ligne d'une mesure, jamais sur le kick. NEW LINE en tire une autre, selon deux réglages qui ne
changent rien à la ligne en cours :

| Commande | Rôle |
|---|---|
| **NOTES** | 0 % : toujours la note de base. Vers 45 % : lignes sages. Au-delà : plus libres |
| **SCALE** | Mineur, phrygien ou pentatonique mineur |

L'entrée **V/OCT** transpose le synthé. Elle est lue à chaque double croche.

## Les fills

Un fill est un passage plus intense à la fin d'un cycle, puis le rumble revient exactement comme avant. Chaque pattern a
le sien.

| Commande | Rôle |
|---|---|
| **AUTO** | *Off*, *Fill*, *Rise*, ou les deux en alternance |
| **EVERY** | Un fill toutes les 1, 2, 4, 8, 16 ou 32 mesures, comptées depuis le départ du pattern |
| **LENGTH** | ½, 1 ou 2 mesures |
| **FILL** | Fill à la main, tant qu'on appuie, même avec AUTO sur *Off* |

- **Fill** : delay et synthé ensemble, avec une ligne propre au fill, plus dense et plus ouverte.
- **Rise** : le rumble en cours s'ouvre peu à peu et se remplit, jusqu'à la fin du cycle.

## Horloge et départ

- **CLOCK branchée** : une impulsion = une double croche. Le menu propose aussi la croche, la noire et 24 PPQN.
- **CLOCK non branchée** : le tempo vient des kicks, un par temps. Pour un kick qui ne tombe pas sur chaque temps,
  brancher CLOCK.
- **RESET** : la double croche suivante est la première de la mesure et du cycle de fill.
- Quand le kick s'arrête, le rumble se tait après environ une seconde et demie.

**Avec Tape 8** : relier **CLK**, **RST** et **PATTERN** à CLOCK, RESET et PAT.

## Entrées et sorties

| Entrées | |
|---|---|
| **KICK** | Audio du kick. Le module y détecte chaque coup |
| **CLOCK** | Horloge |
| **RESET** | Retour au début de la mesure |
| **PAT** | Pattern : 1 V = 1 … 8 V = 8. Agit quand la valeur change, et à chaque RESET |
| **V/OCT** | Transposition du synthé, 1 V/oct |
| **SOURCE** | S'ajoute au potard : 5 V = une source plus loin |
| **CUTOFF** | S'ajoute au potard : 5 V = toute la course |
| **LEVEL** | 0 à 10 V, multiplie le potard |
| **FILL** | Gate : fill tant qu'il est haut |

| Sorties | |
|---|---|
| **DUCK** | Enveloppe du duck, 0 à 10 V |
| **RUMBLE** | Le rumble seul, pour le traiter à part |
| **MIX** | Kick et rumble |

## Menu et presets

- *CLOCK input: one pulse is* : double croche (défaut), croche, noire, 24 PPQN.
- **Presets d'usine** : 13 sons. Un preset se charge dans le **pattern joué** ; les sept autres, TUNE et les niveaux ne
  changent pas.
- **Initialize** remet les 8 patterns de départ.

## En cas de problème

| Symptôme | Cause probable |
|---|---|
| Pas de rumble (`WAITING FOR KICK`) | Rien n'arrive sur KICK, ou CLOCK est branchée mais l'horloge ne tourne pas |
| Le rumble tombe à côté | L'horloge n'envoie pas des doubles croches : régler *CLOCK input* dans le menu. Sans horloge : le kick n'est pas à la noire |
| Le kick est trop fort ou creux | Il est entendu deux fois : n'utiliser que MIX, ou RUMBLE avec le kick direct |
| On n'entend rien sur de petites enceintes | Le rumble est très grave : monter CUTOFF et DRIVE, ou TONE avec le synthé |
| AMOUNT ne change rien | Le groove ne joue rien sur le kick : voir [Le duck](#le-duck) |
| NEW LINE ne change rien | SOURCE ne contient pas de synthé |
| Un son trouvé avec NEW a disparu | Le pattern a changé avant KEEP |

## Annexe : 4ms MetaModule

Rumble existe aussi pour le 4ms MetaModule, avec les mêmes sons et les mêmes réglages.

<p align="center"><img src="img/Rumble_mm_play.png" alt="Écran de Rumble sur le MetaModule" width="480"></p>

Capture du simulateur du MetaModule. Pour afficher l'écran seul, en grand : dans la liste des éléments du module,
**Displays > Display 0**.

- **Potards conseillés** pour un knobset de jeu : SOURCE, GROOVE, DECAY, DRIVE, CUTOFF, GATE, DUCK RELEASE, LEVEL.
- **Boutons conseillés** (contrôleur MIDI ou boutons associés) : les 8 patterns, NEW, KEEP et FILL. L'appui long fonctionne
  aussi ; glisser une vignette n'existe que dans VCV Rack.
- Un changement de pattern déplace les potards **du module**. Un potard du MetaModule associé à l'un d'eux reste
  physiquement où il était : au premier mouvement, il reprend la main.
