# SeqFM — Spécifications (v0.5 : DIR, condition 1ST, chaînes de patterns, arpégiateur ; copie de pas, réinitialisation / hasard d'une page ; conforme au code)

# Contexte

Groovebox FM 8 pistes, sur le modèle du Digitone d'Elektron : une voix FM à 4 opérateurs par piste (le moteur de FM-LAB, `src/FMLabEngine.hpp`), séquenceur, verrous et contrôleurs **repris de SeqSampler** (`SeqSampler_Specs.md`). Pas de samples : le pool contient **128 sons** (réglages de voix nommés), qu'on charge sur une piste ou qu'on verrouille sur un pas (*sound lock*).

Comme SeqSampler, le module est taillé pour le matériel de l'auteur (Launchpad Mini MK1 + LaunchControl mk1 via H4MIDI) : il **reste en `dev`**, jamais publié. Réalisation indépendante, sans lien avec Elektron.

Ce document ne décrit que ce qui diffère de SeqSampler ; tout le reste (contrôleurs § 1, séquenceur § 2, verrous § 3, gestes de grille § 5, mode REC § 5.6, règles d'écran § 6) est identique, sauf les ajouts du § 2 bis.

**Fichiers**

| Fichier | Rôle |
|---|---|
| `src/SeqFM.cpp` | module, thread MIDI, pool (JSON, fichiers `.sfmpool`), écran, menu |
| `src/SeqFMParams.hpp` | identifiants, plages, formats, pages des potards, lois (temps, coupure, ratios), dessins des algorithmes |
| `src/SeqFMSeq.hpp` | séquenceur (copie adaptée de `SeqSamplerSeq.hpp`) ; `Seq::value()` = verrou du pas, sinon son verrouillé, sinon valeur de la piste |
| `src/SeqFMControl.hpp` | couche contrôleur (copie adaptée de `SeqSamplerControl.hpp`, sans sampling) |
| `src/SeqFMPool.hpp` | `Sound` (nom + 52 valeurs), `SoundPool` (128 cases) |
| `src/SeqFMVoice.hpp` | voix : `fmlab::Engine` + résolution des valeurs (verrous, LFO, vélocité) |
| `src/SeqFMLfo.hpp` | 2 LFO par piste (copie adaptée de `SeqSamplerLfo.hpp`) |
| `src/SeqFMFactory.hpp` | sons d'usine, **généré** par `tools/SeqFM/make_sounds.py` |
| `src/SeqFMLayout.hpp`, `res/SeqFM.svg/.png` | **générés** par `tools/SeqFM/make_panel.py` |
| `tests/SeqFM_test.cpp` | tests hors Rack |

# 1. Voix

- Une voix par piste (8 voix, monophoniques). Moteur FM-LAB inchangé pour FM-LAB lui-même ; deux ajouts : `jump()` (prochain contrôle sans lissage, pour une note qui part du silence) et `setControlPeriod(n)`.
- **Qualité** (menu) : HQ = suréchantillonnage ×2 et contrôle toutes les 8 frames (comme FM-LAB) ; **Eco** = sans suréchantillonnage, contrôle toutes les 32 frames (enveloppe du filtre comprise : résolution 0,67 ms). Défaut : HQ sur Rack, Eco sur MetaModule.
- **Polyphonie** : 8 voix sur Rack, **6 sur le MetaModule** (au plus 6 pistes qui sonnent en même temps). Quand une piste dont la voix est silencieuse joue alors que la limite est atteinte, la voix la plus faible (niveau d'enveloppe × VOL × vélocité ; une note relâchée compte moitié) est volée : fondu de 2 ms, puis arrêt. SETUP affiche « VOICES SOUNDING n/limite ». Le drive (DRIV = 0) et le filtre grand ouvert ne sont pas calculés.
- **Silence** : quand l'enveloppe d'amplitude est finie et 512 échantillons écoulés (extinction du déclic), la voix ne calcule plus rien (ni moteur, ni contrôle, ni LFO).
- **Déclenchement** : retrig propre (gate bas pendant un échantillon si la note précédente tenait encore) ; **SLID** (page TRIG) sur un pas : legato, l'enveloppe ne redémarre pas si la note précédente tient encore ; **GLID** (page AMP) : temps de portamento (exponentiel).
- **Vélocité** : jusqu'à 100, agit sur la brillance (indices de modulation) et le niveau ; au-dessus, seulement sur le niveau.
- Sortie : saturation douce, panoramique à puissance constante, VOL, MIX.

# 2. Paramètres (52 verrouillables par piste)

Toutes les valeurs sont des entiers 0–127 (sauf mention), verrouillables par pas, enregistrées dans un son.

| Page | Potards 1–8 | Potards 9–16 |
|---|---|---|
| **TRIG** | NOTE VEL LEN PROB COND RTRG MICR MUTA (valeurs de pas) | SPD SWNG FRST LAST TRSP **SLID** **ACCU** **DIR** |
| **SYN1** | ALGO (1–8) RATC RATA RATB1 RATB2 HARM DTUN FDBK | OMIX BRIG TUNE (±36 demi-tons) FINE (±50 cents) **SND** |
| **SYN2** | enveloppe de modulation A : ATK DEC END LEV ; B : ATK DEC END LEV | — |
| **FLTR** | CUT RES TYPE (LP24 / LP12 / HP12) FENV (±) FATK FDEC KTRK DRIV | — |
| **AMP** | ATK DEC SUS REL (127 = INF) PAN VOL GLID | — |
| **LFO** | LFO 1 : SPD WAVE DEST DEPT MODE FADE PHAS SYNC | LFO 2 : idem |
| **MIX** | MIX des pistes 1–8 | PAN des pistes 1–8 |
| **SETUP** | BPM MAIN CLK SCALE QUANT CLIK | — |
| **ARP** (2ᵉ appui sur le pad TRIG) | MODE SPD RNGE NLEN LEN | OFS1 à OFS8 |

- Temps (`fmTime`) : 0 → 0,5 ms ; 1–127 → 2 ms à 30 s, loi exponentielle. Coupure : 20 Hz à 20 kHz, logarithmique. Ratios : tables de FM-LAB.
- **SND** sans pas tenu : parcourt le pool (charge le son de la case sur la piste). Avec un pas tenu : **verrou de son** — le pas joue avec les valeurs du son (les verrous du pas restent prioritaires). « LOCK nnn » dans le pied de l'écran.
- **Destinations LFO** (18) : ---, TUNE, FINE, RATA, HARM, DTUN, FDBK, MIX (OMIX), BRIG, ALEV, BLEV, CUT, RES, DRIV, PAN, VOL (toutes continues), puis la vitesse / profondeur de l'autre LFO : L2SP, L2DP (LFO 1), L1SP, L1DP (LFO 2) (modulation croisée, SeqSampler § 4.1). Formes, modes, fondu, phase, synchro : SeqSampler § 4.1.
- Les entrées CV de FM-LAB sont remplacées par les LFO.


# 2 bis. Séquenceur : ajouts par rapport à SeqSampler v0.5 (communs à SeqFM et SeqTwine, repris depuis par SeqSampler v0.6 sauf SLID)

- **ACCU** (accumulation, page TRIG, potard 15, valeur de pas) : −4 à +4, 0 = sans effet. Chaque fois que le pas joue, sa note monte (descend si négatif) d'un degré de la gamme de plus, jusqu'à N degrés, puis revient à sa note : +3 sur un do en do majeur → do ré mi fa do ré mi fa… ; −2 → do si la do si la… L'écart s'ajoute à NOTE avant TRSP et MUTA.
  - Un compteur par pas et par piste. Il avance quand le pas joue (probabilité, condition et Fill passés), **même si la piste est en mute**, une fois par passage (les retrigs gardent la note de leur passage).
  - Remis à zéro par le départ du séquenceur (RESET) et par un changement de pattern de la piste.
- **Pads maintenus + 1** (vue des pas) : les pas reviennent aux réglages de la piste : verrous de son effacés, valeurs TRIG = valeurs actuelles de la piste, **sauf NOTE** (la mélodie est gardée). « STEP RESET ».
- **A-H maintenu + 1** : la même chose sur tous les pas du pattern joué (les pas restent posés). « STEPS RESET: A … ».
- **A-H maintenu + 2** : efface les trigs du pattern (l'ancien A-H + 1 de SeqSampler). « TRIGS CLEARED: A … ».
- **Flèche bas maintenue + potard** (remplace l'embrayage de SeqSampler), sur le pattern joué de la piste sélectionnée :
  - paramètre de pas (page TRIG : NOTE VEL LEN PROB COND RTRG MICR MUTA SLID ACCU) : la valeur de la piste est réglée et **écrite sur tous les pas posés** (Fill compris), en écrasant leurs valeurs ;
  - paramètre de son (TWIN / SYN, FLTR, AMP, LFO, SND) : la valeur de la piste est réglée et **ses verrous sont effacés sur tous les pas** ;
  - avec un pad de page maintenu en plus : sur toutes les pistes ; les autres paramètres (SPD, DIR, ARP, MIX, SETUP…) se règlent normalement. « ALL STEPS: <param> ».
- **DIR** (sens de lecture, page TRIG, potard 16, réglage de piste) : FWD, REV, PEND (aller-retour sans répéter les extrémités), RND (pas de la plage au hasard), DRNK (+1 une fois sur deux, −1 ou sur place une fois sur quatre chacun, la plage boucle). Une boucle = autant de pas évalués que la plage en compte (FWD / REV : fin sur le dernier pas de la plage) ; conditions, changement de pattern et chaînes se règlent sur elle. Départ de boucle : premier pas (FWD, PEND, DRNK), dernier (REV), au hasard (RND).
- **Condition 1ST** (11ᵉ valeur de COND) : le pas ne joue qu'à la première boucle depuis le départ ou le dernier changement de pattern de la piste.
- **8 patterns** par piste ; en mode PATTERN, **2 tenu** + pad source puis pad destination = copie (`copying()`), **1 tenu** + pad = pattern effacé (`clearing()`).
- **Chaînes de patterns** (mode PATTERN) : un pad tenu + un autre pad de la même ligne = chaîne de la piste lo..hi (une boucle par pattern, en montant, puis retour à lo) ; le premier pad tenu est demandé comme d'habitude. Un appui simple sur la ligne, 3 + colonne ou l'effacement de la piste annulent la chaîne ; le départ de la lecture repart de lo. LED : patterns de la chaîne en vert faible ; écran TRIG : « CHAIN lo-hi ». Enregistrée dans le patch et la sauvegarde temporaire.
- **Arpégiateur** (page ARP, réglages de piste, non verrouillables) : MODE (OFF, UP, DOWN, CYCL, SHUF, RND), SPD (1/4 à 8 pas de la piste par note), RNGE (1 à 4 octaves), NLEN (5 à 100 % ; 100 % = gate tenue jusqu'à la note suivante, +5 %), LEN (1 à 8 décalages), OFS1–8 (±12 degrés). Notes de départ triées et sans doublon, reprises sur RNGE octaves (octave = taille de la gamme en degrés), ordre de MODE ; décalage OFS[(n° de note) mod LEN] ajouté. Moteur dans `Seq` (temps en pas de base, à l'échantillon, en lecture ou à l'arrêt) :
  - un pas qui joue (Fill, condition, probabilité passés) lance l'arpège de sa note (ACCU, MUTA compris) pour sa longueur LEN (INF : jusqu'au pas suivant) ; un retrig le relance ; la dernière note est raccourcie à la fin du pas ; mute : les notes ne sont pas émises ;
  - en mode CLAVIER, les pads tenus de la piste (8 au plus) sont arpégés tant qu'il en reste un, lecture lancée ou non ; un pad ajouté ou relâché ne relance pas l'arpège ; pendant ce temps les pas de la piste ne jouent pas ; quitter le mode CLAVIER arrête l'arpège ;
  - les notes suivant la première portent `cont` : les LFO ne sont pas redéclenchés ; vélocité, verrous et verrou de son du pas valent pour toutes les notes ;
  - écran ARP : les 16 premières notes de l'arpège d'une note (pas tenu, sinon degré 0), SHUF / RND en ordre montant grisé.
- **Copie de pas** (vues des pas) : un pad tenu (A), un autre pad tapé (B) : au **relâchement** de B, s'il n'a servi à rien d'autre (potard, flèche, bouton 1), B devient une copie de A (`Seq::copyStep` : état, valeurs TRIG note comprise, verrous). A est alors marqué « utilisé » (il ne s'éteint pas au relâchement). Plusieurs pads tenus + potard = verrou multiple, comme avant (B est « utilisé », pas de copie). « STEP 5 COPIED TO 7 ».
- **Pad de page maintenu + ◄ / ►** : réinitialisation (◄) ou hasard (►) de la page affichée (`Seq::editPage`), pour la piste sélectionnée seule ; avec des pas tenus, ces pas seulement (pages de son : verrous effacés / verrous au hasard ; TRIG : valeurs TRIG de la piste sauf NOTE / valeurs au hasard ; réglages de piste non touchés). Réinitialisation = `def(p).def`. Hors du hasard (`randomizable`) : STRT, END, SPD, les niveaux (VOL ; SeqSampler : VOL, LEV) et le son / sample de la piste (SND ; SeqSampler : SMPL), ce dernier hors de la réinitialisation aussi (`resettable`). Pages MIX et SETUP refusées (« MIX: NO RANDOM HERE »). Le pad de page sert de modificateur (`padUsed` : pas de bascule TRIG ↔ ARP). Sans pad de page, ◄ ► gardent leur rôle (piste, effacement des verrous des pas tenus, qui marque ces pas « utilisés »). Messages : « LFO RANDOM: TRACK A », « SYN1 RESET: 2 STEPS ».
- **Page ARP** : sans pad propre ; un 2ᵉ appui sur le pad TRIG (TRIG ↔ ARP) au relâchement, sauf si un potard a tourné pendant l'appui (pad tenu + potard = toutes les pistes). Pad TRIG rouge sur la page ARP.

# 3. Pool de sons

- 128 cases ; un son = nom (16 caractères, majuscules) + 52 valeurs. SND d'un son enregistré = 0.
- Au démarrage d'un nouveau module : pool par défaut de l'utilisateur (`SeqFM_default.sfmpool` dans le dossier utilisateur de Rack, menu « Save the pool as the default of new modules »), sinon **64 sons d'usine** (toute la page 1 de la grille) : 13 sons conçus (FM BASS, ACID FM, E-PIANO, BELL, PLUCK, SOFT PAD, ORGAN, BRASS, DIGI LEAD, FM KICK, FM SNARE, METAL HAT, WOOD TOM), les 12 presets de FM-LAB convertis, puis 39 sons conçus, une rangée de la grille par famille : basses (26–32), batterie 1 (33–40), batterie 2 (41–48), percussions et lames (49–56), claviers / leads / nappes / drones (57–64). Chute de hauteur des percussions : LFO 1 (TRI, 10 Hz, TRIG, phase 32) sur TUNE, freiné jusqu'à l'arrêt par le LFO 2 (immobile à −1, apparu par son FADE) sur le SPD du LFO 1 ; la hauteur retombe sur TUNE pour un FADE d'environ 0,17 s. Bruit : algorithme 5, opérateurs désaccordés, FDBK 127. Liste et recettes dans `tools/SeqFM/make_sounds.py`.
- Le pool est enregistré dans le patch ; fichiers `.sfmpool` (JSON `{"seqfmPool":1, "sounds":[[case, nom, [valeurs…]], …]}`) par le menu (« Save the sound pool… », « Load a sound pool… », « Factory sounds »).
- **Mode SOUNDS** (bouton 5 de la grille ; nouvel appui : cases 65–128, bouton rouge) :
  - pad d'une case pleine : charge le son sur la piste sélectionnée (copie dans les valeurs de la piste, SND = la case) et le pré-écoute 0,3 s ;
  - pad d'une case vide, ou **6 maintenu + pad** : enregistre le son de la piste dans la case (nom du son d'origine, sinon « USER nnn ») ;
  - **1 maintenu + pad** : vide la case ;
  - LED : son de la piste orange, autres cases pleines vert faible ; 6 tenu : cases vides rouge faible.
- Renommer : champ du menu (Rack), appliqué au son de la case chargée sur la piste.
- Pied de l'écran : nom du son de la piste, « * » si ses valeurs diffèrent de la case.

# 4. Écran

Toile 240 × 140, règles de SeqSampler § 6. Zone graphique selon la page :

- **TRIG** : pas du pattern (et la chaîne) ; **ARP** : 16 premières notes de l'arpège ; **SYN1** : schéma de l'algorithme (opérateurs, liaisons, feedback), ratios, barre de mix X/Y, niveau de sortie ; **SYN2** : enveloppes A et B avec leur niveau en direct ; **FLTR** : courbe de réponse, coupure, enveloppe du filtre ; **AMP** : ADSR avec la durée de gate (LEN), niveau en direct ; **LFO** : formes et valeurs ; **MIX** : niveaux et panoramiques ; **SETUP** : nombre de sons, qualité, voix actives, images/s.
- Cases des potards en bas, comme SeqSampler.

# 5. Entrées, sorties, façade

28 HP. Rangée A : PLAY, BPM, VOLUME, entrées CLOCK / RESET / RUN / PATTERN, sorties CLOCK / RESET / RUN, MULTI. Rangée B : sorties des pistes A–H, MAIN L / R. Écran 120 × 70 mm.

**MULTI** (VCV Rack seulement) : un câble polyphonique de 16 canaux, pistes A à H gauche / droite, après le niveau et le panoramique de MIX, avant VOLUME, sans la saturation du mix ni le métronome ; indépendante des sorties A–H, ne retire rien du mix. Absente de l'image MetaModule de la façade (`rack_only` dans `make_panel.py`).

# 6. Sauvegarde

JSON du patch : par piste les valeurs de trig par défaut, les 52 paramètres, SPD, swing, TRSP, DIR, ARP (13 valeurs), chaîne (si elle existe), MIX, mute / solo, pattern et 8 patterns (pas, verrous) ; le pool ; la qualité (seulement si elle diffère du défaut de la plateforme) ; CLIK ; dernier dossier.

# 7. CPU (mesures PC, tests hors Rack)

| Cas | Eco | HQ |
|---|---|---|
| 8 voix réglages durs (HARM, DRIV, filtre) | 4,2 % | 9,0 % |
| 8 pistes, limite de 6 voix (MetaModule) | 3,2 % | |
| 8 voix silencieuses | 0,25 % | |

Soit ~0,5 % par voix en Eco sur PC. MetaModule (v0.1 : 8 voix, contrôle toutes les 16 frames) : ~70 % ; d'où le contrôle toutes les 32 frames et la limite de 6 voix.

# 8. Points ouverts

- Mesure CPU sur le MetaModule avec la limite de 6 voix.
- Guide utilisateur fait (`docs/SeqFM.md` / `.en.md`). Figures : `tools/SeqGroove/make_doc_figures.py` (SVG FR/EN) ; captures d'écran : `scripts/mm_sim/SeqGroove_patches.py SeqFM <dossier> --shots` (simulateur MetaModule).
- Presets d'usine (patchs de démonstration).
