# Twin Echo — Spécifications (v1.1 : 8 scènes, 22 HP)

> Écrites le 2027-01-01. Les valeurs marquées (écoute) sont des points de départ, à régler sur le prototype WAV.

# 1. Contexte

Écho à bande stéréo pour **séquences rythmiques** : deux lignes, L et R, trois têtes de lecture, une boucle avec drive et filtre, et un écran qui montre les échos. VCV Rack 2 et 4ms MetaModule, même code source.

- Slug **`TwinEcho`**, nom **Twin Echo**, statut `dev` au départ, catégorie `effects`.
- Description : *« Stereo tape echo for rhythmic parts: two linked or free delay times, three heads, ping-pong cross, drive and filters in the loop, echo display »*. Tags : `Effect`, `Delay`, `Distortion`.
- Inspirations : écho à bande à trois têtes des années 70 et ses versions logicielles stéréo, affichage des échos des delays logiciels modernes. Le guide le dira franchement (réalisation indépendante) ; aucune marque sur la façade.

**Hors sujet** : réverbe (AULA Live existe), mode M/S, LFO intégré, bruit de bande, EQ d'entrée, shuffle, patterns.

# 2. Signal

```
IN ─► répartition ─► (+) ─► DRIVE ─► bande L / bande R ─► têtes 1·2·3 ─► LOW CUT ─► HIGH CUT ─┬─► OFFSET ─► WIDTH ─► MIX ─► OUT
        (CROSS)       ▲                                                                       │
                      └──────────── FEEDBACK ◄── croisement L ⇄ R (CROSS) ◄───────────────────┘
```

- OFFSET et WIDTH sont **hors de la boucle** : ils ne s'accumulent pas d'un écho à l'autre et ne dérèglent pas le rythme.
- Le son direct ne passe par rien d'autre que MIX.
- IN R non branchée : reprend IN L.

# 3. Réglages

12 potards, 4 boutons et 8 boutons de scène.

| Réglage | Plage | Défaut | Rôle |
|---|---|---|---|
| **TIME L** | 20 ms à 2 s, ou divisions (§ 4) | 1/8D | temps de la ligne L |
| **TIME R** | idem | 1/8D | temps de la ligne R, quand LINK est éteint |
| **LINK** (bouton) | — | allumé | R suit L |
| **RATIO** | 1:2, 2:3, 3:4, 1:1, 4:3, 3:2, 2:1 | 1:1 | quand LINK est allumé : temps de R = TIME L × RATIO |
| **HEADS 1, 2, 3** (boutons) | — | 1 | échos à 1×, 2× et 3× le temps de la ligne |
| **OFFSET** | −30 à +30 ms | 0 | à gauche, retarde L ; à droite, retarde R |
| **CROSS** | 0 à 100 % | 0 | d'échos indépendants à un vrai ping-pong |
| **WIDTH** (Stereo Width) | 0 à 200 % | 100 % | largeur des échos : mono, normale, élargie |
| **FEEDBACK** | 0 à 110 % | 40 % | au-dessus de 100 %, auto-oscillation |
| **DRIVE** | 0 à 100 % | 20 % | saturation de bande, dans la boucle |
| **LOW CUT** | 20 Hz à 1 kHz | 80 Hz | passe-haut, dans la boucle |
| **HIGH CUT** | 500 Hz à 18 kHz | 6 kHz | passe-bas, dans la boucle |
| **FLUTTER** | 0 à 100 % | 10 % | instabilité de la bande |
| **MIX** | 0 à 100 % | 35 % | 100 % pour un envoi (send) |

Douze potards, autant que sur le MetaModule : tout le son tient sur une page de réglages.

## LINK et RATIO

- **LINK éteint** : TIME L et TIME R sont indépendants, RATIO est sans effet.
- **LINK allumé** : TIME R est sans effet, RATIO choisit le rapport. À 1:1, les deux lignes ont le même temps.
- L'écran affiche toujours les deux temps réellement joués, et grise le réglage sans effet.
- Aucun potard n'est déplacé par le module : chacun garde sa valeur et la retrouve quand on change LINK.

Rapports utiles sur une division droite : 3:2 donne la pointée, 2:3 le triolet, 3:4 la pointée de la division inférieure (1/4 → 1/8D).

## HEADS

- Les combinaisons sont libres ; éteindre la dernière tête allumée est refusé.
- Toutes les têtes allumées alimentent la boucle. Le retour est divisé par leur nombre : FEEDBACK garde le même seuil d'auto-oscillation. Le niveau de sortie est divisé par la racine de ce nombre (écoute).
- Allumer ou éteindre une tête : fondu de 5 ms.
- Rapports exacts 1, 2 et 3, pour rester dans le rythme, et non l'espacement approximatif d'une vraie machine.

## CROSS

`c` de 0 à 1 :

- entrée : `inL = L + c·(R − L)/2` ; `inR = (1 − c)·R` ;
- retour : `retL = (1 − c)·fbL + c·fbR` ; `retR = (1 − c)·fbR + c·fbL`.

