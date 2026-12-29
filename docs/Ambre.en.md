# AMBRE — User Guide

**Module: Ambre** · 32 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Ambre_panel.png" alt="Ambre panel in VCV Rack" width="576"></p>

Ambre is a **complete synthesizer voice** with an analog-style sound. Two oscillators are mixed, then the sound goes through a filter, a drive and an amp.

What sets it apart:

- a **continuous** waveform: a single knob goes from sine to pulse, without a jump;
- **FM both ways**: each oscillator can modulate the other, without a cable;
- one **sub-oscillator** per oscillator, with a setting tuned to a fifth;
- a filter with **eight types**, and a drive placed inside or after it;
- **nine CV inputs** with attenuverters;
- **fourteen presets** to start from.

With nothing plugged into GATE, Ambre sounds continuously: the starting point of a drone.

Ambre is inspired by a voice of the Elektron **Analog Four**. It is an independent design, neither affiliated with nor endorsed by Elektron; the name is only mentioned to credit the inspiration.

---

## Contents

1. [Quick start](#1-quick-start)
2. [The oscillators](#2-the-oscillators)
3. [FM](#3-fm)
4. [Levels and noise](#4-levels-and-noise)
5. [The filter](#5-the-filter)
6. [The envelopes](#6-the-envelopes)
7. [Holding a drone](#7-holding-a-drone)
8. [Inputs and outputs](#8-inputs-and-outputs)
9. [Presets](#9-presets)
10. [Recipes](#10-recipes)
11. [Context menu](#11-context-menu)
12. [Troubleshooting](#12-troubleshooting)
13. [Specifications](#13-specifications)
14. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch **OUT** to your mixer. The sound is sustained straight away, because nothing is plugged into GATE.
2. Set **OCT** to −2 on both oscillators.
3. Turn **WAVE**: sine on the left, sawtooth in the centre, pulse on the right.
4. Turn **CUTOFF** down: the sound gets darker. Raise **RES** a little.
5. Slowly raise **FM 2 > 1**: the tone of oscillator 1 gets richer.
6. Patch a slow LFO into the **WAVE 1** input and open the attenuverter above it.

To play notes, patch **V/OCT** and **GATE** as well.

If you get lost in the settings, start again from a [preset](#9-presets), or right-click > *Initialize*.

---

## 2. The oscillators

The OSC 1 and OSC 2 sections are identical.

### Pitch

| Control | Role |
|---|---|
| **OCT** | octave, from −3 to +3. At 0, a voltage of 0 V plays C4. |
| **TUNE** | ±12 semitones, in steps |
| **FINE** | fine tuning, ±1 semitone. FINE 2 starts at +3 cents, which gives a slight beating. |
| **KBT** | keyboard tracking. Up (ON), the oscillator follows V/OCT; down, its pitch stays fixed. |

### WAVE: the waveform

The knob goes through five waveforms, drawn around it. Between two drawings, you get a true in-between shape.

| Position | Waveform | Character |
|---|---|---|
| 0% | **sine** | pure, ideal for FM |
| 25% | **triangle** | soft |
| 50% | **sawtooth** (default) | rich and bright |
| 75% | **sloped pulse** | biting |
| 100% | **pulse** | hollow; a square to start with |

### SHAPE: bending the waveform

SHAPE has no knob. It is controlled by the **SHAPE 1** and **SHAPE 2** inputs, and by the **> SHAPE** knob of the filter envelope. At rest, each waveform keeps its classic shape (middle row):

<p align="center"><img src="img/Ambre_waves.png" alt="The five waveforms of Ambre, for three values of SHAPE" width="580"></p>

- **Sine and triangle**: the wave leans to one side or the other and gets brighter.
- **Sawtooth**: a second sawtooth moves against the first one. With an LFO, it sounds like several oscillators.
- **Pulses**: the width changes. This is classic pulse width modulation (PWM).

A slow LFO into SHAPE 1 or SHAPE 2 is enough to bring a sustained sound to life.

### SUB: the sub-oscillator

| Position | Added sound |
|---|---|
| **OFF** | none |
| **−1** | square, one octave down |
| **−2** | square, two octaves down |
| **−2P** | narrow pulse, two octaves down |
| **−5TH** | pulse, a **fifth** down |

The sub is not affected by WAVE, SHAPE or FM: it keeps the note steady, even when the tone turns chaotic. Its volume is set by **SUB 1** and **SUB 2** in the LEVELS section.

---

## 3. FM

- **FM 2 > 1**: oscillator 2 modulates oscillator 1.
- **FM 1 > 2**: oscillator 1 modulates oscillator 2.

FM changes the tone, but **the note stays in tune**.

- **From 10 to 40%** with sines or triangles: soft, round sounds, close to an electric piano or an organ.
- **Above that**: bright, then metallic sounds.
- **Interval between the two pitches**: an octave or a fifth gives a harmonic sound. Any other interval leans towards bells or metal.
- **Both FMs together**: the oscillators answer each other. The sound becomes complex, then chaotic. Raise the second one very slowly.

The level of an oscillator has no effect on FM. With OSC 2 at 0, you no longer hear oscillator 2, but it still modulates oscillator 1.

---

## 4. Levels and noise

| Control | Role |
|---|---|
| **OSC 1**, **OSC 2** | level of the oscillators. Above three quarters, they push the filter towards saturation. |
| **SUB 1**, **SUB 2** | level of the sub-oscillators. No effect when SUB is OFF. |
| **NOISE** | noise level |
| **COLOR** | noise color |
| **VOLUME** | overall volume, at the output. It does not change the tone. |

**COLOR** does more than filtering:

- **centre**: white noise;
- **to the left**: pink, then red noise, darker and darker. A breath or a rumble.
- **to the right**: the noise is sampled more and more slowly. It turns grainy, then crackles like an old video game.

---

## 5. The filter

| Knob | Role |
|---|---|
| **CUTOFF** | cutoff frequency, from 20 Hz to 20 kHz |
| **RES** | resonance. On LP24, the filter starts to whistle by itself at the end of the travel. |
| **TYPE** | filter type, see below |
| **DRIVE** | saturation. None at the centre. |
| **KEY** | how much the filter follows the note, from 0 to 200%. At 100%, the cutoff follows the keyboard exactly. |
| **ENV** | effect of the filter envelope on the cutoff, up to ±8 octaves |

| TYPE | Effect |
|---|---|
| **LP24** | 24 dB/octave low-pass, the most "synth-like"; well suited to basses |
| **LP12**, **LP6** | gentler low-pass |
| **BP** | band-pass: keeps the area around CUTOFF |
| **HP6**, **HP12** | high-pass: removes the low end |
| **NOTCH** | digs a hole at CUTOFF; beautiful with slow modulation |
| **PEAK** | boosts the area around CUTOFF as RES goes up |

You can change TYPE while a sound is held: the types crossfade without a click.

**DRIVE** has two different saturations:

- **to the left**, a soft saturation **inside** the filter, which thickens the sound;
- **to the right**, clipping **after** the filter, more aggressive.

The volume stays roughly constant in both cases.

---

## 6. The envelopes

Row **F** drives the filter, row **A** drives the amp. An LED shows the position of each one.

| Knob | Role |
|---|---|
| **ATTACK** | rise time, from 1 ms to 30 s |
| **DECAY** | time to fall to SUSTAIN, from 5 ms to 30 s |
| **SUSTAIN** | held level |
| **RELEASE** | fade-out time, from 5 ms to 30 s. On row A, the right end stop is **∞**. |
| **CURVE F + A** | curve of both envelopes: even on the left, fast then slow on the right |

The filter envelope acts on three things, positively or negatively:

- the **cutoff**, with the **ENV** knob of the FILTER section;
- the **waveform** of both oscillators, with **> WAVE**;
- their **shape**, with **> SHAPE**.

---

## 7. Holding a drone

There are two ways to hold a sound:

- **No cable in GATE**: the sound is permanent. V/OCT changes the note.
- **With GATE, and RELEASE on row A set to ∞**: the first note starts the drone, which stays on once the key is released. To stop it, turn RELEASE down.

**Tip.** With no cable in GATE, the filter envelope stays at its **SUSTAIN** level. Raise SUSTAIN on row F: **> SHAPE** then becomes a manual SHAPE control for both oscillators.

---

## 8. Inputs and outputs

### Inputs

| Input | Role |
|---|---|
| **V/OCT** | pitch, 1 V per octave |
| **GATE** | triggers both envelopes above 1 V. With no cable, the sound is permanent. |
| **VEL** | velocity, from 0 to 10 V: volume of the note |
| nine **CVs** | added to the control of the same name, scaled by their attenuverter |

With the attenuverter at the centre, the CV has no effect; to the left, it is inverted. Fully open, ±5 V covers half of the knob travel on each side, except for CUTOFF, which follows 1 octave per volt. For SHAPE, ±5 V covers the whole range.

| CV | Idea |
|---|---|
| **WAVE 1**, **WAVE 2** | two slow LFOs at different speeds: the tone almost never repeats |
| **SHAPE 1**, **SHAPE 2** | PWM, ensemble effect |
| **FM 2 > 1**, **FM 1 > 2** | from pure to metallic; an envelope gives a bright attack |
| **CUTOFF** | makes the filter breathe |
| **FILT ENV** | depth of the filter envelope: accents, notes more or less open. Patch velocity here for expressive playing. |
| **DRIVE** | makes the saturation rise and fall |

WAVE and SHAPE also accept an audio signal.

### Outputs

| Output | Content |
|---|---|
| **OUT** | the complete sound |
| **OSC 1**, **OSC 2** | each oscillator with its sub, **before** the OSC levels, the filter and the amp: they sound all the time |
| **ENV F** | filter envelope, from 0 to 10 V, to modulate another module |

The OUT LED turns red when the output limiter is active.

---

## 9. Presets

Right-click the module > *Preset*.

| Preset | Character |
|---|---|
| **Amber Glow** | warm, low drone, slightly saturated |
| **Soft Bloom** | gentle FM, the tone slowly undulates |
| **Slow Tide** | cross FM between two sines, a fifth apart |
| **Deep Hum** | very low, thick hum |
| **Hollow Fifths** | hollow fifths, close to an organ |
| **Iron Veil** | veiled metallic drone, inharmonic |
| **Far Storm** | distant storm: rumble and red noise |
| **Notch Drift** | pad hollowed out by a moving NOTCH filter |
| **Minor Haze** | full minor chord, as a pad |
| **Opening Pad** | pad that opens up on each note |
| **Acid Line** | acid bass, short notes |
| **Round Bass** | round bass, with a sub |
| **Soft Keys** | soft electric keyboard |
| **Glass Drops** | glass drops, long fades |

The first eight are drones. They sound with no cable in GATE. With a cable, their RELEASE on ∞ keeps them going after the first note, and the filter envelope moves the tone on each new note.

In every preset, the attenuverters are already partly open. Patch a slow LFO into one of the CV inputs: the sound moves straight away.

**Saving your own sounds**: right-click > *Preset* > *Save as*. They then appear in the same menu.

---

## 10. Recipes

Start each one from an initialized module (right-click > *Initialize*).

### Gentle FM
Set **WAVE 1** and **WAVE 2** to the triangle (25%), **OCT 1** to −2, **OCT 2** to −1 and the **OSC 2** level to 0. Raise **FM 2 > 1** to about 40%. Patch a very slow LFO into the FM 2 > 1 input: the sound opens and closes.

### An acid bass
1. Patch V/OCT and GATE from a sequencer. Set **OCT 1** to −2, **WAVE 1** to 75% and **OSC 2** to 0.
2. Filter: LP24, **CUTOFF** around 200 Hz, **RES** at 80%, **ENV** at +40%, **DRIVE** at +30%.
3. Row F: **DECAY** around 250 ms. Row A: **SUSTAIN** at 70%, **RELEASE** at 50 ms.
4. Turn CUTOFF while the sequence plays.

### A drone that evolves by itself
With no cable in GATE, set **OCT 1** to −2, **OCT 2** to −1, the **SUB** selector of OSC 1 to −1 and **CUTOFF** to about 900 Hz. Patch four very slow LFOs, at different speeds, into **WAVE 1**, **WAVE 2**, **SHAPE 1** and **CUTOFF**. Open their attenuverters between a quarter and a half.

### A cross FM drone
Set both **WAVE** knobs to the sine, both **OCT** knobs to −2, **TUNE 2** to +7 and the SUB selector of OSC 1 to −1. Raise **FM 2 > 1** to about 30%, then **FM 1 > 2** to between 10 and 35%. Soften with LP12 and CUTOFF around 1 kHz.

### A minor chord from a single module
Set **TUNE 1** to +7 with its SUB selector on **−5TH**, and **TUNE 2** to +3. You hear the root (the sub), the fifth and the minor third. With TUNE 2 on +4, the chord becomes major. Raise SUB 1 to balance it.

### A stereo drone
Send **OSC 1** to the left and **OSC 2** to the right of your mixer, each one **through an external filter**. These outputs are raw: without a filter, their high end can be heard as a constant buzz.

---

## 11. Context menu

| Option | Choices |
|---|---|
| **WAVE knobs** | *Continuous* (default) or *Stepped*: the knob jumps from one of the five waveforms to the next |
| **Envelopes restart** | on each new note, the envelope starts from its present value (*From the current level*, default) or from zero (*From zero*), for identical attacks |
| **Analog drift** | slight tuning instability, separate for each oscillator: *Off*, *Light* (default) or *Strong* |
| **Quality** | *HQ* (default), cleaner in the high register, or *Eco (MetaModule)*, lighter |

**Randomize** (Rack menu) changes the tone, but not the tuning, the overall volume, the amp envelope, CUTOFF or TYPE.

---

## 12. Troubleshooting

| Problem | What to check |
|---|---|
| No sound | A cable in GATE with no note, SUSTAIN on row A at 0, or CUTOFF too low. |
| The sound never stops | Nothing is plugged into GATE, or RELEASE on row A is on ∞. |
| Opening an attenuverter changes nothing | It only acts with a cable in the input below it. |
| ENV, > WAVE or > SHAPE do nothing | With no cable in GATE, raise SUSTAIN on row F. |
| SUB 1 or SUB 2 does nothing | The SUB selector of the oscillator is OFF. |
| An oscillator does not follow the note | Its KBT switch is down. |
| The two oscillators beat | That is FINE 2, at +3 cents by default: set it to 0. For perfectly fixed tuning, also set *Analog drift* to *Off*. |
| High-pitched whistle | RES is too high: on LP24, the filter oscillates at the end of the travel. |

---

## 13. Specifications

- Monophonic voice. Only the first channel of a polyphonic cable is read.
- Nominal level ±5 V, softly limited above 8.5 V.
- 2x oversampling in HQ quality, for sample rates up to 80 kHz.
- Processor: about 1 to 1.5% of a core on a recent PC.

---

## Appendix: 4ms MetaModule

Ambre has the same panel and the same settings on the MetaModule.

<p align="center"><img src="img/Ambre_mm_module.png" alt="Ambre on the MetaModule screen" width="303"></p>

- **Presets**: open the module's action menu, then **Presets**. The fourteen factory presets load from there. To keep your own settings, save the patch.
- **Quality**: the module starts in **Eco**, which is lighter on the processor. A patch made in VCV Rack with the default quality also opens in Eco.
- **The MetaModule's 12 knobs**: a good choice is WAVE 1, WAVE 2, FM 2 > 1, FM 1 > 2, FINE 2, the SUB 1 and SUB 2 levels, CUTOFF, RES, ENV, DRIVE and VOLUME.
- **With a sequencer or keyboard**: remember RELEASE on ∞ to keep the sound going between notes.
