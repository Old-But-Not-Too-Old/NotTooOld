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
- **8 independent loops**, up to 180 s: overdub, speed from −2× to +2×, crossfaded loop point;
- loops **locked to the clock**, which make up for a slightly late press;
- 3 stereo **AUX** sends, before or after the fader;
- 8 effects to hold or latch: ROLL, TAPE, GATE, DRIVE, CRUSH, FILTER, DELAY, EQ, plus **FREEZE**;
- 4 **LFOs** with two destinations each, whose action you see on the screen;
- a **MAST** page to fit the four outputs to the room: filters, limiter, bass in mono, and a **DUCK**;
- 8 **presets** that recall the whole desk in one gesture, and 8 more for each knob page.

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
| **24 knobs** | The page shown: 8 pages (§ 6) |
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
| **RECORD ARM** | stop, restart or clear the **loops** (§ 5.2) |

- **Short press**: the mode stays. The knob page does not change.
- **Double click**: the mode stays and its page opens. Another double click opens the second page, then goes back to the
  first.
- **Button held**: temporary mode. On release, the previous mode comes back (and the previous page, for
  RECORD ARM). Example: stay in MUTE, hold DEVICE, play a ROLL, release: you are back in MUTE.

| Double click on… | 1st page | 2nd page |
|---|---|---|
| **DEVICE** | FX | LFO |
| **MUTE** | SEND | CHAN |
| **SOLO** | FILT | EQ |
| **RECORD ARM** | LOOP | – |

**RECORD ARM held** shows the LOOP page during the gesture.

A held effect stops when you release **its** button, even if the mode has changed in the meantime.

### 3.2 Knobs without value jumps

One knob serves 8 pages, so its position does not always match the value shown. LiveDesk **never makes a
value jump**, and there is no dead zone: the setting moves as soon as the knob moves, and joins it along the
way. Both reach the end of their travel together; from there on they are aligned.

The faders follow the same rule after loading a patch or recalling a preset. To align a fader at once, push
it to one end.

**One exception: SPEED** (LOOP page). This knob acts only once it has reached the current value: a loop put back to 1×
stays there until the knob gets to 1×. Meanwhile a white line shows its position under the value, and the bottom of
the screen writes it (KNOB).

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
- **The effects act on MAIN only**, and only on the chosen channels (all of them at first, § 7.4). During a ROLL or a FREEZE, the AUX outputs go on unchanged.

Every output then goes through the **MAST** page (§ 6.8): level, filters and **limiter**, set to 7 V at first. The limiter
delays the four outputs by 1.3 ms, all of them alike.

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
- **Longest loop**: 180 s. At the limit, recording stops and playback starts.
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

**Every loop at 1×**: hold RECORD ARM and press bottom button **8**. While RECORD ARM is held, this button is amber
if at least one loop is not at 1×. Bottom buttons 1 to 7 are still those of the loops.

### 5.3 Loops locked to the clock

The menu *Loops start and end on* chooses what the loops align to:

| Choice | Start, end and restart |
|---|---|
| **Auto** (default) | on the bar if CLOCK is patched, otherwise free |
| **Free** | at once, on the press |
| **Beat** | on the next beat |
| **Bar** | on the next bar (4 beats) |

- The button **blinks** while waiting. Another press cancels the request.
- **Four squares at the top of the screen** show the beats of the bar; the first one is yellow. They appear only if the
  loops align to the clock.
- When a loop waits for the bar, its cell shows **the number of beats left** (4, 3, 2, 1), on the SEND, LOOP, EQ and
  CHAN pages.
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

**▲ ▼** go from page to page; **SHIFT + bottom button 1 to 8** goes straight to one (page 8 opens only
this way). On pages 1 to 4 and 7,
one column = one channel, right above its fader.

| Page | Row 1 | Row 2 | Row 3 |
|---|---|---|---|
| **1 SEND** | AUX1 | AUX2 | AUX3 |
| **2 LOOP** | SPEED | FDBK | MIX |
| **3 EQ** | HIGH | MID | LOW |
| **4 CHAN** | GAIN | PAN | SEAM |
| **5 FX** | 1st setting of each effect | 2nd setting of each effect | FADE, MIX |
| **6 LFO** | SPD, WAVE | DEST, DEP (1) | DEST, DEP (2) |
| **7 FILT** | CUT | RES | TYPE |
| **8 MAST** | LIM, DUCK, SRC, LFO, LCUT × 4 | MONO, –, DPTH, –, HCUT × 4 | TILT, –, REL, –, levels AUX1 to 3 and MAIN |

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

