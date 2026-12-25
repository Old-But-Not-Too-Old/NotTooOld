# Rumble — Spécifications (v0.5 : façade par rôle, REPEATS, potards sans effet signalés à l'écran)

# Contexte

Module qui ajoute un rumble techno à un kick, pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- Slug et nom : **`Rumble`** / **Rumble**. Statut `dev` au départ.
- `src/Rumble.cpp` (collage Rack), `src/RumbleDsp.hpp` (son) et `src/RumbleEngine.hpp` (groove, lignes, variation), tous deux sans dépendance à Rack et testables à part, `src/RumbleLayout.hpp` (généré avec le SVG).
- Description : *« Techno rumble for any kick: reverb, delay or synth low end with groove, ducking, random bass lines and slow drift »*.
- Prototype d'écoute : `tools/Rumble/rumble_proto.cpp` (hors Git), WAV dans `tools/Rumble/wav/`.

# Ce que l'écoute a tranché

| Constat | Décision |
|---|---|
| Delay et synthé préférés, la réverbe seule est la moins aimée (montante et « respiration » restent bonnes) | la réverbe reste une couleur ; NEW ne tire jamais la réverbe seule |
| Rumble au delay (plat, galop, montant) = l'idée même du rumble | réglage de départ : delay, groove montant |
| Synthé mélodique adoré | générateur de lignes de basse, avec son propre bouton de tirage |
| Tirages au hasard et dérive très appréciés | les deux au cœur du module, sur la façade |
| La dérive ne doit pas changer trop souvent | EVERY : nombre de mesures avant changement |
| Bon mix en général, volume à pouvoir régler | potard RUMBLE LEVEL et son CV |
| 09 : rumble peu audible ; tirage 8 raté | mesuré : environ 8 dB de moins au-dessus de 80 Hz que les autres sources. Synthé plus riche en harmoniques |
| Tirage 6 raté | cause probable : réverbe presque seule et groove descendant. Les deux sont exclus du tirage |
| 15 (synthé enrichi) validé, mais 08 et 10, plus ronds, sont adorés aussi | potard COLOR, de rond à riche |
| Lignes 16.3, 16.6, 17.3, 17.6 : bonnes, mais « à réserver à un fill » | ce sont les quatre rendues avec la source delay + synthé (1,5) ; la 16.6 ne joue presque que la fondamentale. C'est la source qui surprend, pas les notes : cette zone devient la couleur des fills |
| Passer d'un rumble tranquille à un fill surprend | mode FILL / RISE en fin de cycle ; NEW et MUTATE n'entrent plus dans la zone delay + synthé |
| Ligne 17.4 : trop de variation | saut maximal de 5 demi-tons ; une seule note changée au 2e temps |
| Les 8 tirages de 18 validés | règles de tirage conservées |
| Premier essai dans Rack : SOURCE, GROOVE et FILL TYPE difficiles à comprendre, voyants BEAT sans intérêt | écran ; FILL TYPE devient AUTO FILL ; voyants supprimés |
| Pas clair : quels potards agissent sur la réverbe, le delay, tout le son, et sur quoi agit MUTATE | zones REVERB, DELAY, SYNTH et ALL SOURCES ; cercle orange autour de ce que MUTATE fait varier ; SOURCE et GROOVE plus grands ; valeurs écrites autour de SCALE, EVERY, AUTO FILL et LENGTH ; « NO SYNTH », etc. à l'écran ; un réglage propre au delay (REPEATS) |
| Impossible de garder une dérive ou un fill réussi | HOLD et HOLD FILL ; FILL MUTATE à 0 au départ (toujours le même fill) |
| Vouloir retrouver ses réglages | 8 mémoires dans le patch, 13 presets d'usine |
| 12 (très saturé) spectaculaire, peut-être lassant | accessible au potard ; reste possible au tirage, sans être fréquent |

# Modèle sonore

