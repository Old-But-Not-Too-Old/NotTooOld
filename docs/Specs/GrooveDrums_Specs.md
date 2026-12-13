# Groove Drums — Spécification (v1, implémentée)

Remplace le module **GridsDrums**. Nouveau slug : `GrooveDrums`.

Séquenceur de patterns de batterie « classiques » (house, tech-house, techno minimale, techno)
pour 4 instruments : **Kick, Snare, Clap, Hats** (couple Closed / Open hi-hat).

---

## 1. Principes

- Un **Style** global charge un jeu cohérent de patterns (un par instrument). Un changement de Style (knob ou CV) prend effet au début de la mesure suivante.
- Pour chaque instrument, un knob **Variant** choisit l'une des 4 variantes du style, de la plus sobre à la plus chargée.
- Un knob **Variation** par instrument ajoute des variations proches du pattern d'origine. Le pattern ne dérive jamais : chaque mesure est recalculée à partir du pattern de base.
- Un knob **Humanize** global ajoute des micro-décalages de timing et de vélocité. Il remplace le swing.
- Les hats forment un seul « instrument » (un pattern = une ligne CH + une ligne OH) avec des paramètres communs, mais **deux couples de sorties** (CH et OH).

## 2. Notation des patterns

Un caractère par pas de double croche. Les pas 0, 4, 8 et 12 sont les temps.

```
pas :  0 1 2 3 | 4 5 6 7 | 8 9 10 11 | 12 13 14 15
       1 e & a | 2 e & a | 3 e &  a  | 4  e  &  a
```

| Car. | Rôle | Joué à Variation = 0 | Sortie Accent |
|---|---|---|---|
| `X` | coup accentué, structurel | oui | oui |
| `x` | coup normal | oui | non |
| `g` | ghost / ornement optionnel | non (seulement si Variation > 0) | non |
| `.` | silence | non | non |

- Un pattern fait 16 pas, ou 32 pour les patterns sur 2 mesures.
- Hats : si CH et OH tombent sur le même pas, **OH l'emporte**. Un CH coupe un OH en cours (choke).

## 3. Variation (par instrument, 0 à 100 %)

Le tirage aléatoire est initialisé une fois par mesure, sur le compteur global de mesures. Il ne dépend donc pas du Shift ni du Len.

