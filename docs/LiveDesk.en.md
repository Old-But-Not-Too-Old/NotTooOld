# LIVEDESK — User Guide

**Module: LiveDesk** · 28 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · live desk, played on a MIDI controller

<p align="center"><img src="img/LiveDesk_panel.png" alt="LiveDesk panel in VCV Rack" width="504"></p>

LiveDesk puts what you need to play a set into a single module: an **eight-channel desk**, **one looper per
channel**, three auxiliary sends, a filter and an equalizer per channel, **eight effects to hold** on the
mix, a FREEZE and four LFOs.

The module is played **entirely on one MIDI controller**, which it drives itself (it lights every LED): the
**Novation Launch Control XL, first generation**, with its 24 knobs, 8 faders and 24 buttons. LiveDesk is
an independent work, neither affiliated with nor endorsed by Novation.

One simple rule shapes it all: **what you need at any moment never moves**. The faders are always the
volumes, the bottom row of buttons is always the loops. Only the knobs and the top row of buttons change
roles.

In short:

- 8 channels: **4 stereo and 4 mono**, with gain, filter, 3-band EQ, mute, solo, volume and pan;
- **8 independent loops**, up to 120 s: overdub, speed from −2× to +2×, crossfaded loop point;
- loops **locked to the clock**, which make up for a slightly late press;
- 3 stereo **AUX** sends, before or after the fader;
- 8 effects to hold or latch: ROLL, TAPE, GATE, DRIVE, CRUSH, FILTER, DELAY, EQ, plus **FREEZE**;
- 4 **LFOs** with two destinations each, whose action you see on the screen;
- 8 **presets** that recall the whole desk in one gesture.

## Contents

