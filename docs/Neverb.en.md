# NEVERB — User Guide

**Module: Neverb** · 22 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · classic stereo reverb with eight scenes

<p align="center"><img src="img/Neverb_panel.png" alt="Neverb panel in VCV Rack" width="396"></p>

Neverb is a **simple, musical** stereo reverb for every use: percussion, sequences, pads and drones. One continuous space,
from a small room to an endless hall. An **input filter** chooses the range of frequencies that reverberates, **FREEZE**
holds the tail for as long as you like, and the screen shows how the sound dies away, lows and highs. **8 scenes** each keep
their own settings, to recall by hand or from Tape 8.

## Contents

1. [First steps](#first-steps)
2. [Reading the screen](#reading-the-screen)
3. [INPUT: what reverberates](#input-what-reverberates)
4. [SPACE: the space](#space-the-space)
5. [TONE and MOTION: colour and movement](#tone-and-motion-colour-and-movement)
6. [OUT: the balance](#out-the-balance)
7. [FREEZE](#freeze)
8. [The 8 scenes](#the-8-scenes)
9. [Recipes](#recipes)
10. [Inputs and outputs](#inputs-and-outputs)
11. [Menu and presets](#menu-and-presets)
12. [Troubleshooting](#troubleshooting)
13. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## First steps

1. Patch a source into **IN L**, and **IN R** if it is stereo. Patch **OUT L** and **OUT R** to the mixer.
2. Turn **DECAY**: the tail gets longer, to the ear and on the screen.
3. Raise **LOW CUT** to about 300 Hz: the lows no longer reverberate, while the direct sound keeps its own.
4. Press buttons **1 to 8**, under the screen: each one recalls another scene, from a small room to a cathedral.
5. Play a chord, then press **FREEZE**: the reverb stays suspended, and you can play over it.

## Reading the screen

**Time** goes from left to right, **frequency** from bottom to top.

| Element | Meaning |
|---|---|
| **White bar on the left** | The direct sound (almost dark when MIX is at 100%) |
| **Light vertical lines** | The early reflections |
| **Coloured strips** | The tail: from the lows in orange to the highs in blue. Each strip **gets thinner** as it dies away |
| **Top** | Scene, DECAY (or `FREEZE`), and the time span shown or, with a clock, the tempo |
| **Bottom** | Range of the input filter, PRE-DELAY, SIZE. While you turn a knob: its name and value. When you recall a scene: its number |

The start is **enlarged**, so that PRE-DELAY and the reflections stay readable even with a long tail. The dark vertical
lines mark 10, 30, 100 and 300 ms, then 1, 3, 10 and 30 s.

An **attack** runs along the tail from left to right; a held sound lights it over its whole length.

## INPUT: what reverberates

| Control | Role |
|---|---|
| **LOW CUT** | Removes lows from the sound sent to the reverb, from 20 Hz to 2 kHz |
| **HIGH CUT** | Removes highs from the sound sent to the reverb, from 300 Hz to 18 kHz. Fully right (`open`), the filter is out of the circuit |

These filters (12 dB per octave) act on **the reverb only**: the direct sound is left untouched. This is the first thing to
set when a mix gets muddy: a LOW CUT between 150 and 300 Hz makes room for the kick and the bass.

<p align="center"><img src="img/Neverb_lowcut.png" alt="Screen: high LOW CUT, the lower strips disappear" width="48%"> <img src="img/Neverb_highcut.png" alt="Screen: low HIGH CUT, the upper strips disappear" width="48%"></p>

*The same hall. Left, LOW CUT around 800 Hz: the low strips are gone. Right, HIGH CUT at 1.5 kHz: the highs fade out.*

## SPACE: the space

| Control | Role |
|---|---|
| **PRE-DELAY** | Silence between the direct sound and the reverb, from 0 to 500 ms. A few tens of milliseconds detach the sound from its reverb |
| **SIZE** | Size of the place, from a small room to a cathedral |
| **DECAY** | Length of the tail in the mids, from 0.2 to 20 s |
| **DIFFUSION** | Low: separate, grainy echoes. High: a tail that is smooth from the start |

**SIZE and DECAY are independent**: changing the size does not change the length. A small room with a long tail sounds dense
and coloured, a large place with a short tail stays airy. There is one limit: below about one second, a short DECAY also
shrinks the place, otherwise there would be nothing left to hear.

<p align="center"><img src="img/Neverb_diffusion.png" alt="Screen: DIFFUSION at zero, the start of the tail is cut up" width="480"></p>

*DIFFUSION at 0 and SIZE at 100%: the start of the tail is cut into separate echoes.*

### PRE-DELAY in rhythm

**With a clock** in **CLOCK**, PRE-DELAY chooses a division:

0 · 1/64 · 1/32T · 1/32 · 1/16T · 1/16 · 1/8T · 1/16D · 1/8

**D** = dotted, **T** = triplet. At slow tempos, a division longer than 500 ms is halved, so that it stays in rhythm. At a
sixteenth note (`1/16`), the reverb answers between the notes instead of covering them.

<p align="center"><img src="img/Neverb_clock.png" alt="Screen: clock patched, PRE-DELAY at a sixteenth note" width="480"></p>

*A clock at 138 BPM, PRE-DELAY at 1/16: the reverb starts one sixteenth note after the sound.*

## TONE and MOTION: colour and movement

| Control | Role |
|---|---|
| **DAMP** | The highs die away sooner, up to ten times. 0: a bright, tiled place. High: curtains and wood |
| **BASS** | Length of the lows against DECAY, from × 0.5 to × 2. Centre: the same |
| **MOD** | Slow wavering of the tail. A little: more life. A lot: a chorus, for pads |

<p align="center"><img src="img/Neverb_damp.png" alt="Screen: DAMP and BASS at full, the lows last far longer than the highs" width="480"></p>

*DAMP and BASS at full: the highs die at once, the lows last twice as long as the mids.*

**DAMP or HIGH CUT?** HIGH CUT removes the highs from the start. DAMP lets them in, then fades them little by little: the
attack of the reverb stays clear.

## OUT: the balance

| Control | Role |
|---|---|
| **EARLY / LATE** | Left, the early reflections only: they place the sound in a room without making it longer. Right, the tail only |
| **WIDTH** | Width of the reverb alone: 0% is mono, 100% normal, 200% wider |
| **MIX** | Direct sound and reverb. At 100%, only the reverb is left: this is the setting for a mixer send |

The level is compensated according to DECAY: a long tail does not overflow.

## FREEZE

The **FREEZE** button, or a gate into the **FREEZE** input, holds the tail **without losing any level**, for as long as you
like. It keeps evolving gently, without an obvious loop.

<p align="center"><img src="img/Neverb_freeze.png" alt="Screen in FREEZE: the strips no longer get thinner" width="480"></p>

*In FREEZE, the strips no longer get thinner and turn icy blue.*

- **You can play over it**: the direct sound and the early reflections still go through, but the frozen tail takes nothing
  more in. With EARLY / LATE fully right there are no early reflections: only the direct sound goes through.
- **Still active**: EARLY / LATE, WIDTH and MIX, and also LOW CUT, HIGH CUT and PRE-DELAY for the reflections of the new
  sound.
- **Waiting for the release**: SIZE, DECAY, DAMP, BASS and MOD, even when you change scenes.
- FREEZE is not part of the scenes. If nothing was sounding when you froze, there is nothing to hold: the strips stay dark.

## The 8 scenes

A scene holds every setting except **MIX**, common to all eight so that changing scenes does not upset your mix, and FREEZE.

| Gesture | Effect |
|---|---|
| **Short press** on 1 to 8 | Recalls the scene, when the button is released |
| **Long press** | Copies the current settings into that scene, without leaving the one playing |

The green button is the scene playing. **Turning a knob is saved at once** in that scene, and the knobs move by themselves
when you change scenes. To keep a version before changing it, copy it to another scene first.

When the scene changes, **the current tail carries on** and takes the settings of the new scene.

A new module contains:

| Scene | DECAY | Character |
|---|---|---|
| **1 · Hall** | 3 s | Large hall, for everything |
| **2 · Small Room** | 0.5 s | Small room: presence, hardly any tail |
| **3 · Drum Room** | 0.9 s | Lively room for percussion |
| **4 · Chamber** | 1.6 s | Warm chamber |
| **5 · Plate** | 2.2 s | Dense and bright, hardly any early reflections |
| **6 · Cathedral** | 7 s | Huge, with long lows |
| **7 · Dark Drone** | 14 s | Dark and moving, for held sounds |
| **8 · Air** | 4 s | Only the highs reverberate |

### From Tape 8 or a voltage

**SCENE** input: **1 V = scene 1 … 8 V = scene 8**. Patch the **PATTERN** output of **Tape 8** into it, and its markers change
the reverb too.

A new value acts at once. Between two changes, you can choose another scene by hand.

## Recipes

| Use | Settings |
|---|---|
| **Percussion in a room** | Scene 3, EARLY / LATE around 40 / 60, MIX 20% |
| **A reverb that leaves the bass alone** | LOW CUT 250 to 400 Hz, BASS below the centre |
| **Off-beat reverb** | Clock into CLOCK, PRE-DELAY 1/16, DECAY around 1 s, EARLY / LATE to the right |
| **A pad from one chord** | DECAY 6 s, MOD 60%, WIDTH 150%, then FREEZE and change chords over it |
| **A halo above a drone** | Scene 8: the lows stay clear, the highs float |
| **Low mist** | HIGH CUT 450 Hz, BASS × 1.5, DECAY 8 s |

**To modulate**: a gate into **FREEZE** to hold the end of a phrase; a slow LFO into **HI CUT** to open and close the reverb;
a sequence into **DECAY** to lengthen some hits only.

## Inputs and outputs

| Inputs | |
|---|---|
| **IN L**, **IN R** | Audio. Without IN R, the left input feeds both sides |
| **CLOCK** | Clock, for PRE-DELAY. If it stops, the last tempo is kept |
| **SCENE** | 1 V = scene 1 … 8 V = scene 8. Acts when the value changes |
| **FREEZE** | Gate: the tail is held while it is high. Adds to the button |
| **LO CUT**, **HI CUT**, **SIZE**, **DECAY**, **MIX** | Added to the knob: −5 to +5 V covers its whole travel, and 1 V is a tenth of it |

| Outputs | |
|---|---|
| **OUT L**, **OUT R** | Direct sound and reverb, according to MIX |

When bypassed, the inputs go straight to the outputs.

## Menu and presets

- *CLOCK input: one pulse is*: sixteenth note (default), eighth note, quarter note, 24 PPQN.
- *Clear the reverb*: erases the current tail, even when frozen.
- **Factory presets**: 16, the eight original scenes and eight other sounds. A preset is loaded into the **scene playing**,
  and leaves the other seven alone. They change neither MIX, nor FREEZE, nor the menu: you can try them as an insert or on a
  send. *Sixteenth Behind* is made for a clock: its reverb comes one sixteenth note after the sound.
- **Initialize** brings back the 8 original scenes.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| No reverb at all | MIX is at 0, or the two input filters cross: LOW CUT above HIGH CUT lets almost nothing through |
| The reverb no longer follows what you play | FREEZE is on, or its gate has stayed high |
| SIZE, DECAY, DAMP, BASS or MOD do nothing | They wait for the end of FREEZE |
| PRE-DELAY moves in steps | A clock is patched: it chooses a division |
| PRE-DELAY two to four times too long or too short | The clock does not send sixteenth notes: set *CLOCK input* in the menu |
| The mix gets muddy | Raise LOW CUT, lower BASS or shorten DECAY |
| A setting has changed in a scene | Turning a knob is saved there at once: copy the scene elsewhere before experimenting |
| The direct sound is heard twice | Neverb is on a mixer send: set MIX to 100% |

## Appendix: 4ms MetaModule

Neverb is also available for the 4ms MetaModule, with the same sound, the same controls and the same presets.

<p align="center"><img src="img/Neverb_mm_play.png" alt="Neverb screen on the MetaModule" width="480"></p>

Capture from the MetaModule simulator, like the other screens in this guide. To show the screen alone, enlarged: in the list
of elements of the module, **Displays > Display 0**. The light moves in larger steps than in VCV Rack.

- **Suggested knobs**: the module has 12 knobs, as many as the MetaModule; everything fits in one knobset. To map only a
  few: LOW CUT, HIGH CUT, SIZE, DECAY, DAMP and MIX.
- **Suggested buttons** (MIDI controller or mapped buttons): FREEZE and the 8 scenes.
- Changing scenes moves the knobs **of the module**. A MetaModule knob mapped to one of them stays physically where it was:
  it takes over at its first move.
