# Rumble — Spécifications (v1.0 : 8 patterns, NEW / KEEP, réverbe d'AULA)

> Révision décidée et codée le 2027-01-01 ; la v0.5 est dans l'historique Git de ce fichier. Maquette : `tools/Rumble/maquette_v2.html` (hors Git).

# Contexte

Module qui ajoute un rumble techno à un kick, pour VCV Rack 2 et 4ms MetaModule (même code source, cf. `CLAUDE.md`).
- Slug et nom : **`Rumble`** / **Rumble**. Statut `dev` au départ.
- `src/Rumble.cpp` (collage Rack), `src/RumbleDsp.hpp` (son) et `src/RumbleEngine.hpp` (groove, lignes, variation), tous deux sans dépendance à Rack et testables à part, `src/RumbleLayout.hpp` (généré avec le SVG).
- Description : *« Techno rumble for any kick: reverb, delay or synth low end with groove, ducking, bass lines and fills over eight patterns »*.
- Prototype d'écoute : `tools/Rumble/rumble_proto.cpp` (hors Git), WAV dans `tools/Rumble/wav/`.

# Décisions de la v1.0

| Constat | Décision |
|---|---|
| Le rumble n'a pas à évoluer seul pendant un morceau | section VARIATION supprimée : MUTATE, HOLD, BACK, dérive, MUTATE et HOLD du fill |
| Besoin de 8 rumbles choisis, faciles à rappeler, comme dans BassLines | 8 patterns avec leur son et leur fill, entrée PAT |
| Entrées TRIG et NEW inutiles | supprimées, ainsi que NEW LINE : un tirage déclenché par câble ne pourrait pas être gardé |
| Réverbe de la v0.5 peu aimée | Room d'AULA, préférée à l'écoute à l'ancienne, Hall, Plate et Ambient |
| DECAY : 0,6 s utile, 6 s trop long ; SIZE s'entend | DECAY de 0,4 à 3 s, SIZE gardé |
| Duck difficile à comprendre : 5 grooves sur 6 sont déjà muets sur le kick | courbe du duck dessinée à l'écran |

# Ce que l'écoute a tranché (v0.1 à v0.5)

Historique : MUTATE, EVERY, HOLD, BACK et les mémoires cités ici sont remplacés par la v1.0.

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
- **Réverbe** : Room du moteur d'AULA et AULA Live (`src/dsp/AulaEngine`), qualité Eco, 100 % traitée, ramenée en mono, sans pré-délai. Un seul type d'espace : en changer vide la réverbe et coupe le son un instant. Calculée vers 12 kHz, car rien n'est gardé au-dessus de 300 Hz : 4 fois moins de CPU, 0,5 dB d'écart.
- **Delay** : le kick est raccourci à une double croche (fondu de 30 ms), puis rejoué sur les pas 2, 3 et 4. Sans ce raccourci, les copies se chevauchent et leurs graves s'annulent.
- **Synthé** : sinus + harmoniques 2 et 3, enveloppe relancée à chaque pas, phase continue (pas de clic), glissement court entre notes.
- **SOURCE** : fondu continu à puissance constante, réverbe → delay → synthé.
- **DRIVE** : `tanh` asymétrique. L'entrée étant filtrée à 300 Hz, pas de suréchantillonnage prévu ; repliement à vérifier au banc de test.
- **CUTOFF** : passe-bas 24 dB/oct, 80 à 300 Hz.
- **DUCK** : fermeture en environ 2 ms, maintien, puis retour courbe. Il suit les kicks réellement reçus, pas l'horloge.
- **Égalisation des sources, en direct** : le niveau du kick est mesuré sur la double croche capturée, donc connu avant la première répétition ; le niveau de la réverbe et celui du rumble filtré sont corrigés une fois par temps, sous le kick (±12 dB). Le rumble suit le niveau du kick. Mesuré : 0,6 dB d'écart entre les sources, moins de 2 dB entre la première mesure et le régime établi.

# Contrôles

