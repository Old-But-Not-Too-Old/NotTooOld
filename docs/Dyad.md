# DYAD — Guide utilisateur

**Module : Dyad** · 18 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Dyad_panel.png" alt="Façade de Dyad dans VCV Rack" width="324"></p>

Dyad est un **double oscillateur au caractère analogique**. Ses deux sections, OSC 1 à gauche et OSC 2 à droite, sont **totalement indépendantes**. Elles ont les mêmes commandes et ne diffèrent que par la forme d'onde vers laquelle les emmène le bouton **WAVESHAPE** :

- **OSC 1** : du **sinus** à la **dent de scie** ;
- **OSC 2** : du **sinus** au **carré**.

Au repos, les deux oscillateurs produisent un sinus très pur. Chaque section a :

- une FM réglable, exponentielle ou linéaire ;
- une entrée de hauteur atténuable et inversable, PROC ;
- deux sorties identiques : l'une va au mixeur, l'autre peut moduler l'autre oscillateur.

Dyad s'inspire de l'oscillateur double **Buchla 258t** : deux sections indépendantes, l'une qui va du sinus à la dent de scie, l'autre du sinus au carré. C'est une réalisation indépendante, ni affiliée à Buchla ni approuvée par Buchla ; le nom n'est cité que pour indiquer l'inspiration.

---

## 1. Démarrage rapide

1. Branchez une sortie de **OSC 1 OUT** sur votre mixeur, en passant par un VCA si besoin. Vous entendez un sinus à C4 (261,6 Hz).
2. Branchez un séquenceur ou un clavier sur le jack **V/OCT** d'OSC 1.
3. Tournez **WAVESHAPE** (le bouton marqué ∿ … ⩘) : le sinus se transforme progressivement en dent de scie.
4. Faites la même chose avec OSC 2 : son WAVESHAPE mène au carré.
5. Pour une première modulation croisée, reliez la seconde sortie d'OSC 2 à l'entrée **FM** d'OSC 1. Ouvrez ensuite le bouton **FM** d'OSC 1.

Réglages par défaut :

- FREQ sur C4 (repère orange « C4 ») ;
- FINE et PROC au centre ;
- FM et WAVESHAPE à 0 ;
- FM en mode EXP, couplage AC actif, caractère analogique désactivé.

---

## 2. La façade

Le panneau est coupé en deux dans le sens vertical. Chaque moitié contient un oscillateur complet, avec ses entrées en bas et ses sorties dans un cadre orange tout en bas.

Chaque bouton de CV est relié par un trait vertical au jack qui le concerne. Une couleur distingue chaque type d'entrée :

