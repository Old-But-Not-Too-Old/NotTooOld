# GRAINLITE — Guide utilisateur

**Module : GrainLite** · 22 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · entrée mono, sortie stéréo

<p align="center"><img src="img/GrainLite_panel.png" alt="Façade de GrainLite dans VCV Rack" width="396"></p>

GrainLite est un **processeur granulaire** : il découpe le son qui entre en petits fragments (les **grains**), les rejoue en les superposant, en changeant leur hauteur, leur sens de lecture et leur place dans l'image stéréo. On obtient des textures, des nappes, des nuages de son, ou des échos hachés.

Il a deux modes :

- **LIVE** : GrainLite écoute l'entrée en permanence et prend ses grains dans les dernières secondes jouées.
- **SAMPLE** : vous enregistrez un passage (jusqu'à 8 s), puis GrainLite joue ses grains dans cet enregistrement.

---

## 1. Démarrage rapide

1. Branchez un son sur **AUDIO IN** (une voix, une boucle, un synthé qui joue des notes tenues) et **OUT L** / **OUT R** sur votre mixeur.
2. Laissez l'inverseur sur **LIVE** : vous entendez déjà un nuage de grains.
3. Tournez **SIZE** (taille des grains) et **DENSITY** (nombre de grains par seconde).
4. Montez **SCATTER** et **PITCH RND** pour un son plus diffus, **REVERSE** pour lire des grains à l'envers.
5. Appuyez sur **FREEZE** : le son est figé, les grains continuent de tourner sur ce qui a été capté.

---

## 2. La façade

- **En haut à droite** : la LED **GRAINS**, d'autant plus brillante que beaucoup de grains jouent en même temps.
- **Rangée 1** : POSITION, SIZE, DENSITY, PITCH, SCATTER, PITCH RND.
- **Rangée 2** : REVERSE, SHAPE, WINDOW, SPREAD, MIX, et l'inverseur **LIVE / SAMPLE**.
- **Zone CV** : POS CV, SIZE CV et DENS CV, chacun avec son atténuverteur ; **FREEZE** et **REC** (bouton lumineux + entrée de gate) ; **V/OCT**.
- **En bas** : les entrées AUDIO IN et TRIG, et les sorties **OUT L** / **OUT R** dans le cadre vert.

---

## 3. Les grains

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **POSITION** | 0 à 100 % | 50 % | Où les grains sont pris. En LIVE : à 100 % dans ce qui vient d'être joué, à 0 % au début de la fenêtre (WINDOW). En SAMPLE : du début (0 %) à la fin (100 %) de l'enregistrement. |
| **SIZE** | 5 ms à 1 s | 42 ms | Durée d'un grain. Court : texture granuleuse, presque un bourdonnement. Long : on reconnaît le son d'origine. |
| **DENSITY** | 1 à 100 grains/s | 10 | Nombre de grains lancés par seconde. Le moment de chaque grain varie un peu au hasard, pour éviter un effet mécanique. |
| **PITCH** | −24 à +24 demi-tons | 0 | Transposition des grains. |
| **SCATTER** | 0 à 100 % | 0 % | Dispersion aléatoire de la position de chaque grain autour de POSITION. |
| **PITCH RND** | 0 à 1 octave | 0 | Variation aléatoire de la hauteur de chaque grain, vers le haut ou vers le bas. |
| **REVERSE** | 0 à 100 % | 0 % | Probabilité qu'un grain soit lu à l'envers. |
| **SHAPE** | 0 à 100 % | 30 % | Forme de l'enveloppe d'un grain. À 0 % : en cloche, très doux. À 100 % : presque rectangulaire, plus percutant. |
| **WINDOW** | 50 ms à 8 s | ~1,1 s | En LIVE seulement : la durée de son récent dans laquelle les grains peuvent être pris. |
| **SPREAD** | 0 à 100 % | 50 % | Largeur stéréo : chaque grain est placé au hasard entre gauche et droite, dans la limite fixée par SPREAD. À 0 %, tout est au centre. |
| **MIX** | 0 à 100 % | 100 % | Dosage son direct / grains. À 100 %, on n'entend que les grains. |

GrainLite joue au plus **12 grains à la fois**. Si SIZE et DENSITY sont tous deux élevés, les grains en trop sont ignorés : le son ne devient pas plus dense, mais il ne sature pas pour autant. Le niveau de sortie est compensé automatiquement selon le nombre de grains superposés, et limité en douceur à environ ±5 V.

---

## 4. Mode LIVE et FREEZE

En **LIVE**, l'entrée est enregistrée en permanence dans une mémoire de quelques secondes. Les grains sont pris dans la fenêtre fixée par **WINDOW**, en remontant dans le temps depuis l'instant présent.

**FREEZE** (bouton, ou gate au-dessus de 1 V sur l'entrée FREEZE) arrête l'enregistrement : la mémoire garde les dernières secondes, et les grains continuent de les parcourir. La LED bleue indique que le son est figé. FREEZE n'a pas d'effet en mode SAMPLE.

---

## 5. Mode SAMPLE et REC

En **SAMPLE**, GrainLite joue ses grains dans un enregistrement que vous faites vous-même :

1. Passez l'inverseur sur **SAMPLE**.
2. Appuyez sur **REC** (ou envoyez un gate sur l'entrée REC) : la LED rouge s'allume et l'enregistrement démarre au début de la mémoire. Les grains se taisent pendant l'enregistrement.
3. Appuyez de nouveau sur REC (ou relâchez le gate) pour arrêter. Les grains jouent alors dans ce passage.

L'enregistrement dure au plus **8 secondes** ; au-delà, il s'arrête de lui-même. Chaque nouvel enregistrement remplace le précédent. Un enregistrement trop court (moins de 20 ms environ) reste muet. L'enregistrement n'est pas sauvegardé avec le patch.

---

## 6. Entrées

- **AUDIO IN** : le son à traiter (mono).
- **TRIG** : quand cette entrée est branchée, DENSITY ne sert plus. Chaque trigger (au-dessus de 2 V) lance **un** grain. Branchez-y une horloge pour des grains rythmés, ou les gates d'un séquenceur.
- **V/OCT** : transpose les grains, une octave par volt, en plus de PITCH.
- **POS CV, SIZE CV, DENS CV** : la tension est multipliée par l'atténuverteur placé au-dessus, puis ajoutée au bouton. Atténuverteur à fond, **10 V parcourent toute la course** du bouton. Ces atténuverteurs sont **à fond par défaut** : la CV agit dès qu'on la branche.
- **FREEZE** et **REC** : gates (au-dessus de 1 V), qui agissent comme les boutons correspondants.

---

## 7. Idées d'utilisation

- **Nappe à partir d'une note** : SIZE 300 ms, DENSITY 20, SCATTER 30 %, PITCH RND 0,1, SPREAD 100 %, puis FREEZE.
- **Octaviateur scintillant** : PITCH +12, SIZE 80 ms, DENSITY 30, MIX 50 %.
- **Écho haché** : SIZE 60 ms, TRIG relié à une horloge en doubles croches, POSITION 70 %, WINDOW 2 s.
- **Boucle déstructurée** : mode SAMPLE, enregistrez une mesure de batterie, REVERSE 40 %, un LFO lent sur POS CV.
- **Nuage** : SIZE 20 ms, DENSITY 100, SCATTER 100 %, SHAPE 0 %.

---

## Annexe : 4ms MetaModule

- GrainLite fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes.
- Sa mémoire de son occupe 2 Mo, réservés au chargement du module.
- La charge CPU dépend surtout du nombre de grains qui jouent en même temps (SIZE × DENSITY, au plus 12).
