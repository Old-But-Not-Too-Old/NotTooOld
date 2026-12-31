# TAPE 8 — User Guide

**Module: Tape 8** · 77 HP · VCV Rack 2 only · eight-track recorder with a timeline

<p align="center"><img src="img/Tape8_panel.png" alt="Tape 8 panel in VCV Rack" width="1386"></p>

Tape 8 lets you build a whole song inside Rack. Record up to **eight stereo tracks**, together or one by one,
while the others play. Takes become clips on a grid of bars, which you move, cut, copy and mix.

A row can also hold a [group of 8 tracks](#groups-of-8-tracks): the whole of SeqFM, SeqTwine or SeqSampler, track by track,
through a single cable.

Tape 8 sets the tempo: it drives the sequencers of the patch, and everything stays in line.

## Contents

1. [Getting started](#getting-started)
2. [Reading the panel](#reading-the-panel)
3. [Syncing the sequencers](#syncing-the-sequencers)
4. [Changing patterns during the song](#changing-patterns-during-the-song)
5. [Recording](#recording)
6. [Editing clips](#editing-clips)
7. [Looping, and redoing a passage](#looping-and-redoing-a-passage)
8. [Mixing](#mixing)
9. [Automating the mix](#automating-the-mix)
10. [Groups of 8 tracks](#groups-of-8-tracks)
11. [Importing and exporting](#importing-and-exporting)
12. [Where the files are](#where-the-files-are)
13. [Inputs and outputs](#inputs-and-outputs)
14. [Menu](#menu)
15. [Troubleshooting](#troubleshooting)

## Getting started

1. Patch **CLK** and **RST** (top right) to the sequencers of your patch, and **MASTER** to the sound card.
2. Patch a voice to **IN L** of track 1, and to **IN R** if it is stereo.
3. Set **TEMPO**, then arm the track with its red **R** button. You hear its input.
4. Press the big **REC** button: after the count-in, recording starts at the beginning of a bar.
5. Press **STOP**: the take ends with the current bar, and the clip appears.
6. Disarm track 1, arm track 2, and do it again: track 1 plays while track 2 records.

<p align="center"><img src="img/Tape8_patch.png" alt="Example patch: a voice being recorded on track 1" width="1000"></p>

In this example, CLK and RST drive a sequencer (yellow cables), the voice goes into IN L of track 1 (red cable), and
MASTER goes to the sound card (violet cables).

## Reading the panel

<p align="center"><img src="img/Tape8_zones.png" alt="Tape 8 panel with its nine numbered areas" width="1386"></p>

| Area | Contents |
|---|---|
| 1 | transport: START, STOP, PLAY, REC, AUTO, LOOP, metronome (CLICK) and count-in (COUNT-IN) |
| 2 | position, time, tempo, state; on the right, the tempo knob |
| 3 | inputs of the eight tracks |
| 4 | ruler: loop zone at the top, bar numbers, pattern markers and playback head below |
| 5 | the tracks: their clips, and their name on the right |
| 6 | grid and editing commands, overview of the song |
| 7 | arm, mute, solo and mix of each track, and its meter |
| 8 | level of the effect returns and of the output |
| 9 | common inputs and outputs |

**One row = one track**, following the signal: inputs on the left, clips in the middle, then name, buttons and mixing on
the right. The **R**, **M** and **S** buttons arm, mute and solo the track. All other inputs and outputs are in the column on
the far right; the names of the outputs are orange.

At the top, the display shows the position (bar, beat, sixteenth), the time, the tempo and the state, and the pattern
asked from the sequencers if there are [markers](#changing-patterns-during-the-song). When less
than an hour of recording is left on the disk, `REC LEFT` (or `MIN LEFT`) shows how many minutes.

Next to RET 1, RET 2 and MASTER, a stereo meter shows the level **after** the knob. It turns orange from −3 dB, and
red for two seconds beyond ±10 V: the sound then clips in the audio interface.

The meter at the right of each row shows the level of the track **before** the mixer. It turns red when the input
goes beyond ±10 V, the limit of the recording.

The small curve buttons and the **AUTO** button are used to [automate the mix](#automating-the-mix).

## Syncing the sequencers

- **CLK** sends sixteenth notes. The menu also offers quarter notes, eighth notes and 24 pulses per quarter note.
- **RST** sends a pulse at the start, 2 ms before the first clock: sequencers play their step 1 on the first beat.
- **RUN** stays at 10 V during playback.
- No clock is sent during the count-in.
- After a **pause** (PLAY during playback), playback goes on without a RESET.

**Good to know:** starting from bar 17, sequencers still play their step 1. That does no harm to a short looping
pattern. A long sequence that evolves must be recorded from its beginning.

## Changing patterns during the song

Markers **P1** to **P8**, placed on the ruler, tell the sequencers which pattern to play from there on. Connect the
**PATTERN** output to the **PAT** input of SeqFM, SeqTwine, SeqSampler or SeqTracker, along with CLK, RST and RUN.

<p align="center"><img src="img/Tape8_patterns.png" alt="Markers P1, P2, P1 and P3 on the ruler, and the right-click menu" width="824"></p>

Markers are in the strip of the **bar numbers**, under the loop zone:

| Gesture | Effect |
|---|---|
| Right-click the strip | adds a marker: choose P1 to P8 |
| Right-click a marker | changes its number, or deletes it |
| Drag a marker | moves it; dropped on another one, it replaces it |
| Click a marker | puts the head on it |

They follow the grid chosen with **SNAP**; with SNAP off, or with Alt, they move by sixteenth notes. Everything can be undone with
**Ctrl+Z**. A marker stays on its bar when clips are moved or when the tempo changes.

- The change happens **exactly on the marker**: all the tracks of all the connected sequencers go to that pattern and
  start again from step 1.
- When you start in the middle of the song, or when the loop turns, Tape 8 sends the pattern in force there.
- Between two markers, you can change patterns by hand on a sequencer. The next marker or the next start takes over again.
- Two markers in a row with the same number restart nothing.
- Before the first marker nothing is asked: the sequencers keep their patterns.

The output gives 1 V for P1, 2 V for P2, up to 8 V for P8, and 0 V without a marker. Leave CLK on sixteenth notes: with a
slower clock, the new pattern would wait for the next pulse.

## Recording

- **REC when stopped**: starts at the beginning of the bar the head is in, after the count-in chosen with
  **COUNT-IN** (0, 1 or 2 bars).
- **REC during playback**: recording starts at the next bar, without stopping anything.
- **STOP**: ends with the bar and goes back to the starting point. A **second press** cuts at once.
  **When stopped**, STOP takes the head back to the beginning of the song, or of the loop if LOOP is on.
- **REC during a take**: ends the take with the bar, and playback goes on.
- **Arming or disarming a track during a take**: the track joins the recording, or leaves it, on the next line of
  the grid chosen with **SNAP** (at once if SNAP is off). Its button blinks meanwhile; press again to cancel. If no
  track is armed any more, playback goes on and REC stays ready.
- A take **replaces** what lies under it on its track. The old file stays on the disk, and **Ctrl+Z** brings the
  old clip back.
- Mixing is not recorded in the takes: volume, mute and effects can still be changed later. To include it, see
  [Recording the mix on a track](#recording-the-mix-on-a-track).

**Locked tempo.** As soon as there is a clip, TEMPO no longer moves, because audio is not stretched. The menu can
change the tempo all the same: clips stay on their bar, but keep their length.

**Hearing the input.** By default, an armed track lets you hear its input whenever no clip is playing on it: when
stopped, while recording, and also during playback, before, between and after its clips. Right-click the name of the
track to choose always or never.

**Mono or stereo.** A take is stereo if **both IN L and IN R** are patched. With a single cable it is mono: the right side
of a stereo source is then not recorded. At the top right of a clip, one circle means a mono take, two circles a
stereo one.

**External synth.** A sound that goes through the sound card arrives late. *Input arrives late*, in the menu of the
track, puts the next takes back in place.

### Recording the mix on a track

An armed track with **no cable** in IN L and IN R records the mix. This lets you merge several tracks into one, with their
volumes, pans, automation and effects. `ARMED: MIX` then appears under its name.

<p align="center"><img src="img/Tape8_record_mix.png" alt="DRONE, PAD and LEAD soloed, recorded together on track 8" width="1000"></p>

1. Solo the tracks to merge, or mute the others.
2. Arm a track with no cable, then press **REC**. Let it run a little longer at the end, to keep the tail of the effects.
3. Mute the original tracks and turn the solos off. The new take is stereo and lined up with them.

Good to know:

- The mix is taken **before the MASTER knob**, and without the metronome. If the meter of the track turns red, turn down
  the volumes of the tracks being merged.
- The track that records does not hear itself: what it held before is not in the mix.
- Inputs you hear live are recorded too.
- Leave its **AUX sends at zero**: the effects are already in the take and would be heard twice. A message warns you.

## Editing clips

Audio files are never changed: everything can be undone with **Ctrl+Z**.

<p align="center"><img src="img/Tape8_clip_menu.png" alt="Right-click menu of a selected clip" width="560"></p>

| Gesture | Effect |
|---|---|
| Click a clip | selects it; Shift + click adds or removes one |
| Click an empty area | puts the head there, on the grid, when stopped or playing; deselects the clips |
| Drag over an empty area | selects a zone |
| Drag a clip | moves it, also to another track |
| Ctrl + drag | copies it |
| Drag an edge | shortens or extends it, within what was recorded. The edge lights up when it can be taken, from either side |
| Drag a white dot, at the top of the selected clip | fade in or fade out; zoom in if the clip is too narrow to show them |
| Alt during a gesture | ignores the grid |
| Right-click a clip | **volume** (−∞ to +12 dB) and [**transposition**](#transposing-a-clip), for the whole selection; rename, split there, duplicate, delete, remove the fades. See also [loudness and joined clips](#loudness-and-joined-clips) |

| Key or button | Effect |
|---|---|
| Space | play, pause |
| X or SPLIT | splits the selected clips at the head, or all of them if none is selected |
| Ctrl+C, Ctrl+X, Ctrl+V | copy, cut, paste at the head |
| L | puts the loop around the selected clips, and turns LOOP on |
| Ctrl+D or DUP | duplicates right after |
| Delete or DEL | removes from the timeline |
| Ctrl+A | selects everything (after a click in the timeline) |
| SNAP | chooses the grid: 4 bars, bar, beat, sixteenth, none |

These keys work when the pointer is **over the screen** of Tape 8. Elsewhere on the panel, Rack's own shortcuts
apply: Delete then removes the module.

Other keys work over **the whole panel**. Each one turns something on or off, like a click on the button:

| Key | Effect |
|---|---|
| S, M, R | solo, mute or arm the track under the pointer: its name, clips, buttons or knobs |
| Z | [enlarges](#enlarging-a-track) the track under the pointer, or goes back to the eight tracks; over a [group](#groups-of-8-tracks), opens it |
| A | goes back to all the rows, from an open group or an enlarged track |
| Esc | goes back one level: from the enlarged track, then from the open group |
| 1, 2, 3, 0, 4 | shows the [automation](#automating-the-mix) of AUX 1, AUX 2, PAN, VOL or Mute; also on the numeric keypad |
| 7, 8 (numeric keypad) | REC, AUTO |
| Ctrl+L | LOOP |

**Ctrl+S** saves the patch, as everywhere in Rack.

A clip replaces what it covers; what sticks out stays. A change made during playback is heard after a short moment.

**Moving around.** Click the ruler or an empty area to place the head, except while recording. Wheel over the ruler: zoom. Shift + wheel: scroll. At the bottom
right is an overview of the song: drag to move, wheel to zoom. **FOLLOW** keeps the head in view.

### Enlarging a track

**Double-click the name of a track**, or press **Z** over it, to give it the whole screen, with its automation if it is shown. A stereo take then
shows its two waveforms, left and right.

<p align="center"><img src="img/Tape8_zoom.png" alt="The PAD track enlarged, with its left and right waveforms" width="817"></p>

- Click another name to go to that track.
- Double-click again, or press Z, to go back to the eight tracks.
- While a track is enlarged, gestures and keys only act on that track.

**Right-click** a name for the menu of the track: name, colour, input monitoring.

### Loudness and joined clips

These commands are in the right-click menu of a clip.

**Others as loud as this clip** sets the volume of the other selected clips, so that they sound as loud as the one you
clicked. The measurement follows the sensitivity of the ear (LUFS standard) and ignores silences. Only the volume of the
clips changes: differences inside a clip remain. A clip that is too quiet stops at +12 dB, and a message says so.

**Join clips, from the first to the last** turns clips of one track into a single one:

1. click the first clip, then Shift + click the last one;
2. right-click, then *Join clips*.

Everything between the two is taken. Volumes, fades and transpositions are included, and gaps become silence. The result
is a new `…_JOINED.wav` file; the original takes are kept, and the automation does not change. **Split back** gives the
original clips back, where the joined clip is now, even after the patch has been reopened. If it is transposed, it must first
go back to 0.

### Transposing a clip

Right-click a clip, then **Transpose**: from −12 to +12 semitones. **Fine** adds up to 50 cents either way. The
calculation starts when the slider is let go; the display shows its progress, and the old sound plays meanwhile. The
transposition is then written before the name of the clip, for example `+7`.

**Transpose method** chooses how:

| Method | Length of the clip | For |
|---|---|---|
| **Balanced** (default) | unchanged | most sounds |
| **Smooth** | unchanged | pads, drones, chords; softens attacks |
| **Hits** | unchanged | rhythms and simple basses; attacks stay intact |
| **Tape** | lower = longer, higher = shorter | the effect of a tape slowed down or sped up |

- The original recording is never changed. Every change starts from it again: trying several pitches does not wear
  the sound, and 0 brings it back as it was.
- With Tape, a clip that gets longer stops at the next clip. Its edge can be pulled out later.
- A clip longer than 5 minutes must be split first.
- During a recording, the calculation waits for the end of the take.
- Each pitch creates a `…_PITCH.wav` file in the folder of the song. *Move unused takes* puts away those that are no
  longer used.

## Looping, and redoing a passage

The loop zone is the bar at **the very top of the ruler**:

<p align="center"><img src="img/Tape8_loop.png" alt="A 12-bar loop around the three selected clips" width="817"></p>

| Gesture | Effect |
|---|---|
| Drag an edge | changes its length |
| Drag the middle | moves the zone without changing its length |
| Drag next to it, over an empty area | draws a new zone |
| Double-click the zone | turns LOOP on or off |
| L key | goes round the selected clips, and turns LOOP on |

The zone follows the grid chosen with **SNAP**. With SNAP off, or with Alt, it moves by sixteenths. It can be changed
during playback.

**Good to know:** if the zone does not last a whole number of bars, the sequencers shift on every turn. *RESET when the
loop turns*, in the menu, restarts them with it.

With LOOP on, **REC only records the zone**:

- when stopped, a head placed before the zone gives you a run-up: the old clips play, recording starts with the
  zone, and everything stops at its end;
- while looping, recording takes the next full turn, and the loop goes on with the new take.

## Mixing

| Control | Effect |
|---|---|
| VOL (orange) | volume, −∞ to +6 dB |
| PAN (green) | pan; balance on a stereo track |
| AUX 1 (blue), AUX 2 (violet) | sends to the effects |
| M, S | mute, solo; several solos are possible |
| RET 1, RET 2 | level of the returns |
| MASTER | output level |

For example, patch **AUX 1 SEND** to a reverb and its output to **AUX 1 RETURN**. Sends follow the volume of the
track; the menu can take them before it. Mute and solo also act on the sends, not on the returns.

All these controls are ordinary Rack parameters: MIDI-Map can drive them from a controller.

To mix in another module, **TRACKS (POLY)** outputs the eight tracks before the mixer on two polyphonic cables,
left and right.

## Automating the mix

VOL, PAN, AUX 1, AUX 2 and Mute can change on their own during the song. Each track has one curve per control.

<p align="center"><img src="img/Tape8_automation.png" alt="Volume curves shown on the tracks" width="990"></p>

- **Without a curve**, the knob decides. It is shown as a dashed line.
- **With a curve**, the curve decides. The knob turns with it and wears a white dot.

### Showing the curves

Click the small curve button above VOL, PAN, AUX 1, AUX 2 or M, or use the keys **0** to **4**. The clips turn grey and the curves appear. Click
again to go back to the clips. A bright outline means that at least one track is automated.

**Several curves at once.** When a track is [enlarged](#enlarging-a-track), each button or key adds or removes a curve. Each
one has its own band, with its colour, name and value, and is edited as usual. Back to the eight tracks, only the last one
shown remains.

<p align="center"><img src="img/Tape8_bands.png" alt="Four automations of the same track: AUX 1, PAN, VOL and Mute" width="990"></p>

### Recording a movement

1. Turn **AUTO** on, then press PLAY or REC. The track does not have to be armed.
2. Turn a knob: the movement replaces the curve for as long as the gesture lasts.
3. Let go: the old curve resumes. If nothing follows, the last value stays.

Good to know:

- Each click on **M** writes a change, which lasts until the next change.
- In a loop, each turn only rewrites what is touched.
- One gesture = a single **Ctrl+Z**.
- **With AUTO off**, moving an automated knob is heard, then the curve resumes. Nothing is written.
- AUTO is always off when a patch is opened.

**With a controller (MIDI-Map)**, the gesture ends half a second after the last movement. The menu can extend it
until STOP. The knob acts as soon as it is touched, without a jump, even if it is not where the curve is.

### Editing by hand

| Gesture | Effect |
|---|---|
| Click in an empty spot | adds a point; use the ruler to place the head |
| Drag a point | moves it, between its two neighbours; its value is shown |
| Shift while dragging | fine adjustment of the value |
| Alt while dragging | ignores the grid and the pull towards 0 dB or the centre |
| Drag from an empty spot | selects points, on one or more tracks or bands |
| Delete or DEL | deletes the selected points |
| Double-click a point | deletes it |
| Right-click a point | type the exact value, or delete it |
| Right-click elsewhere | simplifies the curve, or clears it in the loop zone or on the whole track |

For **Mute**, dragging draws a muted passage, or opens it again when starting from a muted one. A click does the
same for one cell of the grid.

**Thinning a curve.** Right-click, then **Simplify**: the higher the setting, the fewer the points, and the smoother the
curve. It is drawn while you adjust, along with the number of points. When several points are selected, only those are
simplified.

<p align="center"><img src="img/Tape8_simplify.png" alt="The same curve with 75 points, then simplified to 21 points" width="800"></p>

SPLIT, DUP, copy and paste only act on clips: they are inactive while a curve is shown.

### When a clip is moved

The automation under a clip goes with it when it is moved, copied or duplicated. It replaces what was at the
destination. It stays in place when the clip is deleted, cut or recorded over. The menu can keep it from ever
moving.

## Groups of 8 tracks

A group records the eight tracks of SeqFM, SeqTwine or SeqSampler separately, through **a single cable**, on a single row of
Tape 8. There can be up to **three groups**, on any rows; the others remain normal tracks.

<p align="center"><img src="img/Tape8_group.png" alt="Three groups, SEQFM, SEQTWINE and SAMPLER, on rows 1 to 3; a passage of SEQTWINE is selected" width="1000"></p>

### Creating a group

1. Patch the **MULTI** output of the sequencer to **IN L** of a row **without clips**. The row becomes a group and takes the name
   of the sequencer. IN R is not used.
2. Remove the cables from its main output: otherwise you hear it twice.
3. Arm the row with **R** and record as usual.

- The volume of a new group is **−9 dB**, because eight tracks together are often too loud.
- A track that stays silent for the whole take leaves no clip and no file.
- Unplugging the cable changes nothing: the group and its clips stay.
- Right-clicking the name also creates a group, or goes back to a normal track. The row must be empty.
- A group does not record the mix: armed without a cable, it shows `NO INPUT`.

### Opening a group

**Double-click its name**, or press **Z** over it. Its tracks A to H take the eight rows, with their buttons, knobs and
meters. **‹ ALL**, above the names, or the **A** key goes back to all the rows.

<p align="center"><img src="img/Tape8_group_open.png" alt="The SEQTWINE group opened: its tracks A to H, with one clip per track" width="1000"></p>

- Each track is edited, mixed and automated like a normal track. Double-click its name, or press Z, to enlarge it.
- To redo a single track, arm only that one. On the closed group, **R** is then half lit.
- **S** inside a group only silences the other tracks of that group.
- When tracks of the group are muted or soloed, **M** or **S** of the closed group is half lit, like **R**.
- Opening or closing during a recording interrupts nothing.
- **MIDI controller**: the knobs and buttons mapped to rows 1 to 8 follow the view. With a group open, they set its tracks A to
  H. Changing the view changes no value, and the knob acts without a jump. Do the mapping with all groups closed.

### Editing a closed group

The clips of the eight tracks that overlap make **one block**, handled like a clip:

| Gesture | Effect |
|---|---|
| Move, copy, duplicate, delete, split | the eight tracks together |
| Drag an edge | cuts everything beyond it; only extends the clips that touch this edge |
| Drag a white dot | fades the clips that touch this edge |
| Right-click: volume, transposition | all the clips go up or down by the same amount; the volume shown is that of the loudest |
| Drag or paste onto another group | A onto A, B onto B… |

- A block replaces what it covers, on the eight tracks.
- It does not go onto a normal track. To take one clip out: open the group, **Ctrl+C**, go back to all the rows, then
  **Ctrl+V** with the mouse on the track you want. This also works the other way round.

### Mixing a group

The eight tracks are mixed, then go through AUX, PAN, VOL, M and S of the row. Turning the group down also turns down the
sends of its tracks. The group has its own automation curves, and so has each of its tracks: the two add up.

The meter of a group shows its level **after VOL**. It turns red when the mix of the group, or one of its inputs, goes beyond
±10 V. On **TRACKS (POLY)**, the channel of the row is the mix of its eight tracks.

## Importing and exporting

- **Import**: drop WAV files on a track, or use the menu. They are copied into the folder of the song and converted
  to its sample rate. Their tempo is not adapted. Several files dropped together on a closed group go to its tracks A, B, C…
- **Export the mix**: the song is played once from beginning to end, and MASTER is recorded with the effects and
  their tail, automation included. This happens in real time. The message `CLIPPED` means the mix is too loud: turn MASTER down and
  try again. STOP interrupts it.
- **Export the tracks**: one file per track, all the same length from bar 1, before the mixer, so without
  automation. A group gives one file per track. This is fast, and ready for other software.

## Where the files are

- The **patch** holds the clips, the edits and the mix.
- The **audio** is in a separate folder, created with the first take in Rack's user folder. *Open audio folder*, in
  the menu, opens it.
- **To copy a song to another computer, copy both**, then use *Locate audio folder*.
- **Tape 8 never deletes a take**, except the empty file of a group track that stayed silent. *Move unused takes* moves the ones no longer needed to an `unused` subfolder.
- Eight stereo tracks at 48 kHz take about 140 MB per minute; so does a group.
- A file is limited to 2 GB: about two hours in stereo at 48 kHz.

## Inputs and outputs

| Input | Role |
|---|---|
| IN L, IN R | track inputs; mono if only one is patched; with no cable, the track records the mix |
| PLAY IN, REC IN | triggers, like pressing the button |
| AUX 1 and 2 RETURN | effect returns; mono if only L is patched |

| Output | Role |
|---|---|
| CLK, RST, RUN | sync for the sequencers |
| PATTERN | pattern of the sequencers: 1 V = P1 … 8 V = P8, 0 V = none |
| AUX 1 and 2 SEND | sends to the effects |
| TRACKS (POLY) | the eight tracks before the mixer |
| MASTER | mix, returns and metronome |

## Menu

Right-click the panel, outside the screen.

<p align="center"><img src="img/Tape8_menu.png" alt="Tape 8 settings in the module menu" width="581"></p>

- **Tempo**: changes the tempo even when it is locked, when stopped.
- **Time signature**: 2/4 to 7/4, for the whole song.
- **Clock output**: rate of CLK.
- **Recording stops**: at the end of the bar, or at once.
- **RESET when the loop turns**: restarts the sequencers on every turn of the loop.
- **AUX 1 / 2 send**: after or before the volume.
- **Automation follows the clips**: the automation goes with the clips that are moved or copied.
- **Automation from a MIDI knob ends**: half a second after the last movement, or at STOP.
- **Remove all automation**: clears every curve, after confirmation.
- **Import, Export**: see [Importing and exporting](#importing-and-exporting).
- **Audio folder**: open, choose or locate the folder, move the unused takes.
- **Remove all clips**: empties the timeline and unlocks the tempo. The files stay.

## Troubleshooting

| Message or symptom | What to do |
|---|---|
| `ARM A TRACK FIRST` | arm at least one track with its R button |
| `AUX OPEN ON THIS TRACK` | this track records the mix, effects included: set its AUX sends to zero so that they are not heard twice |
| `SET RACK TO … kHz` | the song was recorded at another sample rate: choose it in *Engine > Sample rate* |
| Hatched clip, `MISSING` | the file cannot be found: *Locate audio folder* |
| `TRANSPOSE FAILED` | the original file cannot be found, or the disk is full |
| `NOT JOINED` | a file cannot be found, or the disk is full |
| `THE CLIPS OF A GROUP ONLY GO INTO A GROUP` | a block does not go onto a normal track: see [Editing a closed group](#editing-a-closed-group) |
| `OPEN THE GROUP FIRST…` | a normal clip cannot be dropped on a closed group: open it, then paste on one of its tracks |
| `NO INPUT` | group armed with no cable in IN L |
| `DISK SLOW` | the disk cannot keep up: holes in the sound, but never a shift |
| An armed track plays its clip, not its input | normal where it has a clip; right-click its name, *Hear the input*, *Always* |
| The sound is doubled | the voice is also patched straight to the sound card: keep only MASTER |
