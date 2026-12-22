# GRIDTRIG — User Guide

**Module: GridTrig** · 6 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · trigger sequencer

<p align="center"><img src="img/GridTrig_panel.png" alt="GridTrig panel in VCV Rack" width="108"></p>

GridTrig is a trigger sequencer with **8 tracks of 64 steps**, made for drums and rhythms. It has no
knobs: **everything is played on an 8 × 8 MIDI grid** with bicolour LEDs, such as the Novation Launchpad
Mini (first generation). The grid shows the steps of the chosen track, and the module itself lights each
LED red, green or amber to show what plays and how it is set.

What it offers:

- 8 gate outputs, one per track, each with its own loop length (polymetry) and speed;
- two **patterns, A and B**, per track, switched at the end of the loop;
- a **Fill** mode: steps that only play while the Fill is on, others that fall silent;
- **swing** per track, **ratchets** (×2 to ×4), **probability** and **conditions** per step;
- **Euclidean** fill, rotation, random steps and gates, solo and mute.

## 1. Panel

| Element | Role |
|---|---|
| **CLOCK** | Clock: one pulse per step (1 V threshold) |
| **RESET** | Rising edge: the next clock pulse plays the first step of every track |
| **MIDI LED** | Blinks on each message received from the controller |
| **GATES A to H** | One 0 / 10 V output per track, with its LED |

## 2. Getting started

1. **Connect the controller** over USB, then add GridTrig. The module selects the first MIDI device whose
   name contains "Launchpad", as input and output. For another controller, choose it in the module menu
   (right-click): *Controller MIDI input* and *Controller MIDI output (LEDs)*.
2. **Patch a clock** into CLOCK, **one pulse per step** (for example sixteenth notes), and if possible a
   reset into RESET.
3. **Patch GATE A** into a drum module.
4. **Press some pads**: they light green, these are the active steps of track A. The red playhead runs
   across the grid from left to right and top to bottom.
5. Press **B** (right of the grid) to move to track B, and so on.

If the LEDs no longer match the module (controller unplugged and plugged back in), they recover by
themselves within a few seconds; *Resync controller LEDs*, in the menu, redraws them at once.

## 3. The controller

<p align="center"><img src="img/GridTrig_en_controller.svg" alt="The controller: buttons 1 to 8 on top, 64-step grid, buttons A to H on the right" width="760"></p>

- **The grid** shows the **64 steps of the selected track**, in playing order: steps 1 to 8 on the first
  row, 9 to 16 on the second, and so on.
- **Buttons A to H** are the 8 tracks. What they do depends on the mode (select, switch pattern, solo,
  mute…).
- **Buttons 1 to 8** have two uses:
    - **short press** (under 0.4 s, touching nothing else): chooses a **mode**;
    - **held**: acts as a **modifier** while held (for example 1 held + pads = playback range).

The LEDs use three colours, red, green and amber, each **full** or **dim**. Some **blink**: they are drawn
half-filled in this guide's figures.

## 4. Tracks, steps and patterns

Each **track** has two **patterns**, A and B; one plays at a time. A pattern holds:

- **64 steps**, each with its **state** (see below), its **gate length** (10 to 100 %, 50 % by default),
  its **condition** (play every loop, or one loop in 2, 3 or 4), its **probability** (20 to 100 %) and its
  **ratchet** (1 to 4 triggers within the step);
- its **playback range**: a first and a last step (1 and 64 by default). The track loops over this range;
  tracks of different lengths drift against each other (polymetry).

These belong to the track and are shared by A and B: **speed**, **swing**, **solo** and **mute**.

A step has four **states**, depending on whether it plays normally and when the track is **in Fill**:

| State | Plays normally | Plays in Fill |
|---|---|---|
| off | no | no |
| **STEP** | yes | yes |
| **FILL** | no | yes |
| **NO FILL** | yes | no |

A step is **active** if it plays normally (STEP or NO FILL). All edits apply to the track's **playing
pattern**.

## 5. The modes (buttons 1 to 8)

<p align="center"><img src="img/GridTrig_en_modes.svg" alt="The eight modes and the colour of their button" width="800"></p>