```
KICK ─┬─► réverbe grave ─────────┐
      ├─► delay (3 doubles) ─────┼─► SOURCE ─► PB 300 Hz ─► DRIVE ─► CUTOFF ─► PH 28 Hz ─► GROOVE ─► DUCK ─► LEVEL ─┬─► RUMBLE
      │   ligne ─► synthé ───────┘                                                                                 ▼
      └───────────────────────────────────────────────────────────────────────────────────────────────────────────(+)─► MIX
```

- **Mono** de bout en bout.
- **Réverbe** : `brever::FdnReverb`, amortie, sans modulation.
- **Delay** : le kick est raccourci à une double croche (fondu de 30 ms), puis rejoué sur les pas 2, 3 et 4. Sans ce raccourci, les copies se chevauchent et leurs graves s'annulent.
- **Synthé** : sinus + harmoniques 2 et 3, enveloppe relancée à chaque pas, phase continue (pas de clic), glissement court entre notes.
- **SOURCE** : fondu continu à puissance constante, réverbe → delay → synthé.
- **DRIVE** : `tanh` asymétrique. L'entrée étant filtrée à 300 Hz, pas de suréchantillonnage prévu ; repliement à vérifier au banc de test.
- **CUTOFF** : passe-bas 24 dB/oct, 80 à 300 Hz.
- **DUCK** : fermeture en environ 2 ms, maintien, puis retour courbe. Il suit les kicks réellement reçus, pas l'horloge.
- **Égalisation des sources, en direct** : le niveau du kick est mesuré sur la double croche capturée, donc connu avant la première répétition ; le niveau de la réverbe et celui du rumble filtré sont corrigés une fois par temps, sous le kick (±12 dB). Le rumble suit le niveau du kick. Mesuré : 0,6 dB d'écart entre les sources, moins de 2 dB entre la première mesure et le régime établi.

# Contrôles

| Contrôle | Plage | Départ | Tiré par NEW | Dérive avec MUTATE |
|---|---|---|---|---|
| **SOURCE** | réverbe → delay → synthé | delay | oui | oui |
| **GROOVE** | passage continu entre 6 formes (voir plus bas) | montant | oui | oui |
| **GATE** | longueur des doubles croches, 50 à 100 % | 100 % | oui | non |
| **DECAY** | longueur de la réverbe | moyen | oui | non |
| **REPEATS** | delay : 0 = répétitions égales, 100 % = de plus en plus faibles et sombres | 0 % | oui (0 une fois sur deux, sinon 20 à 60 %) | non |
| **DRIVE** | 0 à 100 % | 35 % | oui | oui |
| **CUTOFF** | 80 à 300 Hz | 130 Hz | oui | oui |
| **COLOR** | synthé, de rond à riche en harmoniques | 50 % | oui | non |
| **DUCK** | profondeur, 0 à 100 % | 100 % | non | non |
| **RELEASE** | retour du duck, 50 à 300 ms | 90 ms | oui | non |
| **RUMBLE LEVEL** | −∞ à +6 dB | 0 dB | non | non |
| **KICK LEVEL** | −∞ à +6 dB, dans MIX | 0 dB | non | non |
| **TUNE** | 32 à 65 Hz (do 0 à do 1) | sol 0, 49 Hz | non | non |

**Formes de GROOVE** (niveau des 4 doubles croches) : plat `1 1 1 1`, montant `0 .45 .7 1`, galop `0 1 .2 1`, syncopé `0 .25 1 .35`, contretemps `0 0 1 0`, fin de temps `0 0 1 1`.

## Lignes de basse (synthé)

| Contrôle | Effet |
|---|---|
| **NOTES** | 0 = fondamentale seule ; 45 % = lignes sages ; 90 % = lignes libres |
| **SCALE** | mineur, phrygien, pentatonique mineur |
| **NEW LINE** (bouton + entrée trigger) | tire une nouvelle ligne sans toucher au reste du son |

