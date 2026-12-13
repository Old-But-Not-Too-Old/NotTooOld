# CLAP — Guide utilisateur

**Module : Clap** · 10 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Clap_panel.png" alt="Façade de Clap dans VCV Rack" width="180"></p>

Clap est un **clap de boîte à rythmes** synthétisé : une salve de quelques impacts de bruit filtré, rapprochés comme plusieurs mains qui ne frappent pas tout à fait ensemble, suivie d'une queue qui s'éteint.

Avec tous les boutons sur leur position par défaut, il reproduit le clap de la **TR-909** de Roland : le nombre d'impacts, leur espacement, la couleur du filtre et la durée de la queue ont été mesurés sur des enregistrements. Chaque élément reste réglable, pour aller vers un clap plus sec, une « foule » ou un bruit accordé. Clap est une réalisation indépendante, ni affiliée à Roland ni approuvée par Roland ; le nom n'est cité que pour indiquer la référence sonore.

---

## 1. Démarrage rapide

1. Branchez la sortie de gate d'un séquenceur sur **TRIG**, et **OUT** sur votre mixeur.
2. Lancez le séquenceur : le clap joue avec son réglage par défaut. Le bouton **HIT** le déclenche aussi à la main.
3. Tournez **DECAY** pour allonger la queue, **CLAPS** et **SPREAD** pour changer la salve.
4. Double-cliquez sur un bouton pour revenir à la valeur d'origine.

---

## 2. La façade

- **Rangée 1** : CLAPS, SPREAD, SNAP (la salve).
- **Rangée 2** : TONE, RESO et l'inverseur MODE (le filtre).
- **Rangée 3** : DECAY, MIX, LEVEL (la queue et le niveau).
- **Rangée 4** : HUMANIZE, DRIVE, ACCENT et le bouton **HIT**.
- **Zone CV** : un petit bouton d'atténuation (atténuverteur) et une entrée pour CLAPS, SPREAD, HUMAN., DECAY et MIX ; une entrée **V/OCT** pour TONE.
- **En bas** : les entrées TRIG (avec sa LED), ACC et CHOKE, et la sortie OUT dans le cadre orange.

---

## 3. La salve

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **CLAPS** | 1 à 8 (cranté) | 4 | Nombre d'impacts. Le dernier enchaîne sur la queue. À 1, un seul impact suivi de la queue. |
| **SPREAD** | 2 à 40 ms | 10 ms | Écart entre deux impacts. Court : un claquement serré. Long : un flam, voire un roulement. |
| **SNAP** | 2 à 60 ms | 19 ms | Durée de chaque impact (temps pour qu'il tombe à −43 dB). Court : sec et percutant. Long : les impacts se fondent. |
| **HUMANIZE** | 0 à 100 % | 0 % | Variation aléatoire du moment (jusqu'à ±35 % de l'écart) et du niveau (jusqu'à −50 %) de chaque impact. |

À HUMANIZE = 0, toutes les frappes sont identiques, comme sur une boîte à rythmes. Au-delà, chaque frappe diffère un peu : le son devient plus vivant, puis prend un effet de « foule ».

CLAPS, SPREAD et HUMANIZE sont lus au moment du déclenchement : tourner le bouton ne modifie pas la salve en train de sonner.

---

## 4. Le filtre

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **TONE** | 300 Hz à 6 kHz | 1350 Hz | Fréquence du filtre. Plus haut : plus brillant. |
| **RESO** | Q de 0,5 à 8 | 1,3 | Résonance. Haute : le bruit prend une hauteur définie. |
| **MODE** | BP / HP / LP | BP (en bas) | Passe-bande, passe-haut ou passe-bas. |

La queue a son propre filtre, qui suit TONE et RESO un peu plus bas. En mode BP, la queue passe aussi par un passe-haut qui lui donne la couleur d'origine ; en HP et en LP, ce passe-haut est retiré.

L'entrée **V/OCT** transpose TONE à raison d'une octave par volt (±5 V). Avec RESO élevé, on joue alors le clap comme un bruit accordé, depuis un séquenceur.

---

## 5. La queue et la sortie

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **DECAY** | 20 ms à 2 s | 250 ms | Durée de la queue. |
| **MIX** | 0 à 100 % | 50 % | Équilibre salve / queue. 0 % : salve seule, très sec. 100 % : queue seule, remontée pour rester audible. |
| **DRIVE** | 0 à 100 % | 0 % | Saturation douce : plus de corps, puis plus de grain. |
| **ACCENT** | 0 à +6 dB | +6 dB | Gain ajouté aux frappes accentuées. |
| **LEVEL** | 0 à 100 % | 80 % | Niveau de sortie. |

La sortie **OUT** délivre environ ±5 V crête au réglage par défaut. La LED à côté de TRIG suit l'enveloppe du son.

---

## 6. Entrées

- **TRIG** : un front montant (au-dessus de 1 V) déclenche une frappe. Une nouvelle frappe repart de zéro, sans clic si la précédente sonne encore.
- **ACC** : si cette entrée est au-dessus de 1 V au moment du trigger, la frappe est accentuée (voir ACCENT). Le bouton HIT ne joue jamais accentué.
- **CHOKE** : un trigger coupe le son en cours en 2 ms environ. Branchez-y par exemple le trigger d'un autre instrument pour qu'il étouffe le clap.
- **Entrées CV** (CLAPS, SPREAD, HUMAN., DECAY, MIX) : la tension est multipliée par l'atténuverteur placé au-dessus (au centre : aucun effet ; à droite : effet positif ; à gauche : effet inversé), puis ajoutée au bouton. Atténuverteur à fond, **10 V parcourent toute la course** du bouton. Pour CLAPS, 10 V ajoutent 7 impacts.

---

## 7. Idées de réglages

| Son | Réglage |
|---|---|
| Clap par défaut | tous les boutons sur leur valeur d'origine |
| Clap sec, plus ancien | CLAPS 3, SPREAD 8 ms, DECAY court, TONE plus haut |
| Grande salle | CLAPS 5, HUMANIZE 40 %, DECAY 600 ms |
| Foule | CLAPS 8, SPREAD 25 ms, HUMANIZE 100 % |
| Tom de bruit | MODE BP, RESO au maximum, TONE bas, DECAY 400 ms ; une note sur V/OCT |

---

## Annexe : 4ms MetaModule

Clap fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, même son. Le bouton **HIT** permet de régler le son sans séquenceur.
