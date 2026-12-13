# PAN — Guide utilisateur

**Module : PAN** · 16 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule))

<p align="center"><img src="img/Pan_panel.png" alt="Façade de PAN dans VCV Rack" width="288"></p>

PAN est un **mélangeur stéréo à quatre voies**. Chaque voie reçoit deux signaux, A et B, passe de l'un à l'autre avec **X-FADE**, puis place le résultat dans l'image stéréo avec **PAN**. Les quatre voies sont additionnées sur une **sortie stéréo L / R**.

Les deux commandes de chaque voie ont leur propre entrée CV : PAN sert aussi bien à mixer de l'audio qu'à faire bouger des sons dans l'espace ou à fondre des modulations entre elles.

PAN s'inspire du module **X-PAN** de Make Noise. C'est une réalisation indépendante, ni affiliée à Make Noise ni approuvée par Make Noise ; le nom n'est cité que pour indiquer l'inspiration.

---

## 1. Démarrage rapide

1. Branchez un signal sur l'entrée **A** de la voie 1, et **OUT L** / **OUT R** sur votre table de mixage ou votre interface.
2. Tournez **PAN** : le son passe de gauche à droite.
3. Branchez un deuxième signal sur **B** et tournez **X-FADE** : vous passez progressivement de A à B.
4. Branchez un LFO sur l'entrée **CV** sous PAN : le son se déplace tout seul.

Réglages par défaut : X-FADE au milieu (A et B à moitié), PAN au centre (repères orange).

---

## 2. La façade

- **Voies 1 à 4** : quatre colonnes identiques, de haut en bas :
  - les entrées **A** et **B** ;
  - **X-FADE** (de A à B) et son entrée **CV** ;
  - **PAN** (de L à R), le grand bouton, et son entrée **CV**.
- **MIX** : les sorties **OUT L** et **OUT R** dans leur cadre orange, chacune surmontée de sa LED.

Code couleur : l'orange marque les titres, les sorties et la position par défaut des boutons. Le cyan signale les entrées CV.

---

## 3. Fonctionnement

### X-FADE
Fondu **linéaire** : à gauche, seul A passe ; à droite, seul B ; au milieu, la moyenne des deux. Une entrée non branchée vaut 0 V : avec A seul, X-FADE agit donc comme un atténuateur (plein volume à gauche, silence à droite).

### PAN
Panoramique **à puissance constante** : au centre, chaque côté reçoit le signal à −3 dB, et le volume perçu reste le même sur toute la course. Complètement à gauche, le signal ne sort que sur L.

### Entrées CV
La tension s'**ajoute** à la position du bouton : **8 V = course complète**. Bouton à fond à gauche, un CV de 0 à 8 V balaie toute la plage ; bouton au centre, ±4 V suffisent pour aller d'un bord à l'autre. Le résultat est limité aux deux extrémités.

### Sorties et LED
Les quatre voies sont additionnées sans saturation ni filtrage : PAN est couplé en continu (DC) et peut traiter du CV. Si plusieurs signaux forts s'additionnent, la sortie peut dépasser ±10 V : baissez alors les sources.

La LED de chaque sortie s'allume en **vert** selon le niveau (pleine intensité à 5 V crête) et passe au **rouge** au-delà de 10 V crête.

Une voie dont ni A ni B n'est branchée n'est pas calculée.

---

## 4. Idées d'utilisation

- **Mixeur stéréo 4 voies** : une source par voie sur A, X-FADE à gauche, PAN pour placer chaque source.
- **Mixeur 8 entrées mono** : A et B sur chaque voie, X-FADE au milieu.
- **Auto-pan** : un LFO lent sur le CV de PAN, bouton au centre, amplitude ±4 V.
- **Morphing de timbres** : deux sorties d'un oscillateur (sinus et dent de scie) sur A et B, une enveloppe sur le CV de X-FADE.
- **Fondu de modulations** : deux LFO sur A et B, la sortie OUT L comme CV. PAN à fond à gauche pour récupérer le signal à pleine amplitude.

---

## Annexe : 4ms MetaModule

PAN fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes et mêmes entrées CV.
