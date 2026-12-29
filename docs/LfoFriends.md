# 8 LFO FRIENDS — Guide utilisateur

**Module : 8 LFO Friends** · 32 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono (canal 1 de chaque entrée)

<p align="center"><img src="img/LfoFriends_panel.png" alt="Façade de 8 LFO Friends dans VCV Rack" width="576"></p>

8 LFO Friends est une banque de huit LFO indépendants qui partagent quelques commandes globales :
une entrée d'horloge, une entrée de reset, une modulation globale de fréquence, une *courbe* globale des formes d'onde et un *décalage de phase* global.
Chaque LFO a son propre morphing de forme d'onde, sa fréquence (ou son rapport d'horloge), son niveau, son offset, et deux sorties (normale et inversée).

---

## 1. Vue d'ensemble du panneau

### Section du haut : commandes globales

| Commande | Type | Description |
|---|---|---|
| **CLOCK** | Entrée (trigger) | Horloge de tempo. Dès qu'un câble est branché, tous les LFO passent en *mode horloge* (voir §3). |
| **RESET** | Entrée (trigger) | Redémarre tous les LFO à la phase 0 (voir §7). |
| **FREQ MODULATION – CV** | Entrée | Module la fréquence (ou le rapport) des 8 LFO. |
| **FREQ MODULATION – ATVT** | Atténuverteur | Dose le CV FREQ de −1 (inversé) à +1 (plein), en passant par 0 (sans effet). |
| **CURVE** | Bouton | Façonne les segments des rampes et du triangle : logarithmique ← linéaire → exponentielle. |
| **CURVE – CV / ATVT** | Entrée / atténuverteur | Commande en CV de la courbe. |
| **PHASE** | Bouton | Décalage de phase entre deux LFO consécutifs, de 0 à 45°. |
| **PHASE – CV / ATVT** | Entrée / atténuverteur | Commande en CV du décalage de phase. |

Chaque bouton **ATVT** (atténuverteur) porte un petit repère en haut qui marque le centre (zéro), avec **−** à gauche et **+** à droite. Au centre, le CV n'a aucun effet. Vers la droite, il s'applique normalement ; vers la gauche, il s'applique inversé. Les trois ATVT sont à **0** par défaut : un module qu'on vient d'ajouter ignore donc ses entrées CV tant qu'on n'a pas tourné ces boutons.

### Section LFO : 8 colonnes (numérotées de 1 à 8)

De haut en bas, chaque colonne comporte :

| Commande | Description |
|---|---|
| **WAVE** | Morphing continu de la forme d'onde (voir §4). |
| **FREQ** | Fréquence en Hz (sans horloge) ou rapport d'horloge (horloge branchée). |
| **OFFS** | Offset de la sortie, de −5 V à +5 V. |
| **LVL** | Niveau de sortie (atténuateur), de 0 à 1. |
| **OUT** | Sortie du LFO. |
| **INV** | Sortie inversée du LFO (dans le cadre clair, sous OUT). |

---

## 2. Signal de sortie

Pour chaque LFO :

```
OUT = (5 V × LVL × forme d'onde) + OFFS
INV = −OUT
```

- Avec LVL = 1 et OFFS = 0, la sortie varie de ±5 V.
- La plage maximale est de **−10 V à +10 V** (LVL = 1 avec OFFS = ±5 V). La sortie ne dépasse jamais ces limites, quels que soient les réglages.
- INV est exactement l'opposé de OUT, **offset compris** : un LFO avec un offset de +5 V donne −5 V sur INV.

**Recettes unipolaires**

| Plage voulue | LVL | OFFS |
|---|---|---|
| 0 à +10 V | 1,0 | +5 V |
| 0 à +5 V | 0,5 | +2,5 V |
| −5 à +5 V (par défaut) | 1,0 | 0 V |
| Léger vibrato autour d'une tension fixe | 0,1 | 0 V (ou n'importe quel décalage) |

---

## 3. Fréquence : deux modes

Le mode est choisi automatiquement par le jack **CLOCK** : rien de branché, mode libre ; un câble branché, mode horloge.

### 3.1 Mode libre (pas d'horloge branchée)

- Le bouton FREQ règle la fréquence de **0,02 Hz à 400 Hz**, sur une échelle exponentielle (le milieu de la course correspond à environ 2,8 Hz).
- Le **CV FREQ MODULATION** suit la loi **1 V/octave**, dosé par l'ATVT : avec l'ATVT à +1, +1 V double la fréquence de tous les LFO et −1 V la divise par deux.
- Par sécurité, les fréquences sont plafonnées en interne à 2 kHz.

### 3.2 Mode horloge (horloge branchée)

- Envoyer **un trigger par temps** (par exemple une horloge à 120 BPM). À ×1, un LFO fait **un cycle par impulsion d'horloge**.
- Le bouton FREQ choisit alors un **rapport d'horloge** parmi 11 crans :

