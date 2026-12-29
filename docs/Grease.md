# GREASE — Guide utilisateur

**Module : Grease** · 8 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo

<p align="center"><img src="img/Grease_panel.png" alt="Façade de Grease dans VCV Rack" width="144"></p>

Grease est un **overdrive** qui va de la pédale « blues » à la distorsion franche. Sur la première moitié de la course de DRIVE, il **épaissit** le son, lui donne de la chaleur et du grain sur les attaques, en gardant le son d'origine reconnaissable. Au-delà des trois quarts, il devient **bien sale**.

Il a été pensé d'abord pour les **lignes de basse acides** (type 303), avec trois idées en tête :

- **la basse reste ferme** : le grave profond ne passe pas par la saturation ;
- **les accents et la résonance ressortent** : plus une note est forte, plus elle sature ;
- **le volume ne bouge presque pas** quand on tourne DRIVE : on règle la couleur, pas le niveau.

Il fonctionne aussi très bien sur des percussions, un bus de batterie, un pad ou une voix de synthé.

---

## 1. Démarrage rapide

1. Branchez la sortie de votre voix (par exemple **Acid303**) sur **IN L**.
2. Branchez **OUT L** et **OUT R** vers votre mixeur (une source mono sort sur les deux sorties).
3. C'est tout : le réglage par défaut donne déjà un grain bien audible, au même niveau que le son d'origine.
4. Tournez **DRIVE** pour doser le grain, **TONE** pour la brillance, **COLOR** pour passer d'un grain serré à un grain gras.

Pour comparer avec le son d'origine, utilisez le bypass de Rack (clic droit › Bypass, ou Ctrl+E).

---

## 2. La façade

De haut en bas :

| Zone | Contrôles |
|---|---|
| Haut | **DRIVE** (grand bouton) et LED **CLIP** |
| Couleur | **TONE**, **COLOR** |
| Sortie | **MIX**, **LEVEL** |
| Entrées CV (zone grise) | petit bouton **ATTEN** au-dessus de **DRIVE CV**, puis **TONE CV**, **MIX CV** |
| Audio | **IN L**, **IN R** ; **OUT L**, **OUT R** (cadre orange) |

---

## 3. Les réglages

### DRIVE — la quantité de saturation

| Position | Effet |
|---|---|
| 0 % | Transparent : aucune saturation. |
| 15–25 % | Saturation légère : le son s'épaissit à peine, effet « chaleur ». |
| 35 % (défaut) | Grain net : le son s'épaissit, les attaques et les accents prennent du mordant. |
| 50–65 % | Overdrive franc, encore lisible : la pédale poussée. |
| 75–90 % | Distorsion : le son d'origine s'efface derrière le grain, ça devient sale. |
| 100 % | Le maximum : écrêtage presque carré, bien sale. |

