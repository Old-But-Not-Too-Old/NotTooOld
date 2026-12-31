# SEQFM — User Guide

**Module: SeqFM** · 28 HP (53 with the grid open) · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · FM groovebox, played with the mouse or on two MIDI controllers

<p align="center"><img src="img/SeqFM_panel.png" alt="SeqFM in VCV Rack, grid open" width="954"></p>

SeqFM is an **eight-track FM groovebox**. Each track has a 64-step sequencer with *parameter locks*, a
four-operator FM voice followed by an overdrive, a filter and an amp envelope, and two LFOs. The settings
of a voice make a **sound**, stored in a pool of 128 sounds that you load onto a track or put on a single
step. SeqFM is inspired by the Elektron Digitone: it is an independent work, neither affiliated with nor
endorsed by Elektron.

The module is played **with the mouse** ([§ 3](#with-the-mouse-and-the-computer-keyboard)) or, handier live, **on two
MIDI controllers**, which it drives itself (it lights every LED):

- an **8 × 8 grid** with two-colour LEDs (Novation Launchpad Mini, first generation), on channel 1: the
  steps, the patterns, a keyboard, the sound pool, the modes;
- a **16-knob controller** with 8 pads and 4 arrows (Novation Launch Control, first generation, factory
  template 1), on channel 9: the parameter pages.

The module's screen shows what the knobs set: values, FM algorithm, envelopes, filter, LFOs, levels.

In short:

- 8 tracks, **8 patterns** per track, 64 steps, play range and **play direction**, speed and swing
  per track, **pattern chains**;
- per step: note, velocity, length, probability, condition, retrigs, micro timing, mutation, slide and
  **accumulation** (a note that climbs on each pass);
- **parameter locks** on every parameter of the voice and the LFOs, including the whole sound (*sound
  lock*);
- **Fill** layer, **Euclidean** fill, rotation, random notes, solo and mute;
- an **arpeggiator** per track, on the note of the steps or on the keyboard pads;
- **KEYS** mode in a scale (27 scales) and **REC** mode to record while playing;
- one FM voice per track: 8 algorithms, 4 operators, two modulation envelopes, overdrive, 24 or 12 dB
  filter, ADSR envelope, glide;
- a **pool of 128 named sounds**, 64 factory sounds (two drum kits among them), pool files and a default pool.

## Contents

1. [Panel](#1-panel)
2. [Getting started](#2-getting-started)
3. [The two controllers](#3-the-two-controllers), and [the mouse](#with-the-mouse-and-the-computer-keyboard)
4. [Tracks, patterns and steps](#4-tracks-patterns-and-steps)
5. [The grid: the modes](#5-the-grid-the-modes)
6. [Gestures with a held button](#6-gestures-with-a-held-button)
7. [The knob controller](#7-the-knob-controller)
8. [The voice and the parameter pages](#8-the-voice-and-the-parameter-pages)
9. [The screen](#9-the-screen)
10. [Recording while playing (REC mode)](#10-recording-while-playing-rec-mode)
11. [Sounds and the pool](#11-sounds-and-the-pool)
12. [Module menu (right click)](#12-module-menu-right-click)
13. [Outputs, clock and saving](#13-outputs-clock-and-saving)
14. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## 1. Panel

| Element | Role |
|---|---|
| **Screen** | Page shown, values of the 16 knobs, messages (§ 9) |
| **A to H** (left of the screen) | track: click = select, right click = mute; the small number is that of its pattern (§ 3) |
| **TAKE CONTROLLERS** | gives the MIDI controllers to this module (§ 3) |
| **OPEN GRID** | opens the grid on the right of the module, to play with the mouse (§ 3) |
| **MIDI GRID / KNOBS** | Activity LEDs: blink on each message received from the grid / the knobs |
| **PLAY** | Play / stop (the LED is lit while playing). PLAY always restarts from the beginning |
| **BPM** | Tempo, 30 to 300 BPM (linked to the BPM setting of the SETUP page: the last one touched wins) |
| **VOLUME** | Main volume (linked to the MAIN setting of the SETUP page) |
| **CLK / RST / RUN** (inputs) | To follow another module: clock, back to step 1, play gate (§ 13) |
| **PAT** (input) | Chooses the pattern of all the tracks: 1 V = pattern 1 … 8 V = pattern 8 (§ 13) |
| **CLK / RST / RUN** (outputs) | Clock (rate in the menu), pulse at the return to step 1, play gate (§ 13) |
| **A to H** | One mono output per track. **A patched output removes its track from the main mix** |
| **MAIN L / R** | Stereo mix (±5 V, soft saturation beyond) |
| **MULTI** | The eight tracks on a single 16-channel polyphonic cable: A left, A right, B left… H right, to record or mix them separately. After the level and pan of the MIX page, before VOLUME. **Patching it does not change the main mix** |

The controllers are optional: everything also works with the mouse (§ 3).

## 2. Getting started

**Without controllers**, skip steps 1 and 2 and click **OPEN GRID**: the grid opens with the same buttons. *Press* =
click, *hold* or *keep pressed* = right click, *turn a knob* = drag its cell on the screen (§ 3).

1. **Plug both controllers** in over USB, then add SeqFM. The module picks by itself the first device whose
   name contains "Launchpad" for the grid and "Launch Control" for the knobs, for input and output.
   Otherwise, choose them in the module menu (§ 12).
2. If the knobs do nothing, choose *Select knob template: factory 1 (SysEx)* in the menu: the knob
   controller switches to the template that sends on channel 9.
3. Press button **5** on the grid (SOUNDS mode): the pool slots that hold a sound light up (64 factory
   sounds to begin with). Press a slot: its sound is loaded onto the selected track (A) and you hear it.
4. Press button **1** (STEPS mode) and a few pads: these are the steps of track A.
5. Start playback: the **▲** arrow of the knob controller, the PLAY button or the RUN input.
6. Go to track B with **B** (right of the grid) or **►**, load a sound onto it, place some steps.
7. Turn the knobs: page **SYN1** (pad 2) for the FM timbre, **FLTR** (pad 4) for the filter, **AMP**
   (pad 5) for the envelope and the volume.
8. When you like a sound, store it in an empty pool slot (SOUNDS mode, page 2: press 5 again, § 11).

## 3. The two controllers

<p align="center"><img src="img/SeqFM_en_controllers.svg" alt="The grid and the knob controller" width="640"></p>

The module sorts the messages **by MIDI channel**, whatever port they come from: channel 1 = grid,
channel 9 = knobs. So you can plug each controller into its own port, or both into one MIDI interface
that merges them.

**The grid** has 64 square pads, 8 round buttons on top (**1 to 8**) and 8 on the right (**A to H**):

- buttons **1 to 8** choose the grid **mode** with a short press, and act as modifiers when held (§ 6);
- buttons **A to H** are the 8 tracks;
- the **pads** show what the mode asks for: the track's steps, the patterns, a keyboard, the pool…

**The knob controller** has 16 knobs, 8 pads and 4 arrows:

- the **8 pads** choose the parameter **page**: TRIG, SYN1, SYN2, FLTR, AMP, LFO, MIX, SETUP; a **second
  press on TRIG** shows the **ARP** page (the arpeggiator), a third one goes back to TRIG;
- the **16 knobs** set the parameters of that page (top row = 1 to 8, bottom row = 9 to 16);
- **▲** starts or stops playback, **▼ + knob** sets all steps at once, **◄ ►** change track (§ 7).

The module sends the LEDs on every change, plus a slow continuous refresh. If a controller was unplugged,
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

<p align="center"><img src="img/SeqFM_unfolded.png" alt="SeqFM, grid open in VCV Rack" width="716"></p>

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
| load a sound | click **5 SOUNDS**, then a slot |
| store the track's sound | click **5 SOUNDS**, then an empty slot; for a full slot: right click **6**, then click |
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

- **8 tracks** A to H. Each track has its FM voice and its sound (the settings of pages SYN1 to LFO). A
  track is **monophonic**: a new trigger takes over the voice (without a click); with SLID, the note
  glides to the next one.
- **8 patterns** per track. Each track chooses its pattern on its own; a pattern change waits for the end
  of the loop (immediate when stopped).
- A track can **chain several patterns** (§ 5.3), one loop each, and go through its steps in another
  **direction**: backwards, back and forth, at random (DIR, § 8.1).
- **64 steps** per pattern, played from a **first step** to a **last step** (1 to 16 by default). A step
  is a sixteenth note at speed ×1.
- A step has a **state**: off, **STEP** (always plays), **FILL** (plays only in Fill), **NO FILL** (silent
  in Fill). A step is called active if it plays outside Fill.
- Each step has its **values** (note, velocity, length, probability, condition, retrigs, micro timing,
  mutation, slide, accumulation: TRIG page, § 8.1) and its **locks**: values of the voice's parameters for
  this step only (§ 7.2).
- Notes count in **degrees of the scale** chosen (SETUP page): changing the scale reharmonises the
  melodies. Degree 0 is the track's note: C4, plus the TUNE setting (SYN1 page) and the TRSP
  transposition. In the Chromatic scale, one degree = one semitone.

## 5. The grid: the modes

<p align="center"><img src="img/SeqFM_en_modes.svg" alt="The 8 grid modes" width="760"></p>

A **short press** (under 0.4 s, with no other button) on a button 1 to 8 chooses the mode, on release. A
short press on the current mode goes back to STEPS mode (except SOUNDS: it switches to slots 65–128).
The current mode's button is amber (REC: red), the others faint green; a held button is amber.

### 5.1 STEPS (button 1)

<p align="center"><img src="img/SeqFM_en_view_steps.svg" alt="STEPS mode: colours of the steps and tracks" width="700"></p>

The 64 pads are the 64 steps of the selected track, left to right then top to bottom.

- **Press on an off step**: it turns on (with the track's default TRIG values, § 8.1); a FILL step
  becomes STEP.
- **Press on a lit step**: it turns off on release, unless a knob was turned during the press (you were
  setting a lock) or another button was used.
- **Held pad + knob**: parameter lock on this step (§ 7.2). You can hold several pads.
- **Held pads + 1**: these steps go back to the track's settings (§ 6).
- **Pad held + short press on other steps**: these steps become a **copy** of the first one (state, TRIG
  values, note included, and locks), their own settings overwritten ("STEP 5 COPIED TO 7"). The copy is
  made when each tapped step is released, and not if a knob turned during its press: to set the same lock
  on several steps, hold them all while turning the knob.
- **A–H**: track selection.

### 5.2 FILL (button 2)

<p align="center"><img src="img/SeqFM_en_view_fill.svg" alt="FILL mode" width="700"></p>

The grid shows the **Fill layer**: green = STEP (always plays), amber = FILL (only in Fill), faint red =
NO FILL (silent in Fill).

- **Press on a step that does not play in Fill**: it will, right on the press (an off step becomes
  FILL, a NO FILL step becomes STEP again).
- **Press on a step that plays in Fill**: it will not any more, on release (a STEP becomes NO FILL, a
  FILL step turns off).
- Held pad + knob: locks, as in STEPS mode (an off step becomes FILL).

Fill is on for a track when:

- its **A–H button is held** in FILL mode (for as long as it is held; a short press also selects it);
- the **temporary Fill** 2 + A–H is held (§ 6);
- the **continuous Fill** 1 + 2 is on (all tracks).

Button 2 blinks amber while a track is in Fill. Fill is checked at the moment the step plays.

### 5.3 PATTERN (button 3)

<p align="center"><img src="img/SeqFM_en_view_pattern.svg" alt="PATTERN mode" width="700"></p>

Each **row is a track** (A at the top), **columns 1 to 8 are its patterns**.

- **Press on a pad**: the track of this row will switch to that pattern at the end of its loop (right away
  when stopped). The requested pattern blinks amber.
- **Copy**: hold **2**, press the source pattern (it blinks red), then the destination pattern, on the same
  track or another. Steps, locks and range are copied, not the track's sound. You can chain several copies
  without releasing 2.
- **Clear**: hold **1** and press a pattern: it becomes empty. There is no undo, unless you made a temporary
  save of that pattern before (3 + 1, § 6).
- **Chain**: hold a pad, then press another pad **of the same row**: the track plays the patterns from
  one to the other in turn, one loop each ("TRACK A: CHAIN 1-3"). It starts with the held pad, goes up,
  then back to the lowest one. The patterns of the chain are faint green, and the TRIG screen shows
  "CHAIN 1-3". When playback starts, the chain starts again from its lowest pattern. A single press on a
  pad of the row, or 3 + a column, cancels the chain.
- From any mode, **holding 3** shows this view; **3 + a pad of column c** switches **all 8 tracks** to
  pattern c (§ 6).

### 5.4 KEYS (button 4)

<p align="center"><img src="img/SeqFM_en_view_keys.svg" alt="KEYS mode in the Major scale" width="700"></p>

The grid becomes a keyboard that plays the selected track, **only on the notes of the scale**: each pad
to the right goes up one degree, each row up about a fourth (5 semitones in Chromatic, 3 degrees for a
7-note scale, 2 or 3 for 5 or 6 notes). The bottom-left pad is an octave below the track's note.

- The **full amber** pad(s) play the track's note (degree 0, TRSP included); the other tonics are faint
  amber.
- The velocity is the track's default (TRIG page). The sound lasts while the pad is pressed, then the
  envelope goes into its release (REL, AMP page).
- If the track's **arpeggiator** is on (ARP page, § 8.9), the pads held no longer sound directly: their
  notes (8 at most) are arpeggiated at the tempo as long as a pad is held, playing or not. A pad added
  or released changes the notes without restarting the arpeggio. Meanwhile, the track's steps are
  silent.
- Nothing is recorded: to record while playing, see REC mode (§ 10).

### 5.5 SOUNDS (button 5)

<p align="center"><img src="img/SeqFM_en_view_sounds.svg" alt="SOUNDS mode" width="700"></p>

The grid shows the **slots of the sound pool**: 1 to 64, then 65 to 128 after pressing 5 again (button 5
turns red). The selected track's sound is amber, the other full slots faint green.

- **Press on a full slot**: its sound is **loaded onto the selected track** and you hear it (0.3 s, at
  the track's note).
- **Press on an empty slot**: the track's sound is **stored** there (§ 11.3).
- **Hold 6 + slot**: stores the track's sound in that slot, **replacing** what was there (empty slots
  light faint red while 6 is held).
- **Hold 1 + slot**: **empties the slot**.

The pool, files and factory sounds are covered in § 11.

### 5.6 REC (button 6)

<p align="center"><img src="img/SeqFM_en_view_rec.svg" alt="REC mode" width="700"></p>

REC mode records what you play during playback: the grid is the keyboard of the selected track, **A–H are
drum pads** (each plays and records its own track). Details in § 10.

### 5.7 SOLO and MUTE (buttons 7 and 8)

The grid shows the steps, as in STEPS mode. Buttons A–H put tracks in **solo** (mode 7) or **mute**
(mode 8): press one or more tracks together, the change happens when the last one is released. From
another mode, **hold 7 / 8 + A–H** does the same without changing mode.

| View | A–H |
|---|---|
| SOLO | green = soloed, faint red = muted, amber = pressed or marked |
| MUTE | red = muted, faint green = soloed, amber = pressed or marked |
| other modes | green = selected, red (faint if not selected) = muted, faint green = solo, brief amber = the track plays, blinking amber = Fill |

## 6. Gestures with a held button

**Hold** a button (white mark, 1) **then** press another (blue mark, 2). A button used as a modifier does
not change mode on release.

<p align="center"><img src="img/SeqFM_en_gestures_held.svg" alt="Gestures: range, back to the track's settings, clearing, Fill, Euclidean, rotation" width="760"></p>

<p align="center"><img src="img/SeqFM_en_gestures_held2.svg" alt="Gestures: temporary Fill, patterns, temporary save, pool, random notes, solo and mute" width="760"></p>

| Gesture | Action |
|---|---|
| **1 + first pad** | first step of the pattern playing (the last step follows if it was before) |
| **1 + further pads** | last step, counted from the first pad |
| **step held + other steps** | **copy of the held step** onto the tapped steps: state, TRIG values (note included) and locks; their settings are overwritten (§ 5.1) |
| **step pads + 1** | **these steps go back to the track's settings**: locks cleared, TRIG values = the track's, **except NOTE** ("STEP RESET") |
| **1 + A–H** | **clears the track**: 8 patterns, track sound and settings, mute and solo |
| **A–H + 1** | **all steps** of the pattern playing go back to the track's settings, as above; the steps stay in place ("STEPS RESET: A") |
| **A–H + 2** | **clears the trigs** of this track's pattern playing (steps, values, locks); range and sound kept |
| **1 + 2** | **continuous Fill** on / off, all tracks |
| **2 + pad n** | **Euclidean**: n steps spread evenly over the range, from the first step (in FILL mode: in the Fill layer) |
| **2 + 1 / 2 + 3** | **rotation** one step left / right, with values and locks |
| **2 + A–H** | **temporary Fill** of these tracks, until 2 is released |
| **2 + pads** (PATTERN mode) | **copy**: source pattern, then destination (§ 5.3) |
| **1 + pad** (PATTERN mode) | **clears** that pattern (§ 5.3) |
| **3 + pad of column c** | **all 8 tracks** switch to pattern c (end of loop) |
| **3 + 1** | **temporary save** of the 8 tracks (pattern playing, track sound and settings) |
| **3 + 2** | **recall** of the temporary save ("NOTHING SAVED" if there is none) |
| **6 + slot** (SOUNDS mode) | stores the track's sound in the slot, replacing its content |
| **1 + slot** (SOUNDS mode) | empties the slot |
| **6 + A–H** | **random notes** in the scale on the lit steps of these tracks (within an octave) |
| **7 / 8 + A–H** | marked tracks, **solo / mute** toggled when 7 / 8 is released |

Order matters: **1 then 2** = continuous Fill, **2 then 1** = rotate left; **3 then 2** = recall, **2
then 3** = rotate right; **1 then A–H** clears the whole track, **A–H then 1** only resets its steps to
the track's settings, **A–H then 2** clears its trigs; **1 then a pad** sets the range, **a pad then 1**
resets that step to the track's settings.

"Going back to the track's settings" is handy after trying out locks: the step plays the track's sound as
it is now, with the velocity, length, probability… set on the TRIG page with no pad held. The note is
kept, so the melody does not move. The temporary save is not saved in the patch: it is for trying changes
and going back (like the *temp save* of Elektron machines, for all tracks).

## 7. The knob controller

<p align="center"><img src="img/SeqFM_en_launchcontrol.svg" alt="The knob controller and its LEDs" width="760"></p>

- **Pads 1 to 8**: the page shown (TRIG, SYN1, SYN2, FLTR, AMP, LFO, MIX, SETUP).
- **Second press on pad 1 (TRIG)**: **ARP** page (red pad); once more: back to TRIG. The page changes
  on release, and not if a knob was turned during the press (pad held + knob = all tracks, § 7.2).
- **▲**: play / stop (green while playing).
- **Hold ▼ + knob**: the setting applies to all steps of the track (§ 7.3).
- **◄ ►**: previous / next track; with a step pad held, clearing of locks (§ 7.2);
  with a page pad held, reset / random of the page (§ 7.4).

### 7.1 Knobs without value jumps

The knobs serve every page and every track, so their position does not match the value shown. SeqFM
**never makes a value jump**: only the movement counts, and the value catches up with the knob position as
you turn. Turning up, what is left between the value and its maximum is spread over what is left of the
knob's travel: the value reaches its maximum just as the knob reaches its end stop. From then on, knob and
value are aligned until the next page change.

### 7.2 Locks, and setting all tracks

<p align="center"><img src="img/SeqFM_en_knob_gestures.svg" alt="Gestures between the grid and the knob controller" width="760"></p>

- **Held step pad + knob**: a **lock** (*parameter lock*). The parameter takes, for this step only, a
  value other than the track's. Several pads held: each receives the same change from its own value. An
  off step held while turning a knob turns on.
- The locked step lights **amber** on the grid; on the screen, the parameter's box is **filled amber**.
  The page pads that hold a lock of this step light faint red.
- Lockable parameters: pages **SYN1** (including **SND**: another sound from the pool on this step,
  § 11.4), **SYN2**, **FLTR**, **AMP** and **LFO**. The TRIG page parameters belong to the step itself
  (pad held = the step's value).
- **Held step pad + ◄**: clears the locks of the page shown for this step; **+ ►**: all the step's locks.
  **Held pad + 1** (grid) also resets its TRIG values to the track's (§ 6).
- **Held page pad + knob**: **all tracks**. The same change is applied to the 8 tracks, each from its own
  value (the screen shows "ALL" in red). On the MIX page, a knob acts on its column for all tracks. Global
  settings (SETUP) and SND are not affected.

### 7.3 Setting all steps at once (▼ + knob)

While **▼** is held, a knob acts on **all steps of the pattern playing** on the selected track ("ALL
STEPS: VEL" at the foot of the screen):

- **TRIG page**, step parameter (NOTE, VEL, LEN, PROB, COND, RTRG, MICR, MUTA, SLID, ACCU): the track's
  value is set as usual, and it is **written to all placed steps** (FILL steps included), overwriting
  their own values. Example: ▼ + VEL to give a whole hi-hat line the same velocity, ▼ + NOTE to bring a
  melody back to a single note;
- **sound pages** (SYN1, SYN2, FLTR, AMP, LFO): the track's value is set, and **this parameter's locks
  are cleared on all steps**. Example: ▼ + CUT takes back control of the whole track's cutoff when some
  steps had their own;
- with a **page pad held as well**, the same on all 8 tracks;
- the other parameters (SPD, SWNG, DIR, ARP, MIX, SETUP…) are set as usual. Step pads held at the same time are
  ignored, and stay lit.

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
- The random leaves out the range (STRT, END), the speed (SPD), the volume (VOL) and the sound (SND);
  the reset only leaves out SND (◄ on TRIG therefore also sets the range back to 1–16 and the
  speed to x1). MIX and SETUP pages: neither ("MIX: NO RANDOM HERE").
- No undo: to be able to go back, make a temporary save first (3 + 1), then recall it (3 + 2).

## 8. The voice and the parameter pages

Each track has its voice:

```
4-operator FM ─► OVERDRIVE ─► FILTER ─► AMP (ADSR) ─► VOL, PAN, MIX
 (SYN1, SYN2)      (FLTR)      (FLTR)      (AMP)        (AMP, MIX)
```

With no grid pad held, the knobs set the **selected track**; with a step pad held, they set **that step**
(TRIG values or locks). Names fit in 4 characters on the screen; the full name of the last knob turned
appears at the foot of the screen.

### 8.1 TRIG (pad 1): the step and the track

<p align="center"><img src="img/SeqFM_screen_trig.png" alt="TRIG page screen" width="480"></p>

The graphic area shows the 64 steps as on the grid (locked steps in amber, first and last underlined,
playhead), the pattern playing, the range, the requested pattern ("NEXT 2") and the held step
("STEP 5").

| Knob | Name | Role |
|---|---|---|
| 1 | **NOTE** | step note, ±24 degrees of the scale (shown in semitones) |
| 2 | **VEL** | velocity: up to 100, acts on brightness (modulation depth) and level; above, on level only |
| 3 | **LEN** | note length (gate time): 1/8 to 64 steps, INF (until the next note) |
| 4 | **PROB** | probability of playing, 0 to 100 % |
| 5 | **COND** | condition: `---` (always), then a:b = plays on loop a out of b (1:2, 2:2, 1:3…4:4), or `1ST` = on the first loop only (since the start or the last pattern change) |
| 6 | **RTRG** | retrigs: 1 to 8 triggers within the step |
| 7 | **MICR** | micro timing: −23 to +23 forty-eighths of a step |
| 8 | **MUTA** | mutation: on each pass, with this probability, the note is replaced by a nearby degree (up to an octave at 100 %); the written note does not change |
| 9 | **SPD** | track speed: /8, /4, /3, /2, 2/3, 3/4, x1, 4/3, 3/2, x2, x3, x4 |
| 10 | **SWNG** | track swing, 50 to 75 % (every other step delayed) |
| 11 | **STRT** | first step of the pattern playing |
| 12 | **END** | last step of the pattern playing |
| 13 | **TRSP** | track transposition, ±24 degrees (also for the keyboard) |
| 14 | **SLID** | slide: ON = the note glides from the previous one (GLID time, AMP page), and does not restart the envelopes if the previous one still sounds (legato) |
| 15 | **ACCU** | accumulation, −4 to +4 (see below) |
| 16 | **DIR** | play direction of the track: FWD, REV, PEND, RND, DRNK (see below) |

With no pad held, knobs 1 to 8, 14 and 15 set the **default values** taken by steps you turn on afterwards
(and ▼ + knob writes them to all steps, § 7.3).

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

### 8.2 SYN1 (pad 2): the FM timbre

<p align="center"><img src="img/SeqFM_screen_syn1.png" alt="SYN1 page screen: algorithm 2" width="480"></p>

The voice has **four oscillators**, A, B1, B2 and C. Depending on the **algorithm**, each one is:

- a **carrier**: you hear it;
- a **modulator**: it bends the sound of another oscillator, which adds harmonics.

The carriers go to two listening outputs, **X** and **Y**, balanced by MIX. The graphic area draws the
algorithm: an **amber** square is heard on X, a **white** square on Y, an **empty** square only modulates;
a line links a modulator (above) to what it modulates; the small loop marks the oscillator that carries
the feedback (repeated at the top right: "FB:B2"). Below the algorithm: the ratios and the X / Y mix bar.

| Knob | Name | Role |
|---|---|---|
| 1 | **ALGO** | algorithm, 1 to 8 (table below); the change is crossfaded |
| 2 | **C** | ratio of C: 0.25, 0.5, 0.75, then 1 to 16 |
| 3 | **A** | ratio of A: in steps of 0.25 up to 5, 0.5 up to 10, then 11 to 16 (fractional ratios give bell sounds) |
| 4 | **B1** | ratio of B1 (as C) |
| 5 | **B2** | ratio of B2 (as C) |
| 6 | **HARM** | harmonics, ±64: centred, sines; to the left, C's waveform gets richer (organ, square, saw); to the right, that of A and B1 |
| 7 | **DTUN** | detunes A (up) and B2 (down): slow beating up to 64, then clear detuning up to about a semitone |
| 8 | **FDBK** | feedback: the oscillator marked with a loop modulates itself (bright, then gritty) |
| 9 | **MIX** | X / Y balance: 0 = X only, 127 = Y only |
| 10 | **BRIG** | brightness: scales the A and B modulation levels (64 = 100 %, 127 ≈ 200 %); the knob to play live |
| 11 | **TUNE** | track tuning, ±36 semitones around C4 |
| 12 | **FINE** | fine tuning, ±50 cents |
| 13 | **SND** | the track's pool sound (slot 1 to 128, `---` = none); with a pad held: sound lock (§ 11) |

Each ratio multiplies the note played. A carrier's ratio changes the pitch you hear; a modulator's
ratio mostly changes the colour. Whole-number ratios stay harmonic. "A → C" reads "A modulates C":

| ALGO | Modulation A (LEV A) | Modulation B (LEV B) | Feedback | Character |
|---|---|---|---|---|
| **1** | A → C | B2 → B1 and B1 → C | A | versatile, rich |
| **2** | A → C | B2 → B1 | B2 | two independent sounds, one on X and one on Y |
| **3** | A → C, B2 and B1 | level of B2 on X | A | organ, chords |
| **4** | A → C | B2 → B1 and B1 → A | B2 | four oscillators stacked: hard, growling |
| **5** | A → C | B2 → B1, B1 → A and B2 → A | B1 | dense, textures |
| **6** | A → C and A → B1 | B2 → C and B2 → B1 | A | metal, pads |
| **7** | A → C, and level of A on X | B2 → B1, and level of B2 on Y | A | soft, additive |
| **8** | A → C | level of B2 on X and of B1 on Y | B1 | separate layers |

In algorithms 2, 4, 5 and 8, the feedback is on B1 or B2: raise the level of modulation B (SYN2 page) to
hear it clearly; in 2 and 8, also turn MIX towards Y. In algorithm 8, Y stays silent while modulation B
is at 0.

### 8.3 SYN2 (pad 3): modulations A and B

<p align="center"><img src="img/SeqFM_screen_syn2.png" alt="SYN2 page screen" width="480"></p>

Each of the algorithm's two modulations has a **level** and an **envelope**, restarted on each note:
modulation A on knobs 1 to 4, modulation B on knobs 5 to 8. The graphic area draws both envelopes and
their live level (red bar).

| Knob | Name | Role |
|---|---|---|
| 1 / 5 | **ATK** | envelope attack: 0.5 ms to 30 s |
| 2 / 6 | **DEC** | decay towards END: 0.5 ms to 30 s |
| 3 / 7 | **END** | final level, held until the next note (127 = the modulation stays at its level) |
| 4 / 8 | **LEV** | modulation depth (what it modulates depends on the algorithm) |

Low END: the sound is bright at the start of the note, then mellows (electric piano, bell, pluck bass).
Long ATK: the timbre opens up gradually. The envelope runs its course even after the note ends.

### 8.4 FLTR (pad 4): overdrive and filter

<p align="center"><img src="img/SeqFM_screen_fltr.png" alt="FLTR page screen" width="480"></p>

The overdrive sits **before** the filter: you can saturate hard, then soften. The graphic area shows the
filter's response curve (cutoff as a vertical line) and, on the right, the filter envelope.

| Knob | Name | Role |
|---|---|---|
| 1 | **CUT** | cutoff, 20 Hz to 20 kHz (in low-pass, fully open, the filter is taken out of the path) |
| 2 | **RES** | resonance |
| 3 | **TYPE** | LP24 (24 dB/octave low-pass), LP12 (gentler), HP12 (high-pass) |
| 4 | **ENV** | amount of the filter envelope on the cutoff, ±64 (up to ±8 octaves) |
| 5 | **FATK** | filter envelope attack |
| 6 | **FDEC** | filter envelope decay (it always returns to CUT) |
| 7 | **KTRK** | key tracking: the cutoff follows the note (64 ≈ 50 %, 127 = 100 %) |
| 8 | **DRIV** | overdrive: warm saturation, at roughly constant volume (0 = no overdrive) |

### 8.5 AMP (pad 5): envelope and volume

<p align="center"><img src="img/SeqFM_screen_amp.png" alt="AMP page screen" width="480"></p>

| Knob | Name | Role |
|---|---|---|
| 1 | **ATK** | attack: 0.5 ms to 30 s |
| 2 | **DEC** | decay towards SUS |
| 3 | **SUS** | sustain level, held as long as the note lasts (LEN) |
| 4 | **REL** | release after the note ends; INF (127) = the sound stays at the SUS level until the next note (pads, drones) |
| 5 | **PAN** | pan: L64 … C … R63 (the same as on the MIX page) |
| 6 | **VOL** | track volume |
| 7 | **GLID** | glide time of SLID steps |

The graphic area draws the ADSR with the note length ("GATE 1" = LEN of one step) and, on the right, the
live level of the voice.

### 8.6 LFO (pad 6): two LFOs per track

<p align="center"><img src="img/SeqFM_screen_lfo.png" alt="LFO page screen" width="480"></p>

LFO 1 on the top row, LFO 2 on the bottom row. The graphic area shows one cycle of each LFO (amplitude =
depth), its current value (red dot), its destination and its speed.

| Knob | Name | Role |
|---|---|---|
| 1 / 9 | **SPD** | speed: 0.01 to 10 Hz (SYNC = FREE), or cycle length at the tempo (SYNC = BPM): 1 to 512 steps, shown in steps (`1` to `12`), then in bars of 16 steps (`1B`, `1.5B`… `32B`) |
| 2 / 10 | **WAVE** | SIN (sine), TRI (triangle), RND (random steps), SRND (smooth random) |
| 3 / 11 | **DEST** | destination: `---`, TUNE, FINE, RATA (ratio A), HARM, DTUN, FDBK, MIX, BRIG, ALEV, BLEV (levels of modulations A and B), CUT, RES, DRIV, PAN, VOL, then the speed or depth of the other LFO: L2SP, L2DP for LFO 1, L1SP, L1DP for LFO 2 |
| 4 / 12 | **DEPT** | depth, −64 to +63 (negative = inverted; ±64 = the parameter's whole range) |
| 5 / 13 | **MODE** | FREE (runs freely, realigned on PLAY), TRIG (restarts on each note of the track), ONE (a single cycle per note), HOLD (value taken at the note and held) |
| 6 / 14 | **FADE** | fade-in of the modulation after each note: 0, then up to 30 s |
| 7 / 15 | **PHAS** | start phase, 0 to 360° |
| 8 / 16 | **SYNC** | FREE (Hz) or BPM (locked to the tempo) |

Destinations follow the LFO while the sound plays. Two LFOs on the same destination add up. The 16 LFO
settings can be locked per step and are part of the sound.

An LFO can also modulate the speed (SP) or depth (DP) of the other LFO: LFO 1 on L2SP makes LFO 2 speed up
and slow down; LFO 1 on L2DP makes LFO 2's modulation come and go, even with DEPT at 0. The modulated
speed changes without steps (in BPM mode, it moves from one cycle length to the next). Both LFOs can
modulate each other.

A blue line under a box of another page (here under CUT, FLTR page) shows that an LFO modulates that
parameter, and how far.

### 8.7 MIX (pad 7): levels and pans

<p align="center"><img src="img/SeqFM_screen_mix.png" alt="MIX page screen" width="480"></p>

Here each knob sets **one track**: top row = mix level of tracks A to H, bottom row = their pan (the same
as PAN on the AMP page). The screen shows a meter per track, the mix level (amber line), the muted tracks
(red letter, here E) and those whose individual output is patched ("o": they no longer go through MAIN).

### 8.8 SETUP (pad 8): global settings

<p align="center"><img src="img/SeqFM_screen_setup.png" alt="SETUP page screen" width="480"></p>

| Knob | Name | Role |
|---|---|---|
| 1 | **BPM** | tempo, 30 to 300 |
| 2 | **MAIN** | main volume |
| 3 | **CLK** | CLK output rate: 1/16, 1/8, 1/4, 24pq, 48pq |
| 4 | **SCAL** | scale (27 scales, full name at the foot of the screen) |
| 5 | **QUAN** | REC mode quantisation: ON (default) / OFF |
| 6 | **CLIK** | metronome level in REC mode, OFF by default |

Scales: Chromatic, Major, Minor, Harmonic minor, Melodic minor, Dorian, Phrygian, Lydian, Mixolydian,
Locrian, Major / Minor pentatonic, Blues, Whole tone, Hirajoshi, In-sen, Iwato, Kumoi, Yo, Pelog,
Chinese, Hungarian minor / major, Ukrainian dorian, Phrygian dominant, Double harmonic, Neapolitan minor.
The graphic area shows the number of sounds in the pool, the processing quality (*Quality* menu, § 12),
the number of voices sounding and the screen's frame rate.

### 8.9 ARP (second press on pad 1): the arpeggiator

<p align="center"><img src="img/SeqFM_screen_arp.png" alt="ARP page screen" width="480"></p>

Each track has an **arpeggiator**, set on the ARP page: a second press on the TRIG pad shows it (red
pad), a third one goes back to TRIG. With MODE on anything but OFF, a step that plays no longer gives one
note but an **arpeggio of its note**, lasting the length of the step (LEN; INF: until the track's next
step). In KEYS mode, the pads held are arpeggiated (§ 5.4).

| Knob | Name | Role |
|---|---|---|
| 1 | **MODE** | OFF, UP, DOWN, CYCL (up then down, the ends not repeated), SHUF (each cycle in a random order, every note once), RND (random) |
| 2 | **SPD** | duration of an arpeggio note, in steps of the track: 1/4 to 8 (1/2 = two notes per step); follows the track speed SPD |
| 3 | **RNGE** | range, 1 to 4 octaves: the notes are repeated in each octave above |
| 4 | **NLEN** | length of each note, 5 to 100 % of its duration; at 100 %, the note holds until the next one: with SLID on the step, the arpeggio plays legato and glides from note to note |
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
- The velocity, locks and sound lock of the step apply to all the notes of its arpeggio. LFOs in TRIG
  mode restart on the first note only. ACCU, MUTA and TRSP shift the whole arpeggio.
- The ARP settings belong to the track: no lock per step. TRIG pad held + knob = all tracks (§ 7.2). They
  are part of the temporary save and of the patch.
- The screen shows the first 16 notes of the arpeggio of a single note (the held step's, else the track's
  note), lowest at the bottom, highest at the top; the note that goes back to OFS1 is orange. In SHUF and
  RND, the rising order is drawn dimmed ("RANDOM ORDER"). "PLAYING" or "KEYS" shows in red while an
  arpeggio plays.

## 9. The screen

<p align="center"><img src="img/SeqFM_en_screen_zones.svg" alt="The four zones of the screen" width="760"></p>

- **Header**: track and pattern (`A1` = track A, pattern 1), page, status in red ("REC", "REC Q",
  "ALL"), held step ("STEP 5", "STEP 5+" for several), tempo, playing (green triangle) or stopped.
- **Graphic area**: depends on the page (§ 8).
- **16 boxes**, laid out like the knobs, in four groups of four: name in grey, value in amber. Filled
  amber box = lock of the held step; amber outline = last knob turned; blue line = modulated by an LFO.
- **Footer**:
  - the track's sound: slot number and name (`001 FM BASS`), followed by **`*`** if the track's settings
    no longer match the slot (a knob was turned since loading); with a held step that carries a sound
    lock, "LOCK 004 BELL";
  - the grid mode (or FILL in red);
  - messages ("A: 003 E-PIANO", "A SAVED TO 065", "SLOT 065 CLEARED", "STEP RESET", "TRACK A: CHAIN 1-3", "ALL STEPS: VEL",
    "TRIGS CLEARED: A", "FACTORY SOUNDS LOADED"…) and the full name of the scale;
  - the full name and value of the last knob turned.
- **Tabs**, on the last line: the 8 pages, to click (§ 3). The name and value of the last knob turned then take
  the place of the messages. The screen captures in this guide do not have these tabs.

## 10. Recording while playing (REC mode)

1. Short press on **6**: REC mode. Button 6 is red and blinks during playback; the screen shows "REC"
   ("REC Q" if QUAN = ON).
2. With the sequence stopped, you can practise: the pads play without writing anything. Recording starts
   when playback starts.
3. **Play**: the grid is the keyboard of the selected track (◄ ► to change track), **A–H** are drum pads
   that each play their track at its default TRIG note.
4. Each hit is written on the **step nearest** to the track's playhead. QUAN = ON: exactly on the step;
   QUAN = OFF: the offset is kept in the micro timing (MICR). The press duration gives the length LEN.
5. **Automation**: during playback, turning a knob of a sound page (SYN1, SYN2, FLTR, AMP, LFO) places
   locks on the lit steps the playhead crosses, as long as it turns.
6. **Erasing while playing**: hold 1 + A–H erases this track's step as the playhead passes, as long as
   A–H is held.
7. **Metronome**: set CLIK (SETUP page); it clicks on each beat during playback in REC mode (higher on the
   first beat of 4), in MAIN only.

## 11. Sounds and the pool

### 11.1 Track sound, pool

A **sound** is the set of a voice's settings: pages SYN1, SYN2, FLTR, AMP and LFO (52 values), with a
name of up to 16 characters. The **pool** holds **128 slots** of sounds, shared by the 8 tracks.

- **Loading** a sound onto a track **copies** its values into the track: you can then retouch anything
  without changing the slot. The **SND** setting (SYN1 page) remembers the slot the sound came from; the
  footer adds `*` when the track has been retouched.
- **Storing** a track's sound copies its values into a slot.
- The pool is saved **in the patch**: a patch opened elsewhere finds its sounds again.

### 11.2 Loading a sound

- **SOUNDS mode** (button 5): press a full slot. The sound is loaded onto the selected track and played
  for 0.3 s.
- **SND knob** (SYN1 page), with no pad held: browses the pool, each full slot met is loaded onto the
  track.

### 11.3 Storing a sound, emptying a slot

- **SOUNDS mode, press on an empty slot**: the track's sound is stored there ("A SAVED TO 065"). It keeps
  the name of the sound it came from, otherwise it is called "USER 065". The track's SND then points to
  this slot.
- **Hold 6 + slot**: stores the track's sound in a slot, **even a full one** (its content is replaced).
  Handy to update a sound you have just retouched: 6 + its own slot.
- **Hold 1 + slot**: empties the slot ("SLOT 065 CLEARED"). Tracks that came from it keep their settings.
- **Renaming**: module menu, field *Rename sound nnn (track X), then Enter*: it renames the slot of the
  selected track's sound.

### 11.4 Sound lock

Held step pad + **SND**: the step plays **another sound from the pool** ("LOCK 004 BELL" in the footer),
for the duration of this step. The step's own locks still take priority over that sound: you can lock a
bell sound on a step and, on top of it, its cutoff. A whole drum kit can fit on one track this way:
factory kick, snare and hi-hat locked on different steps.

### 11.5 Factory sounds, pool files, default pool

- **64 factory sounds**, filling the first page of the grid (one row per family from slot 26 on).
  *Factory sounds (replaces the pool)* brings them back (replacing the whole pool).

  | Slots | Sounds |
  |---|---|
  | 1–13 | FM BASS, ACID FM, E-PIANO, BELL, PLUCK, SOFT PAD, ORGAN, BRASS, DIGI LEAD, FM KICK, FM SNARE, METAL HAT, WOOD TOM |
  | 14–25 | 12 drones and pads: DARK BREATH, SLOW CHOIR, GLASS ORGAN, IRON WIND, DEEP RUMBLE, WARM FIFTHS, HOLLOW PIPES, NOISE TIDE, OPENING PAD, BOWED METAL, SOLID BASS, SOFT KEYS |
  | 26–32 | basses: SUB BASS, DX BASS, SLAP BASS, PICK BASS, ROLLING BASS, WOBBLE BASS, DRONE BASS |
  | 33–40 | drum kit 1: PUNCH KICK, SNARE, CLAP, CLOSED HAT, OPEN HAT, LOW TOM, MID TOM, HI TOM |
  | 41–48 | drum kit 2: BOOM KICK, HARD KICK, RIM SHOT, SNAP SNARE, RIDE, CRASH, SHAKER, COWBELL |
  | 49–56 | percussion and mallets: CONGA, CLAVE, WOOD BLOCK, MARIMBA, KALIMBA, GLOCK, VIBES, STEEL DRUM |
  | 57–64 | keys, leads, pads, drones: HARP, CLAV, SQUARE LEAD, FM FLUTE, GLASS PAD, WARM STRINGS, DARK DRONE, SHIMMER DRONE |

  The empty slots are then on page 2 (65–128, press 5 again): save your own sounds there, or in a slot
  of page 1 that you have cleared.

  **Drum kits.** The drum sounds are edited like any other and follow NOTE (toms and congas can be
  tuned). Two recipes are used:

  - **pitch drop** (kicks, toms, CONGA, body of SNARE): LFO 1 (TRI, 10 Hz, TRIG mode, starting at its
    top) modulates TUNE, and LFO 2, standing still, brings the speed of LFO 1 down (destination SPD of the
    other LFO) through its FADE. LFO 1 slows down and stops: the pitch starts at TUNE + DEPT of LFO 1 and
    falls back onto TUNE. DEPT of LFO 1 sets the size of the drop, FADE of LFO 2 its length (beyond about
    0.17 s, the pitch ends below TUNE). These sounds therefore use both their LFOs;
  - **noise** (snares, clap, hi-hats, cymbals, shaker): algorithm 5 with the four operators detuned (high
    DTUN), FDBK at maximum and high LEVEL A / B. When envelopes A and B fall, the noise turns back into
    the sine of C: the body of the snare.
  For a clap made of several claps, add retrigs (RTRG) on its step.
- **Pool files** (`.sfmpool`): *Save the sound pool…* writes the pool to a file; *Load a sound pool
  (replaces the pool)…* loads it back, each sound in its original slot (the tracks, which point to slots,
  find their sounds again). To keep sets of sounds from one song to the next.
- **Default pool**: *Save the pool as the default of new modules* saves the current pool as the starting
  point of every new SeqFM (file `SeqFM_default.sfmpool` in the Rack user folder). *Forget the default
  pool (factory sounds)* goes back to the factory sounds. Modules already in patches keep their own pool.

## 12. Module menu (right click)

| Option | Role |
|---|---|
| *Save the sound pool…* | writes a `.sfmpool` pool file (§ 11.5) |
| *Load a sound pool (replaces the pool)…* | replaces the pool with the file's, each sound in its slot |
| *Factory sounds (replaces the pool)* | replaces the pool with the 64 factory sounds |
| *Save the pool as the default of new modules* | starting pool of new modules |
| *Forget the default pool (factory sounds)* | new modules start from the factory sounds |
| *Rename sound nnn (track X), then Enter* | renames the slot of the selected track's sound (16 characters, upper case) |
| *Quality* | **HQ** (2× oversampling, fine control rate: the default) or **Eco (MetaModule)**: half the processing, slightly less clean highs on very bright sounds |
| *Clock input* | rate expected on the CLK input: 1/16 (one pulse per step) or 24 PPQN |
| *Clock output* | CLK output rate: 1/16 (one pulse per step), 1/8, 1/4, 24 PPQN, 48 PPQN |
| *Clear track X (patterns and sound)* | clears the selected track, like 1 + A–H |
| *Grid MIDI input* / *Grid MIDI output (LEDs)* | grid port, input and output |
| *Knobs MIDI input* / *Knobs MIDI output (LEDs)* | knob controller port, input and output |
| *Resync controller LEDs* | sends all LEDs again (after replugging) |
| *Controller slot (knob template)* | slot 1 to 8: factory template (channel 9 to 16) that gives the controllers to this module (§ 3) |
| *Select knob template: factory n (SysEx)* | puts the knob controller on the template of the slot (factory 1, channel 9, by default) and gives the controllers to this module |

Both inputs feed the same channel sorting: if a MIDI interface merges both controllers, choose it for the
grid and for the knobs.

## 13. Outputs, clock and saving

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

- **Outputs A to H**: the mono sound of each track, after the filter, the envelope and the MIX level,
  before the pan. **A patched output removes its track from MAIN**: you can process a track separately
  without hearing it twice in the mix.
- **CLK**: pulses of 5 ms at most, at the chosen rate (*Clock output* menu or CLK, SETUP page). **RST**: a pulse at
  each return to step 1, together with the first clock pulse. **RUN**: gate high during playback.
- **Voices**: one voice per track, so 8 voices. A voice whose sound has ended computes nothing: the cost
  depends on how many tracks sound at the same time.
- **The patch saves**: steps, locks and patterns, the tracks' sounds and settings (play
  direction, arpeggiator and chain included), tempo and scale, the
  sound pool, the quality, the MIDI ports, the track and page shown.

## Appendix: 4ms MetaModule

SeqFM works the same way on the MetaModule: same controllers, same modes, same pages, same screen (shown
sharp when you open the module's screen, with plain yellow and amber text). The screen captures in this
guide actually come from the MetaModule.

The mouse, the computer keyboard and the fold-out grid (§ 3) only exist in VCV Rack: on the MetaModule, the
module is played with the controllers. The MULTI output (16 channels) does not exist there either: its cables are
limited to 4 channels.

### Connecting both controllers

The MetaModule has a single USB host port. Both controllers go through a **USB host MIDI interface**
(tested with the CME H4MIDI WC), itself plugged into the MetaModule:

- in the interface's setup tool (HxMIDI Tools for the H4MIDI), route **both controllers to the USB port**
  (merged), and **the USB port to both controllers** (for the LEDs);
- the knob controller must arrive on **channel 9** (factory template 1, or the channel of the slot chosen) and the
  grid on channel 1: do not let the interface change channels;
- make sure the whole setup has enough power (otherwise, a separately powered interface or a powered
  hub).

Module menu: *Controllers MIDI input* (choose the interface, or *All ports*) and *Controllers MIDI output
(LEDs)*. There is no automatic choice of the controllers on the MetaModule.

### Processing and polyphony

- Quality is **Eco** by default (*Quality*): the FM voice is not oversampled and envelopes, LFOs and
  filters are updated every 32 samples.
- **At most 6 voices** sound at once: all 8 tracks still play, but when a 7th track starts a note while 6
  are sounding, the quietest voice (lowest envelope, preferably a released note) fades out in 2 ms. The
  SETUP screen shows "VOICES SOUNDING n/6". With short sounds (drums, bass), the limit is not heard; with
  long pads (REL = INF), prefer shorter releases.
- Rough figure: the processor goes up to about 70 % when several tracks sound at the same time.

### Sounds and files

- The pool travels in the patch: a patch prepared in VCV Rack finds all its sounds on the MetaModule.
- *Save the sound pool…* and *Load a sound pool…* open the MetaModule's file browser (SD card `sdc:/` by
  default, USB stick possible).
- The default pool and the renaming of sounds exist only in VCV Rack: prepare and name your sounds in
  Rack, then save a pool file or the patch.

### MetaModule knobs

Nothing to map: everything is played on the two controllers. The panel's BPM and VOLUME knobs can be
mapped to MetaModule knobs like any other parameter.
