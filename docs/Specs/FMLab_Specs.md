# FM-LAB — Spécifications (v0.2)

# Contexte

Voix de synthèse FM complète à 4 opérateurs, **monophonique** (choix de performance), pensée d'abord pour les **drones** et les sons tenus, pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- Slug **`FMLab`**, nom **FM-LAB** (disponibilité du nom dans la bibliothèque VCV à vérifier).
- Organisation habituelle : `src/FMLab.cpp` (collage Rack) + `src/FMLabEngine.hpp` (DSP pur C++11, testable hors Rack) + `src/FMLabLayout.hpp` (généré avec le SVG par `tools/FMLab/make_panel.py`).
- Inspiration : la voix FM d'une groovebox du commerce. On reprend son **principe** (3 groupes d'opérateurs, 2 enveloppes de modulation, 2 porteuses X/Y, drive puis filtre) ; on ne reprend ni son nom, ni sa façade, ni ses sons d'usine. Le guide citera l'inspiration, avec la mention d'indépendance prévue par `CLAUDE.md`.
- Description : *« Four-operator FM voice with few controls: 8 algorithms, two modulation envelopes, overdrive, multimode filter and VCA, made for drones and evolving sounds »*.

# Principes

1. **Peu de réglages, beaucoup de sons** : on règle des groupes d'opérateurs, pas chaque opérateur.
2. **Tout est sur la façade**, un bouton par fonction. Le menu contextuel ne contient que du confort.
3. **Drones d'abord** : sans GATE, le son est tenu en permanence. Avec GATE, SUSTAIN et RELEASE au maximum tiennent la note indéfiniment. Chaque paramètre qui fait vivre un drone a une CV et son atténuverteur.
4. **Toujours juste** : ratios crantés sur des valeurs musicales.
5. **Niveau stable** : changer d'algorithme, de MIX ou de DRIVE ne doit pas faire sauter le volume.

# Chemin du signal

```
            ENV A ─► LEVEL A ─┐        ┌─► sortie X (après l'ampli, sans drive ni filtre)
V/OCT ─► opérateurs A, B1, B2, C ─► X ─┤
            ENV B ─► LEVEL B ─┘     Y ─┼─► sortie Y (idem)
                                       └─► MIX X/Y ─► DRIVE ─► FILTRE ─► AMPLI ─► OUT
                                                                 ▲         ▲
                                                              ENV FILTRE  ENV AMP × VEL
```

# Opérateurs et algorithmes

Quatre opérateurs en modulation de phase : **C** (toujours porteuse), **A**, **B1** et **B2**. B1 et B2 partagent l'enveloppe B et LEVEL B.

Notation : `A>C` = A module C ; `fb` = opérateur en auto-modulation (FEEDBACK). Les porteuses sortent à plein niveau, sauf celles marquées `(env)`, qui suivent leur enveloppe et leur LEVEL.

| # | Modulations | fb | X | Y | Caractère |
|---|---|---|---|---|---|
| 1 | B2>B1, A>C, B1>C | A | C | B1 | polyvalent, riche |
| 2 | A>C, B2>B1 | B2 | C | B1 | deux paires : piano électrique, couches |
| 3 | A>C, A>B2, A>B1 | A | C + B2 (env) | B1 | un modulateur pour trois : orgue, accords |
| 4 | B2>B1>A>C | B2 | C | B1 | pile de quatre : dur, bruité, métal |
| 5 | B2>B1, B1>A, B2>A, A>C | B1 | C | A | modulateurs en cascade : basses, effets |
| 6 | A>C, A>B1, B2>C, B2>B1 | A | C | B1 | croisé : cloches, nappes |
| 7 | A>C, B2>B1 | A | C + A (env) | B1 + B2 (env) | additif : orgue, percussion |
| 8 | A>C | B1 | C + B2 (env) | B1 (env) | couches indépendantes : percussion, bruit |

Quand B1 module un opérateur, son action suit l'enveloppe B et LEVEL B. Quand il sort sur Y, il reste à plein niveau (sauf algorithme 8). Dans l'algorithme 3, B2 suit l'enveloppe B et LEVEL B, qui n'auraient sinon aucun effet.

