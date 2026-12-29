# ZoneVCO — Guide utilisateur

**Module : ZoneVCO** · 18 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/ZoneVCO_panel.png" alt="Façade de ZoneVCO dans VCV Rack" width="324"></p>

ZoneVCO est un oscillateur dont on **sculpte la forme d'onde par morceaux**. Chaque cycle est découpé en **quatre zones**. Chaque zone a sa source, sa largeur, son niveau, ses répétitions et son traitement.

L'intérêt : on peut agir sur **une partie de l'onde** et laisser le reste intact. Replier une seule zone, par exemple, enrichit le son tout en gardant une fondamentale bien présente.

Autour des zones, vous trouverez :

- **deux formes, A et B**, et un **MORPH** pour passer de l'une à l'autre ;
- un modulant et une enveloppe **internes** : FM linéaire et exponentielle, AM, modulation en anneau ;
- un **hasard dosable**, avec des verrous et une annulation ;
- **64 presets**, dont 32 sons d'usine.

Il se joue avec un contrôleur **Novation Launch Control** (première génération), ou entièrement à la souris, sur l'écran.

ZoneVCO s'inspire de l'idée de forme d'onde dessinée du **Graphic VCO** d'Erica Synths. C'est une réalisation indépendante, ni affiliée à Erica Synths ou à Novation, ni approuvée par elles ; ces noms ne sont cités que pour indiquer l'inspiration et la compatibilité.

---

## Sommaire

