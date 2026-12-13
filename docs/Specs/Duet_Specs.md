# Duet — Spécifications (v0.2)

> **Révision v0.2 (décembre 2026)** — simplification après essai : suppression du mode LFO (et de ses 7 algorithmes, de Reset/Clock, du trigger de SUB), du quantificateur SCALE et du sélecteur V/OCT MODE ; COARSE et FINE/LEVEL remplacés par **OCT** (crans, ±4 oct) et **TUNE** (continu, ±½ oct) ; la sync d'OSC 2 vient **toujours d'OSC 1** (à chaque cycle d'OSC 1, plus de normalisation à SUB ni de bascule sur l'entrée SYNC). Les identifiants de paramètres ont changé : les patchs enregistrés avec la v0.1 ne se rechargent pas correctement.

# Contexte

Double VCO numérique pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- SDK VCV Rack 2.6.x, SDK MetaModule 2.4.x, C++11.
- Composants standards uniquement (RoundBlackKnob, RoundLargeBlackKnob, Trimpot, CKSSThree, PJ301M, LEDs). Pas de widget NanoVG custom, pas d'écran.
- Slug et nom : **`Duet`** / **Duet**.
- Organisation habituelle : `src/Duet.cpp` (collage Rack) + `src/DuetEngine.hpp` (DSP pur C++, sans dépendance Rack, testable hors Rack) + `src/DuetLayout.hpp` (généré avec le SVG).
- Inspiration : un double VCO/LFO numérique du commerce en 8 HP (cf. manuel de référence en fin de document). On reprend son **principe** (deux sections identiques, un algorithme et un seul paramètre chacune, interactions par normalisations) ; on ne reprend ni son nom, ni son panneau, ni son interface à encodeur et à menus.
- Description `plugin.json` : *« Two digital oscillators: 20 synthesis algorithms with one key parameter each, cross-modulation by normalling »*. Ne citer aucune marque ni aucun modèle matériel.

# Principes généraux, résultats attendus

1. **Simple** : chaque section se règle avec **un sélecteur d'algorithme et un bouton PARAM**. Tout le reste (octave, accord, sync) est classique. On doit pouvoir s'en servir sans manuel.
2. **Grande variété de sons** malgré cette simplicité : 20 algorithmes VCO (ondes classiques, multi-oscillateurs, additif, bit-crush, self-sync, ring, bruit filtré).
3. **Les deux sections interagissent par normalisation** : sans câble, l'entrée PARAM de chaque section reçoit la sortie de l'autre, OSC 2 se synchronise sur OSC 1 et V/OCT 2 suit V/OCT 1. Un atténuverteur à ouvrir suffit pour faire moduler un oscillateur par l'autre.
4. **Tout sur le panneau, pas de bouton partagé, pas de menu pour le son** : les deux sections ont chacune leurs contrôles (pas de bascule OSC1/OSC2 comme sur le matériel). Le menu contextuel ne contient que des réglages de confort.
5. **Init musical** : OSC 1 en Saw/Tri, OSC 2 en Sine une octave au-dessus, atténuverteurs à zéro, sync coupée.
6. **Léger en CPU** (cible MetaModule) : aucune allocation dans `process()`, pas de suréchantillonnage, anti-repliement par PolyBLEP / PolyBLAMP et par limitation des partiels.

# Vue d'ensemble

```
            ┌───────────────────── OSC 1 ─────────────────────┐
ALGO 1 CV ─► décale le choix de ALGO 1 (0,5 V par algorithme, liste circulaire)
V/OCT 1 ──► + OCT/TUNE ─► ALGO 1 (PARAM 1) ─┬──► OUT 1
FM ───────► (TZ / LIN / VCA) ──┘   ▲          ├──► SUB (carré -1 oct)
PARAM 1 CV ── normalisé à OUT 2 ─► atténuverteur
SYNC ─────► SYNC 1 (Off / Hard / Soft)        └──► début de cycle ─┐
            └──────────────────────────────────────────────────┘     │
            ┌───────────────────── OSC 2 ─────────────────────┐     │
ALGO 2 CV ─► décale le choix de ALGO 2                                │
V/OCT 2 ── normalisé à V/OCT 1 ─► + OCT/TUNE ─► ALGO 2 (PARAM 2) ──► OUT 2
PARAM 2 CV ── normalisé à OUT 1 ─► atténuverteur                      │
SYNC 2 (Off / Hard / Soft) ◄──────────────────────────────────────────┘
            └──────────────────────────────────────────────────┘
                                    (OUT 1 + OUT 2) / 2 ──► MIX
```