# Contrôles (41, dont 10 atténuverteurs)

## Timbre (9)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **ALGO** | 1–8, cranté | 1 | algorithme |
| **RATIO C** | 19 crans : 0,25 · 0,5 · 0,75 · 1 · 2 · … · 16 | 1 | fréquence de C |
| **RATIO A** | 36 crans : 0,25 à 5 par 0,25 ; 5,5 à 10 par 0,5 ; 11 à 16 par 1 | 1 | fréquence de A |
| **RATIO B1** | mêmes 19 crans que C | 1 | fréquence de B1 |
| **RATIO B2** | mêmes 19 crans que C | 1 | fréquence de B2 |
| **HARM** | −100 à +100 % | 0 | forme d'onde : vers la gauche agit sur C, vers la droite sur A et B1. Au centre, sinus ; puis orgue (33 %), carré (67 %) et scie brillante (100 %) en fondu continu, donc de plus en plus riche. Vers la droite, l'index monte aussi (×3 à fond) ; sans effet si LEVEL A et LEVEL B sont à 0 et qu'on n'écoute que X |
| **DETUNE** | 0–100 % | 0 | désaccorde A et B2 en sens opposés. Jusqu'à 50 %, battement lent de 0 à 3 Hz, **de même vitesse sur toute la tessiture** ; au-delà, de plus en plus inharmonique |
| **FEEDBACK** | 0–100 % | 0 | auto-modulation : forte sur l'opérateur `fb` (sinus → scie → grain, et son index monte, ×2,5 à fond), plus douce sur les porteuses C et Y (sinus → scie). S'entend donc dans tous les algorithmes, même avec LEVEL A et LEVEL B à 0 |
| **MIX** | X ↔ Y | X | fondu entre les deux sorties, −4,5 dB au centre (X et Y sont souvent presque en phase) |

B1 et B2 ont chacun leur bouton : un bouton unique qui parcourt les 361 combinaisons est inutilisable dans Rack.

## Modulation A et B (2 × 4)

| Contrôle | Plage | Défaut A / B | Effet |
|---|---|---|---|
| **ATTACK** | 5 ms – 30 s (1 s à midi) | 5 ms | montée |
| **DECAY** | 20 ms – 30 s (1,5 s à midi) | 2 s | descente vers END |
| **END** | 0–100 % | 100 % / 100 % | niveau final, tenu jusqu'à la note suivante. À 100 %, la modulation reste tenue |
| **LEVEL** | 0–100 % | 35 % / 0 % | profondeur de modulation (index) |

Les enveloppes sont déclenchées par le front montant de GATE et vont au bout, que la note soit tenue ou non.

## Drive et filtre (7)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **DRIVE** | 0–100 % | 0 | overdrive **avant** le filtre, niveau compensé. À 0, parfaitement transparent |
| **CUTOFF** | 20 Hz – 20 kHz | 20 kHz | coupure. À fond en LP et ENV à 0, le filtre est transparent |
| **RES** | 0–100 % | 0 | résonance, jusqu'au bord de l'auto-oscillation |
| **TYPE** | LP24 / LP12 / HP12 (3 positions) | LP24 | type de filtre |
| **FILTER ENV** | −100 à +100 % | 0 | profondeur de l'enveloppe, ±8 octaves |
| **ATTACK** | 5 ms – 30 s (1 s à midi) | 5 ms | montée |
| **DECAY** | 20 ms – 30 s (1,5 s à midi) | 400 ms | retour à CUTOFF |

L'enveloppe du filtre n'a pas de sustain : CUTOFF joue déjà le rôle de niveau final. Le filtre suit le clavier à 50 % (réglable dans le menu : 0, 50, 100 %).

