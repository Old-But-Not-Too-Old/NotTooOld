# DYAD — User Guide

**Module: Dyad** · 18 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Dyad_panel.png" alt="Dyad panel in VCV Rack" width="324"></p>

Dyad is a **dual oscillator with analog character**. Its two sections, OSC 1 on the left and OSC 2 on the right, are **completely independent**. They have the same controls and differ only in the waveform the **WAVESHAPE** knob takes them to:

- **OSC 1**: from **sine** to **saw**;
- **OSC 2**: from **sine** to **square**.

At rest, both oscillators produce a very pure sine. Each section has:

- adjustable FM, exponential or linear;
- an attenuated, invertible pitch input, PROC;
- two identical outputs: one goes to the mixer, the other can modulate the other oscillator.

Dyad is inspired by the **Buchla 258t** dual oscillator: two independent sections, one going from sine to saw, the other from sine to square. It is an independent design, neither affiliated with nor endorsed by Buchla; the name is only mentioned to credit the inspiration.

---

## 1. Quick start

1. Patch one **OSC 1 OUT** output to your mixer, through a VCA if needed. You hear a sine at C4 (261.6 Hz).
2. Patch a sequencer or a keyboard into the **V/OCT** jack of OSC 1.
3. Turn **WAVESHAPE** (the knob marked ∿ … ⩘): the sine gradually turns into a saw.
4. Do the same with OSC 2: its WAVESHAPE leads to the square.
5. For a first cross-modulation, connect the second output of OSC 2 to the **FM** input of OSC 1. Then open the **FM** knob of OSC 1.

Default settings:

- FREQ on C4 (orange "C4" mark);
- FINE and PROC at the centre;
- FM and WAVESHAPE at 0;
- FM in EXP mode, AC coupling on, analog character off.

---

## 2. The panel

The panel is split in two vertically. Each half holds a complete oscillator, with its inputs at the bottom and its outputs in an orange frame at the very bottom.

Each CV knob is linked by a vertical line to the jack it applies to. A colour identifies each type of input:

- **cyan** for **FM** (knob marked "FM");
- **purple** for **Processing** (knob surrounded by **−** and **+**);
- **grey** for **WAVESHAPE** (knob surrounded by the waveforms).

### 2.1 Controls of an oscillator

| Element | Role |
|---|---|
| **FREQ** (large knob) | Frequency from 5 Hz to 20 kHz. The law is exponential: every octave takes the same travel. The Hz marks (5Hz, 20, 100, 1k, 5k, 20kHz) are exact when FINE is at the centre and no CV is patched. The orange **C4** mark is the default position (261.6 Hz). |
| **FINE** | Fine tuning, ±1 semitone. At the centre, no offset. |
| **LIN / EXP** (switch) | FM mode: **EXP** down (exponential), **LIN** up (linear). See §5. |
| **FM** (cyan knob) | FM depth, from 0 to 100 %. At 0, the FM input has no effect. |
| **PROC** (purple knob, **−** / **+**) | Attenuverter of the PROC input, from −100 % to +100 %. At the centre, the PROC input has no effect. See §4. |
| **WAVESHAPE** (grey knob) | Waveform, from 0 % (sine, on the left) to 100 % (saw or square, on the right). See §3. |

The reminder "∿ → ⩘" (OSC 1) or "∿ → ⊓" (OSC 2), at the top right of each section, shows the waveform reached at 100 %.

### 2.2 Inputs

4 inputs per oscillator, from left to right: **PROC, FM, SHAPE, V/OCT**.

| Input | Effect |
|---|---|
| **PROC** | Pitch, scaled and invertible by the PROC knob (§4). |
| **FM** | Frequency modulation, scaled by the FM knob and according to the LIN / EXP mode (§5). |
| **SHAPE** | Added to the WAVESHAPE knob: **+5 V covers the whole travel** (0.2 per volt). The result is limited between 0 and 100 %. |
| **V/OCT** | Pitch, 1 V per octave. 0 V leaves the frequency set by FREQ and FINE. |

