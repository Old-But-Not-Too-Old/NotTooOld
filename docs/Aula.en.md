# AULA — User Guide

**Module: AULA** · 24 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo · version 0.1

<p align="center"><img src="img/Aula_panel.png" alt="AULA panel in VCV Rack" width="432"></p>

AULA is a 24 HP algorithmic stereo reverb. It offers six spaces, from small rooms to plates and ambient washes. Every control can be modulated by CV, the tail can be frozen with Freeze, and the pre-delay can lock to a clock.

---

## Contents

1. [Quick start](#1-quick-start)
2. [Panel overview](#2-panel-overview)
3. [The six modes](#3-the-six-modes)
4. [Main controls](#4-main-controls)
5. [Colour controls](#5-colour-controls)
6. [Freeze and Clear](#6-freeze-and-clear)
7. [Clock and sync](#7-clock-and-sync)
8. [Inputs, outputs and CV](#8-inputs-outputs-and-cv)
9. [Context menu](#9-context-menu)
10. [Patch ideas](#10-patch-ideas)
11. [Technical specifications](#11-technical-specifications)
12. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch your source into **IN L**. For a stereo source, use **IN R** as well. With no cable, IN R takes the signal from IN L.
2. Patch **OUT L** and **OUT R** to your mixer or audio interface.
3. Choose a space with the **MODE** knob: the matching LED lights up.
4. Set **MIX** (35 % by default), then **DECAY** for the length of the tail and **SIZE** for the size of the space.

If AULA sits on an effect bus (send/return), set **MIX** to 100 %.

---

## 2. Panel overview

The panel reads from top to bottom, in three areas.

| Area | Location | Content |
| --- | --- | --- |
| **The sound** | Top | MODE and its 6 LEDs, MIX, DECAY, SIZE, PRE-DELAY, clock LED (CLK), CLEAR button |
| **The colour** | Middle | EARLY SIZE, EARLY/LATE, DIFFUSION, MOD RATE, MOD DEPTH, WIDTH, LOW CUT, HIGH CUT, BASS MULT, HIGH DAMP, CROSSOVER, FREEZE button |
| **The patch** | Bottom | 15 attenuverters above their 15 CV jacks, then the input/output row: IN L, IN R, MODE, FRZ, CLR, CLK, OUT L, OUT R |

The abbreviated labels of the patch area correspond to these controls:

| Label | Control | Label | Control |
| --- | --- | --- | --- |
| MIX | Mix | DPTH | Mod Depth |
| DCY | Decay | WDTH | Width |
| SIZE | Size | LO | Low Cut |
| PRE | Pre-delay | HI | High Cut |
| E.SZ | Early Size | BASS | Bass Mult |
| E/L | Early/Late | DAMP | High Damp |
| DIFF | Diffusion | XOVR | Crossover |
| RATE | Mod Rate | | |

---

## 3. The six modes

| Mode | Character | Early reflections | Typical use |
| --- | --- | --- | --- |
| **Room** | Realistic room, pronounced reflections | Short and strong | Drums, close vocals, discreet sense of space |
| **Chamber** | Dense echo chamber | Discreet | Vocals, strings, vintage studio ambience |
| **Hall** | Large space, slow build-up | Spaced out | Pads, piano, orchestral |
| **Plate Bright** | Bright plate, immediate attack | Very weak | Snare, lead vocals |
| **Plate Dark** | Warm plate, softened highs | Very weak | Aggressive synths, guitars |
| **Ambient** | Wide, very smooth wash, stronger modulation | Medium | Drones, textures, generative music |

The Room, Chamber, Hall and Ambient modes are built on a network of 8 feedback delay lines (4 in Eco quality). The two Plate modes use a ring plate structure. In Plate Dark, the highs above 2.5 kHz die away twice as fast.

**Changing mode**: the reverb fades out in 25 ms, empties, then comes back in 25 ms with the new space. The current tail is therefore cut. The dry signal is never interrupted. The mode LED lights up once the change is done.

---

## 4. Main controls

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **MIX** | 0 to 100 % | 35 % | Dry/reverb balance, at constant power: the perceived level stays stable over the whole travel. |
| **DECAY** | 0.1 to 30 s | 1.8 s | Time for the tail to drop by 60 dB, at mid frequencies. |
| **SIZE** | 0 to 100 % | 50 % | Size of the space (length of the delay lines). |
| **PRE-DELAY** | 0 to 500 ms | 10 ms | Delay before the reverb starts. With a clock patched, the knob chooses a rhythmic division (see section 7). |

**About SIZE**: the size follows the knob smoothly, with about 100 ms of smoothing. Turning SIZE while the tail is ringing makes its pitch glide, an effect you can use while playing. Very small sizes in Room mode can sound metallic.

**About DECAY**: the reverb level rises with the length of the tail. With a DECAY of several tens of seconds, lower MIX or the input level.

---

## 5. Colour controls

### Early reflections

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **EARLY SIZE** | 0 to 100 % | 50 % | Spacing of the first reflections: from very tight at 30 % of their nominal duration, up to 150 %. |
| **EARLY/LATE** | 0 to 100 % | 50 % | 0 % = early reflections only, 100 % = tail only, 50 % = both equally. |

### Density and movement

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **DIFFUSION** | 0 to 100 % | 70 % | Density of the attack. Low: distinct echoes. High: smooth, diffuse attack. |
| **MOD RATE** | 0.05 to 5 Hz | 0.5 Hz | Speed of the internal modulation. |
| **MOD DEPTH** | 0 to 100 % | 25 % | Amplitude of the modulation (up to ±2 ms, ±3 ms in Ambient). Softens resonances; too much gives a chorus effect. |
| **WIDTH** | 0 to 200 % | 100 % | Stereo width of the reverb. 0 % = mono, 100 % = natural, 200 % = widened. The dry signal is not affected. |

### Input filters

These filters act on the signal that goes into the reverb, not on the dry signal.

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **LOW CUT** | 20 Hz to 1 kHz | 80 Hz | Removes the low end before the reverb, to avoid a muddy tail. 12 dB/oct slope. |
| **HIGH CUT** | 1 to 20 kHz | 12 kHz | Removes the highs before the reverb. 12 dB/oct slope. In Eco quality, it is capped at 9.6 kHz (at 48 kHz). |

### Tail damping

These three controls shape how the tail dies away depending on frequency. CROSSOVER sets the boundary between lows and highs.

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **CROSSOVER** | 100 Hz to 8 kHz | 800 Hz | Split frequency between the two bands. |
| **BASS MULT** | 0.5× to 2× | 1× | Multiplies DECAY below the crossover. 2× = lows twice as long; 0.5× = shorter lows. |
| **HIGH DAMP** | 0 to 100 % | 40 % | Shortens the tail above the crossover: at 100 %, the highs last 10 % of DECAY. |

**Example**: with a DECAY of 4 s, a BASS MULT of 1.5× and a HIGH DAMP of 50 %, the lows last 6 s and the highs 2.2 s.

---

## 6. Freeze and Clear

### Freeze

**FREEZE** freezes the reverb: the tail rings indefinitely without dying away.

- The reverb input is cut by a 20 ms fade: what you play afterwards passes through dry, without adding to the frozen wash.
- Damping and modulation are suspended, so that the wash stays stable.
- The **button** and the **FRZ input** add up: freeze is on if either one is. The button LED lights up in both cases.
- By default, the FRZ input works as a **gate**: freeze lasts as long as the voltage stays high (above 1 V; it goes low again below 0.1 V).
- In the menu, **Freeze input toggles** changes this behaviour: each pulse then flips the freeze state. This state is saved with the patch.

The controls stay active during freeze: changing MIX, WIDTH or EARLY/LATE acts on the frozen wash.

### Clear

**CLEAR** (button or pulse on the **CLR** input) empties the reverb:

1. the reverb output fades out in 5 ms;
2. the internal memories are erased gradually, in a few tens of milliseconds;
3. the reverb comes back in 5 ms, empty.

The button LED stays lit during the operation. The dry signal keeps passing through. Clear is useful to cut a long tail or a freeze dead, on a downbeat for example.

---

## 7. Clock and sync

Patch a clock (one pulse per beat) into the **CLK** input. The **CLK** LED flashes at every pulse received.

**Detection**: AULA measures the interval between two rising edges and averages the last three. Accepted intervals range from 5 ms to 2 s. With no pulse for 2 seconds, AULA returns to free pre-delay.

**Synced pre-delay**: as long as the clock is active, the PRE-DELAY knob chooses one of these ten divisions, from the minimum to the maximum of its travel:

| 1/32 | 1/16T | 1/16 | 1/8T | 1/8 | 1/8. | 1/4 | 1/4. | 1/2 | 1/1 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |

The knob tooltip shows the selected division. The pre-delay stays capped at 500 ms. At 120 BPM, a quarter note lasts exactly 500 ms, and any longer division is brought back to that value.

**Synced modulation**: the **Sync mod rate to clock** menu option locks the modulation to the clock, with one cycle every 1, 2, 4 or 8 beats. The MOD RATE knob is then ignored while the clock is active.

---

## 8. Inputs, outputs and CV

### Audio

| Jack | Level | Behaviour |
| --- | --- | --- |
| **IN L** | ±5 V nominal | Left input, or mono if IN R is free |
| **IN R** | ±5 V nominal | Takes IN L when no cable is patched |
| **OUT L / OUT R** | ±5 V nominal | Soft saturation above ±5 V, ceiling at ±10 V |

Any DC component present at the input is removed before the reverb (5 Hz filter). In Rack's bypass mode, the inputs go straight to the outputs.

### Control CVs

Each of the 15 continuous controls has a CV jack and an attenuverter.

- The expected CV is **±5 V**.
- The attenuverter goes from **−100 % to +100 %**; at the centre (0 %), the CV has no effect.
- The final value is: **knob position + CV ÷ 5 V × attenuverter**, as a fraction of the knob travel, then limited to the ends.
- With the attenuverter at 100 %, +5 V adds a full knob travel and −5 V removes one.

The CV follows the same curve as the knob. On DECAY for example, +1 V with the attenuverter at 100 % adds one fifth of the travel, i.e. a factor of about 3.1 on the decay time.

### Controls

| Jack | Signal | Effect |
| --- | --- | --- |
| **MODE** | 0 to 10 V | Adds one mode every 1.67 V to the position of the MODE knob, without going past Ambient. Knob on Room: 0 V = Room, 5 V = Plate Bright, 10 V = Ambient. |
| **FRZ** | Gate (1 V threshold) | Freeze while the gate is high, or toggle on each pulse (see section 6). |
| **CLR** | Trigger (1 V threshold) | Empties the reverb. |
| **CLK** | Pulses (1 V threshold) | Clock for synced pre-delay and modulation. |

The FRZ and CLR inputs are read every 16 samples: pulses must last at least 0.5 ms (1 ms is a safe standard). The CLK input is read at every sample.

---

## 9. Context menu

Right-click on the module.

| Option | Choice | Effect |
| --- | --- | --- |
| **Quality** | Eco (MetaModule), Standard, High | Quality level and CPU cost (see below). Changing quality empties the reverb. |
| **Freeze input toggles** | Checked / unchecked | The FRZ input flips the freeze state on each pulse, instead of following a gate. |
| **Sync mod rate to clock** | Off, 1, 2, 4, 8 beats | Locks the modulation to the clock. |
| **Input pad -6 dB** | Checked / unchecked | Halves the input level, for very hot sources. |

These options are saved with the patch.

### Quality levels

| Quality | Delay lines | Modulation | Particularity | Default |
| --- | --- | --- | --- | --- |
| **Eco** | 4 | 2 lines | Tail computed at half rate; reverb bandwidth limited to around 10 kHz | — |
| **Standard** | 8 | 4 lines | — | Yes |
| **High** | 8 | 8 lines, finer interpolation | Smoothest modulation | — |

In Eco, the early reflections use 8 taps instead of 16.

---

## 10. Patch ideas

**Rhythmic frozen wash** — Send a chord into AULA (Hall or Ambient mode, long DECAY). Patch a slow gate into FRZ: each gate freezes the chord of the moment. Play over it dry, and trigger CLR at the end of the phrase.

**Rhythmic pre-delay** — Patch your sequencer's clock into CLK and set PRE-DELAY to 1/8. On a snare in Plate Bright, the attack of the reverb lands on an offset sixteenth.

**Breathing space** — A slow LFO into the SIZE CV (attenuverter at 20 %) gently varies the pitch of the tail: an effect close to a tape chorus.

**Scene changes** — A step sequencer into the MODE jack moves from Room to Hall as the sections of the piece go by. Each change cuts the previous tail: place them at the start of phrases.

**Long, dark tail** — Plate Dark mode, DECAY 10 s, BASS MULT 0.7×, HIGH DAMP 70 %: a long tail that masks neither the lows nor the highs of the mix.

**Manual ducking** — Send an inverted kick drum envelope into the MIX CV (negative attenuverter): the reverb ducks at each hit and comes back up in between.

---

## 11. Technical specifications

| Item | Value |
| --- | --- |
| Format | 24 HP, stereo |
| Platforms | VCV Rack 2 (Windows, macOS Intel and ARM, Linux) |
| Sample rates | 44.1 to 192 kHz; the sound stays the same whatever the setting |
| Audio levels | ±5 V nominal at input and output; soft saturation up to ±10 V |
| Jacks | 23: 2 audio inputs, 2 audio outputs, 15 CV inputs, 4 control inputs |
| Modes | 6 (Room, Chamber, Hall, Plate Bright, Plate Dark, Ambient) |
| Decay | 0.1 to 30 s, accuracy ±10 % at mid frequencies |
| Pre-delay | 0 to 500 ms, or 10 clock divisions |
| Mode change | 25 ms fade-out, flush, 25 ms fade-in |
| Control smoothing | 10 ms (Size: 100 ms, pre-delay: 20 ms) |
| Memory | About 1.1 MB per instance at 48 kHz, 4.6 MB at 192 kHz |
| License | GPL-3.0 or later |

---

## Appendix: 4ms MetaModule

On the MetaModule, the context menu is reached through the module menu.

- **Eco** quality is selected by default: it is designed to leave room for the rest of the patch on the MetaModule's processor.
- Plan for one or two instances of AULA per patch. A reverb remains one of the most CPU-hungry modules.
- If you hear crackles, go back to Eco or remove an instance.
- The 12 knobs of the MetaModule can be assigned to any AULA control, attenuverters included.
- A patch prepared in VCV Rack keeps its options (quality, freeze mode, sync) when moved to the MetaModule.