Le niveau de sortie est **compensé automatiquement**, et cette compensation suit le niveau réel du signal : le volume reste à peu près constant sur toute la course (à environ ±1,5 dB jusqu'à 80 %, un peu plus fort tout en haut), et les fins de notes ne remontent pas.

Grease est calibré pour un signal modulaire courant (±5 V, comme Acid303). Un signal plus faible sature moins, un signal plus chaud sature plus ; le niveau de sortie suit celui de l'entrée.

La LED **CLIP** (rouge) montre quand la saturation travaille. Sur une ligne de basse, elle doit surtout s'allumer sur les accents et les pics de résonance : c'est le signe que Grease suit la dynamique.

### TONE — la brillance

- **Au centre (50 %, défaut)** : neutre, rien n'est filtré.
- **Vers la gauche (DARK)** : plus sombre. Un passe-bas descend progressivement jusqu'à 1,5 kHz : le grain s'arrondit, idéal pour une basse « crémeuse ».
- **Vers la droite (BRIGHT)** : plus brillant (jusqu'à +5 dB d'aigu au-dessus de 2,5 kHz) : plus d'attaque et de mordant.

Un petit repère orange marque le centre. TONE se module par l'entrée **TONE CV**.

### COLOR — de serré à gras

COLOR règle d'un seul geste **la couleur du grain** : la forme de la saturation, la quantité de bas-médium qui sature et la fréquence sous laquelle la basse reste propre.

| Position | Son |
|---|---|
| **0 % (TIGHT)** | Serré et « transistor » : saturation symétrique, seul le haut-médium sature, tout le grave sous 250 Hz reste intact. Défini, mordant, un peu plus léger en grain. |
| **50 % (défaut)** | Équilibre : un peu de chaleur « lampe », le bas-médium participe, la basse reste propre sous 100 Hz. |
| **100 % (FAT)** | Gras et « lampe » poussée : saturation très asymétrique, le bas-médium sature aussi, seul le grave sous 40 Hz est protégé. Rond, épais, plus brouillon. |

COLOR change aussi la quantité de grain : à DRIVE 35 %, la distorsion est environ cinq fois plus forte à 100 % qu'à 0 %. En montant COLOR, vous pouvez donc baisser DRIVE.

Le bas-médium et le grave qui ne saturent pas ne sont pas perdus : ils passent propres, à leur niveau d'origine. Quand rien ne sature (DRIVE à 0), COLOR n'a aucun effet : la réponse reste parfaitement plate.

### MIX — dry / wet

Mélange le son d'origine (**DRY**, à gauche) et le son saturé (**WET**, à droite). Défaut : 100 % WET.

C'est l'outil de la **saturation parallèle** : DRIVE assez haut et MIX vers 30–50 % donnent beaucoup de densité tout en gardant l'attaque intacte du son d'origine. Les deux sons sont parfaitement en phase : pas d'effet de filtre en peigne quand on les mélange.

### LEVEL — le volume de sortie

De silence à **+6 dB**. Défaut : **0 dB**, vers 70 % de la course (la valeur exacte s'affiche au survol).

---

## 4. Entrées CV

| Entrée | Rôle |
|---|---|
| **DRIVE CV** | Module DRIVE. Son effet passe par le petit bouton **ATTEN** : à fond à droite (défaut), ±5 V = ±50 % de DRIVE ; au centre, aucun effet ; à gauche, effet inversé. |
| **TONE CV** | S'ajoute au bouton TONE : ±5 V = ±50 % (de −5 V à +5 V, on parcourt toute la course depuis le centre). |
| **MIX CV** | S'ajoute au bouton MIX : 0 à 10 V = 0 à 100 %. |

**Idées de modulation** :

- l'enveloppe de votre voix (sortie ENV d'Acid303) sur **DRIVE CV**, ATTEN à environ 50 % : le grain suit chaque note ;
- la même enveloppe, ou une enveloppe d'accent, sur **TONE CV** : le grain s'ouvre sur l'attaque et s'assombrit sur la fin de la note ;
- un LFO lent sur **MIX CV** : la saturation va et vient ;
- une gate de séquenceur sur **MIX CV** (MIX à 0 %) : la saturation n'arrive que sur certains pas ou certaines mesures.

---

## 5. Stéréo et mono

- **Une seule entrée branchée** (IN L **ou** IN R) : le son est traité une fois et sort à l'identique sur **OUT L et OUT R**.
- **Les deux entrées branchées** : chaque côté est traité séparément, avec les mêmes réglages. L'image stéréo est conservée.
- Une entrée **polyphonique** est mélangée en un seul canal.

---

## 6. Recettes

| Usage | DRIVE | TONE | COLOR | MIX |
|---|---|---|---|---|
| **303 subtile** | 20 % | 50 % | 50 % | 100 % |
| **303 grain net** (le défaut) | 35 % | 50 % | 50 % | 100 % |
| **303 crémeuse** | 50 % | 35 % | 65 % | 100 % |
| **303 mordante**, accents qui crient | 65 % | 65 % | 25 % | 100 % |
| **303 sale** (distorsion franche) | 85 % | 45 % | 60 % | 100 % |
| **Basse en parallèle** (densité sans perdre l'attaque) | 90 % | 45 % | 55 % | 35 % |
| **Bus de batterie** (stéréo) | 25 % | 55 % | 45 % | 50 % |
| **Pédale blues** sur un lead | 55 % | 50 % | 85 % | 100 % |

Ajustez ensuite LEVEL si besoin.

---

## 7. Menu contextuel

**Oversampling** (clic droit sur le module dans Rack) :

- **x4** (défaut) : qualité maximale, aucun aigu parasite audible même à fond.
- **x2 (eco)** : un peu moins de CPU ; à DRIVE très élevé sur des sons très aigus, un léger grain parasite peut apparaître dans l'aigu.

Le choix est enregistré dans le patch. La différence de CPU est faible : gardez x4 sauf si votre patch est vraiment chargé.

---

## 8. Bon à savoir

- **Latence** : Grease retarde le son d'environ **0,6 ms** (29 échantillons à 48 kHz en x4, 23 en x2). C'est inaudible, mais si vous mélangez Grease avec une copie non traitée du même son dans un mixeur, utilisez plutôt **MIX**, qui compense ce retard.
- **Bypass de Rack** (clic droit › Bypass, ou Ctrl+E) : IN L passe directement vers OUT L et IN R vers OUT R, sans retard ni traitement.
- **CPU** : léger. Environ 0,5 % d'un cœur de PC en mono et 1 % en stéréo (x4).
- **Rien n'est branché en entrée** : les sorties restent à 0 V.

---

## 9. Caractéristiques

| | |
|---|---|
| Format | 8 HP, VCV Rack 2 |
| Entrées audio / sorties | 2 / 2 (stéréo, normalisation mono vers les deux sorties) |
| Entrées CV | DRIVE CV (avec atténuverteur), TONE CV, MIX CV |
| Niveau nominal | ±5 V |
| Gain maximal de la saturation | +40 dB |
| Grave protégé (selon COLOR) | sous 250 Hz (TIGHT) à sous 40 Hz (FAT), 24 dB/octave |
| Suréchantillonnage | x4 (défaut) ou x2 |
| Latence | 0,6 ms en x4, 0,5 ms en x2 (à 48 kHz) |

---

## Annexe : 4ms MetaModule

Grease fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, même son.
