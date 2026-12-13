# TWINE — Guide utilisateur

**Module : Twine** · 14 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Twine_panel.png" alt="Façade de Twine dans VCV Rack" width="252"></p>

Twine est un oscillateur macro monophonique pour VCV Rack 2. Il s'inspire du module Plaits de Mutable Instruments et repose sur son code source libre, enrichi par le firmware « Plaits Palette » de Rubato Audio (95 moteurs classiques), ainsi que sur un moteur FM 6 opérateurs de type DX7 alimenté par 12 banques SysEx de 32 sons, compilées dans le module. C'est une réalisation indépendante, ni affiliée à Mutable Instruments ou à Rubato Audio, ni approuvée par eux ; le code repris est sous licence MIT (auteurs et licences : fichier `twine/CREDITS-LICENSES.txt`, livré avec le plugin).

## 1. Principe

Le module a deux modes, choisis par l'interrupteur **MODE** :

| Mode | Contenu | Sélection |
|---|---|---|
| **Classic engines** | 95 moteurs en 12 banques de 8 (la dernière est plus courte) | **BANK** choisit la banque, **SOUND** choisit le moteur dans la banque |
| **FM 6-op (SysEx banks)** | 12 banques × 32 patches DX7 | **BANK** choisit la banque, **SOUND** choisit le patch |

Les banques FM sont intégrées à la compilation. Elles ne se modifient pas en cours d'utilisation.

## 2. Commandes

| Commande | Rôle |
|---|---|
| **MODE** | Moteurs classiques ou FM 6 opérateurs. |
| **BANK** | Choix de la banque (cran par cran). |
| **SOUND** | Choix du son dans la banque. |
| **OCT** | Octave, de −2 à +2. |
| **FREQ** | Accord fin, ±6 demi-tons autour de la hauteur courante. |
| **HARMONICS** | Paramètre « harmoniques » du moteur classique. En mode FM, il règle le désaccord du modulateur : de 0 à +0,5 demi-ton en mode fin, ou de 0 à +12 demi-tons en mode large (menu). Il ne choisit plus le patch. |
| **TIMBRE** | Timbre du moteur. En FM, luminosité. |
| **MORPH** | Morphing du moteur. En FM, contrôle d'enveloppe. Valeur par défaut au centre. |
| **Atténuverteurs** MODEL, TIMB, FM, MORPH, HARM | Un par entrée CV, placé juste au-dessus du jack et portant le même nom. De −1 à +1 (une valeur négative inverse la CV), ils dosent l'entrée correspondante. TIMB, FM et MORPH valent 0 par défaut ; MODEL et HARM valent +1 (100 %), ce qui garde le comportement des patchs enregistrés avant leur ajout. |
| **DECAY** | Durée de l'enveloppe/LPG quand l'entrée TRIG est branchée. |
| **LPG COLOUR** | Couleur du LPG : de VCA pur à filtre passe-bas. |

### Entrées

| Entrée | Fonction |
|---|---|
| **MODEL** | CV de sélection du son (voir § 3). |
| **V/OCT** | Hauteur, 1 V/octave. |
| **FM** | Modulation de fréquence (dosée par son atténuverteur). |
| **TIMB**, **MORPH**, **HARM** | CV de modulation de TIMBRE, MORPH et HARMONICS, chacune dosée par son atténuverteur. |
| **TRIG** | Gâchette : déclenche l'enveloppe et le LPG. Sans câble, le son est continu. |
| **LEVEL** | Niveau et accent dynamique. |

### Sorties

- **OUT** : sortie principale.
- **AUX** : sortie auxiliaire du moteur (inversée en phase, −5 V par unité).

## 3. L'entrée MODEL

Le CV, dosé par l'atténuverteur MODEL, s'ajoute à la position des knobs BANK/SOUND dans le mode actif. Une hystérésis évite les sauts parasites aux frontières. Deux échelles, au choix dans le menu contextuel (clic droit sur le module) :