## Ampli (4)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **ATTACK** | 5 ms – 30 s (1 s à midi) | 10 ms | montée |
| **DECAY** | 20 ms – 30 s (1,5 s à midi) | 2 s | descente vers SUSTAIN |
| **SUSTAIN** | 0–100 % | 100 % | niveau tenu |
| **RELEASE** | 50 ms – 30 s, puis **∞** en butée | 500 ms | relâchement. Sur ∞, la note reste tenue après GATE ; baisser RELEASE la laisse s'éteindre |

Sur ∞, une nouvelle note change la hauteur et relance les enveloppes de modulation sans couper le son.

## Global (3)

| Contrôle | Plage | Défaut | Effet |
|---|---|---|---|
| **OCTAVE** | −4 à +4, cranté | 0 | octave (0 V = C4) |
| **TUNE** | ±6 demi-tons | 0 | accord |
| **BRIGHT** (grand bouton) | 0–200 % | 100 % | multiplie LEVEL A et LEVEL B ensemble : à gauche son pur, au centre le son réglé, à droite plus riche |

## Modulation externe (10 atténuverteurs, −100 à +100 %, défaut 0)

Un atténuverteur au-dessus de chaque jack CV. À 100 %, ±5 V balaient ±50 % de la course du bouton (CUTOFF : ±5 octaves).

| CV | Pourquoi pour un drone |
|---|---|
| **BRIGHT** | le mouvement principal : ouvre et ferme tout le spectre |
| **LEVEL A**, **LEVEL B** | animer les deux modulateurs séparément, avec deux LFO lents de vitesses différentes |
| **HARM** | transformation de la forme d'onde |
| **FEEDBACK** | du son pur au grain, puis au bruit |
| **DETUNE** | vitesse du battement |
| **MIX** | passer d'une porteuse à l'autre |
| **DRIVE** | respiration de la saturation |
| **CUTOFF** | respiration du filtre |
| **RATIO A** | sauts de timbre (séquenceur) : 10 V parcourent les 36 crans, avec hystérésis |

Pas de CV sur ALGO, les autres ratios ni RES.

# Entrées et sorties

**Entrées (13)**

| Jack | Plage | Effet |
|---|---|---|
| **V/OCT** | 1 V/oct | note |
| **GATE** | seuil 1 V, hystérésis | déclenche les quatre enveloppes. Non branché : drone |
| **VEL** | 0–10 V | volume et, plus légèrement, brillance. Non branché : pleine vélocité |
| 10 CV | ±5 V | voir Modulation externe |

**Sorties (3)** : **OUT**, **X** et **Y**, niveau nominal ±5 V. X et Y envoyés dans deux effets ou deux côtés donnent un drone stéréo.

Un câble polyphonique n'est lu que sur son premier canal.

**Mode drone** (GATE non branché) : ampli ouvert, modulations A et B à leur LEVEL, enveloppe du filtre à zéro.

# Menu contextuel

- Suivi de clavier du filtre : 0 / 50 / 100 %.
- Phase au déclenchement : remise à zéro **seulement si le son était éteint** (défaut, pas de clic sur une note tenue) / toujours libre.
- Qualité : HQ (suréchantillonnage ×2) / Eco (MetaModule). Défaut : HQ dans Rack, Eco sur MetaModule (à revoir après mesure sur le matériel).

# DSP

- **Opérateurs** : phase 32 bits, modulation de phase. Forme d'onde lue en table interpolée, construite une fois et partagée par toutes les instances : sinus, orgue, carré, scie, une version par octave pour limiter le repliement. Pas de table HARM lue quand HARM = 0.
- **Index** : loi progressive de LEVEL (précise en bas de course), maximum de départ 10 rad, à calibrer à l'oreille. L'index est réduit dans l'aigu pour contenir le repliement.
- **Feedback** : moyenne des deux derniers échantillons, pour éviter l'oscillation à Nyquist.
- **Enveloppes** : segments exponentiels calculés à chaque échantillon, redéclenchement depuis la valeur courante. Deux pôles de lissage (1,5 ms) après l'enveloppe d'ampli : pas de clic aux temps les plus courts.
- **Drive** : sigmoïde légèrement asymétrique + blocage du continu, compensation de niveau par table, anticrénelage ADAA. Reprendre les principes de `GreaseDsp.hpp` sans son filtrage ni ses bandes.
- **Filtre** : SVF à topologie préservée (TPT) ; LP24 = deux étages en cascade, résonance sur un seul. Stable sous modulation rapide.
- **Réglages** : lissés ; coefficients du filtre recalculés tous les 8 échantillons. Changement d'ALGO par fondu croisé de 20 ms entre les deux algorithmes, sans trou dans le son.
- Aucune allocation dans `process()`. Rien n'est calculé quand l'enveloppe d'ampli est à zéro.

