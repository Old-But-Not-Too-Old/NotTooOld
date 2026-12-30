# SEQTRACKER — User Guide

**Module: SeqTracker** · 28 HP (53 with the grid open) · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · eight-track CV / gate sequencer in the spirit of a tracker, played with the mouse or on two MIDI controllers

<p align="center"><img src="img/SeqTracker_panel.png" alt="SeqTracker panel in VCV Rack" width="504"></p>

SeqTracker is an **eight-track sequencer** that writes music line by line, as a tracker does: a note, a
velocity, a length, a probability and two **commands** per line (repeats, glides, conditions, random notes,
jumps…). It makes no sound: each track has two outputs, to drive a voice, a drum or two modulations. It is
inspired by the Polyend Tracker (fill tool, Performance mode) and by the XOR Electronics NerdSEQ (independent
patterns, CV / gate): it is an independent creation, neither affiliated with these brands nor endorsed by them.

**No need to know trackers.** And unlike them, **nothing scrolls**: the screen shows 8 fixed lines, and the
playhead is what goes down.

The module is played **with the mouse** ([§ 3.4](#34-with-the-mouse-and-the-computer-keyboard)) or, handier live, on
**two MIDI controllers**, whose LEDs it lights itself:

- an **8 × 8 grid** (Novation Launchpad Mini, first generation), on channel 1;
- a **16-knob controller** (Novation Launch Control, first generation, factory template 1), on channel 9.

What it offers:

- 8 tracks × **8 patterns** × **64 lines**; length, speed, swing and direction per track;
- three types of track: **NOTE** (V/oct and gate), **DRUM** (trig and velocity), **MOD** (two CVs);
- **20 commands**, two per line, 8 of which read the CV inputs;
- **GEN**, a generator you hear while you set it, and **MAGIC**, which fills a track at random;
- **PERF**, effects played on the pads, which never change the patterns;
- a keyboard in the scale, step or live recording, a metronome;
- chains of patterns, a **song** of 64 steps, **64 presets** in the patch, 16 levels of undo.

## Contents

1. [Panel](#1-panel)
2. [Getting started](#2-getting-started)
3. [The two controllers](#3-the-two-controllers), and [the mouse](#34-with-the-mouse-and-the-computer-keyboard)
4. [The words of a tracker](#4-the-words-of-a-tracker)
5. [The screen](#5-the-screen)
6. [Writing: the LINE and TRCK views](#6-writing-the-line-and-trck-views)
7. [The FX1 and FX2 commands](#7-the-fx1-and-fx2-commands)
8. [The TRCK, ROW and SETUP knob pages](#8-the-trck-row-and-setup-knob-pages)
9. [Patterns and chains: the PATT view](#9-patterns-and-chains-the-patt-view)
10. [Keyboard and recording: the KEYS view](#10-keyboard-and-recording-the-keys-view)
11. [The generator: the GEN view](#11-the-generator-the-gen-view)
12. [Playing live: the PERF view](#12-playing-live-the-perf-view)
13. [The song: the SONG view](#13-the-song-the-song-view)
14. [Presets](#14-presets)
15. [Undo, clear, copy, mute](#15-undo-clear-copy-mute)
16. [Inputs, outputs and metronome](#16-inputs-outputs-and-metronome)
17. [Menu and saving](#17-menu-and-saving)
18. [Cheat sheet and common questions](#18-cheat-sheet-and-common-questions)
19. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## 1. Panel

| Element | Role |
|---|---|
| **Screen** | lines, settings of the 16 knobs, messages (§ 5) |
| **1 to 8** (left of the screen) | track: click = select, right click = mute; the small number is that of its pattern (§ 3.4) |
| **TAKE CONTROLLERS** | gives the MIDI controllers to this module (§ 3.4) |
| **OPEN GRID** | opens the grid on the right of the module, to play with the mouse (§ 3.4) |
| **PLAY** | play / stop; the playback starts again from the beginning |
| **BPM** | tempo, 30 to 300 (the same setting as BPM on the SETUP page) |
| **MIDI GRID / KNOBS** | LEDs: a message comes from the grid / the knobs |
| **CLK**, **RST**, **RUN**, **FILL** | clock, back to the start, playback and Fill inputs (§ 16) |
| **CV 1 to 8** | inputs read by the commands `CV1` to `CV8` (§ 7.6) |
| **X1–X8**, **Y1–Y8** | two outputs per track; their role depends on the type of the track (§ 4.2) |
| LEDs above the outputs | type of the track: green NOTE, red DRUM, orange MOD |
| **CLK**, **RST**, **RUN** (on the right) | clock, back to the start and playback outputs (§ 16.2) |
| **CLICK** | audio output of the metronome (§ 16.3) |

The controllers are optional: everything also works with the mouse (§ 3.4).

## 2. Getting started

**Without controllers**, skip the connection and click **OPEN GRID**: the grid opens with the same buttons. *Press* =
click, *hold* or *keep pressed* = right click, *turn a knob* = drag its cell on the screen (§ 3.4).

1. **Connect the controllers**, then add SeqTracker. In VCV Rack it chooses by itself the devices whose name
   contains "Launchpad" and "Launch Control". Otherwise, choose them in the module's menu (§ 17). If the knobs do
   nothing, also choose *Select knob template: factory 1 (SysEx)*.
2. **Patch a voice**: X1 to the V/oct input of an oscillator, Y1 to the gate of its envelope.
3. **Put lines**: press a few pads of the first column. Each pad is a line of track 1, from top to bottom.
4. **Start the playback** with **▲** on the knob controller. The red playhead goes down.
5. **Change a note**: keep a pad pressed and turn **knob 1** (NOTE). Knob 2 sets the velocity, 3 the length, 4 the
   probability.
6. **Add a command**: pad pressed, turn **knob 5** (FX1) to `RTR`, then **knob 6** (VAL1) to 4: the note repeats
   4 times.
7. **A drum**: button **2** above the grid (track 2), pad **2** of the knob controller (TRCK page), knob 1 (TYPE)
   on `DRUM`. X2 gives the trig, Y2 the velocity. Go back to the LINE page with pad 1.
8. **Let the module suggest**: keep **E** pressed and press **3**. Track 3 fills at random (MAGIC). Do it again
   until you like it; **G** (short press) goes back.
9. **Choose a scale**: pad **4** (SETUP), knob 2 (SCAL) and knob 3 (ROOT). Everything written follows.

## 3. The two controllers

<p align="center"><img src="img/SeqTracker_en_controllers.svg" alt="The grid and the knob controller" width="700"></p>

### 3.1 The grid

- The buttons **1 to 8**, at the top, are the **tracks**, each above its column. A press selects.
- The buttons **A to F**, on the right, choose the **view**. A **short press** (under 0.4 s) stays there; a button
  **held** only acts while it is pressed.
- **G** and **H** undo and redo (short press), clear and copy (held).

| Button | Short press | Held |
|---|---|---|
| **A** LINE | 8 tracks, 8 lines (§ 6.1) | the **plan**: choose a track and a page (§ 6.3) |
| **B** TRCK | the 64 lines of a track (§ 6.2) | B + pad: last line of the pattern (LAST) |
| **C** PATT | the patterns (§ 9) | C + pad: the 8 tracks go to this row of patterns |
| **D** KEYS | keyboard; D again: recording (§ 10) | keyboard while pressed |
| **E** GEN | generator; E again: new draw (§ 11) | E + 1–8: MAGIC on this track |
| **F** PERF | effects played on the pads; F again: stop all (§ 12) | effects while pressed; F + 1–8: mute |
| **G** UNDO | undo | G + pad, or G + 1–8: clear (§ 15) |
| **H** REDO | redo | H + source + destination: copy (§ 15) |

### 3.2 The knobs

<p align="center"><img src="img/SeqTracker_en_launchcontrol.svg" alt="The knob controller and its LEDs" width="760"></p>

| Element | Role |
|---|---|
| **16 knobs** | the settings of the page shown; the screen shows the 16 cells in the same order |
| Pad 1 **LINE** | the line held, or the values of the new lines (§ 6.4) |
| Pad 2 **TRCK** | the settings of the track (§ 8.1) |
| Pad 3 **ROW** | a row of lines on the 8 tracks (§ 8.2) |
| Pad 4 **SETUP** | tempo, scale, clock, recording, metronome (§ 8.3) |
| Pad 5 | free |
| Pad 6 **SONG** | the song; again: ON / OFF (§ 13) |
| Pad 7 **FILL** | held: Fill (§ 7.3) |
| Pad 8 **PRESETS** | the presets (§ 14) |
| **▲** | play / stop |
| **▼** held + knob | sets all the filled lines of the pattern (§ 6.4) |
| **◄ ►** | previous / next page of 8 lines; in the KEYS view: octave |
| **◄ + ►** together | **FOLW**: the page follows, or not, the playback (§ 5.1) |

The PATT, GEN, PERF and SONG views show their own settings on the knobs. You leave them with another view (A to F)
or with one of the pads 1 to 4, and you find the previous page again.

**No jump of the values.** The knobs serve several pages: their position does not always match the value shown.
Only the movement counts; the value joins the position of the knob along its travel. To reach an end of the range,
turn the knob all the way.

### 3.3 The gestures with the knobs

<p align="center"><img src="img/SeqTracker_en_knob_gestures.svg" alt="Gestures with the knob controller" width="760"></p>

### 3.4 With the mouse and the computer keyboard

The controllers are optional: every gesture of this guide also works with the mouse, on the same buttons. The
**OPEN GRID** button, right of the screen, opens the grid; **CLOSE GRID** closes it. The modules on the right are
pushed aside, then brought back.

<p align="center"><img src="img/SeqTracker_unfolded.png" alt="SeqTracker, grid open in VCV Rack" width="716"></p>

**One rule: click = press, right click = keep pressed.** What is held stays held (white frame) until you click it
again. **Esc** releases everything. Releasing a held line does not erase it.

| To… | With the mouse |
|---|---|
| put or erase a line | click its pad, or directly on the screen |
| set a line | right click the line, then drag the knob cells |
| set several lines together | right click each of them, then drag |
| choose a track, mute it | click, right click **1 to 8**, left of the screen |
| turn a knob | drag its cell up or down; **Ctrl** = fine; double click = default value |
| change the view | click **LINE** to **PERF**, right of the grid |
| change the knob page | click **LINE**, **TRCK**, **ROW**, **SETUP**, under the grid |
| undo, redo | click **UNDO**, **REDO** |
| clear | right click **UNDO**, then click the lines, the patterns or the tracks at the top |
| copy | right click **REDO**, click the source, then the destination |
| MAGIC | right click **GEN**, then click a track at the top |
| hold a note (KEYS) or an effect (PERF) | right click the pad |
| chain patterns (PATT) | right click the first one, click the last one |
| set all the lines of the pattern (▼) | click **ALL**, drag, then click **ALL** |
| page following or not (◄ + ►) | right click **<**, then click **>** |

- **With the grid closed**, you keep the tracks and their mutes, the lines of the screen and the knob cells. The pads
  of the KEYS view and the knob pages need the grid open.
- **On the computer keyboard**, with the mouse over the module: **1 to 8** for the tracks, **A to H** for the buttons
  on the right. A key kept down works as a held button.
- The **help line**, at the bottom of the grid, says what a click will do where you point.
- The module's menu opens with a right click on the panel or on a knob cell.

**With the controllers.** The mouse and the controllers work at the same time. When several modules share the
controllers (§ 17), a click on **TAKE CONTROLLERS** gives them to this module: its frame turns green and the button
reads **CONTROLLERS HERE**. The other modules can still be played with the mouse, and what the mouse holds stays held
when the controllers leave.

## 4. The words of a tracker

### 4.1 Line, pattern, page

- A **line** is a step of the sequencer. At speed ×1 it lasts a sixteenth note.
- A **pattern** is a series of lines of **one** track. It plays from line 1 to line **LAST** (16 at first, 64 at
  most), then starts again. Each track has 8 patterns, unrelated to those of the others.
- A **page** is a group of 8 lines: 1–8, 9–16, 17–24…

Each line holds:

| Column | Content |
|---|---|
| **NOTE** | empty, a note, or `OFF` (closes the current gate) |
| **VEL** | velocity, 0 to 127 |
| **LEN** | length of the note, in lines |
| **PROB** | probability to play, 0 to 100 % |
| **FX1, VAL1** | first command and its value |
| **FX2, VAL2** | second command and its value |

The notes are saved as **degrees of the scale**: changing SCAL or ROOT reharmonises everything, without rewriting
anything.

### 4.2 The three types of track

The type is set with TYPE (TRCK page). It changes the name of the columns, on the screen as on the knobs:

| Type | First column | Second | LEN | X output | Y output |
|---|---|---|---|---|---|
| **NOTE** | **NOTE**: note or `OFF` | **VEL** | length of the gate | V/oct (C4 = 0 V) | gate 10 V |
| **DRUM** | **TRG**: `ON` or empty | **VEL** | `---` | trig 10 V | velocity, 0 to 10 V |
| **MOD** | **X**: value | **Y**: value | `---` | CV | CV |

- **LEN only acts on NOTE tracks.** Elsewhere the screen shows `---` and knob 3 does nothing. The length of the
  DRUM trig is set with TRIG (TRCK page).
- **DRUM**: the velocity stays on Y until the next trig.
- **MOD**: an empty line keeps the previous values; the command `GLD` replaces the step with a ramp.
- Changing the type of a track does not destroy its lines: they are only read in another way.

## 5. The screen

<p align="center"><img src="img/SeqTracker_en_screen_zones.svg" alt="The four zones of the screen" width="760"></p>

- **Eight columns, at the same place everywhere**: the tracks, the fields of a line and the knobs are aligned with
  each other, and with the columns of the grid.
- **Header**: when a knob turns, its full name and its value ("4 Condition: FIL"); otherwise the messages, or the
  track, the pattern and the page. On the right: `SONG` if the song is ON, the tempo, and a green triangle
  (playing) or a square (stopped).
- **Mini-map**: the small marks under each track number are its pages. The red one is playing.
- **Lines**: green = note, white = DRUM velocity or MOD value, **orange = the line holds a command**, red
  background = playhead, orange background = line held.
- **16 cells**: bright outline = last knob turned; orange background = values of the line held.

### 5.1 Does the page follow the playback? (FOLW)

- **OFF** (at first): the page shown is the one you chose. You only see a playhead if its track plays in this page.
- **ON**: the page follows the selected track, changing at once every 8 lines, never scrolling. The arrows ◄ ► stay
  lit in green.

You change it with **◄ and ► together**, with FOLW (SETUP page) or in the menu.

## 6. Writing: the LINE and TRCK views

<p align="center"><img src="img/SeqTracker_en_gestures_lines.svg" alt="Gestures on the lines" width="760"></p>

### 6.1 LINE (A): the 8 tracks

<p align="center"><img src="img/SeqTracker_en_view_line.svg" alt="LINE view on the grid" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_line.png" alt="Screen of the LINE view" width="480"></p>

A column = a track, a row = a line of the page shown.

- **Empty pad**: puts a line, with the last note used on this track and the values of the new lines (§ 6.4).
- **Filled pad**: clears the line on release, unless a knob was turned while it was pressed.
- **Pad held + knobs**: sets the line.
- When stopped, a pad plays its line. The press also selects the track.
- A line put after LAST is kept but does not play (message "AFTER THE LAST LINE").

The screen shows one thing per track: the note (NOTE), the velocity (DRUM) or the X value (MOD).

### 6.2 TRCK (B): a whole track

<p align="center"><img src="img/SeqTracker_en_view_track.svg" alt="TRCK view on the grid" width="700"></p>

The grid shows the **64 lines** of the selected track. **Each column is a page**: read the first one downwards, then
the next one. The gestures are those of the LINE view. The screen shows all the columns of 8 lines:

<p align="center"><img src="img/SeqTracker_screen_track_note.png" alt="TRCK view of a NOTE track" width="480"></p>

<p align="center"><img src="img/SeqTracker_screen_track_drum.png" alt="TRCK view of a DRUM track: TRG, VEL and LEN replaced with ---" width="480"></p>

<p align="center"><img src="img/SeqTracker_screen_track_mod.png" alt="TRCK view of a MOD track: X, Y and LEN replaced with ---" width="480"></p>

**B held + pad**: this pad becomes the **last line** of the pattern (it lights in faint orange). It is the quickest
way to change the length of a track. You can also turn LAST (TRCK page).

### 6.3 Going to another page: the plan (A held)

<p align="center"><img src="img/SeqTracker_en_view_plan.svg" alt="The plan, button A held" width="700"></p>

Keep **A** pressed: each column is a track, each row a page of 8 lines. Press a pad to select this track and show
this page. **◄ ►** also go from one page to the next.

### 6.4 The LINE knob page (pad 1)

<p align="center"><img src="img/SeqTracker_screen_line_new.png" alt="Pad held: the values of the line on an orange background" width="480"></p>

| Knob | Name | Values |
|---|---|---|
| 1 | **NOTE** | empty (`---`), `OFF`, then 73 degrees of the scale (±36 around the root); DRUM **TRG**: empty or `ON`; MOD **X**: empty, then 0 to 127 (−64 to +63 if the range is ±5 V) |
| 2 | **VEL** | 0 to 127; MOD: **Y**, 0 to 127 (−64 to +63 if the range is ±5 V) |
| 3 | **LEN** | 1/8, 1/4, 1/2, 3/4, 1, 1.5, 2, 3, 4, 6, 8, 12, 16, 32, 64 lines, or `INF` (until the next note or an `OFF`); DRUM and MOD: `---` |
| 4 | **PROB** | 0 to 100 %: chance that the line plays at each pass |
| 5 | **FX1** | first command (§ 7) |
| 6 | **VAL1** | its value |
| 7 | **FX2** | second command |
| 8 | **VAL2** | its value |
| 9 to 16 | — | free |

What these knobs set depends on what you hold:

- **a pad held**: this line;
- **several pads held**: the **same change** on each line (the differences are kept); for FX1 and FX2, the same
  command everywhere;
- **▼ held**: the same value on **all the filled lines** of the pattern, and on the next ones. For VAL1 and VAL2,
  only where the command is the one shown;
- **nothing**: the values of the **new lines** of the track. The lines already there do not change.

**To remove a command**: pad held, knob FX1 (or FX2) fully left, on `---`.

## 7. The FX1 and FX2 commands

A command changes the way its line plays. Each line can hold **two**. You choose the command with FX1 (or FX2) and
its value with VAL1 (or VAL2); it first takes its default value. The full name shows at the top of the screen.

FX1 and FX2 are equivalent: the order does not matter, unless both set the same thing (two repeats, for instance):
then FX2 wins.

| Command | Effect | Values | Default | Tracks |
|---|---|---|---|---|
| `---` | no command | — | — | — |
| **`RTR`** | repeats the note | 2 to 16 times | 4 | NOTE, DRUM |
| **`RUP`** | repeats, louder and louder | 2 to 16 times | 4 | NOTE, DRUM |
| **`RDN`** | repeats, softer and softer | 2 to 16 times | 4 | NOTE, DRUM |
| **`DLY`** | delays the line | 0 to 95 % of a line | 50 | all |
| **`GLD`** | glides to the note or the values | 1 to 127 sixteenths of a line | 16 | NOTE, MOD |
| **`CND`** | condition to play | see § 7.3 | 1:2 | all |
| **`RND`** | random note around the one written | ±1 to ±14 degrees | 2 | NOTE |
| **`RVL`** | random velocity around the one written | ±1 to ±127 | 30 | all (MOD: Y) |
| **`ACC`** | goes up or down by a degree at each pass | −8 to +8 | +3 | NOTE |
| **`TRS`** | transposes the rest of the pattern | −24 to +24 degrees | 0 | NOTE |
| **`JMP`** | jumps to a line | 1 to 64 | 1 | all |
| **`NXT`** | chooses the next pattern | 1 to 8 | 1 | all |
| **`CV1`** to **`CV8`** | adds a CV input | −100 to +100 % | +100 | all |

### 7.1 Repeating and delaying: RTR, RUP, RDN, DLY

<p align="center"><img src="img/SeqTracker_en_commands.svg" alt="Effect of the commands RTR, RUP, RDN, DLY and GLD on the X and Y outputs" width="760"></p>

- **`RTR n`**: n even notes within the line. `RTR 3` on a sixteenth note gives a triplet.
- **`RUP n`**: the first repeat is at 25 % of the velocity written, the last one at 100 %. **`RDN n`**: the
  opposite. On a NOTE track the velocity only shows with VGAT, or through a MOD track that reads it (SRCX =
  `VELn`, § 8.1).
- On a NOTE track, each repeat is shortened so that the gate can close. LEN is shared between the repeats: `RTR 4`
  with LEN 1/2 gives four gates of an eighth of a line.
- **`DLY n`**: the line plays n % later. 50 = in the middle of the line; 5 to 15 gives a slight human delay.
- **`DLY` and `RTR` together**: the repeats share the time left. `DLY 50` + `RTR 2`: two notes in the second half of
  the line.

### 7.2 Gliding: GLD

The value is a duration in sixteenths of a line: `16` = one line, `8` = half a line, `64` = four lines.

- **NOTE**: X glides from the previous note to this one. If the gate is still high, it is **not** triggered again
  (legato). So give the note before a LEN of at least one line (or `INF`).
- **MOD**: X and Y reach the new values with a ramp. Two lines with `GLD 64`, 4 lines apart, make a continuous
  triangle.
- GLID (TRCK page) gives a glide to all the lines; `GLD` replaces it on its line.

### 7.3 Playing on a condition: CND

| Value | The line plays… |
|---|---|
| `1:2`, `2:2` | one pass out of two: the first, or the second |
| `1:3`, `2:3`, `3:3` | the first, second or third pass out of three |
| `1:4`, `2:4`, `3:4`, `4:4` | one pass out of four |
| `1ST` | only at the first pass after the start or the change of pattern |
| `FIL` | only during the **Fill** |
| `NOF` | only **outside** the Fill |

The passes counted are those **of the line itself**. The **Fill** is on while **pad 7** is held or the FILL input is
high. Write a roll with `CND FIL`, and have it replace the normal rhythm with `CND NOF`: pad 7 goes from one to the
other.

<p align="center"><img src="img/SeqTracker_screen_line_held.png" alt="A DRUM line with the command CND FIL" width="480"></p>

**If the condition or the probability fails, nothing of the line acts: neither the note nor the other command.** So
a command can be made conditional: `JMP 1` with `CND 4:4` only jumps once out of four. Two conditions on the same
line must both be true.

### 7.4 Varying: RND, RVL, ACC

- **`RND n`**: at each pass, a note drawn between −n and +n degrees around the note written, always in the scale. In
  a 7-note scale, `RND 7` goes from an octave below to an octave above.
- **`RVL n`**: the same for the velocity (1 to 127). `RVL 20` is enough to bring a hi-hat to life.
- **`ACC n`**: first the note written, then one more degree at each pass, up to n, then back to the start. `ACC +3`
  gives a cycle of 4 passes: 0, +1, +2, +3. A negative value goes down.

### 7.5 Transposing and moving: TRS, JMP, NXT

These three commands can be put on a line **without a note**.

- **`TRS n`**: transposes this line and the next ones by n degrees, until the end of the pattern. Another `TRS`
  replaces it; `TRS 0` stops it.
- **`JMP n`**: after this line, the track goes to line n. `JMP 1` on line 12 shortens the loop to 12 lines; with a
  condition, the loop changes its length from time to time.
- **`NXT n`**: at the end of the pattern, the track goes to pattern n. For a pattern that only calls another one
  once out of four: `NXT 2` + `CND 4:4`.

### 7.6 Reading the CV inputs: CV1 to CV8

`CV1` reads the CV 1 input, and so on. The value is the amount added, from −100 to +100 % (negative = inverted). The
voltage is read **when the line plays** (each repeat reads it again):

| Track | At +100 % |
|---|---|
| **NOTE** | transposes in the scale: 1 V = an octave |
| **DRUM** | adds velocity: 5 V = 127 |
| **MOD** | adds the volts to X |

Two CV commands on a line add up. Examples: a keyboard on CV 1 and `CV1 +100` on all the lines of a bass (▼ held) to
transpose it; an LFO on CV 2 and `CV2 +30` on a hi-hat to make its velocity breathe.

### 7.7 A few combinations

| To get | FX1 | FX2 |
|---|---|---|
| a rising roll before the restart, in a Fill | `RUP 6` | `CND FIL` |
| a note that changes one time out of two | `RND 3` | `CND 2:2` |
| an "acid" bass | `GLD 6` | `ACC +2` |
| a slightly late trig, with a varying velocity | `DLY 8` | `RVL 20` |
| a loop broken every 4 turns | `JMP 5` | `CND 4:4` |
| a melody that goes up a third at the end of the pattern | `TRS +2` | — |

## 8. The TRCK, ROW and SETUP knob pages

### 8.1 TRCK (pad 2): the selected track

<p align="center"><img src="img/SeqTracker_screen_page_trck.png" alt="TRCK page of a NOTE track" width="480"></p>

| Knob | Name | Role and values | Tracks |
|---|---|---|---|
| 1 | **TYPE** | `NOTE`, `DRUM`, `MOD` (§ 4.2) | all |
| 2 | **RATE** | speed: `/8` `/4` `/3` `/2` `2/3` `3/4` `x1` `4/3` `3/2` `x2` `x3` `x4`. `/2` = lines twice as long; `3/2` = sixteenth-note triplets | all |
| 3 | **SWNG** | swing, 50 (none) to 75 %: delays every other line; 66 = triplet feel | all |
| 4 | **LAST** | last line of the pattern played, 1 to 64 | all |
| 5 | **DIR** | direction: `FWD` down, `REV` up, `PEND` back and forth, `RND` random, `DRNK` "drunk": a line forward, backward or in place | all |
| 6 | **TRSP** | transposition, ±24 degrees of the scale | NOTE |
| 7 | **GLID** | glide of all the lines, 0 to 127 sixteenths of a line | NOTE, MOD |
| 8 | **VGAT** | `ON`: the height of the gate follows the velocity, from 5 to 10 V | NOTE |
| 9 | **SRCX** | source of the X output (see below) | MOD |
| 10 | **SRCY** | source of the Y output | MOD |
| 11 | **RNGX** | range of X: `0-5V`, `0-10`, `+-5V` | MOD |
| 12 | **RNGY** | range of Y: same values | MOD |
| 13 | **TRIG** | length of the trig: 1, 2, 5, 10, 20, 50 or 100 ms | DRUM |

**Sources of a MOD track (SRCX, SRCY)**:

| Value | The output gives |
|---|---|
| `LINE` | the value written in the lines (at first) |
| `VEL1` to `VEL8` | the velocity of track 1 to 8, in the range chosen |
| `CLK` | the clock, a pulse per base line |
| `RST` | a pulse at the start of the playback |
| `RUN` | high while playing |

A NOTE track has no velocity output, its two jacks being used by V/oct and gate. Two solutions: **VGAT**, if your
envelope or your VCA follows the height of the gate; or a **MOD** track with SRCX = `VEL1` and SRCY = `VEL2`, which
outputs the velocity of two NOTE tracks.

**Knobs without effect**: a setting that does not concern the type of the track stays shown and keeps its value, but
does not act.

### 8.2 ROW (pad 3): a row on the 8 tracks

<p align="center"><img src="img/SeqTracker_screen_page_row.png" alt="ROW page, a pad of line 5 held" width="480"></p>

Hold **a pad**: the knobs set the **same line on the 8 tracks**, without moving your fingers. At the top, the note of
each track (`NT1`…; `TG` on DRUM, `X` on MOD); at the bottom, its velocity (`VL1`…; `Y` on MOD). This is the page to
write a chord or set a downbeat. Without a pad held, these knobs set the values of the new lines of each track.

### 8.3 SETUP (pad 4): general settings

<p align="center"><img src="img/SeqTracker_screen_page_setup.png" alt="SETUP page" width="480"></p>

| Knob | Name | Role and values |
|---|---|---|
| 1 | **BPM** | tempo, 30 to 300 |
| 2 | **SCAL** | scale, 27 choices (below) |
| 3 | **ROOT** | root, C to B |
| 4 | **FOLW** | `ON`: the page follows the playback (§ 5.1) |
| 5 | **CLKI** | CLK input: `LINE` = a pulse per line, `24PQ` = 24 pulses per quarter note |
| 6 | **STEP** | step recording: lines to move after each note, 0 to 16 (§ 10.2) |
| 7 | **QUAN** | live recording: `ON` = on the nearest line, `OFF` = the offset is kept (§ 10.3) |
| 9 | **METR** | metronome: `OFF`, `REC` (while recording), `PLAY` (while only playing), `BOTH` (§ 16.3) |
| 10 | **MVOL** | volume of the metronome, 0 to 100 % |

| Scales | |
|---|---|
| 12 notes | `CHRO` Chromatic |
| 7 notes | `MAJ` Major, `MIN` Minor, `HARM` Harmonic minor, `MELO` Melodic minor, `DOR` Dorian, `PHRY` Phrygian, `LYD` Lydian, `MIXO` Mixolydian, `LOCR` Locrian, `HUMI` Hungarian minor, `HUMA` Hungarian major, `UKRD` Ukrainian dorian, `PDOM` Phrygian dominant, `DHRM` Double harmonic, `NEAP` Neapolitan minor |
| 6 notes | `BLUE` Blues, `WHOL` Whole tone |
| 5 notes | `PMAJ` Major pentatonic, `PMIN` Minor pentatonic, `HIRA` Hirajoshi, `INSN` In-sen, `IWAT` Iwato, `KUMO` Kumoi, `YO` Yo, `PELO` Pelog, `CHIN` Chinese |

A **degree** is a note of the scale: in Major, +7 degrees = an octave; in Chromatic, +12.

## 9. Patterns and chains: the PATT view

<p align="center"><img src="img/SeqTracker_en_view_pattern.svg" alt="PATT view on the grid" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_pattern.png" alt="Screen of the PATT view" width="480"></p>

A column = a track, a row = a pattern. The screen gives the length of each pattern; `16x4` means 16 lines, played
4 times in a chain.

<p align="center"><img src="img/SeqTracker_en_gestures_patterns.svg" alt="Gestures on the patterns" width="760"></p>

- **Press a pad**: the track will go to this pattern **at the end of its loop** (at once when stopped). The request
  is sent on release.
- **C held + pad**: the 8 tracks go to this row, each at the end of its loop. This gesture works from every view.
- **Chain**: hold a pad, press another one of the **same column**. The track plays all the patterns between the two,
  then starts again. A simple press in the column cancels the chain.

| Knob | Name | Role |
|---|---|---|
| 1 to 8 | **REP** | for each track: times this pattern is played in a chain, x1 to x16 |
| 9 to 16 | **LAST** | for each track: last line of the pattern, 1 to 64 |

These knobs set the **pattern played**; with a **pad held**, they set that pattern without launching it and without
breaking the chain. REP only acts in a chain.

## 10. Keyboard and recording: the KEYS view

### 10.1 Playing

<p align="center"><img src="img/SeqTracker_en_view_keys.svg" alt="KEYS view, NOTE track" width="700"></p>

The grid plays the selected track, **only in the scale**. To the right: one degree. Upwards: about a fourth. The
orange pads are the roots. **◄ ►** change the octave (±3). The note lasts as long as the pad is pressed, even if the
track is muted.

<p align="center"><img src="img/SeqTracker_en_view_keys_drum.svg" alt="KEYS view, DRUM track" width="700"></p>

- **DRUM** track: the rows are 8 velocities, the loudest at the top.
- **MOD** track: 64 values of X, from the lowest (bottom left) to the highest (top right).

**D held** gives the keyboard while it is pressed, from another view.

### 10.2 Step recording (when stopped)

<p align="center"><img src="img/SeqTracker_screen_rec_step.png" alt="Step recording, cursor on line 7" width="480"></p>

1. Show the page to start from, then press **D** (KEYS) and **D** again: the button turns red.
2. Play: each note is written at the **cursor** (red frame), which moves by **STEP** lines (SETUP page). With STEP 2
   you put a note every two lines; with STEP 0 the cursor does not move.
3. **G held + a pad**: a rest; the line is cleared and the cursor moves.
4. **D** again: end of the recording. Leaving the view stops it too.

### 10.3 Live recording (while playing)

The same gestures, with the playback running: button D blinks. The time you hold becomes LEN.

- **QUAN ON**: the note goes to the nearest line.
- **QUAN OFF**: the offset is kept in a `DLY` command, if one of the two FX columns is free.

A whole recording is undone with a single press on **G**. The metronome helps to come in on time (§ 16.3).

## 11. The generator: the GEN view

GEN fills a track for you, with rules set by 10 knobs. **You hear and see the result while turning**, and nothing is
final.

<p align="center"><img src="img/SeqTracker_en_view_gen.svg" alt="GEN view on the grid" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_gen.png" alt="Screen of the GEN view, track 8 filled at random" width="480"></p>

The lines generated have an orange mark on the screen.

### 11.1 Using it

1. **E**: GEN view. Nothing is written yet.
2. **Choose the track**: buttons 1–8. **Hold several** to target several tracks at once. A pad of the grid also
   chooses its track, without writing anything.
3. **Turn DENS**: the pattern fills. Go on with the other knobs.
4. **E** again: a **new draw** with the same settings. Repeat until you find.
5. **Leave the view** to keep it, or press **G** to go back to the pattern you started from.

To enrich it, change **WHAT** and start again: first the notes, then the velocities, then the commands. Each stage is
undone separately.

### 11.2 The knobs

| Knob | Name | Question | Values |
|---|---|---|---|
| 1 | **WHER** | write where? | `RAND`, `EUCL`, `EVRY`, `BLCK`, `EMPT`, `FULL` (§ 11.3) |
| 2 | **DENS** | how much? | depends on WHER; a value kept for each |
| 3 | **ROT** | shifted by how much? | 0 to 63 lines down |
| 4 | **WHAT** | write what? | `NOTE`, `VEL`, `LEN`, `PROB`, `FX1`, `FX2` (§ 11.4) |
| 5 | **HOW** | with which values? | `CNST`, `RAMP`, `TRI`, `RAND`, `WALK` (§ 11.5) |
| 6 | **LOW** | from… | depends on WHAT; a range kept for each |
| 7 | **HIGH** | …to | same |
| 8 | **CMD** | which command? | `ANY` or a command; only with WHAT = FX1 or FX2 (§ 11.6) |
| 9 | **SPAN** | over what extent? | `PAGE`: the page shown; `PATT`: the whole pattern, up to LAST |
| 10 | **REPL** | replace what is there? | 0 to 100 % of the lines already written; at 0, GEN only completes |

### 11.3 WHER, DENS and ROT: where to write

<p align="center"><img src="img/SeqTracker_en_gen_where.svg" alt="Result of the six choices of WHER on 16 lines" width="760"></p>

| WHER | Lines chosen | DENS |
|---|---|---|
| **`RAND`** | at random | 0 to 100 % of the lines |
| **`EUCL`** | Euclidean rhythm: spread as evenly as possible | number of notes, 0 to 64 |
| **`EVRY`** | one line every n | interval n, 0 to 32 (0 = none) |
| **`BLCK`** | n full lines, n empty lines, and so on | size n, 0 to 32 |
| **`EMPT`** | only the **empty** lines, at random: completes without touching the rest | 0 to 100 % of the empty lines |
| **`FULL`** | only the lines **that have a note**, at random: changes the notes, keeps the rhythm | 0 to 100 % of the filled lines |

- **The draw is stable**: raising DENS adds lines without moving the others, lowering it removes them in the opposite
  order. So you look for the right density without losing what you found.
- With `RAND`, `EUCL`, `EVRY` and `BLCK`, **the lines not chosen are cleared**, except those protected by REPL. To
  lose nothing: REPL at 0, or WHER = `EMPT`.
- `EMPT` only serves to put notes (WHAT = NOTE).

### 11.4 WHAT, LOW and HIGH: what to write

| WHAT | Writes | LOW and HIGH | At first |
|---|---|---|---|
| **`NOTE`** | notes; `TRG` on DRUM (trigs), `X` on MOD (values) | notes of the scale (NOTE), 0 to 127 (MOD), no effect on DRUM | the root to +12 degrees |
| **`VEL`** | the velocity (`Y` on MOD) | 0 to 127 | 60 to 127 |
| **`LEN`** | the length; `---` and no effect on DRUM and MOD | 1/8 to 64 lines | 1/4 to 2 |
| **`PROB`** | the probability | 0 to 100 % | 40 to 100 |
| **`FX1`** | the first command | 0 to 100 % of the range of the command | 0 to 100 |
| **`FX2`** | the second command | same | 0 to 100 |

- `VEL`, `LEN`, `PROB`, `FX1` and `FX2` are only written on the lines **that already have a note**.
- The notes put take the velocity, the length, the probability and the commands of the new lines (§ 6.4).
- For WHAT = `VEL`, `LEN` or `PROB`, take WHER = `FULL` and DENS = 100 to touch all the notes.

### 11.5 HOW: which values

<p align="center"><img src="img/SeqTracker_en_gen_how.svg" alt="The five choices of HOW" width="760"></p>

| HOW | Values |
|---|---|
| **`CNST`** | always LOW |
| **`RAMP`** | from LOW, on the first line, to HIGH, on the last one; to go down, set LOW higher than HIGH |
| **`TRI`** | from LOW to HIGH in the middle, then back |
| **`RAND`** | at random between LOW and HIGH |
| **`WALK`** | random walk: each value is close to the previous one; gives more singing melodies than `RAND` |

### 11.6 Generating commands: FX1, FX2 and CMD

<p align="center"><img src="img/SeqTracker_screen_gen_fx.png" alt="GEN with WHAT = FX1 and CMD = ANY" width="480"></p>

With WHAT = `FX1` or `FX2`, the screen shows all the columns of the track.

- **CMD = `ANY`**: a command drawn at random for each line, within musical bounds:

| Command drawn | Values | Tracks |
|---|---|---|
| `RTR` | 2 to 4 | NOTE, DRUM |
| `RUP`, `RDN` | 2 to 6 | NOTE, DRUM |
| `DLY` | 10 to 60 % | all |
| `GLD` | 4 to 32 | NOTE, MOD |
| `RND` | ±1 to ±5 | NOTE |
| `RVL` | ±11 to ±61 | all |
| `ACC` | +1 to +4 | NOTE |

- **CMD = a command**: this one only, over its **whole** range. LOW and HIGH choose the part used, in %. For instance
  `RTR` goes from 2 to 16: LOW 0 and HIGH 20 give 2 to 5 repeats.
- The lines not chosen lose the command of this column (except with `FULL`): lowering DENS removes them. So DENS at 0
  with WHER = `RAND` clears all the commands of the column.

### 11.7 MAGIC: everything at random

**E held + 1–8**, from any view: the pattern played by this track is rewritten at random, with its notes, velocities,
lengths, a few probabilities and a few commands, within musical bounds and in the scale. The settings of GEN do not
change. **G** goes back.

### 11.8 Recipes

| To get | Settings |
|---|---|
| a regular hi-hat | DRUM, `EVRY` 2, WHAT `TRG` |
| then its accents | `FULL` 100, WHAT `VEL`, HOW `RAND`, LOW 40, HIGH 110 |
| a Euclidean bass | `EUCL` 5, WHAT `NOTE`, HOW `WALK`, LOW and HIGH over a low octave |
| keep a rhythm, change the melody | `FULL` 100, WHAT `NOTE`, then **E** |
| a few rolls | `RAND` 15, WHAT `FX1`, CMD `RTR`, LOW 0, HIGH 20 |
| a rise over 64 lines | MOD, LAST 64, `EVRY` 4, WHAT `X`, HOW `RAMP`, then `FULL` 100, WHAT `FX1`, CMD `GLD`, HOW `CNST`, LOW 50 |
| add notes without losing any | `EMPT`, DENS 10 to 30 |

## 12. Playing live: the PERF view

<p align="center"><img src="img/SeqTracker_en_view_perf.svg" alt="PERF view on the grid" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_perf.png" alt="Screen of the PERF view: REPEAT held, ROLL locked" width="480"></p>

**Each column is an effect, each row a value.** The effect lasts as long as the pad is held. On release, the track
goes on **where it would be without the effect**: you never lose the bar. PERF **never** changes the patterns.

| Col. | Effect | Rows 1 to 8 | What it does |
|---|---|---|---|
| 1 | **RPT** | 16, 8, 6, 4, 3, 2, 1, 1/2 lines | loops the last lines heard; shorter = more chopped |
| 2 | **ORD** | see below | changes the playing order |
| 3 | **TRSP** | +2 oct., +1 oct., +4, +2, −2, −4 degrees, −1 oct., −2 oct. | transposes |
| 4 | **THIN** | 90, 80, 70, 60, 50, 35, 20, 10 % | only lets a part of the lines through |
| 5 | **ROLL** | 2, 3, 4, 6, 8, 12, 16, random | repeats each note |
| 6 | **GATE** | 5, 10, 25, 50, 75, 100, 200 % of a line, held | forces the length of the notes |
| 7 | **SPD** | /4, /2, 2/3, 3/4, 4/3, 3/2, ×2, ×4 | changes the speed |
| 8 | **RND** | ±1, 2, 3, 4, 5, 7, 10, 14 degrees | shifts each note at random, in the scale |

**The orders (column 2)**, on a loop of 8 lines:

| Row | Name | Order |
|---|---|---|
| 1 | `REV` | backwards: 8 7 6 5 4 3 2 1 |
| 2 | `PEND` | back and forth: 1 2 … 7 8 7 … 2 |
| 3 | `RND` | at random |
| 4 | `DRNK` | forward, backward or in place |
| 5 | `EVOD` | even lines then odd ones: 2 4 6 8 1 3 5 7 |
| 6 | `ENDS` | from both ends to the middle: 1 8 2 7 3 6 4 5 |
| 7 | `SWAP` | swapped two by two: 2 1 4 3 6 5 8 7 |
| 8 | `TWCE` | each line twice: 1 1 2 2 3 3… |

**Which tracks?** The buttons **1 to 8** choose the tracks touched (lit in green). At first, all of them.

**Combining**: several columns act together. Within a column, the last pad pressed wins; releasing it goes back to
the previous one.

**Locking**: **F held + pad** keeps the effect without the finger (red). The same gesture, or a simple press on this
pad, frees it.

**Stopping everything**: **F** (short press), or leave the view.

**For a moment**: from another view, **F held** shows PERF; the effects stop when F is released.

| Knob | Name | Role |
|---|---|---|
| 1 to 8 | **TH1–TH8** | part of the lines played by each track, 0 to 100 %: a "fade" by thinning out |
| 9 to 16 | **TR1–TR8** | transposition of each track, ±24 degrees |

These knobs act on all the tracks, touched or not, and return to 100 % and 0 when you leave PERF.

Good to know:

- TRSP and RND only act on NOTE tracks, as does GATE; ROLL on NOTE and DRUM; RPT, ORD, THIN and SPD on all.
- RPT, ORD and SPD start and stop on a line: allow up to a line and a half after the press.
- **C held + pad** also works in PERF, to change the patterns of the 8 tracks.

## 13. The song: the SONG view

<p align="center"><img src="img/SeqTracker_en_view_song.svg" alt="SONG view on the grid" width="700"></p>

<p align="center"><img src="img/SeqTracker_screen_song.png" alt="Screen of the SONG view, step 2 playing" width="480"></p>

A song is a series of **64 steps**. Each step plays **a row of patterns** (the same number on the 8 tracks) a number
of times: `2x3` = patterns 2, three times.

1. **Pad 6**: SONG view.
2. **Press an empty pad** to put a step; **pad held**, set PATT and REP. A press on a filled step removes it.
3. **Pad 6** again: song **ON**. When stopped, it starts with the playback; while playing, at the next bar
   (16 lines). Pad 6 **blinks in every view** while it is ON, and the screen shows `SONG`.
4. **Pad of a step held + ▲**: plays from this step.

| Knob | Name | Role |
|---|---|---|
| 1 | **PATT** | row of patterns, 1 to 8, of the step held or of the next ones |
| 2 | **REP** | number of times, x1 to x16 |
| 3 | **SONG** | song ON / OFF |
| 4 | **BPM** | tempo |

- One "time" lasts as long as the **longest non-empty pattern** of the row; the shorter tracks loop.
- At each step, all the tracks start again from their first line. The empty steps are skipped, and the song loops.
- The song replaces the chains. A pattern asked by hand plays until the next step.
- **G + pad** clears a step, **H + source + destination** copies one. UNDO does not cover the steps.

## 14. Presets

<p align="center"><img src="img/SeqTracker_en_view_presets.svg" alt="PRESETS view on the grid" width="700"></p>

**Pad 8** shows 64 presets. A preset holds almost everything: patterns, settings of the tracks, values of the new
lines, mutes, chains, song, tempo, scale and root. It does not hold the clock input, FOLW, the settings of GEN, the
metronome or the MIDI ports.

| Gesture | Action |
|---|---|
| **H held + pad** | save; on a preset already filled, press a second time to confirm |
| **Pad** | recall: at once when stopped, **at the next bar** while playing (the pad blinks) |
| **Pad again**, before the bar | recall at once, without losing the position |
| **G held + pad**, twice | delete this preset |
| **G** (short press) | cancel a recall that is waiting; otherwise, go back to what was there before the last recall |
| **H** (short press) | bring back the preset you have just left that way |
| **G held + pad 8**, twice | **start afresh**: clear everything but the presets |

<p align="center"><img src="img/SeqTracker_screen_presets_ask.png" alt="Confirmation before replacing preset 4" width="480"></p>

- A recall **replaces** what is not saved (**G** gives it back) and empties the undo history.
- To start a new piece after saving: **H + pad**, then **G held + pad 8, twice**. While playing, the clearing takes
  place at the next bar.
- **The presets are in the patch**: save the patch to keep them. Rack's *Initialize* command **also clears the
  presets**.

## 15. Undo, clear, copy, mute

**Undo**: **G** (short press) goes back, **H** redoes, up to 16 actions. An action is a pad held with all its
settings, a turn of a knob, a pass of GEN, a MAGIC or a whole recording. Undo covers the lines, LAST and REP; not the
track settings, the song or the values of the new lines.

| View | G held (clear) | H held (copy) |
|---|---|---|
| LINE, TRCK | G + pad: the line | H + source line + destination, even on another track |
| PATT | G + pad: the pattern (LAST goes back to 16) | H + source pattern + destination; **C + H**: the whole row |
| KEYS while recording, stopped | G + pad: a rest | — |
| SONG | G + pad: the step | H + source step + destination |
| PRESETS | G + pad, twice: the preset | H + pad: save |
| all | **G + 1–8**: the lines of the pattern played by the track (LAST is kept) | — |

The source of a copy blinks in red; as long as H is held, you can copy to several destinations.

**Mute**: **F held + 1–8**, from any view. The button of a muted track is red. The track keeps moving in silence.

## 16. Inputs, outputs and metronome

### 16.1 Inputs

| Input | Role |
|---|---|
| **CLK** | external clock; unplugged, the tempo is BPM. One pulse per line or 24 per quarter note (CLKI, SETUP page) |
| **RST** | all the tracks go back to the start |
| **RUN** | high gate = play, low = stop, or pause if RST is plugged |
| **FILL** | high gate = Fill, as pad 7 (§ 7.3) |
| **CV 1–8** | ±5 V, read by the commands `CV1` to `CV8` (§ 7.6); without a command they do nothing |

**Playing alone or following another module.** Without cables, the module plays alone, at its own tempo. To make it follow another module (a sequencer of the
plugin, a clock…), connect the three outputs **CLK**, **RST** and **RUN** of the master to its three inputs of the
same name. The outputs of the module can in turn drive a third one, and so on.

- **CLK**: the clock received replaces the internal tempo, which comes back when unplugged. One pulse per sixteenth
  note, or 24 per quarter note: CLKI, SETUP page, or *Clock input* menu. After a start, the module waits for the first pulse. The screen shows
  **EXT** instead of the tempo, or **WAIT** as long as no clock comes.
- **RUN**: when the gate goes up, playback starts from line 1; when it goes down, it stops. In between, PLAY and ▲
  still work.
- **RST**: back to line 1, played at the next pulse if CLK is plugged.
- **RUN and RST both plugged**: RUN becomes **pause / resume**, and only RST goes back to the start. After a pause of
  the master, the module goes on from where it was.

The master and the module need the **same rate**: 1/16 by default on both sides.

### 16.2 Outputs

See § 4.2 for X and Y depending on the type. The three outputs on the right drive other modules:
**CLK** (rate in the *Clock output* menu), **RST** (a pulse at each return to line 1) and **RUN** (high during
playback). A MOD track can also send these signals: SRCX or SRCY to `CLK`, `RST` or `RUN`.

### 16.3 Metronome

The **CLICK** output gives a click on each beat (4 lines), higher on each bar (16 lines). Patch it into your mixer: it
is separate from the tracks.

| METR | The metronome sounds |
|---|---|
| `OFF` | never |
| `REC` (at first) | while playing, when the recording is on |
| `PLAY` | while playing, when not recording |
| `BOTH` | always while playing |

The volume is set with MVOL (SETUP page) or in the menu. When stopped, so during step recording, it is silent.

## 17. Menu and saving

| Option (right click) | Role |
|---|---|
| *Clock input* | a pulse per line, or 24 PPQN |
| *Clock output* | CLK output rate: 1/16 (one pulse per line), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Metronome (CLICK output)* | off, while recording, while playing, both |
| *Metronome volume* | 10 to 100 % |
| *Page follows the playback* | FOLW |
| *Clear track n (patterns and settings)* | clears the selected track: 8 patterns and settings |
| *Clear everything but the presets* | start afresh (§ 14) |
| *Grid / Knobs MIDI input* and *output (LEDs)* | ports of the grid and of the knobs |
| *Resync controller LEDs* | sends all the LEDs again, after reconnecting |
| *Controller slot (knob template)* | slot 1 to 8: factory template (channel 9 to 16) that gives the controllers to this module (see below) |
| *Select knob template: factory n (SysEx)* | puts the Launch Control on the template of the slot and gives the controllers to this module |

The module sorts the messages by channel, whatever the port: channel 1 = grid, channel 9 = knobs. If a MIDI interface
merges both controllers, choose it for both.

**Several modules, the same controllers.** Another module of the plugin that uses these two controllers
can be in the same patch: give each one a different *Controller slot* (menu). The slot is the number of
the knob controller's factory template: **Factory held + pad 1** gives both controllers to the module in
slot 1, **Factory + pad 2** to the one in slot 2, and so on. The grid follows. The module that loses the
controllers keeps playing; the pads it was holding are released. The screen shows the slot (**S1**,
**S2**…): green, this module has the controllers; grey, another slot has them. A *User* template changes
nothing for the grid, but the knobs no longer act. *Select knob template* gives the controllers to the
module from its menu.

**The patch saves** the patterns, settings, chains, song, presets, settings of GEN and of the metronome, MIDI ports.
It does not save the undo history.

## 18. Cheat sheet and common questions

| I want to… | Gesture |
|---|---|
| set a line | pad held + knob |
| set all the lines | ▼ held + knob |
| change the length of the pattern | B held + pad |
| change the page | ◄ ►, or A held + pad |
| follow the playback | ◄ + ► |
| fill at random | E held + 1–8 |
| go back | G |
| clear a line / a pattern | G held + pad / G held + 1–8 |
| copy | H held + source + destination |
| change the 8 patterns at once | C held + pad |
| mute | F held + 1–8 |
| a Fill | pad 7 held |
| save a preset | pad 8, then H held + pad |

- **The pads or the knobs do nothing.** Check the ports in the menu; the MIDI GRID and KNOBS LEDs must blink. For the
  knobs: *Select knob template*. After reconnecting: *Resync controller LEDs*.
- **A line does not play.** It is after LAST, its probability is low, its condition is not met, or the track is muted
  (red button).
- **A pad goes out when I release it.** This is normal on a filled line. To only set it, turn a knob while pressing.
  To look at it, use the TRCK view. **G** gives it back.
- **I do not hear the glide.** The note before is too short: LEN of at least one line.
- **The velocity has no effect on my voice.** See VGAT and SRCX (§ 8.1).
- **I do not see the playback on the grid.** It is on another page: ◄ + ► to follow it.
- **My pattern does not change.** It waits for the end of the loop; or the song is ON (pad 6 blinking) and takes over
  at the next step.

## Appendix: 4ms MetaModule

SeqTracker works the same way on the MetaModule: same controllers, same views, same screen.

The mouse, the computer keyboard and the fold-out grid (§ 3.4) only exist in VCV Rack: on the MetaModule, the
module is played with the controllers.

### Connecting the two controllers

The MetaModule has a single USB host port. So both controllers go through a **USB host MIDI interface** (for instance
the CME H4MIDI WC):

- route **both controllers to the USB port**, and **the USB port to both controllers** (for the LEDs);
- keep the channels: 1 for the grid, 9 for the knobs (factory template 1, or the channel of the slot chosen);
- if nothing responds, unplug and plug the interface again, and check its power supply.

In the module's menu: *Controllers MIDI input* and *Controllers MIDI output (LEDs)*. There is no automatic choice.
After reconnecting, *Resync controller LEDs* lights the LEDs again.

### Inputs and outputs

Eight complete tracks need 16 outputs, hence an expander. Without it, only map the tracks you use to the outputs of
the MetaModule. CLK and RST can go to the two Gate In inputs, which leaves the other inputs free for the CVs and
FILL.

### Presets

The presets are in the patch: **save the patch on the MetaModule** to keep them. A patch prepared in VCV Rack finds
them again on the MetaModule.
