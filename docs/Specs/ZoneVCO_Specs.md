# ZoneVCO — Spécifications (v0.5, 2026-12-29 : module complet, sons validés à l'écoute, guide écrit)

> **v0.2** : façade réduite à 18 HP (écran, OCT, TUNE, 2 atténuverteurs, jacks). Tous les réglages du son passent au Launch Control, avec l'écran à la souris en secours dans Rack.

Nom et slug : **`ZoneVCO`** (définitif).

# 1. Contexte

VCO numérique **monophonique** dont la forme d'onde se sculpte **par zones** : le cycle est découpé en 4 zones, chacune avec sa source, sa largeur et son traitement. Pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`), jouable au Launch Control.

- C'est un VCO : ni filtre, ni VCA de sortie. Une enveloppe interne anime le timbre, pas le volume.
- Le principe est validé par un prototype (`tools/ZoneVCO/proto/`, sons dans `tools/ZoneVCO/ecoute/`), hors Git. Les mesures citées ici en viennent.
- Statut `dev` au départ. Inspiration générale : les VCO à forme d'onde dessinée. Aucun nom de marque dans le nom, la façade ou le slug.

## 1.1 Principes

1. **Agir sur une partie de l'onde.** Replier une seule zone garde une fondamentale dominante et crée toutes les harmoniques ; replier un sinus entier ne crée que les impaires. C'est la raison d'être du module.
2. **La hauteur ne bouge pas** quand on change les zones.
3. **Un preset se suffit à lui-même** : le modulant et l'enveloppe sont internes, le timbre ne dépend pas du câblage.
4. **Trouver vite** : hasard dosé, verrous et annulation comptent autant que les réglages.
5. **Le Launch Control est l'interface**, l'écran montre ce qu'il règle. La façade ne garde que l'accord et ce qui dépend du câblage. Dans Rack, tout reste réglable à la souris sur l'écran.

# 2. Chemin du signal

```
V/OCT + OCT + TUNE ─► fréquence ─► phase ─► 4 ZONES (A ↔ B) ─► FOLD ─► AM / RM ─► anti-continu, gain ─► OUT
                          ▲          ▲        ▲        ▲          ▲        ▲
SYNC ─────────────────────┼──────────┘        │      MORPH        │        │
MOD IN ou modulant interne (sinus × RATIO) ───┴─ FM LIN, FM EXP, INT ──────┘ ─► MOD
TRIG ─► enveloppe AD ─► zones (MOD, sans câble dans Z1–Z4), FM, FOLD
```

# 3. Les zones

## 3.1 Lecture du cycle

Au repos, la zone *i* (0 à 3) lit **son quart** de la source, de *i*/4 à (*i*+1)/4. Quatre zones Sine identiques redonnent donc un sinus pur, à la bonne hauteur. Si chaque zone contenait un cycle complet, le son monterait de deux octaves.

Avec *u* la position dans la zone (0 à 1) et *k* = REPEAT :

```
phase lue = i/4 + u × (1/4 + k)
```

*k* étant entier, les deux bouts de la zone gardent leur phase : REPEAT n'ajoute aucune cassure aux jonctions.

## 3.2 Réglages d'une zone

Les six premiers existent en deux jeux, **A** et **B**. Les trois derniers sont communs à A et B.

| Réglage | Plage | Défaut | Effet |
|---|---|---|---|
| **SRC** | Sine, Tri, Saw, Pulse, Noise | Sine | source lue. Noise : motif figé de 16 points, identique à chaque cycle |
| **WIDTH** | poids de 0,05 à 8 (exponentiel) | 1 | largeur relative : élargir une zone comprime les autres. Minimum effectif : 1 % du cycle |
| **LEVEL** | −100 à +100 % | +100 % | niveau et polarité |
| **REPEAT** | 0 à 7 | 0 | cycles entiers ajoutés dans la zone |
| **TREAT** | Off, Fold, Crush, Mirror | Off | traitement de la zone |
| **AMT** | 0 à 100 % | 0 | quantité. Fold : gain de 1 à 8 avant pliage. Crush : de 16 à 1,5 pas par unité. Mirror : de la lecture normale à la lecture à l'envers (à 50 %, la zone est figée sur une valeur) |
| **MOD** | −100 à +100 % | 0 | profondeur de l'entrée Z*n*, ou de l'enveloppe interne si rien n'y est branché |
| **INT** | −100 à +100 % | 0 | profondeur du modulant, à vitesse audio |
| **DEST** | AMT, WIDTH, LEVEL | AMT | destination de MOD **et** de INT |

