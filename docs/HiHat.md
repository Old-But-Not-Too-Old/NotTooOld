# HI-HAT — Guide utilisateur

**Module : Hi-Hat** · 12 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/HiHat_panel.png" alt="Façade de Hi-Hat dans VCV Rack" width="216"></p>

Hi-Hat réunit une **charleston fermée (CH)** et une **charleston ouverte (OH)**, chacune avec son déclenchement, ses réglages et sa sortie, plus une sortie qui les mélange. Comme sur une batterie, une frappe fermée **étouffe** la charleston ouverte qui sonne encore.

Avec tous les boutons sur leur position par défaut, il reproduit les charlestons de la **TR-909** de Roland : partiels métalliques, couleur, enveloppe et grain numérique 6 bits ont été mesurés sur des enregistrements. Le module ne contient **aucun échantillon** : le son est entièrement synthétisé. Hi-Hat est une réalisation indépendante, ni affiliée à Roland ni approuvée par Roland ; le nom n'est cité que pour indiquer la référence sonore.

---

## 1. Démarrage rapide

1. Branchez deux sorties de gate d'un séquenceur sur **CH TRIG** et **OH TRIG**, et la sortie **MIX** sur votre mixeur.
2. Lancez le séquenceur : la charleston fermée coupe l'ouverte, comme sur une boîte à rythmes. Les boutons **CH** et **OH** déclenchent aussi à la main.
3. Tournez **DECAY** côté OPEN pour une charleston ouverte plus longue, **TONE** pour la rendre plus sombre ou plus fine.

---

## 2. La façade

- **Colonne CLOSED** (à gauche) : TUNE, DECAY, LEVEL, le bouton **CH** et sa LED.
- **Colonne centrale** (commune aux deux sons) : TONE, METAL, GRIT, ACCENT et l'inverseur **CHOKE**.
- **Colonne OPEN** (à droite) : TUNE, DECAY, LEVEL, le bouton **OH** et sa LED.
- **Zone CV** : CH V/OCT, CH DECAY, OH DECAY, OH V/OCT ; CH VEL, ACCENT, OH VEL.
- **En bas** : les entrées CH TRIG et OH TRIG, et les sorties **CH**, **OH** et **MIX** dans le cadre orange.

Les LED suivent l'enveloppe de chaque son.

---

## 3. Réglages de chaque son (CH et OH)

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **TUNE** | −12 à +12 demi-tons | 0 | Hauteur. Toutes les fréquences bougent ensemble, comme un échantillon lu plus ou moins vite ; la durée, elle, ne change pas. |
| **DECAY** | CH : 20 ms à 1 s · OH : 60 ms à 4 s | CH 162 ms · OH 357 ms | Durée du son (temps pour descendre à −60 dB). |
| **LEVEL** | 0 à 100 % | 80 % | Niveau. |

---

## 4. Réglages communs

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **TONE** | −100 % à +100 % | 0 (neutre, repère orange) | À gauche, un passe-bas descend de 20 kHz à 1,5 kHz : plus sombre. À droite, un passe-haut monte de 20 Hz à 6 kHz : plus fin. |
| **METAL** | 0 à 100 % | 50 % | Dosage entre les partiels métalliques et le bruit. Moins : plus de souffle, comme des charlestons analogiques. Plus : plus « cloche ». |
| **GRIT** | 0 à 100 % | 50 % (6 bits) | Grain numérique. 0 % : son propre. De 0 à 50 % : de 16 à 6 bits. De 50 à 100 % : de 6 à 3 bits, et la fréquence d'échantillonnage descend jusqu'à 8 kHz, comme un vieux sampler. |
| **ACCENT** | 0 à +6 dB | +6 dB | Gain ajouté aux frappes accentuées. |
| **CHOKE** | OFF / ON | ON | ON : une frappe CH coupe l'OH en cours, en 2 ms environ. OFF : les deux sons se superposent. |

Avec CHOKE sur ON, si CH et OH sont déclenchés en même temps, c'est la CH qui l'emporte.

---

## 5. Entrées

- **CH TRIG / OH TRIG** : un front montant (au-dessus de 1 V) déclenche le son. Une nouvelle frappe redémarre le son.
- **CH V/OCT / OH V/OCT** : transposent le son, une octave par volt (±5 V), en plus du bouton TUNE.
- **CH DECAY / OH DECAY** : 1 V ajoute 10 % de la course du bouton DECAY (−10 V à +10 V couvrent toute la plage).
- **CH VEL / OH VEL** : vélocité de 0 à 10 V, lue au moment du trigger. Une vélocité faible donne une frappe plus douce **et** plus sombre. **Non branchée = 10 V** : la frappe normale.
- **ACCENT** : si cette entrée est au-dessus de 1 V au moment du trigger, la frappe est accentuée (voir le bouton ACCENT). Elle est commune aux deux sons.

## 6. Sorties

- **CH** et **OH** : chaque son séparément, environ ±5 V crête.
- **MIX** : la somme des deux, après LEVEL et étouffement.

---

## 7. Idées de réglages

| Son | Réglage |
|---|---|
| Charlestons par défaut | tous les boutons sur leur valeur d'origine |
| Ouverte longue | OH DECAY 600 ms |
| Serrées | CH DECAY 60 ms, OH DECAY 200 ms, TONE +20 % |
| Lo-fi | GRIT 85 %, TUNE −3 |
| Plus analogique | METAL 15 %, GRIT 0 %, TONE −15 % |
| Cloches | METAL 100 %, OH DECAY 2 s, OH TUNE −7 |

Pour un jeu plus vivant, envoyez une vélocité variable sur CH VEL (un LFO lent ou une sortie aléatoire d'un séquenceur).

---

## Annexe : 4ms MetaModule

Hi-Hat fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, même son. Les boutons **CH** et **OH** permettent de régler le son sans séquenceur. Un son qui s'est éteint ne coûte plus de CPU.
