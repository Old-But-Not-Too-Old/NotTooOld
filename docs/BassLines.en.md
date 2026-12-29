# BASSLINES — User Guide

**Module: BassLines** · 36 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · bass line sequencer

<p align="center"><img src="img/BassLines_panel.png" alt="BassLines panel in VCV Rack" width="648"></p>

BassLines holds **81 bass lines**: acid, house and techno. Pick four of them, switch from one to another or
chain them, vary them without ever losing the original, and edit them step by step. You can also import
your own MIDI files.

The module makes **no sound**: it drives the voice of your choice through pitch, gate, velocity, accent and
slide outputs.

## Contents

1. [Getting started](#getting-started)
2. [Reading the screen](#reading-the-screen)
3. [Picking: slots A to D](#picking-slots-a-to-d)
4. [Chaining: CHAIN](#chaining-chain)
5. [Playing](#playing)
6. [Varying](#varying)
7. [Editing step by step](#editing-step-by-step)
8. [USER lines and MIDI files](#user-lines-and-midi-files)
9. [Clock and reset](#clock-and-reset)
10. [Inputs and outputs](#inputs-and-outputs)
11. [Menu](#menu)
12. [List of lines](#list-of-lines)
13. [Troubleshooting](#troubleshooting)
14. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## Getting started

1. Patch **V/OCT** and **GATE** to a voice. If it has accent and slide inputs, like **Acid303**, patch
   **ACCENT** and **SLIDE** too: they give the acid lines their character.
2. Without a clock, the module plays right away at **126 BPM**. To sync it, patch a **1/16-note** clock to
   **CLOCK**.
3. Turn **LINE** on row **A** to change line, and **STYLE** to move to house or techno.
4. Press **B**: its button blinks, and line B starts at the next bar.
5. Press **CHAIN**: the four lines now follow one another on their own.
6. Slowly turn **VARIATION** up. Back at zero, the original line is intact.

## Reading the screen

<p align="center"><img src="img/BassLines_screen.png" alt="BassLines screen" width="520"></p>

| Area | Content |
|---|---|
| **First line** | Style, number and name of the playing line; root and tempo (`EXT` with an external clock). While a knob is turned, its name and value appear here |
| **Grid** | The whole loop, with its variations. Orange: accented note. Blue: normal note. White stroke: slide. Grey line: the root. White: the playing step |
| **Middle line** | Current bar, chain order, and on the right what is waiting (`NEXT B`), or `VARIATION` when the knobs are changing the line |
| **Bottom** | The four slots. `L4 B8`: LENGTH = 4 bars, BARS = 8 bars; `B-`: skipped by the chain |

A star after a name (`Cascade*`) marks an edited line.

## Picking: slots A to D

Each row has its own controls:

| Control | Function |
|---|---|
| **PLAY** | Plays this slot. Green: playing. Blinking orange: waiting. Pressing the playing slot again cancels the wait |
| **STYLE** | ACID, HOUSE, TECHNO or USER (your own lines, empty at first) |
| **LINE** | The line within that style |
| **LENGTH** | 1, 2 or 4 bars |
| **BARS** | Duration in the chain: OFF, 1, 2, 4, 8 or 16 bars |

- **LENGTH**: every line is written over 4 bars. Usually the first is the motif, the second a variant, the
  third repeats the motif and the fourth wraps up. With 1 bar you only hear the motif: the most hypnotic
  setting.
- A change of slot or line waits for **the start of the next bar**, and the new line plays from its
  beginning. The menu also offers *At the next step* (right away, keeping the place in the bar) and *At the
  end of the line*.
- To pick a line by name: right-click, *Slot A: choose a line*. You can also right-click LINE and type a
  number.
- The same line can sit in two slots and be edited in only one of them.

## Chaining: CHAIN

With **CHAIN** lit, each slot plays for **BARS** bars, then hands over to the next. Slots set to OFF are
skipped.

**Example:** A = 8, B = 4, C = OFF, D = 4 gives 8 bars of A, 4 of B, 4 of D, then back to A.

- **BARS longer than LENGTH**: the line repeats.
- **BARS shorter than LENGTH**: the line is cut short. Handy for a one-bar turnaround.
- **Pressing PLAY** while chaining: the chain jumps to that slot and carries on from there. If it is OFF,
  its line plays once.

| ORDER | Result with all four slots |
|---|---|
| **ABCD** | A, B, C, D, A… |
| **ABACAD** | A comes back in between: A, B, A, C, A, D… If A is OFF, same as ABCD |
| **RND** | Random, never the same slot twice in a row |

## Playing

| Control | Function |
|---|---|
| **TEMPO** | 30 to 240 BPM. No effect when CLOCK is patched |
| **ROOT** | Root note. Every line follows |
| **OCTAVE** | −2 to +2 octaves |
| **GATE** | Note length. Centre: the length intended for the line. Left: drier. Right: almost tied |
| **SWING** | 50 % (straight) to 75 %: delays every other 1/16 note |

These settings, like those of the VARIATION section, are shared by the four slots.

## Varying

These knobs transform the line on the fly without modifying it. **At the centre (at zero for VARIATION), you
get exactly the original back.**

| Control | Effect |
|---|---|
| **DENSITY** | Left: removes notes, the least important first. Right: fills the rests, leaving the beats (where the kick is) for last |
| **VARIATION** | Changes some notes and shifts a few, using the pitches of the line itself, so the mood is kept |
| **ACCENT** | Fewer or more accents |
| **SLIDE** | Fewer or more slides |
| **ROTATE** | Shifts the line by −8 to +8 steps |
| **NEW** | New draw: other notes change, same settings. No effect when the knobs are at zero (ROTATE does not depend on the draw) |
| **KEEP** | Writes the result into the playing slot and sets the knobs back to zero |

A variation repeats identically on every pass until the next NEW: it becomes a new motif rather than constant
randomness. Two identical bars get the same changes.

**To make a track evolve**, send a slow trigger to the **NEW** input with VARIATION around 30 %. **For a
build-up**, modulate **DENSITY** with a slow LFO or an envelope.

**KEEP** only touches the bars you hear: with LENGTH = 1, bars 2 to 4 stay original. **UNDO** reverts KEEP,
but does not put the knobs back where they were.

## Editing step by step

Turning **STEP** or clicking the grid opens the **edit view**: the screen shows two bars, the selected step
in brown, and `EDIT` with the letter of the slot. This is the line **without its variations**. After 8 seconds
without any action, the screen goes back to the playing line.

Editing stays on the slot where it started, even if the chain moves on.

### With the controls

| Control | Function |
|---|---|
| **STEP** | Step to edit (1 to 64) |
| **NOTE** | Moves the note of this step up or down, in semitones |
| **ON / OFF** | Adds or removes the note |
| **ACCENT** | Accent |
| **SLIDE** | Slides to the next note. There must be a note on the next step |
| **TIE** | Holds the previous note |
| **UNDO** | Undo, up to 16 times |

### With the mouse

| Gesture | Effect |
|---|---|
| **First click on the grid** | Opens the edit view at that place, without changing anything |
| **Click in a column** | Puts the note at that height |
| **Drag a note vertically** | Changes its pitch |
| **Double-click a note** | Removes it |
| **Right-click a step** | Note, accent, slide, tie, velocity, undo |
| **Click `BARS 1-2 >`** | Shows the other two bars |
| **Click `EDIT A [X]`** | Closes the edit view |
| **Click a name at the bottom** | Plays that slot |

Edits are saved in the patch and never change the bank. A slot keeps the edits of **one line only**: you can
try other lines and come back, as long as you do not edit another one. To keep a line for good, save it to
USER.

## USER lines and MIDI files

The **USER** style offers 64 places, saved in the patch. Everything is in the menu (right-click the panel):

- *Save the playing line to USER*: copies the playing line, with its edits but without its variations. Press
  KEEP first to include them.
- *USER lines*: import, export, and for each line rename it, put it in a slot or delete it.
- *Export USER lines…* writes a `.basslines` file, to be imported in another patch. Importing **adds** the
  lines, without replacing those already there.

### Importing MIDI

Choose *USER lines > Import a MIDI file…*, or **drop one or more `.mid` files on the module**. The screen
shows the number it was given (`ADDED: USER 5`). Then set STYLE to USER and pick the line.

The file is converted as follows:

- reading starts at the first bar that contains a note, and takes 1, 2 or 4 bars of 4 beats;
- notes are snapped to **1/16 notes**: triplets and shorter notes are approximated;
- with several tracks, the lowest one is kept, drums excluded; in a chord, the lowest note;
- the **first note** becomes the root, and therefore follows ROOT;
- two **overlapping** notes give a **slide**;
- a **velocity of 100 or more** gives an **accent**, unless every note has the same velocity.

Before sharing a patch or a `.basslines` file, check that the licence of the original MIDI files allows it.

## Clock and reset

- **CLOCK not patched**: internal clock, set by TEMPO.
- **CLOCK patched**: one pulse = one 1/16 note. The menu also offers 1/8 notes, 1/4 notes and 24 PPQN. If the
  clock stops, so does the line.
- **RESET**: back to the first step. With CHAIN, back to the first active slot.

## Inputs and outputs

| Inputs | |
|---|---|
| **CLOCK** | Clock |
| **RESET** | Back to the first step |
| **TRANSP** | Transposition, 1 V/oct, read at the start of each note |
| **SLOT** | Slot: 0 V = A, 1 V = B, 2 V = C, 3 V = D. Acts when the value changes |
| **NEW** | Trigger: new draw |
| **DENSITY**, **VARIATION** | Added to the knob, 5 V = full range |

| Outputs | |
|---|---|
| **V/OCT** | Pitch. Holds the last note during rests |
| **GATE** | 10 V. Stays high during a slide or a tie |
| **VELOCITY** | 0 to 10 V, for every note |
| **ACCENT** | 10 V on accented notes, 0 V otherwise |
| **SLIDE** | 10 V during the note being slid to |
| **EOC** | Pulse at the end of the line |

**The slide is made by the voice**, from SLIDE. If it has no slide input, turn on *Slide on V/OCT* in the
menu: BassLines then glides the pitch itself.

**VELOCITY or ACCENT?** ACCENT only marks the strong notes: this is the output for the accent input of an acid
voice. VELOCITY suits a VCA or the opening of a filter.

## Menu

| Entry | Function |
|---|---|
| *Slot A … D: choose a line* | Pick a line by name |
| *Save the playing line to USER* | Keep the playing line |
| *USER lines* | Import, export, rename, place, delete |
| *Slots and lines change* | At the next bar (default), at the next step, at the end of the line |
| *CLOCK input: one pulse is* | 1/16 note (default), 1/8 note, 1/4 note, 24 PPQN |
| *Slide on V/OCT* | For voices without a slide input |

**Randomize** only changes the lines of the four slots and the draw of the variations. **Initialize** clears
the edits but keeps the USER lines.

## List of lines

Hover over LINE to see the suggested tempo next to the name.

**ACID**: 1 Clear Pedal · 2 Semitone · 3 Cascade · 4 Three On Four · 5 Rubber · 6 Call Response · 7 Tritone · 8 Droplet · 9 Machine · 10 Spiral · 11 Miniature · 12 Zigzag · 13 Slow Climb · 14 Crack · 15 Nervous · 16 Dorian · 17 Air Pockets · 18 Tailspin · 19 Below Ground · 20 Arabesque · 21 Double Game · 22 Soft Acid · 23 Whiplash · 24 Signal · 25 Seven Steps · 26 Half Steps · 27 The Call · 28 Full Sun · 29 Tightrope

**HOUSE**: 1 Offbeat · 2 Octaves · 3 Deep · 4 Organ · 5 Simple Riff · 6 Filtered · 7 Night · 8 Rebound · 9 Walk · 10 Disco · 11 Velvet · 12 Sway · 13 Heel · 14 Tribal · 15 Avenue · 16 Spring · 17 Two Chords · 18 Almost Nothing · 19 Bouncy · 20 Glide · 21 Cellar · 22 Punctuation · 23 Daybreak · 24 Chromatic · 25 Chromatic Walk

**TECHNO**: 1 Rolling · 2 Gallop · 3 Hammered · 4 Detroit · 5 Five Steps · 6 Hypnosis · 7 Steel · 8 Tension · 9 Piston · 10 Rail · 11 Radar · 12 Chain · 13 Factory · 14 Warehouse · 15 Black Loop · 16 Pendulum · 17 Three Steps · 18 Siren · 19 Heartbeat · 20 Steam · 21 Concrete · 22 Orbit · 23 Seven On Four · 24 Fracture · 25 Turbine · 26 Submarine · 27 Periscope

A few of them turn against the kick: *Seven Steps* (acid), *Five Steps* and *Seven On Four* (techno) repeat a
motif of 5 or 7 steps. Listen to them with LENGTH = 4.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| No notes | CLOCK is patched but the clock is not running (`WAITING FOR CLOCK`), or STYLE is on USER with an empty place (`(empty)`) |
| The line plays 2 or 4 times too fast or too slow | The clock does not send 1/16 notes: set *CLOCK input* in the menu |
| No slide | SLIDE is not patched, or the voice has no slide input: turn on *Slide on V/OCT* |
| Every note is accented | VELOCITY is patched to the accent input: use ACCENT |
| The line does not sound like the one in the bank | A VARIATION knob is not at zero (`VARIATION` on the screen), or the line has been edited (star) |
| Too low or too high | OCTAVE, or the tuning of the voice |

## Appendix: 4ms MetaModule

BassLines is also available for the 4ms MetaModule, with the same lines and the same settings.

<p align="center"><img src="img/BassLines_mm_play.png" alt="Screen on the MetaModule, playing" width="480"></p>

<p align="center"><img src="img/BassLines_mm_edit.png" alt="Screen on the MetaModule, editing" width="480"></p>

Screenshots from the MetaModule simulator. To show the screen alone, enlarged: in the module's element list,
**Displays > Display 0**.

- **Editing**: there is no mouse, so use STEP, NOTE and the buttons of the EDIT section.
- **Suggested knobs** for a performance knob set: DENSITY, VARIATION, ACCENT, SLIDE, GATE, SWING, LINE A to D,
  plus two knobs of the voice.
- **Suggested buttons** (MIDI controller or mapped buttons): PLAY A to D, CHAIN, NEW, KEEP.
- **Files**: importing and exporting use the SD card or a USB drive, one file at a time. The easiest way is to
  prepare your USER lines in VCV Rack: they travel with the patch. Renaming only exists in VCV Rack.
- KEEP sets the knobs **of the module** back to zero. If a MetaModule knob is mapped to VARIATION, it stays
  where it physically is: turn it back to zero too, or the variation returns at the first movement.
