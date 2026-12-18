# SEQUENCER LAB — User Guide

**Module: Sequencer Lab** · 28 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · 64-step sequencer

<p align="center"><img src="img/SequencerLab_panel.png" alt="Sequencer Lab panel in VCV Rack" width="504"></p>

Sequencer Lab is a 64-step, single-track melodic sequencer designed to be played from a MIDI controller
with 16 knobs and 8 pads. It is edited **by mode**: a pad chooses what you edit (note, gate length,
ratchets, accumulation, probability, mutation, slide or global settings), then the 16 knobs set the
16 steps of the displayed page in that mode.

Notes always stay in the chosen scale (27 scales), even when transposed, mutated or modulated. Three pitch
outputs give the note, its third and its fifth in the scale.

## Panel

<p align="center"><img src="img/SequencerLab_controls.png" alt="Knobs, pads and arrows" width="504"></p>

| Control | Function |
|---|---|
| **Screen** | Values of the 16 steps of the page in the selected mode, 64-step strip, tempo, scale (see [The screen](#the-screen)) |
| **Knobs 1 to 16** | Top row = steps 1 to 8 of the page, bottom row = steps 9 to 16. In GLOBAL mode: the 16 global settings |
| **Pads NOTE … GLOBAL** | Edit mode selection. Green LED = selected mode, amber = temporary mode; blinks while stopped |
| **▲ (OCT+ / RUN)** | Short press: octave + 1. Long press: Run / Stop |
| **▼ (OCT− / RST)** | Short press: octave − 1. Long press: back to the first step (Reset) |
| **◀ ▶ (PAGE)** | Previous / next page (steps 1–16, 17–32, 33–48, 49–64) |
| **Hold ◀ + pad (INIT)** | Resets the 64 steps of that pad's mode (see [Shortcuts](#shortcuts-held-buttons)) |
| **Hold ▶ + pad (RAND)** | Randomizes the 64 steps of that pad's mode |
| **◀ + ▶ together** | Undoes the last reset or randomization |

<p align="center"><img src="img/SequencerLab_io.png" alt="Inputs and outputs" width="504"></p>

| Inputs | |
|---|---|
| **CLOCK** | External clock. When unpatched, the module uses its internal clock (TEMPO) |
| **RESET** | Rising edge: playback restarts from the first step |
| **TRANSP** | Transposition within the scale: −5 V … +5 V = −2 … +2 octaves |
| **MOD 1 to 4** | Modulations, −5 V … +5 V, each to a destination of your choice (GLOBAL mode) |

| Outputs | |
|---|---|
| **V/OCT** | Pitch of the note played (C4 = 0 V), with slide |
| **3RD** | The third in the scale (2 degrees above) |
| **5TH** | The fifth in the scale (4 degrees above) |
| **GATE** | 0 / 10 V, with ratchets |

3RD and 5TH follow the scale: in C major, a C gives E and G, a D gives F and A. With the three outputs
on three oscillators you get three-note chords that stay in key.

## Getting started

1. Patch **V/OCT** and **GATE** to a voice (oscillator + envelope). The module plays right away at
   120 BPM: 16 steps in C major, all on the root.
2. Press the **NOTE** pad and turn the knobs: each knob changes the note of one step.
3. Press **GLOBAL**: knob 11 chooses the scale, knob 10 the root, knob 9 the tempo, knob 2 the last step
   played (for an 8, 12 or 64-step loop).
4. Go back to **GATE**, **RATCH**, **PROB**… to add tied notes, repeats and randomness.

With the mouse, the panel knobs behave like the knobs of a controller: they have no value of their own,
they act **when you turn them**. To play with a real controller, see
[Using a MIDI controller](#using-a-midi-controller).

## Edit modes

A **short press** on a pad selects the mode. A **long press** (more than 0.4 s) makes it **temporary**:
you edit a few values while holding the pad, and on release you are back in the previous mode. The mode
name is then followed by a star.

![Temporary GATE mode](img/SequencerLab_screen_temporary.png)

The 16 knobs always set the 16 steps of the displayed **page** (P1/4 to P4/4); ◀ ▶ change the page.
Steps outside the playing loop can still be edited (they are shown darker).

### NOTE

![NOTE mode](img/SequencerLab_screen_note.png)

Note of the step, in scale degrees, from −2 to +2 octaves around the root (knob at the centre = root).
The screen shows the note name (root, octave and transposition included). Since notes are stored as
degrees, changing the scale or root keeps the shape of the melody.

### GATE

![GATE mode](img/SequencerLab_screen_gate.png)

Note length, in 16 steps from 1/16 (6 %) to 16/16 (100 %), 50 % at the centre.

- **100 %**: the note is tied to the next one (legato, no new attack if the next step plays).
- Fully left, **TIE**: the step plays no new note, the previous note continues (same pitch, gate held).
  A series of TIE steps makes a long note. In the other modes, a TIE step is marked by a small line at the
  bottom left of its cell.

### RATCH (ratchets)

![RATCH mode](img/SequencerLab_screen_ratchet.png)

1 to 4 repeated notes within the step (vertical lines). Each repeat lasts
`gate × step length / number of ratchets`.

### ACCUM (accumulation)

![ACCUM mode](img/SequencerLab_screen_accum.png)

From −4 to +4, centre = 0 (no effect). Each time the step plays, its note goes one more scale degree up,
up to N degrees, then returns to the original note:

- **+3** on a C in C major: C, D, E, F, C, D, E, F…
- **−2**: C, B, A, C, B, A…

Each step has its own counter; RESET clears them all. A step that does not play (probability) does not
advance its counter. The offset of the current step is shown at the bottom of the screen (`ACC +2`).
A few accumulating steps over different lengths give melodies that evolve over long cycles.

### PROB (probability)

![PROB mode](img/SequencerLab_screen_prob.png)

Chance that the step plays. Centre = 100 %; to the left, 90 % down to 0 % in 10 % steps; to the right,
cycle conditions **1/2 … 1/8**: the step plays only once every N passes of the loop (1/3 = on the 1st,
4th, 7th pass…). A step at **0 %** is muted: it is crossed out in red in every mode.

### MUTATE

![MUTATE mode](img/SequencerLab_screen_mutate.png)

From 0 to 100 %: on each pass, with this probability, the note is replaced by another scale note close to
the original (up to one octave above or below at 100 %). The written note does not change: the melody
varies without getting lost. The bottom of the screen shows `~` when the current step is mutated.

### SLIDE

![SLIDE mode](img/SequencerLab_screen_slide.png)

From 0 to 100 %: pitch glide **when arriving** on this step, from the previous note, over a fraction of
the step length. The gate of the previous note is extended: the two notes are tied, with no new attack
(like the slide of an acid bass line).

### GLOBAL

See [GLOBAL mode](#global-mode).

## The screen

- **Header**: mode (with `*` when temporary), page, ▶ (Run) or ■ (Stop), tempo (or `EXT` and the
  division when CLOCK is patched), octave when it is not 0, root and scale.
- **8 × 2 grid**: the layout of the knobs. The step being played is highlighted.
- **Strip**: the 64 steps in 4 groups. The playing loop as filled squares, the rest dotted, the edited
  page framed, the current step bright.
- **Footer**: number of the step played, accumulation offset, PICKUP or JUMP.

### Value window and pickup

When you turn a knob, a window shows the step, the mode and the value in large type for one second.

![Value window](img/SequencerLab_screen_popup.png)

After a mode or page change, the knobs of a controller no longer match the displayed values. So that
nothing gets overwritten, a knob changes nothing until it has **reached** the value (**pickup**): the
window then shows **PICKUP** and arrows telling which way to turn; the red frame is the knob position.
As soon as the knob passes over the value, it takes it over.

![Pickup: turn right to reach the value](img/SequencerLab_screen_pickup.png)

In the menu, **Jump** turns pickup off: the value jumps to the knob position as soon as it moves.

## GLOBAL mode

![GLOBAL mode](img/SequencerLab_screen_global.png)

The 16 knobs set the sequence settings. On the screen, each value is preceded (in grey) by the number of
the knob that sets it.

| Knob | Setting | Values |
|---|---|---|
| 1 | **FIRST** | First step of the loop (1 to 64) |
| 2 | **LAST** | Last step of the loop (2 to 64); if FIRST > LAST, the loop plays backwards |
| 3 | **SHIFT** (`SH`) | Moves the starting point within the loop (0 to 63), without touching the steps |
| 4 | **DIR** | Forward, Reverse, Ping-Pong (1 2 3 4 3 2…), Ping-Pong x2 (1 2 3 4 4 3 2 1 1…), Random, Brownian (randomly one step forward, back or staying) |
| 5 to 8 | **ATT 1 to 4** | Attenuverters of the MOD 1 to 4 inputs (−100 % … +100 %) |
| 9 | **TEMPO** | 30 to 300 BPM, 120 at the centre. With CLOCK patched: /8, /4, /3, /2, x1, x2, x3, x4, x8 |
| 10 | **ROOT** | Root note (C to B) |
| 11 | **SCALE** | Scale (27 scales, see below) |
| 12 | **TRANSPOSE** (`TR`) | Global transposition within the scale, −7 to +7 degrees |
| 13 to 16 | **DEST 1 to 4** | Destination of the MOD 1 to 4 modulations |

- The FIRST–LAST loop shows on the strip; the tempo pulses on the quarter note.
- `TR +2(+9)`: the value in brackets is the total transposition, when a modulation or the TRANSP input
  adds to it.
- `OCT` (octave, ▲ ▼ arrows) and `SW` (swing, menu) are shown in grey: they are set elsewhere.
- **M1 to M4**: destination, attenuverter and live modulation level.

**Scales**: Chromatic, Major, Minor, Harm. minor, Mel. minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major penta, Minor penta, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog
(12-semitone approximation), Chinese, Hungarian minor, Hungarian major, Ukrainian dorian, Phrygian
dominant, Double harmonic, Neapolitan minor.

## Shortcuts (held buttons)

The ◀ and ▶ arrows also act as function keys: **hold** the arrow, then press a pad. The action applies to
**the 64 steps** of that pad's mode (not necessarily the displayed mode). The INIT and RAND labels under
the arrows are there as a reminder.

| Gesture | Action |
|---|---|
| **Hold ◀ + pad** | **INIT**: resets the 64 steps of that mode to their defaults (notes on the root, gate 50 %, 1 ratchet, accumulation 0, probability 100 %, mutation and slide 0) |
| **Hold ▶ + pad** | **RAND**: randomizes the 64 steps of that mode |
| **◀ + ▶ together** | **UNDO**: undoes the last reset or randomization. A second time: **REDO** |

![Randomization confirmed](img/SequencerLab_screen_random.png)

- The screen confirms the action for a little over a second.
- The displayed mode and page do not change; releasing the arrow does not change page.
- The GLOBAL pad does nothing in a shortcut (tempo and scale are never randomized).
- Undo covers a single action. If you edited steps with the knobs after a randomization, undo also
  discards those edits.

Randomization is weighted to stay musical:

| Mode | Values drawn |
|---|---|
| NOTE | between one octave below and one octave above the root |
| GATE | 10 % TIE, otherwise 25 to 100 % |
| RATCH | almost always 1, a few 2 |
| ACCUM | 70 % zero, otherwise ±1 to ±4 |
| PROB | 70 % at 100 %, otherwise 50 to 90 % or 1/2 to 1/4 |
| MUTATE | 70 % zero, otherwise 10 to 40 % |
| SLIDE | 75 % zero, otherwise 20 to 60 % |

Tip: randomize NOTE a few times in a row until an interesting phrase comes up, then randomize PROB and
MUTATE to bring it to life; UNDO goes back to the previous draw.

**With the mouse** you cannot hold two buttons. A **right-click on ◀** opens a *Reset a mode* menu with
the list of modes, a **right-click on ▶** a *Randomize a mode* menu; both also offer Undo / Redo. The
module menu (right-click on the panel) offers the same actions for the displayed mode.

## Clock, Run, Reset

- One step = one sixteenth note (4 steps per quarter note).
- **Internal clock** (CLOCK unpatched): knob 9 in GLOBAL mode, 30 to 300 BPM, 120 at the centre.
- **External clock**: knob 9 becomes a division / multiplication. What one pulse is worth is set in the
  menu (*CLOCK input*): 1 step (default), 1 eighth, 1 quarter or 24 PPQN. Multiplications rely on the
  measured interval between two pulses.
- **Run / Stop**: long press on ▲. While stopped, the gate is low and the mode LED blinks. The state is
  saved with the patch.
- **Reset**: RESET input or long press on ▼. Playback restarts from the first step of the loop, the
  accumulation and 1/N probability counters restart from zero.
- **Swing** (menu): from 50 % (no swing) to 75 %; delays every other step.

## Modulation and transposition

**MOD 1 to 4**: each input (−5 V … +5 V) is multiplied by its attenuverter (knobs 5 to 8 in GLOBAL mode)
and sent to a destination (knobs 13 to 16):

| Destination | Effect at full modulation (±5 V, ATT ±100 %) |
|---|---|
| NOTE | ±2 octaves, in scale degrees |
| GATE | ±16 steps (does not go down to TIE) |
| RATCH | ±3 ratchets |
| ACCUM | ±4 |
| PROB | ±100 % (1/N conditions are not modulated) |
| MUTA | ±100 % |
| SLIDE | ±100 % |
| FIRST, LAST, SHIFT | ±63 steps |
| TRANS | ±7 degrees |

The modulation applies to all steps and is read at the start of each step: a note does not change while
it plays. Several modulations to the same destination add up.

**Transposition**: three ways to transpose **without leaving the scale**:

- knob 12 in GLOBAL mode (−7 to +7 degrees);
- a modulation to TRANS;
- the **TRANSP** input: −5 V … +5 V = −2 … +2 octaves. One degree is 5 V divided by twice the number of
  notes in the scale, about 0.36 V for a 7-note scale. It adds to the other two.

To transpose in semitones (leaving the scale), change the root (knob 10); to change octave, use ▲ ▼.

## Using a MIDI controller

Sequencer Lab does not read MIDI itself: map its controls to those of the controller with VCV Rack's
**MIDI-MAP** module (click a MIDI-MAP slot, touch a control of the module, then move the knob or button
of the controller).

1. Map the module's **16 knobs** to the controller's 16 knobs, in the same order (top row = 1 to 8).
2. Map the **8 pads** and **4 arrows**. MIDI-MAP only uses **CC** messages: set the controller's pads and
   buttons to send CCs in **momentary mode** (127 on press, 0 on release), otherwise long presses and
   shortcuts do not work.
3. In the MIDI-MAP menu, turn **Smooth CC** off: otherwise a knob value glides through intermediate
   values.

The module never moves its knobs: changing mode does not send the knob positions to the new values, and
[pickup](#value-window-and-pickup) prevents jumps. The module sends nothing back to the controller (no
LED feedback): the mode state is read on the screen and on the pad LEDs of the panel.

**Example: Novation Launch Control (mk1).** Its 16 knobs, 8 pads and 4 arrows match the panel exactly.
In the Novation Components software, in a *User* template, set the pads to CC messages in momentary mode
(by default they send notes), then make the mappings in MIDI-MAP. Sequencer Lab is an independent
creation, neither affiliated with nor endorsed by Novation; any controller with 16 knobs and 12 buttons
sending CCs will do.

## Menu

| Item | Function |
|---|---|
| *Knobs after a mode / page change* | **Pickup** (default) or **Jump** |
| *CLOCK input* | What one CLOCK pulse is worth: 1 step, 1 eighth, 1 quarter, 24 PPQN |
| *Swing* | 50 % (off), 54, 58, 62, 66, 70, 75 % |
| *Edited page follows the playhead* | The displayed page follows the step being played |
| *Reset / Randomize the current mode* | Same as ◀ / ▶ + pad, for the displayed mode |
| *Undo / Redo* | Same as ◀ + ▶ |
| *Initialize the sequence* | Resets every mode to its defaults on the 64 steps (can be undone) |

The sequence (64 steps of every mode), global settings, octave, swing, mode, page and Run / Stop state are
saved with the patch.

## Appendix: 4ms MetaModule

Sequencer Lab is also available for the 4ms MetaModule, with the same panel and a screen adapted to the MetaModule's.

- **Without a controller**, the module plays the sequence saved in the patch: you can compose it in
  VCV Rack, then transfer the patch.
- **With a MIDI controller** connected to the MetaModule: make the mappings in VCV Rack with MIDI-MAP
  (see [Using a MIDI controller](#using-a-midi-controller)), then export them with the patch to the
  MetaModule (only CC mappings are carried over, hence the pads set to CC).
- The MetaModule knobs can also be mapped to the module's 16 knobs in a knob set; they act when turned,
  with pickup.
- The module screen is easier to read when the module is shown large on the MetaModule screen. It follows
  the VCV Rack screen with larger text and its own colours: values in yellow, secondary information in
  orange, knob numbers in light grey, steps out of range and modulations set to off in dark grey. The GLOBAL
  page is rearranged in lines, the octave moves to the bottom of the screen, and the value or confirmation
  window replaces the screen content instead of being drawn over it.
- Shortcuts need two buttons held at the same time: use the MIDI controller for them (right-click menus do
  not exist on the MetaModule).

### The screen on the MetaModule

Screenshots from the MetaModule simulator (same rendering as the hardware). The module full screen:

<p align="center"><img src="img/SequencerLab_mm_module.png" alt="Sequencer Lab full screen on the MetaModule" width="480"></p>

To show the screen alone, enlarged: in the module's element list, **Displays > Display 0**. Here is that
view in each mode, with the same sequence (range 1-12: steps 13 to 16 are dark grey; step 6 muted;
octave +1):

<table>
<tr>
<td align="center"><img src="img/SequencerLab_mm_NOTE.png" alt="MetaModule screen: NOTE" width="320"><br>NOTE</td>
<td align="center"><img src="img/SequencerLab_mm_GATE.png" alt="MetaModule screen: GATE (value window: knob 1 turned, not caught yet)" width="320"><br>GATE (value window: knob 1 turned, not caught yet)</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_RATCHET.png" alt="MetaModule screen: RATCHET" width="320"><br>RATCHET</td>
<td align="center"><img src="img/SequencerLab_mm_ACCUM.png" alt="MetaModule screen: ACCUM" width="320"><br>ACCUM</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_PROB.png" alt="MetaModule screen: PROB" width="320"><br>PROB</td>
<td align="center"><img src="img/SequencerLab_mm_MUTATE.png" alt="MetaModule screen: MUTATE" width="320"><br>MUTATE</td>
</tr>
<tr>
<td align="center"><img src="img/SequencerLab_mm_SLIDE.png" alt="MetaModule screen: SLIDE" width="320"><br>SLIDE</td>
<td align="center"><img src="img/SequencerLab_mm_GLOBAL.png" alt="MetaModule screen: GLOBAL" width="320"><br>GLOBAL</td>
</tr>
</table>
