# GridTrig — Spécifications (v0.7 : modes exclusifs, probabilité, vue gate, Fill au maintien ; conforme au code)

# Contexte

Séquenceur de déclenchements (trigs) à 8 pistes, **joué entièrement depuis une grille MIDI 8×8** à LED bicolores (Novation Launchpad Mini MK1 pour les essais), pour VCV Rack 2 et le 4ms MetaModule (même code source, cf. `CLAUDE.md`). Premier objectif : tester le **retour visuel** (feedback) sur le contrôleur, depuis Rack et depuis le MetaModule.

- Slug et nom : **`GridTrig`** / **GridTrig**. Statut `dev`, catégorie `tools`.
- Description : *« Eight-track trigger sequencer, 64 steps per track, played and displayed on an 8x8 MIDI grid controller with bicolour LEDs »*. Tags : `Sequencer`, `Controller`.
- Aucun nom de marque ou de produit tiers dans le nom, le slug ou sur la façade. Le code peut chercher « Launchpad » dans le nom des périphériques MIDI (détection automatique) ; le guide pourra citer le contrôleur comme exemple.
- Organisation :
  - `src/GridTrig.cpp` : module, widget, ports MIDI ;
  - `src/GridTrigEngine.hpp` : séquenceur, couche contrôleur (MIDI entrant → actions), calcul des couleurs, envoi des LED ; sans dépendance à Rack ;
  - `src/GridTrigLayout.hpp` : généré avec le SVG par `tools/GridTrig/make_panel.py`.
- Tests : `tests/GridTrig_test.cpp` (MIDI simulé).
- Aucune allocation dans `process()`.

**Nouveautés v0.6** : réinitialisation de piste déplacée sur 1 + A–H ; solo / mute sur plusieurs pistes et modes persistants ; appuis brefs sur 1–8 = modes ; vue et déclenchement du **Fill** ; **patterns A / B** par piste ; **swing** par piste ; **ratchet** par pas.

**Nouveautés v0.7** : **un seul mode à la fois** (1–8), dont VITESSE (4) et GATE (6) ; Fill au maintien de A–H en mode FILL ; piste affichée en mode PATTERN ; solo et mute exclusifs ; pad maintenu + 1–5 = **probabilité** ; vue des réglages du pas seulement après 0,3 s de maintien du pad.

# 1. Le contrôleur (protocole Launchpad Mini MK1)

- **Grille** 8×8 : note `16 × ligne + colonne` (ligne, colonne 0..7), Note On vélocité 127 à l'appui, vélocité 0 (ou Note Off) au relâchement. Pas `n` (0..63) = `8 × ligne + colonne` : lecture de gauche à droite, de haut en bas. Dans ce document, « pad k » = pas k compté à partir de 1 (pad 1 en haut à gauche, pad 64 en bas à droite).
- **Boutons ronds A–H** (colonne de droite) : notes 8, 24, …, 120 → pistes A à H.
- **Boutons ronds 1–8** (rangée du haut) : CC 104 à 111, 127 à l'appui, 0 au relâchement.
- **Couleur** d'une LED = vélocité (ou valeur du CC) `16 × vert + rouge + 12`, vert et rouge de 0 à 3. Couleurs utilisées :

| Nom | Vélocité |
|---|---|
| éteint | 12 |
| rouge faible / plein | 13 / 15 |
| vert faible / plein | 28 / 60 |
| orange faible / plein | 29 / 63 |

