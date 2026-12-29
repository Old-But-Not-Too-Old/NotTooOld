# TRILOGIC — Guide utilisateur

**Module : TriLogic** · 18 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule))

<p align="center"><img src="img/TriLogic_panel.png" alt="Façade de TriLogic dans VCV Rack" width="324"></p>

TriLogic réunit **trois LFO à forme d'onde variable** et une **section logique analogique**. Chaque LFO couvre, avec un seul bouton, toute la plage qui va du LFO très lent (100 s par cycle) à l'audio (2 kHz). Il a une seule sortie, dont la forme passe en continu du sinus à l'aléatoire lissé, et un atténuateur de niveau.

La section logique compare les LFO deux à deux, LFO 1 avec LFO 2 puis LFO 2 avec LFO 3, et fournit quatre combinaisons : AND, OR, XOR et MIX.

TriLogic s'inspire du module **Halo** de Vostok Instruments. C'est une réalisation indépendante, ni affiliée à Vostok Instruments ni approuvée par eux ; le nom n'est cité que pour indiquer l'inspiration.


---

## 1. Démarrage rapide

1. Branchez **OUT** de LFO 1 sur une destination de modulation : la fréquence d'un filtre, par exemple. Par défaut, vous obtenez un sinus de 1 Hz, ±5 V.
2. Tournez **FREQ** : la moitié gauche de la course couvre 0,01 à 1 Hz, et 20 Hz arrive aux trois quarts.
3. Tournez **SHAPE** : la forme passe du sinus au triangle, aux rampes, au carré, puis à l'aléatoire.
4. Dosez l'amplitude avec **LEVEL**.
5. Branchez **AND** ou **XOR** de la ligne **LFO 1·2** : ces sorties combinent LFO 1 et LFO 2. Réglez les deux LFO sur des fréquences proches pour obtenir des motifs qui évoluent lentement.

Réglages par défaut : FREQ à 1 Hz (repère orange), SHAPE sur le sinus, LEVEL au maximum.

---

## 2. La façade

La façade comporte quatre bandeaux :

- **LFO 1, LFO 2, LFO 3** : trois lignes identiques, de gauche à droite.
  - **FREQ**, le grand bouton entouré de ses repères en Hz.
  - **SHAPE**, entouré des sept formes d'onde, chacune à la position où on l'obtient.
  - La colonne des **entrées CV** : FREQ en cyan, SHAPE en dessous.
  - Le bouton **LEVEL**.
  - La **sortie OUT** dans son cadre orange, surmontée de sa LED.
- **LOGIC** : huit sorties en deux lignes, LFO 1·2 et LFO 2·3. Les colonnes donnent l'opération : AND, OR, XOR, MIX.

Code couleur : l'orange marque les titres, les sorties et le repère de fréquence par défaut. Le cyan signale l'entrée de fréquence.

---

## 3. Une ligne LFO

| Commande | Rôle |
|---|---|
| **FREQ** (bouton) | Fréquence de 0,01 Hz à 2 kHz. Repères : 0,01 · 0,1 · **1 Hz** · 10 · 100 · 2k. L'infobulle de Rack affiche la valeur en Hz, et on peut aussi la taper au clavier. |
| **SHAPE** (bouton) | Morph continu entre les sept formes dessinées autour du bouton. L'infobulle donne le nom de la forme, ou les deux formes voisines et la proportion entre elles. |
| **FREQ** (entrée, cyan) | CV de fréquence en **1 V/oct**, ajoutée au bouton : +1 V double la fréquence, −1 V la divise par deux. |
| **SHAPE** (entrée) | CV de forme, ajoutée au bouton : **10 V parcourent toute la course**, et 1 V vaut environ 0,6 forme. |
| **LEVEL** | Atténuateur de 0 à 100 %. Il agit sur OUT, sur la LED **et** sur le signal envoyé à la section logique. |
| **OUT** + LED | Sortie ±5 V × LEVEL. La LED s'allume en vert pour les valeurs positives, en rouge pour les négatives. |

### Loi de fréquence

La courbe du bouton favorise les fréquences de LFO : les trois quarts de la course restent sous 20 Hz.

| Position du bouton | 0 | 25 % | 50 % | 70 % | 75 % | 85 % | 100 % |
|---|---|---|---|---|---|---|---|
| Fréquence | 0,01 Hz (100 s) | 0,1 Hz (10 s) | 1 Hz | 10 Hz | 20 Hz | 100 Hz | 2 kHz |

Avec la CV, la plage s'étend de 0,001 Hz à 4 kHz. Au-delà, elle est limitée à un quart de la fréquence d'échantillonnage.

Chaque entrée FREQ ne pilote que son propre LFO. On peut donc envoyer OUT d'un LFO dans l'entrée FREQ d'un autre sans que le premier se module lui-même.

### Les sept formes et le morph SHAPE

Les sept formes sont réparties à intervalles égaux sur la course, dans l'ordre des glyphes du panneau, de bas à gauche à bas à droite :