- **cyan** pour la **FM** (bouton marqué « FM ») ;
- **violet** pour le **Processing** (bouton entouré de **−** et **+**) ;
- **gris** pour le **WAVESHAPE** (bouton entouré des formes d'onde).

### 2.1 Commandes d'un oscillateur

| Élément | Rôle |
|---|---|
| **FREQ** (grand bouton) | Fréquence de 5 Hz à 20 kHz. La loi est exponentielle : chaque octave occupe la même course. Les graduations en Hz (5Hz, 20, 100, 1k, 5k, 20kHz) sont exactes quand FINE est au centre et qu'aucune CV n'est branchée. Le repère orange **C4** est la position par défaut (261,6 Hz). |
| **FINE** | Accord fin, ±1 demi-ton. Au centre, aucun décalage. |
| **LIN / EXP** (interrupteur) | Mode de la FM : **EXP** en bas (exponentielle), **LIN** en haut (linéaire). Voir §5. |
| **FM** (bouton cyan) | Profondeur de la FM, de 0 à 100 %. À 0, l'entrée FM est sans effet. |
| **PROC** (bouton violet, **−** / **+**) | Atténuverteur de l'entrée PROC, de −100 % à +100 %. Au centre, l'entrée PROC est sans effet. Voir §4. |
| **WAVESHAPE** (bouton gris) | Forme d'onde, de 0 % (sinus, à gauche) à 100 % (dent de scie ou carré, à droite). Voir §3. |

Le rappel « ∿ → ⩘ » (OSC 1) ou « ∿ → ⊓ » (OSC 2), en haut à droite de chaque section, indique la forme d'onde atteinte à 100 %.

### 2.2 Entrées

4 entrées par oscillateur, de gauche à droite : **PROC, FM, SHAPE, V/OCT**.

| Entrée | Effet |
|---|---|
| **PROC** | Hauteur, dosée et inversable par le bouton PROC (§4). |
| **FM** | Modulation de fréquence, dosée par le bouton FM et selon le mode LIN / EXP (§5). |
| **SHAPE** | S'ajoute au bouton WAVESHAPE : **+5 V parcourent toute la course** (0,2 par volt). Le résultat est borné entre 0 et 100 %. |
| **V/OCT** | Hauteur, 1 V par octave. 0 V laisse la fréquence réglée par FREQ et FINE. |

Les deux oscillateurs ne partagent aucune entrée et n'ont aucune normalisation interne : une CV branchée sur OSC 1 n'agit pas sur OSC 2.

### 2.3 Sorties

Chaque oscillateur a **deux sorties identiques**, reliées par un trait orange dans le cadre **OSC 1 OUT** / **OSC 2 OUT**. On peut en envoyer une vers le mixeur et utiliser l'autre pour moduler, sans multiple.

---

## 3. Les formes d'onde (WAVESHAPE)

### OSC 1 : sinus → dent de scie

La forme est obtenue par **distorsion de phase** d'un sinus. En tournant le bouton, la descente du cycle devient de plus en plus raide et la montée de plus en plus lente :

- **0 %** : sinus pur ;
- **50 %** environ : une « scie douce » aux harmoniques encore arrondies ;
- **100 %** : dent de scie montante (montée lente, chute rapide).

Le son s'enrichit de façon régulière sur toute la course, avec toutes les harmoniques (paires et impaires).

### OSC 2 : sinus → carré

La forme est obtenue en **saturant** un sinus de plus en plus fort, ce qui aplatit ses sommets :

- **0 %** : sinus pur ;
- jusqu'à **50 %** environ, le son reste très proche du sinus : la loi du bouton est volontairement lente au début, pour un réglage fin des premières harmoniques ;
- **100 %** : carré aux fronts raides.

Le carré ne contient que des harmoniques impaires : le timbre est plus creux que celui d'OSC 1.

### Dans les aigus

Les deux formes restent des signaux continus, sans saut brusque. La raideur des fronts est automatiquement limitée selon la hauteur jouée, ce qui évite le repliement (aliasing) sans traitement coûteux. Conséquence audible : **dans l'extrême aigu, la scie et le carré deviennent plus ronds**, et à 100 % ils se rapprochent du sinus au-delà de quelques kHz. C'est le comportement attendu.

### Moduler WAVESHAPE

L'entrée SHAPE s'ajoute au bouton. Avec le bouton à 0 et un LFO unipolaire 0 à 5 V, on parcourt toute la course. Avec le bouton à 50 % et un LFO bipolaire ±2,5 V, on balaie autour du milieu. Moduler SHAPE à l'audio, par exemple avec la sortie de l'autre oscillateur, donne des timbres proches de la FM.

---

## 4. Hauteur : FREQ, FINE, V/OCT et PROC

Les quatre sources s'additionnent :

> hauteur = FREQ + FINE + V/OCT + (PROC × bouton PROC)

- **V/OCT** suit le standard 1 V par octave.
- **PROC** est une seconde entrée de hauteur, avec un atténuverteur :
  - à **+100 %**, elle se comporte exactement comme V/OCT (1 V = 1 octave) ;
  - à **−100 %**, elle inverse la CV (+1 V fait descendre d'une octave) ;
  - entre les deux, elle dose la CV : à 8 %, 1 V donne environ un demi-ton.

  C'est l'entrée idéale pour un **vibrato** (un LFO dosé finement), une **enveloppe de hauteur** ou un **glissement** inversé.

- La fréquence maximale est limitée à 45 % de la fréquence d'échantillonnage (environ 21,6 kHz à 48 kHz).
- Avec des CV négatives sur V/OCT ou PROC, la fréquence descend **sous 5 Hz** : Dyad peut alors servir de LFO sinusoïdal, en dent de scie ou carré. Avec −5 V sur V/OCT et FREQ au minimum, on obtient environ 0,16 Hz.

---

## 5. FM (entrée FM, bouton FM, interrupteur LIN / EXP)

Le signal de l'entrée FM est multiplié par la valeur du bouton FM, puis appliqué selon le mode choisi.

### EXP (exponentielle, interrupteur en bas, par défaut)

La FM agit sur la hauteur, comme une CV V/OCT : **à 100 %, 1 V décale d'une octave**. Le résultat est musical à faible dose, mais la hauteur moyenne dérive quand la profondeur augmente : le son « monte » avec la FM.

### LIN (linéaire, interrupteur en haut)

La FM agit directement sur la fréquence : **à 100 %, 1 V décale de 400 Hz**, quelle que soit la note. ±5 V à pleine profondeur donnent donc ±2 000 Hz autour de la fréquence de base.

- La hauteur perçue reste stable quand on ouvre la FM. C'est le mode des sons de cloche et de métal, avec des rapports de fréquence simples entre les deux oscillateurs.
- Si la modulation ferait passer la fréquence sous 0 Hz, l'oscillateur s'arrête momentanément au lieu de repartir à l'envers (pas de « through-zero »). Avec une note grave et une FM profonde, cela produit un son haché, plus dur.

### Couplage AC (menu contextuel, actif par défaut)

Un filtre passe-haut à **5 Hz** retire la composante continue de l'entrée FM. Une tension continue ou un décalage dans le modulateur ne désaccorde donc pas l'oscillateur.

Ce filtre **coupe aussi les LFO lents** : un LFO à 1 Hz dans l'entrée FM n'aura presque aucun effet. Pour un vibrato ou une modulation lente, utilisez **PROC**, ou décochez le couplage AC dans le menu (§7).

---

## 6. Idées de patch

- **FM croisée** : sortie 2 d'OSC 2 → entrée FM d'OSC 1, en mode LIN. Accordez OSC 2 sur un rapport simple avec OSC 1 (même note, octave, quinte), puis ouvrez FM : on passe du sinus à la cloche.
- **Timbre suiveur** : sortie 2 d'OSC 1 → entrée SHAPE d'OSC 2, WAVESHAPE d'OSC 2 vers 30 %. Le carré « respire » au rythme d'OSC 1.
- **Deux voix accordées** : un seul séquenceur, câblé (via un multiple) sur les deux V/OCT. Réglez l'intervalle avec FREQ et FINE d'OSC 2. Comme les sections sont indépendantes, il faut bien deux câbles.
- **Vibrato** : un LFO à 5 Hz sur PROC, bouton PROC vers +5 %.
- **Modulateur et porteuse** : OSC 2 en LFO (V/OCT à −5 V ou FREQ au minimum avec PROC négatif) → SHAPE ou PROC d'OSC 1.
- **Sous-oscillateur** : OSC 2 accordé une octave sous OSC 1, WAVESHAPE à 100 %, les deux mélangés.

---

## 7. Menu contextuel (VCV Rack)

Clic droit sur le module :

| Option | Effet |
|---|---|
| **AC-coupled FM (5 Hz high-pass)** | Coché par défaut. Filtre passe-haut sur l'entrée FM des deux oscillateurs (§5). Décochez-le pour moduler la FM avec des signaux lents ou continus. |
| **Analog character (drift + asymmetry)** | Décoché par défaut. Ajoute une lente dérive aléatoire de la hauteur (environ ±1 cent) et une légère asymétrie de la forme d'onde, qui apporte quelques harmoniques paires. Les deux oscillateurs dérivent indépendamment, ce qui fait légèrement battre deux sons à l'unisson. |

Ces deux réglages concernent les deux oscillateurs à la fois et sont enregistrés dans le patch.

---

## 8. Niveaux et CPU

- Les sorties délivrent **±5 V crête** (10 V crête à crête), quelle que soit la forme d'onde.
- Les entrées sont mono : sur un câble polyphonique, seul le canal 1 est utilisé.
- Un oscillateur dont **aucune sortie n'est branchée ne calcule rien**.

---

## 9. Dépannage

| Symptôme | Cause probable |
|---|---|
| Aucun son | Rien n'est branché sur les sorties de cet oscillateur : il est alors arrêté. |
| L'entrée FM ne fait rien | Bouton FM à 0. Ou modulateur trop lent (moins de 5 Hz) avec le couplage AC actif : utilisez PROC, ou décochez « AC-coupled FM ». |
| L'entrée PROC ne fait rien | Bouton PROC au centre. |
| La hauteur monte quand j'ouvre la FM | Mode EXP : c'est normal. Passez en LIN pour une hauteur stable. |
| Son haché, saccadé en FM | Mode LIN avec une FM plus forte que la fréquence de base : l'oscillateur s'arrête à chaque passage sous 0 Hz. Montez la note ou baissez la profondeur. |
| OSC 2 reste sinusoïdal sur la moitié de la course de WAVESHAPE | Normal : la loi est lente au début pour régler finement les premières harmoniques. |
| La scie ou le carré sonne rond dans l'aigu | Limitation anti-repliement, voulue (§3). |
| La fréquence ne correspond pas aux graduations | FINE n'est pas au centre, ou une tension est présente sur V/OCT, PROC (avec le bouton PROC ouvert) ou FM. |
| Une CV sur OSC 1 n'agit pas sur OSC 2 | Les deux oscillateurs sont indépendants, sans normalisation : câblez chaque section. |
| Légère instabilité de la hauteur | « Analog character » est coché dans le menu. |

---

## Annexe : 4ms MetaModule

- Le panneau et toutes les commandes sont identiques sous Rack et sur le MetaModule, y compris l'interrupteur LIN / EXP.
- Le menu contextuel n'existe pas sur le MetaModule. Les deux options du §7 y restent sur leur valeur par défaut : **couplage AC actif**, **caractère analogique désactivé**. Pour moduler la hauteur avec un LFO lent, utilisez donc l'entrée PROC.
- Un oscillateur dont aucune sortie n'est branchée ne calcule rien : n'utiliser qu'une section divise le coût CPU par deux environ.
