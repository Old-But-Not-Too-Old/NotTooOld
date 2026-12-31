# SeqTwine — Spécifications (v0.3 : DIR, 1ST, chaînes, arpégiateur, communs avec SeqFM ; conforme au code)

# Contexte

Groovebox 8 pistes sur les moteurs de **Twine** : une voix Twine par piste (moteurs classiques Plaits / Palette ou patchs FM 6 opérateurs des banques DX7), suivie du drive, du filtre et de l'enveloppe d'amplitude de SeqFM. Séquenceur, verrous, contrôleurs, écran et pool **repris de SeqFM** (`SeqFM_Specs.md`, lui-même repris de SeqSampler). Pas de samples : le pool contient **128 sons** (réglages de voix nommés), qu'on charge sur une piste ou qu'on verrouille sur un pas (*sound lock*).

Comme SeqFM, le module est taillé pour le matériel de l'auteur (Launchpad Mini MK1 + LaunchControl mk1 via H4MIDI) : il **reste en `dev`**, jamais publié.

Ce document ne décrit que ce qui diffère de SeqFM ; tout le reste (contrôleurs, séquenceur avec ses ajouts — ACCU, pads + 1, A-H + 1 / + 2, flèche bas + potard, DIR, condition 1ST, chaînes de patterns, arpégiateur et page ARP, copie de pas, réinitialisation / hasard d'une page : `SeqFM_Specs.md` § 2 bis —, verrous, gestes de grille, modes 1 à 8 du Launchpad, mode REC, règles d'écran) est identique.

**Fichiers**

| Fichier | Rôle |
|---|---|
| `src/SeqTwine.cpp` | module, thread MIDI, rendu par blocs à 48 kHz et rééchantillonnage, pool (JSON, fichiers `.stwpool`), écran, menu |
| `src/SeqTwineParams.hpp` | identifiants, plages, formats, pages des potards, lois (temps, coupure), correspondance SND → son de la banque |
| `src/SeqTwineSeq.hpp` | séquenceur (copie de `SeqFMSeq.hpp`, + réglage global POLY) |
| `src/SeqTwineControl.hpp` | couche contrôleur (copie de `SeqFMControl.hpp`) |
| `src/SeqTwinePool.hpp` | `Sound` (nom + 58 valeurs), `SoundPool` (128 cases) |
| `src/SeqTwineVoice.hpp` | voix : `twine::PaletteVoice` + drive, filtre, enveloppes, résolution des valeurs (verrous, LFO, vélocité) |
| `src/SeqTwineLfo.hpp` | 4 LFO par piste (copie de `SeqFMLfo.hpp`) |
| `src/SeqTwineFactory.hpp` | sons d'usine (écrits à la main, valeurs en index) |
| `src/SeqTwineLayout.hpp`, `res/SeqTwine.svg/.png` | **générés** par `tools/SeqTwine/make_panel.py` (façade de SeqFM, autre titre) |
| `tests/SeqTwine_test.cpp`, `tests/SeqTwine_test.sh` | tests hors Rack (le script compile une fois le DSP de Twine) |

`twine/src/PaletteVoice` gagne une méthode `jump()` : le prochain rendu applique le son demandé sans le fondu de changement de son (note qui part du silence). Twine lui-même n'est pas modifié.

# 1. Voix

- Une voix par piste (8 voix, monophoniques). Chaîne à **48 kHz** (fréquence des moteurs de Twine), par blocs de 12 échantillons :
  `Twine ─► mix OUT/AUX ─► DC ─► DRIVE ─► FILTRE ─► AMPLI ─► VOL, PAN, MIX`.
  À une autre fréquence de Rack, un seul convertisseur rééchantillonne le mix et les sorties de piste (10 canaux) ; à 48 kHz (MetaModule), copie directe.