# Fonctionnalités

## Contrôles par section (OSC 1 et OSC 2, identiques)

| Contrôle | Type | Plage | Défaut | Effet |
|---|---|---|---|---|
| **ALGO** | bouton cranté + entrée **ALGO CV** | 20 positions | 1 : Saw/Tri ; 2 : Sine | algorithme. L'entrée ALGO CV décale l'algorithme choisi, cf. § Choix de l'algorithme par CV |
| **PARAM** | grand bouton | 0–100 % | 50 % | paramètre unique de l'algorithme (cf. tables) |
| **PARAM CV** | Trimpot (atténuverteur) | −100 % à +100 % | 0 % | quantité de CV ajoutée à PARAM ; ±5 V × 100 % = ±50 % de course |
| **OCT** | bouton cranté | −4 à +4 octaves | OSC 1 : 0 ; OSC 2 : +1 | octave |
| **TUNE** | bouton | ±½ octave (±6 demi-tons), continu | 0 | accord autour de l'octave choisie |
| **SYNC** | CKSSThree | Off / Hard / Soft | Off | OSC 1 : réaction à l'entrée SYNC ; OSC 2 : réaction aux cycles d'OSC 1 |

## Contrôles communs

| Contrôle | Type | Plage | Défaut | Effet |
|---|---|---|---|---|
| **FM** | Trimpot (atténuverteur) | −100 % à +100 % | 0 % | quantité de l'entrée FM (OSC 1 uniquement) |
| **FM MODE** | CKSSThree | TZ / LIN / VCA | TZ | rôle de l'entrée FM, cf. § FM |

**Total : 14 contrôles.**

## Algorithmes VCO (20)

| # | Algorithme | Construction | PARAM (0 → 100 %) |
|---|---|---|---|
| 1 | **Saw/Tri** | 1 osc, triangle à pente variable (PolyBLAMP) | triangle → dent de scie |
| 2 | **Sine** | 1 osc, sinus à distorsion de phase | symétrie : 50 % = sinus pur ; vers 0 / 100 % = montée ou descente raide (son « scie douce ») |
| 3 | **Square/Pulse** | 1 osc, PolyBLEP | rapport cyclique 50 % → 5 % |
| 4 | **Quad saw** | 4 scies à la même fréquence | décalage de phase entre les 4 scies, de 0 (une seule scie, plus forte) à ¼ de cycle chacune (sous-harmoniques gommées, son creux) ; sous CV : effet de PWM sur scies |
| 5 | **Additive odd** | fondamentale + harmoniques 3, 5, 7… (7 sinus) | nombre de partiels, fondu progressif de 1 à 7 ; amplitudes 1/n (sinus → carré) |
| 6 | **Additive even** | fondamentale + harmoniques 2, 4, 6… (7 sinus) | idem, son d'octaves superposées (orgue) |
| 7 | **Additive all** | harmoniques 1 à 7 | idem, sinus → scie |
| 8 | **Unison square** | 3 carrés | désaccord 0 à ±30 cents (loi quadratique) |
| 9 | **Unison saw** | 5 scies | désaccord 0 à ±30 cents (loi quadratique), phases initiales aléatoires |
| 10 | **Crush saw** | scie quantifiée en amplitude | nombre de niveaux 24 → 3 (entiers, donc progressif ; pas limité aux puissances de 2) |
| 11 | **Crush sine** | sinus quantifié en amplitude | idem |
| 12 | **Sync square** | maître caché + esclave carré, hard sync | rapport esclave / maître 1 → 8 (exponentiel) |
| 13 | **Sync pulse** | idem, esclave impulsion 25 % | idem |
| 14 | **Sync saw** | idem, esclave scie | idem |
| 15 | **Sync tri** | idem, esclave triangle, **soft sync** (inversion de sens) | idem |
| 16 | **Sync sine** | idem, esclave sinus, **soft sync** | idem |
| 17 | **Ring** | 2 sinus internes multipliés | rapport du 2ᵉ sinus 0,5 → 8 (exponentiel) : sons métalliques, cloches |
| 18 | **Noise LP** | bruit blanc → passe-bas résonant (SVF) | résonance 0 → proche de l'auto-oscillation |
| 19 | **Noise BP** | bruit blanc → passe-bande | largeur 4 oct → 1/12 oct |
| 20 | **Noise reso** | bruit blanc → résonateur | Q de 2 à 500, gain compensé (bruit « accordé », sifflements) |

