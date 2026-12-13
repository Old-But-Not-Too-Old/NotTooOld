# TWINE — User Guide

**Module: Twine** · 14 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Twine_panel.png" alt="Twine panel in VCV Rack" width="252"></p>

Twine is a monophonic macro oscillator for VCV Rack 2. It is inspired by the Plaits module from Mutable Instruments and built on its open-source code, extended by the "Plaits Palette" firmware from Rubato Audio (95 classic engines), plus a DX7-style 6-operator FM engine fed by 12 SysEx banks of 32 sounds, compiled into the module. It is an independent work, neither affiliated with nor endorsed by Mutable Instruments or Rubato Audio; the code it reuses is MIT licensed (authors and licenses: `twine/CREDITS-LICENSES.txt`, shipped with the plugin).

## 1. Principle

The module has two modes, selected by the **MODE** switch:

| Mode | Content | Selection |
|---|---|---|
| **Classic engines** | 95 engines in 12 banks of 8 (the last one is shorter) | **BANK** chooses the bank, **SOUND** chooses the engine within the bank |
| **FM 6-op (SysEx banks)** | 12 banks × 32 DX7 patches | **BANK** chooses the bank, **SOUND** chooses the patch |

The FM banks are built in at compile time. They cannot be changed while the module is in use.

## 2. Controls

| Control | Role |
|---|---|
| **MODE** | Classic engines or 6-operator FM. |
| **BANK** | Bank selection (step by step). |
| **SOUND** | Sound selection within the bank. |
| **OCT** | Octave, from −2 to +2. |
| **FREQ** | Fine tuning, ±6 semitones around the current pitch. |
| **HARMONICS** | "Harmonics" parameter of the classic engine. In FM mode, it sets the modulator detune: from 0 to +0.5 semitone in fine mode, or from 0 to +12 semitones in wide mode (menu). It no longer selects the patch. |
| **TIMBRE** | Engine timbre. In FM, brightness. |
| **MORPH** | Engine morph. In FM, envelope control. Default value at the centre. |
| **Attenuverters** MODEL, TIMB, FM, MORPH, HARM | One per CV input, placed just above the jack and carrying the same name. From −1 to +1 (a negative value inverts the CV), they scale the matching input. TIMB, FM and MORPH default to 0; MODEL and HARM default to +1 (100 %), which keeps the behaviour of patches saved before they were added. |
| **DECAY** | Envelope/LPG duration when the TRIG input is patched. |
| **LPG COLOUR** | LPG colour: from pure VCA to low-pass filter. |

### Inputs

| Input | Function |
|---|---|
| **MODEL** | Sound selection CV (see § 3). |
| **V/OCT** | Pitch, 1 V/octave. |
| **FM** | Frequency modulation (scaled by its attenuverter). |
| **TIMB**, **MORPH**, **HARM** | Modulation CVs for TIMBRE, MORPH and HARMONICS, each scaled by its attenuverter. |
| **TRIG** | Trigger: fires the envelope and the LPG. With no cable, the sound is continuous. |
| **LEVEL** | Level and dynamic accent. |

### Outputs

- **OUT**: main output.
- **AUX**: auxiliary output of the engine (phase-inverted, −5 V per unit).

## 3. The MODEL input

The CV, scaled by the MODEL attenuverter, is added to the position of the BANK/SOUND knobs in the active mode. Hysteresis prevents spurious jumps at the boundaries. Two scales are available in the context menu (right-click on the module):

- **10 V = whole bank**: 0–10 V sweeps the whole bank.
- **1 V per sound**: each volt moves one sound forward.

Going past the end wraps around (modulo) within the bank.

## 4. Display and LEDs

- The display shows the bank and the name of the current sound.
- The 8 LEDs show the position of the sound within its group of 8. They pulse during a change.
- Each sound change uses a fade of about 2.5 ms, with no click.

## 5. Context menu

- **Model CV scale**: "10 V = whole bank" or "1 V per sound".
- **FM mode: wide Harmonics detune (0..+12 semitones)**: extends the HARMONICS detune range in FM mode.
- **Low CPU (disable resampling)**: turns resampling off. When Rack runs at 48 kHz, there is no resampling anyway.

These settings are saved with the patch.

## 6. Tips

- The most CPU-hungry engines are `chords`, `two-op-fm`, `shakers` and `modal-resonator`. The FM engine uses about 0.2 % of host CPU.
- If the banks change when the plugin is rebuilt, Rack patches already saved point to other sounds (see the rebuild instructions).

## 7. Classic engines (bank / sound)

The ids are those of `tools/data/classic_engines.txt`.

**Bank 1**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Virtual Analog | Subtractive | `virtual-analog` |
| 2 | Virtual Analog Dual | Subtractive | `virtual-analog-dual` |
| 3 | Virtual Analog Crossfade | Subtractive | `virtual-analog-crossfade` |
| 4 | Waveshaping | Digital | `waveshaping` |
| 5 | Two-op FM | FM | `two-op-fm` |
| 6 | Granular Formant | Granular | `granular-formant` |
| 7 | Harmonic Oscillator | Additive | `harmonic` |
| 8 | Wavetable | Digital | `wavetable` |

**Bank 2**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Chords | Polyphonic | `chords` |
| 2 | Speech | Vocal | `speech` |
| 3 | Speech Sounds | Vocal | `formant-speech` |
| 4 | LPC Words | Vocal | `lpc-speech` |
| 5 | Swarm | Texture | `swarm` |
| 6 | Filtered Noise | Noise | `filtered-noise` |
| 7 | Particle Noise | Noise | `particle-noise` |
| 8 | Inharmonic String | Physical | `inharmonic-string` |