| Contrôle | Plage | Par pattern | Tiré par NEW |
|---|---|---|---|
| **SOURCE** | réverbe → delay → synthé | oui | oui |
| **GROOVE** | passage continu entre 6 formes (voir plus bas) | oui | oui |
| **DECAY** | réverbe : durée, 0,4 à 3 s (NEW : 0,6 à 2,4 s) | oui | oui |
| **SIZE** | réverbe : taille de l'espace | oui | oui |
| **REPEATS** | delay : 0 = répétitions égales, 100 % = de plus en plus faibles et sombres | oui | oui (0 une fois sur deux, sinon 20 à 60 %) |
| **TONE** (ex-COLOR) | synthé, de rond à riche en harmoniques | oui | oui |
| **DRIVE** | 0 à 100 % | oui | oui |
| **CUTOFF** | 80 à 300 Hz | oui | oui |
| **GATE** | longueur des doubles croches, 50 à 100 % | oui | oui |
| **DUCK AMOUNT** | profondeur, 0 à 100 % | oui | non |
| **DUCK RELEASE** | retour du duck, 50 à 300 ms | oui | oui |
| **AUTO, EVERY, LENGTH** | fill automatique (voir Fills) | oui | non |
| **TUNE** | 32 à 65 Hz (do 0 à do 1) | commun | non |
| **NOTES, SCALE** | prochain tirage de ligne | commun | non |
| **LEVEL, KICK** | −∞ à +6 dB : rumble, et kick dans MIX | commun | non |

**Formes de GROOVE** (niveau des 4 doubles croches) : plat `1 1 1 1`, montant `0 .45 .7 1`, galop `0 1 .2 1`, syncopé `0 .25 1 .35`, contretemps `0 0 1 0`, fin de temps `0 0 1 1`.

## Lignes de basse (synthé)

| Contrôle | Effet |
|---|---|
| **NOTES** | 0 = fondamentale seule ; 45 % = lignes sages ; 90 % = lignes libres |
| **SCALE** | mineur, phrygien, pentatonique mineur |
| **NEW LINE** (bouton) | tire une nouvelle ligne sans toucher au reste du son ; se garde avec le KEEP de RUMBLE |

Ce qui garde le hasard musical :
- motif d'un temps, répété sur la mesure, avec une réponse au 4e temps (parfois aussi au 2e) ;
- jamais de note sur le kick ;
- surtout des degrés voisins, de −4 à +7 demi-tons autour de TUNE ;
- toujours au moins un appui sur la fondamentale dans le motif ;
- un silence au plus dans le motif, jamais juste avant le kick ;
- pas de saut de plus de 5 demi-tons entre deux notes voisines ;
- si un silence tombe sur l'appui principal du groove, la note est jouée quand même : jamais de temps muet.

La ligne ne s'entend que si SOURCE contient du synthé.

## Patterns