- Les algorithmes de bruit utilisent la hauteur (V/OCT + OCT + TUNE) comme **fréquence de coupure** : le bruit est jouable mélodiquement. La sync n'a pas d'effet sur eux.
- Self-sync (12–16) : l'esclave suit le maître (rapport constant quand la note change). En hard sync, la discontinuité au reset est corrigée par PolyBLEP. *(Le mode « esclave à fréquence absolue » du matériel est reporté en v2.)*
- Niveau de sortie : tous les algorithmes à 3,2 V RMS ± 2 dB à PARAM 50 % (gain par algorithme, `vcoGain()`, mesuré au banc de test), pour que changer d'ALGO ne fasse pas sauter le volume. Les ondes classiques gardent ±5 V crête ; les ondes carrées sont ramenées à ±3,5 V (à crête égale, un carré est 4 dB plus fort qu'une scie). Additif, Quad saw et bruits compensent aussi PARAM (volume constant quand on tourne PARAM). Limiteur doux au-delà de 8 V, plafond ±10 V.

## Choix de l'algorithme par CV

- Une entrée **ALGO CV** par section, sans atténuverteur. La tension **décale** l'algorithme réglé au bouton : **0,5 V par algorithme** (±5 V = ±10 algorithmes), donc 0 V = position du bouton.
- **Bouclage** : la liste est circulaire (après 20 vient 1). Un LFO lent, une rampe ou un S&H parcourent ainsi toute la liste sans buter sur une extrémité.
- Hystérésis d'un quart de pas (0,125 V) pour qu'une CV bruitée ne fasse pas hésiter entre deux algorithmes ; changement par le même fondu de 5 ms que le bouton.
- Lu au rythme de contrôle (toutes les 16 échantillons) : l'entrée sert à changer de timbre en rythme (séquenceur, S&H), pas à moduler à l'audio.
- PARAM garde sa valeur d'un algorithme à l'autre (pas de paramètre mémorisé par algorithme).
- L'infobulle du bouton ALGO et la LED SYNC ne changent pas ; le nom de l'algorithme **effectivement joué** (bouton + CV) est affiché dans l'infobulle de l'entrée ALGO CV.

## Accord