- **Twine** : LPG interne neutralisé (LEVEL branché à 1, COLOUR à 1 : transparent), atténuateurs CV à 0 (pas d'enveloppe interne sur FM, TIMBRE, MORPH). Le **TRIG** de Twine suit le gate de la note : les moteurs percussifs (kick, snare, cordes, modal…) sont frappés au début de la note, les patchs FM 6-op tiennent leurs enveloppes DX7 tant que le gate est haut. Retrig : un bloc bas puis haut (nouveau front).
- **Accord** : les moteurs de Plaits sont accordés pour les 47 872 Hz du module d'origine ; à 48 kHz ils jouent 4,61 cents trop haut. La voix retire cet écart (tous les moteurs le portent de la même façon). Twine, lui, garde l'écart.
- **Drive, filtre, enveloppes** : mêmes lois que SeqFM / FM-LAB (drive asymétrique antialiasé et compensé, deux SVF LP24 / LP12 / HP12, enveloppe de filtre à la cadence des blocs, enveloppe d'amplitude à chaque échantillon, deux pôles anti-déclic). Coefficients lus dans des tables.
- **Polyphonie** : réglage **POLY** (page SETUP et menu), 1 à 8 voix sonnant en même temps ; défaut 8 sur Rack, **6 sur le MetaModule**. Vol de la voix la plus faible comme SeqFM (fondu de 2 ms).
- **Silence** : quand l'enveloppe d'amplitude est finie et 512 échantillons écoulés, la voix ne calcule plus rien (ni Twine, ni contrôle).
- **Changement de son** : note qui part du silence → son appliqué tout de suite (`jump()`) ; pendant qu'une voix sonne (verrou de son, LFO sur SND, potard) → fondu de Twine (2,5 ms).
- **Déclenchement, SLID, GLID** : comme SeqFM. **Vélocité** : niveau seulement (100 = gain 1).

# 2. Paramètres (58 verrouillables par piste)

| Pad | Page | Potards 1–8 | Potards 9–16 |
|---|---|---|---|
| 1 | **TRIG** | NOTE VEL LEN PROB COND RTRG MICR MUTA (valeurs de pas) | SPD SWNG FRST LAST TRSP **SLID** **ACCU** **DIR** |
| 2 | **TWIN** | MODE (CLAS / FM) BANK (1–12) SND (son de la banque) OCT (±2) FREQ (±12 demi-tons) HARM TIMB MORP | FINE (±50 cents) AUX (mix OUT → AUX) — — **POOL** |
| 3 | — (pas de page, pad éteint, message « PAD 3: NO PAGE ») | — | — |
| 4 | **FLTR** | CUT RES TYPE (LP24 / LP12 / HP12) FENV (±) FATK FDEC KTRK DRIV | — |
| 5 | **AMP** | ATK DEC SUS REL (127 = INF) PAN VOL GLID | — |
| 6 | **LFO12** | LFO 1 : SPD WAVE DEST DEPT MODE FADE PHAS SYNC | LFO 2 : idem |
| 6 (2ᵉ appui) | **LFO34** | LFO 3 : idem | LFO 4 : idem |
| 7 | **MIX** | MIX des pistes 1–8 | PAN des pistes 1–8 |
| 8 | **SETUP** | BPM MAIN CLK SCALE QUANT CLIK **POLY** | — |
| 1 (2ᵉ appui) | **ARP** | MODE SPD RNGE NLEN LEN | OFS1 à OFS8 |

- Contrôles repris de Twine : MODE, BANK, SOUND (ici **SND**), OCT, FREQUENCY (ici en demi-tons, ±12, plus FINE), HARMONICS (en FM : profondeur du désaccord, plage fine), TIMBRE, MORPH. DECAY et COLOUR sont supprimés (LPG neutralisé, remplacé par FLTR et AMP).
- **SND** : 32 valeurs dans les deux modes. En FM, une valeur par patch (32 par banque). En classique, les 32 valeurs se répartissent sur les moteurs de la banque (8, la banque 12 en a 7) : toute la course du potard parcourt la banque. La case affiche le numéro du moteur ou du patch, le pied de l'écran son nom.
- **AUX** : mélange de la sortie OUT de Twine (0) vers sa sortie AUX (127), variante propre à chaque moteur.
- **POOL** (potard 13 de TWIN, à la place de SND sur SYN1 dans SeqFM) : sans pas tenu, parcourt le pool ; avec un pas tenu, verrou de son.
- **Destinations LFO** (20) : ---, FREQ, FINE, HARM, TIMB, MORP, AUX, SND, CUT, RES, FENV, DRIV, PAN, VOL, puis la vitesse / profondeur des 3 autres LFO de la piste, dans l'ordre (LFO 1 : L2SP, L2DP, L3SP, L3DP, L4SP, L4DP ; LFO 2 : L1SP, L1DP, L3SP… ; modulation croisée, `SeqSampler_Specs.md` § 4.1). Un LFO sur SND balaie les sons de la banque (fondu à chaque changement).
- Temps, coupure : lois de SeqFM.
- **Ordre des pads** : celui de SeqFM et SeqSampler (TRIG, page de son, —, FLTR, AMP, LFO, MIX, SETUP). Les deux pages LFO partagent le pad 6 comme TRIG et ARP le pad 1 : un appui sur le pad de la page affichée bascule vers l'autre au relâchement (pad rouge sur la 2ᵉ page), sauf si un potard ou une flèche a servi pendant l'appui (`altPage()` dans `SeqTwineParams.hpp`, code de contrôle commun aux trois modules). Sauvegarde `version` 2 : l'ancien numéro de page est converti au chargement.

# 3. Pool de sons

Comme SeqFM, avec 58 valeurs par son. Fichiers `.stwpool` (JSON `{"seqtwinePool":1, "sounds":[…]}`), pool par défaut `SeqTwine_default.stwpool` dans le dossier utilisateur de Rack.

**26 sons d'usine** : VA BASS, ACID LINE, DUAL LEAD, WAVE PAD, CHORDS, SUPERSAW, STRING MACHINE, BRASS, BOWED, CHIPTUNE, SPEECH, STRING PLUCK, MODAL BELL, ANALOG KICK, ANALOG SNARE, ANALOG HAT, CLAP, PERCUSSION, GRAIN CLOUD, NOISE SWEEP, HARMONIC DRONE (moteurs classiques) ; FM E-PIANO, FM BASS, FM BELL, FM STRINGS, FM BRASS (patchs DX7, enveloppes DX7 : SUS 127).

# 4. Écran

Toile 240 × 140, règles de SeqSampler. Zone graphique selon la page :

- **TWIN** : mode et banque (nom de la banque FM, ou famille du moteur classique), nom du son en grand, numéro du moteur / patch, AUX, niveau de la voix ; à droite, **oscilloscope** de la piste sélectionnée (84 points, un tous les 4 échantillons, déclenché sur un passage à zéro montant, libre après 0,1 s).
- **LFO12 / LFO34** : les deux LFO de la page (forme, valeur en direct).
- **SETUP** : nombre de sons, « ENGINES 48 KHZ » (« RESAMPLED » si Rack tourne à une autre fréquence), voix actives / POLY, images/s.
- TRIG, FLTR, AMP, MIX, ARP : comme SeqFM. Pied de l'écran : nom du son quand on tourne MODE, BANK ou SND.

# 5. Entrées, sorties, façade

Identiques à SeqFM (28 HP). MULTI : à une autre fréquence que 48 kHz, les huit pistes mono sont rééchantillonnées et le panoramique est appliqué après, donc sans canal de plus à convertir.

# 6. Sauvegarde

Comme SeqFM ; POLY enregistré seulement s'il diffère du défaut de la plateforme (un patch Rack n'impose pas 8 voix au MetaModule). Plus de réglage de qualité.

# 7. CPU (mesures PC, tests hors Rack)

| Cas | PC |
|---|---|
| un moteur seul, moyenne de tous les moteurs | 0,42 % |
| un moteur seul, le plus coûteux | ~0,7 % |
| 8 voix tenues, sons variés, drive + filtre + 2 LFO | 3,2 % |
| 6 voix / 4 voix | 2,5 % / 1,8 % |
| 8 voix silencieuses | 0,26 % |

Pour comparaison, SeqFM Eco (8 voix dures) : 3,6 % sur PC, ~70 % sur MetaModule avant le passage à 32 frames. D'où le défaut de 6 voix sur MetaModule ; POLY permet de descendre si les moteurs choisis sont lourds.

# 8. Points ouverts

- Mesure CPU sur le MetaModule (selon les moteurs).
- Vélocité vers l'accent des moteurs percussifs (LEVEL de Twine) ?
- Guide utilisateur fait (`docs/SeqTwine.md` / `.en.md`). Figures : `tools/SeqGroove/make_doc_figures.py` (SVG FR/EN) ; captures d'écran : `scripts/mm_sim/SeqGroove_patches.py SeqTwine <dossier> --shots` (simulateur MetaModule).
