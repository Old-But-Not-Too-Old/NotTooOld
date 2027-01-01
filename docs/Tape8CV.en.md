# TAPE 8 CV — User Guide

**Module: Tape 8 CV** · 77 HP · VCV Rack 2 only · CV automation, placed under [Tape 8](Tape8.md)

<p align="center"><img src="img/Tape8CV_panel.png" alt="Tape 8 CV panel in VCV Rack" width="1386"></p>

Tape 8 CV sends automation to the other modules of the patch: open a filter over the course of a song, raise the feedback of
a delay, fire an envelope at bar 17. Draw the curves with the mouse, or record them by turning a knob or patching a CV.

It has **8 tracks of 4 CVs**, 32 outputs in all. It follows the position, tempo, loop and zoom of Tape 8, with no cable
between the two.

## Contents

1. [Getting started](#getting-started)
2. [Reading the panel](#reading-the-panel)
3. [Tracks, names and ranges](#tracks-names-and-ranges)
4. [Showing the curves](#showing-the-curves)
5. [Drawing a curve](#drawing-a-curve)
6. [Copy, paste, duplicate](#copy-paste-duplicate)
7. [Recording a knob](#recording-a-knob)
8. [Recording an external CV](#recording-an-external-cv)
9. [Keyboard shortcuts](#keyboard-shortcuts)
10. [Menu](#menu)
11. [Troubleshooting](#troubleshooting)

## Getting started

1. Place Tape 8 CV right **under Tape 8**. The display reads `LINKED TO TAPE 8`.
2. Patch a **CV OUT** to the CV input of a module, such as the cutoff of a filter. The track and the CV take the names of the
   module and the input by themselves.
3. Click in the track to add a point, then another one further on.
4. Press **PLAY**, or the space bar: the output follows the curve.

<p align="center"><img src="img/Tape8CV_patch.png" alt="Tape 8 CV under Tape 8; CV A of the BASS track sets the cutoff of a filter" width="1150"></p>

**Good to know:** the CVs act on the modules that play live. A sound already recorded in Tape 8 keeps the settings it had
during the take.

## Reading the panel

<p align="center"><img src="img/Tape8CV_zones.png" alt="Tape 8 CV panel, with its eight numbered areas" width="1386"></p>

| Area | Contents |
|---|---|
| 1 | display: the linked Tape 8, the playback state, then the name, range and voltage of the CV under the pointer |
| 2 | ruler: loop and playhead of Tape 8 |
| 3 | the curves, with the name of the track and of the CV in front on the right |
| 4 | grid, undo, copy and paste, overview of the song |
| 5 | CV inputs to record (IN), and the CV that receives a mono cable (TO) |
| 6 | input arming (R), and level of the four CVs of each track |
| 7 | knobs of the four CVs; above them, the buttons that show their curves |
| 8 | outputs: A, B, C, D of each track |

Click in the ruler to move the playhead of Tape 8. The mouse wheel over the ruler zooms, and Shift + wheel scrolls: both
screens move together. The loop zone is set on Tape 8.

## Tracks, names and ranges

**The tracks are independent of those of Tape 8.** An instrument can use none or several, and so can an effect.

- **Track name**: that of the module its first cable goes to. Right-click the name to type another one, or to change the
  colour.
- **CV name**: that of the input it is patched to. Right-click the curve, the knob or the output to type another one. Clear
  the name to go back to that of the cable.

The same menu sets the **range** of the CV:

| Range | Typical use |
|---|---|
| 0-10 V (default), 0-5 V, 0-1 V | most settings |
| +/-5 V, +/-1 V | a setting that goes both ways from its position |
| GATE | open, close, trigger: 0 or 10 V |

Changing the range keeps the shape of the curve.

- **Without a curve**, the knob sets the voltage. It is shown as a dashed line.
- **With a curve**, the curve decides. The knob turns with it and wears a white dot.
- **When stopped**, the output gives the value at the playhead: the sound is already set before you press PLAY.

## Showing the curves

The **A**, **B**, **C** and **D** curve buttons show or hide a CV, for all eight tracks. A bright outline means it has at
least one curve. Shift + click shows that CV alone.

Several CVs are drawn over one another, each in its own colour. The one **in front** is the clearest, and its name is written
on the right. To bring another one to the front, grab one of its points, or right-click its curve, then *Bring to front*.

Turning a knob also shows its CV, which then stays on the screen.

**Double-click the name of a track**, or press **Z** over it, to give it the whole screen, with one band per CV. Double-click
again, or press Z or `ALL`, to go back to the eight tracks.

<p align="center"><img src="img/Tape8CV_zoom.png" alt="The BASS track enlarged: CUTOFF, RES, DRIVE and a gate" width="1083"></p>

## Drawing a curve

| Gesture | Effect |
|---|---|
| Click in the track | adds a point to the CV in front |
| Drag a point | moves it between its neighbours; its voltage is shown |
| Shift while dragging | fine adjustment of the voltage |
| Alt while dragging | ignores the grid |
| Double-click a point | deletes it |
| Shift + click a point | adds it to the selection, or removes it |
| Delete, or DEL | deletes the selected points |
| Right-click a point | exact voltage, or delete |
| Right-click elsewhere | menu of the curve |

Points snap to the grid chosen with **SNAP**. Two points at the same place make a jump. On the +/-5 V and +/-1 V ranges, a
point is attracted by 0 V. **Ctrl+Z** undoes everything.

The menu of the curve has **Simplify**, which reduces the number of points, and commands to clear the curve, as a whole or in
the loop zone.

<p align="center"><img src="img/Tape8CV_menu.png" alt="Right-click menu of a curve" width="648"></p>

**Gates:** drag to draw an open passage, or to close it when starting from an open one. A click changes a single cell of the
grid.

## Copy, paste, duplicate

**Drag over an empty place** to select a zone, on one or more tracks. On a gate, hold **Shift** while dragging.

The zone takes **all the curves shown**. To copy or clear only one, show it alone.

<p align="center"><img src="img/Tape8CV_zone.png" alt="Four bars selected on the BASS and DRONE tracks, with CVs A and B" width="1083"></p>

| Command | Effect |
|---|---|
| Ctrl+C, or COPY | copies the zone |
| Ctrl+V | pastes at the playhead, from the track under the pointer down |
| PASTE | pastes at the playhead, on the original tracks |
| Ctrl+D | duplicates right after the zone; repeat it for a series |
| Delete, or DEL | deletes the points of the zone, and its gate passages |
| Esc | deselects |

- Pasting **replaces** what is at the destination, over the same length. The rest does not change.
- A goes to A, B to B, and so on. A CV without a curve leaves the destination as it is.
- In the enlarged view, pasting goes to the track on the screen.
- These shortcuts work when the pointer is over the screen.

## Recording a knob

1. Turn **AUTO** on, on Tape 8 (key 8 of the numeric keypad), then press PLAY. REC is not needed.
2. Turn a knob: the movement replaces the curve for as long as the gesture lasts. It is drawn in white.
3. Let go: the old curve resumes. If nothing follows, the last value stays.

- **With a controller**, through the MIDI-Map module of Rack, the gesture ends half a second after the last movement. The
  [menu](#menu) can extend it until STOP.
- **In a loop**, each pass replaces only what you touch.
- **With AUTO off**, a knob is heard while you turn it, then the curve resumes. Nothing is written.

## Recording an external CV

To keep the movement of an LFO, an envelope or a sequencer, then edit it.

1. Patch the CV to the **IN** input of a track.
2. Mono cable: choose the CV that receives it with **TO**. Polyphonic cable: channels 1 to 4 go to A, B, C and D.
3. Turn on the **R** button of the track, then AUTO and PLAY on Tape 8.
4. Stop playback, or turn off R or AUTO.

<p align="center"><img src="img/Tape8CV_record.png" alt="An LFO being recorded in TRACK 8; the take in progress is white" width="1150"></p>

- While it is being written, the output follows the input.
- The input is limited to the range of the CV. An LFO that goes from −5 to +5 V therefore needs the +/-5 V range. A gate opens
  above 1 V.
- In a loop, each pass replaces the one before, and is undone separately.
- R is always off when a patch is opened.
- The curve is within 0.5% of the range. That is fine for a setting, but **not for notes**: over 10 V, it can exceed a
  semitone.

## Keyboard shortcuts

They work when the pointer is over Tape 8 CV, and control Tape 8 as well.

| Key | Effect |
|---|---|
| Space | play, pause |
| 7, 8 (numeric keypad) | REC, AUTO |
| Ctrl+L | LOOP |
| 1, 2, 3, 0 | shows or hides A, B, C, D |
| 4 | the four CVs, or a single one |
| Z | enlarges the track under the pointer, or goes back to all eight |
| A, Esc | back to the eight tracks |
| R | arms the input of the track |
| Ctrl+A, after a click in the screen | selects everything shown |

## Menu

Right-click the panel:

- **Automation from a MIDI knob ends**: half a second after the last movement, or at STOP.
- **Follow**: which Tape 8 to follow, if there are several in the patch. By default, the nearest one.

Several Tape 8 CVs can follow the same Tape 8, for more than 32 CVs.

## Troubleshooting

| Problem | Solution |
|---|---|
| `NO TAPE 8 IN THIS PATCH` | add a Tape 8; the curves are kept, and the outputs hold their last value |
| `UPDATE TAPE 8` | update the NotTooOld plugin: this Tape 8 is too old |
| Nothing is written | AUTO must be on, on Tape 8, and playback running; for an external CV, R as well |
| The recorded CV is cut off at the top or bottom | choose a wider range before recording |
| A click adds a point to the wrong curve | it goes to the CV in front: show it alone with Shift + click on its button |
| The curves do not follow a clip that was moved | this is normal: they stay at their bar. Copy the zone, then paste it at the new place |
| The effect is too strong or too weak | change the range, or the CV attenuator of the module that receives it |