Ce qui garde le hasard musical :
- motif d'un temps, répété sur la mesure, avec une réponse au 4e temps (parfois aussi au 2e) ;
- jamais de note sur le kick ;
- surtout des degrés voisins, de −4 à +7 demi-tons autour de TUNE ;
- toujours au moins un appui sur la fondamentale dans le motif ;
- un silence au plus dans le motif, jamais juste avant le kick ;
- pas de saut de plus de 5 demi-tons entre deux notes voisines ;
- si un silence tombe sur l'appui principal du groove, la note est jouée quand même : jamais de temps muet.

La ligne ne s'entend que si SOURCE contient du synthé.

## Variation

- **NEW** (bouton + entrée trigger) : tire un nouveau rumble, appliqué au début de la mesure suivante. **Les potards prennent les valeurs tirées** : le résultat se voit, se retouche et s'enregistre avec le patch.
- **BACK** (bouton) : annule le dernier tirage ou rappel de mémoire (8 niveaux, non enregistrés avec le patch). Remet les potards, la ligne, la dérive et le fill d'avant.
- **MUTATE** : ampleur de la dérive ; 0 = aucune. Elle s'ajoute aux potards sans les bouger et repart toujours de leurs positions : elle ne s'éloigne donc jamais trop, et couper MUTATE ramène au son de départ.
- **EVERY** : changement toutes les 1, 2, 4, **8**, 16 ou 32 mesures.
- **HOLD** (bouton à bascule) : garde la dérive en cours, ampleur comprise, même après RESET. Relâché, la dérive reprend au cycle suivant. NEW et les mémoires restent actifs et repartent sans dérive.

Règles de tirage de NEW : SOURCE entre 0,35 et 1,25 ou entre 1,7 et 2, sur l'échelle 0 (réverbe) – 1 (delay) – 2 (synthé) ; groove jamais descendant ; au synthé : GATE ≥ 80 %, CUTOFF ≥ 170 Hz, DRIVE ≥ 40 %, COLOR ≥ 90 %. MUTATE respecte la même zone interdite, sauf si le potard SOURCE y est déjà.

## Fills

Un passage plus intense, puis retour exact au rumble de départ. Il prépare le changement au lieu de le subir : la dérive de MUTATE tombe juste après le fill.

| Contrôle | Effet |
|---|---|
| **AUTO FILL** | OFF, FILL, RISE, BOTH (en alternance) |
| **LENGTH** | ½, 1 ou 2 mesures, à la fin de chaque cycle de EVERY |
| **NEW FILL** (bouton) | tire un nouveau fill de référence, au début de la mesure suivante |
| **MUTATE** (du fill) | 0 : toujours le même fill ; sinon, à chaque fill, part de la ligne et de la couleur qui s'écarte de la référence ; 100 % : un nouveau à chaque fois |
| **HOLD FILL** (bouton à bascule) | garde le dernier fill joué |
| **FILL** (bouton + entrée gate) | fill à la main, le temps de l'appui |

- **FILL** : source delay + synthé, ligne pentatonique propre au fill, toutes les doubles croches, filtre et saturation plus ouverts.
- **RISE** : le rumble en cours s'ouvre peu à peu : filtre (+1 à +1,5 octave, 300 Hz au plus), saturation, groove qui se remplit, +2,3 dB à la fin.

## Mémoires et presets

- **8 mémoires** (boutons lumineux) : appui court = rappel au début de la mesure suivante ; appui de 0,7 s = enregistrement. Voyant faible : occupée ; vif : dernière rappelée ; clignotant : en attente. Effacement par le menu du module.
- Contenu : ce qu'on entend au moment de l'enregistrement. La dérive en cours est inscrite dans les potards (et dans une retouche du groove, gardée tant que GROOVE ne bouge pas), avec la ligne et le fill. TUNE, les volumes, MUTATE, EVERY et AUTO FILL ne sont ni enregistrés ni rappelés.
- Enregistrées avec le patch. *Initialize* les efface.
- **13 presets d'usine** (`tools/Rumble/make_presets.py` → `presets_src/Rumble/`), d'après les sons validés à l'écoute. Ils ne touchent ni à TUNE, ni aux volumes, ni aux mémoires.

