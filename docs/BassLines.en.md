# BASSLINES — User Guide

**Module: BassLines** · 28 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · bass line sequencer

<p align="center"><img src="img/BassLines_panel.png" alt="BassLines panel in VCV Rack" width="504"></p>

BassLines holds **81 bass lines**: acid, house and techno. Put one in each of the **8 patterns**,
switch between them by hand or from Tape 8, vary them without ever losing the original, and edit them with the
mouse, right on the screen. You can also import your own MIDI files.

The module makes **no sound**: it drives the voice of your choice through pitch, gate, velocity, accent and
slide outputs.

## Contents

1. [Getting started](#getting-started)
2. [Reading the screen](#reading-the-screen)
3. [The 8 patterns](#the-8-patterns)
4. [Choosing a line](#choosing-a-line)
5. [Playing](#playing)
6. [Varying](#varying)
7. [Editing on the screen](#editing-on-the-screen)
8. [USER lines and MIDI files](#user-lines-and-midi-files)
9. [Clock, start and pause](#clock-start-and-pause)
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
3. Turn **LINE** to change line, or click its name at the top of the screen to see them all. The **HOUSE** and
   **TECHNO** buttons change style.
4. Press the button under thumbnail **2**: it blinks, and pattern 2 starts at the next bar.
5. Click the grid: the editor opens. A click adds a note, a right click erases it.
6. Close it with **DONE**, then slowly turn **VARIATION** up. Back at zero, the line is intact.

## Reading the screen

| Area | Content |
|---|---|
| **First line** | Shown pattern (green when it is playing), style, number and name of the line; root and tempo (`EXT` with an external clock). While a knob is turned, its name and value appear here |
| **Grid** | The whole loop, with its variations. Orange: accented note. Blue: normal note, darker when soft. White stroke: slide. Grey line: the root. Green bar and white note: the playing step |
| **Middle line** | Current bar (or the step, `STEP 3/7`, when the loop is not 1, 2 or 4 bars), or the playing pattern when you are looking at another one (`PLAYING P1`); what is waiting (`NEXT P3`), or `VARIATION` when the knobs are changing the line |
| **Thumbnails** | The 8 patterns. Green background: playing. White frame: shown. `A5`: line 5 of the ACID style. Orange stroke at the bottom: edited line |

A star after a name (`Cascade*`) also marks an edited line.

## The 8 patterns

Each pattern holds a line, its length and its edits. The buttons sit under their thumbnails, which can be clicked
too.

| Gesture | Effect |
|---|---|
| **Click** (button or thumbnail) | Plays this pattern at the next bar. Clicking the playing pattern cancels the wait |
| **Right click**, or **long press** | Shows this pattern **without playing it**, to prepare it while another one runs |
| **Drag a thumbnail** onto another | Copies it |

The style, LINE, the length and the editor work on the **shown** pattern. The PLAY and VARIATION settings are shared by the
8 patterns.

### From Tape 8 or a voltage

The **PAT** input follows the same rule as SeqFM, SeqTwine, SeqSampler and SeqTracker: **1 V = pattern 1 … 8 V = pattern 8**.
Patch the **PATTERN** output of **Tape 8** to it, and its P1 to P8 markers also change the bass line.

- The requested pattern starts **at once, from step 1**, without waiting for the bar.
- Between two changes, you can pick another pattern by hand. The next change, or the next start, takes over again.
- 0 V, or a voltage above 8 V, requests nothing.

## Choosing a line

| Control | Function |
|---|---|
| **ACID, HOUSE, TECHNO, USER** | The style. Coming back to a style brings back the line you had chosen there. USER holds your own lines, empty at first |
| **LINE** | The line within that style |
| **1, 2, 4 BARS** | Length of the loop, in bars |
| **STEPS** | Length to the step, from 1 to 64. The three buttons go dark when it is not 1, 2 or 4 bars |

- **Library**: a click on the name of the line, at the top of the screen, shows all the lines. The tabs change style, a
  click chooses the line, **DONE** closes it.
- **Length**: every line is written over 4 bars. Usually the first is the motif, the second a variant, the
  third repeats the motif and the fourth wraps up. With 1 bar you only hear the motif: the most hypnotic
  setting.
- **Odd loop**: with STEPS at 7, for example, the line runs over 7 steps and drifts against the drums. Swing and
  pattern changes stay on the 16-step bars. Going back to 1, 2 or 4 bars puts the line back on the beat.
- A change of line or pattern made by hand waits for **the start of the next bar**, and the new line plays from its
  beginning. The menu also offers *At the next step* (right away, keeping the place in the bar) and *At the
  end of the line*.
- The same line can sit in two patterns and be edited in only one of them.

## Playing

| Control | Function |
|---|---|
| **TEMPO** | 30 to 240 BPM. No effect when CLOCK is patched |
| **ROOT** | Root note. Every line follows |
| **OCTAVE** | −2 to +2 octaves |
| **GATE** | Note length. Centre: the length intended for the line. Left: drier. Right: almost tied |
| **SWING** | 50 % (straight) to 75 %: delays every other 1/16 note |

These settings, like the VARIATION ones, are shared by the 8 patterns.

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
| **KEEP** | Writes the result into the playing pattern and sets the knobs back to zero |

A variation repeats identically on every pass until the next NEW: it becomes a new motif rather than constant
randomness. Two identical bars get the same changes.

**To make a track evolve**, send a slow trigger to the **NEW** input with VARIATION around 30 %. **For a
build-up**, modulate **DENSITY** with a slow LFO or an envelope.

**KEEP** only touches the bars you hear: with 1 bar, bars 2 to 4 stay original. **UNDO** reverts KEEP,
but does not put the knobs back where they were.

## Editing on the screen

A click on the grid, or on **EDIT**, opens the editor. The screen shows two bars of the shown line, **without its
variations**. It stays open until **DONE**, and stays on its pattern even if Tape 8 requests another one.

<p align="center"><img src="img/BassLines_edit.png" alt="BassLines editor: grid, ACC, SLD and VEL rows" width="504"></p>

| Gesture | Effect |
|---|---|
| **Click an empty spot** | Adds a note at that height |
| **Drag up or down** | Changes the pitch, in semitones |
| **Drag right or left** | Changes the duration. Covered notes come back if you shorten it within the same gesture |
| **Right click** | Erases the note; drag to erase several |
| **ACC row** | Click: accent. Drag: same setting on several notes |
| **SLD row** | Click: slides to the next note. There must be a note on the next step |
| **VEL row** | Click or drag: velocity |
| **1-2**, **3-4** | The other bars, when the loop is longer than 32 steps |
| **UNDO** | Undo, up to 16 gestures, including KEEP and copying a pattern |

At the top, the screen shows the step and the note under the mouse. You can edit while playing: a change is heard at
once.

Edits are saved in the patch and never change the bank. A pattern keeps the edits of **one line only**: you can
try other lines and come back, as long as you do not edit another one. To keep a line for good, save it to
USER.

## USER lines and MIDI files

The **USER** style offers 64 places, saved in the patch. Everything is in the menu (right-click the panel):

- *Save the line to USER*: copies the shown line, with its edits but without its variations. Press
  KEEP first to include them.
- *USER lines*: import, export, and for each line rename it, put it in the shown pattern or delete it.
- *Export USER lines…* writes a `.basslines` file, to be imported in another patch. Importing **adds** the
  lines, without replacing those already there.

### Importing MIDI

Choose *USER lines > Import a MIDI file…*, or **drop one or more `.mid` files on the module**. The screen
shows the number it was given (`ADDED: USER 5`). Then press USER and pick the line.

The file is converted as follows:

- reading starts at the first bar that contains a note, and takes 1, 2 or 4 bars of 4 beats;
- notes are snapped to **1/16 notes**: triplets and shorter notes are approximated;
- with several tracks, the lowest one is kept, drums excluded; in a chord, the lowest note;
- the **first note** becomes the root, and therefore follows ROOT;
- two **overlapping** notes give a **slide**;
- a **velocity of 100 or more** gives an **accent**, unless every note has the same velocity.

Before sharing a patch or a `.basslines` file, check that the licence of the original MIDI files allows it.

## Clock, start and pause

- **CLOCK not patched**: internal clock, set by TEMPO.
- **CLOCK patched**: one pulse = one 1/16 note. The menu also offers 1/8 notes, 1/4 notes and 24 PPQN. If the
  clock stops, so does the line.
- **RESET**: back to step 1.
- **RUN not patched**: the module always plays.
- **RUN and RESET both patched**: RUN becomes **pause / resume**, and only RESET goes back to step 1. After a pause, the
  line resumes exactly where it stopped, held note included.
- **RUN alone**: every start begins at step 1.

**With Tape 8**: patch **CLK**, **RST**, **RUN** and **PATTERN** to CLOCK, RESET, RUN and PAT. Tape 8 sends a RESET at every
start: if you start playback in the middle of a pattern, BassLines plays the right pattern, but from its step 1.

## Inputs and outputs

| Inputs | |
|---|---|
| **CLOCK** | Clock |
| **RESET** | Back to step 1 |
| **RUN** | Gate: high = play. Pause if RESET is patched too |
| **PAT** | Pattern: 1 V = 1 … 8 V = 8. Acts when the value changes, and at every start |
| **TRANSP** | Transposition, 1 V/oct, read at the start of each note |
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
| *Choose a line* | Pick the line of the shown pattern by name |
| *Copy to* | Copy the shown pattern to another one |
| *Save the line to USER* | Keep the shown line |
| *Undo the last edit* | Undo the last edit |
| *USER lines* | Import, export, rename, place, delete |
| *Patterns and lines change* | Changes made by hand: At the next bar (default), at the next step, at the end of the line |
| *CLOCK input: one pulse is* | 1/16 note (default), 1/8 note, 1/4 note, 24 PPQN |
| *Slide on V/OCT* | For voices without a slide input |

**Randomize** only changes the lines of the 8 patterns, within their style, and the draw of the variations. **Initialize** clears
the edits but keeps the USER lines.

## List of lines

Hover over LINE to see the suggested tempo next to the name.

**ACID**: 1 Clear Pedal · 2 Semitone · 3 Cascade · 4 Three On Four · 5 Rubber · 6 Call Response · 7 Tritone · 8 Droplet · 9 Machine · 10 Spiral · 11 Miniature · 12 Zigzag · 13 Slow Climb · 14 Crack · 15 Nervous · 16 Dorian · 17 Air Pockets · 18 Tailspin · 19 Below Ground · 20 Arabesque · 21 Double Game · 22 Soft Acid · 23 Whiplash · 24 Signal · 25 Seven Steps · 26 Half Steps · 27 The Call · 28 Full Sun · 29 Tightrope

**HOUSE**: 1 Offbeat · 2 Octaves · 3 Deep · 4 Organ · 5 Simple Riff · 6 Filtered · 7 Night · 8 Rebound · 9 Walk · 10 Disco · 11 Velvet · 12 Sway · 13 Heel · 14 Tribal · 15 Avenue · 16 Spring · 17 Two Chords · 18 Almost Nothing · 19 Bouncy · 20 Glide · 21 Cellar · 22 Punctuation · 23 Daybreak · 24 Chromatic · 25 Chromatic Walk

**TECHNO**: 1 Rolling · 2 Gallop · 3 Hammered · 4 Detroit · 5 Five Steps · 6 Hypnosis · 7 Steel · 8 Tension · 9 Piston · 10 Rail · 11 Radar · 12 Chain · 13 Factory · 14 Warehouse · 15 Black Loop · 16 Pendulum · 17 Three Steps · 18 Siren · 19 Heartbeat · 20 Steam · 21 Concrete · 22 Orbit · 23 Seven On Four · 24 Fracture · 25 Turbine · 26 Submarine · 27 Periscope

A few of them turn against the kick: *Seven Steps* (acid), *Five Steps* and *Seven On Four* (techno) repeat a
motif of 5 or 7 steps. Listen to them over 4 bars.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| No notes | CLOCK is patched but the clock is not running (`WAITING FOR CLOCK`), RUN is patched and at 0 V (`STOPPED`, `PAUSED`), or the chosen USER line is empty (`(empty)`) |
| The line plays 2 or 4 times too fast or too slow | The clock does not send 1/16 notes: set *CLOCK input* in the menu |
| The style and the length do not change what you hear | The screen shows another pattern (`PLAYING P1`): click the playing one |
| No slide | SLIDE is not patched, or the voice has no slide input: turn on *Slide on V/OCT* |
| Every note is accented | VELOCITY is patched to the accent input: use ACCENT |
| The line does not sound like the one in the bank | A VARIATION knob is not at zero (`VARIATION` on the screen), or the line has been edited (star) |
| Too low or too high | OCTAVE, or the tuning of the voice |

## Appendix: 4ms MetaModule

BassLines is also available for the 4ms MetaModule, with the same lines and the same settings.

<p align="center"><img src="img/BassLines_mm_play.png" alt="Screen on the MetaModule, playing" width="480"></p>

Screenshot from the MetaModule simulator. To show the screen alone, enlarged: in the module's element list,
**Displays > Display 0**.

- **Editing**: it is done with the mouse, so only in VCV Rack. Edits travel with the patch.
- **Suggested knobs** for a performance knob set: LINE, DENSITY, VARIATION, ACCENT, SLIDE, GATE, SWING, plus the
  knobs of the voice.
- **Suggested buttons** (MIDI controller or mapped buttons): the 8 patterns, NEW, KEEP. A **long press** on a pattern
  shows it without playing it. Copying a pattern is in the module's menu.
- **Files**: importing and exporting use the SD card or a USB drive, one file at a time. The easiest way is to
  prepare your USER lines in VCV Rack: they travel with the patch. Renaming only exists in VCV Rack.
- KEEP sets the knobs **of the module** back to zero. If a MetaModule knob is mapped to VARIATION, it stays
  where it physically is: turn it back to zero too, or the variation returns at the first movement.
