# NEVERB — Guide utilisateur

**Module : Neverb** · 22 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · réverbe stéréo classique à huit scènes

<p align="center"><img src="img/Neverb_panel.png" alt="Façade de Neverb dans VCV Rack" width="396"></p>

Neverb est une réverbe stéréo **simple et musicale**, pour tous les usages : percussions, séquences, nappes et drones. Un
seul espace, continu, de la petite pièce au hall sans fin. Un **filtre d'entrée** choisit la plage de fréquences qui
réverbère, **FREEZE** tient la queue aussi longtemps qu'on veut, et l'écran montre comment le son s'éteint, grave et aigu.
**8 scènes** gardent chacune leurs réglages, à rappeler à la main ou depuis Tape 8.

## Sommaire

1. [Premiers pas](#premiers-pas)
2. [Lire l'écran](#lire-lécran)
3. [INPUT : ce qui réverbère](#input--ce-qui-réverbère)
4. [SPACE : l'espace](#space--lespace)
5. [TONE et MOTION : la couleur et le mouvement](#tone-et-motion--la-couleur-et-le-mouvement)
6. [OUT : le dosage](#out--le-dosage)
7. [FREEZE](#freeze)
8. [Les 8 scènes](#les-8-scènes)
9. [Recettes](#recettes)
10. [Entrées et sorties](#entrées-et-sorties)
11. [Menu et presets](#menu-et-presets)
12. [En cas de problème](#en-cas-de-problème)
13. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

## Premiers pas

1. Relier une source à **IN L**, et à **IN R** si elle est stéréo. Relier **OUT L** et **OUT R** à la table de mixage.
2. Tourner **DECAY** : la queue s'allonge, à l'oreille et à l'écran.
3. Monter **LOW CUT** vers 300 Hz : les graves ne réverbèrent plus, le son direct garde les siens.
4. Appuyer sur les boutons **1 à 8**, sous l'écran : chacun rappelle une autre scène, du petit studio à la cathédrale.
5. Jouer un accord, puis appuyer sur **FREEZE** : la réverbe reste suspendue, et on peut jouer par-dessus.

## Lire l'écran

Le **temps** va de gauche à droite, les **fréquences** de bas en haut.

| Élément | Signification |
|---|---|
| **Barre blanche à gauche** | Le son direct (presque éteinte quand MIX est à 100 %) |
| **Traits verticaux clairs** | Les premières réflexions |
| **Bandes de couleur** | La queue : des graves en orange aux aigus en bleu. Chaque bande **s'amincit** en s'éteignant |
| **En haut** | Scène, DECAY (ou `FREEZE`), et la durée affichée ou, avec une horloge, le tempo |
| **En bas** | Plage du filtre d'entrée, PRE-DELAY, SIZE. Quand on tourne un potard : son nom et sa valeur. Quand on rappelle une scène : son numéro |

Le début est **élargi**, pour que PRE-DELAY et les réflexions restent lisibles même avec une longue queue. Les lignes
verticales sombres marquent 10, 30, 100 et 300 ms, puis 1, 3, 10 et 30 s.

Une **attaque** parcourt la queue de gauche à droite ; un son tenu l'allume sur toute sa longueur.

## INPUT : ce qui réverbère

| Commande | Rôle |
|---|---|
| **LOW CUT** | Retire les graves envoyés à la réverbe, de 20 Hz à 2 kHz |
| **HIGH CUT** | Retire les aigus envoyés à la réverbe, de 300 Hz à 18 kHz. À fond à droite (`open`), le filtre est hors circuit |

Ces filtres (12 dB par octave) ne touchent **que la réverbe** : le son direct reste intact. C'est le premier réglage à faire
quand un mixage devient confus : un LOW CUT entre 150 et 300 Hz dégage le kick et la basse.

<p align="center"><img src="img/Neverb_lowcut.png" alt="Écran : LOW CUT haut, les bandes du bas disparaissent" width="48%"> <img src="img/Neverb_highcut.png" alt="Écran : HIGH CUT bas, les bandes du haut disparaissent" width="48%"></p>

*Le même hall. À gauche, LOW CUT vers 800 Hz : il n'y a plus de bandes graves. À droite, HIGH CUT à 1,5 kHz : les aigus s'effacent.*

## SPACE : l'espace

| Commande | Rôle |
|---|---|
| **PRE-DELAY** | Silence entre le son direct et la réverbe, de 0 à 500 ms. Quelques dizaines de millisecondes détachent le son de sa réverbe |
| **SIZE** | Taille du lieu, de la petite pièce à la cathédrale |
| **DECAY** | Durée de la queue dans le médium, de 0,2 à 20 s |
| **DIFFUSION** | Basse : des échos distincts, granuleux. Haute : une queue lisse dès le début |

**SIZE et DECAY sont indépendants** : changer la taille ne change pas la durée. Une petite pièce à longue queue sonne dense
et colorée, un grand lieu à queue courte reste aéré. Seule limite : en dessous d'une seconde environ, un DECAY court
rétrécit aussi le lieu, sinon il ne resterait rien à entendre.

<p align="center"><img src="img/Neverb_diffusion.png" alt="Écran : DIFFUSION à zéro, le début de la queue est découpé" width="480"></p>

*DIFFUSION à 0 et SIZE à 100 % : le début de la queue est découpé en échos séparés.*

### PRE-DELAY en rythme

**Avec une horloge** sur **CLOCK**, PRE-DELAY choisit une division :

0 · 1/64 · 1/32T · 1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8

**D** = pointée (*dotted*), **T** = triolet. À tempo lent, une division de plus de 500 ms est divisée par deux, pour rester
dans le rythme. À la double croche (`1/16`), la réverbe répond entre les notes au lieu de les couvrir.

<p align="center"><img src="img/Neverb_clock.png" alt="Écran : horloge branchée, PRE-DELAY à la double croche" width="480"></p>

*Une horloge à 138 BPM, PRE-DELAY à 1/16 : la réverbe commence une double croche après le son.*

## TONE et MOTION : la couleur et le mouvement

| Commande | Rôle |
|---|---|
| **DAMP** | Les aigus s'éteignent plus vite, jusqu'à dix fois. 0 : lieu brillant, carrelé. Haut : tentures et bois |
| **BASS** | Durée des graves par rapport à DECAY, de × 0,5 à × 2. Au centre : la même |
| **MOD** | Ondulation lente de la queue. Un peu : plus de vie. Beaucoup : un chœur, pour les nappes |

<p align="center"><img src="img/Neverb_damp.png" alt="Écran : DAMP et BASS à fond, les graves durent bien plus que les aigus" width="480"></p>

*DAMP et BASS à fond : les aigus meurent tout de suite, les graves durent deux fois plus que le médium.*

**DAMP ou HIGH CUT ?** HIGH CUT retire les aigus dès le départ. DAMP les laisse entrer, puis les éteint peu à peu :
l'attaque de la réverbe reste claire.

## OUT : le dosage

| Commande | Rôle |
|---|---|
| **EARLY / LATE** | À gauche, seulement les premières réflexions : elles placent le son dans une pièce sans l'allonger. À droite, seulement la queue |
| **WIDTH** | Largeur de la réverbe seule : 0 % en mono, 100 % normale, 200 % élargie |
| **MIX** | Son direct et réverbe. À 100 %, il ne reste que la réverbe : c'est le réglage pour un départ d'effet (*send*) d'une table de mixage |

Le niveau est compensé selon DECAY : une longue queue ne déborde pas.

## FREEZE

Le bouton **FREEZE**, ou une gate sur l'entrée **FREEZE**, tient la queue **sans perte de niveau**, aussi longtemps
qu'on veut. Elle continue d'évoluer doucement, sans boucle marquée.

<p align="center"><img src="img/Neverb_freeze.png" alt="Écran en FREEZE : les bandes ne s'amincissent plus" width="480"></p>

*En FREEZE, les bandes ne s'amincissent plus et virent au bleu glacé.*

- **On joue par-dessus** : le son direct et les premières réflexions passent toujours, mais la queue gelée n'accepte plus
  rien. Avec EARLY / LATE à fond à droite, il n'y a plus de premières réflexions : seul le son direct passe.
- **Restent actifs** : EARLY / LATE, WIDTH et MIX, ainsi que LOW CUT, HIGH CUT et PRE-DELAY pour les réflexions du
  nouveau son.
- **Attendent le dégel** : SIZE, DECAY, DAMP, BASS et MOD, même en changeant de scène.
- FREEZE ne fait pas partie des scènes. S'il ne se passe rien au moment du gel, il n'y a rien à tenir : les bandes restent
  sombres.

## Les 8 scènes

Une scène contient tous les réglages sauf **MIX**, commun aux huit pour qu'un changement de scène ne dérègle pas le mixage,
et FREEZE.

| Geste | Effet |
|---|---|
| **Appui court** sur 1 à 8 | Rappelle la scène, au relâchement du bouton |
| **Appui long** | Copie les réglages actuels dans cette scène, sans quitter celle qui joue |

Le bouton vert est celui de la scène jouée. **Un potard tourné est enregistré tout de suite** dans cette scène, et les
potards se placent d'eux-mêmes quand on en change. Pour garder une version avant de la modifier, la copier d'abord dans une
autre scène.

Au changement, **la queue en cours continue** et prend les réglages de la nouvelle scène.

Un module neuf contient :

| Scène | DECAY | Caractère |
|---|---|---|
| **1 · Hall** | 3 s | Grand hall, pour tout |
| **2 · Small Room** | 0,5 s | Petite pièce : de la présence, presque pas de queue |
| **3 · Drum Room** | 0,9 s | Pièce vive pour percussions |
| **4 · Chamber** | 1,6 s | Chambre chaude |
| **5 · Plate** | 2,2 s | Dense et brillante, presque sans premières réflexions |
| **6 · Cathedral** | 7 s | Immense, aux graves longs |
| **7 · Dark Drone** | 14 s | Sombre et mouvante, pour sons tenus |
| **8 · Air** | 4 s | Seuls les aigus réverbèrent |

### Depuis Tape 8 ou une tension

Entrée **SCENE** : **1 V = scène 1 … 8 V = scène 8**. Relier la sortie **PATTERN** de **Tape 8** suffit pour que ses
marqueurs changent aussi la réverbe.

Une nouvelle valeur agit tout de suite. Entre deux changements, on peut choisir une autre scène à la main.

## Recettes

| Usage | Réglages |
|---|---|
| **Percussions dans une pièce** | Scène 3, EARLY / LATE vers 40 / 60, MIX 20 % |
| **Réverbe qui ne gêne pas la basse** | LOW CUT 250 à 400 Hz, BASS sous le centre |
| **Réverbe en contretemps** | Horloge sur CLOCK, PRE-DELAY 1/16, DECAY vers 1 s, EARLY / LATE à droite |
| **Nappe à partir d'un accord** | DECAY 6 s, MOD 60 %, WIDTH 150 %, puis FREEZE pour changer d'accord par-dessus |
| **Halo au-dessus d'un drone** | Scène 8 : le grave reste net, les aigus flottent |
| **Brume grave** | HIGH CUT 450 Hz, BASS × 1,5, DECAY 8 s |

**À moduler** : une gate sur **FREEZE** pour tenir la fin d'une phrase ; un LFO lent sur **HI CUT** pour ouvrir et fermer la
réverbe ; une séquence sur **DECAY** pour n'allonger que certains coups.

## Entrées et sorties

| Entrées | |
|---|---|
| **IN L**, **IN R** | Audio. Sans IN R, la gauche sert des deux côtés |
| **CLOCK** | Horloge, pour PRE-DELAY. Si elle s'arrête, le dernier tempo est gardé |
| **SCENE** | 1 V = scène 1 … 8 V = scène 8. Agit quand la valeur change |
| **FREEZE** | Gate : la queue est tenue tant qu'elle est haute. S'ajoute au bouton |
| **LO CUT**, **HI CUT**, **SIZE**, **DECAY**, **MIX** | S'ajoutent au potard : −5 à +5 V couvrent sa course entière, et 1 V en vaut un dixième |

| Sorties | |
|---|---|
| **OUT L**, **OUT R** | Son direct et réverbe, selon MIX |

En bypass, les entrées passent directement vers les sorties.

## Menu et presets

- *CLOCK input: one pulse is* : double croche (défaut), croche, noire, 24 PPQN.
- *Clear the reverb* : efface la queue en cours, même gelée.
- **Presets d'usine** : 16, les huit scènes de départ et huit autres sons. Un preset se charge dans la **scène jouée**,
  sans toucher aux sept autres. Ils ne changent ni MIX, ni FREEZE, ni le menu : on peut les essayer en insert comme en
  départ d'effet. *Sixteenth Behind* est prévu pour une horloge : sa réverbe arrive une double croche après le son.
- **Initialize** remet les 8 scènes de départ.

## En cas de problème

| Symptôme | Cause probable |
|---|---|
| Aucune réverbe | MIX est à 0, ou les deux filtres d'entrée se croisent : LOW CUT au-dessus de HIGH CUT ne laisse presque rien passer |
| La réverbe ne suit plus ce qu'on joue | FREEZE est allumé, ou sa gate est restée haute |
| SIZE, DECAY, DAMP, BASS ou MOD ne font rien | Ils attendent la fin de FREEZE |
| PRE-DELAY avance par crans | Une horloge est branchée : il choisit une division |
| PRE-DELAY trop long ou trop court, de deux à quatre fois | L'horloge n'envoie pas des doubles croches : régler *CLOCK input* dans le menu |
| Le mixage devient confus | Monter LOW CUT, baisser BASS ou raccourcir DECAY |
| Un réglage a changé dans une scène | Un potard tourné y est enregistré aussitôt : copier la scène ailleurs avant d'essayer |
| Le son direct est entendu deux fois | Neverb est sur un départ d'effet : mettre MIX à 100 % |

## Annexe : 4ms MetaModule

Neverb existe aussi pour le 4ms MetaModule, avec le même son, les mêmes réglages et les mêmes presets.

<p align="center"><img src="img/Neverb_mm_play.png" alt="Écran de Neverb sur le MetaModule" width="480"></p>

Capture du simulateur du MetaModule, comme les autres écrans de ce guide. Pour afficher l'écran seul, en grand : dans la
liste des éléments du module, **Displays > Display 0**. La lumière y avance par paliers plus larges que dans VCV Rack.

- **Potards conseillés** : le module a 12 potards, autant que le MetaModule ; tout tient dans un knobset. Pour n'en prendre
  que quelques-uns : LOW CUT, HIGH CUT, SIZE, DECAY, DAMP et MIX.
- **Boutons conseillés** (contrôleur MIDI ou boutons associés) : FREEZE et les 8 scènes.
- Un changement de scène déplace les potards **du module**. Un potard du MetaModule associé à l'un d'eux reste physiquement
  où il était : au premier mouvement, il reprend la main.