Avec TREAT sur Off et DEST sur AMT, MOD et INT n'ont pas d'effet : l'écran grise alors ces deux valeurs.

## 3.3 Jonctions : SMOOTH

Réglage commun, de 0 à 100 % (défaut 10 %) : part de chaque demi-zone fondue vers la moyenne des deux bouts, avec une courbe en S. À 0, la cassure est franche et brillante. À 220 Hz en ×4, 50 % font passer le repliement d'une onde cassée de −37 à −78 dB.

Les bouts sont évalués **juste avant** la frontière (*u* ≤ 0,99999) ; sinon, Saw et Pulse donnent la valeur située de l'autre côté de leur saut.

## 3.4 MORPH

De A (0 %) à B (100 %). Les largeurs sont interpolées ; le contenu de chaque zone est un fondu entre la version A et la version B, ce qui permet de passer d'une source ou d'un traitement à l'autre sans saut. Aux deux extrêmes, une seule version est calculée.

# 4. Réglages globaux

OCT et TUNE sont sur la **façade** ; tous les autres sur le contrôleur, page GLOBAL (§ 8).

| Réglage | Plage | Défaut | Effet |
|---|---|---|---|
| **OCT** | −4 à +4, cranté | 0 | octave (0 V = Do4, 261,63 Hz) |
| **TUNE** | ±7 demi-tons | 0 | accord fin |
| **MORPH** | 0 à 100 % | 0 | A ↔ B |
| **SMOOTH** | 0 à 100 % | 10 % | jonctions (§ 3.3) |
| **FOLD** | 0 à 100 % | 0 | repli de l'onde entière, gain de 1 à 8 |
| **AM** | 0 à 100 % | 0 | 0 à 50 % : AM croissante ; 50 à 100 % : de l'AM à la modulation en anneau |
| **RATIO** | 0,25 à 16 | 1 | fréquence du modulant / fréquence de base. S'accroche aux rapports simples (menu pour le rendre libre) |
| **FM LIN** | indice 0 à 4 | 0 | FM linéaire ; **passe par zéro** au-delà de 1 |
| **FM EXP** | 0 à 2 octaves | 0 | FM exponentielle. Décale la hauteur perçue quand on l'ouvre : c'est normal |
| **ATTACK** | 1 ms à 2 s | 1 ms | enveloppe interne |
| **DECAY** | 5 ms à 10 s | 300 ms | enveloppe interne |
| **ENV→FM** | −100 à +100 % | 0 | enveloppe vers l'indice de FM LIN |
| **ENV→FOLD** | −100 à +100 % | 0 | enveloppe vers FOLD |
| **RND AMT** | 0 à 100 % | 30 % | force du hasard (§ 6) |

- Le **modulant** est un sinus calé sur V/OCT, OCT et TUNE. Il ne suit pas sa propre FM.
- L'**enveloppe** part au front montant de TRIG, depuis sa valeur du moment (pas de clic).

# 5. Entrées et sorties

| Entrée | Rôle |
|---|---|
| **V/OCT** | hauteur |
| **SYNC** | synchro dure au front montant ; remet aussi le modulant à zéro. Instant du front interpolé entre deux échantillons |
| **TRIG** | déclenche l'enveloppe interne |
| **MOD** | remplace le modulant interne partout (FM LIN, FM EXP, AM, INT). ±5 V = pleine échelle. Couplage alternatif, pour qu'un continu ne désaccorde pas (menu : continu) |
| **MORPH**, **FOLD** | CV avec atténuverteur sur la façade, ajouté au réglage du contrôleur ; ±5 V = toute la course |
| **Z1 à Z4** | CV des zones, dosés par MOD ; 5 V = pleine échelle. Sans câble : enveloppe interne |

| Sortie | Rôle |
|---|---|
| **OUT** | audio, ±5 V nominal |
| **MOD** | modulant utilisé, ±5 V |