1. [Démarrage rapide](#1-démarrage-rapide)
2. [Le principe des zones](#2-le-principe-des-zones)
3. [Lire l'écran et les courbes](#3-lire-lécran-et-les-courbes)
4. [Page FORM](#4-page-form)
5. [Page TREAT](#5-page-treat)
6. [Page GLOBAL](#6-page-global)
7. [Les formes A et B et le MORPH](#7-les-formes-a-et-b-et-le-morph)
8. [Hasard, verrous et annulation](#8-hasard-verrous-et-annulation)
9. [Presets](#9-presets)
10. [Le Launch Control](#10-le-launch-control)
11. [À la souris](#11-à-la-souris)
12. [Façade, entrées et sorties](#12-façade-entrées-et-sorties)
13. [Recettes](#13-recettes)
14. [Menu contextuel](#14-menu-contextuel)
15. [Dépannage](#15-dépannage)
16. [Caractéristiques](#16-caractéristiques)
17. [Annexe : 4ms MetaModule](#annexe--4ms-metamodule)

---

## 1. Démarrage rapide

1. Branchez **OUT** sur votre mixeur et **V/OCT** sur votre clavier ou votre séquenceur. ZoneVCO est un oscillateur : il sonne en continu, le volume se règle avec un VCA externe.
2. Branchez le même **gate** sur **TRIG**. Il lance l'enveloppe interne, qui anime le **timbre** (pas le volume).
3. Sur l'écran, cliquez **PRESETS**, puis une case. Essayez *Growl* (1-5), *Bell* (2-1) et *Ah to Ee* (3-4). **< BANK** et **BANK >** changent de banque, **BACK** revient aux réglages.
4. Sur *Ah to Ee*, ouvrez la page **GLOBAL** et tournez **MORPH** : la voyelle passe de « a » à « i ».
5. Cliquez **RANDOM** plusieurs fois. Si un son vous plaisait davantage, **UNDO** y revient.

Pour repartir de zéro : clic droit > *Plain sound (sine), presets kept*. Vous obtenez un sinus pur, sans toucher aux presets.

---

## 2. Le principe des zones

Un cycle de l'onde est coupé en quatre zones, toujours dans le même ordre et toujours de la même couleur :

| Zone | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| Couleur | orange | jaune | vert | bleu |

Au départ, chaque zone lit **son quart** de la source : la zone 1 lit le premier quart du sinus, la zone 2 le deuxième, etc. Quatre zones « Sine » identiques redonnent donc un sinus parfait.

Vous déformez ensuite ce que vous voulez, zone par zone. Deux choses à retenir :

- **La hauteur ne bouge jamais** quand vous changez les zones. Élargir ou répéter une zone change le timbre, pas la note.
- **Une cassure entre deux zones crée des harmoniques.** Plus elle est franche, plus le son est brillant. Le réglage [SMTH](#smth-les-jonctions) l'adoucit.

Voici le trajet complet du son :

<p align="center"><img src="img/ZoneVCO_fr_signal.svg" alt="Trajet du signal dans ZoneVCO : hauteur, quatre zones, fold, AM, sortie, avec le modulant et l'enveloppe internes" width="700"></p>

---

## 3. Lire l'écran et les courbes

<p align="center"><img src="img/ZoneVCO_fr_screen.png" alt="L'écran de ZoneVCO annoté" width="700"></p>

De haut en bas : les pages, la forme éditée et le preset ; l'onde ; les 16 réglages de la page ; les actions.

### Les courbes

Le graphique montre **un cycle** de l'onde, de gauche à droite. La ligne horizontale est le zéro.

| Élément | Ce qu'il montre |
|---|---|
| **Courbe en couleurs** | **l'onde que vous entendez** : zones, MORPH, SMTH et FOLD, y compris l'effet des CV et de l'enveloppe |
| **Courbe grise, fine** | **la forme que vous éditez, seule** (A ou B), sans MORPH ni FOLD. Elle apparaît quand elle diffère de ce qu'on entend |
| **Fonds colorés** | la largeur réelle de chaque zone |
| **« MORPH 50 »**, en bas à droite | la position du MORPH, CV comprise. Rien ne s'affiche à 0 quand vous éditez A |

La courbe ne montre **pas** la FM, l'AM ni INT : ces modulations changent à chaque cycle, un dessin fixe serait trompeur. Il est donc normal d'entendre plus que ce que la courbe montre.

**« B NOT HEARD »** veut dire que vous éditez B alors que MORPH est à 0 : vos réglages sont bien pris en compte, mais on n'entend que A. Montez MORPH. À l'inverse, « A NOT HEARD » s'affiche si vous éditez A avec MORPH à 100.

### Les valeurs

<p align="center"><img src="img/ZoneVCO_moved.png" alt="La zone 3 vient d'être réglée sur trois répétitions : la valeur s'affiche en grand" width="480"></p>

Quand vous tournez un réglage, son nom complet et sa valeur s'affichent en grand pendant une seconde. « A3 REPEAT 3 » se lit : forme **A**, zone **3**, REPEAT à **3**. Sa case passe en ambre.

Une valeur **grisée** n'a aucun effet pour l'instant. C'est le cas de MOD et INT quand ils visent un traitement qui est sur *Off*.

---

## 4. Page FORM

<p align="center"><img src="img/ZoneVCO_form.png" alt="La page FORM" width="480"></p>

C'est la page qui dessine l'onde. Chaque réglage existe quatre fois, une par zone, et séparément pour A et B.

### SRC, la source

<p align="center"><img src="img/ZoneVCO_fr_sources.svg" alt="Les cinq sources : Sine, Tri, Saw, Pulse, Noise" width="700"></p>

La forme lue par la zone. **Chaque zone ne lit que son morceau** : avec *Pulse*, les zones 1 et 2 sont en haut, les zones 3 et 4 en bas.

*Noise* n'est pas un souffle : c'est un motif irrégulier de 16 points, identique à chaque cycle. Le son est rêche mais garde sa note.

### WIDTH, la largeur

<p align="center"><img src="img/ZoneVCO_fr_width.svg" alt="Zone 2 étroite, normale et large" width="700"></p>

La place de la zone dans le cycle. La valeur affichée est le **pourcentage réel du cycle**.

Le total fait toujours 100 % : élargir une zone **resserre les trois autres**, et leurs pourcentages changent aussi. C'est normal. Une zone ne descend jamais sous 1 %.

### LEVEL, le niveau

<p align="center"><img src="img/ZoneVCO_fr_level.svg" alt="Zone 2 à 100, à 40 et à -100" width="700"></p>

De −100 à 100. À 0, la zone est plate. Une valeur **négative retourne la zone**, ce qui crée une forte cassure à ses deux bouts.

### REP, les répétitions

<p align="center"><img src="img/ZoneVCO_fr_repeat.svg" alt="Zone 2 avec 0, 1, 3 et 7 répétitions" width="700"></p>

Ajoute de 1 à 7 cycles entiers de la source dans la zone. Les deux bouts de la zone ne bougent pas : aucune cassure n'est ajoutée.

C'est le réglage des **voyelles**. Une zone étroite et répétée crée une bosse dans l'aigu, comme la résonance d'une bouche. Plus la zone est étroite ou répétée, plus la bosse est aiguë.

---

## 5. Page TREAT

<p align="center"><img src="img/ZoneVCO_treat.png" alt="La page TREAT" width="480"></p>

À gauche, un traitement par zone ; à droite, ce qui fait bouger la zone.

### TREAT et AMT, le traitement

<p align="center"><img src="img/ZoneVCO_fr_treat.svg" alt="Fold, Crush et Mirror sur la zone 2, à 30, 60 et 100" width="700"></p>

**TREAT** choisit le traitement, **AMT** le dose. Ils sont propres à chaque zone et à chaque forme (A ou B).

| TREAT | Effet | Caractère |
|---|---|---|
| **Off** | aucun, AMT ne fait rien | |
| **Fold** | la zone est amplifiée, puis repliée quand elle dépasse | riche, épais, garde du grave |
| **Crush** | la zone est réduite à des marches d'escalier | numérique, sale |
| **Mirror** | la zone est peu à peu lue à l'envers ; à 50, elle est plate | cassant, creux |

**Pourquoi replier une seule zone ?** Replier un sinus entier ne crée que des harmoniques impaires et affaiblit la fondamentale. Replier une seule zone crée **toutes** les harmoniques, et la note reste solide.

### MOD et INT, faire bouger la zone

Ces deux réglages sont des **profondeurs**, de −100 à 100. Ils sont **communs à A et B**.

| Réglage | Ce qui bouge la zone | Vitesse |
|---|---|---|
| **MOD** | l'entrée **Z1 à Z4** de la zone ; si rien n'y est branché, l'**enveloppe interne** | lente : enveloppe, LFO, séquenceur |
| **INT** | le **modulant interne** (ou l'entrée MOD) | audio : une sorte de FM limitée à la zone |

Tous deux agissent sur la même cible, choisie par **DEST** sur la page GLOBAL : AMT, WIDTH ou LEVEL.

**Exemple.** Zone 4 : TREAT sur *Fold*, AMT 10, MOD 60, DEST sur *Amt*. À chaque TRIG, le repli s'ouvre puis se referme avec l'enveloppe. Branchez un LFO sur Z4 : il prend la place de l'enveloppe, pour cette zone seulement.

---

## 6. Page GLOBAL

<p align="center"><img src="img/ZoneVCO_global.png" alt="La page GLOBAL" width="480"></p>

Ces réglages concernent l'onde entière. Ils sont communs à A et B.

| Réglage | Plage | Rôle |
|---|---|---|
| **MORPH** | 0 à 100 | de la forme A à la forme B ([§ 7](#7-les-formes-a-et-b-et-le-morph)) |
| **SMTH** | 0 à 100 | adoucit les jonctions entre zones |
| **FOLD** | 0 à 100 | repli de l'onde entière |
| **AM** | 0 à 100 | modulation d'amplitude, puis en anneau |
| **RATIO** | 0,25 à 16 | fréquence du modulant interne, par rapport à la note |
| **FMLIN** | 0 à 4 | FM linéaire |
| **FMEXP** | 0 à 2 octaves | FM exponentielle |
| **RND** | 0 à 100 | force du bouton RANDOM ([§ 8](#8-hasard-verrous-et-annulation)) |
| **DEST** 1 à 4 | Amt, Width, Level | cible de MOD et INT, zone par zone |
| **ATT** | 1 ms à 2 s | attaque de l'enveloppe interne |
| **DEC** | 5 ms à 10 s | chute de l'enveloppe interne |
| **E>FM** | −100 à 100 | enveloppe vers FMLIN |
| **E>FLD** | −100 à 100 | enveloppe vers FOLD |

### SMTH, les jonctions

<p align="center"><img src="img/ZoneVCO_fr_smooth.svg" alt="La même onde avec SMOOTH à 0, 20, 60 et 100" width="700"></p>

À 0, les cassures entre zones sont franches : son brillant, un peu agressif dans l'aigu. En montant, les bords de chaque zone se fondent l'un dans l'autre et le son s'arrondit. C'est un peu le « contrôle de ton » du module ; 10 par défaut.

### FOLD, le repli global

<p align="center"><img src="img/ZoneVCO_fr_fold.svg" alt="Un sinus replié en entier, FOLD à 0, 10, 30 et 60" width="700"></p>

Le wavefolder classique, appliqué à toute l'onde après les zones. Il se cumule avec le *Fold* des zones. L'effet arrive vite : restez sous 20 pour un son doux.

### Le modulant : RATIO, FMLIN, FMEXP, AM

ZoneVCO contient un second oscillateur, un sinus, qui suit la note. **RATIO** règle sa fréquence : à 2, il est une octave au-dessus. Seul, RATIO ne s'entend pas : il faut monter FMLIN, FMEXP, AM ou l'un des INT.

- **RATIO entier** (1, 2, 3…) : son harmonique. **RATIO fractionnaire** (1,5 ; 3,5…) : cloches, métal. Les valeurs s'accrochent aux rapports simples ; le menu permet de les libérer.
- **FMLIN** : la note reste juste. Au-delà de 1, la FM « passe par zéro » : l'oscillateur recule par moments, et le son devient dense sans se désaccorder.
- **FMEXP** : plus sauvage. La note perçue **se décale** quand on l'ouvre : c'est propre à ce type de FM.
- **AM** : de 0 à 50, le volume est modulé de plus en plus fort. De 50 à 100, on glisse vers la modulation en anneau : la note d'origine s'efface.

Un signal branché sur l'entrée **MOD** remplace ce modulant partout.

### L'enveloppe interne

Elle part à chaque front sur **TRIG**, monte pendant ATT, redescend pendant DEC. **Sans rien sur TRIG, elle reste à zéro** : MOD (sans câble dans Z), E>FM et E>FLD n'ont alors aucun effet.

Avec une profondeur **négative**, l'enveloppe retire au lieu d'ajouter. FOLD à 30 et E>FLD à −30 : le son est doux à l'attaque, puis s'ouvre.

---

## 7. Les formes A et B et le MORPH

ZoneVCO garde **deux formes d'onde complètes**, A et B. **MORPH** se promène entre les deux : à 0, on entend A ; à 100, on entend B.

<p align="center"><img src="img/ZoneVCO_fr_morph.svg" alt="Le passage de A à B, de MORPH 0 à MORPH 100" width="700"></p>

### Ce qui se passe entre les deux

- **Les largeurs glissent.** Une zone de 20 % dans A et 40 % dans B fait 30 % environ à mi-chemin.
- **Le contenu de chaque zone est fondu** : à 50, on entend dans la zone un mélange moitié A, moitié B.

Conséquence utile : A et B peuvent avoir des sources, des traitements ou des répétitions différents, **le passage est toujours progressif**. Mais ce n'est pas une moyenne des réglages : entre REP 3 et REP 7, on entend 3 et 7 mélangés, pas 5.

Si une zone a un LEVEL de 100 dans A et de −100 dans B, les deux peuvent s'annuler au milieu : la zone s'aplatit, puis revient retournée.

### Ce qui est propre à A et B, et ce qui est commun

| Propre à chaque forme | Commun aux deux |
|---|---|
| SRC, WIDTH, LEVEL, REP, TREAT, AMT | MOD, INT, DEST et toute la page GLOBAL |

### Sur l'écran

Voici le preset *Ah to Ee*, où l'on édite A.

**MORPH 0** — On entend A : une seule courbe.

<p align="center"><img src="img/ZoneVCO_morph0.png" alt="MORPH à 0 : la courbe colorée est la forme A" width="400"></p>

**MORPH 50** — On entend le mélange. A reste visible en gris.

<p align="center"><img src="img/ZoneVCO_morph50.png" alt="MORPH à 50 : la courbe colorée est un mélange, A est en gris" width="400"></p>

**MORPH 100** — On entend B. L'écran prévient : A n'est pas audible.

<p align="center"><img src="img/ZoneVCO_morph100.png" alt="MORPH à 100 : la courbe colorée est la forme B, A est en gris" width="400"></p>

Les **valeurs** affichées sont toujours celles de la forme éditée, pas celles du mélange. **A/B** change la forme éditée ; il ne change pas ce qu'on entend.

<p align="center"><img src="img/ZoneVCO_editb.png" alt="Édition de B alors que MORPH est à 0 : B NOT HEARD" width="480"></p>

### Fabriquer un bon morph

1. Réglez la forme **A** à votre goût, MORPH à 0.
2. **COPY** : A est copiée sur B. Les deux sont identiques, MORPH ne change donc encore rien.
3. **A/B** pour éditer **B**, et MORPH à 100 pour l'entendre.
4. Changez **une ou deux choses** dans B : REP d'une zone, une largeur, un traitement. Ou appuyez sur **RANDOM**, avec RND vers 20 et la page GLOBAL verrouillée.
5. Jouez **MORPH**, à la main ou en CV.

En partant d'une copie, A et B restent parentes et le passage est musical. Deux formes sans rapport donnent plutôt un fondu entre deux sons.

### Morph en CV

L'entrée **MORPH** s'ajoute au réglage, à travers l'atténuverteur de la façade. À +100 %, 5 V parcourent toute la course.

| Modulation | MORPH | Atténuverteur |
|---|---|---|
| LFO ±5 V | 50 | +50 % pour un aller-retour complet |
| enveloppe 0–10 V | 0 | +50 % |
| enveloppe 0–10 V, à l'envers | 100 | −50 % |

---

## 8. Hasard, verrous et annulation

<p align="center"><img src="img/ZoneVCO_random.png" alt="Après un RANDOM, avec la page GLOBAL verrouillée" width="480"></p>

**RANDOM** tire un nouveau son. **RND**, sur la page GLOBAL, règle sa force :

| RND | Résultat |
|---|---|
| 5 à 20 | variations du son actuel |
| 30 (par défaut) | un cousin, encore reconnaissable |
| 100 | un son entièrement nouveau |

Le tirage évite les sons muets et limite les zones en *Noise* ou *Crush*.

**Ce que RANDOM ne touche jamais** : l'accord (OCT, TUNE), MORPH, RND, et l'autre forme. Si vous éditez A, B reste intacte.

**Les verrous** protègent une page entière. Son nom passe en **rouge**. Clic droit sur l'onglet, ou pad RANDOM tenu + pad de la page. Un verrou ne bloque que RANDOM : vous pouvez toujours tourner les réglages.

- **GLOBAL verrouillée** : le hasard redessine l'onde, mais garde votre FM et votre enveloppe.
- **FORM et TREAT verrouillées** : l'onde reste, tout ce qui l'entoure change.

**UNDO** revient en arrière, jusqu'à 16 étapes : RANDOM, COPY, rappel de preset et mouvements de réglages. Le rétablissement (*redo*) s'obtient par un clic droit sur UNDO, ou en tenant le pad. L'historique n'est pas enregistré avec le patch.

---

## 9. Presets

<p align="center"><img src="img/ZoneVCO_presets.png" alt="La vue des presets, banque 3" width="480"></p>

ZoneVCO a **64 cases : 8 banques de 8**. « 3-4 » se lit banque 3, case 4.

### Rappeler et enregistrer

| Action | Au contrôleur | À la souris |
|---|---|---|
| Ouvrir la vue | pad 8 | **PRESETS** |
| Changer de banque | ▲ suivante, ▼ précédente | **< BANK**, **BANK >** |
| **Rappeler** | pad de la case | clic sur la case |
| **Enregistrer dans une case vide** | ► tenue + pad | Maj + clic |
| **Remplacer une case pleine** | ► tenue + pad tenu 1 s | Maj + clic, deux fois en moins de 3 s |
| Quitter la vue | ◄ | **BACK** |

Hors de la vue, les flèches ◄ et ► passent au preset rempli précédent ou suivant.

Le rappel se fait sans clic, même sur une note tenue, et **UNDO l'annule**. L'enregistrement, lui, ne s'annule pas : c'est pourquoi une case pleine demande une confirmation.

Les sons d'usine peuvent être remplacés. Vos sons s'affichent sous le nom « user ».

**L'étoile** après le numéro (« 1-5\* ») signale que le son a changé depuis son rappel. Rien n'est réenregistré tout seul : enregistrez-le si vous voulez garder la nouvelle version.

### Ce que contient un preset

| Dans le preset | Pas dans le preset |
|---|---|
| les formes A et B | OCT et TUNE : un rappel ne transpose pas |
| MOD, INT et DEST | les atténuverteurs MORPH et FOLD |
| toute la page GLOBAL, **MORPH compris**, sauf RND | RND, les verrous, la forme éditée |

### Où sont-ils enregistrés ?

Les 64 cases sont **dans le patch VCV Rack**, avec le son en cours. Pensez donc à enregistrer le patch. Un autre ZoneVCO a ses propres 64 cases.

Pour passer vos sons d'un patch à l'autre : clic droit > *Save the preset bank to a file…*, puis *Load a preset bank from a file…* dans l'autre patch. Le fichier `.zonevco` contient les **64 cases**, et son chargement les remplace toutes.

*Factory presets into the empty slots* remet les sons d'usine manquants sans effacer les vôtres. **Attention** : la commande *Initialize* de VCV Rack, elle, remet la banque d'usine et efface vos presets.

### Les 32 sons d'usine

| Case | Banque 1 : basses | Banque 2 : cloches, métal | Banque 3 : voyelles | Banque 4 : sons sales |
|---|---|---|---|---|
| **1** | Rubber | Bell | Ah | Crushed |
| **2** | Quarter | Glass | Oh | Noise Tap |
| **3** | Sub Fold | Tin | Ee | Torn |
| **4** | Hollow | Gong | Ah to Ee | TZ Rage |
| **5** | Growl | Ring Bar | Talk | All Folds |
| **6** | Pluck | Chime | Nasal | Zone FM |
| **7** | Brass | Wood | Throat | Ring Mud |
| **8** | Wide Tri | Crystal | Mirror Pad | Broken |

Les banques 5 à 8 sont vides, pour vos sons. Presque tous les sons d'usine réagissent à **TRIG**, et la plupart ont une forme B : essayez **MORPH**.

---

## 10. Le Launch Control

ZoneVCO est prévu pour le **Novation Launch Control première génération** (16 potards, 8 pads, 4 flèches), sur son **template d'usine 1**.

### Le brancher

1. Branchez le contrôleur, puis ajoutez le module : il le reconnaît à son nom et choisit seul l'entrée et la sortie MIDI.
2. Tournez un potard : le voyant **MIDI** de la façade doit s'allumer et une valeur changer.
3. Si rien ne bouge, choisissez les ports dans le menu (*Controller MIDI input* et *output*), puis *Select knob template: factory 1 (SysEx)*.

Sous Windows, un port MIDI ne peut souvent servir qu'à un programme, ou à un module, à la fois.

### Les potards

Les 16 potards correspondent aux **16 cases de l'écran**, à la même place. Sur FORM et TREAT, les zones 1 à 4 occupent les colonnes 1 à 4, puis de nouveau les colonnes 5 à 8.

<p align="center"><img src="img/ZoneVCO_fr_lc_form.svg" alt="Launch Control, page FORM" width="700"></p>

<p align="center"><img src="img/ZoneVCO_fr_lc_treat.svg" alt="Launch Control, page TREAT" width="700"></p>

<p align="center"><img src="img/ZoneVCO_fr_lc_global.svg" alt="Launch Control, page GLOBAL" width="700"></p>

**Quand vous changez de page, de forme ou de preset**, la position des potards ne correspond plus aux valeurs. ZoneVCO rattrape l'écart en douceur : le réglage bouge dès que vous tournez, **sans saut**, et rejoint la position du potard en bout de course. Fiez-vous à l'écran plutôt qu'au trait du potard.

Au tout premier mouvement après le chargement du patch, le module découvre seulement la position du potard : c'est le suivant qui agit.

### Les pads et les flèches

| Commande | Action | Lumière |
|---|---|---|
| **1, 2, 3** | page FORM, TREAT, GLOBAL | vert vif : page affichée ; rouge : page verrouillée |
| **4** A/B | change la forme éditée | vert : A ; ambre : B |
| **5** RANDOM | nouveau tirage, **au relâchement** | ambre |
| **5 tenu + 1, 2 ou 3** | verrouille ou libère la page, sans tirer | la page passe au rouge |
| **6** COPY | copie la forme éditée sur l'autre | ambre |
| **7** UNDO, court | annule | vert s'il y a quelque chose à annuler |
| **7 tenu** 0,6 s | rétablit | |
| **8** PRESETS | ouvre la vue des presets | vert faible |
| **◄ ►** | preset rempli précédent, suivant | rouge à l'appui |
| **▲ tenue + potard** | remet ce réglage à sa valeur par défaut | rouge à l'appui |

COPY suit la forme éditée : si vous éditez **B**, c'est B qui est copiée sur A. En cas d'erreur, UNDO.

### Dans la vue PRESETS

<p align="center"><img src="img/ZoneVCO_fr_lc_presets.svg" alt="Launch Control dans la vue PRESETS" width="700"></p>

Les huit pads deviennent les huit cases de la banque : **vert**, remplie ; **éteint**, vide ; **ambre**, preset joué ; **rouge**, remplacement en cours. Les flèches restent allumées en rouge faible pour rappeler que vous êtes dans cette vue.

La vue reste ouverte après un rappel, pour enchaîner les sons. Les potards continuent d'agir sur la dernière page affichée.

---

## 11. À la souris

Tout ce que fait le contrôleur se fait aussi sur l'écran.

| Geste | Effet |
|---|---|
| glisser une valeur **vers le haut ou le bas** | la règle ; **Ctrl** pour un réglage fin |
| **double-clic** sur une valeur | valeur par défaut |
| clic sur **FORM, TREAT, GLOBAL** | change de page |
| **clic droit** sur FORM, TREAT, GLOBAL | verrouille ou libère la page |
| clic sur **A/B, RANDOM, COPY, UNDO, PRESETS** | comme les pads |
| **clic droit sur UNDO** | rétablit |

Pour déplacer le module, attrapez-le par la courbe ou par la façade.

---

## 12. Façade, entrées et sorties

### Potards

| Potard | Rôle |
|---|---|
| **OCT** | octave, de −4 à +4 |
| **TUNE** | accord, ±7 demi-tons |
| atténuverteur **MORPH** | dose l'entrée MORPH, de −100 à +100 % |
| atténuverteur **FOLD** | dose l'entrée FOLD, de −100 à +100 % |

Le voyant **MIDI** s'allume quand le contrôleur envoie quelque chose.

### Entrées

| Entrée | Rôle |
|---|---|
| **V/OCT** | hauteur, 1 V par octave ; 0 V = do central (C4, 261,63 Hz) |
| **SYNC** | synchro dure : relance le cycle, et le modulant avec lui |
| **TRIG** | lance l'enveloppe interne |
| **MOD** | remplace le modulant interne partout : FMLIN, FMEXP, AM, INT. ±5 V = pleine échelle |
| **MORPH**, **FOLD** | s'ajoutent au réglage ; ±5 V = toute la course |
| **Z1 à Z4** | CV de chaque zone, dosé par son **MOD**, vers sa cible **DEST** ; 5 V = pleine échelle |

Un câble dans Z1 remplace l'enveloppe interne pour la zone 1 seulement. **MOD à 0 : la CV n'a aucun effet.**

### Sorties

| Sortie | Rôle |
|---|---|
| **MOD** | le modulant utilisé, ±5 V : pour moduler un autre module en accord avec la note |
| **OUT** | le son, ±5 V nominal |

Le volume est compensé quand vous changez les réglages, pour éviter les grands écarts d'un son à l'autre. Les modulations, elles, gardent leur relief.

---

## 13. Recettes

Sauf indication contraire, partez du son neutre : clic droit > *Plain sound (sine), presets kept*.

### Une basse qui mord à l'attaque
1. TREAT : zone 4 sur **Fold**, **AMT** 10, **MOD** 60.
2. GLOBAL : **SMTH** 30, **DEC** 300 ms.
3. Gate sur **TRIG**, **OCT** à −2. La fondamentale reste solide pendant que le haut du son s'ouvre.

### Une voix qui articule
1. FORM : zone 1, **REP** 3 ; zone 2, **LEVEL** 40 ; zone 4, **LEVEL** 30.
2. GLOBAL : **SMTH** 50.
3. **COPY**, puis **A/B** ; dans B, zone 1, **REP** 7 et une largeur un peu plus petite.
4. **MORPH** à 50, LFO lent sur l'entrée MORPH, atténuverteur à +50 %.

### Une largeur d'impulsion modulée (PWM)
1. FORM : les quatre **SRC** sur **Pulse**.
2. GLOBAL : **DEST** 1 sur **Width**. TREAT : **MOD** 1 à 50.
3. LFO lent sur **Z1**.

### Une cloche
1. GLOBAL : **RATIO** 3,5, **FMLIN** 0,15, **E>FM** 40, **DEC** 2,5 s.
2. Trigger sur **TRIG**, et une enveloppe longue sur votre VCA.

### Un timbre par pas
Branchez une piste de CV d'un séquenceur sur **MORPH**, ou quatre pistes sur **Z1 à Z4** avec MOD monté : chaque pas a sa forme d'onde.

### Chercher des sons
1. Rappelez un preset proche de votre idée.
2. **RND** vers 30, puis RANDOM jusqu'à ce que l'onde vous plaise. UNDO si vous êtes allé trop loin.
3. **Verrouillez** la page qui vous convient et continuez avec les autres.
4. Baissez **RND** vers 10 pour affiner, puis **enregistrez** dans une case des banques 5 à 8.

---

## 14. Menu contextuel

| Option | Rôle |
|---|---|
| **Recall preset** | rappelle une case remplie |
| **Save to preset (replaces it)** | enregistre dans une case, **sans demander de confirmation** |
| **Plain sound (sine), presets kept** | son neutre ; les presets sont gardés |
| **Random sound**, **Undo** | comme sur l'écran |
| **Save the preset bank to a file…** | enregistre les 64 cases dans un fichier |
| **Load a preset bank from a file…** | remplace les 64 cases |
| **Factory presets into the empty slots** | remet les sons d'usine dans les cases vides |
| **Quality (oversampling)** | x1, x2, x4 (par défaut) ou x8 : plus haut, l'aigu est plus propre et le processeur plus chargé |
| **Free modulator ratio** | RATIO continu, sans accrochage aux rapports simples |
| **MOD input: DC coupled** | l'entrée MOD garde le continu. Par défaut il est retiré, pour qu'une tension fixe ne désaccorde pas |
| **Controller MIDI input**, **output (LEDs)** | ports du contrôleur |
| **Resync controller LEDs** | rallume les bonnes lumières, après avoir rebranché le contrôleur par exemple |
| **Select knob template: factory 1 (SysEx)** | met le contrôleur sur le bon template |

---

## 15. Dépannage

| Problème | À vérifier |
|---|---|
| Un réglage de zone ne s'entend pas | L'écran indique peut-être « NOT HEARD » : vous éditez la forme que MORPH rend muette. |
| MORPH ne change rien | A et B sont identiques. Modifiez B ([§ 7](#fabriquer-un-bon-morph)). |
| AMT ne fait rien | TREAT est sur *Off* pour cette zone. |
| MOD ou INT est grisé | DEST est sur *Amt* et TREAT sur *Off*. Choisissez un traitement, ou une autre cible. |
| L'enveloppe n'agit pas | Il faut un trigger sur TRIG, et MOD, E>FM ou E>FLD différent de 0. Un câble dans Z1–Z4 remplace l'enveloppe pour sa zone. |
| RATIO ne s'entend pas | Montez FMLIN, FMEXP, AM ou un INT. |
| La note se désaccorde | Baissez FMEXP. Avec *MOD input: DC coupled*, une tension fixe sur MOD décale aussi la note. |
| Le son est trop agressif dans l'aigu | Montez SMTH, puis la qualité à x8. Crush et les cassures franches restent rêches : c'est leur caractère. |
| RANDOM ne change presque rien | RND est bas, ou des pages sont verrouillées (nom en rouge). |
| Le son ne s'arrête jamais | C'est un oscillateur : ajoutez un VCA après OUT. |
| Les potards ne font rien | Vérifiez les ports MIDI du menu et le template d'usine 1. Un autre programme utilise peut-être le contrôleur. |
| L'écran affiche « NO MIDI YET » | Aucun message n'est encore arrivé du contrôleur. C'est normal si vous n'en avez pas. |
| Les lumières sont fausses | Menu > *Resync controller LEDs*. |
| Mes presets ont disparu | Ils sont dans le patch : l'avez-vous enregistré ? *Initialize* les efface aussi. |

---

## 16. Caractéristiques

- Oscillateur monophonique. Un câble polyphonique n'est lu que sur son premier canal.
- Sortie ±5 V nominal, limitée en douceur au-dessus de 8 V, 10 V au plus.
- Suréchantillonnage ×4 par défaut, de ×1 à ×8.
- 64 presets, 16 niveaux d'annulation.
- Processeur : 1 à 2 % d'un cœur sur un PC récent, en ×4.
- Les réglages de l'écran ne sont pas des paramètres VCV Rack : un module comme MIDI-Map ne peut pas les piloter. Pour les automatiser, utilisez les entrées MORPH, FOLD et Z1 à Z4.

---

## Annexe : 4ms MetaModule

ZoneVCO produit le même son sur le MetaModule, avec les mêmes réglages et les mêmes presets.

<p align="center"><img src="img/ZoneVCO_mm_module.png" alt="ZoneVCO sur l'écran du MetaModule" width="342"> <img src="img/ZoneVCO_mm_screen.png" alt="L'écran de ZoneVCO en plein écran sur le MetaModule" width="342"></p>

- **Contrôleur** : l'écran n'est pas tactile, c'est donc le **Launch Control** qui règle le son. Branchez-le en USB ; pads, potards et lumières sont les mêmes que dans VCV Rack.
- **Sans contrôleur** : choisissez un son par le menu du module (**Recall preset**), puis jouez-le avec l'accord et les CV (MORPH, FOLD, Z1 à Z4).
- **Potards du MetaModule** : quatre réglages peuvent leur être assignés, Octave, Tune et les deux atténuverteurs. Pour jouer le MORPH à la main, envoyez une tension réglable dans l'entrée MORPH et assignez l'atténuverteur à un potard.
- **Presets** : ils sont dans le patch. **Enregistrez le patch** pour les garder.
- **Qualité** : ×2 par défaut, plus léger. Si le processeur est trop chargé, essayez ×1.
- **Noms raccourcis à l'écran** :

| MetaModule | VCV Rack | | MetaModule | VCV Rack |
|---|---|---|---|---|
| WID | WIDTH | | RAT | RATIO |
| LEV | LEVEL | | LIN | FMLIN |
| TRT | TREAT | | EXP | FMEXP |
| MRPH | MORPH | | E>FD | E>FLD |