Pitch changes with speed, as on tape: 0.5× = one octave down. **RECORD ARM held + bottom button 8**
brings every loop back to 1×.

This page also shows the length of each loop in seconds.

### 6.3 EQ: three bands per channel

<p align="center"><img src="img/LiveDesk_screen_eq.png" alt="EQ page" width="480"></p>

| Knob | Band |
|---|---|
| **HIGH** | treble, above about 4 kHz |
| **MID** | mids, around 1 kHz |
| **LOW** | bass, below about 200 Hz |

From **−24 to +9 dB**, neutral at the centre. Each bar starts from the centre: to the left, the band is cut; to the
right, it is boosted. The exact value of the last knob turned is written at the bottom of the screen. The EQ also
acts on the AUX sends.

### 6.4 CHAN: gain, pan, crossfade

<p align="center"><img src="img/LiveDesk_screen_chan.png" alt="CHAN page" width="480"></p>

| Knob | Action |
|---|---|
| **GAIN** | Input level, up to +12 dB (0 dB at the centre). It is recorded with the loop |
| **PAN** | Pan; on the stereo channels, left / right balance. The bar starts from the centre, towards the chosen side |
| **SEAM** | Length of the loop crossfade, to set before recording (§ 5.4) |

### 6.5 FX: the effects

<p align="center"><img src="img/LiveDesk_screen_fx.png" alt="FX page" width="480"></p>

The first two rows set the 8 effects: column 1 for the effect of button 1, and so on (details in § 7.2). Set an
effect while you hear it, or in advance.

The third row is common to all:

| Column | Setting |
|---|---|
| 1 **FADE** | How long the effects take to come in and go out, from 5 ms to 10 s |
| 2 **MIX** | Balance between the original mix and the processed mix (100 % by default) |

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

### 6.8 MAST: the four outputs

<p align="center"><img src="img/LiveDesk_screen_mast.png" alt="MAST page" width="480"></p>

This page prepares the module for the room and the PA. Set it before playing; that is why **▲ ▼ skip it**: only
**SHIFT + bottom button 8** opens it.

**The outputs**, one per column: 5 = AUX1, 6 = AUX2, 7 = AUX3, 8 = MAIN.

| Knob | Action |
|---|---|
| **LCUT** (low cut) | Removes what is below the chosen frequency, from 20 Hz to 1 kHz. Fully left: OFF. Slope of 24 dB/octave on MAIN, 12 on the AUX outputs |
| **HCUT** (high cut) | Removes what is above it, from 500 Hz to 20 kHz (12 dB/octave). Fully right: OFF |
| **AUX1, AUX2, AUX3, MAIN** | Level of the output, up to +3 dB |

**For the whole**:

| Knob | Action |
|---|---|
| **LIM** | Ceiling of the limiter on the four outputs, from 1 to 7 V. Above it, the volume goes down by itself, without distortion |
| **MONO** | Puts the bass of MAIN in mono below the chosen frequency, from 40 to 200 Hz. Left: OFF |
| **TILT** | Tone of MAIN: darker to the left, brighter to the right (±6 dB) |
| **LFO** | Sets the amount of the four LFOs at once, from 0 to 100 % |

**DUCK**: one channel lowers the volume of all the others, for example a kick under pads.

| Knob | Action |
|---|---|
| **DUCK** | ON or OFF. When OFF, nothing is computed |
| **SRC** | The channel in command, 1 to 8 |
| **DPTH** | Amount: at 100 %, the other channels disappear |
| **REL** | Time to come back, from 30 ms to 2 s |

The source works even with its **fader closed** (only the dip is heard), but not when it is muted. The AUX sends of the
other channels are lowered too.

At the top of the screen: the dB taken off by the limiter, the action of DUCK, and the level of each output with the
ceiling (light line). A limited output turns red, and the red bar on its right shows by how much.

A few starting points:

| Goal | Setting |
|---|---|
| Protect large speakers from sub-bass | **LCUT** of MAIN around 30 Hz |
| Solid bass on a large PA | **MONO** around 120 Hz |
| A clear reverb, without muddy bass | **LCUT** of its AUX around 200 Hz, **HCUT** around 7 kHz |
| Protection against a volume mistake | **LIM** around 5 V |

> The limiter works on each output, **before** your external mixer: it protects neither from the sum of the four outputs
> nor from an external effect that runs away. Keep a limiter at the end of the chain, on the PA.

