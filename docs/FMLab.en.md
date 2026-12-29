# FM-LAB — User Guide

**Module: FM-LAB** · 30 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/FMLab_panel.png" alt="FM-LAB panel in VCV Rack" width="540"></p>

FM-LAB is a **complete FM synthesis voice**, designed first for **drones and evolving sounds**. Four oscillators modulate one another, then the sound goes through an overdrive, a filter and an amp.

FM synthesis has a reputation for being complicated. Here, the controls are grouped so that they stay playable:

- **eight algorithms**, drawn on the panel;
- **two modulations**, A and B, each with an envelope and a level;
- a large **BRIGHT** knob, from a pure tone to a rich one;
- **ten CV inputs** with attenuverters, to bring a sustained sound to life;
- **twelve presets** to start from.

With nothing plugged into GATE, FM-LAB sounds continuously.

FM-LAB is inspired by the FM voice of the Elektron **Digitone**. It is an independent design, neither affiliated with nor endorsed by Elektron; the name is only mentioned to credit the inspiration.

---

## Contents

1. [Quick start](#1-quick-start)
2. [Understanding A, B1, B2, C, X and Y](#2-understanding-a-b1-b2-c-x-and-y)
3. [The algorithms](#3-the-algorithms)
4. [Tone](#4-tone)
5. [Modulations A and B](#5-modulations-a-and-b)
6. [Drive and filter](#6-drive-and-filter)
7. [Amp and drones](#7-amp-and-drones)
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
2. Turn **BRIGHT**: to the left, a pure sine; to the right, an increasingly rich sound.
3. Raise the **LEVEL** of modulation **B** to about 35%, then step through the eight positions of **ALGO**.
4. Add a little **DETUNE** (10 to 20%): the sound starts to beat slowly.
5. Patch a slow LFO into the **BRIGHT** input and open the attenuverter above it.

To play notes, patch **V/OCT** and **GATE** as well.

If you get lost in the settings, start again from a [preset](#9-presets), or right-click > *Initialize*.

---

## 2. Understanding A, B1, B2, C, X and Y

**A, B1, B2 and C are four oscillators.** Depending on the algorithm, each one plays one of these roles, or both:

- **carrier**: you hear it;
- **modulator**: it distorts the sound of another oscillator, which adds harmonics.

**X and Y are two listening outputs**, not oscillators. Each algorithm sends some oscillators to X and others to Y. The **MIX** knob balances the two: fully left, you only hear X; fully right, only Y.

On the panel, the colour of each square shows its role:

| Drawing | Meaning |
|---|---|
| **orange** square | heard on X |
| **white** square | heard on Y |
| **empty** square | not heard, it only modulates |
| line | the oscillator above modulates the one below |
| small loop on the side | the oscillator FEEDBACK mainly acts on |

B1 and B2 form a group: they share the same envelope and the same LEVEL B.

---

## 3. The algorithms

<p align="center"><img src="img/FMLab_algos.png" alt="The eight algorithms drawn on the panel" width="540"></p>

This table shows what LEVEL A and LEVEL B control in each algorithm. "A → C" reads "A modulates C".

| ALGO | LEVEL A | LEVEL B | Loop | Character |
|---|---|---|---|---|
| **1** | A → C | B2 → B1 and B1 → C | A | versatile, rich |
| **2** | A → C | B2 → B1 | B2 | two independent sounds, one on X and one on Y |
| **3** | A → C, B2 and B1 | volume of B2 on X | A | organ, chords |
| **4** | A → C | B2 → B1 and B1 → A | B2 | a stack of four oscillators: hard, rumbling |
| **5** | A → C | B2 → B1, B1 → A and B2 → A | B1 | dense, textures |
| **6** | A → C and A → B1 | B2 → C and B2 → B1 | A | metal, pads |
| **7** | A → C, and volume of A on X | B2 → B1, and volume of B2 on Y | A | soft, additive |
| **8** | A → C | volume of B2 on X and of B1 on Y | B1 | separate layers |

Algorithms crossfade without a gap, so you can change them during a drone.

In algorithm 8, Y stays silent as long as LEVEL B is at 0.

---

## 4. Tone

### RATIO C, A, B1 and B2

Each ratio multiplies the note being played: at 2, the oscillator plays one octave higher; at 0.5, one octave lower.

- **Whole ratios** (1, 2, 3…): harmonic sound that stays in tune.
- **Fractional ratios** (1.25, 2.75, 3.5…), available on A: metallic or bell-like sound.
- The ratio of a **carrier** changes the note you hear; the ratio of a **modulator** mostly changes the colour.

A has 36 values (in steps of 0.25 up to 5, 0.5 up to 10, then 1 up to 16). C, B1 and B2 have 19: 0.25, 0.5, 0.75, then 1 to 16.

### HARM

At the centre, the oscillators are sines. Moving away from the centre, the wave gets gradually richer: organ, square, then sawtooth.

- **To the left**, HARM acts on **C**. You can always hear it on X.
- **To the right**, it acts on **A** and **B1**. The effect therefore depends on LEVEL A and LEVEL B.

### DETUNE

Detunes A upwards and B2 downwards.

- **From 0 to 50%**: an offset of 0 to 3 Hz, which gives a slow beating. It keeps the same speed in the low and high registers.
- **Beyond that**: an increasingly clear detuning, up to about a semitone. The sound becomes blurred, then metallic.

### FEEDBACK

The oscillator modulates itself. The effect is strong on the one that carries the loop: the sound becomes bright, then grainy at the end of the travel. It is gentler on C and on the Y carrier, which lean towards a sawtooth.

In algorithms 2, 4, 5 and 8, the loop is on B1 or B2: raise LEVEL B to get the strong effect. In 2 and 8, turn MIX towards Y as well.

### BRIGHT

Multiplies LEVEL A and LEVEL B together, from 0 to 200%. At the centre, you hear the levels as they are set. This is the knob to play live, a little like a filter cutoff.

In algorithms 3, 7 and 8, it also acts on the volume of the oscillators set by LEVEL A or LEVEL B.

---

## 5. Modulations A and B

Each modulation has a level and an envelope, restarted at the beginning of each note.

| Knob | Role |
|---|---|
| **ATTACK** | rise time, from 5 ms to 30 s |
| **DECAY** | fall time towards END, from 20 ms to 30 s |
| **END** | final level, held until the next note |
| **LEVEL** | modulation depth |

- **END at 100%** (default): the modulation stays constant after the attack.
- **Low END**: the sound is bright at the start of the note, then softens.
- **Long ATTACK**: the tone opens little by little.

The envelope runs its course even if the note is released. An LED shows where it is.

With no cable in GATE, the envelopes are ignored: the modulations stay at their LEVEL.

---

## 6. Drive and filter

The overdrive comes **before** the filter, so you can saturate heavily and then soften the result.

| Knob | Role |
|---|---|
| **DRIVE** | warm saturation, at a roughly constant volume. At 0, the sound is untouched. |
| **CUTOFF** | cutoff frequency, from 20 Hz to 20 kHz |
| **RES** | resonance |
| **TYPE** | **LP24** (24 dB/octave low-pass), **LP12** (gentler) or **HP12** (high-pass) |
| **ENV** | envelope effect on the cutoff, ±8 octaves |
| **ATTACK**, **DECAY** | filter envelope times. It always returns to CUTOFF. |

In low-pass mode, CUTOFF fully right takes the filter out of the path: the sound is not changed.

By default, the cutoff follows the note at 50%. You can change this in the [context menu](#11-context-menu).

---

## 7. Amp and drones

| Knob | Role |
|---|---|
| **ATTACK** | from 5 ms to 30 s |
| **DECAY** | fall towards SUSTAIN, from 20 ms to 30 s |
| **SUSTAIN** | held level |
| **RELEASE** | fade-out, from 50 ms to 30 s, then **∞** at the end stop |

There are two ways to hold a drone:

- **With no cable in GATE**: the sound is permanent. V/OCT changes the note.
- **With GATE and RELEASE on ∞**: the first note starts the drone, which stays on after the key is released. The following notes change the pitch and restart the A, B and filter envelopes, without interrupting the sound.

To stop a drone held by ∞, turn RELEASE down: it fades out at the speed you choose.

---

## 8. Inputs and outputs

### Inputs

| Input | Role |
|---|---|
| **V/OCT** | pitch, 1 V per octave. 0 V gives C4, shifted by **OCTAVE** and **TUNE** (±6 semitones). |
| **GATE** | triggers notes above 1 V. With no cable, the sound is permanent. |
| **VEL** | velocity from 0 to 10 V: volume and, more lightly, brightness |
| ten **CV** inputs | added to the knob of the same name, according to their attenuverter |

With the attenuverter at the centre, the CV has no effect; to the left, it is inverted. Fully open, ±5 V covers half of the knob's travel on each side, except CUTOFF, which follows 1 octave per volt.

| CV | Idea for a drone |
|---|---|
| **BRIGHT** | the main movement, with a very slow LFO |
| **LEVEL A**, **LEVEL B** | two LFOs at different speeds: the tone almost never repeats |
| **RATIO A** | changes the tone in steps; ideal with a sequencer. Fully open, 1 V moves 3 to 4 steps. |
| **HARM** | transforms the waveform |
| **DETUNE** | speeds up and slows down the beating |
| **FEEDBACK** | from a pure tone to grain |
| **MIX** | moves from one carrier to the other |
| **DRIVE** | makes the saturation breathe |
| **CUTOFF** | makes the filter breathe |

### Outputs

| Output | Content |
|---|---|
| **OUT** | the complete sound: MIX, drive, filter and amp |
| **X**, **Y** | each carrier alone, after the amp, without drive or filter |

The OUT LED turns red when the output limiter is working.

---

## 9. Presets

Right-click the module > *Preset*.

| Preset | Character |
|---|---|
| **Dark Breath** | dark drone, slightly saturated |
| **Slow Choir** | soft, almost vocal pad |
| **Glass Organ** | clear organ |
| **Iron Wind** | metallic, unstable drone |
| **Deep Rumble** | very low rumble |
| **Warm Fifths** | warm pad on a fifth |
| **Hollow Pipes** | pipes, hollow sound |
| **Noise Tide** | grainy tide, slow filter opening |
| **Opening Pad** | pad whose tone opens on each note |
| **Bowed Metal** | bowed metal |
| **Solid Bass** | round bass, short notes |
| **Soft Keys** | soft electric keys |

Dark Breath, Iron Wind, Deep Rumble and Noise Tide have RELEASE on ∞: after the first note, they stay on.

In every preset, the attenuverters of BRIGHT, LEVEL A, LEVEL B, DRIVE and CUTOFF are already partly open. Patch a slow LFO into one of these inputs and the sound moves at once.

**Saving your sounds**: right-click > *Preset* > *Save as*. They then appear in the same menu.

---

## 10. Recipes

### A drone that evolves by itself
1. Start from the **Dark Breath** preset, with no cable in GATE.
2. Patch three very slow LFOs (10 to 40 seconds per cycle, at different speeds) into **LEVEL A**, **LEVEL B** and **CUTOFF**.
3. Set the amount with the attenuverters. Finish with a long reverb.

### A stereo drone
Choose algorithm **2** or **6**, with a little DETUNE. Send **X** to the left and **Y** to the right of your mixer, through two different filters or effects.

### A line of connected notes
Patch V/OCT and GATE, set **RELEASE** to ∞, then use an ATTACK of 1 to 3 s on modulations A and B, with END around 30%. Each note changes the pitch and reopens the tone, with no silence.

### One tone per step
Patch a CV track from a sequencer into **RATIO A** and open its attenuverter. The tone changes on every step, and the note does not move if A is a modulator (empty square).

### A bass
Start from **Solid Bass**. Shorten the DECAY of the modulations for more snap, raise DRIVE for more body.

---

## 11. Context menu

| Option | Choices |
|---|---|
| **Filter key tracking** | how much the filter follows the note: 0, 50 (default) or 100% |
| **Phase on a new note** | *Reset if the sound was off* (default): identical attacks, no click on a held note; *Always free*: slightly different attacks each time |
| **Quality** | *HQ* (default), cleaner in the high register, or *Eco (MetaModule)*, lighter |

---

## 12. Troubleshooting

| Problem | What to check |
|---|---|
| No sound | A cable in GATE with no note, or SUSTAIN at 0. In algorithm 8 with MIX towards Y, raise LEVEL B. |
| The sound never stops | Nothing is plugged into GATE, or RELEASE is on ∞. |
| LEVEL B changes nothing | In algorithm 2, LEVEL B only acts on Y: turn MIX towards Y. Also check that END B is not at 0. |
| HARM is hard to hear | To the right, LEVEL A or LEVEL B must be raised. |
| FEEDBACK is hard to hear | Raise the LEVEL of the oscillator that carries the loop (see [the algorithms](#3-the-algorithms)). |
| The sound is out of tune | Set RATIO C back to 1 and keep DETUNE below 50%. |
| The sound is too harsh | Turn down BRIGHT, then CUTOFF. |

---

## 13. Specifications

- Monophonic voice. Only the first channel of a polyphonic cable is read.
- Nominal level ±5 V, softly limited above 8.5 V on OUT.
- 2x oversampling in HQ quality, for sample rates up to 80 kHz.
- Processor: about 1% of a core on a recent PC.

---

## Appendix: 4ms MetaModule

FM-LAB works the same way on the MetaModule: same panel, same settings, same algorithms.

<p align="center"><img src="img/FMLab_mm_module.png" alt="FM-LAB on the MetaModule screen" width="342"></p>

- **Presets**: open the module's action menu, then **Presets**. The twelve factory presets load from there. To keep your own settings, save the patch.
- **Quality**: the module starts in **Eco**, which is lighter on the processor. A patch made in VCV Rack with the default quality also opens in Eco.
- **The MetaModule's 12 knobs**: a good choice for drones is BRIGHT, ALGO, RATIO A, RATIO B1, HARM, DETUNE, FEEDBACK, MIX, LEVEL A, LEVEL B, DRIVE and CUTOFF.
- **With a sequencer or keyboard**: remember RELEASE on ∞ to keep the sound going between notes.