**Bank 3**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Modal Resonator | Physical | `modal-resonator` |
| 2 | Analog Bass Drum | Drums | `analog-bass-drum` |
| 3 | Analog Snare | Drums | `analog-snare` |
| 4 | Analog Hi-hat | Drums | `analog-hi-hat` |
| 5 | VA + VCF | Subtractive | `virtual-analog-vcf` |
| 6 | Phase Distortion | Digital | `phase-distortion` |
| 7 | Wave Terrain | Digital | `wave-terrain` |
| 8 | String Machine | Polyphonic | `string-machine` |

**Bank 4**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Chiptune | Digital | `chiptune` |
| 2 | Natural Speech | Vocal | `natural-speech` |
| 3 | Glisson | Granular | `glisson` |
| 4 | GENDY | Stochastic | `gendy` |
| 5 | Scanned | Physical | `scanned` |
| 6 | Pulsar | Microsound | `pulsar` |
| 7 | Loopback | Feedback | `loopback` |
| 8 | Lockstep | PLL | `lockstep` |

**Bank 5**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Tapfield | Bitwise | `tapfield` |
| 2 | Phase Weave | Phase | `phase-weave` |
| 3 | Sideband Bank | Additive | `sideband-bank` |
| 4 | Attractor | Chaos | `attractor` |
| 5 | Undertow | Subharmonic | `undertow` |
| 6 | Reed Pipe | Physical | `reed-pipe` |
| 7 | Phase Flock | Coupled | `phase-flock` |
| 8 | Rulefield | Cellular | `rulefield` |

**Bank 6**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Spectral Spiral | Feedback | `spectral-spiral` |
| 2 | Z Filter | Subtractive | `z-filter` |
| 3 | Toy | Bitwise | `toy` |
| 4 | CSaw | Subtractive | `csaw` |
| 5 | Ring Mod | Digital | `ring-mod` |
| 6 | Fold | Waveshaping | `fold` |
| 7 | Buzz | Digital | `buzz` |
| 8 | Dual Sync | Subtractive | `dual-sync` |

**Bank 7**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Granular Cloud | Granular | `granular-cloud` |
| 2 | Morph | Subtractive | `morph` |
| 3 | Noise Bank | Noise | `noise-bank` |
| 4 | Particle Burst | Noise | `particle-burst` |
| 5 | Saw Square | Subtractive | `saw-square` |
| 6 | Saw Swarm | Subtractive | `saw-swarm` |
| 7 | Vowel | Vocal | `vowel` |
| 8 | Harmonics | Additive | `harmonics` |

**Bank 8**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | VOSIM | Vocal | `vosim` |
| 2 | Plucked | Physical | `plucked` |
| 3 | Blown | Physical | `blown` |
| 4 | Struck Bell | Additive | `struck-bell` |
| 5 | Struck Drum | Additive | `struck-drum` |
| 6 | Kick | Drums | `kick` |
| 7 | Snare | Drums | `snare` |
| 8 | Cymbal | Drums | `cymbal` |

**Bank 9**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Wave Scan | Wavetable | `wave-scan` |
| 2 | Wave Paraphonic | Polyphonic | `wave-paraphonic` |
| 3 | Fluted | Physical | `fluted` |
| 4 | Question Mark | Noise | `question-mark` |
| 5 | Virtual Analog Variant | Subtractive | `virtual-analog-variant` |
| 6 | Bowed | Physical | `bowed` |
| 7 | Sub Osc | Subtractive | `sub-oscillator` |
| 8 | Digital Modulation | Digital | `digital-modulation` |

**Bank 10**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Saw Comb | Feedback | `saw-comb` |
| 2 | Vowel FOF | Vocal | `vowel-fof` |
| 3 | Raw FM | FM | `raw-fm` |
| 4 | Triple | Polyphonic | `triple` |
| 5 | Bytebeat | Digital | `bytebeat` |
| 6 | Diatonic Chord | Polyphonic | `diatonic-chord` |
| 7 | Scale Stack | Polyphonic | `scale-stack` |
| 8 | Wavetable Diatonic Chord | Polyphonic | `wavetable-chord` |

**Bank 11**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Wavetable Scale Stack | Polyphonic | `wavetable-scale-stack` |
| 2 | Shakers | Percussion | `shakers` |
| 3 | Brass | Physical | `brass` |
| 4 | Helix | Chords | `helix` |
| 5 | Skins | Percussion | `skins` |
| 6 | Circuit Zaps | Percussion | `circuit-zaps` |
| 7 | Metalwork | Percussion | `metalwork` |
| 8 | Analog Clap | Drums | `clap` |

**Bank 12**

| Sound | Engine | Family | ID |
|---|---|---|---|
| 1 | Analog Percussion | Drums | `analog-percussion` |
| 2 | Freshets Formant | Formant | `freshets-formant` |
| 3 | BubbleTime | Experimental | `bubbletime` |
| 4 | ZxPhase48k | Chiptune | `zxphase48k` |
| 5 | ZxPulse48k | Chiptune | `zxpulse48k` |
| 6 | Acid | Acid | `acid` |
| 7 | Supersaw Chords | Polyphonic | `chords-supersaw` |

---

## Appendix: 4ms MetaModule

Twine also runs on the MetaModule, with the same panel and the same engines.