- 0 V = C4 (261,63 Hz) avec OCT sur 0 et TUNE au centre. Plage utile 10 Hz – 10 kHz.
- Hauteur = V/OCT + OCT + TUNE (lissée 5 ms, donc un changement d'OCT glisse sur 5 ms au lieu de claquer).
- **V/OCT 2 non branché = V/OCT 1** : OSC 2 suit OSC 1 par défaut ; l'intervalle se règle avec OCT 2 / TUNE 2.
- L'aléatoire (bruits, phases initiales des unissons) utilise un générateur pseudo-aléatoire par section (xorshift), graine différente par instance.

## FM (OSC 1)

Entrée **FM**, atténuverteur **FM**, rôle choisi par **FM MODE** :
- **TZ** : FM linéaire **à travers zéro** : incrément = f₀ · (1 + I · v/5), I de 0 à 4 selon l'atténuverteur. Sous zéro, l'onde est lue à l'envers. Sur les algorithmes multi-oscillateurs, s'applique à tous ; sur le bruit, module la coupure.
- **LIN** : FM exponentielle légère (±1 octave max sur ±5 V), pour vibrato et modulations douces.
- **VCA** : la tension (0–5 V → 0–100 %, atténuverteur compris) règle l'amplitude d'OSC 1. **Si rien n'est branché, le VCA est ouvert** (contrairement au matériel, pour ne pas avoir de « pas de son » déroutant).

## Sync

- **Entrée SYNC**, seuil de Schmitt 0,1 V / 1,5 V, **pour OSC 1 seulement**.
- **SYNC 2 ← OSC 1, toujours** (entrée SYNC branchée ou non) : un événement à chaque début de cycle d'OSC 1 (passage de la phase de référence à 0, au temps exact dans l'échantillon). OSC 2 synchronisé reste donc à f₁, et son accord (OCT 2 / TUNE 2) règle le timbre — sync classique d'un synthé à deux oscillateurs.
- **Cascade** : un reset de hard sync d'OSC 1 compte aussi comme début de cycle ; entrée SYNC → OSC 1 → OSC 2 reste calé sur l'entrée.
- Le panneau écrit la source à côté de chaque interrupteur : « SYNC FROM SYNC IN » (OSC 1), « SYNC FROM OSC 1 » (OSC 2).
- Hard = remise à zéro de la phase (BLEP) ; Soft = inversion du sens de lecture (même effet qu'une FM à travers zéro par un carré, la fréquence est conservée).

## Entrées / sorties

| Jack | Rôle | Normalisation |
|---|---|---|
| **V/OCT 1**, **V/OCT 2** | hauteur | V/OCT 2 ← V/OCT 1 |
| **PARAM 1** | CV du paramètre d'OSC 1 | **OUT 2** |
| **PARAM 2** | CV du paramètre d'OSC 2 | **OUT 1** |
| **ALGO 1**, **ALGO 2** | décalage de l'algorithme (0,5 V par algorithme) | – |
| **FM** | FM / VCA d'OSC 1 | – |
| **SYNC** | sync d'OSC 1 | – (SYNC 2 ← OSC 1, interne) |
| **OUT 1**, **OUT 2** | sorties principales, ±5 V | – |
| **SUB** | carré à f₁/2, ±5 V | – |
| **MIX** | (OUT 1 + OUT 2) / 2 | – |

Les normalisations restent actives quand les sorties sont branchées (pas besoin de multiple). **Total : 8 entrées, 4 sorties.**

Polyphonie : non en v1. Une entrée polyphonique n'utilise que son canal 0.

## LED

- OUT 1, OUT 2 : LED bicolore qui suit le signal.
- SUB : suit le carré.
- SYNC 1, SYNC 2 : flash à chaque événement de sync reçu (SYNC 2 sur Hard/Soft : allumée en continu, un événement par cycle d'OSC 1).

## Menu contextuel (confort)

- Graine aléatoire : par instance (défaut) / fixe (bruits et phases d'unisson identiques à chaque chargement).
- Rien d'autre : aucune fonction sonore n'en dépend.

# Contraintes DSP

- Phase en `double` (ou 32 bits fixes) par oscillateur ; incrément signé pour la FM à travers zéro et la soft sync.
- **Anti-repliement** : BLEP sur les discontinuités (scie, carré, impulsion, resets de hard sync), BLAMP sur les cassures de pente (triangle, Saw/Tri, inversions de soft sync), placés au temps exact de l'événement. Polynômes **à 4 points** (noyau B-spline cubique, atténuation ≈ sinc⁴) : le PolyBLEP classique à 2 points ne donnait que −36 dB sur une scie à 5 kHz. Coût : **2 échantillons de latence** sur les sorties VCO (bruit et SUB compris, pour rester alignés). Additif : partiels au-dessus de 0,45·fs coupés (fondu sur la dernière demi-octave). Bit-crush : repliement accepté (c'est le caractère), mais l'onde source est déjà à bande limitée.
- Filtres de bruit : SVF de Simper (stable sous modulation rapide de la coupure), coupure limitée à 0,45·fs.
- PARAM, hauteur (OCT + TUNE), atténuverteurs lissés (5 ms) ; sélecteurs lus toutes les 16 échantillons ; changement d'ALGO par fondu de 5 ms (pas de clic).
- Briques existantes à réutiliser si possible : `polyBlep` de `src/Acid303.cpp` (à déplacer dans `src/dsp/`), générateurs aléatoires et mesure d'horloge de `src/LfoFriends.cpp`, `src/dsp/FastMath.hpp`.
- Indépendant du sample rate (44,1 → 96 kHz).
- Randomize de Rack : OCT et TUNE exclus (un « random » change le timbre sans désaccorder).

# Calibrage (critères d'acceptation)

Banc de test hors Rack : `tests/Duet_test.cpp`, sur `DuetEngine.hpp`.
```
g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Duet_test.cpp -o duet_test
./duet_test               # critères d'acceptation
./duet_test -v            # + niveaux par algorithme (avec gain correctif proposé), marches
./duet_test render <algo 1..20> <param> <out.wav> [hz=110 seconds=4 sweep=1]   # écoute (sweep : PARAM 0 → 1)
```

| Critère | Cible | Mesuré (décembre 2026, 48 kHz) |
|---|---|---|
| Suivi V/oct, 20 Hz à 8 kHz, OSC 1 et OSC 2 | ±1 cent | < 0,001 ct |
| OCT −4…+4 et TUNE ±½ oct, OSC 1 et OSC 2 (V/OCT 2 ← V/OCT 1) | ±1 cent | OK |
| Repliement, Saw/Tri à 100 % et Square, 5 kHz, composantes < 16 kHz | < −50 dB | −55,0 dB (scie et carré), −71,9 dB (triangle) |
| Repliement, Sync saw rapport 7,5, 1 kHz | < −40 dB | −43,5 dB |
| Écart de niveau RMS entre algorithmes (PARAM 50 %) | ±2 dB autour de 3,2 V | −1,4 à +1,0 dB |
| Changement d'ALGO, de SYNC en régime établi | aucune marche > régime établi + 0,5 V | OK |
| ALGO CV : −5 V à +5 V par pas de 0,5 V, bouton sur 1 / sur 20 | algorithme joué conforme au bouclage ; aucun changement pour un bruit de ±0,1 V | OK |
| PARAM 1 ← OUT 2 ; SYNC 2 ← OSC 1 (entrée SYNC libre ou branchée) ; cascade SYNC → OSC 1 → OSC 2 | effet audible ; OSC 2 synchronisé reste à f₁ (cascade : à la fréquence de l'entrée), composantes hors harmoniques < −40 dB | OK |
| Toutes positions (OCT aux butées), entrées ±12 V, FM TZ à 100 % | pas de NaN, sorties ≤ ±10 V | OK (crête 10,00 V) |
| CPU (PC de bureau), pire cas (2 × Unison saw) | < 0,5 % ; MetaModule : à mesurer, cible < 8 % d'un cœur | 0,47 % (mesure bruitée, à la limite) |

Remarques :
- Sync saw est mesurée au rapport 7,5 : à un rapport entier exact, l'esclave est déjà en phase au moment du reset et la sync ne fait rien.
- Le moteur compile avec la chaîne ARM du MetaModule (`arm-none-eabi-g++ -std=c++11 -mcpu=cortex-a7`), sans avertissement.
- Reste à faire : écoute de tous les algorithmes (`render`), mesure CPU sur MetaModule.

# Panneau

**16 HP**, généré par `tools/Duet/make_panel.py` : `res/Duet.svg`, `res/Duet.png` (MetaModule, 240 px de haut) et `src/DuetLayout.hpp`. Ne pas éditer ces trois fichiers à la main.

Deux sections en miroir, OSC 1 à gauche, OSC 2 à droite (implémenté, décembre 2026) :

| Zone | OSC 1 (de gauche à droite) | OSC 2 (de droite à gauche) |
|---|---|---|
| Haut | ALGO, PARAM (grand) | ALGO, PARAM (grand) |
| Milieu | OCT, TUNE | OCT, TUNE |
| Bas | SYNC, LED SYNC, « SYNC FROM SYNC IN » | SYNC, LED SYNC, « SYNC FROM OSC 1 » (orange) |
| Rangée commune | CV AMT 1, FM MODE, FM AMT | CV AMT 2 |
| Entrées | V/OCT 1, PARAM 1, ALGO 1, FM, SYNC, ALGO 2, PARAM 2, V/OCT 2 | |
| Sorties | OUT 1, SUB, MIX, OUT 2 (avec LED OUT 1, SUB, OUT 2) | |

- Les atténuverteurs sont placés juste au-dessus de leur jack.
- Les normalisations sont rappelées en petit sous les jacks : « OUT 2 » sous PARAM 1, « OUT 1 » sous PARAM 2, « > OSC 1 » sous SYNC, « V/OCT 1 » sous V/OCT 2.
- Les sorties sont sur fond inversé.
- Interrupteurs : CKSSThree vaut 0 en bas (OFF, TZ) et 2 en haut (SOFT, VCA).

# Intégration (5 endroits, cf. `CLAUDE.md`)

`src/Duet.cpp`, `src/plugin.hpp` / `src/plugin.cpp`, `plugin.json` + `plugin-mm.json`, `CMakeLists.txt` (ajouter `src/Duet.cpp`), `res/Duet.svg` + `.png`.

# Évolutions (v2)

- Self-sync à esclave de fréquence absolue (indépendant de la note).
- Polyphonie (Rack).

# Référence

Principe inspiré du manuel *Twin Waves MKII user manual V1.1* (Klavis), consulté en décembre 2026 : https://www.analoguehaven.com/klavis/twin-waves-mk-ii/manual.pdf. Référence de travail uniquement ; aucun nom ni élément visuel de ce produit dans le module.
