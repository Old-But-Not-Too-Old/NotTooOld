# MIX MATRIX 8x4 — Guide utilisateur

**Module : Mix Matrix 8x4** · 26 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo

<p align="center"><img src="img/MixMatrix8x4_panel.png" alt="Façade de Mix Matrix 8x4 dans VCV Rack" width="468"></p>

Mix Matrix 8x4 est une **table de mixage** de huit voies : quatre voies **stéréo** et quatre voies **mono**, mélangées sur une **sortie master stéréo**. Chaque voie a en plus **trois départs auxiliaires stéréo** (sends), pris avant le fader, pour alimenter des effets (réverbération, delay…) ou faire des sous-mixages.

Chaque voie a son gain d'entrée, son panoramique, ses boutons mute et solo, son fader et son vu-mètre.

---

## 1. Démarrage rapide

1. Branchez vos sources : en stéréo sur les entrées **L** et **R** des voies 1 à 4, en mono sur l'entrée **IN** des voies 5 à 8.
2. Branchez les sorties **MASTER OUT L** et **R** sur votre interface audio.
3. Montez ou baissez chaque voie avec son **fader**, placez-la avec **PAN**.
4. Pour ajouter une réverbération : branchez les sorties du send **1** (en haut de la colonne orange) sur l'entrée d'une réverbération, ramenez la sortie de la réverbération sur une voie stéréo libre, et dosez la réverbération de chaque voie avec son bouton **orange**.

Au départ, le gain, les faders et le master sont à 0 dB, PAN au centre, et les trois sends fermés.

---

## 2. La façade

**Les huit voies** (colonnes 1 à 8, STEREO puis MONO), de haut en bas :

- les entrées : **L** et **R** (voies 1 à 4) ou **IN** (voies 5 à 8) ;
- **GAIN** : le gain d'entrée ;
- trois boutons de couleur : les départs vers les sends **1** (orange), **2** (cyan) et **3** (magenta) ;
- **PAN** ;
- **M** (mute, rouge) et **S** (solo, jaune) ;
- le **fader** et le vu-mètre de la voie.

**La section SENDS** (à droite, trois colonnes de couleur) : pour chaque send, les sorties **L** et **R**, le bouton de niveau général du send et son vu-mètre.

**MASTER OUT** : le bouton de niveau général, les vu-mètres L et R, et les sorties **L** et **R**.

---

## 3. Une voie

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **GAIN** | −∞ à +12 dB | 0 dB | Gain d'entrée, avant tout le reste. Remonte une source trop faible ou calme une source trop forte. |
| **Send 1, 2, 3** | −∞ à +3 dB | fermé | Quantité de la voie envoyée vers chaque send. |
| **PAN** | gauche ↔ droite | centre | Voies stéréo : **balance** (à gauche, le côté droit baisse ; le côté gauche reste à son niveau). Voies mono : **panoramique à puissance constante** (−3 dB de chaque côté au centre). |
| **M** | marche / arrêt | arrêt | Coupe la voie, y compris ses départs vers les sends. |
| **S** | marche / arrêt | arrêt | Solo : dès qu'au moins une voie est en solo, seules les voies en solo s'entendent. Mute l'emporte sur solo. |
| **Fader** | −∞ à +6 dB | 0 dB | Niveau de la voie dans le master. |

**Entrées** : sur une voie stéréo, si une seule des deux entrées est branchée, son signal est envoyé des deux côtés (une source mono sur une voie stéréo). Un câble polyphonique est additionné en un seul signal. Une voie dont aucune entrée n'est branchée n'est pas calculée.

**Ordre de traitement** : entrée → GAIN → mute / solo → départs vers les sends → PAN → fader → master. Les sends sont donc **pré-fader** : baisser le fader d'une voie ne change pas ce qu'elle envoie à la réverbération.

---

## 4. Les sends

Chaque send additionne, en stéréo, ce que les huit voies lui envoient. Une voie stéréo envoie ses côtés L et R séparément ; une voie mono envoie le même signal des deux côtés (le PAN n'agit pas sur les sends).

Le bouton de niveau du send (−∞ à +3 dB, défaut 0 dB) règle sa sortie. Un send dont aucune sortie n'est branchée n'est pas calculé.

Usage typique : send → entrée d'un effet réglé à 100 % d'effet → retour de l'effet sur une voie stéréo libre. Le niveau d'effet de chaque source se dose avec ses boutons de send, le niveau global d'effet avec le fader de la voie de retour.

---

## 5. Le master

Le bouton de niveau du master va de −∞ à +3 dB (défaut 0 dB). Les sorties master et les sorties des sends passent par un **limiteur doux** : au-delà de 5 V environ, le signal est comprimé progressivement et ne dépasse jamais 9 V. Il évite les écrêtages brutaux, mais un mix qui l'atteint souvent est trop fort : baissez les faders ou le master.

---

## 6. Les vu-mètres

Chaque vu-mètre a 8 LED. Le **0 dB correspond à 5 V**, le niveau habituel d'un signal audio dans Rack.

| LED | Seuil |
|---|---|
| rouge (en haut) | 0 dB (5 V) |
| jaunes | −3 et −6 dB |
| vertes | −12, −18, −24, −36, −48 dB |

- Vu-mètre de voie : après le fader et le PAN.
- Vu-mètre de send : sur la sortie du send.
- Vu-mètres master : avant le limiteur. Si la LED rouge s'allume souvent, le limiteur travaille.

---

## 7. Idées d'utilisation

- **Mix de live** : batterie et basse sur les voies mono, synthés stéréo sur les voies 1 à 3, retour de réverbération sur la voie 4.
- **Trois effets** : send 1 vers une réverbération, send 2 vers un delay, send 3 vers une saturation en parallèle.
- **Écoute de contrôle** : le send 3 comme sortie casque, avec son propre dosage de chaque voie, indépendant des faders.
- **Sous-mixage** : envoyer quelques voies sur un send pour les traiter ensemble (compression de groupe), puis ramener le résultat sur une voie.

---

## Annexe : 4ms MetaModule

Mix Matrix 8x4 fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes. Les voies et les sends non branchés ne sont pas calculés : sur le MetaModule, ne branchez que ce dont vous avez besoin.