- **Clignotement** : 4 Hz fixe (125 ms allumé, 125 ms dans l'autre état), commun à toutes les LED qui clignotent.
- Le module envoie lui-même ses messages MIDI : les trois couleurs fonctionnent donc aussi sur le MetaModule (pas besoin du feedback des mappings MIDI du firmware, limité à l'orange).
- Remise à zéro du contrôleur : CC 0 valeur 0 (toutes les LED éteintes).

# 2. Séquenceur

## 2.1 Pistes, patterns, pas

- 8 pistes A–H. Chaque piste a **deux patterns, A et B**, et un **pattern joué**.
- Un **pattern** contient 64 pas et sa **plage** : pas de début et pas de fin (par défaut 1 et 64), début ≤ fin toujours. Deux patterns d'une piste peuvent donc avoir des longueurs différentes.
- Par pas :
  - **état**, parmi quatre :

| État | Joue hors Fill | Joue en Fill |
|---|---|---|
| éteint | non | non |
| PAS | oui | oui |
| FILL | non | oui |
| SANS FILL | oui | non |

  (deux bits : « joue hors Fill » N et « joue en Fill » F) ;
  - **longueur de gate** (10 à 100 % de la durée du pas, 50 % par défaut) ;
  - **condition** (le pas joue à chaque boucle, ou une boucle sur 2, 3 ou 4) ;
  - **probabilité** de jouer : 20, 40, 60, 80 ou 100 % (défaut), exclusive avec la condition ;
  - **ratchet** : ×1 (défaut), ×2, ×3 ou ×4.
  Ces réglages sont conservés quand le pas est éteint.
- Par piste (communs à A et B) : mute, solo, **vitesse**, **swing**.
- Un pas est **actif** (vue PAS, repères, aléatoire) s'il joue hors Fill : états PAS et SANS FILL.

## 2.2 Horloge, vitesse, reset

- **CLOCK** : une impulsion par pas à la vitesse ×1, front montant (seuil 1 V, retour 0,1 V). Chaque piste boucle sur la plage de son pattern joué : les pistes de longueurs différentes sont **polymétriques**.
- **Vitesse** d'une piste : `p` pas toutes les `q` horloges, répartis régulièrement (intervalle `T = q × période / p`). Douze valeurs : ÷8, ÷4, ÷3, ÷2, **×1** (défaut), ×2, ×3, ×4, puis ×2/3, ×3/4, ×3/2, ×4/3. Les groupes de `q` horloges sont comptés depuis le dernier reset : une piste ÷4 joue aux horloges 1, 5, 9… et reste calée sur les autres. Un changement de vitesse prend effet au début du groupe suivant. Si l'horloge ralentit et qu'un pas du groupe n'a pas encore été joué, il est joué au début du groupe suivant.
- **RESET** : front montant ; le front d'horloge suivant joue le pas de début de chaque piste (convention Rack) et commence un groupe pour toutes les vitesses. Un reset et une horloge simultanés jouent le pas de début. Avant la première horloge, rien ne joue.
- Si une piste est en dehors de sa plage (plage modifiée pendant la lecture), le pas suivant est le pas de début.
- Période d'horloge mesurée entre les deux derniers fronts d'horloge (0,125 s tant qu'elle est inconnue, bornée à 2 s).

## 2.3 Boucles et conditions

- Compteur de boucles par piste, remis à 0 au premier pas après un reset **et à chaque changement de pattern**, augmenté à chaque retour au pas de début. Un pas de condition `c` joue quand `boucle mod c = 0` : la première boucle après un reset ou un changement de pattern joue toujours.

## 2.4 Quand un pas joue

Un pas joue si :
- son état joue dans la situation de la piste : bit F si la piste est **en Fill**, bit N sinon ;
- la piste est **audible** : non mutée, et, si au moins une piste est en solo, elle-même en solo (plusieurs solos possibles ; solo et mute sont exclusifs sur une piste) ;
- sa condition est remplie ;
- le tirage de sa probabilité est gagnant (nouveau tirage à chaque passage ; à 100 %, pas de tirage).

Une piste est **en Fill** si le Fill continu est en marche, si elle est tenue en Fill temporaire ou si son bouton est tenu en mode FILL (§ 3.4). Le passage en Fill et le retour agissent au pas suivant (pas de quantification).

## 2.5 Swing

- Par piste, huit valeurs : **50 %** (aucun, défaut), 54, 57, 60, 63, 66, 70, 75 %.
- Compteur de pas joués par piste (tous les pas de la piste, actifs ou non), remis à 0 au premier pas après un reset et **non remis à 0** par un changement de pattern. Les pas de rang impair (2e, 4e…) sont **retardés** de `d × T`, avec `d = 2 × swing − 1` (0 à 0,5) et `T` l'intervalle entre deux pas de la piste.
- Pour une piste ×1, la parité est celle de l'horloge depuis le reset : toutes les pistes ×1 swinguent ensemble, même avec des plages de longueur impaire. Une piste ×2 swingue en subdivisions deux fois plus fines.
- Le retard ne décale pas les pas suivants (le pas pair suivant reste à sa place).
- **Durée réelle** d'un pas (utilisée par la gate et le ratchet) : `T × (1 + d)` pour un pas pair, `T × (1 − d)` pour un pas impair.

## 2.6 Gate et ratchet

- Un pas qui joue avec un ratchet ×N donne **N déclenchements** répartis régulièrement sur sa durée réelle `D` : aux instants `0, D/N, 2D/N…` après le début du pas. Chacun lève la sortie pendant `longueur de gate × D / N`. Sans ratchet (×1) : une gate de `longueur × D`.
- La condition et la probabilité s'appliquent au pas entier (tous ses déclenchements ou aucun).
- Si la sortie est encore haute au moment d'un déclenchement (pas consécutifs ou sous-déclenchements à 100 %), elle retombe 1 ms puis remonte (redéclenchement).

## 2.7 Changement de pattern

- Chaque piste a un **pattern visé**. Le changement est **quantifié** : il a lieu quand la piste revient à son pas de début (fin de boucle) ; le pas joué est alors le pas de début du nouveau pattern, et le compteur de boucles repart à 0.
- Si la piste est armée (après un reset, ou avant la première horloge), le changement est immédiat.
- Changer de pattern visé une seconde fois avant la fin de boucle revient au pattern joué : plus de changement en attente.

# 3. Commandes sur le contrôleur

## 3.1 Appui bref, maintien, modes

- **Appui bref** sur un bouton 1–8 : appui puis relâchement en **moins de 0,4 s**, sans aucun autre appui (pad, A–H, 1–8) entre les deux, ni pad ou A–H déjà tenu à l'appui. Il choisit un mode. Un appui plus long sans rien faire ne fait rien.
- **Maintien** : le bouton est un modificateur temporaire, qui agit par-dessus le mode en cours.
- **Un seul mode à la fois** ; choisir un mode quitte le précédent ; un appui bref sur le bouton du mode en cours ramène en mode PAS. Le bouton du mode en cours est allumé dans sa couleur.

| Bouton | Mode | Couleur | Grille (pads) | A–H |
|---|---|---|---|---|
| 1 | **PAS** (défaut) | vert | pas (vue PAS) | sélection à l'appui |
| 2 | **FILL** | orange | couche Fill (vue FILL) | maintien : Fill de la piste ; appui bref : sélection (§ 3.4) |
| 3 | **PATTERN** | orange | pas (vue PAS) de la piste pressée | change de pattern, par groupes ; sélectionne (§ 3.6) |
| 4 | **VITESSE** | orange | menu vitesse et swing (réglage à l'appui du pad) | sélection à l'appui |
| 5 | **RATCHET** | rouge | ratchets (vue RATCHET) | sélection à l'appui |
| 6 | **GATE** | vert | longueurs de gate (vue GATE) | sélection à l'appui |
| 7 | **SOLO** | vert | pas (vue PAS) | solo, par groupes (§ 3.7) |
| 8 | **MUTE** | rouge | pas (vue PAS) | mute, par groupes (§ 3.7) |

- Le mode n'est pas enregistré avec le patch (au chargement : mode PAS).

## 3.2 Un appui sur un pad

| Vue | Action, au relâchement |
|---|---|
| PAS (modes PAS, PATTERN, SOLO, MUTE) | pas actif → éteint ; sinon → PAS (un pas FILL devient PAS) |
| FILL | inverse le bit F (éteint ↔ FILL, PAS ↔ SANS FILL) |
| RATCHET | sur un pas qui joue (hors Fill ou en Fill) : ×1 → ×2 → ×3 → ×4 → ×1 ; pas éteint : rien |
| GATE | sur un pas qui joue : 20 → 40 → 60 → 80 → 100 → 20 % (en partant du niveau de 20 % le plus proche) ; pas éteint : rien |

Un pad n'agit pas à son relâchement si un bouton a été pressé pendant qu'il était tenu (pad maintenu + …). En mode VITESSE, les pads règlent la vitesse et le swing à l'appui (§ 3.3, comme 4 maintenu).

## 3.3 Bouton 1–8 maintenu + …

| Geste | Action |
|---|---|
| 1 maintenu + 1er pad | pas de début du pattern joué de la piste sélectionnée ; si le pas de fin était avant, il prend la même valeur |
| 1 maintenu + pads suivants | pas de fin ; s'il est avant le 1er pad, les deux sont inversés (début = le plus petit). Chaque pad suivant redéfinit la fin par rapport au 1er pad. Pour ne changer que la fin : 1 + pas de début actuel, puis la nouvelle fin |
| 1 maintenu + A–H | **réinitialise la piste** (à l'appui, une ou plusieurs pistes) : patterns A **et** B effacés (pas éteints, gates 50 %, conditions effacées, probabilités 100 %, ratchets ×1, plage 1–64), pattern joué A sans changement en attente, mute et solo désactivés, vitesse ×1, swing 50 % ; la position de lecture est conservée |
| 1 maintenu + 2 | **Fill continu** : marche / arrêt, toutes les pistes (§ 3.4) |
| 2 maintenu + pad n | remplissage euclidien sur la plage début–fin (§ 3.5) |
| 2 maintenu + 1 | rotation d'un pas vers la gauche des pas de la plage (le pas de début passe à la fin) ; chaque pas garde tous ses réglages ; pas hors plage inchangés |
| 2 maintenu + 3 | rotation d'un pas vers la droite (le pas de fin passe au début) |
| 2 maintenu + A–H | **Fill temporaire** sur cette piste ; plusieurs pistes possibles (§ 3.4) |
| 3 maintenu | la grille devient le **menu des patterns** (§ 3.6) |
| 3 maintenu + A–H | marque la piste (un nouvel appui la démarque) ; au relâchement de 3, chaque piste marquée change de pattern visé ; ne change pas la piste sélectionnée |
| 4 maintenu | la grille devient le **menu vitesse et swing** de la piste sélectionnée |
| 4 maintenu + pad 1–12 | vitesse de la piste sélectionnée (rangée 1 : ÷8 ÷4 ÷3 ÷2 ×1 ×2 ×3 ×4 ; rangée 2 : ×2/3 ×3/4 ×3/2 ×4/3) |
| 4 maintenu + pad 25–32 (rangée 4) | swing de la piste sélectionnée : 50, 54, 57, 60, 63, 66, 70, 75 % |
| 4 maintenu + pad 33–40 (rangée 5) | même swing sur toutes les pistes |
| 4 maintenu + A–H | sélectionne la piste dont la vitesse et le swing sont affichés (pour en régler plusieurs sans lâcher 4) |
| 5 maintenu + A–H | longueurs de gate aléatoires (10 à 100 %) sur les 64 pas du pattern joué |
| 6 maintenu + A–H | pas aléatoires sur les 64 pas du pattern joué (§ 3.5) |
| 7 maintenu + A–H | marque la piste (un nouvel appui la démarque) ; au relâchement de 7, chaque piste marquée bascule solo / fin de solo |
| 8 maintenu + A–H | idem pour le mute |

## 3.4 Fill

- **Mode FILL, A–H** : la piste est en Fill **dès l'appui** de son bouton et tant qu'il est tenu ; plusieurs pistes possibles. Relâché en moins de 0,4 s, le bouton sélectionne aussi la piste (appui bref) ; un appui bref peut donc faire jouer un pas de Fill s'il en tombe un pendant l'appui.
- **Fill temporaire** (tous modes) : 2 maintenu + une ou plusieurs pistes A–H. Ces pistes sont en Fill dès l'appui de leur bouton et **jusqu'au relâchement de 2**.
- **Fill continu** : 1 maintenu + 2 met toutes les pistes en Fill ; à nouveau 1 + 2 : arrêt.
- Une piste est en Fill si l'un des trois est actif.
- 2 pressé pendant que 1 est tenu n'est ni un modificateur ni un appui bref (pas de changement de mode).

## 3.5 Euclidien et aléatoire selon la vue

Les deux gestes écrivent dans la couche de la vue affichée (en vue FILL : couche Fill ; dans toutes les autres : couche principale).
- **Euclidien** (2 maintenu + pad n) : n positions réparties le plus régulièrement possible sur la plage début–fin, la 1re sur le pas de début (pas de rotation) ; n plafonné à la longueur de la plage ; pas hors plage et réglages des pas inchangés.
  - couche principale : positions choisies → PAS ; autres pas actifs → éteint ; pas FILL non choisis inchangés ;
  - couche Fill : seulement sur les pas non actifs : positions choisies → FILL, autres → éteint ; pas actifs inchangés.
- **Pas aléatoires** (6 maintenu + A–H), chaque pas avec une probabilité de 30 % :
  - couche principale : → PAS, sinon pas actif → éteint ; pas FILL non tirés inchangés ;
  - couche Fill : seulement sur les pas non actifs : → FILL, sinon → éteint.

## 3.6 Patterns

**Menu des patterns** (3 maintenu) :

| Pad | Action (à l'appui) |
|---|---|
| pad 1 | toutes les pistes visent A |
| pad 2 | toutes les pistes visent B |
| pad 57 | copie le pattern joué de la piste sélectionnée dans son autre pattern (pas, plage, tous les réglages) |
| pad 58 | même copie pour toutes les pistes |
| pad 64 | efface l'autre pattern de la piste sélectionnée (comme une réinitialisation) |

- 3 maintenu + A–H : voir § 3.3 (marquage, changement au relâchement de 3).
- **Mode PATTERN** (appui bref sur 3) : un bouton A–H pressé **sélectionne la piste** (la grille l'affiche, en vue PAS, éditable) ; les boutons appuyés ensemble forment un **groupe** ; au relâchement du dernier bouton du groupe, chaque piste du groupe change de pattern visé. Avec plusieurs boutons, la dernière piste pressée est sélectionnée.
- La grille montre le pattern joué : après un changement, elle passe sur le nouveau pattern à la fin de la boucle.
- Tous ces changements sont quantifiés (§ 2.7).
- Exemple : construire A ; 3 maintenu + pad 57 (copie dans B) ; 3 maintenu + piste, relâcher 3 : B joue à la fin de la boucle, on le modifie en l'écoutant.

## 3.7 Solo et mute

- Solo et mute sont **exclusifs** : mettre une piste en solo retire son mute, la muter retire son solo.
- **7 (ou 8) maintenu + A–H** : marquage, puis bascule de chaque piste marquée au relâchement de 7 (ou 8). Mute et solo agissent au pas suivant.
- **Mode SOLO / MUTE** (appui bref sur 7 / 8) : les boutons A–H appuyés ensemble forment un **groupe** ; au relâchement du dernier bouton du groupe, chaque piste du groupe bascule. A–H ne sélectionnent pas de piste : changer de mode pour en sélectionner une. Les pads éditent les pas de la piste sélectionnée (vue PAS).
- Une piste pressée dans un groupe y reste même si un bouton 1–8 est pressé pendant ce temps.

## 3.8 Lettre A–H maintenue + …

| Geste | Action |
|---|---|
| A–H maintenu + 4 | vitesse ×1 |
| A–H maintenu + 5 | longueurs de gate fixes (50 %) sur les 64 pas du pattern joué |

Seulement dans les modes où A–H sélectionnent à l'appui (PAS, VITESSE, RATCHET, GATE), pour éviter les accidents.

## 3.9 Pad maintenu + …

| Geste | Action |
|---|---|
| pad maintenu + 1–5 | **probabilité** que le pas joue : 20, 40, 60, 80, 100 % ; le pas joue alors à chaque boucle (annule une condition) |
| pad maintenu + 6, 7, 8 | condition du pas : une boucle sur 2, 3, 4 (probabilité remise à 100 %) ; la même condition à nouveau : chaque boucle |
| pad maintenu + A–H | **empiler** : même action qu'un appui sur ce pad dans la vue en cours (PAS, FILL, RATCHET ou GATE), sur la piste A–H, sans changer la piste sélectionnée |

Valable dans toutes les vues ; le pas édité est celui du pattern joué.

## 3.10 Règles

- L'ordre des appuis donne le sens : **bouton puis pad** = modificateur (1, 2, 3, 4 agissent à l'appui du pad) ; **pad puis bouton** = réglage de ce pas. Un bouton 1–8 utilisé pour régler un pas, 1 / 3 utilisé pour la rotation (2 maintenu), ou 2 utilisé pour le Fill continu (1 maintenu), n'est pas pris comme modificateur.
- Attention : **1 puis 2** = Fill continu, **2 puis 1** = rotation à gauche.
- Priorités : pad maintenu, puis bouton 1–8 maintenu, puis mode. Si plusieurs boutons 1–8 sont tenus : 1, puis 2, puis 3, puis 4.
- Un bouton 1–8 maintenu sert de modificateur : A–H ne change alors pas la piste sélectionnée (sauf avec 4).
- Pad maintenu + 1–8 : un seul choix à la fois, soit une probabilité (1–5, le pas joue à chaque boucle), soit une condition (6–8).
- Le remplissage euclidien est un geste ponctuel : il réécrit les pas de la plage, qu'on peut ensuite éditer un par un ; il n'est pas recalculé si la plage change.
- Toutes les éditions portent sur le **pattern joué** de la piste (pas de vue de l'autre pattern).

# 4. Affichage

## 4.1 Grille (pattern joué de la piste sélectionnée)

- **Vue PAS** : pas hors plage éteints ; **pas de début et de fin toujours visibles** : orange plein s'ils sont inactifs, rouge plein s'ils sont actifs ; autres pas actifs vert plein, **vert faible s'ils ont une condition ou une probabilité inférieure à 100 %** ; tête de lecture rouge plein, orange plein si le pas est actif (elle l'emporte sur les repères de début et de fin) ; pas inactif dans la plage éteint (les pas FILL n'apparaissent pas).
- **Vue FILL** : pas hors plage éteints ; PAS vert plein, FILL orange plein, SANS FILL rouge faible, éteint éteint ; pas de début et de fin éteints en orange faible ; tête de lecture rouge plein.
- **Vue RATCHET** : pas hors plage et pas éteints éteints ; pas qui jouent (hors Fill ou en Fill) : ×1 vert faible, ×2 vert plein, ×3 orange plein, ×4 rouge plein ; tête de lecture orange faible (elle l'emporte sur la couleur du pas).
- **Vue GATE** : pas hors plage et pas éteints éteints ; pas qui jouent, selon le niveau de 20 % le plus proche (50 % compte pour 60 %) : 20 % vert faible, 40 % vert plein, 60 % orange faible, 80 % orange plein, 100 % rouge plein ; tête de lecture rouge faible.
- 1 ou 2 maintenu : affichage inchangé (seuls les repères de début et de fin bougent, ou les pas réécrits).
- **3 maintenu** (menu des patterns) : pad 1 vert (plein si toutes les pistes visent A, faible sinon), pad 2 orange (plein si toutes visent B, faible sinon), pads 57 et 58 orange faible, pad 64 rouge faible, le reste éteint.
- **4 maintenu ou mode VITESSE** (menu vitesse et swing) : pads 1–12 en orange, vitesse actuelle en rouge ; rangée 4 en orange faible, swing de la piste en rouge ; rangée 5 en orange faible, rouge sur la valeur si toutes les pistes ont le même swing ; le reste éteint.

## 4.2 Pad maintenu (réglage d'un pas)

Après **0,3 s** de maintien du pad, ou dès qu'un bouton est pressé pendant le maintien (un appui bref sur un pad ne change donc pas les LED de A–H et 1–8) : la grille ne change pas ; A–H montrent ce pas sur chaque piste, selon la vue : vue PAS, vert plein si actif ; vue FILL, orange plein s'il joue en Fill ; vue RATCHET ou GATE, couleur de son ratchet ou de sa gate ; sinon éteint. Un seul bouton allumé sur 1–8 : la probabilité en orange si le pas joue à chaque boucle, sinon sa condition en rouge ; les autres en vert faible.

## 4.3 A–H

Selon le mode (ou le bouton 3, 7, 8 maintenu, qui affiche son mode le temps du maintien) :
- **PAS, VITESSE, RATCHET, GATE** : mutée : rouge (plein si sélectionnée, faible sinon) ; en solo : vert (plein si sélectionnée, faible sinon) ; sinon orange plein si sélectionnée, sinon orange faible tant que la sortie gate est haute, éteinte au repos.
- **FILL** : comme ci-dessus, mais une piste en Fill clignote en orange.
- **PATTERN** : vert = pattern A joué, orange = pattern B joué ; changement en attente : clignote entre la couleur du pattern joué et celle du pattern visé ; sinon, en mode PATTERN, la piste sélectionnée clignote entre sa couleur et éteint ; piste marquée ou dans le groupe en cours : rouge plein.
- **SOLO** : en solo vert plein, mutée rouge faible, sinon éteint ; piste marquée ou dans le groupe en cours : orange plein.
- **MUTE** : mutée rouge plein, en solo vert faible, sinon éteint ; piste marquée ou dans le groupe en cours : orange plein.

## 4.4 Boutons 1–8

- Seul le bouton du mode en cours est allumé, dans sa couleur (§ 3.1) ; les autres sont éteints.
- Tant qu'il est maintenu, un bouton s'allume aussi dans sa couleur.
- **2** clignote en orange dès qu'au moins une piste est en Fill, quel que soit le mode.
- **3**, s'il n'est ni le mode en cours ni maintenu, clignote en orange si un changement de pattern est en attente.
- Pad maintenu : affichage du § 4.2 à la place.

# 5. Envoi des LED

- Le module tient l'état voulu des 80 LED et l'état envoyé ; il n'envoie que les différences, **au plus un message toutes les 2 ms** (débit du contrôleur, et sur le MetaModule un message MIDI sortant par bloc audio au plus). Parcours tournant des 80 LED, pour qu'aucune ne soit affamée.
- Clignotement : environ 8 messages par seconde par LED qui clignote.
- Au démarrage et au changement de port : CC 0 = 0 (tout éteint), puis l'état complet.
- **Rafraîchissement de fond** : une LED renvoyée toutes les 50 ms même sans changement (tour complet en 4 s), pour retrouver l'affichage après un rebranchement du contrôleur.
- À la suppression du module : CC 0 = 0.
- **VCV Rack : envoi dans un fil (thread) séparé.** Sous Windows, envoyer un message à un contrôleur USB bloque environ 1 ms (mesuré : 0,99 ms par message vers le Launchpad Mini). Fait dans `process()`, l'envoi occupait ~10 % du fil audio pour ~120 messages/s. Le fil audio dépose les messages dans une file sans verrou (256 places) ; un fil MIDI les envoie. Si la file est pleine, l'envoi des LED attend (rien n'est perdu). MetaModule : `sendMessage` ne fait que mettre le message en file, il est appelé directement.
- Entrée MIDI, envoi des LED et voyants de façade traités toutes les 32 échantillons ; CLOCK, RESET, swing et ratchets à chaque échantillon.

# 6. Entrées et sorties, façade (6 HP)

- Entrées : CLOCK, RESET.
- Sorties : GATE A à H (0 / 10 V), chacune avec sa LED.
- Une LED MIDI : clignote à chaque message reçu du contrôleur.
- Pas de potard : tout se joue sur le contrôleur.

# 7. Ports MIDI, sauvegarde, menu

- Menu contextuel : port MIDI d'entrée et de sortie (Rack : pilote et périphérique ; MetaModule : USB, TRS, DIN5, et « tous » pour l'entrée), « Resynchroniser les LED ».
- Rack : à l'ajout du module, si aucun périphérique n'est choisi, sélection automatique du premier périphérique dont le nom contient « Launchpad ».
- Canal : l'entrée écoute tous les canaux ; la sortie émet sur le canal 1.
- Enregistrés avec le patch : pour chaque piste, les deux patterns (états, gates, conditions, probabilités, ratchets, plage), le pattern joué, mute, solo, vitesse, swing ; piste sélectionnée ; ports MIDI. Non enregistrés : mode, Fill, changements de pattern en attente.
- Patchs v0.5 : leurs pas deviennent le pattern A (pas actifs → PAS), B vide, swing 50 %, ratchets ×1.

# 8. Étapes

1. Moteur et couche contrôleur, tests avec MIDI simulé. *(fait, v0.5)*
2. Façade, module en statut `dev`, essai dans Rack avec le contrôleur. *(fait, v0.5)*
3. v0.6, moteur : états Fill, patterns A / B et changement quantifié, swing, ratchet ; tests (instants des pas swingués et des sous-déclenchements, changement de pattern en fin de boucle, conditions après changement). *(fait)*
4. v0.6, contrôleur : appuis brefs et modes, gestes déplacés (1 + A–H), Fill, menus patterns et swing, solo / mute par groupes, affichage et clignotement ; tests avec MIDI simulé. *(fait)*
5. v0.7 : modes exclusifs (VITESSE et GATE ajoutés), Fill au maintien, sélection en mode PATTERN, solo / mute exclusifs, probabilité, délai de la vue des réglages du pas ; tests. *(fait)*
6. Essai dans Rack avec le contrôleur, puis sur le MetaModule (USB-A), vérification du débit des LED avec clignotement.
7. Guides FR et EN si le module est publié.

# 9. Hors v0.7 (idées)

- Ne faire tourner que les pistes dont la sortie est branchée : écarté. Le calcul d'une piste est minime ; une piste arrêtée se décalerait des autres à son rebranchement, et pour rester calée elle doit continuer à compter ses pas, ce qui est l'essentiel du calcul. Si la charge CPU est sensible (compteur CPU de Rack), alléger plutôt le calcul des couleurs des LED.
- Mode « rapid update » du contrôleur (deux LED par message) pour redessiner plus vite.
- Copier / coller de piste, sorties accent.
