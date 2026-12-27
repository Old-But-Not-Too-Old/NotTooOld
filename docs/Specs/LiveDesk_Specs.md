# LiveDesk — Spécifications (v1.2, 2026-12-27 ; étapes 1 à 3 codées : console, boucles, filtres, EQ, HoldFX, LFO ; mesuré sur le MetaModule, § 10)

# 1. Contexte

Console de set live en **un seul module** : mixage 8 voies, un looper par voie, 3 départs AUX, effets à tenir sur le master, 4 LFO. Cible : 4ms MetaModule avec l'expandeur audio, piloté par un **Novation Launch Control XL** (première génération, « XL » dans la suite). Même code source pour VCV Rack 2.

- Nom et slug provisoires : **`LiveDesk`**. Statut `dev` (matériel propre à l'auteur, comme les Seq*).
- Reprend : `MixMatrix8x4` (matrice), `OctoLooper_ST` (boucles), `HoldFX` (effets du master), LFO, écran et rattrapage des potards des Seq*.

Principe directeur : **ce qui sert à tout moment ne change jamais de place**. Les faders sont toujours les volumes, la rangée de boutons du bas toujours les boucles. Seuls les potards et la rangée de boutons du haut ont des pages.

# 2. Entrées et sorties

| MetaModule | Usage |
|---|---|
| 6 entrées audio + 6 de l'expandeur | voies 1–4 stéréo (8 jacks), voies 5–8 mono (4 jacks) : **12 sur 12** |
| Gate In 1 | **CLOCK** |
| Gate In 2 | **RESET** (facultatif) : recale le temps 1 |
| 8 sorties audio | MASTER L/R, AUX1 L/R, AUX2 L/R, AUX3 L/R : **8 sur 8** |
| 8 sorties de l'expandeur | libres |
| USB | le XL en direct (un seul contrôleur : pas de H4MIDI) |

Une voie stéréo dont seule l'entrée L est branchée se comporte comme une voie mono. Pas d'entrées RECORD ni de sorties EOC.

# 3. Chemin du signal

```
IN → GAIN → LOOPER → FILTRE → EQ 3 bandes → MUTE/SOLO → FADER → PAN → bus MASTER → HOLDFX → niveau → coupe-bas, coupe-haut, TILT, graves en mono → limiteur → MASTER (AUX : niveau → coupe-bas, coupe-haut → limiteur)
                                                  │         └── départs POST ──────────┐
                                                  └──────────── départs PRE (défaut) ──┴→ AUX1..3 → niveau → AUX
```

**Le looper est avant la console** :
- la boucle est enregistrée brute : filtre, EQ, volume, pan, départs et LFO restent jouables dessus ;
- l'entrée est enregistrée même si la voie est en MUTE : une boucle se prépare en silence ;
- après l'enregistrement, l'instrument est libre : la voie continue seule.

Contrepartie : l'entrée et la boucle d'une voie partagent fader, EQ et départs. Le potard **MIX** de la voie (page LOOP, § 5) règle leur équilibre.

**Limiteurs** : sur les 4 sorties stéréo, plafond commun (page MAST, 1 à 7 V, 7 V par défaut), anticipation de 64 trames (1,3 ms, la même partout), retour 200 ms. Le limiteur interne de HoldFX est remonté à 20 V dans LiveDesk (`limitV`) : baisser MASTER rend un son propre, même si le mix dépasse 7 V avant lui.

**HoldFX n'agit que sur le MASTER.** Les AUX sortent avant lui : pendant un ROLL ou un FREEZE, les retours d'effets du modulaire continuent sans changement.

**Départs AUX** : stéréo, **PRE** par défaut comme `MixMatrix8x4` : fader baissé, la voie continue d'alimenter les effets du modulaire. Menu **AUX** : PRE / POST pour chacun des trois ; en POST, baisser le fader retire aussi la voie des effets. MUTE coupe les départs dans les deux cas. PAN n'agit que sur le master en PRE ; en POST, le départ suit aussi le pan. Voies stéréo : PAN est une balance ; voies mono : loi à puissance constante (−3 dB au centre, comme leurs départs PRE).

# 4. Le XL

Le module utilise un template d'usine fixe, sélectionné par SysEx au démarrage, et resélectionné si on en change à la main ; rien à configurer dans l'éditeur Novation.

| Contrôle | Rôle | Pages ? |
|---|---|---|
| 8 faders | **volume des voies 1–8** | jamais |
| 24 potards | page de potards (§ 5) | 8 pages |
| 8 boutons du bas | **boucle des voies 1–8** (§ 6) | jamais |
| 8 boutons du haut | selon le mode choisi à droite | 4 modes |
| DEVICE / MUTE / SOLO / RECORD ARM | mode de la rangée du haut | |
| ▲ ▼ | appui court : page de potards précédente / suivante (au relâchement, si elle est tenue moins de 0,6 s) ; tenues : presets | |
| ◀ | **SHIFT** (tenu) | |
| ▶ | **FREEZE** (tenu) | |

**Modes de la rangée du haut**

| Bouton | Rangée du haut |
|---|---|
| DEVICE (défaut) | **FX** : 8 effets HoldFX, actifs tant qu'on les tient |
| MUTE | mute de la voie |
| SOLO | solo de la voie |
| RECORD ARM | **LOOP** : appui = arrêt immédiat de la boucle ; appui court sur une boucle arrêtée = reprise ; tenu 1 s = effacement |

Appui court sur un bouton de mode : le mode reste. Bouton **tenu** : mode temporaire, retour au précédent au relâchement (RECORD ARM tenu montre la page LOOP, puis retour à la page d'avant). **Double-clic** (2e appui moins de 0,35 s après le 1er relâchement) : ouvre aussi la page du mode, puis la 2e au double-clic suivant : DEVICE = FX, LFO ; MUTE = SEND, CHAN ; SOLO = FILT, EQ ; RECORD ARM = LOOP. Tenu = plus de 0,35 s, ou un bouton du haut pressé entre-temps. Un effet s'arrête quand on lâche **son** bouton, même si le mode a changé (ex. rester en MUTE, tenir DEVICE et lancer un ROLL).

**Avec SHIFT**

| Geste | Action |
|---|---|
| SHIFT + bouton du bas 1–8 | page de potards directe ; la page 8 (MAST) ne s'ouvre que comme cela : ni ▲ ▼, ni double-clic |
| **RECORD ARM tenu** + bouton du bas 8 | **toutes les boucles à 1×** ; LED ambre = au moins une boucle n'est pas à 1× ; les boutons du bas 1–7 restent ceux des boucles |
| **MUTE tenu** + bouton du bas 1, 2, 3 | **tous les départs AUX1, AUX2 ou AUX3 à zéro** ; LED ambre = au moins un départ ouvert ; les autres boutons du bas ne font rien |
| **▲ tenue** + bouton du haut 1–8 | **enregistre** le preset : tout de suite si la case est vide, tenu 1 s si elle est remplie (§ 11) |
| **▼ tenue** + bouton du haut 1–8 | **rappelle** le preset |
| **▲ / ▼ tenue** + bouton du bas 1–8 | enregistre / rappelle un **preset de la page affichée** (§ 11) |
| SHIFT + bouton du haut 1–8 | **voie dans les effets** ou hors des effets, dans tous les modes ; LED verte = dedans |
| SHIFT + DEVICE | LATCH des effets |
| SHIFT + MUTE / SOLO | enlève tous les mutes / solos |
| SHIFT + RECORD ARM | QUANT des effets |
| SHIFT + ▶ | TAP (sans CLOCK) |
| SHIFT + potard | retour du réglage à sa valeur par défaut |

**LED** : potards et boutons de voie ont des LED rouge / vert / ambre. Potards : couleur par rangée, éteints s'ils sont sans effet dans la page. Boucles : § 6. Effets (mode FX) : vert = tenu, ambre = LATCH, clignotant = attend sa double croche (QUANT) ou assez de son enregistré (ROLL, FREEZE), vert faible = s'éteint encore (FADE, répétitions du DLAY). Potard : LED faible si le réglage est à sa valeur par défaut, forte sinon ; page LFO : une couleur par LFO. Envoi des seuls changements, 16 LED par SysEx, un message par 4 ms au plus ; la surface entière est renvoyée en 3 s en tâche de fond, pour un XL branché après coup ; sous Rack, depuis un thread séparé (comme GridTrig).

**Potards et faders** : rattrapage des Seq* (« value scaling »), ni saut ni zone morte. Le XL n'annonce pas ses positions : au chargement, le premier mouvement d'un fader ne sert que de point de départ. L'écran signale les faders pas encore touchés. **Exception : SPEED**, qui n'agit qu'une fois le potard arrivé à la valeur (une boucle remise à 1× y reste) ; un trait blanc montre la position du potard.

# 5. Pages de potards

Pages 1 à 4 et 7 : une colonne = une voie, comme les faders.

| Page | Rangée 1 | Rangée 2 | Rangée 3 |
|---|---|---|---|
| 1 **SEND** | AUX1 | AUX2 | AUX3 |
| 2 **LOOP** | SPEED (−2× à +2×) | FDBK | MIX (entrée / boucle) |
| 3 **EQ** | HIGH | MID | LOW |
| 4 **CHAN** | GAIN | PAN | SEAM (fondu de bouclage) |
| 5 **FX** | 1er paramètre des 8 effets | 2e paramètre des 8 effets | FADE, MIX FX |
| 6 **LFO** | voir § 7 | | |
| 7 **FILT** | CUT | RES | TYPE (LP24, LP12, HP12) |
| 8 **MAST** | LIMIT, DUCK ON/OFF, DUCK SOURCE, LFO AMOUNT, LOW CUT × 4 | BASS MONO, –, DUCK DEPTH, –, HIGH CUT × 4 | TILT, –, DUCK RELEASE, –, niveaux × 4 (colonnes 5–8 : AUX1, AUX2, AUX3, MAIN) |

- **FILT** : sur le modèle du filtre de SeqFM, un par voie. CUT 20 Hz à 20 kHz ; RES plafonnée à +20 dB à la coupure *(à calibrer à l'écoute)*. Ouvert (CUT à fond en passe-bas, à zéro en passe-haut), le signal est intact et rien n'est calculé. Passer en HP12 avec CUT à fond coupe donc la voie. Placé **après la boucle**, pour balayer un son déjà enregistré ; menu *Filters before the loops* : entre GAIN et le looper, enregistré avec la boucle (réglage gardé dans les presets).
- **EQ** : étagère basse 200 Hz, cloche 1 kHz, étagère haute 4 kHz, −24 à +9 dB, zone neutre au centre *(à calibrer à l'écoute)*. Une bande à 0 dB n'est pas calculée. L'EQ agit aussi sur les départs AUX, PRE et POST. Les bandes modulées par un LFO glissent sans à-coup.
- **MIX** : à gauche, entrée seule ; **au centre, entrée et boucle à plein niveau** ; à droite, boucle seule.
- **MAST** (`LiveDeskMaster.hpp`) : LOW CUT OFF, 20 Hz–1 kHz (MAIN 24 dB/oct, AUX 12) ; HIGH CUT 500 Hz–20 kHz, OFF (12 dB/oct) ; BASS MONO OFF, 40–200 Hz (passe-haut sur la différence des côtés) ; TILT ±6 dB autour de 700 Hz ; LFO AMOUNT multiplie tous les LFO. DUCK : le niveau de la voie source, après son mute et avant son fader (pleine action dès 2,5 V), baisse toutes les autres voies et leurs départs. Ce qui est sur OFF n'est pas calculé. Presets : LIMIT, BASS MONO, TILT et colonnes 5–8 dans ceux de la page (réglages par salle), jamais changés par un preset de console ; DUCK et LFO AMOUNT dans ceux de la console. Anciens fichiers : niveaux repris de la page FX.
- **Pas de 9e fader** : le niveau MASTER est un potard de la page MAST. Réglage de fond, le mixage final se faisant dans le modulaire.

# 6. Boucles

8 boucles indépendantes, 180 s au plus (210 Mo ; si la mémoire manque, réduction automatique, boucle par boucle : 150, 120, 90, 60 s, puis moitiés), stéréo sur les voies 1–4. Stockage 16 bits.

| État | Bouton du bas → | LED |
|---|---|---|
| vide | enregistre | éteinte |
| enregistre (fixe la longueur) | lit | rouge |
| lit | overdub | verte |
| overdub | lit | ambre |
| arrêtée | reprend au début | verte faible |
| en attente de la quantification | annule | clignote |

**Effacement** : tenir 1 s le bouton de boucle du bas, dans n'importe quel mode (il clignote en rouge avant d'effacer) ; ou le bouton du haut en mode LOOP. L'appui agit aussi normalement (ex. overdub), sans conséquence puisque la boucle disparaît. Sur une boucle vide, tenir le bouton enregistre, sans effacer.

**Position de lecture** : une barre par voie se remplit à chaque tour, avec un curseur (elle recule en lecture inverse) ; en enregistrement, elle montre la part de la durée maximale utilisée. La page LOOP affiche aussi la longueur en secondes. Sur le XL, le bouton de la boucle s'éteint brièvement (90 ms) à chaque début de boucle, pour les boucles d'au moins 0,6 s. À la durée maximale, l'enregistrement s'arrête et la lecture commence.

**Différences avec OctoLooper_ST**
- **Overdub séparé du dosage.** Dans OctoLooper, DRY/WET règle à la fois ce qu'on entend et ce qui est enregistré : changer l'écoute change l'overdub. Ici, overdub = entrée + boucle × **FDBK** (100 % : les couches s'ajoutent ; 0 % : remplacement), avec saturation douce. MIX ne règle que l'écoute.
- **Vrai fondu enchaîné au bouclage.** OctoLooper baisse le niveau à zéro aux deux bouts (128 échantillons), ce qui creuse un trou audible dans un drone. Ici, l'enregistrement continue brièvement après l'appui et cette queue est fondue avec le début : **SEAM**, 3 ms à 2 s, plafonné à la moitié de la boucle. Le fondu est calculé une fois, à la fin de la prise : SEAM se règle **avant** d'enregistrer et ne change pas une boucle déjà faite.

**Synchronisation** (menu : *Auto*, *Free*, *Beat*, *Bar* ; défaut *Auto* = *Bar* avec CLOCK, *Free* sans) :
- début, fin d'enregistrement et reprise d'une boucle arrêtée attendent le prochain temps ou la prochaine mesure (4 temps) ; la longueur est un nombre entier de temps. Arrêt, overdub et effacement sont immédiats ;
- **appui un peu en retard** (150 ms au plus) : compté comme à l'heure. Le début manquant est repris dans une courte mémoire de l'entrée, la fin est ramenée sur le temps ;
- arrêt pendant une prise calée : la boucle garde les mesures (ou les temps) entières déjà enregistrées ;
- à vitesse 1×, la boucle est recalée sur l'horloge à chaque tour : petit écart, par une correction de vitesse d'au plus 1 % sur le tour suivant ; grand écart (tempo changé), par un saut avec un fondu de 5 ms. RESET la remet à son début ;
- à une autre vitesse, la boucle court librement ;
- **pas de time-stretch** : si le tempo change nettement, la boucle est coupée ou suivie d'un silence jusqu'à son temps de reprise.

Les boucles ne sont pas enregistrées avec le patch (V1).

# 7. LFO

4 LFO, toujours en mode FREE (jamais relancés par un évènement). Chaque LFO occupe **2 colonnes** de la page 6 :

| | Colonne gauche | Colonne droite |
|---|---|---|
| Rangée 1 | **SPD** | **WAVE** (SIN, TRI, RND, SRND) |
| Rangée 2 | **DST1** | **DEP1** (bipolaire) |
| Rangée 3 | **DST2** | **DEP2** (bipolaire) |

- 4 LFO × 7 réglages = 28, pour 24 potards. **SYNC est donc intégré à SPD** : moitié gauche = divisions de l'horloge (16 mesures à 1/16), moitié droite = vitesse libre (0,01 à 10 Hz) ; l'écran affiche « 1/4 » ou « 0.25Hz ».
- **Destinations** : OFF, puis VOL, PAN, LOW, MID, HIGH, AUX1, AUX2, AUX3, CUT pour chaque voie (72). Fichiers d'avant l'ajout des AUX (version 1, 40 destinations) ou de CUT (version 2, 64) : convertis au chargement. La nouvelle destination n'est appliquée que 300 ms après l'arrêt du potard, pour ne pas moduler celles qu'on traverse ; d'ici là, l'ancienne reste active. Un rappel de preset et SHIFT + potard agissent tout de suite.
- La modulation s'ajoute au réglage sans le déplacer ; plusieurs LFO s'additionnent. À 100 %, elle couvre la moitié de la course du potard de chaque côté. Sur VOL et AUX, elle est proportionnelle au réglage : jamais au-delà du maximum, et un fader ou un départ fermé reste fermé.
- **À l'écran**, un réglage modulé prend la couleur de son LFO (1 cyan, 2 rose, 3 violet, 4 vert-jaune ; blanc si plusieurs LFO le visent) : sa barre bouge avec le LFO, un trait ambre marque le réglage, le chiffre reste celui du réglage. Sur VOL, un trait de cette couleur bouge le long du fader. Rien de tout cela n'est envoyé au XL : ses LED suivent le réglage, pas la modulation.
- **RND** : une nouvelle valeur au hasard par cycle ; **SRND** : glisse d'une valeur à la suivante, un cycle chacune (comme les Seq*). Tirages différents pour chaque LFO et à chaque chargement. L'écran montre les 4 derniers cycles joués, le présent à droite.
- Calcul toutes les 32 trames, gains lissés (environ 10 ms) : un saut de RND ne claque pas.

# 8. Tempo

Une seule horloge pour les boucles, les LFO et HoldFX : CLOCK si branchée (résolution au menu, comme HoldFX), sinon tempo interne par TAP. Horloge arrêtée : le dernier tempo continue. Quand elle repart, sa première impulsion est le temps 1 ; RESET recale le temps 1 à tout moment. Le tempo est enregistré avec le patch.

# 9. Écran

Toile 240 × 140, règles de SeqSampler. Disposition commune à toutes les pages :

```
 1 SEND        BTN:MUTE                  en-tête : page, mode de la rangée du haut ; niveau MASTER
 [8 colonnes de 30 px : VU + position du  zone graphique fixe : on voit toujours les 8 voies
  fader, état et avancement de la boucle,
  M / S]
 AUX1  -6  -inf  0  ...                   3 rangées × 8 cases = les 24 potards
 AUX2  ...
 AUX3  ...
 CH3 AUX1  -6.0 dB            P2 124.0    pied : dernier contrôle touché, message ; preset, tempo
```

La page SEND montre une grande barre par départ, sans chiffre, avec un repère à 0 dB ; le pied affiche la valeur du potard tourné. Même dessin pour les trois bandes de la page EQ et pour PAN (page CHAN), avec une barre qui part du centre.

État des boucles : rond rouge = enregistre, triangle vert = lit, rond jaune = overdub, carré gris = arrêtée (page LOOP : la longueur, dans la même couleur).

Vumètres (voies après le fader, MASTER sous l'en-tête) : −48 à +6 dB autour de 5 V ; vert, ambre au-dessus de 5 V, rouge au-dessus de 7 V (le limiteur travaille). « CLK » devant le tempo : il vient de l'entrée CLOCK. Boucle en attente de son temps : son état clignote, avec le nombre de temps restants avant la mesure. En-tête : 4 carrés pour les temps, le premier en jaune, si les boucles sont calées. Pas de clignotement du bouton du XL sur les temps (refusé).

La zone des voies ne change pas de page en page. Sur la page LFO, elle montre un cadre par LFO, au-dessus de ses deux colonnes de potards, à la couleur du LFO (§ 7 ; sur le XL, les colonnes alternent rouge et vert) : numéro, vitesse en clair (« 1/4 » ou « 0.16Hz »), forme d'onde et position courante. Dessous, une ligne par destination (« TO 1 », « TO 2 ») : « CH4 / PAN » et sa profondeur, en gris si elle est sans effet ; sur la page FX, les 8 effets et leur état. Sur la page FILT, chaque voie montre la courbe de réponse de son filtre (+24 à −36 dB, 20 Hz à 20 kHz), animée et à la couleur du LFO s'il module CUT, grise si le filtre est ouvert ou la voie coupée ; la boucle y est une fine barre. Sur les autres pages, les effets actifs sont écrits dans le pied.

# 10. CPU et mémoire

Le MetaModule répartit les **modules** entre ses deux cœurs, mais un module tourne entièrement sur un seul. LiveDesk doit donc tenir dans un cœur.

Mesures sur PC (48 kHz, % du temps réel ; maquette pour la console, code existant pour HoldFX) :

| Bloc | PC |
|---|---|
| matrice 8 voies → 4 bus stéréo | 0,18 % |
| + 8 boucles (12 canaux) en lecture | 0,18 % |
| + EQ 3 bandes sur les 12 canaux | 0,38 % |
| HoldFX, aucun effet / les 8 effets et FREEZE | 0,06 % / 0,57 % |
| **Total, pire cas** | **≈ 0,95 %** |

Code réel des étapes 1 et 2 (`livedesk_audio_test cpu`, compilé en `-O3 -funsafe-math-optimizations` comme pour Rack, réglages et banc de test compris) :

| Cas | PC |
|---|---|
| console, 24 départs ouverts | 0,71 % |
| + 8 boucles à 1× | 1,0 % |
| + les 24 bandes d'EQ | 1,7 % |
| 8 boucles, les 8 effets et FREEZE | 1,5 % |
| 8 boucles à 1×, les 8 filtres en LP24 | 1,5 % |
| tout à la fois : autre vitesse, overdub partout, 8 filtres, 24 bandes, 9 effets, 4 LFO | 3,1 % |

Repère : SeqFM coûte environ 4 % sur le même genre de mesure et ~70 % sur le MetaModule, soit un rapport d'environ 17. La maquette donnait **15 à 20 %** pour le module complet ; le code réel laisse plutôt attendre **25 à 30 %** en usage normal et **un peu plus de 50 %** au pire (au-dessus du budget), à prendre comme un ordre de grandeur : l'écran n'est pas compté, et les 12 lectures dispersées en mémoire peuvent coûter plus cher sur le MetaModule. Budget de départ : 45 %.

**Mesuré par l'auteur sur le MetaModule (2026-12-27), LiveDesk seul, boucles de 120 s, tous les filtres et tous les LFO : 65 % de CPU au plus, 60 % de RAM.** Accepté, puisque le module est seul dans le patch. Avec des boucles de 180 s, la RAM devrait passer à environ 83 % (290 Mio disponibles ; calcul, à vérifier).

Si le budget est dépassé, dans l'ordre : EQ à 2 bandes sur les voies mono, puis HoldFX laissé en module séparé (second cœur).

Mémoire : boucles 210 Mo + HoldFX 7 Mo, allouée au chargement seulement.

# 11. Presets et sauvegarde

**8 presets** : tous les réglages (176 potards et faders), mutes, LATCH et QUANT, PRE / POST des AUX, calage des boucles, place des filtres. Pas les boucles, ni les solos (éteints au rappel), ni la page et le mode (inchangés).

- Au XL : ▲ ou ▼ tenue + bouton du haut (§ 4). Le geste marche tout de suite ; les LED et l'écran des presets n'apparaissent qu'après 0,6 s, pour ne pas gêner le changement de page. LED et écran avec ▲ : rouge fort = case remplie, rouge faible = vide ; avec ▼ : vert = case remplie, ambre = dernier utilisé, éteint = vide. Relâcher ▲ avant la fin annule le remplacement. Aussi par le menu du module.
- Après un rappel, potards et faders suivent sans saut (rattrapage) ; les faders repassent en contour à l'écran jusqu'à leur premier mouvement.
- Les 8 presets sont **enregistrés avec le patch** : sur le MetaModule, il faut donc enregistrer le patch pour les garder. Menu *Save / Load presets file* : fichier `.livedesk` (carte SD ou USB), pour les échanger entre Rack et MetaModule.

**Presets de page** : 8 par page, les 24 potards de la page seulement (page MAST : § 5). Écran des presets : rangée ALL (console), rangée de la page. Un rappel de console n'y touche pas. Même fichier `.livedesk` (clé `pagePresets` ; un fichier sans elle laisse ceux du patch).

**Voies dans les effets** : mix séparé en deux, une partie qui traverse HoldFX (FREEZE compris) et une partie directe ajoutée juste après, bascule en ~10 ms. Un seul moteur d'effets, donc un seul choix pour tous les effets. Toutes les voies au départ ; enregistré dans le patch et les presets de console.

Avec le patch : tous les réglages, mutes, page et mode courants. Au chargement : solos éteints, effets relâchés, boucles vides.

# 12. Étapes

0. **Prototype XL** (fait) : messages réels du template d'usine (CC et notes à relever), LED par SysEx, le tout sur Rack puis en USB direct sur le MetaModule.
1. **Console et boucles** (codé) : pages SEND, CHAN et LOOP, écran, tests hors Rack. **Mesure CPU sur le MetaModule.** Déjà jouable en concert.
2. **EQ et HoldFX** (codé) : pages EQ et FX. Nouvelle mesure.
3. **LFO** (codé) : page LFO, hasard, changement de destination.
4. Guide FR / EN (écrit : `docs/LiveDesk.md`, `docs/LiveDesk.en.md`), calibrage à l'écoute (à faire).

Fichiers écrits : `LiveDeskParams.hpp` (réglages, lois, textes, table des pages), `LiveDeskXL.hpp` (pilote du contrôleur), `LiveDeskControl.hpp` (gestes, LED), `LiveDesk.cpp`, `LiveDeskLayout.hpp` (généré), `LiveDeskLoop.hpp` (boucle), `LiveDeskFilter.hpp` (filtre), `LiveDeskEq.hpp` (EQ), `LiveDeskLfo.hpp` (LFO), `LiveDeskMix.hpp` (console, horloge, liaison avec HoldFX), `tests/LiveDesk_test.cpp` (gestes), `tests/LiveDeskAudio_test.cpp` (son). Tout sauf `LiveDesk.cpp` est sans dépendance à Rack. HoldFX est réutilisé tel quel, au seuil de son limiteur près (`HoldFxDsp.hpp`, `HoldFxControl.hpp`) ; la couche XL est séparée du reste, pour pouvoir changer de contrôleur.

# 13. Hors V1

Time-stretch, enregistrement des boucles sur carte SD, annulation d'un overdub, RESET SPEED progressif, LFO vers les départs ou les effets, scènes de mixage.

# 14. Décisions

Validé : Launch Control XL première génération ; AUX en PRE par défaut, PRE / POST au menu ; SYNC intégré à SPD ; MASTER sur un potard (page FX, puis page MAST) ; boucles calées à la mesure par défaut avec CLOCK ; overdub séparé du dosage (FDBK et MIX, § 6) ; mode FX (DEVICE) au démarrage ; pages dans l'ordre SEND, LOOP, EQ, CHAN, FX, LFO, FILT.

Reste à décider : nom du module.