| Plage | Comportement |
|---|---|
| 0 % | Pattern exact (`X` et `x` seulement) |
| 1–33 % | Les `g` apparaissent, avec une probabilité croissante. Légère variation des accents. |
| 34–66 % | En plus, des **mutations** prises dans le vocabulaire de l'instrument (voir ci-dessous) : à 66 %, environ 0,85 mutation par mesure en moyenne (0, 1 ou 2). La mesure suivante revient au pattern de base. |
| 67–100 % | En plus, un **fill** en fin de phrase : la dernière mesure de 4 (et de 8 avec plus d'intensité). |

Vocabulaire de mutations :

- **Kick** : anticipation sur le pas 15 ou 14, double kick (pas n+1), suppression d'un `x` hors temps. Le pas 0 n'est jamais supprimé.
- **Snare / Clap** : flam (pas précédant le backbeat), ghost voisin d'un backbeat, roulement de 2 à 4 doubles croches en fin de mesure.
- **Hats** : déplacement d'un OH d'une double croche, ajout d'une paire de CH en doubles croches, suppression d'un CH, accent déplacé.

L'entrée **Fill** (trigger) force un grand fill, quelle que soit la valeur de Variation : à la fin de la mesure en cours si le trigger arrive sur sa première moitié, sinon à la fin de la mesure suivante. Le menu contextuel « New variation seed » tire une autre série de variations (la graine est sauvegardée avec le patch).

## 4. Humanize (global, 0 à 100 %)

- **Timing** : un retard aléatoire par coup, qui vaut au maximum à 100 % :
  - Kick 1,5 ms, Snare 5 ms, Clap 5 ms, Hats 8 ms. Le kick reste serré.
  - Snare et clap ont une légère tendance « en arrière » (retard moyen non nul).
- **Accent** : à fort Humanize, un `X` peut occasionnellement perdre son accent, et un `x` sur un contretemps peut en gagner un (≤ 10 % des coups).
- Retard uniquement (pas d'avance), pour ne jamais anticiper l'horloge.

## 5. Contrôles et connectique

### Global
| Contrôle | Plage | Note |
|---|---|---|
| Tempo | 30–240 BPM | horloge interne si Clock non patché |
| Clock Rate | /4, /2, x1, x2, x3, x4, /6 (24 ppqn) | comme l'actuel |
| Style | 1–5 (cran) | nom affiché dans l'infobulle |
| Humanize | 0–100 % | |
| LED horloge | | |

Entrées : **Clock** (doubles croches à x1 ; une horloge patchée mais arrêtée = silence, pas de repli sur le tempo interne), **Reset** (le pas suivant est le premier de la mesure), **Fill** (trigger), **Style CV** (0–10 V, 2,5 V par style, s'ajoute au knob).

### Par instrument (Kick, Snare, Clap, Hats)
| Contrôle | Plage | Note |
|---|---|---|
| Variant | 1–4 (cran) | nom affiché dans l'infobulle |
| Variation | 0–100 % | |
| Shift | −15…+15 pas | rotation |
| Gate | 5–95 % du pas | |
| Len | Auto, 1–64 pas | Auto = longueur naturelle du pattern (16 ou 32) |
| Entrée Variation CV | ±5 V → ±100 %, s'ajoute au knob | |
| LED d'activité | | Hats : 1 LED CH + 1 LED OH |

Sorties : **Gate** et **Accent** (gate, uniquement sur les coups `X`) par voix → Kick, Snare, Clap, CH, OH = **10 sorties**.

Total : 8 entrées, 10 sorties, 4 + 5×4 = 24 knobs. Largeur estimée : 24 à 28 HP (déterminée par le générateur de panneau).

## 6. Banque de patterns

Les tempos sont indicatifs. Chaque variante est ordonnée de la plus sobre à la plus chargée.

### Style 1 — Deep House (118–124)

| # | Kick | | Snare (rim) | | Clap | |
|---|---|---|---|---|---|---|
| 1 | Four | `X...X...X...X.g.` | Soft back | `....x.......x..g` | Backbeat | `....X.......X...` |
| 2 | Pickup | `X...X..gX...X..x` | Rim synco | `...x..x.g..x..x.` | Flam | `....X.......X..g` |
| 3 | Lazy | `X...X..xX...X.g.` | Ghosted | `..g.x..g.g..x..g` | Late | `....X.......X.x.` |
| 4 | Skip | `X...X...X.x.X...` | Rim 3-3-2 | `x..x..x...x..x..` | Pushed | `....X....g..X.x.` |

| # | Hats | CH | OH |
|---|---|---|---|
| 1 | Open only | `g...g...g...g...` | `..X...X...X...X.` |
| 2 | Eighths | `x...x...x...x...` | `..X...X...X...X.` |
| 3 | Shuffle | `xg.xxg.xxg.xxg.x` | `..X...X...X...X.` |
| 4 | Sparse open | `x.x.x.x.x.x.x..g` | `..............X.` |

### Style 2 — Classic House / Chicago (122–126)

| # | Kick | | Snare | | Clap | |
|---|---|---|---|---|---|---|
| 1 | Four | `X...X...X...X...` | Backbeat | `....X.......X...` | Backbeat | `....X.......X...` |
| 2 | Pickup | `X...X...X...X.gx` | Tail | `....X.......X..x` | Flam | `....X......gX...` |
| 3 | Jack | `X..gX...X..xX...` | Ghost 16 | `....X..g....X.gx` | 3-and | `....X.....x.X...` |
| 4 | Push | `X...X...X.x.X..x` | Chicago | `....X..x.x..X...` | Tail | `....X.......X..x` |

| # | Hats | CH | OH |
|---|---|---|---|
| 1 | 909 16ths | `xx.xxx.xxx.xxx.x` | `..X...X...X...X.` |
| 2 | Closed 8ths | `x.x.x.x.x.x.x.x.` | `..............g.` |
| 3 | Offbeat accent | `xxXxxxXxxxXxxxX.` | `...............g` |
| 4 | Open 8ths | `x...x..gx...x..g` | `..X...X...X...X.` |

### Style 3 — Tech House (124–128)

| # | Kick | | Snare | | Clap | |
|---|---|---|---|---|---|---|
| 1 | Four | `X...X...X...X...` | Backbeat | `....X.......X...` | Backbeat | `....X.......X...` |
| 2 | Ghosted | `X...X..gX...X..g` | Pre-ghost | `...gX..x...gX...` | Long | `....X.......X..g` |
| 3 | Rolling | `X...X...X..xX...` | Ghost roll | `....X.g.g...X.gx` | Synco | `....X..x....X...` |
| 4 | Bounce | `X...X.x.X...X.x.` | Push | `......x.....X.x.` | Triple | `....X.......X.xx` |

| # | Hats | CH | OH |
|---|---|---|---|
| 1 | Rolling 16 | `Xx.xXx.xXx.xXx.x` | `..X...X...X...X.` |
| 2 | Shuffle | `x..xx..xx..xx..x` | `..X...X...X...X.` |
| 3 | Groove | `xx.gxx.gxx.gxx.g` | `..X...X...X...X.` |
| 4 | Sizzle | `x.x.x...x.x.x...` | `......X.......X.` |

### Style 4 — Minimal Techno (124–130)

| # | Kick | | Snare (rim) | | Clap | |
|---|---|---|---|---|---|---|
| 1 | Four | `X...X...X...X...` | Rim offbeat | `......x.......x.` | Backbeat soft | `....x.......x...` |
| 2 | Ghosted | `X...X..gX...X..g` | Rim 3-3-2 | `..x..x..g...x...` | Beat 4 | `............X...` |
| 3 | Drop 14 | `X...X...X...X.x.` | Tick | `...x...x...x...x` | Offset | `....X......g..x.` |
| 4 | Syncopé | `X..g..x.X...X.g.` | Backbeat | `....x.......x...` | Sparse 32 | `............X...` `....X.......X...` |

| # | Hats | CH | OH |
|---|---|---|---|
| 1 | Offbeat tick | `..X...X...X...X.` | `...............g` |
| 2 | 16ths soft | `xgxgxgxgxgxgxgxg` | `................` |
| 3 | Open off | `x...x...x...x...` | `..x...x...x...x.` |
| 4 | Polymètre 3 | `x..x..x..x..x..x` | `..........x.....` |

### Style 5 — Techno (128–135)

| # | Kick | | Snare | | Clap | |
|---|---|---|---|---|---|---|
| 1 | Four | `X...X...X...X...` | Backbeat | `....X.......X...` | Backbeat | `....X.......X...` |
| 2 | Rumble | `X..gX..gX..gX..g` | Ghost | `....X..g....X.g.` | Flam | `....X.......X..g` |
| 3 | Drive | `X...X...X...X.x.` | Roll 32 | `....X.......X...` `....X.......X.xx` | Synco | `....X..x....X..x` |
| 4 | Pound | `X...X..xX...X..x` | Offbeat | `..x...x...x...x.` | Every beat | `....X...g...X...` |

| # | Hats | CH | OH |
|---|---|---|---|
| 1 | Offbeat open | `................` | `..X...X...X...X.` |
| 2 | 16th drive | `xxXxxxXxxxXxxxXx` | `................` |
| 3 | 16th + open | `xx.xxx.xxx.xxx.x` | `..X...X...X...X.` |
| 4 | Ride-ish | `x.xgx.xgx.xgx.g.` | `..............X.` |

## 7. Implémentation

- `src/GrooveBanks.hpp` : les patterns sous forme de chaînes (lisibles, identiques à ce document), convertis en masques au démarrage.
- `src/GrooveEngine.hpp` : horloge, séquence, Variation, Humanize, Fill. Sans dépendance à Rack, aucune allocation, testable hors Rack.
- `src/GrooveDrums.cpp` : module et widget Rack.
- `src/GrooveDrumsLayout.hpp` et `res/GrooveDrums.svg/.png` : générés par `tools/GrooveDrums/make_panel.py` (Inkscape requis).
- L'ancien GridsDrums est archivé dans `tools/GridsDrums/old/` (non compilé).
- Tests hors Rack : `tests/GrooveEngine_test.cpp`.
