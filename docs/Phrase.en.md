# PHRASE LAB — User Guide

**Module: Phrase** · 28 HP · VCV Rack 2 and 4ms MetaModule

<p align="center"><img src="img/Phrase_panel.png" alt="Phrase Lab panel in VCV Rack" width="504"></p>

Phrase Lab automatically generates **musical phrases**: a melody and a rhythm that always "sound right", in the scale and note range you choose. These are not random notes: the melody follows rules (stepwise motion, stable notes on strong beats, final cadence, repeated motifs) and the rhythm is chosen from a bank of well-known patterns (straight and triplet).

The phrase lasts from 1 to 8 bars of 4 beats. You can regenerate it, make it evolve, transpose it, transform it live, or lock a single bar to work on it alone.

---

## Contents

1. [Quick start](#1-quick-start)
2. [Panel overview](#2-panel-overview)
3. [Tempo and transport](#3-tempo-and-transport)
4. [Loop length and current bar](#4-loop-length-and-current-bar)
5. [Generating a phrase](#5-generating-a-phrase)
6. [Scale, key and note range](#6-scale-key-and-note-range)
7. [Transposition](#7-transposition)
8. [Melody evolution](#8-melody-evolution)
9. [Rhythm](#9-rhythm)
10. [Skip and Humanize](#10-skip-and-humanize)
11. [Freeze: working on a single bar](#11-freeze-working-on-a-single-bar)
12. [Outputs](#12-outputs)
13. [Patch examples](#13-patch-examples)
14. [Appendices](#14-appendices)
15. [Installation and building](#15-installation-and-building)
16. [Frequently asked questions](#16-frequently-asked-questions)

---

## 1. Quick start

1. Patch the **PITCH** output into the V/Oct input of an oscillator and the **GATE** output into an envelope (ADSR/VCA).
2. With nothing patched into **IN**, the module plays on its own at the tempo of the **BPM** knob (120 by default).
3. Choose a **SCALE** and a **ROOT**: the LEDs show your choice.
4. Press **BOTH**: a new phrase (melody + rhythm) is generated.
5. Set **MIN** and **MAX** for the pitch range of the notes, **BARS** for the loop length.
6. Play with **EVOLVE**, **SKIP**, **LEGATO** and **HUMAN** to bring the phrase to life.

> By default the **NOW / LOOP** switch is on **LOOP**: a requested regeneration waits for the start of the next loop. Set it to **NOW** to make everything immediate.

---

## 2. Panel overview

The panel is organised in bands, from top to bottom:

| Band | Content |
|---|---|
| **Tempo / transport** | IN, tempo LED, BPM + display, RESET, OUT, **-** **FREEZE** **+** buttons, BARS, loop length LEDs (green) and current bar LEDs (yellow) |
| **GENERATE / SCALE** | NOTES, RHYTHM, BOTH buttons and inputs; NOW/LOOP switch; SCALE knob and list of the 24 scales |
| **ROOT** | ROOT knob, 12 note LEDs, TRANSPOSE input |
| **MELODY** | MIN, MAX, EVOLVE (each with ATT and a CV input) |
| **RHYTHM / OUT** | TER/BIN switch, CROSS, VARY, LEGATO, HUMAN, SKIP (+ ATT and CV); PITCH, GATE, DOWN, EOL outputs |

All names (scales, notes, number of bars, tempo) are shown by **LEDs** and 7-segment digits: no text screen is needed, which keeps everything readable on the MetaModule.

---

## 3. Tempo and transport

The module works as **master** or **slave**, depending on whether a cable is patched into **IN**.

### Master (nothing on IN)
- The **BPM** knob sets the internal tempo, from **30 to 300 BPM**.
- The **OUT** output sends a trigger on every quarter note: you can sync other modules to it.
- The 3-digit display shows the tempo.

### Slave (cable on IN)
- **IN** expects **one trigger per quarter note** (like a metronome).
- The tempo is measured between two rising edges and **the BPM knob is ignored**. The display shows the measured tempo.
- Sync is fast: the 1st quarter note starts playback, the tempo is known from the 2nd, and **a tempo change of more than 8 % is followed immediately**. A steady tempo is smoothed slightly to absorb jitter.
- If the triggers stop for more than **2.5 seconds**, the module pauses (bar LEDs off, gate cut) and starts again as soon as a trigger comes back.
- **OUT** sends the quarter-note triggers back out (useful for chaining).

> If your external clock is faster than one pulse per quarter note (16ths, 24 ppqn…), divide it before **IN** — for example with a division output of **Pamela's New Workout** set to the quarter note.

### Tempo LED
The large red LED flashes on every quarter note, in master as in slave mode.

### RESET
A trigger on **RESET** brings playback back to the **start of the loop** (bar 1, beat 1):
- in master mode, the restart is immediate;
- in slave mode, it happens on the next quarter note received;
- **Freeze is turned off** (see §11).

---

## 4. Loop length and current bar

- The **BARS** knob sets the loop length from **1 to 8 bars**. The row of **8 green LEDs** (numbers 1 to 8) shows the selected value: a single LED is lit.
- The row of **8 yellow LEDs** just below shows **the bar currently playing**.
- All bars are in **4 beats** (4/4).
- All 8 bars are always generated: if you raise BARS afterwards, existing bars are already there.
- When the loop starts again, the **EOL** output sends a trigger.

---

## 5. Generating a phrase

### The three triggers
| Button / input | Effect |
|---|---|
| **NOTES** | Regenerates the **melody** (the rhythm stays the same) |
| **RHYTHM** | Regenerates the **rhythm** (the melody stays the same) |
| **BOTH** | Regenerates both |

Each button has a matching jack input (rising edge, threshold about 2 V). You can therefore regenerate the phrase from a gate, a divided clock, an external button, a sequencer…

Melody and rhythm are independent: you can keep a rhythm you like and look for other notes, and vice versa.

### The NOW / LOOP switch
- **NOW**: the regeneration is applied **immediately**.
- **LOOP**: it is stored and applied **at the start of the next loop** (during Freeze: at the next repeat of the bar).

This switch also applies to changes of **ROOT**, **SCALE**, **MIN** and **MAX** on the current phrase (see §6).

### What is used at generation time
When the phrase is (re)generated, the module reads: ROOT, SCALE, MIN/MAX (with their CVs), the TER/BIN switch, CROSS, VARY and BARS.

### Melody rules
- The notes are always **in the scale** and **within the MIN–MAX range**.
- Motion is mostly **stepwise**; leaps are limited (3 scale degrees at most between two neighbouring notes).
- **Strong beats** fall on stable notes (root, third, fifth).
- Each bar follows an **arch contour**.
- The form is of the **A A' B A** type: a motif, its variation, a contrast, then the return of the motif.
- The **last bar** of the loop ends on the **root** (7 times out of 10) or on the **fifth**.
- The phrase starts on a root located around the middle of the range.

---

## 6. Scale, key and note range

### SCALE
The **SCALE** knob chooses among **24 scales**. The name is shown by an LED next to the list (3 columns of 8, read from top to bottom). The full list and the intervals are in appendix A.

### ROOT
The **ROOT** knob chooses the key among 12 notes (C, C#, D… B). The matching LED lights up under the note name.

### MIN and MAX
- **MIN** and **MAX** set the lowest and highest possible notes, from **C1 to C8** (MIDI notes 24 to 108).
- Each knob has an **ATT** (attenuverter, from −100 % to +100 %) and a **CV** input: the CV acts at **1 V per octave**, multiplied by ATT.
- If MIN is higher than MAX, the two values are swapped.
- The module enforces **at least one octave** between them, so that the melody has enough notes.
- The note name is shown in Rack's tooltip (hover over the knob).

### Changing these settings on the current phrase
You do not need to regenerate to hear the effect of **MIN, MAX, SCALE and ROOT**: the phrase adapts during playback.

- **Range**: the notes are rescaled to the new range. Moving MIN and MAX together shifts the phrase; narrowing the range compresses the intervals.
- **ROOT**: the phrase is transposed to the new key by the shortest path (from −5 to +6 semitones), staying in the scale.
- **SCALE**: each note snaps to the **nearest note** of the new scale (on a tie, the lower note).
- If a note goes out of range, it is folded back by an octave.

The original phrase is never modified: **if you go back to the starting settings, you get exactly the starting melody back**.

> Going from a 7-note scale to a pentatonic one can make several notes land on the same pitch, creating repeats: this is normal with "nearest note".

With the switch on **NOW**, these changes are immediate. With **LOOP**, they are applied at the start of the next loop.

---

## 7. Transposition

The **TRANSPOSE** input (ROOT band) transposes the phrase being played, for example from a keyboard.

- It is in **1 V/octave**: 1/12 V = 1 semitone.
- The offset is **always snapped to the scale**: transposition never leaves the selected scale.
- The value is read **at the start of each note** (the pitch does not glide during a held note).
- It **always acts immediately**, whatever the position of the NOW/LOOP switch.
- It is applied after the range folding: a transposed phrase can therefore go beyond MIN/MAX.
- The offset is limited to ±5 octaves.

---

## 8. Melody evolution

The **EVOLVE** knob (0 to 100 %, with **ATT** and **CV**) makes the notes of the phrase evolve **without regenerating it**.

- Each note has a fixed threshold value and an **alternative note** (the neighbour 1 or 2 degrees away in the scale). A note evolves if its threshold is lower than the EVOLVE value.
- The higher EVOLVE goes, the more the melody changes. The alternative notes respect the scale and the range.
- **At 0 %, you get exactly the starting melody back.**
- The **CV** is added to the knob on a scale of 0 to 10 V for 0 to 100 % (multiplied by ATT).

Tip: modulating EVOLVE with a slow LFO gives a melody that "breathes".

---

## 9. Rhythm

### One bar, one grid
Each bar is built on one of two grids:

| Grid | Steps per bar | Feel |
|---|---|---|
| **Straight** (BIN) | 16 steps (sixteenth notes) | square, 4 steps per beat |
| **Triplet** (TER) | 12 steps (triplet eighth notes) | rolling, 3 steps per beat |

A triplet bar lasts exactly as long as a straight bar: you can therefore mix them.

The pattern of each bar is chosen from a **bank of well-known rhythms**: 15 straight and 11 triplet patterns, sorted into families (pulse, syncopation and clave, "driving" rhythms, sparse rhythms). The list is in appendix B.

### Controls
- **TER / BIN switch**: base grid. **TER** = up position, **BIN** = down position.
- **CROSS** (0–100 %): probability that a bar uses **the other grid** from the one selected. In BIN with CROSS at 30 %, about one bar in three will switch to triplets.
- **VARY** (0–100 %): probability that **two neighbouring bars have different rhythms**.
  - **0 %**: all bars have the same rhythm.
  - **Up to 50 %**: changes stay close (same family or similar density), the whole stays musical.
  - **Above 50 %**: all patterns are possible, up to the experimental.
- **LEGATO**: gate length. From 10 % of a step's length (very short notes) to 100 % (tied notes).
  - Toward the maximum, notes are **tied**: the gate stays high between two notes, which does not retrigger the envelopes (useful with a glide).

These controls are read when the rhythm is generated (except LEGATO, which is active continuously).

---

## 10. Skip and Humanize

### SKIP
The **SKIP** knob (0–100 %, with **ATT** and **CV**) makes **notes disappear** from the rhythm, without regenerating.

- The notes that are **least useful to the rhythm** disappear first (weak steps, far from the strong beats); the first beat of the bar is kept the longest.
- The higher SKIP goes, the more rests there are; at 100 %, everything is silent.
- **At 0 %, you get exactly the starting rhythm back.**

### HUMAN (Humanize)
The **HUMAN** knob (0–100 %) makes the playing less mechanical:
- each step can be **slightly late** (up to about a third of a step's length); the first step of each bar stays more accurate;
- the **gate length** varies slightly (except in full legato, to keep the notes tied).

At 0 %, the playing is perfectly regular.

---

## 11. Freeze: working on a single bar

The **FREEZE** button (middle of the tempo band) loops **the current bar**. Its red LED shows the state.

### Use
1. Press **FREEZE** while the bar you want is playing: it repeats in a loop.
2. Press it again to return to normal playback of the phrase.

Freeze only has an effect once playback has started.

### Changing bar: "-" and "+" buttons
During Freeze, **-** and **+** (on either side of FREEZE) choose **the bar to loop**.
- The chosen bar **starts at the end of the current bar** (no cut in the middle).
- While waiting, the yellow LED of the chosen bar lights up **dimly**; the LED of the bar playing stays **fully lit**.
- The buttons wrap around within the loop (from 1 to BARS, cyclically).
- Outside Freeze, they have no effect.

### Regenerating a single bar
During Freeze, **NOTES**, **RHYTHM** and **BOTH** only regenerate **the frozen bar** (or the bar chosen with -/+ if it is pending); the rest of the phrase does not move. Outside Freeze, they regenerate the whole phrase, as usual.

- The new melody uses the scale and range the phrase was generated with; ROOT/SCALE/MIN/MAX changes are applied during playback as usual.
- A new rhythm for a bar is always **different** from that bar's current rhythm (close or far depending on VARY).
- With the switch on **LOOP**, the bar's regeneration is applied **at the next repeat**; on **NOW**, it is immediate.

### Particulars
- During Freeze, **EOL sends no trigger** (the loop no longer ends).
- **RESET** turns Freeze off.
- The Freeze state is not saved in the patch: the module always restarts "unfrozen".

---

## 12. Outputs

| Output | Signal |
|---|---|
| **PITCH** | Note pitch, in **1 V/octave** (**C4 = 0 V**). It stays on the last note during rests. |
| **GATE** | 0/10 V gate. Its length depends on LEGATO and HUMAN. |
| **DOWN** | Pitch of the **first note played in each bar**, held until the next bar (ideal for a bass or a pedal note). If the first beat is a rest (SKIP), it is the first note actually played. |
| **EOL** | 10 ms trigger at the **start of each loop** (End Of Loop). Absent during Freeze. |
| **OUT** (tempo band) | 10 ms trigger on every quarter note. |

---

## 13. Patch examples

**Basic melodic sequence**
`PITCH` → VCO (V/Oct) · `GATE` → ADSR → VCA. Choose a scale, press **BOTH** until you find a phrase you like, then let it play.

**Syncing with a tempo sequencer**
Set an output of Pamela's New Workout to a quarter note and patch it into **IN**. The module follows the tempo; the display shows the measured value.

**Playing from a keyboard**
`Keyboard CV (V/Oct)` → **TRANSPOSE**. The phrase is transposed within the scale according to the keys played.

**Living phrase**
Slow LFO → **EVOLVE CV** (ATT at +100 %) and another LFO → **SKIP CV** (low ATT).

**Bass + lead**
`PITCH` → lead VCO. `DOWN` → bass VCO (one note per bar, on beat 1).

**Change at every loop**
`EOL` → **BOTH** input (switch on **NOW**): a new phrase at every loop. With the switch on **LOOP**, a slow clock on **NOTES** or **RHYTHM** changes the phrase at the next loop.

**Finding the right bar**
Turn **FREEZE** on, go through the bars with **-** and **+**, then regenerate **only** the one you don't like with **NOTES**, **RHYTHM** or **BOTH**. Turn Freeze off to hear the whole phrase again.

---

## 14. Appendices

### A. The 24 scales

| # | Displayed name | Intervals (semitones from the root) |
|---|---|---|
| 1 | Major | 0 2 4 5 7 9 11 |
| 2 | Minor | 0 2 3 5 7 8 10 |
| 3 | Harm Min | 0 2 3 5 7 8 11 |
| 4 | Mel Min | 0 2 3 5 7 9 11 |
| 5 | Dorian | 0 2 3 5 7 9 10 |
| 6 | Phrygian | 0 1 3 5 7 8 10 |
| 7 | Lydian | 0 2 4 6 7 9 11 |
| 8 | Mixolyd | 0 2 4 5 7 9 10 |
| 9 | Locrian | 0 1 3 5 6 8 10 |
| 10 | Pent Maj | 0 2 4 7 9 |
| 11 | Pent Min | 0 3 5 7 10 |
| 12 | Blues | 0 3 5 6 7 10 |
| 13 | Whole Tone | 0 2 4 6 8 10 |
| 14 | Hungar Min | 0 2 3 6 7 8 11 |
| 15 | Phryg Dom | 0 1 4 5 7 8 10 |
| 16 | Dbl Harm | 0 1 4 5 7 8 11 |
| 17 | Neapol Min | 0 1 3 5 7 8 11 |
| 18 | Hirajoshi | 0 2 3 7 8 |
| 19 | In-Sen | 0 1 5 7 10 |
| 20 | Iwato | 0 1 5 6 10 |
| 21 | Yo | 0 2 5 7 9 |
| 22 | Kumoi | 0 2 3 7 9 |
| 23 | Persian | 0 1 4 5 6 8 11 |
| 24 | Romanian | 0 2 3 6 7 9 10 |

Scales 1 to 12 cover the classic modes, the pentatonics and the blues; 13 is the whole-tone scale; scales 14 to 17 and 23 to 24 bring Eastern European, Balkan and Middle Eastern colours; scales 18 to 22 are Japanese.

### B. Rhythm bank

`x` = note, `.` = rest. Each pattern always starts with a note on the first beat.

**Straight (16 steps, 4 per beat)**

| Family | Patterns |
|---|---|
| Pulse | `x...x...x...x...` · `x.......x.......` · `x.x.x.x.x.x.x.x.` · `x...x.x.x...x.x.` · `x.x.x...x.x.x...` |
| Syncopation / clave | `x..x..x.x..x..x.` · `x.....x.x.....x.` · `x..x..x...x.x...` · `x..x...x..x.x...` |
| Driving | `xxxxxxxxxxxxxxxx` · `x.xxx.xxx.xxx.xx` · `xxx.xxx.xxx.xxx.` |
| Sparse | `x...............` · `x.......x...x...` · `x...x...x.......` |

**Triplet (12 steps, 3 per beat)**

| Family | Patterns |
|---|---|
| Pulse | `x..x..x..x..` |
| Syncopation | `x.xx.xx.xx.x` · `x..x.xx..x.x` · `x.xx..x.xx..` · `x.....x..x.x` · `x..x..xxx...` |
| Driving | `xxxxxxxxxxxx` · `xxxx..xxxx..` · `xx.xx.xx.xx.` |
| Sparse | `x.....x.....` · `x...........` |

### C. Playback steps (in short)

- One bar = 4 beats. Each beat = 4 steps (straight) or 3 steps (triplet).
- At each step, if the pattern contains a note, it is played unless SKIP removes it.
- The pitch comes from the phrase, then goes through evolution (EVOLVE), live adaptation (ROOT, SCALE, MIN, MAX) and finally the external transposition.

### D. Default values

| Control | Value |
|---|---|
| BPM | 120 |
| BARS | 4 |
| NOW / LOOP | LOOP |
| ROOT / SCALE | C / Major |
| MIN / MAX | C3 (48) / C5 (72) |
| ATT (all) | 0 % |
| EVOLVE, CROSS, VARY, HUMAN, SKIP | 0 % |
| LEGATO | 50 % |
| TER / BIN | BIN |

---

## 15. Installation and building

### Project contents
```
PhraseLab/
├── plugin.json        plugin manifest
├── Makefile           VCV Rack build
├── CMakeLists.txt     MetaModule build
├── res/Phrase.svg     panel
├── src/               module code
└── tools/             panel generator, engine test
```

### VCV Rack 2
Put the folder in `Rack-SDK/plugins/` (or adjust `RACK_DIR`), then run `make` (and `make install`). The code is C++11 compatible.

### MetaModule
Put the folder next to `metamodule-plugin-sdk`, then build with CMake following the SDK procedure. The provided `CMakeLists.txt` is a starting point: compare it with the SDK example (paths, resources folder).

### Editing the panel
The positions of all components are defined in `tools/make_panel.py`. After editing, run `python3 tools/make_panel.py`: it regenerates `res/Phrase.svg` and `src/PanelLayout.hpp` (positions used by the code). All the panel text is drawn as vector paths, with no font.

### Testing the generation engine
```
g++ -std=c++11 -Wall -Isrc tools/test_engine.cpp -o test && ./test
```
The test checks in particular that all notes stay in the scale and the range, that live adaptation is reversible, and that regenerating one bar does not touch the others.

---

## 16. Frequently asked questions

**The module does not play.**
If a cable is patched into **IN**, the module waits for triggers (one per quarter note). Unplug it to use the internal tempo.

**The displayed tempo does not match my clock.**
**IN** expects one pulse per quarter note. If your clock is faster, divide it.

**I changed SCALE or ROOT but nothing happens.**
Check the switch: on **LOOP**, the change is applied at the start of the next loop. Set it to **NOW** for an immediate effect.

**I pressed NOTES during Freeze and nothing changed.**
The switch is probably on **LOOP**: the bar is regenerated at its next repeat.

**FREEZE does not respond.**
Playback must have started (at least one quarter note played). After a RESET, you have to wait for the next quarter note.

**The melody has repeated notes after a scale change.**
This is normal: when moving to a scale with fewer notes, several notes snap to the same nearest note. Regenerate the notes for a melody built directly in the new scale.

**The gate never falls.**
LEGATO is at its maximum: the notes are tied and the gate stays high between two consecutive notes. Lower LEGATO for detached notes.

**Where is my phrase saved?**
In the patch: the full phrase (notes, rhythms, settings used at generation) is restored when the patch is reloaded. The Freeze state is not saved.