## 7. Playing the effects

### 7.1 Hold, latch, quantize

In **DEVICE** mode, the 8 top buttons play the 8 effects, on every channel or on those you choose (§ 7.4).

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

**► held**: the mix freezes into a **continuous pad**, made from the last two seconds. It lasts
as long as you hold the button, without a regular repetition. FREEZE comes before the
eight effects, so you can filter, chop or saturate the pad. FADE also sets how it comes in and goes out.

FREEZE lets you hold a chord while you prepare what comes next: mute channels, change preset, restart loops,
then release.

### 7.4 Choosing the channels that go through the effects

**SHIFT + top button 1 to 8** puts the channel into the effects or takes it out, whatever the mode. A channel out of
the effects joins the mix right after them: it stays intact while an effect or a FREEZE transforms the others.

<p align="center"><img src="img/LiveDesk_screen_tracks.png" alt="Channels sent to the effects, SHIFT held" width="480"></p>

- While **SHIFT** is held, the top LEDs show the choice: green = in the effects, off = out of them. The screen shows it
  too, in green, after a short moment.
- The **FX** page always shows it, under the 8 effects.
- The choice applies to the 8 effects and FREEZE together. It is saved in the presets of the desk.

### 7.5 A few ideas

| Idea | How |
|---|---|
| **Melted transition** | FADE around 4 s, hold **►**, recall another preset, release: the pad melts into the new mix |
| **Filter wave** | FADE around 5 s, **FILT** effect with FREQ on the left; hold, release: the wave makes itself |
| **Breathing drone** | a slow SRND LFO on the **CUT** of a channel, another one in SIN on its **PAN** |
| **Octave layer** | the same loop on two channels, the second at **SPEED** 0.5× |
| **Reverb only** | raise an AUX send, pull the fader down: only the external effect is heard |
| **Untouched kick** | take the kick channel out of the effects, then hold **►** or **FILT**: the pads change, the kick goes on |
| **Drum roll** | QUANT, **ROLL** at 1/8, then LEN towards 1/32 without letting go |

## 8. The presets

LiveDesk has two kinds of presets: those of the **whole desk** and those of **one page**.

### 8.1 The presets of the desk

LiveDesk keeps **8 presets** of the desk. A preset holds the whole desk: the 24 knobs of every page, the faders, the mutes,
the channels sent to the effects, LATCH, QUANT, and three menu options (place of the AUX sends and of the filters, loop alignment).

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

### 8.2 The page presets

Each knob page also has **8 presets of its own**: for example 8 EQ settings or 8 sets of LFOs, to recall without
touching the rest. The gesture is the same, with the **bottom** buttons:

| Gesture | Action |
|---|---|
| **▲ held + bottom button** | **Saves** the 24 knobs of the page shown. Filled slot: hold the button for **1 s** |
| **▼ held + bottom button** | **Recalls** this preset, on this page only |

- The screen shows two rows of slots: **ALL** for the desk (top buttons), and the name of the page for its presets
  (bottom buttons). The bottom LEDs use the same colours as the top ones.
- The last page preset used is written at the top of the screen, after the name of the page: “3 EQ P2”.
- Faders, mutes and solos do not change.
- **MAST page**: its presets are your settings **for each room**. The presets of the desk leave them alone: no jump of
  volume in the middle of a set. **DUCK** and the **LFO** amount, on the other hand, follow the music: they are in the
  presets of the desk, not in those of this page.
- Recalling a preset of the desk does not erase the page presets.

### 8.3 In a file

The module menu saves all the presets, desk and pages, to a `.livedesk` file, to use them in another patch.

## 9. All the gestures

<p align="center"><img src="img/LiveDesk_en_gestures.svg" alt="The gestures with a held button" width="760"></p>

| Gesture | Action |
|---|---|
| **SHIFT** (◄) **+ bottom button 1 to 8** | Straight to a knob page |
| **RECORD ARM held + bottom button 8** | All the loops at 1× |
| **SHIFT + knob** | Setting back to its default value |
| **SHIFT + DEVICE** | LATCH of the effects |
| **SHIFT + MUTE** / **SHIFT + SOLO** | Removes all mutes / all solos |
| **SHIFT + RECORD ARM** | QUANT of the effects |
| **SHIFT + ►** | TAP tempo |
| **MUTE held + bottom button 1, 2, 3** | All the AUX1, AUX2 or AUX3 sends to zero |
| **SHIFT + top button** | Channel in or out of the effects |
| **▲ held + top button** | Saves a preset of the desk |
| **▼ held + top button** | Recalls a preset of the desk |
| **▲ held + bottom button** | Saves a preset of the page |
| **▼ held + bottom button** | Recalls a preset of the page |
| **Mode held + top button** | Temporary mode |
| **Double click on a mode button** | Opens the page of this mode, then the second one (§ 3.1) |
| **Loop button held for 1 s** | Clears the loop |

