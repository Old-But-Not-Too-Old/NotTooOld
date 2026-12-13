# KICK 4 — Guide utilisateur

**Module : Kick 4** · 12 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo

<p align="center"><img src="img/Kick4_panel.png" alt="Façade de Kick 4 dans VCV Rack" width="216"></p>

Kick 4 est une **grosse caisse à quatre moteurs de synthèse** : FM, table d'ondes, résonateur et hybride corps + attaque. Les mêmes boutons (PITCH, LENGTH, SUSTAIN, ATTACK, TONE, DRIVE) pilotent les quatre moteurs, mais TONE et ATTACK n'agissent pas de la même façon sur chacun : changer de moteur change le caractère, pas la façon de jouer.

Le moteur 808 s'inspire de la grosse caisse de la **TR-808** de Roland. C'est une réalisation indépendante, ni affiliée à Roland ni approuvée par Roland ; le nom n'est cité que pour indiquer l'inspiration.

---

## 1. Démarrage rapide

1. Branchez une sortie de trigger (ou de gate) sur **TRIG**, et **OUT L** sur votre mixeur (ou OUT L et OUT R en stéréo).
2. Choisissez un moteur avec **MODEL** : la LED correspondante s'allume.
3. Réglez la hauteur avec **PITCH** et la longueur avec **LENGTH**.
4. **ATTACK** règle le claquement du début, **TONE** la couleur, **DRIVE** la saturation.

---

## 2. La façade

- **En haut** : les quatre LED de moteur (FM, WT, 808, HYB).
- **Rangée 1** : MODEL, PITCH (le grand bouton), LENGTH.
- **Rangée 2** : SUSTAIN, ATTACK, TONE.
- **Rangée 3** : DRIVE, LEVEL et la LED **TRIG**, qui clignote à chaque frappe.
- **Zone CV** : un atténuverteur et une entrée pour PITCH, LENGTH, TONE et DRIVE.
- **En bas** : les entrées TRIG, V/OCT et ACCENT, et les sorties **OUT L** / **OUT R** dans le cadre orange.

---

## 3. Les quatre moteurs (MODEL)

| LED | Moteur | Son | TONE agit sur | ATTACK agit sur |
|---|---|---|---|---|
| **FM** | FM à 2 opérateurs | rond à mordant, harmoniques qui s'éteignent avec la note | le rapport du modulateur (4 zones : ×0,5, ×1, ×1,5, ×2) et la brillance qui reste après l'attaque | la profondeur de modulation au début de la note |
| **WT** | table d'ondes | du sinus pur à une forme carrée dure, en passant par triangle et dent de scie | la forme d'onde | un balayage de la forme d'onde pendant l'attaque |
| **808** | résonateur | sinus chaud, plus ou moins saturé | la rétroaction et la saturation interne | seulement la chute de hauteur (commune à tous) |
| **HYB** | hybride | corps sinusoïdal + attaque de bruit et de clic | la fréquence du bruit d'attaque (500 Hz à 8 kHz) | le niveau de l'attaque |

Changer de moteur pendant qu'un son joue passe de l'un à l'autre en 7 ms, sans clic.

---

## 4. Les réglages

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **PITCH** | 20 à 200 Hz | 50 Hz | Hauteur finale de la note. |
| **LENGTH** | 30 ms à 1,5 s | 250 ms | Durée de la note (temps pour descendre à −60 dB). |
| **SUSTAIN** | 0 à 100 % | 40 % | Forme de l'enveloppe. À 0 %, le son retombe vite (environ un tiers de LENGTH) : une frappe courte et sèche. À 100 %, il tient toute la durée de LENGTH : un « boom » long. |
| **ATTACK** | 0 à 100 % | 50 % | Force de l'attaque : la note commence 4 à 8 fois plus haut que PITCH et redescend très vite, plus l'effet propre au moteur (voir ci-dessus). |
| **TONE** | 0 à 100 % | 50 % | Couleur, propre au moteur (voir ci-dessus). |
| **DRIVE** | 0 à 100 % | 0 % | Saturation : plus de présence, puis une distorsion franche. |
| **LEVEL** | 0 à 100 % | 80 % | Niveau de sortie. Un limiteur doux évite de dépasser ±5 V. |

La chute de hauteur dure environ 6 % de LENGTH (de 5 à 50 ms).

---

## 5. Entrées

- **TRIG** : un front montant (au-dessus de 2 V) déclenche une frappe. Une nouvelle frappe pendant que la précédente sonne enchaîne sans clic.
- **V/OCT** : s'ajoute à PITCH, une octave par volt. Pratique pour accorder le kick sur le morceau ou jouer une ligne de basse.
- **ACCENT** : 0 à 10 V. **Non branchée**, le kick joue à son niveau normal. **Branchée**, la tension règle le niveau (de 0,6 à 1,2 fois le niveau normal) et, en FM, la force de l'attaque. Elle est lue en continu : envoyez la tension en même temps que le trigger.
- **Entrées CV** (PITCH, LENGTH, TONE, DRIVE) : la tension est multipliée par l'atténuverteur placé au-dessus (au centre : aucun effet ; à droite : effet positif ; à gauche : effet inversé), puis ajoutée au bouton. Atténuverteur à fond, **10 V parcourent toute la course** du bouton.

---

## 6. Sorties stéréo

- **OUT L** : le kick complet, mono.
- **OUT R** : le même kick, dont la partie au-dessus de 120 Hz est retardée de 1,2 ms. Le grave reste identique des deux côtés (centré et solide), seule l'attaque s'élargit un peu.

Pour un kick mono, n'utilisez que OUT L.

---

## 7. Idées de réglages

- **Kick house rond** : 808, PITCH 50 Hz, LENGTH 300 ms, SUSTAIN 40 %, ATTACK 50 %.
- **Sub long** : 808, PITCH 40 Hz, LENGTH 1 s, SUSTAIN 100 %, ATTACK 20 %, TONE 0 %.
- **Techno sec** : HYB, LENGTH 150 ms, SUSTAIN 10 %, ATTACK 80 %, DRIVE 40 %.
- **Kick FM métallique** : FM, TONE vers 80 %, ATTACK 100 %.
- **Kick accordé** : V/OCT reliée à la sortie de hauteur du séquenceur de basse.

---

## Annexe : 4ms MetaModule

Kick 4 fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, même son. Un kick qui s'est éteint ne coûte presque plus de CPU.