| Cran | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Rapport | 1/32 | 1/16 | 1/8 | 1/4 | 1/2 | **1** | 2 | 4 | 8 | 16 | 32 |

  Tout à gauche, le plus lent (division par 32) ; au centre, ×1 ; tout à droite, le plus rapide (multiplication par 32).

- Le **CV FREQ MODULATION** décale le choix du rapport : **1 V = 1 cran** (dosé par l'ATVT). On s'en sert pour séquencer des divisions rythmiques.
- **Suivi du tempo :** le module mesure l'écart entre les impulsions et lisse les petites variations. Un grand changement de tempo (plus d'environ +50 % ou −34 %) est pris en compte immédiatement.
- **Verrouillage de phase :** les LFO se resynchronisent sur les impulsions d'horloge. Les multiplicateurs repartent à chaque impulsion ; les diviseurs comptent les impulsions (÷4 repart toutes les 4 impulsions, par exemple). Les LFO restent ainsi calés sur le temps au lieu de dériver lentement.
- **Si l'horloge s'arrête,** les LFO continuent au dernier tempo mesuré. Tant que les deux premières impulsions ne sont pas arrivées, le module suppose 120 BPM.
- Débrancher le câble ramène au mode libre.

---

## 4. Morphing de la forme d'onde (WAVE)

Le bouton WAVE passe en continu par cinq formes. Il n'y a pas de carré.

```
 0 %             25 %        50 %             75 %     100 %
 Rampe descendante → Triangle → Rampe montante → Sinus → Aléatoire lissé
```

| Position du bouton | Résultat |
|---|---|
| 0 % (tout à gauche) | Rampe descendante (dent de scie qui descend) |
| 25 % | Triangle |
| 50 % | Rampe montante (dent de scie qui monte) |
| 50 – 75 % | Fondu de la rampe montante vers le sinus |
| 75 % | Sinus pur (par défaut) |
| 75 – 100 % | Fondu du sinus vers l'aléatoire lissé |
| 100 % (tout à droite) | Aléatoire lissé pur |

De 0 à 50 %, les trois premières formes sont un même triangle dont le sommet se déplace du début à la fin du cycle : le morphing est donc continu, sans saut.

**Aléatoire lissé :** à chaque cycle, une nouvelle cible aléatoire est tirée, et la sortie glisse vers elle selon une interpolation en S. Chaque LFO a sa propre suite aléatoire : les 8 LFO ne sont pas corrélés. La suite est la même à chaque chargement du patch.

---

## 5. CURVE (global)

CURVE façonne les **segments montants et descendants** des rampes et du triangle (dans l'esprit du réglage *Shape* du Tides 2 de Mutable Instruments).

| Position de CURVE | Effet sur chaque segment |
|---|---|
| À gauche (−) | **Logarithmique :** départ rapide, puis la pente s'aplatit (sensation arrondie, « pincée » ; le haut du triangle s'arrondit) |
| Au centre | **Linéaire** |
| À droite (+) | **Exponentielle :** départ lent, puis la pente s'accélère (sommets pointus sur un triangle) |

- Les deux segments d'un triangle sont symétriques : la forme reste symétrique autour du sommet.
- CURVE n'agit **pas** sur les parties sinus et aléatoire lissé du morphing.
- **CV :** le CV CURVE est multiplié par son ATVT et ajouté au bouton. **5 V correspondent à la course complète** : par exemple, +5 V avec l'ATVT à +1 font passer la courbe du centre à l'exponentielle maximale. Le total reste limité à la course du bouton.

---

## 6. PHASE (global)

PHASE décale chaque LFO par rapport au précédent, de **0° à 45°** par pas.

- LFO 1 sert de référence (décalage 0°).
- LFO *n* est décalé de **(n − 1) × PHASE**. Au maximum, LFO 8 est décalé de 7 × 45° = 315°.
- Le décalage s'ajoute à la phase propre de chaque LFO. Il prend tout son sens quand les LFO ont la même fréquence ou le même rapport : on obtient des motifs qui se propagent, comme une vague, d'un bout à l'autre de la banque.
- Pour l'aléatoire lissé, la phase déplace le moment où une nouvelle valeur est tirée.
- **CV :** le CV PHASE est multiplié par son ATVT et ajouté au bouton. **10 V correspondent à la course complète.**

---

## 7. RESET

- Un front montant (environ 2 V ; le trigger se réarme sous 0,1 V) ramène **la phase de tous les LFO à 0**, plus leur décalage de phase.
- En mode horloge, les compteurs des diviseurs sont aussi remis à zéro : toutes les divisions repartent ensemble.
- L'aléatoire lissé ne fait pas de saut : il glisse depuis sa valeur actuelle vers une nouvelle cible.
- Si une impulsion d'horloge et un reset arrivent en même temps, le reset l'emporte.

---

