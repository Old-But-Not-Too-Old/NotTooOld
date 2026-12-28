# SeqTracker — Spécifications (v0.5, 2026-12-28 : V1 complète, plus répétitions des chaînes, morceau et presets, § 10)

# 1. Contexte

Séquenceur CV / gate à **8 pistes dans l'esprit d'un tracker**, pour VCV Rack 2 et le 4ms MetaModule avec son expandeur, joué sur le **Launchpad Mini MK1** et le **LaunchControl mk1**. Aucun son interne.

- Slug et nom provisoires : **`SeqTracker`**. Statut `dev` (matériel propre à l'auteur, comme les Seq*).
- Inspirations : Polyend Tracker (outil Fill, mode Performance) et XOR NerdSEQ (patterns indépendants par piste, CV / gate). Ce n'est un clone d'aucun des deux.

**Vocabulaire** : une **ligne** = un pas. Une ligne contient une note, une vélocité, une longueur, une probabilité et deux **commandes** (FX1, FX2) avec leur valeur. Un **pattern** = 1 à 64 lignes d'une piste. Une **page** = 8 lignes.

## 1.1 Principes

1. **Rien ne défile.** L'écran et la grille montrent une page fixe de 8 lignes ; c'est la tête de lecture qui descend. Par défaut, la page affichée ne change que si on le demande (§ 5.3).
2. **La grille et l'écran montrent la même chose** : 8 colonnes = 8 pistes, 8 rangées = 8 lignes, au même endroit.
3. **Le hasard s'écoute avant d'être gardé** : le générateur (§ 6) agit en direct et s'annule d'un appui.
4. **Le mode Performance ne modifie jamais les patterns** (§ 7).

# 2. Entrées et sorties

## 2.1 Entrées (12)

| Entrée | Rôle |
|---|---|
| CLOCK | horloge externe ; non branchée : tempo interne. Résolution au menu : 1 impulsion par ligne (défaut) ou 24 PPQN |
| RESET | retour à la première ligne |
| RUN | gate : niveau haut = lecture |
| FILL | gate (ou pad 7 du LaunchControl tenu) : active les lignes conditionnées par le Fill (`CND FIL`) |
| CV 1–8 | ±5 V, lues par les commandes `CV1` à `CV8` (§ 4) |

Sur le MetaModule, CLOCK et RESET peuvent aller sur les deux Gate In, ce qui laisse libres 2 des 12 entrées CV / audio.

## 2.2 Sorties (16) : deux par piste, X et Y, selon le type

| Type | Sortie X | Sortie Y | Usage |
|---|---|---|---|
| **NOTE** | V/oct (C4 = 0 V) | gate 10 V | voix mélodique |
| **DRUM** | trig 10 V (durée réglable, 5 ms par défaut) | vélocité 0–10 V, tenue jusqu'au trig suivant | percussion |
| **MOD** | CV | CV | modulation, deux valeurs par ligne |

- **MOD** : chaque sortie a une source (page TRCK) : `LINE` (valeur écrite, défaut), `VEL1`–`VEL8` (vélocité d'une autre piste), `CLK`, `RST` ou `RUN`. C'est le moyen de sortir la vélocité d'une piste NOTE ou une horloge sans jack supplémentaire.
- Plages de MOD : 0–5 V, 0–10 V, ±5 V. Une ligne vide garde la valeur précédente ; `GLD` donne une rampe au lieu d'une marche.
- NOTE, option **VGAT** (désactivée par défaut) : hauteur du gate de 5 à 10 V selon la vélocité.
- Changer le type d'une piste ne détruit pas ses lignes : seule leur lecture change.

## 2.3 Métronome

Sortie audio **CLICK**, à part des 16 sorties des pistes : un clic toutes les 4 lignes de base (×1), plus aigu toutes les 16, calé sur la mesure (redémarre avec les étapes du morceau et les presets). **METR** : OFF, REC (défaut : seulement en enregistrement), PLAY (seulement hors enregistrement), BOTH. **MVOL** : 0–100 % (5 V crête à 100 %, défaut 60). Réglages sur la page SETUP et dans le menu ; dans le patch, pas dans les presets. Muet à l'arrêt, donc en saisie pas à pas.

# 3. Structure

- **8 pistes × 8 patterns × 64 lignes**. À 9 octets par ligne : environ 37 Ko, en mémoire fixe.
- Chaque piste a son pattern, sa longueur (LAST), sa vitesse, son swing et son sens de lecture : les pistes peuvent se décaler librement.
- Changement de pattern à la fin de la boucle de la piste (tout de suite à l'arrêt). Un geste lance une **rangée** entière : les 8 pistes passent au même numéro de pattern, chacune à la fin de sa boucle.
- **Chaîne** par piste (patterns lo à hi), comme les Seq*. Chaque pattern y est joué **REP** fois (1 à 16), réglage enregistré avec le pattern.
- **Morceau** : 64 étapes ; chacune = **une rangée de patterns × 1 à 16 fois**. Une « fois » = le pattern non vide le plus long de la rangée (LAST × vitesse) ; les autres pistes bouclent. À chaque nouvelle étape, toutes les pistes repartent de leur première ligne. Les étapes vides sont sautées, et le morceau boucle. Il remplace les chaînes ; un pattern demandé à la main joue jusqu'à l'étape suivante. La durée d'une étape est fixée à son début.
- **Presets** : 64, dans le patch. Contenu : patterns, réglages des pistes, valeurs des nouvelles lignes, mutes, chaînes, morceau, tempo, gamme, fondamentale. Pas : horloge, FOLW, réglages de GEN, ports MIDI.
- Notes enregistrées en **degrés de la gamme** à partir de la fondamentale, affichées en nom de note : changer de gamme réharmonise. Mêmes 27 gammes que les Seq*.
- Temps : évaluation une demi-ligne à l'avance et émission à l'échantillon, comme `SeqFMSeq.hpp`. Avec une horloge externe, les positions entre deux impulsions viennent de la période mesurée.

# 4. Lignes et commandes

| Colonne | Valeurs | Sur DRUM | Sur MOD |
|---|---|---|---|
| NOTE | vide, note, `OFF` (coupe le gate) | trig ou vide | valeur X |
| VEL | 0–127 | idem | valeur Y |
| LEN | 1/8 de ligne à 64 lignes, INF | ignorée | ignorée |
| PROB | 0–100 % | idem | idem |
| FX1, FX2 | commande + valeur | idem | idem |

À l'écran, les deux premières colonnes et leurs potards portent le nom du type : **NOTE VEL**, **TRG VEL** (ON / OFF) sur DRUM, **X Y** sur MOD ; de même sur la page ROW (`NT1 VL1`, `TG1 VL1`, `X1 Y1`) et pour WHAT dans GEN. **LEN** n'agit que sur les pistes NOTE : `---` ailleurs, et son potard est sans effet.

Une ligne **sans note peut porter des commandes**. Si la probabilité ou la condition d'une ligne échoue, ni sa note ni ses commandes n'agissent : `JMP` avec `CND 1:2` ne saute donc qu'une fois sur deux. Pour cela, les conditions a:b et `1ST` comptent les **passages de la ligne elle-même**, pas les boucles du pattern (remis à zéro au départ et au changement de pattern).

| Commande | Effet | V |
|---|---|---|
| `RTR n` | n répétitions dans la ligne (2–16) | 1 |
| `RUP n` / `RDN n` | répétitions avec vélocité montante / descendante | 1 |
| `DLY n` | retarde la ligne, 0–95 % | 1 |
| `GLD n` | glide vers la note (NOTE, legato) ou rampe vers la valeur (MOD), en n/16 de ligne | 1 |
| `CND x` | condition : 1:2 à 4:4, `1ST`, `FIL` (en Fill), `NOF` (hors Fill) | 1 |
| `RND n` | note au hasard, à ±n degrés, à chaque passage | 1 |
| `RVL n` | vélocité au hasard, à ±n | 1 |
| `ACC n` | monte (ou descend) d'un degré par passage, jusqu'à n, puis revient | 1 |
| `TRS n` | transpose la piste de n degrés jusqu'à la fin du pattern | 1 |
| `JMP n` | la ligne suivante est la ligne n | 1 |
| `NXT n` | à la fin du pattern, passe au pattern n | 1 |
| `CV1`–`CV8 n` | ajoute l'entrée CV × n % (±) à la note (1 V = une octave, dans la gamme), à la vélocité (DRUM) ou à X (MOD) | 1 |
| `ARP x` | arpège sur la durée de la note, forme x (liste fixe) | 2 |
| `VIB n` | vibrato de profondeur n | 2 |
| `RFX n` | la valeur de l'autre commande varie au hasard de ±n | 2 |
| `REF n` | regénère le pattern joué avec les réglages de GEN (idée du NerdSEQ : un pattern qui se renouvelle seul) | 2 |
| `TBL n` | lance la table n (petite suite de notes et de commandes, à la vitesse d'une ligne divisée) | 3 |

À l'écran, une commande occupe 3 lettres et 3 chiffres, en décimal. Son **nom complet** s'affiche dans l'en-tête quand on la règle : il n'y a rien à apprendre par cœur.

# 5. Contrôleurs

Messages, canaux, branchement H4MIDI et rattrapage des potards : `SeqSampler_Specs.md` § 1.

## 5.1 Launchpad

**Boutons du haut 1–8** : ils sont au-dessus des colonnes, donc ce sont les **pistes**. Appui = sélection.

**Colonne de droite** : appui bref = la vue reste ; bouton tenu = vue temporaire ou modificateur.

| Bouton | Appui bref | Tenu |
|---|---|---|
| A **LINE** | vue des 8 pistes, 8 lignes | **plan** : colonne = piste, rangée = page 1–8 ; un pad affiche cette page |
| B **TRCK** | vue d'une piste : ses 64 lignes en 8 × 8. **Une colonne = une page de 8 lignes**, lue de haut en bas, puis la colonne suivante | B + pad = dernière ligne (LAST) |
| C **PATT** | vue des patterns : colonne = piste, rangée = pattern | C + pad = lance la rangée sur les 8 pistes, depuis n'importe quelle vue |
| D **KEYS** | clavier de la piste ; 2e appui = REC (rouge) | clavier temporaire |
| E **GEN** | générateur (§ 6) ; nouvel appui = nouveau tirage | E + 1–8 = MAGIC sur cette piste, depuis n'importe quelle vue |
| F **PERF** | mode Performance (§ 7) ; nouvel appui = tous les effets arrêtés | F + 1–8 = mute, depuis n'importe quelle vue. Dans PERF, F + pad = verrou ; ailleurs, effets temporaires, arrêtés quand on relâche F |
| G **UNDO** | annule (16 actions au plus) | **CLEAR** : G + pad = vide la ligne (vue PATT : le pattern) ; G + 1–8 = vide le pattern joué ; étapes et presets dans leurs vues |
| H **REDO** | rétablit | **COPY** : H + source + destination (lignes, patterns, étapes ou presets, selon la vue). **C + H tenus** : copie une rangée entière (8 pistes) |

**Vue LINE**

- Appui bref sur une ligne vide : pose la dernière note jouée sur cette piste. Sur une ligne remplie : la vide.
- **Pad tenu + potards** : règle la ligne. Plusieurs pads tenus : la même variation sur chacun.
- L'appui sur un pad sélectionne aussi sa piste et, à l'arrêt, fait entendre la ligne.
- Une ligne posée après LAST est gardée, mais ne joue pas (« AFTER THE LAST LINE »).

**Vue PATT** : un pad = pattern demandé pour cette piste, **au relâchement** ; pad tenu + un autre de la même colonne = chaîne ; pad tenu + potard = règle ce pattern sans le lancer (REP, LAST) et sans casser la chaîne.

**Vue SONG** (pad 6 du LaunchControl ; nouvel appui = morceau ON / OFF)

- 64 étapes, lues de haut en bas comme la vue TRCK. Appui sur une case vide : pose une étape ; sur une case remplie : l'enlève ; pad tenu + potards : rangée et nombre de fois.
- ON pendant la lecture : départ à la mesure suivante (16 lignes). **Pad tenu + ▲** : joue à partir de cette étape.
- Les étapes ne sont pas couvertes par UNDO.

**Vue PRESETS** (pad 8 du LaunchControl)

- Pad = rappel : à la mesure suivante pendant la lecture (l'orange clignote), depuis la première ligne ; second appui = tout de suite, sans perdre la position. À l'arrêt : tout de suite.
- H + pad = sauver ; G + pad = effacer. Sur une case pleine, il faut appuyer une seconde fois pour confirmer.
- G bref : annule un rappel en attente, sinon revient à l'état d'avant le dernier rappel (H bref : y retourne). Un rappel vide l'historique UNDO.
- **Repartir de zéro** : G tenu + pad 8 du LaunchControl, deux fois, ou menu « Clear everything but the presets ». Efface tout ce que contient un preset (patterns, réglages, morceau, tempo…), à la mesure suivante pendant la lecture ; G bref revient en arrière. « Initialize » de Rack efface **aussi les presets**.
- Sur le MetaModule, les presets ne sont gardés que si le patch est sauvé.

**UNDO / REDO** : portent sur le contenu des patterns (lignes et LAST), pas sur les réglages de piste ni les valeurs des nouvelles lignes. Une action = un pad tenu avec tous ses réglages, un tour de potard, une passe de GEN, un MAGIC ou un enregistrement en direct entier. L'historique garde 40 patterns : moins de 16 actions si elles touchent plusieurs pistes. Il n'est pas sauvegardé.

**Vue KEYS**

- La note dure tant que le pad est tenu, piste mutée ou non. ◄ ► = octave (±3).
- À l'arrêt, avec REC : saisie pas à pas ; la note s'écrit au curseur, (cadre rouge à l'écran), qui avance de STEP lignes et boucle à LAST. G tenu + pad = silence. Le curseur part de la page affichée quand on active REC.
- En lecture, avec REC : enregistrement en direct, quantifié ou non (l'écart va alors dans `DLY`, si une colonne de commande est libre). LEN = durée d'appui. Quitter la vue arrête REC.
- Seulement les notes de la gamme : un degré par colonne, environ une quarte par rangée ; fondamentales en orange. Piste DRUM : 8 rangées de vélocité (forte en haut). Piste MOD : 64 valeurs, de bas en haut.

**LED** : note verte ; ligne avec commande orange ; probabilité ou condition en vert faible ; `OFF` orange faible ; tête de lecture **rouge faible sur une ligne vide, rouge moyen sur une ligne remplie** ; pad tenu rouge ; lignes après LAST éteintes. Bouton d'une piste : sélectionnée vert, mutée rouge, bref éclat orange quand elle joue.

## 5.2 LaunchControl

| Contrôle | Rôle |
|---|---|
| Pad 1 **LINE** | haut : NOTE VEL LEN PROB, FX1 VAL1 FX2 VAL2, de la ligne tenue ; sans pad tenu : valeurs des nouvelles lignes, comme les Seq*. Bas : libre |
| Pad 2 **TRCK** | haut : TYPE RATE SWNG LAST DIR TRSP GLID VGAT ; bas : SRCX SRCY RNGX RNGY TRIG (durée), puis 3 potards libres |
| Pad 3 **ROW** | la rangée du pad tenu, sur les 8 pistes : haut = NOTE, bas = VEL |
| Pad 4 **SETUP** | BPM SCAL ROOT FOLW CLKI (horloge : 1 par ligne ou 24 PPQN) STEP QUAN (ces deux derniers pour KEYS) ; bas : METR MVOL (métronome, § 2.3) |
| Pad 6 **SONG** | vue du morceau ; nouvel appui = ON / OFF. Clignote dans toutes les vues tant que le morceau est ON (l'en-tête de l'écran affiche alors « SONG ») |
| Pad 8 **PRESETS** | vue des 64 presets. **G tenu + pad 8, deux fois** : tout remettre à zéro sauf les presets |
| Pad 7 **FILL** | tenu : Fill actif, comme l'entrée FILL (orange) |
| Pad 5 | libre |
| ▲ | lecture / arrêt |
| ▼ tenu + potard | toutes les lignes remplies du pattern |
| ◄ ► | page de 8 lignes précédente / suivante ; **les deux ensemble = FOLW ON / OFF** (allumées en vert quand il est ON) |

Les vues PATT (REP en haut, LAST en bas, un potard par piste), GEN, PERF et SONG (PATT, REP, SONG, BPM) affichent leurs propres réglages sur les potards ; en les quittant, on retrouve la page d'avant. Les pads 1 à 4 du LaunchControl font aussi quitter ces vues, et PRESETS.

## 5.3 Page affichée et lecture

- **FOLW = OFF (défaut)** : la page affichée reste celle qu'on a choisie. Une tête de lecture n'est visible que si sa piste joue dans cette page. Une **mini-carte** par piste, en haut de l'écran, montre où en est la lecture.
- **FOLW = ON** : la page suit la piste sélectionnée en changeant **d'un coup** toutes les 8 lignes, jamais par défilement.
- La vue TRCK montre un pattern entier : aucun changement de page.

# 6. Générateur (GEN)

Reprend l'outil Fill du Polyend (où ? quoi ? quelles valeurs ?), avec écoute immédiate.

| Potard | Nom | Valeurs |
|---|---|---|
| 1 | **WHER** | RAND (au hasard), EUCL (euclidien), EVRY (toutes les n lignes), BLCK (n lignes pleines, n vides), EMPT (lignes vides), FULL (lignes remplies) |
| 2 | **DENS** | densité en %, nombre d'événements ou intervalle, selon WHER |
| 3 | **ROT** | décalage du résultat |
| 4 | **WHAT** | NOTE, VEL, LEN, PROB, FX1, FX2 |
| 5 | **HOW** | CNST (constante), RAMP (de LOW à HIGH, ou l'inverse), TRI (monte puis descend), RAND, WALK (marche au hasard, par petits intervalles) |
| 6, 7 | **LOW**, **HIGH** | plage des valeurs ; pour les notes : dans la gamme |
| 8 | **CMD** | commande à écrire (WHAT = FX1 / FX2), ou `ANY` : au hasard parmi RTR, RUP, RDN, DLY, GLD, RND, RVL, ACC |
| 9 | **SPAN** | page affichée ou pattern entier (jusqu'à LAST) |
| 10 | **REPL** | part des lignes existantes qui peuvent être remplacées, 0–100 % ; à 0, GEN ne fait que compléter |

- **Pistes visées** : la piste sélectionnée ; tenir plusieurs boutons 1–8 en vise plusieurs. Un pad de la grille choisit sa piste, sans rien écrire.
- VEL, LEN, PROB, FX1 et FX2 ne s'écrivent que sur les lignes qui ont une note. Un réglage de densité est gardé pour chaque WHER, et une plage LOW–HIGH pour chaque WHAT.
- **Essai** : rien n'est écrit tant qu'aucun potard n'a tourné et que E n'a pas été rappuyé. Ensuite le résultat s'entend et se voit sur la grille. **Quitter la vue le garde ; G l'annule** et rend le pattern de départ.
- **Tirage stable** : chaque ligne reçoit un rang au hasard, et DENS est un seuil sur ce rang. Monter DENS ajoute donc des lignes sans déplacer les autres ; la baisser les retire dans l'ordre inverse. E = nouveau tirage.
- **MAGIC** : E tenu + bouton de piste 1–8 = remplissage tout au hasard de cette piste, dans des bornes musicales (densité 25–75 %, gamme, vélocités) et sans toucher aux réglages de GEN. Repris du *Magic Fill* du NerdSEQ.
- Plusieurs passes s'enchaînent en changeant WHAT : notes, puis vélocités, puis commandes. Changer WHAT valide la passe précédente (un niveau d'UNDO par passe).

# 7. Mode Performance (PERF)

Colonne = effet, rangée = valeur. Un effet dure **tant que le pad est tenu**. Plusieurs effets peuvent agir ensemble.

| Col. | Effet | Rangées 1 à 8 |
|---|---|---|
| 1 | **REPEAT** : boucle les dernières lignes | 16, 8, 6, 4, 3, 2, 1, 1/2 |
| 2 | **ORDER** : ordre de lecture | REV, PEND, RND, DRNK, puis quatre ordres du NerdSEQ : pairs puis impairs, première-dernière (1 8 2 7…), 2 1 4 3…, chaque ligne deux fois |
| 3 | **TRSP** | +2 oct, +1 oct, +4, +2, −2, −4 degrés, −1 oct, −2 oct |
| 4 | **THIN** : probabilité générale | 90, 80, 70, 60, 50, 35, 20, 10 % |
| 5 | **ROLL** : répétitions | 2, 3, 4, 6, 8, 12, 16, au hasard |
| 6 | **GATE** : longueur | 5, 10, 25, 50, 75, 100, 200 %, tenue |
| 7 | **SPEED** | /4, /2, 2/3, 3/4, 4/3, 3/2, ×2, ×4 |
| 8 | **CHAOS** : notes au hasard dans la gamme | ±1, 2, 3, 4, 5, 7, 10, 14 degrés |

- **Début et fin** : REPEAT, ORDER et SPEED commencent, changent et s'arrêtent sur une ligne (la prochaine qui n'est pas encore préparée, soit une demi-ligne à une ligne et demie après l'appui). Les autres agissent dès la ligne suivante.
- **Pistes touchées** : boutons 1–8 (allumé = touchée). Toutes au départ ; le choix est gardé et sauvegardé.
- **Plusieurs pads dans une colonne** : le dernier appuyé l'emporte ; au relâchement, on revient au précédent, puis au verrou.
- **Verrouiller** un effet : F tenu + pad ; le même geste, ou un simple appui sur ce pad, le libère.
- **Retour en place** : la position normale continue d'avancer en silence. Au relâchement, la piste reprend là où elle serait sans l'effet. Ses changements de pattern (chaîne, `NXT`) et ses `JMP` ont lieu normalement ; les lignes jouées par l'effet ne déclenchent ni `JMP`, ni `NXT`, ni `TRS`.
- **REPEAT** reprend les lignes telles qu'on vient de les entendre (mêmes conditions `CND`, même degré d'`ACC`), même si la piste change de pattern. Passer à une boucle plus courte garde la même fin. **ORDER** s'applique dans la boucle quand les deux sont tenus.
- **GATE** est un % de la durée d'une ligne, et n'agit que sur les pistes NOTE. **ROLL** « au hasard » : 1, 2, 3, 4, 6 ou 8, tiré à chaque ligne.
- Avec SPEED ou REPEAT 1/2, le swing est ignoré.
- **Potards** : haut = THIN de chaque piste (100 % = tout joue), bas = TRSP de chaque piste. Ils agissent même sur les pistes non touchées et se combinent aux pads.
- **Mélanger les patterns** : C tenu fonctionne aussi depuis PERF, comme le remix de pistes du Polyend.
- **Tout arrêter** : F, ou quitter la vue : effets, verrous et potards. Rien ne reste actif sans être visible. Seuls les mutes restent.
- TRSP et CHAOS ne touchent pas les pistes DRUM. Sur les pistes MOD, seuls REPEAT, ORDER, THIN et SPEED agissent.
- LED : effet tenu orange, effet verrouillé rouge moyen, le reste en vert et orange faibles alternés par colonne.

# 8. Écran

Toile 240 × 140, règles des Seq* (`CLAUDE.md`, « Écrans de module »).

| Zone | Hauteur |
|---|---|
| En-tête : vue, page, piste et pattern, BPM, lecture ; messages et noms complets | 12 |
| Titres des colonnes : piste, type, mini-carte de la lecture | 10 |
| **8 lignes** de 10 px | 80 |
| 2 × 8 cases des potards | 38 |

**Huit colonnes de 28 px, au même endroit partout** : pistes, champs d'une ligne (vue TRCK) et potards. Le potard NOTE est donc sous la colonne NOTE.

```
LINE  P2/4      TRACK 3 · PATT 1      120 ▶
     1   2   3   4   5   6   7   8
09  C-3 100 E-4  .   .   .  +50  .
10   .   .   .   .   .   .   .   .
11  C-3  .  G-4 127  .   .   .   .     ← la tête descend, le texte ne bouge pas
…
```

- **Vue LINE** : numéro de ligne et 3 caractères par piste (note, vélocité pour DRUM, valeur X pour MOD), soit 34 caractères. Orange = la ligne porte une commande.
- **Vue TRCK** : toutes les colonnes de 8 lignes d'une piste : `09 C-3 100 1/2 100 RTR 004 GLD 020`, soit 34 caractères.
- Pad tenu : l'écran ne change pas de vue ; les cases des potards montrent les valeurs de la ligne tenue.
- Tête de lecture : fond rouge de la case, dans la colonne de sa piste.
- Vue PATT : longueur de chaque pattern non vide (`16x3` : joué 3 fois dans une chaîne) ; joué vert, demandé orange, chaîne encadrée.
- PERF : tableau des effets à la place des lignes, disposé comme la grille ; actif sur fond orange, verrouillé sur fond rouge. En-tête : pistes touchées. GEN : les lignes restent visibles, un trait orange marque celles qui viennent d'être générées ; si WHAT n'est pas NOTE, l'écran montre toutes les colonnes de la piste.

Vérifié dans le simulateur MetaModule (`scripts/mm_sim/SeqTracker_patches.py`) : tout tient en largeur. Le texte y est dessiné environ 1,5 px plus haut que dans Rack, d'où une correction dans `text()`.

# 9. Façade

28 HP comme les autres Seq*, écran 120 × 70 mm. PLAY, BPM, 12 entrées, 16 sorties groupées par piste (X au-dessus de Y), sortie CLICK à droite. Une LED par piste donne son type (NOTE vert, DRUM rouge, MOD orange).

# 10. Réalisation

| Fichier | Rôle |
|---|---|
| `src/SeqTracker.cpp` | module, MIDI, écran, menu, sauvegarde |
| `src/SeqTrackerSeq.hpp` | patterns, temps, commandes, sorties (sans Rack) |
| `src/SeqTrackerGen.hpp` | générateur, MAGIC, historique UNDO / REDO (sans Rack) |
| `src/SeqTrackerControl.hpp` | gestes, vues, LED (sans Rack) |
| `src/SeqTrackerLayout.hpp`, `res/SeqTracker.svg` | générés par `tools/SeqTracker/make_panel.py` |
| `tests/SeqTracker_test.cpp` | tests, MIDI simulé |

Repris des Seq* par copie adaptée : MIDI et LED, rattrapage des potards, gammes, horloge, planification des pas, aides de dessin.

| Étape | Contenu | Ce qu'on vérifie |
|---|---|---|
| 1 | moteur, commandes de base (RTR, DLY, GLD, CND), vues LINE et TRCK, écran, sorties | lisibilité de l'écran et confort de lecture sur le MetaModule |
| 2 | GEN, UNDO / REDO, KEYS et REC | vitesse de création d'un motif |
| 3 | PERF, PATT, chaînes, autres commandes V1 | jeu en direct |
| 4 | REP des chaînes, copie de rangée, FOLW par ◄ ►, morceau, presets | confort, durée des étapes |
| 5 (V2) | ARP, VIB, RFX | |
| 6 (V3) | tables | utile ou non, selon l'usage |

**État (2026-12-28)** : étapes 1 à 4 codées. À essayer sur le matériel.

CPU : 0,34 % du temps réel sur PC, 8 pistes chargées (moteur et contrôleurs, sans l'écran). À mesurer sur le MetaModule.

# 11. Points ouverts

Décidé le 2026-12-28 : pistes en haut et vues à droite (l'inverse des Seq*, mais la disposition du NerdSEQ avec un Launchpad) ; 8 patterns de 64 lignes par piste pour débuter ; 8 effets PERF fixes.

1. **FOLW = OFF par défaut** : à juger à l'usage.
2. Nom définitif.

# 12. Sources

- Manuel Polyend Tracker v1.6 (lu) : <https://cdn.shopify.com/s/files/1/0527/2557/9960/files/Polyend_Tracker_v.1.6-2.pdf> — Step Jump & Fill Tools, Performance Mode, listes des effets.
- Manuel NerdSEQ, firmware 3.03 (`tools/SeqTracker/nerdseq-manual-light.pdf`) — chapitres lus : piste modulaire et commandes FX (11), Fill Pattern (23), Launchpad integration (37).