1. [Panel](#1-panel)
2. [Getting started](#2-getting-started)
3. [The controller](#3-the-controller)
4. [The signal path](#4-the-signal-path)
5. [The loops](#5-the-loops)
6. [The knob pages](#6-the-knob-pages)
7. [Playing the effects](#7-playing-the-effects)
8. [The presets](#8-the-presets)
9. [All the gestures](#9-all-the-gestures)
10. [The screen](#10-the-screen)
11. [Tempo and clock](#11-tempo-and-clock)
12. [Module menu (right click)](#12-module-menu-right-click)
13. [What is saved](#13-what-is-saved)
14. [Troubleshooting](#14-troubleshooting)
15. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## 1. Panel

| Element | Role |
|---|---|
| **Screen** | Channels, loops, knobs of the page shown, messages (§ 10) |
| **MIDI LED** | Blinks on each message received from the controller |
| **Inputs 1 to 4** | Stereo channels, L and R. With L alone, the channel is mono |
| **Inputs 5 to 8** | Mono channels |
| **CLOCK** | Clock (pulse rate in the menu, § 11) |
| **RESET** | A pulse makes this moment beat 1 |
| **MAIN L / R** | The mix, effects included |
| **AUX 1, 2, 3 L / R** | The three sends, to your external effects |

The panel has no knob and no button: without a controller, the module keeps the settings saved in the patch
and mixes its inputs.

Patch the returns of your external effects wherever you like: into two free channels of LiveDesk (you can
then loop them), or further on, into another mixer.

## 2. Getting started

1. **Connect the controller** by USB, then add LiveDesk. The module selects by itself the device whose name
   contains “Launch Control XL”, as input and output, and sets it to factory template 1. There is nothing
   to program in the controller.
2. **Patch a sound** into input 1, and MAIN L / R to your audio output.
3. **Move the faders.** The controller does not report where its faders are: on the first movement, the
   module only takes the starting point, then the volume follows. A fader that has not moved yet is drawn as
   an outline on the screen.
4. **Record a loop**: press **bottom button 1** (it turns red), play, press again: the loop runs (green). A
   third press adds a layer (amber).
5. **Listen to the loop alone**: page **2 LOOP** (one press on **▼**), third knob of column 1 (**MIX**) fully
   right. The instrument is free for something else.
6. **Hold an effect**: in **DEVICE** mode, hold **top button 1** (ROLL), then release it.
7. **Hold ►**: FREEZE turns the mix into a sustained pad.
8. When you like the desk, **save a preset**: hold **▲** and press a top button.

With a clock on CLOCK, step 4 changes a little: recording starts and ends **on the bar** (the button blinks
while waiting, § 5.3).

## 3. The controller

<p align="center"><img src="img/LiveDesk_en_controller.svg" alt="The controller: knobs, faders, buttons" width="760"></p>

| Control | Role |
|---|---|
| **8 faders** | Volume of channels 1 to 8, always |
| **24 knobs** | The page shown: 7 pages (§ 6) |
| **8 bottom buttons** | The loop of channels 1 to 8, always (§ 5) |
| **8 top buttons** | Depend on the mode chosen on the right |
| **DEVICE, MUTE, SOLO, RECORD ARM** | The mode of the top buttons |
| **▲ ▼** | Short press: previous / next page. Held: presets (§ 8) |
| **◄** | **SHIFT**, to hold (§ 9) |
| **►** | **FREEZE**, to hold |

### 3.1 The modes of the top row

| Button | The top buttons… |
|---|---|
| **DEVICE** (at start) | play the 8 **effects** (§ 7) |
| **MUTE** | mute the channels |
| **SOLO** | solo channels |
| **RECORD ARM** | stop, restart or clear the **loops** (§ 5.2). The LOOP page opens at the same time |

- **Short press**: the mode stays.
- **Button held**: temporary mode. On release, the previous mode comes back (and the previous page, for
  RECORD ARM). Example: stay in MUTE, hold DEVICE, play a ROLL, release: you are back in MUTE.

A held effect stops when you release **its** button, even if the mode has changed in the meantime.

### 3.2 Knobs without value jumps

One knob serves 7 pages, so its position does not always match the value shown. LiveDesk **never makes a
value jump**, and there is no dead zone: the setting moves as soon as the knob moves, and joins it along the
way. Both reach the end of their travel together; from there on they are aligned.

The faders follow the same rule after loading a patch or recalling a preset. To align a fader at once, push
it to one end.

**SHIFT + knob** (turn it one notch) returns the setting to its default value.

### 3.3 The LEDs

<p align="center"><img src="img/LiveDesk_en_leds.svg" alt="Meaning of the LED colours" width="760"></p>

Under the knobs, each row has its colour: red, amber, green. The LED is **dim** when the setting is at its
default value and **bright** once it has changed, so you spot at a glance what has been touched. It is off
if the knob does nothing on this page. On the LFO page, the colours group the columns instead: red and
green, one LFO out of two.

## 4. The signal path

<p align="center"><img src="img/LiveDesk_en_path.svg" alt="Signal path, from an input to the outputs" width="760"></p>

Four consequences that matter when playing:

- **The loop is recorded raw**, right after GAIN. Filter, EQ, volume, pan, sends and LFOs stay playable on a
  loop already made.
- **The input is recorded even if the channel is muted**: prepare a loop in silence, then open the channel.
- **The AUX sends are taken before the fader** (PRE). With the fader down, the channel keeps feeding your
  external effects: you can let only its reverb be heard. The menu moves each AUX **after** the fader (POST):
  it then follows volume and pan. MUTE cuts the sends in both cases.
- **The effects act on MAIN only.** During a ROLL or a FREEZE, the AUX outputs go on unchanged.

Every output has a **soft limiter**, transparent up to 7 V.

## 5. The loops

<p align="center"><img src="img/LiveDesk_en_loop.svg" alt="The states of a loop and the buttons that change them" width="760"></p>

### 5.1 Recording and layering

The bottom button does it all, in every mode:

| The loop is… | A press… |
|---|---|
| empty | starts recording |
| recording | sets the length and starts playback |
| playing | starts the overdub (adds a layer) |
| overdubbing | goes back to playback |
| stopped | restarts it from the beginning |

- **Clear**: hold the button for **1 s**. It blinks red, then the loop is gone.
- **Longest loop**: 120 s. At the limit, recording stops and playback starts.
- **Overdub** adds the input to the loop. **FDBK** (LOOP page) sets how much of the old sound remains: at
  100 %, layers add up; at 80 %, the old ones slowly move away; at 0 %, the new take replaces the old one. A
  soft saturation keeps piled-up layers under control.
- **The button goes dark for a moment** at each start of the loop (if it lasts at least 0.6 s): you see when
  it comes round.

### 5.2 Stopping and restarting (RECORD ARM mode)

In **RECORD ARM** mode, the top buttons stop and restart:

- **press**: the loop stops at once;
- **short press on a stopped loop**: it restarts from its beginning;
- **button held for 1 s**: it is cleared.

Hold RECORD ARM just for a stop: on release you are back in the previous mode and page.

### 5.3 Loops locked to the clock

The menu *Loops start and end on* chooses what the loops align to:

| Choice | Start, end and restart |
|---|---|
| **Auto** (default) | on the bar if CLOCK is patched, otherwise free |
| **Free** | at once, on the press |
| **Beat** | on the next beat |
| **Bar** | on the next bar (4 beats) |

- The button **blinks** while waiting. Another press cancels the request.
- **A slightly late press is made up for**: up to 150 ms after the beat, it counts as on time. The missing
  start is taken from a short memory of the input.
- **Stop**, **overdub** and **clear** are always immediate.
- If you stop a loop during its take, it keeps the whole bars (or beats) already played.
- At 1× speed, the loop **follows the clock** and does not drift, even after an hour. At another speed, it
  runs freely.
- There is **no time-stretching**: if you change the tempo markedly, a loop already made is cut short, or
  followed by silence until it restarts.

### 5.4 A seamless loop point (SEAM)

To loop a drone without a gap or a click, LiveDesk goes on recording for a short while after your press, then
crossfades this tail with the beginning. **SEAM** (CHAN page) sets the length of the crossfade, from 3 ms to
2 s.

- Rhythmic sound: keep SEAM short (about 20 ms, the default).
- Pad or drone: go up to 1 or 2 s.

The crossfade is computed **at the end of the take**: set SEAM before recording. It never exceeds half of the
loop.

## 6. The knob pages

**▲ ▼** go from page to page; **SHIFT + bottom button 1 to 7** goes straight to one. On pages 1 to 4 and 7,
one column = one channel, right above its fader.

| Page | Row 1 | Row 2 | Row 3 |
|---|---|---|---|
| **1 SEND** | AUX1 | AUX2 | AUX3 |
| **2 LOOP** | SPEED | FDBK | MIX |
| **3 EQ** | HIGH | MID | LOW |
| **4 CHAN** | GAIN | PAN | SEAM |
| **5 FX** | 1st setting of each effect | 2nd setting of each effect | FADE, MIX, –, –, AUX1, AUX2, AUX3, MAST |
| **6 LFO** | SPD, WAVE | DEST, DEP (1) | DEST, DEP (2) |
| **7 FILT** | CUT | RES | TYPE |

### 6.1 SEND: the AUX sends

<p align="center"><img src="img/LiveDesk_screen_send.png" alt="SEND page" width="480"></p>

The level sent by each channel to AUX1, AUX2 and AUX3, from OFF to +3 dB. The small mark under each bar shows
0 dB. The exact value of the last knob turned is written at the bottom of the screen.

**Close them all at once**: hold **MUTE** and press bottom button **1**, **2** or **3**: all the AUX1, AUX2 or AUX3
sends go to zero. While MUTE is held, an amber button means that at least one of these sends is open.

### 6.2 LOOP: speed, feedback, mix

<p align="center"><img src="img/LiveDesk_screen_loop.png" alt="LOOP page" width="480"></p>

| Knob | Action |
|---|---|
| **SPEED** (SPD on the screen) | Speed from −2× to +2×. Left of the centre, reverse playback; at the centre, STOP. Detents at 0 and 1× |
| **FDBK** | What remains of the loop on each pass while overdubbing (§ 5.1) |
| **MIX** | Left (IN), the input alone; centre (BOTH), input and loop at full level; right (LOOP), the loop alone |

Pitch changes with speed, as on tape: 0.5× = one octave down. **SHIFT + bottom button 8** brings every loop
back to 1×.

This page also shows the length of each loop in seconds.

### 6.3 EQ: three bands per channel

<p align="center"><img src="img/LiveDesk_screen_eq.png" alt="EQ page" width="480"></p>

| Knob | Band |
|---|---|
| **HIGH** | treble, above about 4 kHz |
| **MID** | mids, around 1 kHz |
| **LOW** | bass, below about 200 Hz |

From **−24 to +9 dB**, neutral at the centre. The EQ also acts on the AUX sends.

### 6.4 CHAN: gain, pan, crossfade

<p align="center"><img src="img/LiveDesk_screen_chan.png" alt="CHAN page" width="480"></p>

| Knob | Action |
|---|---|
| **GAIN** | Input level, up to +12 dB (0 dB at the centre). It is recorded with the loop |
| **PAN** | Pan; on the stereo channels, left / right balance |
| **SEAM** | Length of the loop crossfade, to set before recording (§ 5.4) |

### 6.5 FX: the effects and the output levels

<p align="center"><img src="img/LiveDesk_screen_fx.png" alt="FX page" width="480"></p>

The first two rows set the 8 effects: column 1 for the effect of button 1, and so on (details in § 7.2). Set an
effect while you hear it, or in advance.

The third row is common to all:

| Column | Setting |
|---|---|
| 1 **FADE** | How long the effects take to come in and go out, from 5 ms to 10 s |
| 2 **MIX** | Balance between the original mix and the processed mix (100 % by default) |
| 5, 6, 7 **AUX1, AUX2, AUX3** | Level of the AUX outputs |
| 8 **MAST** | Level of the MAIN output |

The four levels go up to +3 dB.

### 6.6 LFO: four modulations

<p align="center"><img src="img/LiveDesk_screen_lfo.png" alt="LFO page" width="480"></p>

Each LFO takes **two columns**: 1-2 for LFO 1, 3-4 for LFO 2, and so on.

| | Left column | Right column |
|---|---|---|
| Row 1 | **SPD**: speed | **WAVE**: shape |
| Row 2 | **DEST**: 1st destination | **DEP**: its depth |
| Row 3 | **DEST**: 2nd destination | **DEP**: its depth |

- **SPD**: in the left half, the speed follows the tempo, from one cycle in 16 bars to one cycle per
  sixteenth note. In the right half it is free, from 0.01 to 10 Hz.
- **WAVE**: **SIN** (sine), **TRI** (triangle), **RND** (one random value per cycle), **SRND** (smooth random,
  gliding from one value to the next).
- **DEST**: OFF, or one of these settings of any channel: VOL, PAN, LOW, MID, HIGH, AUX1, AUX2, AUX3, CUT. The
  new destination applies a short moment after the knob stops, so that the ones you pass over are not
  modulated.
- **DEP**: from −100 to +100 %, zero at the centre. At 100 %, the LFO covers half of the travel of the setting,
  each way. On VOL and the AUX sends it acts in proportion: a closed fader or send stays closed.

The LFOs are never restarted: they run continuously, for movements that do not repeat identically.

**Seeing what an LFO does**: each LFO has its colour (**1 cyan, 2 pink, 3 violet, 4 lime**). On the other pages, a
modulated setting takes this colour and its bar moves; an amber line marks the position of the knob. A
setting moved by several LFOs is white. For a volume, a coloured line moves along the fader.

### 6.7 FILT: one filter per channel

<p align="center"><img src="img/LiveDesk_screen_filt.png" alt="FILT page" width="480"></p>

| Knob | Action |
|---|---|
| **CUT** | Cutoff frequency, from 20 Hz to 20 kHz |
| **RES** | Resonance: emphasis at the cutoff, without self-oscillation |
| **TYPE** | **LP24** (24 dB/octave low-pass), **LP12** (12 dB low-pass), **HP12** (12 dB high-pass) |

The screen draws the curve of each filter. It moves when an LFO modulates CUT, and turns grey when the filter
is open (it then leaves the sound untouched) or the channel muted.

> In **HP12**, “open” means CUT fully **left**. If you go from LP24 to HP12 with CUT still on the right, the
> channel becomes almost silent: turn CUT to the left first.

The filter sits **after the loop**, so you can sweep a sound already recorded. The menu option *Filters before
the loops (recorded)* puts it before: its movement is then recorded in the loop.

## 7. Playing the effects

### 7.1 Hold, latch, quantize

In **DEVICE** mode, the 8 top buttons play the 8 effects, on the whole mix.

- **Hold**: the effect lasts as long as the button is down. You can hold several.
- **LATCH** (SHIFT + DEVICE): each button becomes a switch. The effects held at that moment stay on, hands
  free. Turning LATCH off releases them all.
- **QUANT** (SHIFT + RECORD ARM): **ROLL**, **TAPE** and **GATE** wait for the next sixteenth note to start.
  Release stays immediate.
- **FADE** (FX page): at 5 ms, the effects snap in and out. At several seconds, they settle in and leave
  slowly: ideal on drones. The filter, for example, then sweeps by itself.

LATCH and QUANT are shown in the header of the screen (LTCH, QNT), and on the DEVICE and RECORD ARM LEDs
while SHIFT is held.

### 7.2 The eight effects

The effects are chained in the order of the buttons, from 1 to 8.

| Button | Effect | Row 1 | Row 2 |
|---|---|---|---|
| **1** | **ROLL**: repeats the last fragment played | **LEN**: length, from 1/64 to 1 bar | **PTCH**: pitch added on each repeat, ±4 semitones |
| **2** | **TAPE**: slows, stops or reverses the sound, like a tape | **TIME**: length of the glide, from 50 ms to 10 s | **SPD**: target speed. Centre, stop; left, reverse; right, up to half speed |
| **3** | **GATE**: chops the sound in rhythm | **DIV**: length of a cycle, from 4 bars to 1/32 | **SHAP**: from a gentle wave to a hard cut |
| **4** | **DRIV**: saturation, at a roughly constant volume | **DRIV**: amount | **TONE**: softens the treble |
| **5** | **CRSH**: digital degradation | **RATE**: lowers the sample rate | **BITS**: lowers the resolution, from 16 to 2 bits |
| **6** | **FILT**: filter on the whole mix | **FREQ**: left, low-pass; right, high-pass; centre, neutral | **RESO**: resonance |
| **7** | **DLAY**: echo alternating between left and right | **TIME**: time between two echoes, from 1/32 to 1 bar | **FDBK**: number of repeats |
| **8** | **EQ**: bass and treble of the mix | **LOW**: ±15 dB | **HIGH**: ±15 dB |

- When DLAY is released, the echoes die away naturally. With FDBK at 100 % they never do: turn FDBK down to
  stop them.
- A ROLL or DLAY time longer than 4 s (1 bar below 60 BPM) is halved, to stay in rhythm.
- With its default settings, the EQ effect cuts the bass on the first press: handy for a transition.

### 7.3 FREEZE

**► held**: the mix freezes into a **continuous pad**, made from the last two seconds. FREEZE comes before the
eight effects, so you can filter, chop or saturate the pad. FADE also sets how it comes in and goes out.

FREEZE lets you hold a chord while you prepare what comes next: mute channels, change preset, restart loops,
then release.

### 7.4 A few ideas

| Idea | How |
|---|---|
| **Melted transition** | FADE around 4 s, hold **►**, recall another preset, release: the pad melts into the new mix |
| **Filter wave** | FADE around 5 s, **FILT** effect with FREQ on the left; hold, release: the wave makes itself |
| **Breathing drone** | a slow SRND LFO on the **CUT** of a channel, another one in SIN on its **PAN** |
| **Octave layer** | the same loop on two channels, the second at **SPEED** 0.5× |
| **Reverb only** | raise an AUX send, pull the fader down: only the external effect is heard |
| **Drum roll** | QUANT, **ROLL** at 1/8, then LEN towards 1/32 without letting go |

## 8. The presets

LiveDesk keeps **8 presets**. A preset holds the whole desk: the 24 knobs of every page, the faders, the mutes,
LATCH, QUANT, and three menu options (place of the AUX sends and of the filters, loop alignment).

| Gesture | Action |
|---|---|
| **▲ held + top button** | **Saves** preset 1 to 8. Empty slot: at once. Filled slot: hold the button for **1 s** to replace it |
| **▼ held + top button** | **Recalls** the preset |

<p align="center"><img src="img/LiveDesk_screen_save.png" alt="Screen for saving presets" width="380"> <img src="img/LiveDesk_screen_recall.png" alt="Screen for recalling presets" width="380"></p>

The gesture works right away. If you hold the arrow for more than 0.6 s, the screen and the LEDs show the
slots:

- with **▲**: bright red LED = filled, dim red = empty;
- with **▼**: green LED = filled, amber = last preset used, off = empty.

On the screen, the last preset used is amber in both cases.

When a preset is recalled:

- the **loops do not change**: they keep running with the new settings;
- solos and latched effects are turned off;
- the page and mode shown stay the same;
- knobs and faders catch up with their new value without a jump.

To **give up** replacing a preset, release ▲ before the second is over.

The module menu saves the 8 presets to a `.livedesk` file, to use them in another patch.

## 9. All the gestures

<p align="center"><img src="img/LiveDesk_en_gestures.svg" alt="The gestures with a held button" width="760"></p>

| Gesture | Action |
|---|---|
| **SHIFT** (◄) **+ bottom button 1 to 7** | Straight to a knob page |
| **SHIFT + bottom button 8** | All the loops at 1× |
| **SHIFT + knob** | Setting back to its default value |
| **SHIFT + DEVICE** | LATCH of the effects |
| **SHIFT + MUTE** / **SHIFT + SOLO** | Removes all mutes / all solos |
| **SHIFT + RECORD ARM** | QUANT of the effects |
| **SHIFT + ►** | TAP tempo |
| **MUTE held + bottom button 1, 2, 3** | All the AUX1, AUX2 or AUX3 sends to zero |
| **▲ held + top button** | Saves a preset |
| **▼ held + top button** | Recalls a preset |
| **Mode held + top button** | Temporary mode |
| **Loop button held for 1 s** | Clears the loop |

## 10. The screen

<p align="center"><img src="img/LiveDesk_en_screen_zones.svg" alt="The zones of the screen" width="760"></p>

- **Header**: the page, the mode of the top buttons (BTN:FX, BTN:MUTE…), then SHIFT, LTCH, QNT and FREEZE when
  they are on. The line just below is the level of MAIN.
- **The 8 channels**: their number, **M** or **S** (mute, solo), the state of the loop, its position, the meter
  and the fader.
- **The 24 knobs** of the page.
- **Footer**: the last setting touched and its value, a message, or the active effects. On the right, the last
  preset (P1 to P8) and the tempo, preceded by **CLK** if it comes from the CLOCK input. **NO MIDI**: nothing has
  been received from the controller yet.

| State shown | Loop |
|---|---|
| **REC** | recording; the bar shows how much of the longest possible loop is already used |
| **PLY** | playing; the bar moves forward (or backward, in reverse) |
| **DUB** | overdubbing |
| **STP** | stopped |
| nothing | empty |

A blinking state is waiting for its beat or bar.

**Meters**: green up to 5 V, amber above, red beyond 7 V. If the MAIN meter is often red, the limiter is
working: turn down **MAST** (FX page) or the faders.

## 11. Tempo and clock

One tempo serves the loops, the LFOs and the effects.

- **With CLOCK**: the module follows the clock. Set what one pulse is worth in the *CLOCK input* menu: 1/16,
  1/8, 1/4 or 24 PPQN. If the clock stops, the last tempo goes on; when it starts again, its first pulse is
  beat 1.
- **Without CLOCK**: tap the tempo with **SHIFT + ►**, at least twice, between 30 and 300 BPM.
- **RESET** makes this moment beat 1 of a bar, and brings the clocked loops back to their beginning.

If the loops start at the wrong place in the bar, RESET is missing: patch the one from your sequencer.

## 12. Module menu (right click)

| Option | Role |
|---|---|
| *Recall preset*, *Save to preset* | The 8 presets, with the mouse |
| *Save the 8 presets to a file…*, *Load 8 presets from a file…* | `.livedesk` file. Loading replaces the 8 presets |
| *Loops start and end on* | Loop alignment: *Auto*, *Free*, *Beat*, *Bar* (§ 5.3) |
| *Filters before the loops (recorded)* | Place of the filters (§ 6.7) |
| *CLOCK input* | What one pulse is worth (§ 11) |
| *AUX sends* | *AUX n after the fader (post)*, for each of the three (§ 4) |
| *Longest loop: n s* | Information: the longest a loop can be |
| *MIDI monitor on the screen* | Shows the messages received from the controller in place of the desk |
| *Resync controller (template and LEDs)* | Puts the controller back on the right template and resends all its LEDs |
| *Controller MIDI input*, *Controller MIDI output (LEDs)* | Choice of the controller, if it was not found by itself |

## 13. What is saved

| With the patch | Lost on closing |
|---|---|
| All the settings, faders and mutes | **The content of the loops** |
| The 8 presets | The solos |
| Page, mode, tempo, menu options | The effects in progress |

To keep a loop, record it with a recorder module before closing Rack.

## 14. Troubleshooting

| Problem | What to check |
|---|---|
| **NO MIDI** on the screen | Is the controller selected in *Controller MIDI input*? Is another program already using it? |
| The knobs work, but the LEDs stay off | *Controller MIDI output (LEDs)*, then *Resync controller* |
| A knob does nothing | *MIDI monitor on the screen*: a message in red is unknown to the module, the controller is not on the right template. Choose *Resync controller* |
| A channel is silent | An **M**, or an **S** on another channel? Fader closed? MIX on LOOP with an empty loop? HP12 filter with CUT on the right? |
| The loop does not start on the press | It is waiting for the bar: choose *Beat* or *Free* (§ 5.3) |
| The loop clicks or dips on each pass | Lengthen SEAM **before** recording (§ 5.4) |
| The echoes never stop | FDBK of the DLAY effect at 100 %: turn it down |

The MIDI monitor screen:

<p align="center"><img src="img/LiveDesk_screen_monitor.png" alt="MIDI monitor" width="380"></p>

## Appendix: 4ms MetaModule

LiveDesk works the same way on the MetaModule: same gestures, same pages, same screen. The screen captures in
this guide actually come from its simulator.

### Patching the module

LiveDesk is made for a MetaModule with its **audio expander**:

| MetaModule | LiveDesk |
|---|---|
| 6 audio inputs + 6 on the expander | the 12 inputs: channels 1 to 4 in stereo, 5 to 8 in mono |
| Gate In 1 | CLOCK |
| Gate In 2 | RESET |
| 8 audio outputs | MAIN L / R, AUX1, AUX2 and AUX3 L / R |
| Expander outputs | free |

These connections are made in the patch, as for any module: this is the recommended layout. Without the
expander, the module works with 6 inputs.

### Connecting the controller

The controller plugs **straight into the USB port** of the MetaModule, without a MIDI interface. It is not
selected automatically: in the module menu, set *Controller MIDI input* and *Controller MIDI output (LEDs)*
(*All ports* is fine for the input), then *Resync controller* if the LEDs stay off.

### Memory and loop length

Eight loops of 120 s take about 138 MB. If memory is short, because other modules in the patch use a lot of
it, the longest loop is **reduced automatically**: read it in the menu, *Longest loop*.

### Processor

A module runs on only one of the two cores of the MetaModule. Going by measurements made on a computer,
LiveDesk should need **about 30 % in normal use**, and a little over 50 % with everything running at once.
These are **estimates**, not yet measurements on the MetaModule. To lighten the load:

- leave the EQ bands you do not need at 0 dB: they are not computed;
- leave the filters you do not need open (CUT fully right in LP24 and LP12): same thing;
- avoid piling up many latched effects.

### Presets and files

- The presets are in the patch: after saving one from the controller, **save the patch too** on the
  MetaModule, otherwise it is lost when you switch off.
- `.livedesk` files open with the file browser of the MetaModule (SD card `sdc:/` by default, USB drive
  possible). They can be exchanged with VCV Rack: prepare your presets on the computer, play them on stage.