## Écran (120 × 35 mm, toile de 240 × 70)

- Ligne 1 : source entendue (dérive, CV et fill compris) et nom du groove ; remplacée par le nom et la valeur du potard qu'on tourne, ou par un message de mémoire.
- Un potard sans effet le dit après sa valeur : (NO REVERB), (NO DELAY), (NO SYNTH), ou (IN FILLS ONLY) s'il ne s'entend que dans les fills automatiques.
- Frise : une case par mesure du cycle EVERY, fill automatique en ambre (FILL) ou rouge (RISE), partie jouée en clair, curseur blanc.
- Ligne 2 : mesure en cours et compte à rebours (« FILL IN 3 BARS », puis en temps).
- Groove en 4 barres et ligne de basse sur 16 pas (grisée sans synthé) : celles du fill pendant un fill. À droite : HOLD, HOLD FILL, MUTATING, MEM n.

# Entrées / sorties

- **Entrées** : KICK (audio), TRIG (facultatif : sinon détection d'attaque sur l'audio), CLOCK (doubles croches ; autres divisions au menu), RESET (début de mesure), V/OCT, SOURCE CV, CUTOFF CV, LEVEL CV, NEW, NEW LINE, FILL.
- **Sorties** : MIX, RUMBLE (seul), DUCK (enveloppe 0–10 V, pour faire pomper d'autres sons).
- Les CV s'ajoutent au son, jamais aux potards : NEW et BACK ne les y inscrivent pas. V/OCT est lu à chaque double croche.
- **Sans CLOCK** : tempo déduit de l'écart entre les kicks, supposés à la noire.
- **Sans KICK** mais avec TRIG : réverbe et delay sont muets, le synthé fonctionne.

# Contraintes

- Aucune allocation dans `process()` ; mémoire du delay réservée pour le tempo le plus lent accepté (60 BPM).
- Indépendant de la fréquence d'échantillonnage (44,1 à 96 kHz).
- Potards lissés ; changements de NEW et MUTATE placés sous le kick, là où le duck ferme le rumble.
- Sorties RUMBLE et MIX : linéaires jusqu'à 7 V, puis arrondies vers 10 V.
- PC : 0,26 à 0,39 % d'un cœur. MetaModule : coût à mesurer. La réverbe n'est pas calculée quand SOURCE ne l'utilise pas.

# Critères d'acceptation (`tests/Rumble_test.cpp`)

| Critère | Cible |
|---|---|
| Rumble sous le kick (5 à 40 ms), DUCK 100 % | < −60 dB |
| Écart de niveau entre les trois sources | < 3 dB |
| Part au-dessus de 80 Hz, 200 tirages NEW | > −22 dB pour un rumble à −15,4 dB efficaces |
| 1000 lignes tirées | toutes les règles ci-dessus respectées |
| MUTATE à 0 | son identique au réglage des potards |
| Durée entre deux dérives | exactement EVERY mesures |
| Fills | seulement en fin de cycle, retour exact aux potards |
| Changement de tempo, RESET, entrées extrêmes | pas de clic, pas de NaN |

# Étapes

1. *(fait)* `RumbleDsp.hpp`, `RumbleEngine.hpp` et leur banc de test `tests/Rumble_test.cpp`. 
2. Module Rack (28 HP, `tools/Rumble/make_panel.py`) *(fait)* ; premier essai dans Rack *(fait)*, écran, HOLD, mémoires et presets *(faits, à essayer)*.
3. Façade définitive, mesure CPU sur MetaModule, guides FR et EN.
