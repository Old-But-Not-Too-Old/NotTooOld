# GREASE — User Guide

**Module: Grease** · 8 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo

<p align="center"><img src="img/Grease_panel.png" alt="Grease panel in VCV Rack" width="144"></p>

Grease is an **overdrive** that goes from "blues" pedal to outright distortion. Over the first half of the DRIVE travel, it **thickens** the sound and gives it warmth and grit on the attacks, while keeping the original sound recognisable. Beyond three quarters, it gets **really dirty**.

It was designed first for **acid bass lines** (303 style), with three ideas in mind:

- **the bass stays firm**: the deep low end does not go through the saturation;
- **accents and resonance stand out**: the louder a note, the more it saturates;
- **the level barely moves** when you turn DRIVE: you set the colour, not the volume.

It also works very well on percussion, a drum bus, a pad or a synth voice.

---

## 1. Quick start

1. Patch the output of your voice (for example **Acid303**) into **IN L**.
2. Patch **OUT L** and **OUT R** to your mixer (a mono source comes out on both outputs).
3. That's it: the default setting already gives a clearly audible grit, at the same level as the original sound.
4. Turn **DRIVE** to set the amount of grit, **TONE** for brightness, **COLOR** to go from a tight grit to a fat one.

To compare with the original sound, use Rack's bypass (right-click › Bypass, or Ctrl+E).

---

## 2. The panel

From top to bottom:

| Area | Controls |
|---|---|
| Top | **DRIVE** (large knob) and **CLIP** LED |
| Colour | **TONE**, **COLOR** |
| Output | **MIX**, **LEVEL** |
| CV inputs (grey area) | small **ATTEN** knob above **DRIVE CV**, then **TONE CV**, **MIX CV** |
| Audio | **IN L**, **IN R**; **OUT L**, **OUT R** (orange frame) |

---

## 3. The controls

### DRIVE — the amount of saturation

| Position | Effect |
|---|---|
| 0 % | Transparent: no saturation. |
| 15–25 % | Light saturation: the sound barely thickens, a "warmth" effect. |
| 35 % (default) | Clear grit: the sound thickens, attacks and accents get some bite. |
| 50–65 % | Outright overdrive, still readable: the pedal pushed hard. |
| 75–90 % | Distortion: the original sound fades behind the grit, it gets dirty. |
| 100 % | The maximum: almost square clipping, really dirty. |

The output level is **compensated automatically**, and this compensation follows the actual level of the signal: the volume stays roughly constant over the whole travel (within about ±1.5 dB up to 80 %, a little louder at the very top), and note tails do not swell up.

Grease is calibrated for a typical modular signal (±5 V, like Acid303). A weaker signal saturates less, a hotter signal saturates more; the output level follows the input level.

The **CLIP** LED (red) shows when the saturation is working. On a bass line, it should mostly light up on accents and resonance peaks: this is the sign that Grease follows the dynamics.

### TONE — brightness

- **At the centre (50 %, default)**: neutral, nothing is filtered.
- **Toward the left (DARK)**: darker. A low-pass filter goes down gradually to 1.5 kHz: the grit gets rounder, ideal for a "creamy" bass.
- **Toward the right (BRIGHT)**: brighter (up to +5 dB of treble above 2.5 kHz): more attack and bite.

A small orange mark shows the centre. TONE can be modulated through the **TONE CV** input.

### COLOR — from tight to fat

COLOR sets **the colour of the grit** in a single move: the shape of the saturation, how much of the low mids saturates, and the frequency below which the bass stays clean.

| Position | Sound |
|---|---|
| **0 % (TIGHT)** | Tight, "transistor": symmetrical saturation, only the upper mids saturate, the whole low end below 250 Hz stays intact. Defined, biting, a little lighter in grit. |
| **50 % (default)** | Balance: a little "tube" warmth, the low mids join in, the bass stays clean below 100 Hz. |
| **100 % (FAT)** | Fat, pushed "tube": very asymmetrical saturation, the low mids saturate too, only the low end below 40 Hz is protected. Round, thick, messier. |

COLOR also changes the amount of grit: at DRIVE 35 %, the distortion is about five times stronger at 100 % than at 0 %. So when you turn COLOR up, you can turn DRIVE down.

The low mids and the low end that do not saturate are not lost: they pass through clean, at their original level. When nothing saturates (DRIVE at 0), COLOR has no effect: the response stays perfectly flat.

