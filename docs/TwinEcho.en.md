# TWIN ECHO — User Guide

**Module: Twin Echo** · 22 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo tape echo for rhythmic parts

<p align="center"><img src="img/TwinEcho_panel.png" alt="Twin Echo panel in VCV Rack" width="396"></p>

Twin Echo is a stereo echo with **two lines**, one left and one right, each with its own time. It is all about how they
relate: linked by a rhythmic ratio, free, separate, or bounced from one to the other as a ping-pong. **Three playback
heads** multiply the echoes, a **drive** and two **filters** change them at each repeat, and the screen shows where they
fall. **8 scenes** each keep their own settings, to recall by hand or from Tape 8.

It is inspired by the three-head tape echoes of the 1970s, such as the Roland RE-201 Space Echo, and by their stereo
software versions, such as Arturia's Delay Tape-201; the echo display owes a lot to Native Instruments' Replika XT. It is
an independent design, neither affiliated with nor endorsed by these brands.

## Contents

1. [First steps](#first-steps)
2. [Reading the screen](#reading-the-screen)
3. [The times](#the-times)
4. [The heads](#the-heads)
5. [Stereo: CROSS, WIDTH and OFFSET](#stereo-cross-width-and-offset)
6. [The loop: FEEDBACK, DRIVE and filters](#the-loop-feedback-drive-and-filters)
7. [The 8 scenes](#the-8-scenes)
8. [Recipes](#recipes)
9. [Inputs and outputs](#inputs-and-outputs)
10. [Menu and presets](#menu-and-presets)
11. [Troubleshooting](#troubleshooting)
12. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## First steps

1. Patch a short sequence (bass, chords, percussion) into **IN L**, and **IN R** if it is stereo. Patch **OUT L** and
   **OUT R** to the mixer.
2. Patch the clock of the patch, in **sixteenth notes**, into **CLOCK**. The echoes fall on dotted eighths.
3. Turn **CROSS** all the way up: the echoes alternate between left and right.
4. Turn **RATIO**: the right line changes its time relative to the left one, and the ping-pong starts to limp.
5. Switch on head **2**, then head **3**.
6. Press buttons **1 to 8**, under the screen: each one recalls another scene.

## Reading the screen

| Area | Content |
|---|---|
| **Top** | Actual time of each line (L in blue, R in orange), **LINK** and its ratio or `FREE`, tempo (`MS` without a clock) |
| **Light bar on the left** | The original sound |
| **Above the axis** | The left echoes |
| **Below** | The right echoes |
| **Bottom** | FEEDBACK (red from 100%), CROSS or `PING-PONG`, heads in use. While you turn a knob: its name and value. When you recall a scene: its number |

The **position** of a bar is the time of the echo, its **height** the level. The filters show on it, a little more at each
repeat: **HIGH CUT darkens** the whole bar, **LOW CUT empties its foot**, along the axis. Bars **light up** when an attack of the input sound reaches that echo; a held sound barely lights them.

<p align="center"><img src="img/TwinEcho_separate.png" alt="Screen: two independent echoes, 1/8D on the left and 1/8 on the right" width="480"></p>

*Two independent lines: dotted eighth on the left, eighth on the right, CROSS at 0%.*

With a clock, the vertical lines mark the beats, and the screen covers 1, 2 or 4 bars depending on the length of the echoes.

## The times

| Control | Role |
|---|---|
| **TIME L** | Time of the left line |
| **TIME R** | Time of the right line, **when LINK is off** |
| **LINK** | On: the right line follows the left one |
| **RATIO** | Right time = TIME L × ratio, **when LINK is on**: 1:2, 2:3, 3:4, 1:1, 4:3, 3:2, 2:1 |

The control that has no effect says so on the screen (`NO EFFECT`). It keeps its value, which comes back when you change
LINK.

**With a clock**, TIME L and TIME R choose a division, from shortest to longest:

1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8 · 1/4T · 1/8D · 1/4 · 1/2T · 1/4D · 1/2 · 1/2D · 1/1

**D** = dotted, **T** = triplet. A line lasts 4 seconds at most: at slow tempos, a division that is too long is halved, so
that it stays in rhythm. The screen shows the time actually played.

**Without a clock**, the times go from 20 ms to 2 s.

**RATIO keeps both lines in rhythm** when you turn TIME L. Starting from a straight division:

| RATIO | Right line |
|---|---|
| **3:2** | The same division, dotted |
| **2:3** | The same, as a triplet |
| **3:4** | The next division down, dotted (1/4 gives 1/8D) |

### Changing the time while playing

In the menu, *When a time changes*:

- **Tape** (default): the tape speeds up or slows down, and the pitch of the echoes glides for about half a second;
- **Clean**: straight to the new time, without a glide.

## The heads

Each line has three heads, at **1, 2 and 3 times** its time. Every combination is possible; the last head in use cannot be
switched off.

| Heads | Echoes with a time of 1/16 |
|---|---|
| **1** | On the sixteenth |
| **2** | On the eighth |
| **1 + 2** | On the sixteenth, then the eighth, and their repeats in between |
| **1 + 3** | On the sixteenth and the dotted eighth: more syncopated |
| **1 + 2 + 3** | A dense weave. Lower FEEDBACK if it gets blurred |

<p align="center"><img src="img/TwinEcho_heads.png" alt="Screen: three heads, 1/16D on the left and 1/16 on the right" width="480"></p>

*All three heads, LINK off, 1/16D on the left and 1/16 on the right, CROSS at 50%: two simple times make a dense rhythm.*

All the heads in use feed the loop. The level is compensated: adding one neither raises the volume nor makes the loop run
away sooner.

## Stereo: CROSS, WIDTH and OFFSET

**CROSS** feeds each line into the other.

| CROSS | Effect |
|---|---|
| **0%** | Two independent echoes, one per side |
| **50%** | Each echo is shared between the two lines: their two rhythms mix |
| **100%** | True ping-pong: the input goes to the left, in mono, and the echoes alternate |

With LINK at 1:1, the ping-pong is perfectly even. With two different times, it limps: first echo on the left after TIME L,
second on the right after TIME L + TIME R, and so on.

<p align="center"><img src="img/TwinEcho_pingpong.png" alt="Screen: even ping-pong" width="48%"> <img src="img/TwinEcho_limping.png" alt="Screen: limping ping-pong, 3:4 ratio" width="48%"></p>

*CROSS at 100%. Left, LINK 1:1: an even ping-pong. Right, LINK 3:4: it limps.*

**WIDTH** sets the width of the echoes: 0% is mono, 100% normal, 200% wider. If both lines play exactly the same thing
(mono source, same times, CROSS and OFFSET at 0), there is nothing to widen and WIDTH changes nothing.

**OFFSET** delays one side, by up to 30 ms: the left side when turned left, the right side when turned right. A few
milliseconds are enough to widen a mono source. The offset does not build up from one echo to the next.

## The loop: FEEDBACK, DRIVE and filters

The sound goes through these controls again at each repeat: their effect builds up.

| Control | Role |
|---|---|
| **FEEDBACK** | Number of repeats. Below 100%, the echoes always die away in the end. Above, they sustain themselves |
| **DRIVE** | Tape saturation. The volume is compensated: you set the colour, not the level |
| **LOW CUT** | Removes lows, from 20 Hz to 1 kHz. Around 200 Hz, the echoes leave room for the kick and the bass |
| **HIGH CUT** | Removes highs, from 500 Hz to 18 kHz. Fully right (`open`), the filter is out of the circuit |
| **FLUTTER** | Unsteadiness of the tape: the pitch of the echoes wavers. Subtle at the start of the travel, really worn at full (a little over a quarter tone). Mostly heard on held sounds |

<p align="center"><img src="img/TwinEcho_highcut.png" alt="Screen: low HIGH CUT, the bars get darker" width="48%"> <img src="img/TwinEcho_lowcut.png" alt="Screen: high LOW CUT, the foot of the bars empties" width="48%"></p>

*The same ping-pong, filtered. Left, HIGH CUT at 1.2 kHz: each echo is darker than the one before. Right, LOW CUT at 500 Hz: each echo is thinner.*

**MIX** balances the direct sound and the echoes. At 100%, only the echoes are left: this is the setting for a mixer send.

**Above 100% of FEEDBACK**, the level stays bounded: around 12 V without DRIVE, much lower with it. To stop, lower
FEEDBACK, or use *Clear the tape* in the menu.

**A clean echo**: DRIVE and FLUTTER at 0, LOW CUT at its minimum, HIGH CUT fully right. Each repeat is then a faithful copy
of the original sound, only quieter.

## The 8 scenes

A scene holds every setting of the sound: times, LINK, RATIO, heads, stereo and loop. **MIX is common to all eight**, so that
changing scenes does not upset your mix.

| Gesture | Effect |
|---|---|
| **Short press** on 1 to 8 | Recalls the scene, when the button is released |
| **Long press** | Copies the current settings into that scene, without leaving the one playing |

The green button is the scene playing. **Turning a knob is saved at once** in that scene, and the knobs move by themselves
when you change scenes. To keep a version before changing it, copy it to another scene first.

When the scene changes, **the current echoes carry on** with the new settings. If the times are different, they glide or
switch cleanly, depending on [the menu](#changing-the-time-while-playing).

### From Tape 8 or a voltage

**SCENE** input: **1 V = scene 1 … 8 V = scene 8**. Patch the **PATTERN** output of **Tape 8** into it, and its markers change
the echo too.

A new value acts at once. Between two changes, you can choose another scene by hand.

## Recipes

With a clock. Controls that are not mentioned stay at their default value.

| Use | Settings |
|---|---|
| **Dotted eighth** on a bass | The default settings |
| **Clean ping-pong** | TIME L 1/8, CROSS 100%, FEEDBACK 60%, and the clean echo above |
| **Limping ping-pong** | TIME L 1/4, RATIO 3:4, CROSS 100%, FEEDBACK 60% |
| **Woven percussion** | LINK off, TIME L 1/16D, TIME R 1/16, heads 1 + 2 + 3, CROSS 50%, LOW CUT 150 Hz |
| **Dub** | FEEDBACK 80%, DRIVE 60%, LOW CUT 250 Hz, HIGH CUT 2 kHz. Raise FEEDBACK by hand on one note |
| **Widening a mono sound** | TIME L 1/32, FEEDBACK 15%, OFFSET 14 ms, WIDTH 160% |

**To modulate**: a gate into **FEEDBACK** to lengthen the echoes on some steps only; a slow LFO into **CROSS** to move from
two separate echoes to the ping-pong; an envelope into **HIGH CUT**.

## Inputs and outputs

| Inputs | |
|---|---|
| **IN L**, **IN R** | Audio. Without IN R, the left input feeds both sides |
| **CLOCK** | Clock. If it stops, the last tempo is kept |
| **SCENE** | 1 V = scene 1 … 8 V = scene 8. Acts when the value changes |
| **TIME** | Moves both times, by divisions with a clock |
| **FDBK**, **CROSS**, **HI CUT**, **MIX** | Added to the knob |

For TIME, FDBK, CROSS, HI CUT and MIX, −5 to +5 V covers the whole travel of a knob, and 1 V is a tenth of it.

| Outputs | |
|---|---|
| **OUT L**, **OUT R** | Direct sound and echoes, according to MIX |

When bypassed, the inputs go straight to the outputs.

## Menu and presets

- *CLOCK input: one pulse is*: sixteenth note (default), eighth note, quarter note, 24 PPQN.
- *When a time changes*: Tape or Clean.
- *Clear the tape*: erases all the current echoes.
- **Factory presets**: 14, made to play with a clock. A preset is loaded into the **scene playing**, and leaves the
  other seven alone. They change neither MIX nor the menu: you can try them as an insert or
  on a send. *Edge of Feedback* sustains itself: lower FEEDBACK to stop it.
- **Initialize** brings back the 8 original scenes.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Echoes two to four times too slow or too fast | The clock does not send sixteenth notes: set *CLOCK input* in the menu |
| TIME R does nothing | LINK is on: RATIO is the active control |
| RATIO does nothing | LINK is off |
| WIDTH does nothing | Both sides are identical: raise CROSS, or move OFFSET |
| The pitch glides when the time changes | This is the Tape mode: choose Clean in the menu |
| The echoes never stop | FEEDBACK is at 100% or more, CV included |
| A stereo input becomes mono on the left | CROSS is all the way up: that is how the ping-pong works |
| A setting has changed in a scene | Turning a knob is saved there at once: copy the scene elsewhere before experimenting |
| The direct sound is heard twice | Twin Echo is on a mixer send: set MIX to 100% |

## Appendix: 4ms MetaModule

Twin Echo is also available for the 4ms MetaModule, with the same sound, the same controls and the same presets.

<p align="center"><img src="img/TwinEcho_mm_play.png" alt="Twin Echo screen on the MetaModule" width="480"></p>

Capture from the MetaModule simulator. To show the screen alone, enlarged: in the list of elements of the module,
**Displays > Display 0**.

- **Suggested knobs**: the module has 12 knobs, as many as the MetaModule; everything fits in one knobset. To map only a
  few: TIME L, RATIO, CROSS, FEEDBACK, HIGH CUT and MIX.
- **Suggested buttons** (MIDI controller or mapped buttons): the 8 scenes, LINK and the three heads.
- Changing scenes moves the knobs **of the module**. A MetaModule knob mapped to one of them stays physically where it was:
  it takes over at its first move.
- **Memory**: the two tapes take about 4.6 MB at 48 kHz, and twice that at 96 kHz.