**Niveau** : les réglages font beaucoup varier la puissance (0,38 à 0,69 efficace, crêtes jusqu'à 1,66 dans le prototype). Un gain de compensation, de ±6 dB au plus et limité à 8 V de crête, est recalculé quand un **réglage** change, pas quand une modulation agit : l'enveloppe garde ainsi son relief. Il est calculé par petits morceaux, lissé sur 50 ms. Limite douce au-delà de ±8 V.

# 6. Hasard, verrous, annulation

- **RANDOM** tire de nouveaux réglages, avec une force RND AMT. À faible dose, les valeurs continues bougent un peu autour de l'actuelle et les choix (SRC, TREAT, REPEAT, DEST) changent rarement ; à 100 %, tout est tiré.
- **Verrous**, un par page : FORM, TREAT, GLOBAL. Une page verrouillée ne bouge pas. Pour FORM et la partie A/B de TREAT, seule la **forme éditée** (A ou B) est tirée.
- **Jamais tirés** : OCT, TUNE, RND AMT, MORPH, atténuverteurs.
- **Tirage orienté** vers des sons utilisables :
  - au moins une zone à |LEVEL| ≥ 50 % ;
  - SMOOTH à 5 % au moins ;
  - RATIO pris parmi les rapports simples 8 fois sur 10 ;
  - FM EXP à zéro 8 fois sur 10, car il désaccorde ;
  - au plus deux zones en Noise ou Crush.
- **UNDO / REDO** : 16 niveaux, pour RANDOM, COPY, rappel de preset et mouvements de potards (un geste = une étape). Non enregistré dans le patch.
- **COPY** : copie la forme éditée sur l'autre. Point de départ conseillé : copier A sur B, puis faire muter B et jouer MORPH.

# 7. Presets

- **64 cases** (8 banques de 8), dans le patch. Fichier de banque dans le menu (*Save / Load preset bank*), pour les échanger entre patchs et avec le MetaModule. Sur MetaModule, il faut enregistrer le patch pour les garder.
- **Contenu (71 valeurs)** : A et B (48), MOD, INT et DEST (12), et 11 globaux : MORPH, SMOOTH, FOLD, AM, RATIO, FM LIN, FM EXP, ATTACK, DECAY, ENV→FM, ENV→FOLD.
- **Exclus** : OCT, TUNE et atténuverteurs (façade : un rappel ne transpose pas), RND AMT, verrous, forme éditée. Ils sont enregistrés avec le patch.
- Le patch enregistre aussi le **son en cours**, même s'il n'est dans aucune case.
- **Rappel sans clic** : fondu de 10 ms entre l'ancien et le nouveau réglage, phase conservée.
- Écrire sur une case pleine demande un appui de 1 s.
- **Sons d'usine** : 32, dans les banques 1 à 4 d'un module neuf (basses, cloches, voyelles, sons sales), écrits dans `src/ZoneVCOFactory.hpp` et non dans `presets_src/` : ils sont ainsi sous les pads. Les banques 5 à 8 sont vides. Validés à l'écoute. Menu : les remettre dans les cases vides. « Initialize » de Rack remet les banques d'origine et efface les presets ; « Plain sound (sine), presets kept » ne touche que le son.
- Une étoile après le numéro signale un preset modifié depuis son rappel.

# 8. Launch Control

Novation Launch Control première génération, template d'usine 1, canal 9, comme les modules Seq*. Ses 16 potards forment **2 rangées de 8** : les zones 1 à 4 occupent les colonnes 1 à 4, puis de nouveau 5 à 8.

| Page | Potards | Colonnes 1–4 (zones 1–4) | Colonnes 5–8 (zones 1–4) |
|---|---|---|---|
| **FORM** | haut | SRC | LEVEL |
| | bas | WIDTH | REPEAT |
| **TREAT** | haut | TREAT | MOD |
| | bas | AMT | INT |

| Page GLOBAL | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| haut | MORPH | SMOOTH | FOLD | AM | RATIO | FM LIN | FM EXP | RND AMT |
| bas | DEST 1 | DEST 2 | DEST 3 | DEST 4 | ATTACK | DECAY | ENV→FM | ENV→FOLD |

| Pad ou flèche | Effet |
|---|---|
| **1, 2, 3** | page FORM, TREAT, GLOBAL |
| **4 A/B** | forme éditée. Vert : A, ambre : B |
| **5 RANDOM** | tire au relâchement. **Tenu + pad 1, 2 ou 3** : verrouille la page (LED rouge), sans tirer |
| **6 COPY** | copie la forme éditée sur l'autre |
| **7 UNDO** | annule ; tenu 0,6 s : rétablit |
| **8 PRESETS** | ouvre la vue des presets |
| **◄ ►** | preset rempli précédent / suivant |
| **▲ tenue** + potard | remet ce réglage à sa valeur par défaut |

**Vue PRESETS** : pads 1–8 = rappeler la case ; **► tenue + pad** = enregistrer (1 s si la case est pleine) ; ▲ ▼ = banque ; ◄ = quitter. Vert : pleine, éteint : vide, ambre : dernier rappelé. Les potards gardent leur page.

**Rattrapage** des potards au changement de page, de forme ou de preset : méthode des Seq* (`scaled()`, cf. `CLAUDE.md`). Le potard agit dès le premier mouvement, sans saut.

# 9. Écran

Toile virtuelle de 240 px de large, règles de `CLAUDE.md` (pas de `nvgScale()`, texte d'au moins 10 px, texte jamais caché sous un aplat).

```
 [FORM] TREAT GLOBAL        A          PRESET 2-5
┌────────────────────────────────────────────────┐
│   zone 1    │ zone 2 │      zone 3     │ zone 4 │  un cycle, une couleur par zone ;
│             │        │                 │        │  l'autre forme en trait sombre
└────────────────────────────────────────────────┘
 SRC   SRC   SRC   SRC   │ LEV   LEV   LEV   LEV
 Sine  Tri   Saw   Sine  │ 100   -60   100   80
 WID   WID   WID   WID   │ REP   REP   REP   REP
 25    12    41    22    │ 0     5     0     1
 A/B    RND    COPY    UNDO    PRESETS
```

- L'onde affichée comprend zones, MORPH, SMOOTH et FOLD, avec CV et enveloppe, mais pas la FM ni l'AM. 120 points, recalculés 20 fois par seconde au plus.
- La courbe en couleurs est ce qu'on entend (MORPH compris) ; le trait gris est la forme éditée seule. Si MORPH la rend inaudible, l'écran l'écrit (« B NOT HEARD »).
- WIDTH s'affiche en **% réel du cycle**, plus parlant que le poids.
- Les 16 réglages de la page sont affichés **à la place de leurs potards** : 2 rangées de 8, nom et valeur. La colonne fait 30 px : noms et valeurs abrégés (5 caractères au plus).
- Le dernier réglage touché s'affiche en grand pendant 1 s, avec son nom complet.
- La vue PRESETS remplace les réglages par les 8 cases de la banque.

## 9.1 Souris (Rack seulement)

| Geste | Effet |
|---|---|
| glisser verticalement sur une valeur | la règle ; Ctrl : réglage fin |
| double-clic sur la même valeur | valeur par défaut |
| clic sur FORM, TREAT, GLOBAL | change de page ; clic droit : verrou |
| clic sur A/B, RND, COPY, UNDO, PRESETS | comme les pads ; clic droit sur UNDO : rétablit |
| vue PRESETS : clic sur une case | rappelle ; Maj + clic : enregistre (deux fois en moins de 3 s si elle est pleine) |

Ces zones se trouvent dans l'en-tête et le pied de l'écran. Sur MetaModule, rien ne suppose que l'écran soit cliquable.

# 10. Façade

**18 HP** (91,44 mm), générée par `tools/ZoneVCO/make_panel.py` (SVG, PNG et `src/ZoneVCOLayout.hpp` ensemble). Composants standards. À cette largeur, l'écran approche 240 px dans Rack au zoom 100 % ; plus étroit, son texte deviendrait trop petit.

- **Écran** sur toute la largeur, en haut.
- **4 potards** : OCT et TUNE ; petits atténuverteurs de MORPH et FOLD, juste au-dessus de leurs jacks (défaut : +100 %).
- **12 jacks**, 2 rangées de 6 :

| | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| haut | V/OCT | SYNC | TRIG | MOD | MORPH | FOLD |
| bas | Z1 | Z2 | Z3 | Z4 | MOD (sortie) | OUT |

Aucun bouton : les actions sont sur les pads et dans l'écran.

**Conséquences acceptées** :
- les réglages du son ne sont pas des paramètres Rack : ni MIDI-Map, ni automatisation par un autre module. Les CV Z1 à Z4, MORPH et FOLD en tiennent lieu ;
- sur MetaModule **sans Launch Control**, on charge un preset d'usine et on le joue avec l'accord et les CV.

**Menu** : qualité (×2, ×4, ×8), RATIO libre, couplage de MOD, ports MIDI du contrôleur, banque de presets.

# 11. Réalisation

| Fichier | Contenu |
|---|---|
| `src/ZoneVCOEngine.hpp` | son, sans dépendance à Rack ; part du prototype |
| `src/ZoneVCOControl.hpp` | réglages du son, pages, presets, hasard, verrous, annulation, Launch Control ; sans dépendance à Rack |
| `src/ZoneVCO.cpp` | module, façade, écran, souris ; réglages enregistrés dans le patch en JSON |
| `tests/ZoneVCO_test.cpp` | critères du § 12, MIDI simulé, `render <dossier>` |

- **Suréchantillonnage** de toute la chaîne, FM comprise : ×4 par défaut dans Rack, ×2 sur MetaModule (à revoir après mesure). Décimation par demi-bandes en cascade ; coefficients nuls sautés.
- **FOLD global** : ADAA (`Folder` du moteur), en plus du suréchantillonnage.
- **Changement de SRC, TREAT ou REPEAT** : fondu de 5 ms entre l'ancienne et la nouvelle version de la zone (dans le prototype, le changement est brutal et peut claquer). Un seul fondu à la fois ; les changements reçus entre-temps attendent sa fin.
- **Lissage** des autres réglages, 5 ms. Les CV des zones sont lus à chaque échantillon, le modulant à chaque sous-échantillon.
- Valeurs non finies en entrée ramenées à zéro. Pas d'allocation dans `process()`.

# 12. Critères d'acceptation

| Critère | Cible |
|---|---|
| Réglages par défaut | sinus : harmoniques sous −90 dB |
| Justesse, −4 à +4 octaves | < 1 centième de demi-ton |
| Hauteur selon WIDTH, REPEAT, SRC, TREAT, SMOOTH | période inchangée |
| Fold d'une zone, AMT 60 % | harmoniques paires à −20 dB ou plus sous 1 kHz (f0 = 218 Hz) |
| Repliement sous 18 kHz, 220 Hz, ×4, fold d'une zone | ≤ −78 dB (prototype : −82) |
| Idem, onde mixte, SMOOTH 50 % | ≤ −75 dB (prototype : −78) |
| Idem à 1760 Hz | ≤ −45 dB (prototype : −55 et −48) |
| FM LIN, indice 4, RATIO entier | hauteur stable |
| Rappel de preset, changement de SRC / TREAT / REPEAT | pas de saut dépassant 1,6 fois la pente normale de l'onde (mesuré 1,35) |
| 10 000 tirages à 100 % | aucun silence, aucune valeur non finie, sortie ≤ 10 V |
| Preset enregistré puis rappelé, sauvegarde du patch | 71 valeurs identiques |
| CPU Rack, ×4 | < 2,5 % d'un cœur (mesuré, options de compilation de Rack : 1,9 % tout actif, 1,0 % pour un son simple) |
| CPU MetaModule | à mesurer, cible < 20 % |

Les sauts francs (SMOOTH à 0) et Crush se replient davantage dans l'aigu (−25 et −41 dB à 1760 Hz en ×4) : c'est accepté, cela fait partie de leur caractère.

# 13. Étapes

1. **(fait)** **Moteur et tests** (`src/ZoneVCOEngine.hpp`, `tests/ZoneVCO_test.cpp`) : prototype porté dans `src/`, enveloppe, modulations, fondus, compensation de niveau.
2. **Essai sur MetaModule** : charge CPU, choix de la qualité par défaut. **Reste à faire** sur l'appareil ; le paquet est construit.
3. **(fait)** **Presets, hasard, annulation, Launch Control** (`src/ZoneVCOControl.hpp`), avec MIDI simulé. Reste à essayer avec le contrôleur.
4. **(fait)** **Façade, écran et souris** ; essayé dans Rack avec des clics simulés, sauvegarde et relance comprises.
5. **(fait)** **Réglage à l'écoute** : tous les sons sont exploitables, rien à reprendre.
6. **(fait)** **Guide** FR et EN (`docs/ZoneVCO.md`, `docs/ZoneVCO.en.md`). Figures : `tools/ZoneVCO/doc/` (`screens.cpp` rend l'écran hors de Rack, `make_images.py` fait le reste).

# 14. Écarté de la v1

Dessin libre de l'onde, stéréo et unisson, polyphonie, morph entre presets et choix de preset par CV, nombre de zones variable, modulant autre que sinus, autres synchros, LFO internes.

# 15. Points ouverts

1. **MOD et INT communs à A et B** : choisi pour limiter les réglages ; à revoir si le morph paraît trop pauvre.
