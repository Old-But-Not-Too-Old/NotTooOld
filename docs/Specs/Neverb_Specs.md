# Neverb — Spécifications (v0.2)

> Écrites le 2027-01-02. Les valeurs marquées (écoute) sont des points de départ, à régler sur le prototype WAV.
>
> v0.2 (2027-01-02), après la première écoute : nom Neverb (HaloVerb est pris par Metric Halo) ; anneau repris contre le son métallique et la boucle audible de FREEZE.

# 1. Contexte

Réverbe stéréo **classique, simple et musicale**, pour tous les usages : séquences rythmiques, percussions, nappes et drones. Un filtre d'entrée choisit la plage de fréquences qui réverbère, huit scènes se rappellent en jeu, et l'écran montre la réverbe. VCV Rack 2 et 4ms MetaModule, même code source.

- Slug **`Neverb`**, statut `dev` au départ, catégorie `effects`, tags `Effect`, `Reverb`.
- Description : *« Classic stereo reverb, from small rooms to endless halls: input filters, freeze, synced pre-delay, reverb display, eight scenes »*.
- **Moteur neuf** : aucun code repris d'AULA / AULA Live (FDN et plaque Dattorro), de Brever ni d'ErbeFDN (FDN).

**Hors sujet** : shimmer, reverse, drive, ducking, sélecteur de types d'espace.

# 2. Signal

```
IN ─┬─► LOW CUT ─► HIGH CUT ─► PRE-DELAY ─► diffusion ─┬─► premières réflexions ─► EARLY ─┐
    │                                                  └─► anneau (queue) ───────► LATE ──┴─► WIDTH ─► MIX ─► OUT
    └──────────────────────────────── son direct ─────────────────────────────────────────────────────► MIX
```

- Le filtre ne touche que le son envoyé à la réverbe : le son direct reste intact.
- IN R non branchée : reprend IN L.

**L'anneau** : quatre segments en boucle. Chacun contient un passe-tout double (un passe-tout dans un autre), un passe-tout simple, et un retard modulé. Deux rotations mélangent les segments entre eux, pour qu'aucune boucle simple ne s'entende tourner. L'entrée gauche arrive au segment 1, la droite au segment 3. Chaque sortie est la somme de quatre lectures, à des endroits différents pour la gauche et la droite.

- **Perte par retard** : passe-tout et mélanges sont des rotations, sans perte. Chaque retard, y compris dans les passe-tout, perd ensuite ce que demande sa propre longueur. Toutes les résonances s'éteignent donc ensemble ; dans la v0.1, celles qui duraient plus longtemps donnaient un son métallique.
- **Mouvement** : les angles des passe-tout dérivent lentement (MOD, et toujours sous FREEZE). Une rotation garde l'énergie même quand son angle bouge : la queue gelée évolue sans perdre de niveau.

# 3. Réglages

Douze potards (une page du MetaModule), un bouton FREEZE et huit boutons de scène.

| Groupe | Réglage | Plage | Défaut | Rôle |
|---|---|---|---|---|
| INPUT | **LOW CUT** | 20 Hz à 2 kHz | 120 Hz | passe-haut 12 dB/oct ; au minimum, neutre |
| INPUT | **HIGH CUT** | 300 Hz à 18 kHz | 12 kHz | passe-bas 12 dB/oct ; au maximum, hors circuit |
| SPACE | **PRE-DELAY** | 0 à 500 ms, ou divisions (§ 4) | 15 ms | écart entre le son direct et la réverbe |
| SPACE | **SIZE** | 0 à 100 % | 50 % | de la petite pièce à la cathédrale |
| SPACE | **DECAY** | 0,2 à 20 s | 2 s | durée de la queue (−60 dB) dans le médium |
| SPACE | **DIFFUSION** | 0 à 100 % | 75 % | d'échos distincts à une queue lisse |
| TONE | **DAMP** | 0 à 100 % | 40 % | les aigus s'éteignent plus vite (jusqu'à 10 fois) |
| TONE | **BASS** | ×0,5 à ×2 | ×1 | durée des graves, par rapport à DECAY |
| MOTION | **MOD** | 0 à 100 % | 25 % | ondulation de la queue, profondeur et vitesse liées (écoute) |
| OUT | **EARLY / LATE** | 0 à 100 % | 65 % | premières réflexions ↔ queue, à puissance constante |
| OUT | **WIDTH** | 0 à 200 % | 100 % | largeur de la réverbe seule |
| OUT | **MIX** | 0 à 100 % | 30 % | 100 % pour un envoi (send) |

- **DECAY est tenu quel que soit SIZE** : le gain de boucle est calculé d'après la longueur de chaque retard. Exception : sous 1,1 s environ, un DECAY court limite aussi l'espace réel, car une cathédrale de 0,2 s ne laisserait rien à entendre.
- **Niveau** : l'entrée de l'anneau est compensée selon DECAY, pour qu'une longue queue ne déborde pas. La compensation est à l'entrée : la queue en cours ne change pas de niveau.
- **SIZE et PRE-DELAY** : fondu de 60 ms entre les anciennes et les nouvelles longueurs, sans glissement de hauteur ni clic.

## FREEZE

Bouton et entrée gate (l'un ou l'autre). L'entrée de l'anneau se ferme, la queue est tenue sans perte. La queue continue d'évoluer lentement. SIZE, DIFFUSION, DECAY, DAMP, BASS et MOD attendent le dégel ; WIDTH, EARLY / LATE et MIX restent actifs. Le son direct et les premières réflexions passent toujours, pour jouer par-dessus. FREEZE ne fait pas partie des scènes.