# Sons de départ

**(fait)** 12 presets d'usine, chargés par Rack (clic droit > Preset) et par le MetaModule (menu du module > Presets). Sources : `presets_src/FMLab/*.vcvm` (écrites par `tools/FMLab/make_presets.py` ou enregistrées depuis Rack), copiées dans les paquets par `scripts/modules.py` : surtout des drones et des nappes (sombre, choral, métallique, orgue, souffle, grondement), plus une basse et un piano électrique. Réglages originaux, aucun repris d'un appareil existant.

# Critères d'acceptation

| Mesure | Cible |
|---|---|
| Justesse (sinus, C1 à C8) | < 1 cent |
| Défauts sans CV, à l'ouverture | un son FM agréable, niveau entre 3 et 6 V crête |
| Écart de niveau entre algorithmes, réglages par défaut | < 3 dB RMS |
| DRIVE de 0 à 100 % | < 3 dB RMS d'écart |
| DRIVE 0, CUTOFF max, ENV 0 | sortie identique à l'entrée à −80 dB près |
| Repliement, C6, LEVEL A 50 %, HQ | < −60 dB |
| Redéclenchement, changement d'ALGO | sans clic audible |
| Paramètres extrêmes et modulations audio | ni NaN, ni explosion |
| Repliement, C6, cas extrême (LEVEL A 100 %, HARM, FEEDBACK et DRIVE élevés), HQ | < −40 dB (mesuré −44 dB) |
| CPU Rack, HQ | < 2 % d'un cœur (mesuré 1,0 % pour le pire algorithme, 0,7 % en Eco) |
| CPU MetaModule | à mesurer, cible < 15 % |
| RELEASE ∞, gate relâché 60 s | niveau inchangé |

Tests hors Rack : `tests/FMLab_test.cpp`, avec un mode `render` pour écouter chaque algorithme et chaque son de départ.

# Panneau

Environ **30 HP**, lu de gauche à droite dans l'ordre du signal :
1. **Timbre** : ALGO, ratios, HARM, DETUNE, FEEDBACK, MIX ;
2. **Modulation** : une rangée A, une rangée B, colonnes identiques (ATTACK, DECAY, END, LEVEL) ;
3. **Drive et filtre**, puis **ampli**, avec les colonnes ATTACK / DECAY alignées ;
4. **BRIGHT** en grand, au centre ; en bas, les 10 atténuverteurs au-dessus de leurs jacks, sorties en colonne à droite.

Les 8 algorithmes sont dessinés en petits schémas sur la façade, avec une LED pour l'algorithme actif : pas d'écran à dessiner, et le même rendu sur MetaModule.

# MetaModule : mapping conseillé des 12 boutons

BRIGHT, ALGO, RATIO A, RATIO B1, HARM, DETUNE, FEEDBACK, MIX, LEVEL A, LEVEL B, DRIVE, CUTOFF.

# Étapes

1. **(fait, son validé)** Moteur + tests + rendus WAV à écouter (calibrage des index, du feedback et du drive).
2. **(fait)** Façade et module Rack, statut `dev`.
3. Mesures sur MetaModule, réglage du mode Eco.
4. **(fait)** Sons de départ, guide FR et EN.

# Écarté de la v1

LFO, effets, filtre base-width, pan, délais d'enveloppe, offsets de ratio fins, ratios fixes en Hz, unisson, polyphonie (essayée sur le papier, abandonnée pour la charge du MetaModule).
