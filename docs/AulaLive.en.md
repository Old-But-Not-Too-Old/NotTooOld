# AULA LIVE — User Guide

**Module: AULA Live** · 10 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo · version 0.1

<p align="center"><img src="img/AulaLive_panel.png" alt="AULA Live panel in VCV Rack" width="180"></p>

AULA Live is an **algorithmic stereo reverb** designed for live playing. It fits in 10 HP, with six knobs and ten jacks:

- four spaces, **Room**, **Hall**, **Plate** and **Ambient**, each with its own internal settings, chosen to sound right without further tweaking;
- a tail adjustable from 0.1 to 30 s and a modulatable room size;
- a single knob, **COLOR**, that tints the reverb from warmest to brightest without changing its level;
- tail freezing (**FREEZE**) and instant clearing (**CLEAR**), controllable by gate and trigger.

---

## Contents

1. [Quick start](#1-quick-start)
2. [Panel overview](#2-panel-overview)
3. [The four modes](#3-the-four-modes)
4. [Controls](#4-controls)
5. [The Color knob](#5-the-color-knob)
6. [Freeze and Clear](#6-freeze-and-clear)
7. [Inputs, outputs and CV](#7-inputs-outputs-and-cv)
8. [Context menu](#8-context-menu)
9. [Playing live](#9-playing-live)
10. [Technical specifications](#10-technical-specifications)
11. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch your source into **IN L**. For a stereo source, use **IN R** as well. With no cable, IN R takes the signal from IN L.
2. Patch **OUT L** and **OUT R** to the rest of your system.
3. Choose a space with **MODE**, then set **MIX**, **DECAY** and **SIZE**.
4. Turn **COLOR** to darken (toward WARM) or brighten (toward BRIGHT) the reverb.

With the COLOR knob at the centre, each mode sounds with its reference setting: a good starting point.

---

## 2. Panel overview

| Area | Content |
| --- | --- |
| **Top** | MODE knob in the centre; Room and Hall LEDs on its left, Plate and Ambient on its right |
| **Middle** | MIX, DECAY, SIZE, PRE-DELAY, COLOR, FREEZE button |
| **Bottom, 1st row** | CV jacks: DECAY, SIZE, MIX, COLOR |
| **Bottom, 2nd row** | FREEZE (gate) and CLEAR (trigger) jacks, Clear LED |
| **Bottom, 3rd row** | IN L, IN R, OUT L, OUT R |

---

## 3. The four modes

| Mode | Character | Early reflections | Modulation |
| --- | --- | --- | --- |
| **Room** | Realistic, close room | Pronounced | Medium |
| **Hall** | Large space, slow build-up | Present, spaced out | Medium |
| **Plate** | Plate, immediate attack | Almost absent | Faster |
| **Ambient** | Wide, very smooth wash | Discreet | Slow and wide |

For a dark plate, choose **Plate** and turn COLOR toward WARM.

**Changing mode cuts the tail**: the reverb fades out in 25 ms, empties, then comes back in 25 ms with the new space. The dry signal is never interrupted. When playing live, change mode at the start of a phrase rather than in the middle of a tail.

---

## 4. Controls

| Control | Range | Default | Effect |
| --- | --- | --- | --- |
| **MIX** | 0 to 100 % | 35 % | Constant-power dry/reverb balance. 100 % on an effect bus. |
| **DECAY** | 0.1 to 30 s | 1.8 s | Length of the tail (time to drop by 60 dB, at mid frequencies). |
| **SIZE** | 0 to 100 % | 50 % | Size of the space. Turning SIZE while the tail is ringing makes its pitch glide. |
| **PRE-DELAY** | 0 to 500 ms | 10 ms | Delay before the reverb. No CV on this control. |
| **COLOR** | −100 % (WARM) to +100 % (BRIGHT) | 0 % | Tint of the reverb (see section 5). |

With a DECAY of several tens of seconds, the reverb gets louder: lower MIX accordingly.

---

## 5. The Color knob

COLOR acts on seven internal settings at once. The changes stay moderate: you can sweep it live, or modulate it, without breaking the sound or causing clicks.

| Internal setting | WARM (−100 %) | Centre (0 %) | BRIGHT (+100 %) | What you hear |
| --- | --- | --- | --- | --- |
| Input high cut | 5 kHz | 12 kHz | 18 kHz | Brightness of the reverb |
| High damping | 75 % | 40 % | 15 % | The highs die away more or less quickly |
| Bass decay | 1.4× | 1× | 0.8× | Rounder or tighter tail |
| Input low cut | 40 Hz | 80 Hz | 160 Hz | Less bass sent into the reverb |
| Diffusion | 85 % | 70 % | 60 % | Smoother or more detailed attack |
| Modulation depth | 15 % | 25 % | 40 % | Steadier or livelier tail |
| Stereo width | 80 % | 100 % | 140 % | More centred or wider image |

**Constant level**: without correction, the WARM side would sound about 4 dB lower and the BRIGHT side 2 dB higher. AULA Live compensates automatically: the reverb level stays the same over the whole travel of COLOR.

**In Eco quality**, the reverb is limited to around 10 kHz: on the BRIGHT side, the high cut stops opening at around 9.6 kHz, but damping, width and modulation keep changing.

---

## 6. Freeze and Clear

### Freeze

The **FREEZE** button or a gate on the **FREEZE** jack freezes the reverb: the tail rings indefinitely.

- What you play afterwards passes through dry, without adding to the frozen wash.
- The button and the jack add up: freeze is on if either one is. The button LED lights up in both cases.
- By default, the jack follows a gate (high above 1 V, low below 0.1 V). The **Freeze input toggles** menu option makes freeze toggle on each pulse instead.
- MIX and COLOR stay active on the frozen wash: COLOR then only changes the stereo width and the level.

### Clear

A pulse on the **CLEAR** jack empties the reverb: output cut in 5 ms, memories erased in a few tens of milliseconds, back in 5 ms. The small LED next to the jack lights up during the operation. There is no Clear button on the panel: send a pulse to this jack from another module (button, sequencer, clock).

---

## 7. Inputs, outputs and CV

### Audio

| Jack | Level | Behaviour |
| --- | --- | --- |
| **IN L** | ±5 V nominal | Left input, or mono if IN R is free |
| **IN R** | ±5 V nominal | Takes IN L when no cable is patched |
| **OUT L / OUT R** | ±5 V nominal | Soft saturation above ±5 V, ceiling at ±10 V |

### CV

The four CV jacks have no attenuverter. Common rule: **±5 V moves the control by half its travel** in one direction or the other.

| Jack | Effect of +5 V | Example |
| --- | --- | --- |
| **DECAY** | +½ DECAY travel | Knob at the centre: a ±5 V LFO sweeps the whole range from 0.1 to 30 s |
| **SIZE** | +50 % size | Knob at 50 %: ±5 V covers 0 to 100 % |
| **MIX** | +50 % mix | An inverted envelope makes the reverb duck on the attacks |
| **COLOR** | +100 % Color | Knob at the centre: ±5 V goes from WARM to BRIGHT |

For subtler modulation, reduce the amplitude at the source (LFO, sequencer) or with an attenuator.

### Controls

| Jack | Signal | Effect |
| --- | --- | --- |
| **FREEZE** | Gate (1 V threshold) | Freeze while the gate is high, or toggle on each pulse |
| **CLEAR** | Trigger (1 V threshold) | Empties the reverb |

Pulses must last at least 0.5 ms (1 ms is a safe standard).

---

## 8. Context menu

| Option | Choice | Effect |
| --- | --- | --- |
| **Quality** | Eco (MetaModule), Standard, High | Quality level and CPU cost. Standard by default. Eco limits the reverb bandwidth to around 10 kHz and uses the least CPU. Changing quality empties the reverb. |
| **Freeze input toggles** | Checked / unchecked | The FREEZE jack toggles the state on each pulse instead of following a gate. |
| **Input pad -6 dB** | Checked / unchecked | Halves the input level. |

These options are saved with the patch.

---

## 9. Playing live

With only six controls, AULA Live lends itself well to MIDI mapping: each control can have its own physical knob on a controller. In order of usefulness: MIX, DECAY, COLOR, SIZE, PRE-DELAY, then MODE for scene changes. Assign **FREEZE** to a button or a gate to freeze a chord on the fly.

**Useful moves**

- **Build-up**: COLOR from WARM to BRIGHT and DECAY up over a few bars, to open up the space before a chorus.
- **Freeze and restart**: FREEZE on a chord, play over it dry, then CLEAR on the next downbeat.
- **Breathing**: a slow LFO on the SIZE CV, with a small amplitude, for a light chorus effect.
- **Ducking**: inverted kick drum envelope on the MIX CV.

---

## 10. Technical specifications

| Item | Value |
| --- | --- |
| Format | 10 HP, stereo |
| Sample rates | 44.1 to 192 kHz |
| Audio levels | ±5 V nominal; soft saturation up to ±10 V |
| Jacks | 10: 2 audio inputs, 2 audio outputs, 4 CV inputs, 2 control inputs |
| Modes | 4 (Room, Hall, Plate, Ambient) |
| Decay | 0.1 to 30 s, accuracy ±10 % at mid frequencies |
| Pre-delay | 0 to 500 ms |
| Control smoothing | 10 ms (Size: 100 ms, pre-delay: 20 ms) |
| Memory | About 1.1 MB per instance at 48 kHz, 4.6 MB at 192 kHz |
| License | GPL-3.0 or later |

---

## Appendix: 4ms MetaModule

AULA Live was designed for the 12 knobs of the MetaModule: all 6 of its controls can have their own physical knob, leaving 6 for the rest of the patch.

**Suggested mapping**

| MetaModule knob | AULA Live control | Why |
| --- | --- | --- |
| 1 | MIX | The most frequent move |
| 2 | DECAY | Stretch a tail at the end of a phrase |
| 3 | COLOR | Tint the reverb while playing |
| 4 | SIZE | Expressive pitch glides |
| 5 | PRE-DELAY | Starting setting, rarely touched |
| 6 | MODE | Scene changes |

- **Quality**: Eco is the default on the MetaModule. If your patch crackles, stay in Eco and limit yourself to one or two reverbs.
- **Clear**: there is no Clear button; send a pulse to the CLEAR jack from another module or from a MetaModule input.
- **Modulation**: for subtler CV modulation, you can also reduce the amplitude in the MetaModule mapping.