| Position | 0 % | 17 % | 33 % | 50 % | 67 % | 83 % | 100 % |
|---|---|---|---|---|---|---|---|
| Forme | Sinus | Triangle | Rampe montante | Rampe descendante | Carré | Aléatoire en escalier | Aléatoire lissé |

Entre deux formes voisines, la transition est continue. Le son ne saute jamais quand on tourne le bouton :

1. **Sinus → Triangle** : fondu enchaîné.
2. **Triangle → Rampe montante** : le sommet glisse vers la fin du cycle.
3. **Rampe montante → Rampe descendante** : le sommet revient vers le début du cycle, en repassant par le triangle.
4. **Rampe descendante → Carré** : la pente se raidit jusqu'au créneau.
5. **Carré → Aléatoire en escalier** : fondu enchaîné. L'aléatoire en escalier est un sample & hold qui tire une nouvelle valeur à chaque cycle.
6. **Aléatoire en escalier → Aléatoire lissé** : le passage d'une valeur à la suivante s'allonge jusqu'à occuper tout le cycle.

Toutes les formes sont en phase : minimum en début de cycle, maximum à mi-cycle. Le carré est haut pendant la première moitié du cycle. On peut donc changer de forme sans décaler les LFO les uns par rapport aux autres.

En audio, les fronts raides (carré, chute des rampes, sauts aléatoires) durent au moins deux échantillons, ce qui limite le repliement (aliasing). Aux fréquences de LFO, ils restent parfaitement nets.

---

## 4. Section LOGIC

Deux lignes de quatre sorties :

- Ligne **LFO 1·2** : A = LFO 1, B = LFO 2.
- Ligne **LFO 2·3** : A = LFO 2, B = LFO 3.

LFO 2 participe donc aux deux lignes.

| Sortie | Formule | Plage (LEVEL à 100 %) |
|---|---|---|
| **AND** | minimum(A, B) | ±5 V |
| **OR** | maximum(A, B) | ±5 V |
| **XOR** | maximum − minimum (écart entre A et B) | 0 à 10 V |
| **MIX** | moyenne (A + B) / 2 | ±5 V |

A et B sont les signaux des LFO **après LEVEL**, c'est-à-dire exactement ce qui sort sur leurs jacks OUT. LEVEL sert donc aussi à doser chaque LFO dans la logique. Avec LFO 1 à 100 % et LFO 2 à 30 % :

- MIX 1·2 est dominé par LFO 1 ;
- AND et OR découpent LFO 1 avec une version réduite de LFO 2.

Ce que font les opérations :

- Avec **deux carrés**, AND, OR et XOR se comportent comme de vraies portes logiques. AND est haut quand les deux LFO sont hauts, OR quand au moins un l'est. XOR monte à 10 V quand ils diffèrent et retombe à 0 V quand ils sont égaux.
- Avec des **formes continues** (sinus, rampes, aléatoire lissé), on obtient des combinaisons « analogiques ». AND suit toujours le plus bas des deux signaux, OR le plus haut. XOR mesure l'écart entre eux et MIX en fait la moyenne.
- Les sorties ne sont calculées que si au moins un jack de leur ligne est branché.

---

## 5. Idées de patch

- **Modulation lente qui ne se répète pas** : réglez les trois LFO entre 0,05 et 0,3 Hz, sur des formes différentes. Utilisez **MIX 1·2** et **MIX 2·3** comme deux modulations liées mais distinctes.
- **Rythmes polymétriques** : mettez les trois LFO sur le carré (SHAPE à 67 %), à des fréquences dans des rapports simples, par exemple 1, 1,5 et 2 Hz. XOR 1·2 et AND 2·3 produisent alors des gates.
- **Modulation croisée** : envoyez OUT de LFO 2 dans FREQ de LFO 1 et réglez la profondeur avec LEVEL de LFO 2. Si LFO 2 est sur l'aléatoire en escalier, la vitesse de LFO 1 change à chaque cycle de LFO 2.
- **Forme qui évolue** : envoyez OUT de LFO 3, très lent, dans l'entrée SHAPE de LFO 1. LFO 1 parcourt alors lentement ses sept formes.
- **Audio** : à 100 Hz ou plus, OUT devient un oscillateur à forme variable. XOR et MIX de deux LFO légèrement désaccordés donnent des battements et des timbres à la façon d'un ring modulator.

---

## 6. Notes techniques

- Sorties : ±5 V × LEVEL ; XOR : 0 à 10 V × LEVEL.
- Le calcul s'adapte aux branchements : une forme qui n'alimente ni OUT, ni la LED, ni la logique n'est pas calculée. Les phases tournent toujours, pour garder les relations entre LFO.
- Le menu **Initialize** remet les réglages par défaut et les trois phases à zéro.
- Pour les développeurs : le panneau et les positions sont générés par `tools/TriLogic/make_panel.py`, le DSP est dans `src/TriLogicDsp.hpp` et les tests dans `tests/TriLogic_test.cpp`.

---

## Annexe : 4ms MetaModule

Le module est identique sur le MetaModule, avec les mêmes commandes et le même comportement. Il n'a pas de menu contextuel.