The two oscillators share no input and have no internal normalling: a CV patched into OSC 1 does not act on OSC 2.

### 2.3 Outputs

Each oscillator has **two identical outputs**, linked by an orange line in the **OSC 1 OUT** / **OSC 2 OUT** frame. You can send one to the mixer and use the other for modulation, without a multiple.

---

## 3. The waveforms (WAVESHAPE)

### OSC 1: sine → saw

The waveform is obtained by **phase distortion** of a sine. As you turn the knob, the fall of the cycle gets steeper and steeper and the rise slower and slower:

- **0 %**: pure sine;
- around **50 %**: a "soft saw" with harmonics that are still rounded;
- **100 %**: rising saw (slow rise, fast drop).

The sound gets richer steadily over the whole travel, with all harmonics (even and odd).

### OSC 2: sine → square

The waveform is obtained by **saturating** a sine harder and harder, which flattens its peaks:

- **0 %**: pure sine;
- up to around **50 %**, the sound stays very close to the sine: the knob law is deliberately slow at the start, for fine control of the first harmonics;
- **100 %**: square with steep edges.

The square only contains odd harmonics: the timbre is hollower than OSC 1's.

### In the high register

Both waveforms remain continuous signals, with no abrupt jump. The steepness of the edges is automatically limited according to the pitch played, which avoids aliasing without costly processing. Audible consequence: **in the extreme high register, the saw and the square get rounder**, and at 100 % they come close to the sine above a few kHz. This is the expected behaviour.

### Modulating WAVESHAPE

The SHAPE input is added to the knob. With the knob at 0 and a unipolar 0 to 5 V LFO, you cover the whole travel. With the knob at 50 % and a bipolar ±2.5 V LFO, you sweep around the middle. Modulating SHAPE at audio rate, for example with the output of the other oscillator, gives FM-like timbres.

---

## 4. Pitch: FREQ, FINE, V/OCT and PROC

The four sources add up:

> pitch = FREQ + FINE + V/OCT + (PROC × PROC knob)

- **V/OCT** follows the 1 V per octave standard.
- **PROC** is a second pitch input, with an attenuverter:
  - at **+100 %**, it behaves exactly like V/OCT (1 V = 1 octave);
  - at **−100 %**, it inverts the CV (+1 V lowers the pitch by one octave);
  - in between, it scales the CV: at 8 %, 1 V gives about one semitone.

  This is the ideal input for a **vibrato** (a finely scaled LFO), a **pitch envelope** or an inverted **glide**.

- The maximum frequency is limited to 45 % of the sample rate (about 21.6 kHz at 48 kHz).
- With negative CVs on V/OCT or PROC, the frequency goes **below 5 Hz**: Dyad can then be used as a sine, saw or square LFO. With −5 V on V/OCT and FREQ at minimum, you get about 0.16 Hz.

---

## 5. FM (FM input, FM knob, LIN / EXP switch)

The signal of the FM input is multiplied by the value of the FM knob, then applied according to the selected mode.

### EXP (exponential, switch down, default)

FM acts on the pitch, like a V/OCT CV: **at 100 %, 1 V shifts by one octave**. The result is musical in small doses, but the average pitch drifts as the depth increases: the sound "rises" with FM.

### LIN (linear, switch up)

FM acts directly on the frequency: **at 100 %, 1 V shifts by 400 Hz**, whatever the note. ±5 V at full depth therefore gives ±2,000 Hz around the base frequency.

- The perceived pitch stays stable as you open the FM. This is the mode for bell and metallic sounds, with simple frequency ratios between the two oscillators.
- If the modulation would take the frequency below 0 Hz, the oscillator stops momentarily instead of running backwards (no "through-zero"). With a low note and deep FM, this produces a choppy, harsher sound.