## 10. The screen

<p align="center"><img src="img/LiveDesk_en_screen_zones.svg" alt="The zones of the screen" width="760"></p>

- **Header**: the page (and its last preset), the mode of the top buttons (BTN:FX, BTN:MUTE…), the beats of
  the bar (§ 5.3), then SHIFT, LTCH, QNT and FREEZE when
  they are on. The line just below is the level of MAIN.
- **The 8 channels**: their number, **M** or **S** (mute, solo), the state of the loop, its position, the meter
  and the fader.
- **The 24 knobs** of the page.
- **Footer**: the last setting touched and its value, a message, or the active effects. On the right, the last
  preset (P1 to P8) and the tempo, preceded by **CLK** if it comes from the CLOCK input. **NO MIDI**: nothing has
  been received from the controller yet.

| Symbol | Loop |
|---|---|
| **Red disc** | recording; the bar shows how much of the longest possible loop is already used |
| **Green triangle** | playing; the bar moves forward (or backward, in reverse) |
| **Yellow disc** | overdubbing |
| **Grey square** | stopped |
| nothing | empty |

A blinking symbol is waiting for its beat or bar. On the LOOP page, the length in seconds takes its place, in the
same colour.

**Meters**: green up to 5 V, amber above, red beyond 7 V. The MAIN meter also turns red when its limiter
works: if this happens often, turn down the faders or the **MAIN** level (MAST page).

## 11. Tempo and clock

One tempo serves the loops, the LFOs and the effects.

- **With CLOCK**: the module follows the clock. Set what one pulse is worth in the *CLOCK input* menu: 1/16,
  1/8, 1/4 or 24 PPQN. **1/16** follows tempo changes fastest; if your clock has swing, prefer **1/4**. Check that the tempo shown is
  that of your clock. If the clock stops, the last tempo goes on; when it starts again, its first pulse is
  beat 1.
- **Without CLOCK**: tap the tempo with **SHIFT + ►**, at least twice, between 30 and 300 BPM.
- **A bar** always has 4 beats.
- **RESET** makes this moment beat 1 of a bar, and brings the clocked loops back to their beginning.

If the loops start at the wrong place in the bar, RESET is missing: patch the one from your sequencer.

## 12. Module menu (right click)

| Option | Role |
|---|---|
| *Recall preset*, *Save to preset* | The 8 presets of the desk, with the mouse |
| *Recall preset of page X*, *Save to preset of page X* | The 8 presets of the page shown |
| *Channels in the effects* | Channels that go through the effects (§ 7.4) |
| *Save all the presets to a file…*, *Load presets from a file…* | `.livedesk` file. Loading replaces all the presets. An older file, without page presets, leaves those in place |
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
| The presets of the desk and of the pages | The solos |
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

Eight loops of 180 s take about 210 MB, more than 80 % of the memory of the MetaModule with LiveDesk alone. If memory is short, because other modules in the patch use a lot of
it, the longest loop is **reduced automatically**: read it in the menu, *Longest loop*.

### Processor

A module runs on only one of the two cores of the MetaModule. Measured on the MetaModule, LiveDesk
alone in the patch needs **65 % at most**, with the 8 loops, all the filters and all the LFOs running. This
measurement was made before the MAST page, which adds a little. To lighten the load:

- leave the EQ bands you do not need at 0 dB: they are not computed;
- leave the filters you do not need open (CUT fully right in LP24 and LP12): same thing;
- on the MAST page, leave OFF what you do not use (LCUT, HCUT, MONO, DUCK): nothing is computed;
- avoid piling up many latched effects.

### Presets and files

- The presets are in the patch: after saving one from the controller, **save the patch too** on the
  MetaModule, otherwise it is lost when you switch off.
- `.livedesk` files open with the file browser of the MetaModule (SD card `sdc:/` by default, USB drive
  possible). They can be exchanged with VCV Rack: prepare your presets on the computer, play them on stage.