À 0, deux échos indépendants. À 1, l'entrée en mono part à gauche, puis les échos alternent : gauche après TIME L, droite après TIME L + TIME R. Avec deux temps différents, le ping-pong devient boiteux, ce qui est voulu ; avec LINK à 1:1, il est parfaitement régulier.

## WIDTH

Sur les échos seulement : `M = (L + R)/2`, `S = (L − R)/2 × WIDTH`. Le mono (M) n'est jamais modifié.
Si les deux lignes sont identiques (entrée mono, mêmes temps, CROSS et OFFSET à 0), il n'y a pas de côté à élargir : WIDTH est sans effet. Le guide le précisera.

## SCENES (v1.1)

Huit mémoires nommées SCENE, et non PRESET, pour ne pas les confondre avec le menu Preset de Rack.

- **Contenu** : tous les réglages sauf MIX, commun aux huit. Les potards sont la scène jouée : tout mouvement y est enregistré aussitôt, et ils se replacent au rappel.
- **Boutons** : appui court = rappel immédiat (au relâchement) ; appui long (0,6 s) = copie des réglages actuels, sans changer de scène.
- **Entrée SCENE** : 1 V = scène 1 … 8 V = scène 8 (`seqclock::patternOf`), compatible avec la sortie PATTERN de Tape 8. Une nouvelle valeur agit tout de suite ; entre deux, les scènes sont libres.
- Les échos en cours continuent ; les temps changent selon Tape / Clean.
- **Départ** : 8 des presets d'usine, `src/TwinEchoFactory.hpp` généré par `tools/TwinEcho/make_presets.py`. Un preset d'usine se charge dans la scène jouée.
- **Patch v1.0** : son réglage devient la scène 1, FLUTTER converti.

# 4. Temps et synchronisation

**CLOCK branchée** : TIME L et TIME R choisissent une division, rangées par durée sur un seul potard à crans.

| Droites | Pointées (D) | Triolets (T) |
|---|---|---|
| 1/32, 1/16, 1/8, 1/4, 1/2, 1/1 | 1/16D, 1/8D, 1/4D, 1/2D | 1/16T, 1/8T, 1/4T, 1/2T |

Ordre : 1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8 · 1/4T · 1/8D · 1/4 · 1/2T · 1/4D · 1/2 · 1/2D · 1/1.

- Front montant, seuil 1 V. Résolution au menu, comme HoldFX et Rumble : 1/16 (défaut), 1/8, 1/4, 24 PPQN. Horloge arrêtée : le dernier tempo continue.
- Un écart de moins de 0,3 % (gigue) est ignoré.
- Temps trop long pour la mémoire (4 s par ligne avant les têtes) : il est divisé par 2 jusqu'à tenir, pour rester dans le rythme. L'écran affiche le temps réel.

**CLOCK non branchée** : temps libre en millisecondes, loi exponentielle. Le même potard sert aux deux ; l'info-bulle et l'écran donnent la bonne unité.

