# Grease — Spécifications (v0.5, façade simplifiée : COLOR, TONE CV)

# Contexte

Module d'overdrive stéréo pour VCV Rack 2, compatible 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- SDK VCV Rack 2.6.x, SDK MetaModule 2.4.x, C++11.
- Composants standards uniquement (RoundBlackKnob, RoundSmallBlackKnob, Trimpot, CKSS, VCVLightBezel / VCVButton, PJ301M, LEDs). Pas de widget NanoVG custom.
- Slug et nom : **`Grease`** / **Grease**.
- Même organisation que Clap / HiHat : `src/Grease.cpp` (collage Rack) + `src/GreaseDsp.hpp` (DSP pur C++, sans dépendance Rack, testable hors Rack) + `src/GreaseLayout.hpp` (généré avec le SVG).
- Description `plugin.json` : *« Warm stereo overdrive, from blues-pedal grit to dirty distortion, that keeps the bass and the attack »*. Pas de « Tube Screamer », « Blues Driver », « Klon », « TB-303 » ni « Roland » (marques déposées).

# Principes généraux, résultats attendus

1. **Une saturation qui s'entend dès le départ et peut devenir bien sale.** Jusqu'à DRIVE ≈ 60 %, le caractère est celui d'une pédale overdrive « blues » : le son d'origine reste reconnaissable, on ajoute de la chaleur, de la densité et du grain sur les attaques. Au-delà de 75 %, on bascule vers une distorsion franche, bien sale (retour d'écoute de la v0.3 : trop légère, réglages difficiles à distinguer).
2. **Cible principale : une ligne de basse acide** (module `Acid303` du plugin ou équivalent). Contraintes qui en découlent :
   - **la basse ne doit pas s'effondrer** : le grave n'est pas (ou peu) écrêté, il reste ferme et centré ;
   - **la résonance et les accents doivent ressortir** : plus la note est forte (accent, pic de résonance), plus elle sature. C'est naturel avec un écrêtage doux et c'est voulu : le module doit **réagir à la dynamique** ;
   - **pas de bouillie dans l'aigu** : pas de repliement (aliasing) audible, même sur une dent de scie très résonante.
3. **Stéréo**, utilisable aussi sur un bus ou une boucle de batterie. Une source mono est traitée une seule fois et envoyée sur les deux sorties.
4. **Le volume perçu reste stable quand on tourne DRIVE** (compensation automatique, adaptée au niveau du signal) : on règle la couleur sans avoir à corriger le niveau.
5. **Le son par défaut (Init) est déjà utile** : un grain net, immédiatement audible sur une 303, au même niveau que le signal non traité.
6. **Léger en CPU** (cible MetaModule) : aucune allocation dans `process()`, coût maîtrisé du suréchantillonnage.

# Modèle sonore

Inspiré de la topologie des overdrives à écrêtage doux (étage d'ampli avec diodes dans la contre-réaction, filtrage avant / après), sans copier un circuit précis. Même chaîne, indépendante, pour chaque canal (L, R), réglages communs. Implémentation : `src/GreaseDsp.hpp`.

```
         ┌── grave (< XOVER), non traité ──────────────────────────── retard (latence) ─────────────┐
IN/ref ──┤ crossover LR4                                                                             ├─► MIX ─► LEVEL ─► OUT×ref
         └── aigu ─► [↑×4] ─► lm + comp·(hm + écrêteur(G·hm)) ─► [↓×4] ─► DC ─► bosse médium ─► TONE ┘   (dry/wet)
                              hm = passe-haut BODY(aigu), lm = le reste
   dry = LP4 + HP4 (passe-tout du 2e ordre, même phase que grave + aigu), retardé de la latence.
```

- **Crossover (XOVER)** : Linkwitz-Riley 4e ordre (24 dB/oct, deux Butterworth en cascade). La somme grave + aigu est un passe-tout : réponse plate quand rien ne sature. Le grave sous XOVER contourne l'écrêteur et est réinjecté tel quel : **la fondamentale d'une basse reste propre**, même à DRIVE maximal (sinus 55 Hz : 0,05 % de THD à DRIVE 100 %). XOVER réglable de 40 à 250 Hz ; en butée gauche (**OFF**, premiers 5 % de la course), la coupure descend à 10 Hz : tout le signal passe par l'écrêteur, sans discontinuité.
- **Pré-emphase (BODY)** : passe-haut du 1er ordre (800 Hz à BODY 0 % → 80 Hz à BODY 100 %, exponentiel) sur la bande aigu ; seule sa sortie (`hm`) attaque l'écrêteur. BODY bas = seul le haut-médium sature (serré, « tight ») ; BODY haut = le bas-médium sature aussi (plus gras). Le bas-médium non envoyé à l'écrêteur (`lm`) passe propre, à gain unité.
- **Écrêteur doux asymétrique** : sigmoïde algébrique `s(v) = v / √(1 + v²)` (plus douce que `tanh`, sans cassure), genou `CLIP_LEVEL` = 1,0 (= niveau nominal). CHARACTER décale le point de fonctionnement (biais `b` de 0 à 1) : `écrêteur(u) = K·(s(u/A + b) − s(b))`, pente unité à l'origine, d'où des **harmoniques paires** (chaleur, « lampe ») sans changer le gain petit signal. La composante continue créée par l'asymétrie est retirée par un DC blocker (10 Hz).
- **Signal propre ajouté en interne, puis retiré à fort DRIVE** : jusqu'à DRIVE 60 %, comme dans un ampli non inverseur à diodes, la sortie = signal propre + partie écrêtée bornée : le son reste « pédale », l'attaque est préservée. Au-delà, le poids du signal propre (`cleanWeight`) descend en douceur (courbe en S) jusqu'à 0 à DRIVE 100 % : la sortie devient l'écrêtage seul, presque carré, pour aller vers le **bien sale**.
- **Bosse de médium** : cloche 700 Hz (Q 0,7), 0 dB à DRIVE 0, +2 dB à DRIVE 35 %, +2,5 dB à DRIVE 100 % (voicing des pédales blues, transparent à DRIVE 0).
- **TONE** : < 50 % : passe-bas Butterworth de 1,5 kHz (0 %) à 20 kHz (50 %), retiré progressivement entre 40 et 50 % ; 50 % = neutre exact ; > 50 % : shelf aigu 2,5 kHz, de 0 à +5 dB.
- **Compensation de niveau adaptative** : table (CHARACTER × DRIVE × niveau, 9 × 33 × 19 points, niveaux de 1/64 à 32 par demi-octave) du rapport RMS(x) / RMS(w·x + écrêteur(G·x)) pour un sinus d'amplitude L, calculée à la construction (≈ 1,6 ms sur PC, 22 Ko). Le niveau est celui du signal qui attaque l'écrêteur (`hm`), mesuré par un suiveur de crête (attaque 1 ms, relâchement 100 ms) ; la table est lue tous les 8 échantillons et le gain interpolé linéairement entre deux lectures. Le gain suit donc le niveau réel : à fort DRIVE, les notes faibles et les fins de notes ne remontent plus (une table statique les remontait de +6 dB sur une ligne acide). Elle ne s'applique **qu'à la partie qui passe par l'écrêteur** (`w·hm` + écrêtage) : le bas-médium propre garde son niveau.
- **MIX (dry/wet)** : mélange parallèle avec le signal d'entrée, en phase : le dry passe par le même passe-tout que le crossover, et la latence du suréchantillonnage est compensée sur le dry, la bande grave et le chemin de bypass.

# Fonctionnalités

## Contrôles
| Contrôle | Plage | Défaut | CV | Effet |
|---|---|---|---|---|
| **DRIVE** | 0 à 100 % (gain du chemin d'écrêtage 0 à +40 dB, exponentiel) | 35 % (G ≈ 1,8) | oui, atténuverteur, ±5 V = ±50 % | quantité de saturation. 0 % = transparent ; 35 % = grain net mais « pédale » ; au-delà de 75 % : bien sale |
| **TONE** | 0 à 100 % | 50 % (ouvert, neutre) | oui, ±5 V = ±50 %, s'ajoute au bouton | < 50 % : plus sombre ; > 50 % : plus brillant |
| **COLOR** | 0 à 100 % | 50 % | non | couleur de la saturation (TIGHT → FAT) : pilote ensemble CHARACTER, BODY et XOVER du moteur (voir ci-dessous) |
| **MIX** | 0 à 100 % | 100 % | oui, 0..10 V = 0..100 %, s'ajoute au bouton | dry/wet parallèle |
| **LEVEL** | −∞ à +6 dB | 0 dB | non | niveau de sortie après compensation |

### COLOR : trois réglages internes sur un seul bouton
Le moteur garde ses trois paramètres (asymétrie, épaisseur, crossover) ; COLOR les déplace ensemble :

| COLOR | CHARACTER (asymétrie) | BODY (HP avant l'écrêteur) | XOVER (grave propre sous) | Son |
|---|---|---|---|---|
| 0 % | 0 (symétrique, impaires) | 800 Hz | 250 Hz | serré, « transistor », grave intact |
| 50 % | 0,30 | ≈ 250 Hz (milieu) | 100 Hz | réglages par défaut de la v0.4 |
| 100 % | 1 (très asymétrique, paires) | 80 Hz | 40 Hz | gras, « lampe », le bas-médium sature aussi |

- CHARACTER = COLOR^1,737 (0,30 au milieu) ; BODY = COLOR ; XOVER exponentiel de 250 à 40 Hz.
- Mesures (x4, DRIVE 35 %) : THD à 1 kHz 4,4 % → 21 % ; à 110 Hz 0 % → 20 % de COLOR 0 à 100 %.

## Bypass
- Bypass natif de Rack (menu du module / Ctrl+E) : OUT L/R reçoivent directement IN L/R. Pas de bouton ni d'entrée gate sur la façade.

## Sensibilité d'entrée
- Fixe : 5 V crête = « 0 dB » pour l'écrêteur (niveau modulaire, Acid303). La sortie est remise à l'échelle : niveau de sortie ≈ niveau d'entrée.

## LED
- **DRIVE LED** (rouge) : activité de l'écrêteur (proportion de la partie écrêtée, max des deux canaux), utile pour voir que les accents saturent plus que les notes normales.

## Entrées / sorties
- **Entrées (5)** : IN L, IN R, DRIVE CV, TONE CV, MIX CV.
- **Sorties (2)** : OUT L, OUT R (±5 V nominal pour une entrée ±5 V, quel que soit DRIVE).
- **Normalisation** :
  - une seule entrée branchée (L **ou** R) : elle alimente les deux canaux ; le DSP ne calcule qu'un canal et copie le résultat sur les deux sorties (coût CPU d'un module mono) ;
  - les deux branchées : traitement stéréo indépendant, réglages communs ;
  - aucune : sorties à 0 V, DSP arrêté.
- Polyphonie : non (une voie par canal). Si une entrée polyphonique est branchée, ses canaux sont sommés.

# Contraintes DSP

- **Suréchantillonnage ×4 par défaut**, ×2 en option (menu contextuel, « mode éco »), autour de l'écrêteur uniquement. Demi-bandes FIR à phase linéaire (fenêtre de Kaiser, ~80 dB), polyphasés, dans `GreaseDsp.hpp` (le `twin::HalfBand` de `src/dsp/Decim.hpp` ne fait que la décimation et calcule les coefficients nuls) : 47 coefficients entre 1× et 2×, 23 entre 2× et 4×. Latence : 23 échantillons en ×2, 29 en ×4 (0,6 ms à 48 kHz), identique sur tous les chemins.
- **ADAA du 1er ordre** sur l'écrêteur, en plus du suréchantillonnage. Avec `F(v) = √(1 + v²)`, le quotient `(F(v) − F(vp)) / (v − vp)` se simplifie en `(v + vp) / (F(v) + F(vp))` : pas de division par `v − vp`, aucun cas particulier.
- L'étage suréchantillonné a un état (BODY, ADAA) : les deux échantillons d'une paire doivent être traités dans l'ordre (l'ordre d'évaluation des arguments d'une fonction n'est pas défini en C++ ; ce piège produisait des images à fs − n·f0 à −31 dB).
- Filtres : TPT 1er ordre et SVF (Simper), stables sous modulation, coefficients recalculés au rythme de contrôle et seulement si un réglage change. Coefficients communs aux deux canaux, états séparés.
- DRIVE, compensation, MIX, LEVEL et CHARACTER lissés (5 ms) pour éviter les zipper noises sous CV.
- Le moteur garde un bypass interne avec fondu de 5 ms (`Engine::setActive`), inutilisé par le module depuis la v0.5 (bypass natif de Rack).
- Indépendant du sample rate (44,1 → 96 kHz) ; recalcul sur changement de fréquence d'échantillonnage.

# Calibrage (critère d'acceptation)

Banc de test hors Rack : `tests/Grease_test.cpp` (dans le dépôt, `/tools` étant ignoré). Analyse FFT 65536 points, fenêtre Blackman-Harris ; sinus 55 Hz à 5 kHz et ligne de basse acide synthétique (dent de scie, passe-bas résonant, accents).
```
g++ -std=c++11 -O2 -Wall -Wextra -I src tests/Grease_test.cpp -o grease_test
./grease_test          # critères d'acceptation
./grease_test -v       # + balayages DRIVE / CHARACTER / COLOR / BODY×XOVER, tableau de repliement
./grease_test render <in.wav|acid> <out.wav> [drive=.. tone=.. color=.. body=.. xover=.. character=.. mix=.. level=.. ref=.. dry=1]
```

## Valeurs calibrées (décembre 2026, `namespace grease::cal`)

| Constante | Valeur | Rôle |
|---|---|---|
| `DRIVE_MAX_DB` | +40 dB | gain petit signal du chemin d'écrêtage à DRIVE 100 % |
| `DRIVE_CURVE` | 6 | loi exponentielle de DRIVE : G = Gmax·(e^(6d) − 1)/(e^6 − 1) ; G = 1,8 à Init, ≈ 19 à 75 % |
| `CLEAN_FADE_START`, `CLEAN_MIN` | 60 %, 0 | le signal propre interne s'efface de DRIVE 60 % à 100 % |
| `CLIP_LEVEL` | 1,0 | genou de l'écrêteur = niveau nominal (5 V) |
| `BIAS_MAX` | 1,0 | biais à CHARACTER 100 % |
| `BUMP_DB`, `BUMP_MAX_DB` | +2, +2,5 dB | bosse 700 Hz à DRIVE 35 % et 100 % |
| `COMP_LEVEL_MIN`, `ENV_ATTACK_S`, `ENV_RELEASE_S` | 1/64, 1 ms, 100 ms | axe des niveaux de la table, suiveur de crête |

Historique : la v0.3 (DRIVE max +24 dB, signal propre toujours présent, compensation statique) donnait 4,7 % de THD à Init et 19,5 % au maximum. Jugée trop légère à l'écoute (effet des réglages difficile à distinguer), d'où la v0.4. La v0.5 garde ce calibrage et simplifie la façade : COLOR remplace CHARACTER / BODY / X-OVER, le sélecteur INPUT (référence fixée à 5 V), le bouton FX ON et l'entrée FX GATE disparaissent, TONE reçoit une entrée CV.

## Résultats (×4, 48 kHz, sauf mention)

| Critère | Cible | Mesuré |
|---|---|---|
| DRIVE 0 %, sinus 1 kHz 5 V | THD < 0,5 % | 0,000 % |
| Init (DRIVE 35 %), sinus 1 kHz 5 V | THD 7 à 12 %, H2 > −40 dB | 8,1 %, H2 −26 dB, H3 −25 dB |
| DRIVE 75 % | THD > 18 % | ≈ 24 % |
| DRIVE 100 % (« bien sale ») | THD 25 à 45 % | 35,5 % |
| Dynamique (Init) : THD à 5 V / à 2,5 V | ≥ 1,2 | 8,1 % / 6,5 % = 1,25 |
| Basse : sinus 55 Hz, XOVER 100 Hz, BODY 0, DRIVE 100 % | THD < 1 % | 0,08 % |
| Réponse DRIVE 0, XOVER 100 Hz, MIX 0 / 50 / 100 %, 20 Hz – 10 kHz | ±0,5 dB | −0,03 dB au pire |
| Niveau RMS vs DRIVE, sinus 1 kHz 5 V | ±2 dB (bosse de médium comprise) | 0 à +1,6 dB |
| Niveau RMS vs DRIVE, ligne acide | ±1,5 dB jusqu'à 80 %, ±3 dB au-delà | +0,9 dB à 80 %, +2,3 dB à 100 % |
| Gain à 150 Hz vs DRIVE (info) | – | −0,0 à +0,1 dB |
| Repliement : sinus 5 kHz, DRIVE 100 %, composantes < 16 kHz | ×4 : < −54 dB ; ×2 : < −38 dB | ×4 : −57,5 dB (48 k), −54,9 dB (44,1 k) ; ×2 : −43,4 / −39,7 dB |
| Bypass : bascule sur sinus 1 kHz | aucune marche > régime établi | OK |
| Stéréo / mono, silence, entrée ±12 V | sorties indépendantes, pas de NaN | OK |
| THD à 44,1 / 48 / 96 kHz | écart < 1 point | OK |
| CPU (PC de bureau) | < 1 % mono, < 2 % stéréo | ×4 : 0,49 % mono, 1,0 % stéréo ; ×2 : 0,40 % / 0,76 % |

Remarques :
- **Repliement mesuré sous 16 kHz** : au-delà, entre 0,4 et 0,5 fs, on est dans la bande de transition du demi-bande, où le repliement retombe forcément (vers 19 kHz). Avec +40 dB de gain, un sinus de 5 kHz à DRIVE 100 % est un cas extrême (écrêtage quasi carré) ; à 1 kHz on reste sous −80 dB en ×4.
- **THD à 1 kHz** : la bosse de médium (700 Hz) renforce la fondamentale et minore un peu la THD mesurée ; sur des signaux riches (dent de scie, accords), l'intermodulation rend DRIVE > 75 % nettement plus sale que les chiffres ne le suggèrent.
- **Niveau de la ligne acide à fort DRIVE** : malgré la compensation adaptative, la ligne monte encore de +2,3 dB à DRIVE 100 % (le suiveur de crête surestime un peu le niveau d'un signal très « pointu » comme une résonance).
- Le critère « dynamique » est passé de ×1,4 à ×1,2 : avec plus de grain dès Init, 2,5 V sature déjà nettement. À juger à l'oreille.

Reste à faire : validation à l'oreille en A/B sur une ligne acide (avec et sans accents, résonance basse et haute), puis sur une boucle de batterie stéréo ; mesure CPU sur MetaModule (choix ×4 / ×2 par défaut sur cette plateforme).

# Panneau

**8 HP**, généré par `tools/Grease/make_panel.py` (Python MSYS2 MinGW64 + Inkscape) : `res/Grease.svg` (texte converti en contours), `res/Grease.png` (MetaModule, 240 px de haut) et `src/GreaseLayout.hpp` (positions en mm, `namespace grease_layout`). Ne pas éditer ces trois fichiers à la main.
```
/c/msys64/mingw64/bin/python3 tools/Grease/make_panel.py [--preview apercu.png]
```

| Zone | Contenu (composant Rack) |
|---|---|
| Haut | **DRIVE** (RoundLargeBlackKnob) + LED **CLIP** rouge (activité de l'écrêteur) |
| Rangée 1 | **TONE** (repères DARK / BRIGHT, repère orange au centre = neutre), **COLOR** (repères TIGHT / FAT) (RoundBlackKnob) |
| Rangée 2 | **MIX** (repères DRY / WET), **LEVEL** |
| Commande | **ATTEN** de DRIVE CV (Trimpot, −100 à +100 %, défaut +100 %) |
| Jacks CV | **DRIVE CV** (sous son atténuverteur), **TONE CV**, **MIX CV** |
| Jacks audio | **IN L**, **IN R**, **OUT L**, **OUT R** (sorties dans le cadre orange) |

Menu contextuel : **Oversampling** x2 (éco) / x4 (défaut), sauvegardé dans le patch. Bypass Rack natif : IN L → OUT L, IN R → OUT R.

# Intégration (5 endroits, cf. `CLAUDE.md`)

`src/Grease.cpp`, `src/plugin.hpp` / `src/plugin.cpp`, `plugin.json` + `plugin-mm.json`, `CMakeLists.txt`, `res/Grease.svg` + `.png`.

# Évolutions (v2)

- **SAG / dynamique** : suiveur d'enveloppe qui fait légèrement varier la polarisation et le gain (l'écrêtage « respire » et se tasse comme un ampli à lampes qui s'affaisse).