- **10 V = whole bank** : 0–10 V parcourt toute la banque.
- **1 V per sound** : chaque volt avance d'un son.

Le dépassement boucle (modulo) sur la banque.

## 4. Affichage et LEDs

- L'écran indique la banque et le nom du son courant.
- Les 8 LEDs montrent la position du son dans le groupe de 8. Elles pulsent pendant un changement.
- Chaque changement de son se fait avec un fondu d'environ 2,5 ms, sans clic.

## 5. Menu contextuel

- **Model CV scale** : « 10 V = whole bank » ou « 1 V per sound ».
- **FM mode: wide Harmonics detune (0..+12 semitones)** : étend la plage de désaccord de HARMONICS en mode FM.
- **Low CPU (disable resampling)** : coupe le rééchantillonnage. Quand Rack tourne à 48 kHz, il n'y a de toute façon pas de rééchantillonnage.

Ces réglages sont sauvegardés avec le patch.

## 6. Conseils

- Les moteurs lourds en CPU sont `chords`, `two-op-fm`, `shakers` et `modal-resonator`. Le moteur FM consomme environ 0,2 % de CPU hôte.
- Si les banques changent à la recompilation, les patches Rack déjà sauvegardés pointent vers d'autres sons (voir § recompilation).

## 7. Moteurs classiques (banque / son)

Les ids sont ceux de `tools/data/classic_engines.txt`.

**Banque 1**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Virtual Analog | Subtractive | `virtual-analog` |
| 2 | Virtual Analog Dual | Subtractive | `virtual-analog-dual` |
| 3 | Virtual Analog Crossfade | Subtractive | `virtual-analog-crossfade` |
| 4 | Waveshaping | Digital | `waveshaping` |
| 5 | Two-op FM | FM | `two-op-fm` |
| 6 | Granular Formant | Granular | `granular-formant` |
| 7 | Harmonic Oscillator | Additive | `harmonic` |
| 8 | Wavetable | Digital | `wavetable` |

**Banque 2**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Chords | Polyphonic | `chords` |
| 2 | Speech | Vocal | `speech` |
| 3 | Speech Sounds | Vocal | `formant-speech` |
| 4 | LPC Words | Vocal | `lpc-speech` |
| 5 | Swarm | Texture | `swarm` |
| 6 | Filtered Noise | Noise | `filtered-noise` |
| 7 | Particle Noise | Noise | `particle-noise` |
| 8 | Inharmonic String | Physical | `inharmonic-string` |

**Banque 3**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Modal Resonator | Physical | `modal-resonator` |
| 2 | Analog Bass Drum | Drums | `analog-bass-drum` |
| 3 | Analog Snare | Drums | `analog-snare` |
| 4 | Analog Hi-hat | Drums | `analog-hi-hat` |
| 5 | VA + VCF | Subtractive | `virtual-analog-vcf` |
| 6 | Phase Distortion | Digital | `phase-distortion` |
| 7 | Wave Terrain | Digital | `wave-terrain` |
| 8 | String Machine | Polyphonic | `string-machine` |

**Banque 4**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Chiptune | Digital | `chiptune` |
| 2 | Natural Speech | Vocal | `natural-speech` |
| 3 | Glisson | Granular | `glisson` |
| 4 | GENDY | Stochastic | `gendy` |
| 5 | Scanned | Physical | `scanned` |
| 6 | Pulsar | Microsound | `pulsar` |
| 7 | Loopback | Feedback | `loopback` |
| 8 | Lockstep | PLL | `lockstep` |

**Banque 5**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Tapfield | Bitwise | `tapfield` |
| 2 | Phase Weave | Phase | `phase-weave` |
| 3 | Sideband Bank | Additive | `sideband-bank` |
| 4 | Attractor | Chaos | `attractor` |
| 5 | Undertow | Subharmonic | `undertow` |
| 6 | Reed Pipe | Physical | `reed-pipe` |
| 7 | Phase Flock | Coupled | `phase-flock` |
| 8 | Rulefield | Cellular | `rulefield` |