**Changement de temps** (menu) :
- **Tape** (défaut) : la bande accélère ou ralentit, la hauteur glisse, en 500 ms environ (choisi à l'écoute, préféré à 150 ms) ;
- **Clean** : fondu de 30 ms, sans glissement, pour changer de division au milieu d'une séquence.

# 5. Son de la boucle

- **DRIVE** : saturation douce, dissymétrie légère, gain compensé hors de la boucle pour que le niveau ne monte pas avec le potard. Pente jamais supérieure à 1 : sous 100 % de FEEDBACK, les échos s'éteignent toujours. Comme elle est dans la boucle, chaque répétition est plus marquée. À 0, elle reste transparente au niveau nominal (5 V) et ne fait que borner la boucle.
- **LOW CUT, HIGH CUT** : 12 dB/octave, sans résonance (écoute : 6 ou 12 dB).
- **FLUTTER** : pleurage lent et scintillement rapide, communs aux deux lignes avec une petite différence entre elles ; profondeur constante en variation de hauteur, quel que soit TIME. À 100 % : 2,4 % et 1 %, soit un peu plus d'un quart de ton (quatre fois plus que la v1.0, à peine audible) ; loi en puissance 1,5.
- Bloqueur de tension continue dans la boucle.
- Lecture interpolée (Hermite) ; retards lissés par échantillon.

**Son propre** : avec DRIVE et FLUTTER à 0, LOW CUT au minimum et HIGH CUT au maximum (filtre hors circuit), chaque répétition est une copie fidèle de la précédente. Les temps sont arrondis à l'échantillon pour éviter la perte d'aigus de l'interpolation. Mesuré sur le prototype : moins de 0,1 dB d'écart de 100 Hz à 15 kHz entre le 1er et le 8e écho.

# 6. Écran

Toile de 240 × 104, règles d'écran de `CLAUDE.md` (`SeqSamplerDisplay`).

```
 L 1/8D            LINK 3:4           R 1/8      120 BPM
 ─────────────────────────────────────────────────────
 L  █       ▆       ▅       ▃       ▂       ▁
    |       ·       |       ·       |       ·       |
 R  █    ▆    ▅    ▄    ▃    ▂    ▁
 ─────────────────────────────────────────────────────
 FDBK 40%      CROSS 0%      80Hz - 6.0kHz
```

- L en haut, R en bas, deux couleurs. Position = instant de l'écho, hauteur = niveau, teinte plus sombre à mesure que HIGH CUT agit ; LOW CUT vide la barre par le pied, le long de l'axe. Les deux s'accumulent à chaque passage, comme dans le son.
- Les barres viennent d'un calcul de la vraie structure (têtes, FEEDBACK, CROSS, temps) pour une impulsion : ce qu'on voit est ce qu'on entend. Calcul refait seulement quand un réglage change, hors du fil audio, échos sous −40 dB ignorés.
- Une barre s'allume quand une attaque reçue à l'entrée arrive à cet écho ; un son tenu ne l'éclaire que très peu.
- Grille en temps avec CLOCK, en millisecondes sans. Fenêtre de 1, 2 ou 4 mesures selon le temps le plus long ; elle ne défile pas.
- Aperçu sans module : ping-pong 1/8D et 1/8 sur deux têtes.

# 7. Entrées et sorties

| Entrée | Rôle |
|---|---|
| IN L, IN R | audio |
| CLOCK | § 4 |
| SCENE | § 3, SCENES |
| TIME CV | ±5 V, agit sur les deux lignes : par divisions avec CLOCK, en continu sans |
| FEEDBACK CV, CROSS CV, HIGH CUT CV, MIX CV | ±5 V = toute la plage, ajoutés au potard |

Sorties : OUT L, OUT R. Pas d'atténuateurs (écoute et essais : à revoir si le CV est trop fort).

Sorties droites jusqu'à 10 V, puis arrondies vers 12 V. Bypass : entrée vers sortie. Menu : résolution de CLOCK, Tape / Clean, vider la bande.

# 8. Façade

22 HP (20 en v1.0). Écran en haut, boutons des scènes dessous, puis les réglages par groupes : **TIME** (L, LINK, RATIO, R), **HEADS**, **STEREO** (OFFSET, CROSS, WIDTH), **LOOP** (FEEDBACK, DRIVE, LOW CUT, HIGH CUT), **OUT** (FLUTTER, MIX) ; prises en bas. Générée par `tools/TwinEcho/make_panel.py` avec `src/TwinEchoLayout.hpp`. Boutons lumineux RVB (le MetaModule affiche mal ceux à deux couleurs).

# 9. Contraintes

- **Mémoire** : 12 s par ligne (4 s × 3 têtes), 2 lignes en `float` : 4,6 Mo à 48 kHz, le double à 96 kHz. Allouée au constructeur ou au changement de fréquence, jamais dans `process()`.
- **CPU MetaModule** : objectif de 10 % avec trois têtes, à mesurer sur le matériel. Première économie possible : interpolation linéaire pour les têtes 2 et 3.
- **Fichiers** : `src/TwinEchoDsp.hpp` (son) et `src/TwinEchoTime.hpp` (divisions, LINK, horloge, calcul des échos affichés), sans dépendance à Rack ; `src/TwinEcho.cpp`. Namespace `twinecho` (`twin` est déjà pris par `src/dsp/Echo.hpp`).

**Tests** (`tests/TwinEcho_test.cpp`) :
- instant de chaque écho à l'échantillon près : toutes les divisions, les 7 têtes possibles, tous les RATIO, LINK allumé et éteint ;
- CROSS à 100 % : alternance stricte gauche / droite, IN R non branchée comprise ;
- échos affichés identiques aux échos mesurés ;
- FEEDBACK à 110 % pendant 60 s de son : sortie bornée, pas de NaN ni de tension continue ;
- seuil d'auto-oscillation identique pour toutes les têtes ;
- WIDTH à 0 = mono, à 100 % = signal inchangé ; OFFSET sans effet sur le rythme de la boucle ;
- pas de clic en changeant de temps (Tape et Clean), de tête ou de LINK ;
- horloge avec gigue, arrêtée, puis repartie à un autre tempo ;
- mode `render` pour l'écoute, et `cpu` seul ;
- le module lui-même, sans ouvrir Rack (`tests/TwinEchoModule_test.cpp`, lié à libRack) : scènes, entrée SCENE, patch v1.0 et v1.1, horloge.

# 10. Étapes

1. Prototype d'écoute (fait et validé à l'écoute le 2027-01-01 : DRIVE gardé jusqu'à 100 %, aucun son rejeté ; WAV dans `tools/TwinEcho/wav/`, hors Git) : moteur et WAV sur des séquences (basse, accords courts, percussions). On y règle DRIVE, les filtres, CROSS, FLUTTER et le glissement.
2. Maquette de la façade et de l'écran : validée le 2027-01-01 (`tools/TwinEcho/maquette.html`, hors Git).
3. Module et tests : codés le 2027-01-01, vus en marche dans le simulateur MetaModule ; essai dans Rack validé le même jour. v1.1 (scènes, 22 HP) codée et validée dans Rack le 2027-01-01.
4. MetaModule : CPU et écran.
5. Presets d'usine (14, `tools/TwinEcho/make_presets.py`, hors Git) et guides FR et EN : faits le 2027-01-01.