- **8 patterns** : son, ligne de basse, duck, son et réglages du fill. Enregistrés avec le patch ; au départ, les 8 sons de la maquette v2, préférés à l'écoute.
- **Clic** sur un bouton ou une vignette : rappel au début de la mesure suivante. **Entrée PAT** : tout de suite, à la mesure 1 du cycle de fill (1 V = P1 … 8 V = P8, règles de `src/SeqClock.hpp`), sans jamais décaler le rumble par rapport au kick ; RESET remet le pattern demandé.
- Au rappel, les potards prennent les valeurs du pattern. **Tourner un potard enregistre tout de suite** dans le pattern en cours (pendant un essai : dans l'essai).
- **Appui long** sur un bouton : y copie ce qu'on entend, sans quitter le pattern en cours. Glisser une vignette sur une autre : copie (Rack).
- Pas d'affichage d'un pattern sans le jouer, contrairement à BassLines : un rumble se règle à l'oreille.

## NEW et KEEP

Une paire pour RUMBLE, une pour FILL : on garde un bon rumble et on continue à chercher son fill.
- **NEW** : tire un essai, joué au début de la mesure suivante. Le pattern n'est pas modifié. Un nouvel appui tire un autre essai.
- **KEEP** : allumé pendant un essai ; l'écrit dans le pattern.
- **Abandonner l'essai** : clic sur le pattern en cours, ou changement de pattern. PAT rappelle donc toujours la version gardée.

Règles de tirage : SOURCE entre 0,35 et 1,25 ou entre 1,7 et 2, sur l'échelle 0 (réverbe) – 1 (delay) – 2 (synthé) ; réverbe dominante : CUTOFF ≥ 120 Hz ; groove jamais descendant ; au synthé : GATE ≥ 80 %, CUTOFF ≥ 170 Hz, DRIVE ≥ 40 %, TONE ≥ 90 %.

## Fills

Un passage plus intense, puis retour exact au rumble. Chaque pattern a le sien, toujours le même.

| Contrôle | Effet |
|---|---|
| **AUTO** | OFF, FILL, RISE, BOTH (en alternance) |
| **EVERY** | un fill toutes les 1, 2, 4, 8, 16 ou 32 mesures, comptées depuis le départ du pattern |
| **LENGTH** | ½, 1 ou 2 mesures, à la fin du cycle |
| **FILL** (bouton + entrée gate) | fill à la main, le temps de l'appui |

- **FILL** : source delay + synthé, ligne pentatonique propre au fill, toutes les doubles croches, filtre et saturation plus ouverts.
- **RISE** : le rumble en cours s'ouvre peu à peu : filtre (+1 à +1,5 octave, 300 Hz au plus), saturation, groove qui se remplit, +2,3 dB à la fin.

## Écran (109,2 × 63,7 mm, toile de 240 × 140, comme BassLines)

- Ligne 1 : pattern, source entendue, nom du groove ; remplacée par le nom et la valeur du potard qu'on tourne, avec (NO REVERB), (NO DELAY), (NO SYNTH) ou (IN FILLS ONLY) s'il est sans effet.
- Une mesure de rumble : niveau des 16 doubles croches, courbe blanche du duck, repères des kicks, barre verte de lecture ; ligne de basse en dessous.
- Cycle de EVERY, fill en ambre (FILL) ou rouge (RISE) ; mesure en cours, compte à rebours, « KEEP ? », « NEXT P2 ».
- 8 vignettes : source, groove, présence d'un fill ; cadre orange pendant un essai.

# Entrées / sorties

- **Entrées** : KICK (audio, attaques détectées), CLOCK (doubles croches ; autres divisions au menu), RESET (début de mesure et du cycle de fill), PAT, V/OCT, SOURCE CV, CUTOFF CV, LEVEL CV, FILL.
- **Sorties** : MIX, RUMBLE (seul), DUCK (enveloppe 0–10 V, pour faire pomper d'autres sons).
- Les CV s'ajoutent au son, jamais aux potards : NEW et KEEP ne les y inscrivent pas. V/OCT est lu à chaque double croche.
- **Sans CLOCK** : tempo déduit de l'écart entre les kicks, supposés à la noire.
- **Sans KICK** : le rumble se tait.

# Contraintes

- Aucune allocation dans `process()` ; mémoire du delay réservée pour le tempo le plus lent accepté (60 BPM).
- Indépendant de la fréquence d'échantillonnage (44,1 à 96 kHz).
- Potards lissés ; changements de NEW et de pattern placés sous le kick, là où le duck ferme le rumble.
- Sorties RUMBLE et MIX : linéaires jusqu'à 7 V, puis arrondies vers 10 V.
- PC : 0,27 à 0,39 % d'un cœur, dont 0,11 % pour la réverbe (0,15 % pour celle de la v0.5). MetaModule : coût à mesurer. La réverbe n'est pas calculée quand SOURCE ne l'utilise pas.

# Critères d'acceptation (`tests/Rumble_test.cpp`)

| Critère | Cible |
|---|---|
| Rumble sous le kick (5 à 40 ms), DUCK 100 % | < −60 dB |
| Écart de niveau entre les trois sources | < 3 dB |
| Part au-dessus de 80 Hz, 200 tirages NEW | > −22 dB pour un rumble à −15,4 dB efficaces |
| 1000 lignes tirées | toutes les règles ci-dessus respectées |
| NEW sans KEEP | pattern inchangé, retour exact par clic ou PAT |
| Patterns | rappel exact après enregistrement du patch ; clic à la mesure, PAT tout de suite |
| Fills automatiques | exactement toutes les EVERY mesures depuis le départ du pattern |
| Fills | seulement en fin de cycle, retour exact aux potards |
| Changement de tempo, RESET, entrées extrêmes | pas de clic, pas de NaN |

# Étapes

1. *(fait)* Première version (v0.5) : moteur, tests, module Rack.
2. *(fait)* Maquette v2 validée ; WAV de comparaison des réverbes (`tools/Rumble/make_reverb_ab.py`).
3. *(fait)* Choix à l'écoute : Room, DECAY de 0,4 à 3 s, SIZE gardé.
4. *(fait)* Moteur v1.0 et tests ; façade 28 HP (`tools/Rumble/make_panel.py`), écran, module. 13 presets d'usine, un son chacun, chargé dans le pattern en cours. Les mémoires d'un patch v0.5 deviennent des patterns.
5. *(fait)* Essai dans Rack validé (2027-01-01). Les 8 patterns de départ sont ceux de la maquette v2. Guides FR et EN.
6. Mesure CPU sur un vrai MetaModule, puis choix dev ou release.
