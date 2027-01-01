# RUMBLE — User Guide

**Module: Rumble** · 28 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · techno rumble for any kick

<p align="center"><img src="img/Rumble_panel.png" alt="Rumble panel in VCV Rack" width="504"></p>

Rumble adds the low roar of techno to a kick: what rolls between two hits, and gets out of the way when the kick
strikes. It makes it from the kick itself, with a **reverb** or a **delay**, or with a low **synth** that plays a bass
line. **8 patterns** each hold a sound and a fill, recalled by hand or from Tape 8.

## Contents

1. [First steps](#first-steps)
2. [Reading the screen](#reading-the-screen)
3. [The 8 patterns](#the-8-patterns)
4. [Finding a sound: NEW and KEEP](#finding-a-sound-new-and-keep)
5. [The sound](#the-sound)
6. [The duck](#the-duck)
7. [The bass line](#the-bass-line)
8. [Fills](#fills)
9. [Clock and start](#clock-and-start)
10. [Inputs and outputs](#inputs-and-outputs)
11. [Menu and presets](#menu-and-presets)
12. [Troubleshooting](#troubleshooting)
13. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

## First steps

1. Patch the audio output of the kick to **KICK**, and **MIX** to the mixer. MIX holds the kick and the rumble: remove
   the old cable of the kick, or it is heard twice.
2. Patch a **sixteenth-note** clock to **CLOCK**. Without it, the module works out the tempo from the kicks, one per beat.
3. Press the buttons below the screen to hear the 8 patterns. Each one starts at the next bar.
4. Tune the synth to the kick with **TUNE**, on a pattern marked `SYN`.
5. Press **NEW**, under RUMBLE: a new sound comes at the next bar. If you like it, **KEEP** keeps it. Otherwise press NEW
   again, or click the playing pattern to go back to the sound you had.

## Reading the screen

| Area | Content |
|---|---|
| **First line** | Playing pattern, source heard, groove. When a knob is turned, its name and value show here |
| **Large graph** | One bar of rumble, sixteenth by sixteenth. Orange marks: the beats, where the kick falls. White curve: the [duck](#the-duck). Green bar: the playhead |
| **Dashes below** | The bass line, if the source has some synth |
| **Horizontal bar** | The cycle between two fills, one cell per bar. In orange (FILL) or red (RISE): the fill |
| **Text line** | Current bar, what is waiting (`NEXT P3`, `NEW NEXT BAR`) or the try to keep (`KEEP ?`), and the time before the fill |
| **Thumbnails** | The 8 patterns: main source (`REV`, `DLY`, `SYN`), groove, and a coloured dot if there is an automatic fill. Green background: playing. Orange frame: a try is playing |

A knob that does not act on the source you hear says so after its value: `(NO REVERB)`, `(NO DELAY)`, `(NO SYNTH)`, or
`(IN FILLS ONLY)`.

## The 8 patterns

Each pattern holds the whole sound: source, groove, settings, duck, bass line and fill. **TUNE**, **LEVEL** and **KICK** are
shared, so that changing pattern changes neither the tuning nor the mix.

| Gesture | Effect |
|---|---|
| **Click** (button or thumbnail) | Plays this pattern at the next bar. A second click cancels |
| **Click the playing pattern** | Drops the current try and goes back to the sound that was kept |
| **Long press** | Copies **what you hear** to this pattern, without leaving the one that plays |
| **Drag a thumbnail** onto another | Copies it |

**A knob you turn is saved at once** in the playing pattern, and the knobs move by themselves when the pattern changes. To
keep a version before changing it, copy it to another pattern first.

### From Tape 8 or a voltage

The **PAT** input follows the same rule as the other sequencers of the collection: **1 V = pattern 1 … 8 V = pattern 8**.
Patch the **PATTERN** output of **Tape 8** and its markers change the rumble too.

- The pattern starts **at once**, at the beginning of its fill cycle, and stays locked to the kick.
- PAT always recalls the version that was **kept**: a try in progress is dropped.
- Between two changes, you can choose another pattern by hand. RESET puts back the one PAT asks for.

## Finding a sound: NEW and KEEP

The rumble and its fill are searched separately: you can keep a good rumble and go on looking for its fill.

| Button | Effect |
|---|---|
| **NEW** (RUMBLE) | Draws a new sound, played at the next bar. DUCK AMOUNT, TUNE, the levels and the fill do not change |
| **NEW LINE** | Draws only a new bass line |
| **KEEP** (RUMBLE) | Keeps the sound and the line in the pattern |
| **NEW** (FILL) | Draws a new fill. The FILL button lets you hear it without waiting |
| **KEEP** (FILL) | Keeps the fill |

**KEEP is lit** while there is a try to keep. During a rumble try, the sound knobs change it without touching the
pattern: you can adjust it before keeping it. AUTO, EVERY and LENGTH are always saved at once.

**To fill the 8 patterns**: press NEW until you like a sound, long-press a free pattern to copy it there, and go on.

## The sound

**SOURCE** goes from the reverb to the delay, then to the synth. Between two positions, both sources are mixed.

| Control | Acts on | Role |
|---|---|---|
| **DECAY** | Reverb | Length, from 0.4 to 3 s |
| **SIZE** | Reverb | Size of the space |
| **REPEATS** | Delay | 0 %: equal repeats. 100 %: each one is softer and darker than the one before |
| **TONE** | Synth | From round (almost a sine) to rich, to hear it on small speakers |
| **TUNE** | Synth | Base note, from C0 to C1. Tune it to the kick |
| **DRIVE** | All | Saturation |
| **CUTOFF** | All | Low-pass filter, from 80 to 300 Hz |
| **GATE** | All | Length of each sixteenth. Shorter: choppier |

**GROOVE** sets the level of the 4 sixteenths of the beat. The drawings around the knob show the six shapes, and it goes
from one to the next without a jump:

| Shape | Effect |
|---|---|
| **Flat** | Full: the rumble rolls without a break |
| **Rising** | Climbs to the next kick. The classic rumble |
| **Gallop** | Second and fourth sixteenths |
| **Syncopated** | Accent on the third |
| **Offbeat** | The third alone, on the offbeat |
| **End of beat** | The last two |

**LEVEL** sets the rumble, **KICK** the level of the kick in MIX. The rumble follows the level of the incoming kick, and the
sources are brought to the same loudness.

## The duck

At each kick, the volume of the rumble drops, waits for a moment, then comes back: the low end of the kick stays clear.

| Control | Role |
|---|---|
| **AMOUNT** | How far it drops. 100 %: silence under the kick. 0 %: no duck |
| **RELEASE** | Time to come back, from 50 to 300 ms. When long, it also eats the first sixteenth |

**You hear it mostly with the Flat groove.** The other shapes play nothing on the kick: the duck has almost nothing to
lower there, except with a long RELEASE. It is normal if AMOUNT seems to do nothing.

The **DUCK** output gives the envelope (10 V under the kick). Inverted, into a VCA, it makes a bass or a pad pump with the
rumble.

## The bass line

The synth plays a one-bar line, never on the kick. NEW LINE draws another one, from two settings that change nothing in
the current line:

| Control | Role |
|---|---|
| **NOTES** | 0 %: always the base note. Around 45 %: quiet lines. Above: freer |
| **SCALE** | Minor, Phrygian or minor pentatonic |

The **V/OCT** input transposes the synth. It is read at each sixteenth.

## Fills

A fill is a more intense passage at the end of a cycle, then the rumble comes back exactly as it was. Each pattern has its
own.

| Control | Role |
|---|---|
| **AUTO** | *Off*, *Fill*, *Rise*, or both in turn |
| **EVERY** | One fill every 1, 2, 4, 8, 16 or 32 bars, counted from the start of the pattern |
| **LENGTH** | ½, 1 or 2 bars |
| **FILL** | Fill by hand, while held, even with AUTO on *Off* |

- **Fill**: delay and synth together, with a line of its own, denser and more open.
- **Rise**: the current rumble opens little by little and fills up, until the end of the cycle.

## Clock and start

- **CLOCK patched**: one pulse = one sixteenth note. The menu also offers the eighth note, the quarter note and 24 PPQN.
- **CLOCK not patched**: the tempo comes from the kicks, one per beat. For a kick that does not fall on every beat, patch
  CLOCK.
- **RESET**: the next sixteenth is the first one of the bar and of the fill cycle.
- When the kick stops, the rumble goes silent after about a second and a half.

**With Tape 8**: patch **CLK**, **RST** and **PATTERN** to CLOCK, RESET and PAT.

## Inputs and outputs

| Inputs | |
|---|---|
| **KICK** | Audio of the kick. The module detects each hit in it |
| **CLOCK** | Clock |
| **RESET** | Back to the start of the bar |
| **PAT** | Pattern: 1 V = 1 … 8 V = 8. Acts when the value changes, and at each RESET |
| **V/OCT** | Transposes the synth, 1 V/oct |
| **SOURCE** | Added to the knob: 5 V = one source further |
| **CUTOFF** | Added to the knob: 5 V = the full range |
| **LEVEL** | 0 to 10 V, multiplies the knob |
| **FILL** | Gate: fill while high |

| Outputs | |
|---|---|
| **DUCK** | Duck envelope, 0 to 10 V |
| **RUMBLE** | The rumble alone, to process it separately |
| **MIX** | Kick and rumble |

## Menu and presets

- *CLOCK input: one pulse is*: sixteenth note (default), eighth note, quarter note, 24 PPQN.
- **Factory presets**: 13 sounds. A preset loads into the **playing pattern**; the other seven, TUNE and the levels do not
  change.
- **Initialize** brings back the 8 starting patterns.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| No rumble (`WAITING FOR KICK`) | Nothing reaches KICK, or CLOCK is patched but the clock is not running |
| The rumble falls in the wrong place | The clock does not send sixteenth notes: set *CLOCK input* in the menu. Without a clock: the kick is not on every beat |
| The kick is too loud or hollow | It is heard twice: use MIX alone, or RUMBLE with the direct kick |
| Nothing on small speakers | The rumble is very low: raise CUTOFF and DRIVE, or TONE with the synth |
| AMOUNT changes nothing | The groove plays nothing on the kick: see [The duck](#the-duck) |
| NEW LINE changes nothing | SOURCE has no synth in it |
| A sound found with NEW is gone | The pattern changed before KEEP |

## Appendix: 4ms MetaModule

Rumble is also available for the 4ms MetaModule, with the same sounds and the same settings.

<p align="center"><img src="img/Rumble_mm_play.png" alt="Rumble screen on the MetaModule" width="480"></p>

Capture from the MetaModule simulator. To show the screen alone, enlarged: in the element list of the module,
**Displays > Display 0**.

- **Suggested knobs** for a playing knobset: SOURCE, GROOVE, DECAY, DRIVE, CUTOFF, GATE, DUCK RELEASE, LEVEL.
- **Suggested buttons** (MIDI controller or mapped buttons): the 8 patterns, NEW, KEEP and FILL. The long press works too;
  dragging a thumbnail exists only in VCV Rack.
- A pattern change moves the knobs **of the module**. A MetaModule knob mapped to one of them stays physically where it
  was: it takes over at its first movement.