## 8. Prise en main et idées de patch

### Démarrage rapide
1. Ajouter le module. Tous les LFO tournent librement à environ 2,8 Hz, en sinus, avec une sortie de ±5 V.
2. Brancher la sortie **OUT** d'un LFO sur une destination (fréquence de coupure d'un filtre, VCA, panoramique…).
3. Régler **LVL** pour la profondeur de modulation et **OFFS** pour centrer la modulation sur la valeur voulue.
4. Choisir la forme avec **WAVE** et la vitesse avec **FREQ**.

### Banque de modulations synchronisées sur le tempo
1. Brancher l'horloge maître (une impulsion par temps) sur **CLOCK**.
2. Régler la **FREQ** de chaque LFO sur un rapport différent (par exemple ÷4, ÷2, ×1, ×2…) pour des mouvements polyrythmiques calés sur le tempo.
3. Brancher le reset de l'horloge, ou son trigger de départ, sur **RESET** pour que le motif reparte avec la séquence.

### Cascade de phases
1. Mettre les 8 boutons FREQ sur la même valeur.
2. Monter **PHASE** pour étaler les LFO de 0 à 315°. Envoyer les 8 sorties sur 8 paramètres (ou sur les 8 voies d'une table de mixage ou d'un panoramique) pour créer un mouvement qui traverse la banque.
3. Moduler PHASE avec un CV lent (ATVT ouvert) pour une cascade qui respire et évolue.

### Courbes évolutives
- Placer WAVE vers 25 % (triangle) ou vers 0 ou 50 % (rampes), puis balayer **CURVE** pour passer d'une forme arrondie à une forme pointue, ou moduler **CURVE CV** avec un LFO lent.

### Aléatoire lent qui dérive
- Mettre WAVE à 100 % et FREQ bas (mode libre, 0,02 à 0,2 Hz) : on obtient 8 CV non corrélés qui errent lentement.

### Séquencer les divisions d'horloge
- En mode horloge, brancher un séquenceur ou un CV en escalier sur **FREQ MODULATION CV** (ATVT à +1) : chaque volt fait avancer tous les LFO d'un cran de rapport.

### Paires inversées
- Utiliser **OUT** et **INV** d'un même LFO sur deux paramètres qui doivent bouger en sens contraire (par exemple la coupure d'un filtre qui monte pendant que la résonance descend, ou un panoramique gauche/droite).

---

## 9. Notes techniques et limites

- **Conception économe en CPU :** les boutons et les CV sont lus environ tous les 16 échantillons (≈ 3 kHz à 48 kHz). Cela suffit pour une modulation à vitesse de LFO, mais **la modulation de fréquence à vitesse audio n'est pas prise en charge**. Les formes d'onde sont calculées avec des approximations légères (sinus parabolique, fonction de courbe rationnelle), et seules les formes utilisées par le morphing en cours sont calculées.
- **Repliement (aliasing) :** les rampes et les courbes exponentielles raides peuvent replier légèrement à haute fréquence (quelques centaines de Hz). C'est voulu, pour économiser le CPU, et sans importance pour un usage en modulation.
- **Affichage du bouton FREQ :** sa valeur s'affiche comme un simple nombre de 0 à 1 dans les deux modes. Voir le §3 pour la fréquence ou le rapport réels.
- **Entrées monophoniques :** seul le premier canal d'un câble polyphonique est lu.
- **Pas de LED ni d'écran :** aucun, pour préserver le CPU.

---

## 10. Caractéristiques

| Élément | Valeur |
|---|---|
| Nombre de LFO | 8 |
| Fréquence en mode libre | 0,02 Hz – 400 Hz (exponentielle), CV 1 V/oct |
| Rapports d'horloge | 1/32, 1/16, 1/8, 1/4, 1/2, 1, 2, 4, 8, 16, 32 |
| Formes d'onde | Rampe descendante, triangle, rampe montante, sinus, aléatoire lissé (morphing continu, pas de carré) |
| Plage de sortie | −10 V à +10 V au maximum (±5 V par défaut) |
| Formule de sortie | OUT = 5 V × LVL × forme + OFFS ; INV = −OUT |
| Plage d'offset | −5 V à +5 V |
| Plage de niveau | 0 à 1 |
| Décalage de phase | 0° – 45° par LFO (jusqu'à 315° sur LFO 8) |
| Échelle des CV | FREQ : 1 V/oct (libre) ou 1 V/cran (horloge) ; CURVE : 5 V = course complète ; PHASE : 10 V = course complète |
| Seuils de trigger | Bas 0,1 V / haut 2 V (Schmitt) |
| Largeur | 32 HP |

---

## Annexe : 4ms MetaModule

- Le module est identique sur le MetaModule : même façade, mêmes commandes, même comportement.
- Il n'a ni LED ni écran, ce qui économise le CPU et garde l'écran du MetaModule lisible.