**Banque 6**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Spectral Spiral | Feedback | `spectral-spiral` |
| 2 | Z Filter | Subtractive | `z-filter` |
| 3 | Toy | Bitwise | `toy` |
| 4 | CSaw | Subtractive | `csaw` |
| 5 | Ring Mod | Digital | `ring-mod` |
| 6 | Fold | Waveshaping | `fold` |
| 7 | Buzz | Digital | `buzz` |
| 8 | Dual Sync | Subtractive | `dual-sync` |

**Banque 7**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Granular Cloud | Granular | `granular-cloud` |
| 2 | Morph | Subtractive | `morph` |
| 3 | Noise Bank | Noise | `noise-bank` |
| 4 | Particle Burst | Noise | `particle-burst` |
| 5 | Saw Square | Subtractive | `saw-square` |
| 6 | Saw Swarm | Subtractive | `saw-swarm` |
| 7 | Vowel | Vocal | `vowel` |
| 8 | Harmonics | Additive | `harmonics` |

**Banque 8**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | VOSIM | Vocal | `vosim` |
| 2 | Plucked | Physical | `plucked` |
| 3 | Blown | Physical | `blown` |
| 4 | Struck Bell | Additive | `struck-bell` |
| 5 | Struck Drum | Additive | `struck-drum` |
| 6 | Kick | Drums | `kick` |
| 7 | Snare | Drums | `snare` |
| 8 | Cymbal | Drums | `cymbal` |

**Banque 9**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Wave Scan | Wavetable | `wave-scan` |
| 2 | Wave Paraphonic | Polyphonic | `wave-paraphonic` |
| 3 | Fluted | Physical | `fluted` |
| 4 | Question Mark | Noise | `question-mark` |
| 5 | Virtual Analog Variant | Subtractive | `virtual-analog-variant` |
| 6 | Bowed | Physical | `bowed` |
| 7 | Sub Osc | Subtractive | `sub-oscillator` |
| 8 | Digital Modulation | Digital | `digital-modulation` |

**Banque 10**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Saw Comb | Feedback | `saw-comb` |
| 2 | Vowel FOF | Vocal | `vowel-fof` |
| 3 | Raw FM | FM | `raw-fm` |
| 4 | Triple | Polyphonic | `triple` |
| 5 | Bytebeat | Digital | `bytebeat` |
| 6 | Diatonic Chord | Polyphonic | `diatonic-chord` |
| 7 | Scale Stack | Polyphonic | `scale-stack` |
| 8 | Wavetable Diatonic Chord | Polyphonic | `wavetable-chord` |

**Banque 11**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Wavetable Scale Stack | Polyphonic | `wavetable-scale-stack` |
| 2 | Shakers | Percussion | `shakers` |
| 3 | Brass | Physical | `brass` |
| 4 | Helix | Chords | `helix` |
| 5 | Skins | Percussion | `skins` |
| 6 | Circuit Zaps | Percussion | `circuit-zaps` |
| 7 | Metalwork | Percussion | `metalwork` |
| 8 | Analog Clap | Drums | `clap` |

**Banque 12**

| Son | Moteur | Famille | Identifiant |
|---|---|---|---|
| 1 | Analog Percussion | Drums | `analog-percussion` |
| 2 | Freshets Formant | Formant | `freshets-formant` |
| 3 | BubbleTime | Experimental | `bubbletime` |
| 4 | ZxPhase48k | Chiptune | `zxphase48k` |
| 5 | ZxPulse48k | Chiptune | `zxpulse48k` |
| 6 | Acid | Acid | `acid` |
| 7 | Supersaw Chords | Polyphonic | `chords-supersaw` |

---

## Annexe : 4ms MetaModule

Twine fonctionne aussi sur le MetaModule, avec la même façade et les mêmes moteurs.