## SCENES

Mêmes règles que Twin Echo :

- **Contenu** : tous les réglages sauf MIX, commun aux huit. Les potards sont la scène jouée, tout mouvement y est enregistré.
- **Boutons** : appui court = rappel ; appui long (0,6 s) = copie des réglages actuels, sans changer de scène.
- **Entrée SCENE** : 1 V = scène 1 … 8 V = scène 8 (`seqclock::patternOf`), compatible avec la sortie PATTERN de Tape 8.
- La queue en cours continue et prend les réglages de la nouvelle scène, sans clic.
- **Module neuf** : joue la scène 1. Le double-clic sur un potard rappelle le défaut du tableau, pas celui de la scène.
- **Départ** : Hall, Small Room, Drum Room, Chamber, Plate, Cathedral, Dark Drone, Air (aigus seuls).

# 4. PRE-DELAY et horloge

**CLOCK branchée** : 0 · 1/64 · 1/32T · 1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8. Un temps de plus de 500 ms est divisé par 2 jusqu'à tenir. Résolution au menu (1/16 par défaut, 1/8, 1/4, 24 PPQN), mêmes règles que Twin Echo. Horloge arrêtée : le dernier tempo continue.

**CLOCK non branchée** : millisecondes, loi progressive, fine au début de la course.

# 5. Écran

Toile de 240 × 138, règles d'écran de `CLAUDE.md`. Maquette : `tools/Neverb/maquette.html` (hors Git).

- **En-tête** : scène, DECAY (ou FREEZE), tempo avec CLOCK, sinon durée affichée. **Pied** : plage du filtre, PRE-DELAY, SIZE ; le réglage touché les remplace un instant.
- **Temps** de gauche à droite, en racine carrée : le début est élargi, PRE-DELAY et les réflexions restent lisibles avec une longue queue. Durée affichée par paliers, de 0,5 à 32 s.
- **Fréquences** de bas en haut : 16 bandes, de l'orange (graves) au bleu (aigus).
- Barre blanche : son direct. Traits : premières réflexions. Queue : une bande par zone de fréquences, qui s'amincit en s'éteignant ; DIFFUSION basse la découpe au début.
- Durée et niveau de chaque bande viennent des formules du moteur (DECAY, DAMP, BASS, LOW CUT, HIGH CUT).
- Une attaque allume la queue de gauche à droite ; un son tenu l'allume en entier. FREEZE : les bandes ne s'amincissent plus et virent au bleu glacé ; MOD les fait onduler.
- Calcul refait seulement quand un réglage change, hors du fil audio. Coût du dessin sur le MetaModule à mesurer ; première économie : 8 bandes. Les colonnes de même couleur sont dessinées d'un seul tracé.
- FREEZE : la clarté des bandes suit le niveau de la queue tenue (sombres si rien ne sonnait).

# 6. Entrées et sorties

| Entrée | Rôle |
|---|---|
| IN L, IN R | audio |
| CLOCK | § 4 |
| SCENE | § 3 |
| FREEZE | gate |
| DECAY CV, SIZE CV, LOW CUT CV, HIGH CUT CV, MIX CV | ±5 V = toute la plage, ajoutés au potard |

Sorties : OUT L, OUT R, arrondies au-dessus de 10 V. Bypass : entrée vers sortie. Menu : résolution de CLOCK, vider la réverbe.

# 7. Façade

22 HP, comme Twin Echo. Écran, boutons des scènes, puis deux rangées : **INPUT** (LOW CUT, HIGH CUT), **SPACE** (PRE-DELAY, SIZE, DECAY, DIFFUSION) et le bouton FREEZE ; **TONE** (DAMP, BASS), **MOTION** (MOD), **OUT** (EARLY / LATE, WIDTH, MIX). Douze prises en bas.

# 8. Contraintes

- **CPU MetaModule** : objectif de 20 %, à mesurer sur le matériel. Première économie possible : l'anneau à demi-fréquence.
- **Mémoire** : moins de 1 Mo à 48 kHz, allouée au constructeur ou au changement de fréquence, jamais dans `process()`.
- **Fichiers** : `src/NeverbDsp.hpp`, sans dépendance à Rack ; puis `src/Neverb.cpp`, façade et `Layout.hpp` générés par `tools/Neverb/make_panel.py`.

**Tests** (`tests/Neverb_test.cpp`) : durée mesurée contre DECAY, DAMP et BASS ; filtre d'entrée et son direct intact ; équilibre gauche / droite, WIDTH ; densité de la queue ; absence de résonances (`ring`) ; FREEZE sans perte ; changements sans clic ; réglages extrêmes ; `cpu` et `render`.

# 9. Étapes

1. Prototype d'écoute : moteur, tests et 20 WAV faits le 2027-01-02 (`tools/Neverb/wav/`, hors Git) ; son validé (v0.2).
2. Maquette de la façade et de l'écran : faite et validée le 2027-01-02.
3. Module, scènes et tests : faits le 2027-01-02 (`src/Neverb.cpp`, `src/NeverbView.hpp`) ; validés dans Rack.
4. MetaModule : écran vu dans le simulateur ; CPU à mesurer sur le matériel.
5. Presets d'usine (16, `tools/Neverb/make_presets.py`), guides FR et EN : faits le 2027-01-02.
