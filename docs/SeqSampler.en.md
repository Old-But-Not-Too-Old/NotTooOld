# SEQSAMPLER — User Guide

**Module: SeqSampler** · 28 HP (53 with the grid open) · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · sample groovebox, played with the mouse or on two MIDI controllers

<p align="center"><img src="img/SeqSampler_panel.png" alt="SeqSampler in VCV Rack, grid open" width="954"></p>

SeqSampler is an **eight-track sample groovebox**: a 64-step sequencer per track with *parameter locks*,
a sample player per track, two LFOs per track, and a **built-in sampler** to record your own sounds
without leaving the module. It is inspired by the Elektron Digitakt: it is an independent realisation,
neither affiliated with nor endorsed by Elektron.

The module is played **with the mouse** ([§ 3](#with-the-mouse-and-the-computer-keyboard)) or, handier live, **on two
MIDI controllers**, which it drives itself (it lights every LED):

- an **8 × 8 grid** with two-colour LEDs (Novation Launchpad Mini, first generation), on channel 1: the
  steps, the patterns, a keyboard, the samples, the modes;
- a **16-knob controller** with 8 pads and 4 arrows (Novation Launch Control, first generation, factory
  template 1), on channel 9: the parameter pages.

The module's screen shows what the knobs set: values, waveform, envelope, LFOs, levels.

What it offers:

- 8 tracks, **8 patterns** per track, 64 steps, playback range and **play direction**, speed and
  swing per track, **pattern chains**;
- per step: note, velocity, length, probability, condition, retrigs, micro timing, mutation;
- **parameter locks** on the sample, filter, envelope and LFO parameters, including the sample itself
  (*sound lock*);
- **accumulation** (ACCU): a note that climbs one degree on every pass;
- an **arpeggiator** per track, on the note of the steps or on the keyboard pads;
- a **Fill** layer, **Euclidean** fill, rotation, random notes, solo and mute;
- a **KEYS** mode in a scale (27 scales) and a **REC** mode to record while playing;
- a pool of **128 samples**, **pool files**, and **sampling**: record the input or the mix, trim, listen,
  store it in the pool and write the WAV file.

## Contents

1. [Panel](#1-panel)
2. [Getting started](#2-getting-started)
3. [The two controllers](#3-the-two-controllers), and [the mouse](#with-the-mouse-and-the-computer-keyboard)
4. [Tracks, patterns and steps](#4-tracks-patterns-and-steps)
5. [The grid: the modes](#5-the-grid-the-modes)
6. [Gestures with a held button](#6-gestures-with-a-held-button)
7. [The knob controller](#7-the-knob-controller)
8. [The parameter pages](#8-the-parameter-pages)
9. [The screen](#9-the-screen)
10. [Recording while playing (REC mode)](#10-recording-while-playing-rec-mode)
11. [Sampling: recording a sample](#11-sampling-recording-a-sample)
12. [Samples, pool and files](#12-samples-pool-and-files)
13. [Module menu (right click)](#13-module-menu-right-click)
14. [Outputs, clock and saving](#14-outputs-clock-and-saving)
15. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## 1. Panel

| Element | Role |
|---|---|
| **Screen** | Page shown, values of the 16 knobs, messages (§ 9) |
| **A to H** (left of the screen) | track: click = select, right click = mute; the small number is that of its pattern (§ 3) |
| **TAKE CONTROLLERS** | gives the MIDI controllers to this module (§ 3) |
| **OPEN GRID** | opens the grid on the right of the module, to play with the mouse (§ 3) |
| **MIDI GRID / KNOBS** | Activity LEDs: blink on each message from the grid / the knobs |
| **PLAY** | Play / stop (the LED is lit while playing). PLAY always starts from the beginning |
| **BPM** | Tempo, 30 to 300 BPM (linked to BPM on the SETUP page: the last one moved wins) |
| **VOLUME** | Main volume (linked to MAIN on the SETUP page) |
| **CLK / RST / RUN** (inputs) | To follow another module: clock, back to step 1, play gate (§ 14) |
| **PAT** (input) | Chooses the pattern of all the tracks: 1 V = pattern 1 … 8 V = pattern 8 (§ 14) |
| **CLK / RST / RUN** (outputs) | Clock (rate in the menu), pulse at the return to step 1, play gate (§ 14) |
| **MAIN L / R** | Stereo mix (±5 V, soft saturation beyond) |
| **MULTI** | The eight tracks on a single 16-channel polyphonic cable: A left, A right, B left… H right, to record or mix them separately. After the level and pan of the MIX page, before VOLUME. **Patching it does not change the main mix** |
| **A to H** | One mono output per track. **A patched output takes its track out of the main mix** |
| **SAMPLING IN L / R** | Sampler inputs (IN L alone = mono source; ±5 V = full scale) |

The controllers are optional: everything also works with the mouse (§ 3).

## 2. Getting started

**Without controllers**, skip steps 1 and 2 and click **OPEN GRID**: the grid opens with the same buttons. *Press* =
click, *hold* or *keep pressed* = right click, *turn a knob* = drag its cell on the screen (§ 3).

1. **Plug both controllers** in over USB, then add SeqSampler. The module picks by itself the first device
   whose name contains "Launchpad" for the grid and "Launch Control" for the knobs, input and output.
   Otherwise, choose them in the module menu (§ 13).
2. If the knobs do nothing, choose *Select knob template: factory 1 (SysEx)* in the menu: the knob
   controller switches to the template that sends on channel 9.
3. **Load samples**: menu *Load a folder of samples…*, choose a folder of WAV files. They fill the pool's
   slots in alphabetical order.
4. Press button **5** on the grid (SAMPLES mode): the loaded slots light up. Press one: it becomes the
   sample of the selected track (A) and you hear it.
5. Press button **1** (STEPS mode) and a few pads: these are the steps of track A.
6. Start playback: arrow **▲** on the knob controller, the PLAY button or the RUN input.
7. Move to track B with **B** (right of the grid) or **►**, choose a sample for it, and so on.
8. Turn the knobs: page **SRC** (pad 2) to tune or shorten the sample, **AMP** (pad 5) for the envelope
   and volume.

## 3. The two controllers

<p align="center"><img src="img/SeqSampler_en_controllers.svg" alt="The grid and the knob controller" width="640"></p>

The module sorts the messages **by MIDI channel**, whatever port they arrive on: channel 1 = grid,
channel 9 = knobs. Each controller can be on its own port, or both on one MIDI interface that merges them.

**The grid** has 64 square pads, 8 round buttons above (**1 to 8**) and 8 on the right (**A to H**):

- buttons **1 to 8** choose the grid's **mode** with a short press, and act as modifiers when held (§ 6);
- buttons **A to H** are the 8 tracks;
- the **pads** show what the mode calls for: the track's steps, the patterns, a keyboard…

**The knob controller** has 16 knobs, 8 pads and 4 arrows:

- the **8 pads** choose the parameter **page**; a **second press on TRIG** shows the **ARP** page
  (the arpeggiator), a third one goes back to TRIG;
- the **16 knobs** set the parameters of that page (top row = 1 to 8, bottom row = 9 to 16);
- **▲** starts or stops playback, **▼ + knob** sets all steps at once, **◄ ►** change track
  (§ 7).

The module sends the LEDs at each change, plus a slow continuous refresh. If a controller was unplugged,
*Resync controller LEDs* sends them all again.

**Several modules, the same controllers.** Another module of the plugin that uses these two controllers
can be in the same patch: give each one a different *Controller slot* (menu). The slot is the number of
the knob controller's factory template: **Factory held + pad 1** gives both controllers to the module in
slot 1, **Factory + pad 2** to the one in slot 2, and so on. The grid follows. The module that loses the
controllers keeps playing; the pads it was holding are released. The screen shows the slot (**S1**,
**S2**…): green, this module has the controllers; grey, another slot has them. A *User* template changes
nothing for the grid, but the knobs no longer act. *Select knob template* gives the controllers to the
module from its menu.

### With the mouse and the computer keyboard

The controllers are optional: every gesture of this guide also works with the mouse, on the same buttons.
The **OPEN GRID** button, right of the screen, opens the grid; **CLOSE GRID** closes it. The modules on the
right are pushed aside, then brought back.

<p align="center"><img src="img/SeqSampler_unfolded.png" alt="SeqSampler, grid open in VCV Rack" width="716"></p>

**One rule: click = press, right click = hold.** What is held stays held (white frame) until you click it
again. **Esc** releases everything. Releasing a held step does not erase it.

| To… | With the mouse |
|---|---|
| place or remove a step | click its pad |
| lock settings on a step | right click the step, then drag the knob cells |
| copy a step | right click the step, then click the destination |
| choose a track, mute it | click, right click **A to H**, left of the screen |
| turn a knob | drag its cell up or down; **Ctrl** = fine; double click = default value (step held: removes the lock) |
| change page | click the tabs at the bottom of the screen; a second click on **TRIG** = ARP page |
| set all the tracks (page pad held) | right click the tab, then drag |
| set all the steps (▼) | click **ALL**, drag, then click **ALL** |
| change mode | click **1 to 8**, at the top of the grid |
| Euclidean fill | right click **2**, then click a pad |
| choose a sample | click **5 SAMPLES**, then a slot |
| record a sample (SAMPLING view, § 11) | right click **5**, click **6**; right click PLAY = looped playback |
| hold a note (KEYS) | right click the pad |
| chain patterns (PATTERN) | right click the first one, click the last one |
| copy a pattern | PATTERN mode: right click **2**, click the source, then the destination; click **2** to finish |
| clear a pattern | PATTERN mode: right click **1**, click the pattern; click **1** to finish |

- **With the grid closed**, you keep the tracks and their mutes, the pages and the knob cells; on the TRIG
  page, the small map of the 64 steps can be clicked too.
- **On the computer keyboard**, with the mouse over the module: **1 to 8** for the top buttons, **A to H** for
  the tracks. A key kept down works as a held button.
- The **help line**, at the bottom of the grid, says what a click will do where you point.
- Playback starts with **PLAY**, on the panel. The module's menu opens with a right click on the panel or on
  a knob cell.

**With the controllers.** The mouse and the controllers work at the same time. When several modules share the
controllers, a click on **TAKE CONTROLLERS** gives them to this module: its frame turns green and the button
reads **CONTROLLERS HERE**. The other modules can still be played with the mouse, and what the mouse holds
stays held when the controllers leave.

## 4. Tracks, patterns and steps

- **8 tracks** A to H. Each track plays a sample from the pool, with its own settings (sample, envelope,
  LFOs, volume, pan). A track is **monophonic**: a new trigger cuts the previous sound (very short fade).
- **8 patterns** per track. Each track chooses its pattern on its own; a pattern change waits for the end
  of the loop (immediate when stopped).
- A track can **chain several patterns** (§ 5.3), one loop each, and go through its steps in another
  **direction**: backwards, back and forth, at random (DIR, § 8.1).
- **64 steps** per pattern, played from a **first step** to a **last step** (1 to 16 by default). A step
  is a sixteenth note at speed ×1.
- A step has a **state**: off, **STEP** (always plays), **FILL** (plays only in Fill), **NO FILL** (silent
  in Fill). A step is called active if it plays outside Fill.
- Each step has its **values** (note, velocity, length, probability, condition, retrigs, micro timing,
  mutation: TRIG page, § 8.1) and its **locks**: values of the track's parameters for this step only
  (§ 7.2).
- Notes count in **degrees of the scale** chosen (SETUP page): changing the scale reharmonises the
  melodies. Degree 0 is the sample's original pitch. In the Chromatic scale, one degree = one semitone.

## 5. The grid: the modes

<p align="center"><img src="img/SeqSampler_en_modes.svg" alt="The 8 modes of the grid" width="760"></p>

A **short press** (under 0.4 s, no other button) on a button 1 to 8 chooses the mode, on release. A short
press on the current mode goes back to STEPS mode (except SAMPLES: it switches to slots 65–128). The
current mode's button is amber (REC: red), the others faint green; a held button is amber.

### 5.1 STEPS (button 1)

<p align="center"><img src="img/SeqSampler_en_view_steps.svg" alt="STEPS mode: colours of the steps and tracks" width="700"></p>

The 64 pads are the 64 steps of the selected track, left to right, then top to bottom.

- **Press on a step that is off**: it lights up (with the track's default TRIG values, § 8.1); a FILL step
  becomes STEP.
- **Press on a lit step**: it goes off on release, unless a knob was turned during the press (you were
  setting a lock) or another button was used.
- **Pad held + knob**: parameter lock on this step (§ 7.2). Several pads can be held.
- **Pads held + 1**: these steps go back to the track's settings (§ 6).
- **Pad held + short press on other steps**: these steps become a **copy** of the first one (state, TRIG
  values, note included, and locks), their own settings overwritten ("STEP 5 COPIED TO 7"). The copy is
  made when each tapped step is released, and not if a knob turned during its press: to set the same lock
  on several steps, hold them all while turning the knob.
- **A–H**: track selection.

### 5.2 FILL (button 2)

<p align="center"><img src="img/SeqSampler_en_view_fill.svg" alt="FILL mode" width="700"></p>

The grid shows the **Fill layer**: green = STEP (always plays), amber = FILL (only in Fill), faint red =
NO FILL (silent in Fill).

- **Press on a step that does not play in Fill**: it will, from the press (a step that is off becomes
  FILL, a NO FILL step becomes STEP again).
- **Press on a step that plays in Fill**: it will not any more, on release (a STEP becomes NO FILL, a
  FILL step goes off).
- Pad held + knob: locks, as in STEPS mode (a step that is off becomes FILL).

Fill is on for a track when:

- its **A–H button is held** in FILL mode (for as long as it is held; a short press also selects it);
- the **temporary Fill** 2 + A–H is held (§ 6);
- the **continuous Fill** 1 + 2 is on (all tracks).

Button 2 blinks amber while a track is in Fill. Fill is checked when the step plays.

### 5.3 PATTERN (button 3)

<p align="center"><img src="img/SeqSampler_en_view_pattern.svg" alt="PATTERN mode" width="700"></p>

Each **row is a track** (A at the top), **columns 1 to 8 are its patterns**.

- **Press on a pad**: the track of that row will switch to that pattern at the end of its loop (at once
  when stopped). The queued pattern blinks amber.
- **Copy**: hold **2**, press the source pattern (it blinks red), then the destination pattern, on the same
  track or another. Steps, locks and range are copied, not the track's settings. You can chain several copies
  without releasing 2.
- **Clear**: hold **1** and press a pattern: it becomes empty. There is no undo, unless you made a temporary
  save of that pattern before (3 + 1, § 6).
- **Chain**: hold a pad, then press another pad **of the same row**: the track plays the patterns from
  one to the other in turn, one loop each ("TRACK A: CHAIN 1-3"). It starts with the held pad, goes up,
  then back to the lowest one. The patterns of the chain are faint green, and the TRIG screen shows
  "CHAIN 1-3". When playback starts, the chain starts again from its lowest pattern. A single press on a
  pad of the row, or 3 + a column, cancels the chain.
- From any mode, **3 held** shows this view; **3 + a pad of column c** switches **all 8 tracks** to
  pattern c (§ 6).

### 5.4 KEYS (button 4)

<p align="center"><img src="img/SeqSampler_en_view_keys.svg" alt="KEYS mode in the Major scale" width="700"></p>

The grid becomes a keyboard that plays the selected track, **only on the notes of the scale**: each pad to
the right goes up one degree, each row up roughly a fourth (5 semitones in Chromatic, 3 degrees for a
7-note scale, 2 or 3 for 5 or 6 notes). The bottom left pad is one octave below the sample's pitch.

- The **full amber** pad(s) play the sample's original pitch (TRSP included); the other roots are faint
  amber.
- Velocity is the track's default (TRIG page). With HOLD = NOTE (AMP page), the sound lasts as long as the
  pad is pressed.
- If the track's **arpeggiator** is on (ARP page, § 8.8), the pads held no longer sound directly: their
  notes (8 at most) are arpeggiated at the tempo as long as a pad is held, playing or not. A pad added
  or released changes the notes without restarting the arpeggio. Meanwhile, the track's steps are
  silent.
- Nothing is recorded: to record while playing, see REC mode (§ 10).

### 5.5 SAMPLES (button 5)

<p align="center"><img src="img/SeqSampler_en_view_samples.svg" alt="SAMPLES mode" width="700"></p>

The grid shows the **pool's slots**: 1 to 64, then 65 to 128 after another press on 5 (button 5 turns
red).

- **Press on a loaded slot**: it becomes the sample of the selected track (SMPL setting) and you hear it.
- **Press on an empty slot**: it becomes the **target slot** (blinking amber): the next sample loaded with
  *Load a sample for track…* or stored by SAVE (§ 11) goes into that slot. Another press = target off.
- **1 held + slot**: **removes the sample from the pool**. The file stays on the disk; the other slots do
  not move; the tracks that used it become silent.
- **5 held + 6**: SAMPLING view (§ 11).

### 5.6 REC (button 6)

<p align="center"><img src="img/SeqSampler_en_view_rec.svg" alt="REC mode" width="700"></p>

REC mode records what you play during playback: the grid is the selected track's keyboard, **A–H are drum
pads** (each plays and records its own track). Details in § 10.

### 5.7 SOLO and MUTE (buttons 7 and 8)

The grid shows the steps, as in STEPS mode. Buttons A–H **solo** (mode 7) or **mute** (mode 8) the tracks:
press one or several tracks together, the change happens when the last one is released. From another
mode, **7 / 8 held + A–H** does the same without changing mode.

| View | A–H |
|---|---|
| SOLO | green = soloed, faint red = muted, amber = pressed or marked |
| MUTE | red = muted, faint green = soloed, amber = pressed or marked |
| other modes | green = selected, red (faint if not selected) = muted, faint green = solo, short amber = the track plays, blinking amber = Fill |

## 6. Gestures with a held button

**Hold** a button (white mark, 1) **then** press another one (blue mark, 2). A button used as a modifier
does not change the mode when released.

<p align="center"><img src="img/SeqSampler_en_gestures_held.svg" alt="Gestures: range, back to the track's settings, clearing, Fill, Euclidean, rotation" width="760"></p>

<p align="center"><img src="img/SeqSampler_en_gestures_held2.svg" alt="Gestures: temporary Fill, patterns, temporary save, sampling, pool, random notes, solo and mute, copy" width="760"></p>

| Gesture | Action |
|---|---|
| **1 + 1st pad** | first step of the playing pattern (the last step follows if it was before) |
| **1 + next pads** | last step, counted from the first pad |
| **step held + other steps** | **copy of the held step** onto the tapped steps: state, TRIG values (note included) and locks; their settings are overwritten (§ 5.1) |
| **step pads + 1** | **these steps go back to the track's settings**: locks cleared, TRIG values = the track's, **except NOTE** ("STEP RESET") |
| **1 + A–H** | **clears the track**: 8 patterns, track settings, mute and solo |
| **A–H + 1** | **all steps** of the playing pattern go back to the track's settings, as above; the steps stay in place ("STEPS RESET: A") |
| **A–H + 2** | **clears the trigs** of this track's playing pattern (steps, values, locks); range and settings kept |
| **1 + 2** | **continuous Fill** on / off, all tracks |
| **2 + pad n** | **Euclidean**: n steps spread evenly over the range, from the first step (in FILL mode: in the Fill layer) |
| **2 + 1 / 2 + 3** | **rotate** by one step to the left / right, with values and locks |
| **2 + A–H** | **temporary Fill** of these tracks, until 2 is released |
| **2 + pads** (PATTERN mode) | **copy**: source pattern, then destination (§ 5.3) |
| **1 + pad** (PATTERN mode) | **clears** that pattern (§ 5.3) |
| **3 + pad of column c** | **all 8 tracks** switch to pattern c (end of loop) |
| **3 + 1** | **temporary save** of the 8 tracks (playing pattern, track settings) |
| **3 + 2** | **recall** the temporary save ("NOTHING SAVED" if there is none) |
| **5 + 6** | **SAMPLING** view (enter / leave) |
| **1 + slot** (SAMPLES mode) | removes the sample from the pool |
| **6 + A–H** | **random notes** in the scale on the lit steps of these tracks (within one octave) |
| **7 / 8 + A–H** | marked tracks, **solo / mute** toggled when 7 / 8 is released |

Order matters: **1 then 2** = continuous Fill, **2 then 1** = rotate left; **3 then 2** = recall,
**2 then 3** = rotate right; **1 then A–H** clears the whole track, **A–H then 1** only resets its steps
to the track's settings, **A–H then 2** clears its trigs; **1 then a pad** sets the range, **a pad then
1** resets that step to the track's settings.

"Going back to the track's settings" is handy after trying out locks: the step plays the track as it is
now (sample, envelope, LFOs), with the velocity, length, probability… set on the TRIG page with no pad
held. The note is kept, so the melody does not move. The temporary save is not stored in the patch: it is
there to try changes and go back (like the Digitakt's *temp save*, for all tracks).

## 7. The knob controller

<p align="center"><img src="img/SeqSampler_en_launchcontrol.svg" alt="The knob controller and its LEDs" width="760"></p>

- **Pads 1 to 8**: the page shown (TRIG, SRC, FX, FLTR, AMP, LFO, MIX, SETUP). FX is not available
  yet: its pad stays dark (message "NOT YET").
- **Second press on pad 1 (TRIG)**: **ARP** page (red pad); once more: back to TRIG. The page changes
  on release, and not if a knob was turned during the press (pad held + knob = all tracks, § 7.2).
- **▲**: play / stop (green while playing).
- **▼ held + knob**: the setting applies to all steps of the track (§ 7.3).
- **◄ ►**: previous / next track; with a step pad held, clear locks (§ 7.2);
  with a page pad held, reset / random of the page (§ 7.4).

### 7.1 Knobs without value jumps

The knobs serve all pages and all tracks, so their position does not match the value shown. SeqSampler
**never makes a value jump**: only the movement counts, and the value catches up with the knob as it
moves. Turning up, what is left to the value up to its maximum is spread over what is left of the knob's
travel: the value reaches its maximum when the knob reaches its end stop. From then on, knob and value are
aligned until the next page change.

### 7.2 Locks, and setting all tracks

<p align="center"><img src="img/SeqSampler_en_knob_gestures.svg" alt="Gestures between the grid and the knob controller" width="760"></p>

- **Step pad held + knob**: a **lock** (*parameter lock*). The parameter takes, for this step only, a
  value other than the track's. Several pads held: each one gets the same change from its own value. A
  step that is off and held while a knob turns lights up.
- The locked step lights **amber** on the grid; on screen, the parameter's cell is **filled amber**. The
  page pads that hold a lock of this step light faint red.
- Lockable parameters: pages **SRC** (including **SMPL**: another sample on this step), **FLTR**,
  **AMP** and **LFO**. The TRIG page's parameters belong to the step itself (pad held = the step's value).
- **Step pad held + ◄**: clears the step's locks on the page shown; **+ ►**: all the step's locks.
  **Pad held + 1** (grid) also resets its TRIG values to the track's (§ 6).
- **Page pad held + knob**: **all tracks**. The same change is applied to the 8 tracks, each from its own
  value (the screen shows "ALL" in red). On the MIX page, a knob acts on its column for all tracks. Global
  settings (SETUP) are left out.

### 7.3 Setting all steps at once (▼ + knob)

While **▼** is held, a knob acts on **all steps of the playing pattern** of the selected track ("ALL
STEPS: VEL" in the footer):

- **TRIG page**, step parameter (NOTE, VEL, LEN, PROB, COND, RTRG, MICR, MUTA, ACCU): the track's value
  is set as usual, and it is **written to all placed steps** (FILL steps included), overwriting their own
  values. Example: ▼ + VEL to give a whole hi-hat line the same velocity, ▼ + NOTE to bring a melody back
  to a single note;
- **SRC, FLTR, AMP and LFO pages**: the track's value is set, and **this parameter's locks are cleared on all
  steps**. Example: ▼ + SMPL gives the whole track a single sample again when some steps had their own,
  ▼ + TUNE takes back control of the tuning of the whole track;
- with a **page pad held as well**, the same on all 8 tracks;
- the other parameters (SPD, SWNG, DIR, ARP, MIX, SETUP…) are set as usual. Step pads held at the same
  time are ignored, and stay lit.

### 7.4 Resetting a page or making it random (page pad + ◄ / ►)

With a **page pad held**, **◄** sets the parameters of the page shown back to their **default values**,
**►** gives them **random values** ("LFO RANDOM: TRACK A"). The pad is then only a modifier: the page does
not change (the TRIG pad does not toggle to ARP).

- With no step held: the settings of the **selected track**, that one only (not the 8 tracks, unlike page
  pad + knob).
- With **step pads held**: those steps only ("LFO RANDOM: 2 STEPS"). Sound pages: ◄ clears their locks of
  the page, ► sets **random locks** on them. TRIG page: ◄ gives them the track's TRIG values again (the
  note is kept), ► makes their values random. The track's own settings (SPD, SWNG, TRSP, DIR, ARP) are left
  alone.
- The random leaves out the range (STRT, END), the speed (SPD), the volume (VOL, LEV) and the sample (SMPL);
  the reset only leaves out SMPL (◄ on TRIG therefore also sets the range back to 1–16 and the
  speed to x1). MIX and SETUP pages: neither ("MIX: NO RANDOM HERE").
- No undo: to be able to go back, make a temporary save first (3 + 1), then recall it (3 + 2).

## 8. The parameter pages

With no grid pad held, the knobs set the **selected track**; with a step pad held, they set **that step**
(TRIG values or locks). Names fit in 4 characters on screen; the full name of the last knob turned is
shown in the footer.

### 8.1 TRIG (pad 1): the step and the track

<p align="center"><img src="img/SeqSampler_screen_trig.svg" alt="Screen of the TRIG page" width="480"></p>

The graphic zone shows the 64 steps as on the grid (locked steps in amber, first and last underlined), the
playing pattern, the range, the queued pattern ("NEXT 2") and the step held ("STEP 5").

| Knob | Name | Role |
|---|---|---|
| 1 | **NOTE** | step note, ±24 degrees of the scale (shown in semitones) |
| 2 | **VEL** | velocity (100 = gain 1) |
| 3 | **LEN** | note length: 1/8 to 64 steps, INF |
| 4 | **PROB** | probability to play, 0 to 100 % |
| 5 | **COND** | condition: `---` (always), then a:b = plays the a-th loop out of b (1:2, 2:2, 1:3…4:4), or `1ST` = on the first loop only (since the start or the last pattern change) |
| 6 | **RTRG** | retrigs: 1 to 8 triggers within the step |
| 7 | **MICR** | micro timing: −23 to +23 48ths of a step |
| 8 | **MUTA** | mutation: on each pass, with this probability, the note is replaced by a nearby degree (up to one octave at 100 %); the written note does not change |
| 9 | **SPD** | track speed: /8, /4, /3, /2, 2/3, 3/4, x1, 4/3, 3/2, x2, x3, x4 |
| 10 | **SWNG** | track swing, 50 to 75 % (every other step delayed) |
| 11 | **STRT** | first step of the playing pattern |
| 12 | **END** | last step of the playing pattern |
| 13 | **TRSP** | track transpose, ±24 degrees (also for the keyboard) |
| 15 | **ACCU** | accumulation, −4 to +4 (see below) |
| 16 | **DIR** | play direction of the track: FWD, REV, PEND, RND, DRNK (see below) |

Knob 14 is free. With no pad held, knobs 1 to 8 and 15 set the **default values** of the steps you light
afterwards (and ▼ + knob writes them to all steps, § 7.3). **LEN**: how long the sound stays at its
maximum when HOLD = NOTE (AMP page), divided by the number of retrigs; then comes the decay DEC.
With DEC = INF (default), the sound plays to the end of the sample: LEN only acts if DEC is shorter.

**ACCU (accumulation)**: each time the step plays, its note climbs one more scale degree, up to N degrees,
then returns to its note. With +3 on a C in C major: C, D, E, F, C, D, E, F…; with −2: C, B, A, C, B,
A… Each step has its own counter:

- it advances when the step really plays: a step skipped by its probability or its condition, or a FILL
  step outside Fill, does not advance it; a muted track does (the melody resumes where it would be);
- the retrigs of one pass play the same note;
- stopping and restarting playback (and RST) sets all counters back to zero, as does a pattern change
  of the track;
- the offset is added to NOTE before transposition and mutation.

A few accumulating steps, with different lengths and different pattern ranges, make melodies that evolve
over long cycles.

**DIR (play direction)**: the order in which the track goes through its range (STRT to END).

- **FWD**: from the first step to the last one (default); **REV**: from the last step to the first one;
- **PEND**: back and forth, the ends not repeated (1 2 3 4 3 2 1 2…);
- **RND**: a random step of the range, on every step;
- **DRNK**: random walk: the next step half the time, the previous one or the same step a quarter of the
  time each (the range wraps around).

A **loop** always lasts as many steps as the range has (in FWD and REV, it ends on the last step of the
range): the conditions (a:b, 1ST) count these loops, and at the end of one a pattern asked for, or the
next pattern of a chain, takes over.

### 8.2 SRC (pad 2): the sample

<p align="center"><img src="img/SeqSampler_screen_src.svg" alt="Screen of the SRC page, step 5 held, three locks" width="480"></p>

The graphic zone shows the sample's waveform, the region played (green edges, the rest darkened), the loop
start (amber, in LOOP / PING mode) and the playhead (red). In the example, step 5 is held and has three
locks (filled cells).

| Knob | Name | Role |
|---|---|---|
| 1 | **TUNE** | tuning, ±24 semitones |
| 2 | **FINE** | fine tuning, ±50 cents |
| 3 | **PLAY** | playback: FWD (forward), REV (reverse), LOOP, PING (back-and-forth loop) |
| 4 | **STRT** | start, in 128ths of the sample |
| 5 | **LEN** | length, in 128ths of what is left after the start |
| 6 | **LOOP** | loop start, in 128ths of the region played |
| 7 | **BITS** | bit reduction: OFF, then 15 to 1 bits |
| 8 | **SRR** | sample rate reduction: OFF, then 1 to 127 |
| 9 | **SMPL** | the track's sample: slot number in the pool (`---` = none) |
| 10 | **LEV** | sample level (100 = gain 1) |

### 8.3 FLTR (pad 4): the filter

<p align="center"><img src="img/SeqSampler_screen_fltr.svg" alt="FLTR page screen" width="480"></p>

A resonant filter per track, after the overdrive and before the volume envelope. The graphic zone shows
the response curve (20 Hz to 20 kHz) and the cutoff on the left, the filter envelope on the right.

| Knob | Name | Role |
|---|---|---|
| 1 | **CUT** | cutoff frequency, 20 Hz to 20 kHz |
| 2 | **RES** | resonance |
| 3 | **TYPE** | LP24 (low-pass 24 dB/octave, default), LP12 (low-pass 12 dB/octave), HP12 (high-pass 12 dB/octave) |
| 4 | **ENV** | depth of the filter envelope, −64 to +64 (±64 = 8 octaves; negative: it closes the filter) |
| 5 | **FATK** | attack of the filter envelope: 0, then 2 ms to 10 s |
| 6 | **FDEC** | decay of the filter envelope: 2 ms to 10 s |
| 7 | **KTRK** | key tracking: at 127, the cutoff follows the pitch played (note, TUNE); at 0 (default), it stays put |

- By default (CUT 20k, LP24, ENV 0), the filter is fully open and leaves the sound unchanged.
- The envelope starts again on every trigger, each note of an arpeggio included: attack, then decay down
  to zero.
- All these settings can be locked per step; CUT and RES can be modulated by the LFOs (§ 8.5).
- Near the cutoff, a high resonance raises the level a lot: lower VOL or LEV if needed.
- A fully open filter (or a high-pass at CUT 0) that its envelope cannot move is not computed: it costs
  nothing.

### 8.4 AMP (pad 5): envelope and volume

<p align="center"><img src="img/SeqSampler_screen_amp.svg" alt="Screen of the AMP page" width="480"></p>

| Knob | Name | Role |
|---|---|---|
| 1 | **ATK** | attack: 0, then 2 ms to 10 s |
| 2 | **HOLD** | hold: NOTE (= the step's length LEN, default), or 2 ms to 10 s |
| 3 | **DEC** | decay: 2 ms to 10 s, INF (the sound goes on) |
| 4 | **OVER** | overdrive (soft saturation, compensated) |
| 5 | **PAN** | pan: L64 … C … R63 |
| 6 | **VOL** | track volume (100 = gain 1) |

Each segment of the drawing has its own width: changing HOLD does not change how the decay looks. A blue
line under a cell (here PAN) shows that an LFO modulates this parameter, and how far.

### 8.5 LFO (pad 6): two LFOs per track

<p align="center"><img src="img/SeqSampler_screen_lfo.svg" alt="Screen of the LFO page" width="480"></p>

LFO 1 on the top row, LFO 2 on the bottom row. The graphic zone shows one cycle of each LFO (amplitude =
depth), its current value (red dot), its destination and its speed.

| Knob | Name | Role |
|---|---|---|
| 1 / 9 | **SPD** | speed: 0.01 to 10 Hz (SYNC = FREE), or length of a cycle at the tempo (SYNC = BPM): 1 to 512 steps, shown in steps (`1` to `12`), then in bars of 16 steps (`1B`, `1.5B`… `32B`) |
| 2 / 10 | **WAVE** | SIN (sine), TRI (triangle), RND (random steps), SRND (smooth random) |
| 3 / 11 | **DEST** | destination: `---`, TUNE, FINE, STRT, LEN, LOOP, BITS, SRR, LEV, OVER, PAN, VOL, then the speed or depth of the track's other LFO (L2SP, L2DP for LFO 1, L1SP, L1DP for LFO 2), then CUT, RES (filter) |
| 4 / 12 | **DEPT** | depth, −64 to +63 (negative = inverted; ±64 = the parameter's whole range) |
| 5 / 13 | **MODE** | FREE (runs freely, realigned on PLAY), TRIG (restarts on each trigger), ONE (a single cycle per trigger), HOLD (value taken at the trigger and held) |
| 6 / 14 | **FADE** | fade-in of the modulation after each trigger: 0, then 2 ms to 10 s |
| 7 / 15 | **PHAS** | start phase, 0 to 360° |
| 8 / 16 | **SYNC** | FREE (Hz) or BPM (locked to the tempo) |

TUNE, FINE, BITS, SRR, LEV, OVER, PAN, VOL, CUT and RES follow the LFO during the sound; STRT, LEN and
LOOP take the LFO's value at the trigger. Two LFOs on the same destination add up. The 16 LFO settings can
be locked per step.

An LFO can also modulate the speed (SP) or the depth (DP) of the other LFO: LFO 1 on L2SP makes LFO 2
speed up and slow down; LFO 1 on L2DP makes LFO 2's modulation come and go, even with its DEPT at 0. The
modulated speed moves without steps (in BPM mode, it goes from one cycle length to the next). The two LFOs
can modulate each other.

### 8.6 MIX (pad 7): levels and pans

<p align="center"><img src="img/SeqSampler_screen_mix.svg" alt="Screen of the MIX page" width="480"></p>

Here each knob sets **one track**: top row = mix level of tracks A to H, bottom row = their pan (the same
as PAN on the AMP page). The screen shows a meter per track, the mix level (amber line), the muted tracks
(red letter) and those whose individual output is patched ("o": they no longer go through MAIN).

### 8.7 SETUP (pad 8): global settings

<p align="center"><img src="img/SeqSampler_screen_setup.svg" alt="Screen of the SETUP page" width="480"></p>

| Knob | Name | Role |
|---|---|---|
| 1 | **BPM** | tempo, 30 to 300 |
| 2 | **MAIN** | main volume |
| 3 | **CLK** | CLK output rate: 1/16, 1/8, 1/4, 24pq, 48pq |
| 4 | **SCAL** | scale (27 scales, full name in the footer) |
| 5 | **QUAN** | REC mode quantize: ON (default) / OFF |
| 6 | **CLIK** | metronome level (REC mode and sampler takes), OFF by default |

Scales: Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog, Chinese,
Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor. The
graphic zone shows how full the pool is (number of samples, memory used out of 64 MB) and the screen's
frame rate.

### 8.8 ARP (second press on pad 1): the arpeggiator

<p align="center"><img src="img/SeqSampler_screen_arp.svg" alt="ARP page screen" width="480"></p>

Each track has an **arpeggiator**, set on the ARP page: a second press on the TRIG pad shows it (red
pad), a third one goes back to TRIG. With MODE on anything but OFF, a step that plays no longer gives one
note but an **arpeggio of its note**, lasting the length of the step (LEN; INF: until the track's next
step). Each note of the arpeggio retriggers the sample, at its pitch. In KEYS mode, the pads held are
arpeggiated (§ 5.4).

| Knob | Name | Role |
|---|---|---|
| 1 | **MODE** | OFF, UP, DOWN, CYCL (up then down, the ends not repeated), SHUF (each cycle in a random order, every note once), RND (random) |
| 2 | **SPD** | duration of an arpeggio note, in steps of the track: 1/4 to 8 (1/2 = two notes per step); follows the track speed SPD |
| 3 | **RNGE** | range, 1 to 4 octaves: the notes are repeated in each octave above |
| 4 | **NLEN** | length of each note, 5 to 100 % of its duration; like LEN (§ 8.1), it counts with HOLD = NOTE (AMP page); otherwise each note sounds according to the envelope, until the next one at most |
| 5 | **LEN** | number of offsets used, 1 to 8 |
| 9 to 16 | **OFS1** to **OFS8** | offsets, ±12 scale degrees, added in turn to the arpeggio notes |

The starting notes (the note of the step, or the pads held, lowest to highest) are repeated over RNGE
octaves, then played in the order of MODE. Each note gets the next offset: OFS1, OFS2… up to OFS<LEN>,
then OFS1 again. The cycle of the notes and the cycle of the offsets need not have the same length: a
single note, UP, RNGE 2 and three offsets (0, +2, +4) give the degrees 0, 9, 4, 7, 2, 11, then start
again (in a 7-note scale, +7 = an octave). That is the setting of the screen above. With LEN 1 and OFS1 at
0, the arpeggio simply goes through the octaves.

- The arpeggio starts with the step (swing and micro timing included) and stops at the end of its length;
  the last note is shortened if needed. A new step of the track, or a retrig, starts it again from the
  beginning.
- The velocity and locks of the step (sample included) apply to all the notes of its arpeggio. LFOs in
  TRIG mode restart on the first note only. ACCU, MUTA and TRSP shift the whole arpeggio.
- The ARP settings belong to the track: no lock per step. TRIG pad held + knob = all tracks (§ 7.2). They
  are part of the temporary save and of the patch.
- The screen shows the first 16 notes of the arpeggio of a single note (the held step's, else the track's
  note), lowest at the bottom, highest at the top; the note that goes back to OFS1 is amber. In SHUF and
  RND, the rising order is drawn dimmed ("RANDOM ORDER"). "PLAYING" or "KEYS" shows in red while an
  arpeggio plays.

## 9. The screen

<p align="center"><img src="img/SeqSampler_en_screen_zones.svg" alt="The four zones of the screen" width="760"></p>

- **Header**: track and pattern (`A1` = track A, pattern 1), page, state in red ("REC", "REC Q", "ALL"),
  step held ("STEP 5", "STEP 5+" for several), tempo, playing (green triangle) or stopped.
- **Graphic zone**: depends on the page (§ 8) or the SAMPLING view (§ 11).
- **16 cells**, laid out like the knobs, split into four groups of four: name in grey, value in amber.
  Filled amber cell = lock of the step held; amber outline = last knob turned.
- **Footer**: number and name of the track's sample, grid mode (or FILL in red); messages ("LOCKS
  CLEARED", "LOADING SLOT 012 (5 MORE)", "BAD FILE: …", "POOL FULL", "STEP RESET", "ALL STEPS: VEL",
  "TRACK A: CHAIN 1-3"), full name of the scale; full name and value of the last knob turned.
- **Tabs**, on the last line: the 8 pages, to click (§ 3). The name and value of the last knob turned then take
  the place of the messages. The screen captures in this guide do not have these tabs.

## 10. Recording while playing (REC mode)

1. Short press on **6**: REC mode. Button 6 is red and blinks during playback; the screen shows "REC"
   ("REC Q" if QUAN = ON).
2. With the sequence stopped, you can practise: the pads play without writing anything. Recording starts
   when playback starts.
3. **Play**: the grid is the selected track's keyboard (◄ ► to change track), **A–H** are drum pads that
   each play their track at its default TRIG note.
4. Each hit is written on the **nearest step** to the track's playhead. QUAN = ON: exactly on the step;
   QUAN = OFF: the offset is kept in the micro timing (MICR). How long the pad is held sets the length LEN.
5. **Automation**: during playback, turning a knob of the SRC, FLTR, AMP or LFO page sets locks on the
   lit steps the playhead goes through, while it turns.
6. **Erase while playing**: 1 held + A–H clears this track's step as the playhead passes, while A–H is
   held.
7. **Metronome**: set CLIK (SETUP page); it clicks on each beat during playback in REC mode (higher on the
   first beat of 4), in MAIN only.

## 11. Sampling: recording a sample

**5 held + 6** opens the SAMPLING view; the same gesture, or a short press on a mode button, closes it.
The current take is kept when you leave: you can go and listen to the pattern and come back. Sampling works
with the sequence stopped or playing (to record the mix or fit a take to the tempo).

<p align="center"><img src="img/SeqSampler_en_view_sampling.svg" alt="The grid in the SAMPLING view" width="700"></p>

In the SAMPLING view, the **16 knobs set the sampling** whatever the page, the page pads are dark (pressing
one leaves the view and shows that page), **▲** still starts playback and **◄ ►** choose the track that
will receive the sample.

### 11.1 The knobs

<p align="center"><img src="img/SeqSampler_screen_sampling.svg" alt="Screen of the SAMPLING view" width="480"></p>

| Knob | Name | Role |
|---|---|---|
| 1 | **SRC** | source: L+R (average of both inputs; IN L alone if IN R is not patched), L, R, MAIN (the module's mix, before VOLUME: *resampling*) |
| 2 | **GAIN** | input gain, −24 to +24 dB |
| 3 | **THR** | start threshold: OFF, or −60 to 0 dB |
| 4 | **MON** | input monitoring level in MAIN (0 = off; always off with the MAIN source) |
| 5 | **RLEN** | take length: FREE (stop by hand), or 1, 2, 4, 8, 16, 32, 64 steps at the tempo |
| 6 | **NORM** | normalise to −0.5 dB on SAVE: OFF / ON |
| 7 | **CLIK** | metronome level during the take (the same setting as on the SETUP page) |
| 9 | **STRT** | start of the region kept, in 128ths of the take |
| 10 | **SFIN** | start, fine (the screen zooms on the marker) |
| 11 | **END** | end of the region kept |
| 12 | **EFIN** | end, fine (zoom) |

### 11.2 A take, step by step

1. **Listen**: the input goes to MAIN at the MON level. The **meter** is on row 8 of the grid (−48 to 0 dB,
   the last pad stays red for 1 s after clipping) and at the top of the screen, with the THR threshold as
   a red line. Set GAIN so the sound comes up clearly without lighting the red.
2. **REC** (pad 1): with THR = OFF, the take starts at once. With a threshold, REC **arms** the take (pad 1
   blinking, "ARMED -30dB"): it starts when the input goes above the threshold, with the 10 ms before so
   the attack is not cut. REC while armed disarms.
3. **Stop**: REC again, or automatically after RLEN, or after 30 s (at 48 kHz; 15 s at 96 kHz). During the
   take, the waveform fills up in red.
4. **Trim**: STRT / END (coarse) and SFIN / EFIN (fine). Outside the region, the waveform is darkened on
   screen and faint green on the grid. While SFIN or EFIN turns, the screen **zooms** around the marker
   ("ZOOM") for 1.5 s.
5. **Listen to the result**: **PLAY** (pad 2) plays the region once (another press = stop); **PLAY held**
   longer than 0.4 s loops it until released. The audition head is red on screen and on the grid.
6. **SAVE** (pad 8): the region becomes a sample (2 ms fades at the edges, normalised if NORM = ON):
   - stored in the **target slot** if an empty slot was chosen in SAMPLES mode, otherwise in the slot after
     the last sample of the pool (first free slot if that is slot 128; "POOL FULL" if there is none left).
     The footer says where: "SAVE: SLOT 024, TRACK C";
   - given to the **selected track**, which can play it at once;
   - **written as a WAV file** (mono, 16 bits) in the recording folder (§ 12.6), named `SS_001.wav`,
     `SS_002.wav`…; message "SAVED 024 SS_007".
7. **CLEAR** (pad 6) discards the take. REC on an existing take starts a new one.

The take stays on screen after SAVE: you can cut a second piece from it by changing the region. The same
region of the same take is not saved twice: SAVE goes dark and another press shows "ALREADY SAVED (024)".
While writing, SAVE blinks and the header shows the stage ("SAVE WRITE 40%"); REC and CLEAR may be refused
for a moment at the very start ("SAVING..."). If the file cannot be written ("WRITE FAILED (SLOT 024)"),
the sample can still be played but will not come back when the patch is reopened.

### 11.3 Metronome

With **CLIK** above OFF, a short click sounds on each beat during an armed or running take (and in REC mode
during playback). It is added to MAIN **after** the sampler's input: it is never recorded, even with the
MAIN source. With the sequence playing, it follows its beats; with the sequence stopped, it counts from the
start of the take, at the BPM tempo.

## 12. Samples, pool and files

### 12.1 The pool

The **pool** is the module's store of samples: **128 numbered slots**, shared by the 8 tracks. A track plays
the slot given by its **SMPL** setting (SRC page); a lock on SMPL plays another slot on one step.

- Formats read: WAV 16 or 24-bit integer, 32-bit float, mono or stereo (a stereo file is mixed to mono),
  any sample rate.
- Memory: **64 MB** for the whole pool, about 11 min 40 s of sound at 48 kHz. Beyond that, "POOL FULL" and
  the following files are not loaded.
- Files load in the background; a track whose sample is not there yet stays silent.
- The pool is **not** a folder: each slot remembers the path of its own file, and slots can come from
  different folders.

### 12.2 Filling the pool

- *Load a folder of samples…*: the folder's WAV files, in alphabetical order, into the free slots.
- *Load a sample for track X…*: one file, into the target slot if there is one, otherwise into the first
  free slot; it becomes the selected track's sample.
- SAVE in the SAMPLING view (§ 11).
- *Load a pool…* (§ 12.4).

### 12.3 Tidying: target slot, removal, clearing

- **Target slot**: in SAMPLES mode, press an empty slot (it blinks amber). The next sample loaded for a
  track or stored by SAVE goes there. This is how you **fill a gap** left by a removal.
- **Remove** a sample: SAMPLES mode, **1 held + slot**. The file stays on the disk, the other slots do not
  move.
- **Clear** the pool: *Clear the sample pool*.

### 12.4 Pool files (.sspool)

A **pool file** is the list of the slots and their files. It keeps sets of samples (a drum kit, the sounds
of a song) to recall them in another patch.

- *Save the pool…*: writes the file (`.sspool` extension added if needed). Keep them wherever you like, for
  instance in a `Pools` folder next to your samples.
- *Load a pool (replaces the pool)…*: clears the pool, then puts **each sample back in its original slot**:
  the tracks, which point to slot numbers, find their sounds again.

The patch does not need the pool file: it stores the path of each slot itself. The pool file is only there
to carry a set of samples from one patch to another.

### 12.5 Sample root: paths that travel

By default, the patch remembers the **full path** of each file (`D:\Samples\Kicks\k1.wav`). If the samples
move, or if the patch is opened on another machine, the slots stay empty ("BAD FILE").

The **sample root** solves this: a file under the root is remembered by its path **relative to the root**
(`Samples/Kicks/k1.wav`), and found again under the root of the machine that opens the patch. It is set
with the menu *Sample root folder (SD card or its copy)…*. It is a setting of the computer, not of the
patch (file `SeqSampler.json` in Rack's user folder); *No sample root* goes back to full paths.

Rules to follow:

- Choose as root the **top-level folder** of your organisation (the root of an SD card or a USB key, for
  instance `D:\`), **not a subfolder** such as `D:\Samples`: relative paths start at the root, they must be
  the same everywhere.
- If you work on a **copy** of the card on the computer, keep exactly the same folder layout and choose the
  copy as root.
- Files outside the root are kept as full paths: they will not travel.
- After setting the root, **save again** the patches and pool files made before: paths become relative
  when they are saved.

The menu shows the current root ("none: full paths" without one). The complete procedure, from the SD card
to the patch, is in the [appendix](#appendix-4ms-metamodule).

### 12.6 Recording folder of the takes

Takes stored by SAVE are written in the **recording folder**:

- the one chosen with *Sample recording folder…* (saved in the patch);
- otherwise the folder of the last load (*Record next to the loaded samples* goes back to this choice);
- otherwise `SeqSampler` in Rack's user folder.

The menu shows the current folder. Put it **under the sample root** (for instance `D:\Samples\SeqSampler`)
so that the takes travel with the patch. The names `SS_nnn.wav` continue the folder's numbering (highest
number + 1).

## 13. Module menu (right click)

| Option | Role |
|---|---|
| *Load a folder of samples…* | loads a folder's WAV files into the free slots (§ 12.2) |
| *Load a sample for track X…* | loads a file for the selected track, into the target slot or the first free slot |
| *Clear the sample pool* | clears the pool (the files stay on the disk) |
| *Save the pool…* | writes a `.sspool` pool file (§ 12.4) |
| *Load a pool (replaces the pool)…* | replaces the pool with the file's, each sample in its slot |
| *Sample root folder (SD card or its copy)…* | chooses the sample root (§ 12.5); the next line shows it |
| *No sample root* | back to full paths |
| *Sample recording folder…* | chooses the folder where SAVE writes the takes (§ 12.6); the next line shows it |
| *Record next to the loaded samples* | cancels that choice: takes go to the folder of the last load |
| *Clock input* | rate expected on the CLK input: 1/16 (one pulse per step) or 24 PPQN |
| *Clock output* | CLK output rate: 1/16 (one pulse per step), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Clear track X (patterns and settings)* | clears the selected track, like 1 + A–H |
| *Grid MIDI input* / *Grid MIDI output (LEDs)* | the grid's port, input and output |
| *Knobs MIDI input* / *Knobs MIDI output (LEDs)* | the knob controller's port, input and output |
| *Resync controller LEDs* | sends all the LEDs again (after replugging) |
| *Controller slot (knob template)* | slot 1 to 8: factory template (channel 9 to 16) that gives the controllers to this module (§ 3) |
| *Select knob template: factory n (SysEx)* | puts the knob controller on the template of the slot (factory 1, channel 9, by default) and gives the controllers to this module |

Both inputs feed the same sorting by channel: if a MIDI interface merges both controllers, choose it for
the grid and for the knobs.

## 14. Outputs, clock and saving

### Playing alone or following another module

Without cables, the module plays alone, at its own tempo. To make it follow another module (a sequencer of the
plugin, a clock…), connect the three outputs **CLK**, **RST** and **RUN** of the master to its three inputs of the
same name. The outputs of the module can in turn drive a third one, and so on.

- **CLK**: the clock received replaces the internal tempo, which comes back when unplugged. One pulse per sixteenth
  note, or 24 per quarter note: *Clock input* menu. After a start, the module waits for the first pulse. The screen shows
  **EXT** instead of the tempo, or **WAIT** as long as no clock comes.
- **RUN**: when the gate goes up, playback starts from step 1; when it goes down, it stops. In between, PLAY and ▲
  still work.
- **RST**: back to step 1, played at the next pulse if CLK is plugged.
- **RUN and RST both plugged**: RUN becomes **pause / resume**, and only RST goes back to the start. After a pause of
  the master, the module goes on from where it was.

**PAT: the pattern chosen by the master.** A recorder such as Tape 8, or any steady voltage, can choose the pattern: 1 V =
pattern 1, 2 V = pattern 2, up to 8 V. A new value puts **all the tracks** on that pattern at once and starts again from
step 1, without waiting for the end of the loop; pattern chains are cleared. In between, patterns can still be changed
on the grid. Each start and each RST bring back the pattern asked for. At 0 V, nothing is asked.

The master and the module need the **same rate**: 1/16 by default on both sides.

### Outputs and saving

- **Outputs A to H**: each track's mono sound, after the envelope, the overdrive and the MIX level, before
  the pan. **A patched output takes its track out of MAIN**: a track can be processed on its own without
  being heard twice in the mix.
- **CLK**: pulses of 5 ms at most, at the chosen rate (*Clock output* menu or CLK, SETUP page). **RST**: a pulse at
  each return to step 1, together with the first clock pulse. **RUN**: gate high during playback.
- **The patch saves**: steps, locks and patterns, track settings (play direction, arpeggiator and
  chain included), tempo and scale, the paths of the pool's
  slots (not the audio), the recording folder, the MIDI ports, the track and page shown, the sampling
  settings. Not the current take: only the samples stored by SAVE, through their file. When the patch is
  opened, the pool reloads in the background.

## Appendix: 4ms MetaModule

SeqSampler works the same way on the MetaModule: same controllers, same modes, same pages, same screen
(sharp when the module's screen is opened, with texts in plain yellow and orange).

The mouse, the computer keyboard and the fold-out grid (§ 3) only exist in VCV Rack: on the MetaModule, the
module is played with the controllers. The MULTI output (16 channels) does not exist there either: its cables are
limited to 4 channels.

### Connecting both controllers

The MetaModule has a single USB host port. Both controllers go through a **USB MIDI host interface**
(tested with the CME H4MIDI WC), itself plugged into the MetaModule:

- in the interface's setup tool (HxMIDI Tools for the H4MIDI), route **both controllers to the USB port**
  (merged), and **the USB port to both controllers** (for the LEDs);
- the knob controller must arrive on **channel 9** (factory template 1, or the channel of the slot chosen) and the
  grid on channel 1: do not let the interface change the channels;
- check that everything gets enough power (otherwise, a separately powered interface or a powered hub).

Module menu: *Controllers MIDI input* (choose the interface, or *All ports*) and *Controllers MIDI output
(LEDs)*. There is no automatic choice of the controllers on the MetaModule.

### Samples on the SD card

On the MetaModule, the sample root is fixed: the SD card (`sdc:/`), then the USB key (`usb:/`). The menu
shows it (*Sample root: sdc:/, then usb:/*). A relative path saved in the patch is looked for on the card,
then on the key.

So that a patch prepared in VCV Rack finds its samples directly on the MetaModule:

1. Put the samples **on the SD card**, in a folder, for instance `Samples/Kicks`, `Samples/Loops`.
2. In Rack, with the SD card in the computer (drive `D:` for instance), choose *Sample root folder…* =
   **the root of the card, `D:\`**, not `D:\Samples`. You can also work on a copy of the card: same layout,
   and the copy as root.
3. Load samples and pools **from the card** (or its copy), and set *Sample recording folder…* to a folder
   on the card (for instance `D:\Samples\SeqSampler`).
4. Save the patch: the paths are relative (`Samples/Kicks/k1.wav`). Copy the patch to the card and open it
   on the MetaModule: it finds its samples.
5. Patches and pool files made before the root was set hold full paths: reopen them in Rack and save them
   again.

`.sspool` pool files can be kept anywhere on the card (for instance `Samples/Pools`): the patch does not
depend on them, they only load a set of samples from the menu.

### Sampling

- With no folder chosen and no sample loaded, takes are written to `sdc:/SeqSampler/`.
- The MetaModule has no reliable clock: names are numbered (`SS_001.wav`…), without a date.
- A take is written in small slices, so as not to freeze the device; the screen's header shows the stage
  ("SAVE WRITE 40%"). A file whose writing failed cannot be deleted by the MetaModule: delete it from a
  computer.

### MetaModule knobs

Nothing to map: everything is played on the two controllers. The panel's BPM and VOLUME knobs can be mapped
to MetaModule knobs like any parameter.