### AC coupling (context menu, on by default)

A **5 Hz** high-pass filter removes the DC component of the FM input. A DC voltage or an offset in the modulator therefore does not detune the oscillator.

This filter **also cuts slow LFOs**: a 1 Hz LFO into the FM input will have almost no effect. For a vibrato or a slow modulation, use **PROC**, or uncheck AC coupling in the menu (§7).

---

## 6. Patch ideas

- **Cross FM**: output 2 of OSC 2 → FM input of OSC 1, in LIN mode. Tune OSC 2 to a simple ratio with OSC 1 (same note, octave, fifth), then open FM: you go from sine to bell.
- **Following timbre**: output 2 of OSC 1 → SHAPE input of OSC 2, WAVESHAPE of OSC 2 around 30 %. The square "breathes" at the rate of OSC 1.
- **Two tuned voices**: a single sequencer, patched (through a multiple) into both V/OCT inputs. Set the interval with FREQ and FINE of OSC 2. Since the sections are independent, you do need two cables.
- **Vibrato**: a 5 Hz LFO into PROC, PROC knob around +5 %.
- **Modulator and carrier**: OSC 2 as an LFO (V/OCT at −5 V, or FREQ at minimum with negative PROC) → SHAPE or PROC of OSC 1.
- **Sub-oscillator**: OSC 2 tuned one octave below OSC 1, WAVESHAPE at 100 %, both mixed together.

---

## 7. Context menu (VCV Rack)

Right-click on the module:

| Option | Effect |
|---|---|
| **AC-coupled FM (5 Hz high-pass)** | Checked by default. High-pass filter on the FM input of both oscillators (§5). Uncheck it to modulate the FM with slow or DC signals. |
| **Analog character (drift + asymmetry)** | Unchecked by default. Adds a slow random pitch drift (about ±1 cent) and a slight waveform asymmetry, which brings in a few even harmonics. The two oscillators drift independently, which makes two unison sounds beat slightly. |

These two settings apply to both oscillators at once and are saved in the patch.

---

## 8. Levels and CPU

- The outputs deliver **±5 V peak** (10 V peak to peak), whatever the waveform.
- The inputs are mono: on a polyphonic cable, only channel 1 is used.
- An oscillator with **no output patched computes nothing**.

---

## 9. Troubleshooting

| Symptom | Likely cause |
|---|---|
| No sound | Nothing is patched to this oscillator's outputs: it is then stopped. |
| The FM input does nothing | FM knob at 0. Or modulator too slow (below 5 Hz) with AC coupling on: use PROC, or uncheck "AC-coupled FM". |
| The PROC input does nothing | PROC knob at the centre. |
| The pitch rises when I open the FM | EXP mode: this is normal. Switch to LIN for a stable pitch. |
| Choppy, stuttering sound in FM | LIN mode with an FM stronger than the base frequency: the oscillator stops each time it goes below 0 Hz. Raise the note or lower the depth. |
| OSC 2 stays sine-like over half the WAVESHAPE travel | Normal: the law is slow at the start for fine control of the first harmonics. |
| The saw or square sounds round in the high register | Anti-aliasing limit, intended (§3). |
| The frequency does not match the marks | FINE is not at the centre, or a voltage is present on V/OCT, PROC (with the PROC knob open) or FM. |
| A CV on OSC 1 does not act on OSC 2 | The two oscillators are independent, with no normalling: patch each section. |
| Slight pitch instability | "Analog character" is checked in the menu. |

---

## Appendix: 4ms MetaModule

- The panel and all controls are identical in Rack and on the MetaModule, including the LIN / EXP switch.
- There is no context menu on the MetaModule. The two options of §7 stay at their default values there: **AC coupling on**, **analog character off**. To modulate the pitch with a slow LFO, use the PROC input.
- An oscillator with no output patched computes nothing: using only one section roughly halves the CPU cost.