A short press on a button 1 to 8 chooses its mode; **one mode is active at a time** and its button is lit
in its colour. Another short press on the active mode's button goes back to **STEPS** mode. Gestures with
a held button ([section 6](#6-gestures-with-a-held-button)) work in every mode.

| Button | Mode | Pads… | Buttons A–H… |
|---|---|---|---|
| 1 | **STEPS** (at start) | turn steps on / off | select the track |
| 2 | **FILL** | set the Fill steps | held: put the track in Fill; short press: select |
| 3 | **PATTERN** | as in STEPS mode | switch the track from A to B or B to A, and show it |
| 4 | **SPEED** | set speed and swing | select the track |
| 5 | **RATCHET** | set the ratchets | select the track |
| 6 | **GATE** | set the gate lengths | select the track |
| 7 | **SOLO** | as in STEPS mode | solo / unsolo |
| 8 | **MUTE** | as in STEPS mode | mute / unmute |

A pad acts **on release** (except in SPEED mode, where it acts on press): this lets you hold it to set
the step ([section 7](#7-setting-a-step-pad-held)).

### 5.1 STEPS (button 1)

<p align="center"><img src="img/GridTrig_en_view_steps.svg" alt="STEPS mode: colours of the grid and of buttons A to H" width="720"></p>

- A pad turns the step on (green) or off. Pressing a FILL step makes it a STEP.
- The **first** and **last** steps of the range are always visible: red if active, amber otherwise. Steps
  outside the range are off.
- An active step with a condition or a probability is **dim green**.
- The **playhead** is red on an inactive step, amber on an active one.
- FILL steps do not show in this mode.

### 5.2 FILL (button 2)

<p align="center"><img src="img/GridTrig_en_view_fill.svg" alt="FILL mode: colours of the four step states" width="720"></p>

- A pad on a step that is off makes it a **FILL** step (amber), and back.
- A pad on an active step makes it a **NO FILL** step (dim red): it will be silent during the Fill.
  Press again: it is a STEP again.
- **Holding a button A–H** puts that track in Fill **at once**, as long as it is held; several tracks at a
  time are possible. The button blinks amber.
- **A short press** on A–H (under 0.4 s) selects the track. If a Fill step falls during that short press,
  it plays.

See also [Fill](#82-fill) for the other ways to start a Fill.

### 5.3 PATTERN (button 3)

- Pressing a button A–H **selects the track** (the grid shows it) and **switches its pattern** on release:
  A → B or B → A.
- Buttons pressed **together** form a group: every track of the group switches when the last button is
  released.
- The switch happens **at the end of the track's loop** (see [Patterns A and B](#81-patterns-a-and-b)).
  Meanwhile, the button blinks between green and amber.
- A–H colours: **green** = pattern A playing, **amber** = pattern B playing; the track shown blinks in its
  colour.

### 5.4 SPEED (button 4)

<p align="center"><img src="img/GridTrig_en_menu_rate.svg" alt="Speed and swing menu" width="760"></p>

The grid becomes the speed and swing menu of the selected track; buttons A–H change track without leaving
the menu.

- **Row 1**: ÷8, ÷4, ÷3, ÷2, **×1**, ×2, ×3, ×4.
- **Row 2**: ×2/3, ×3/4, ×3/2, ×4/3.
- **Row 4**: the track's swing, from 50 % (none) to 75 %.
- **Row 5**: the same swing for all 8 tracks; the value is red if every track has it.

The same menu shows while button 4 is held, without changing mode. Details in
[Speed and swing](#83-speed-and-swing).

### 5.5 RATCHET (button 5)

<p align="center"><img src="img/GridTrig_en_view_ratchet.svg" alt="RATCHET mode: colours from ×1 to ×4" width="720"></p>

A pad on a step that plays (normally or in Fill) cycles its ratchet: ×1 → ×2 → ×3 → ×4 → ×1. A ×3 step
gives three quick triggers within the step. Steps that are off do not react.

### 5.6 GATE (button 6)

<p align="center"><img src="img/GridTrig_en_view_gate.svg" alt="GATE mode: colours of the gate lengths" width="720"></p>

A pad on a step that plays cycles its gate length: 20 → 40 → 60 → 80 → 100 → 20 %. The colour shows the
nearest 20 % level (the default, 50 %, shows as 60 %). Steps that are off do not react.

### 5.7 SOLO and MUTE (buttons 7 and 8)

- A button A–H solos the track (SOLO mode) or mutes it (MUTE mode), or the reverse if it already was,
  **on release**.
- Buttons pressed **together** form a group: every track of the group toggles when the last button is
  released. Handy to cut or bring back several tracks at exactly the same time.
- A track cannot be soloed and muted at once: soloing it removes its mute, and the other way round.
- If at least one track is soloed, only the soloed tracks play.
- In these two modes, A–H do not select a track: switch to another mode for that. Pads still edit the
  selected track.

### 5.8 Buttons A–H in each mode

<p align="center"><img src="img/GridTrig_en_tracks.svg" alt="Colours of buttons A to H in each mode" width="820"></p>

## 6. Gestures with a held button

**Hold** a button (white in the figures), **then** press the others (blue). The order matters:
**button then pad** = modifier; **pad then button** = step setting
([section 7](#7-setting-a-step-pad-held)).

<p align="center"><img src="img/GridTrig_en_gestures_held.svg" alt="Gestures with buttons 1, 2 and 3 held" width="840"></p>

<p align="center"><img src="img/GridTrig_en_gestures_held2.svg" alt="Gestures with buttons 4 to 8 held, and with a button A to H held" width="840"></p>

| Gesture | Action |
|---|---|
| **1** + 1st pad | **First** step of the range. If the last step was before it, it follows |
| **1** + next pads | **Last** step; if it is before the first pad, the two are swapped. To change only the last step: 1 + current first step, then the new last step |
| **1** + A–H | **Initializes the track**: patterns A and B cleared, range 1–64, pattern A, solo and mute off, speed ×1, swing 50 %. Playback carries on where it is |
| **1** then **2** | **Continuous Fill** on all tracks: on / off |
| **2** + pad n | **Euclidean**: n steps spread as evenly as possible over the range, the first on the first step. In FILL mode, writes Fill steps on the free steps |
| **2** + **1** / **2** + **3** | **Rotates** the steps of the range by one step to the left / right, with all their settings |
| **2** + A–H | **Temporary Fill** on these tracks, until 2 is released |
| **3** + pads | **Pattern menu** ([section 8.1](#81-patterns-a-and-b)) |
| **3** + A–H | Marks the tracks (press again to unmark); they switch pattern when 3 is released |
| **4** + pads | **Speed and swing** menu, while held |
| **4** + A–H | Chooses the track set in the menu |
| **5** + A–H | **Random gate lengths** (10 to 100 %) on the 64 steps |
| **6** + A–H | **Random steps**: each step active with a chance of about one in three (in FILL mode: Fill steps) |
| **7** + A–H | Marks the tracks; solo / unsolo when 7 is released |
| **8** + A–H | Marks the tracks; mute / unmute when 8 is released |
| A–H + **4** | Speed ×1 |
| A–H + **5** | Fixed 50 % gate lengths |

- A held button does not change the selected track when A–H is pressed (except 4).
- Mind the order: **1 then 2** starts the continuous Fill, **2 then 1** rotates.
- "A–H + 4" and "A–H + 5" only work in the modes where A–H select (STEPS, SPEED, RATCHET, GATE), to avoid
  mistakes in MUTE or SOLO mode.
- The Euclidean fill is a one-off: it rewrites the steps, which you then touch up by hand; it is not
  recomputed when the range changes.

## 7. Setting a step (pad held)

<p align="center"><img src="img/GridTrig_en_gestures_pad.svg" alt="Gestures with a held pad" width="840"></p>

Hold a pad, **then** press a button:

| Gesture | Action |
|---|---|
| pad + **1** to **5** | **Probability** that the step plays: 20, 40, 60, 80, 100 %. The step then plays every loop |
| pad + **6**, **7**, **8** | **Condition**: the step plays one loop in 2, 3 or 4 (probability back to 100 %). The same condition again: every loop |
| pad + A–H | **Stack**: same action as pressing this pad, but on track A–H, without selecting it. To place a step on several tracks at once |

<p align="center"><img src="img/GridTrig_en_step_edit.svg" alt="Pad held: buttons 1 to 8 and A to H show the step settings" width="760"></p>

- After **0.3 s** of holding (or as soon as a button is pressed), buttons 1 to 8 show the step setting:
  the probability in amber, or the condition in red. Buttons A–H show the tracks that have this step. A
  short press on a pad therefore leaves these LEDs alone.
- Probability and condition are exclusive: a step has one or the other.
- Stacking follows the mode: in FILL mode it places a Fill step; in RATCHET mode it cycles the ratchet,
  and so on.
- A pad held then released without pressing a button acts as usual.

## 8. Details

### 8.1 Patterns A and B

<p align="center"><img src="img/GridTrig_en_menu_pattern.svg" alt="Pattern menu" width="760"></p>

The **pattern menu** shows while button 3 is held:

| Pad | Action |
|---|---|
| **A** (pad 1) | All tracks switch to A |
| **B** (pad 2) | All tracks switch to B |
| **C1** (pad 57) | Copies the selected track's playing pattern into its other pattern |
| **C8** (pad 58) | Same copy for the 8 tracks |
| **X** (pad 64) | Clears the selected track's other pattern |

- A pattern switch happens when the track **comes back to its first step**: the current loop ends, then
  the new pattern starts from its own first step. The rhythm is never broken.
- Conditions start over: the first loop of the new pattern plays all its conditions.
- After a reset, or before the first clock, the switch is immediate.
- Asking for the switch twice before the end of the loop cancels it.
- Button 3 blinks while a switch is pending.

**Example**: build A; hold 3 and press C1 (copy into B); hold 3, press the track, release 3: B starts at
the end of the loop, and you edit it while listening.

### 8.2 Fill

A track is in Fill when one of these is on:

- **FILL mode**, button A–H held (that track);
- **2 held + A–H** (those tracks, until 2 is released), in any mode;
- **1 then 2**: continuous Fill on all tracks, until the next 1 then 2.

In Fill, a track plays its STEP and FILL steps and is silent on its NO FILL steps. Going in and out of
Fill takes effect from the next step. Button 2 blinks as soon as a track is in Fill.

### 8.3 Speed and swing

- **Speed**: a track plays **p steps every q clock pulses**, evenly spread. ÷4 plays one step every 4
  clocks, ×3/2 three steps every two clocks. Slow tracks stay locked to the others: a ÷4 track plays on
  clocks 1, 5, 9… counted from the reset. A speed change takes effect at the next group of clocks.
- **Swing**: every other step is delayed. At 75 %, it plays halfway between its place and the next step.
  For a ×1 track, the swing follows the clock: all tracks at the same speed swing together, even with odd
  lengths. A ×2 track swings in subdivisions twice as fine. A step's gate and ratchets follow its actual
  length (longer for the first step of the pair, shorter for the second).

### 8.4 Ratchets, gates, probability, conditions

- A **×N** step gives N triggers evenly spread over its length; each lasts the step's gate length divided
  by N.
- The **gate length** is a fraction of the step length (clock period, speed and swing included). Two
  consecutive steps at 100 % are separated by a 1 ms gap, so that the next module sees two triggers.
- The **probability** is drawn on every pass; the **condition** counts the track's loops since the reset
  (or the last pattern switch). A "one loop in 2" condition plays on loops 1, 3, 5…
- Condition and probability apply to the whole step, ratchets included.

### 8.5 Clock and reset

- CLOCK expects **one pulse per step** at speed ×1. The module measures the time between two pulses to
  set the length of gates, ratchets and swing; until it has seen two pulses, it assumes 0.125 s.
- After an edge on RESET, the next clock pulse plays the **first step** of every track. Pending pattern
  switches apply at once.
- If the range is shortened during playback and the playhead ends up outside it, the track restarts from
  its first step.

## 9. Menu and saving

Module menu (right-click):

| Item | Role |
|---|---|
| **Controller MIDI input** | MIDI driver and device the presses come from (all channels) |
| **Controller MIDI output (LEDs)** | MIDI driver and device the LEDs are sent to (channel 1) |
| **Resync controller LEDs** | Redraws every LED of the controller |

- Saved with the patch: both patterns of each track, the playing pattern, speed, swing, solo and mute,
  the selected track and the MIDI ports.
- Not saved: the mode (the module starts in STEPS mode), the Fill and pending pattern switches.
- *Initialize* (module menu) clears every track.
- The module only sends the LEDs that change, at most one every 2 ms (the rate the controller accepts),
  and also resends one LED every 50 ms to recover the display after the controller is plugged back in.

## Appendix: 4ms MetaModule

GridTrig works the same way on the MetaModule: same grid, same modes, same colours (the module sends the
colours itself, not the MetaModule's MIDI mappings).

- **Connection**: the controller plugs into the MetaModule's USB port.
- **MIDI ports**: in the module menu, choose the input (*USB*, *TRS*, *DIN5* or *All ports*) and the LED
  output. Automatic selection of the controller only exists in VCV Rack: prepare the patch in Rack, or
  set the ports on the MetaModule.
- **Patch**: steps, patterns and settings saved in VCV Rack are loaded as they are.
- **No knobs**: there is nothing to map to the MetaModule's knobs, everything is played on the controller.