### MIX — dry / wet

Blends the original sound (**DRY**, on the left) and the saturated sound (**WET**, on the right). Default: 100 % WET.

This is the tool for **parallel saturation**: DRIVE fairly high and MIX around 30–50 % give a lot of density while keeping the attack of the original sound intact. Both sounds are perfectly in phase: no comb-filter effect when you blend them.

### LEVEL — output volume

From silence to **+6 dB**. Default: **0 dB**, around 70 % of the travel (the exact value is shown on hover).

---

## 4. CV inputs

| Input | Role |
|---|---|
| **DRIVE CV** | Modulates DRIVE. Its effect goes through the small **ATTEN** knob: fully right (default), ±5 V = ±50 % of DRIVE; at the centre, no effect; on the left, inverted effect. |
| **TONE CV** | Added to the TONE knob: ±5 V = ±50 % (from −5 V to +5 V, you cover the whole travel from the centre). |
| **MIX CV** | Added to the MIX knob: 0 to 10 V = 0 to 100 %. |

**Modulation ideas**:

- your voice's envelope (ENV output of Acid303) into **DRIVE CV**, ATTEN at about 50 %: the grit follows each note;
- the same envelope, or an accent envelope, into **TONE CV**: the grit opens up on the attack and darkens toward the end of the note;
- a slow LFO into **MIX CV**: the saturation comes and goes;
- a sequencer gate into **MIX CV** (MIX at 0 %): the saturation only comes in on certain steps or bars.

---

## 5. Stereo and mono

- **A single input patched** (IN L **or** IN R): the sound is processed once and comes out identically on **OUT L and OUT R**.
- **Both inputs patched**: each side is processed separately, with the same settings. The stereo image is preserved.
- A **polyphonic** input is mixed down to a single channel.

---

## 6. Recipes

| Use | DRIVE | TONE | COLOR | MIX |
|---|---|---|---|---|
| **Subtle 303** | 20 % | 50 % | 50 % | 100 % |
| **303 clear grit** (the default) | 35 % | 50 % | 50 % | 100 % |
| **Creamy 303** | 50 % | 35 % | 65 % | 100 % |
| **Biting 303**, screaming accents | 65 % | 65 % | 25 % | 100 % |
| **Dirty 303** (outright distortion) | 85 % | 45 % | 60 % | 100 % |
| **Parallel bass** (density without losing the attack) | 90 % | 45 % | 55 % | 35 % |
| **Drum bus** (stereo) | 25 % | 55 % | 45 % | 50 % |
| **Blues pedal** on a lead | 55 % | 50 % | 85 % | 100 % |

Then adjust LEVEL if needed.

---

## 7. Context menu

**Oversampling** (right-click on the module in Rack):

- **x4** (default): maximum quality, no audible high-frequency artefacts even at full drive.
- **x2 (eco)**: a little less CPU; at very high DRIVE on very high-pitched sounds, a slight spurious grit may appear in the treble.

The choice is saved in the patch. The CPU difference is small: keep x4 unless your patch is really heavy.

---

## 8. Good to know

- **Latency**: Grease delays the sound by about **0.6 ms** (29 samples at 48 kHz in x4, 23 in x2). This is inaudible, but if you blend Grease with an unprocessed copy of the same sound in a mixer, use **MIX** instead, which compensates for this delay.
- **Rack bypass** (right-click › Bypass, or Ctrl+E): IN L goes straight to OUT L and IN R to OUT R, with no delay and no processing.
- **CPU**: light. About 0.5 % of a PC core in mono and 1 % in stereo (x4).
- **Nothing patched at the input**: the outputs stay at 0 V.

---

## 9. Specifications

| | |
|---|---|
| Format | 8 HP, VCV Rack 2 |
| Audio inputs / outputs | 2 / 2 (stereo, mono normalled to both outputs) |
| CV inputs | DRIVE CV (with attenuverter), TONE CV, MIX CV |
| Nominal level | ±5 V |
| Maximum saturation gain | +40 dB |
| Protected low end (depending on COLOR) | below 250 Hz (TIGHT) to below 40 Hz (FAT), 24 dB/octave |
| Oversampling | x4 (default) or x2 |
| Latency | 0.6 ms in x4, 0.5 ms in x2 (at 48 kHz) |

---

## Appendix: 4ms MetaModule

Grease works the same way on the MetaModule: same panel, same controls, same sound.
