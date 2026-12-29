# HOLDFX — User Guide

**Module: HoldFX** · 24 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo

<p align="center"><img src="img/HoldFX_panel.png" alt="HoldFX panel in VCV Rack" width="432"></p>

HoldFX brings together **eight simple effects to play live**. Each effect has one button and two knobs: it works for as long as you hold the button, and goes away when you release it. You can hold several at once.

It is designed for two ways of playing:

- **drones**: with **FADE**, effects settle in and fade away over several seconds; with **LATCH**, they stay in place, hands free; **FREEZE** turns the sound into a sustained pad;
- **rhythmic parts**: with FADE at minimum, effects snap in, and **QUANT** locks them to the clock.

Place it at the end of the chain, or just before a reverb. With no effect active, it passes the sound through unchanged.

---

## Contents

1. [Quick start](#1-quick-start)
2. [The panel](#2-the-panel)
3. [Playing the effects](#3-playing-the-effects)
4. [The effects](#4-the-effects)
5. [Tempo and clock](#5-tempo-and-clock)
6. [MIX and output level](#6-mix-and-output-level)
7. [Recipes](#7-recipes)
8. [Using a MIDI controller](#8-using-a-midi-controller)
9. [Good to know](#9-good-to-know)
10. [Specifications](#10-specifications)
11. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch your sound into **IN L** (and **IN R** if it is stereo), then **OUT L** and **OUT R** to your mixer.
2. Hold the **FILTER** button: the sound gets darker. Release it: the sound comes back.
3. Turn **FADE** to about three quarters (around 1.5 s) and try again: the filter closes and opens slowly, by itself.
4. Click **LATCH**, then **FILTER** and **DELAY**: both effects stay on. Turn their knobs.
5. Click **LATCH** again: everything lets go, smoothly.

With a mouse, LATCH is the easiest way to combine several effects. With a MIDI controller, just hold several buttons.

---

## 2. The panel

| Area | Controls |
|---|---|
| Eight columns | one per effect: two knobs, the button, the **GATE** input |
| Right | **FADE** (large knob), then **TAP**, **FREEZE**, **QUANT** and **LATCH** |
| Bottom | **IN L**, **IN R**, **CLOCK**; **MIX CV**, **MIX**; **OUT L**, **OUT R** (orange frame) |

An orange mark shows the knobs whose centre is a neutral position.

**Colour of the effect buttons** (and of FREEZE):

| LED | State |
|---|---|
| off | effect inactive |
| green | held, or triggered by its GATE input |
| orange | latched |
| green, blinking fast | waiting for the next sixteenth note (QUANT), or for enough recorded sound |
| dim green | the effect is fading out, or the DELAY echoes are dying away |

---

## 3. Playing the effects

### Hold, latch, trigger

- **Hold**: the effect lasts for as long as the button is down.
- **LATCH**: when lit, each button becomes a switch (one press = on, another = off).
    - Turning LATCH on while holding buttons **latches those effects**: you can let go.
    - Turning LATCH off **releases every latched effect** at once.
- **GATE inputs**: the effect is on while the voltage is high (above 1 V), so a sequencer can play the effects. Gates work with or without LATCH, and turning LATCH off does not stop them.

### FADE — sharp or gradual

FADE sets how long effects take to come in **and** to go out, from **5 ms to 10 s**. At minimum (default), effects are immediate.

What changes during the fade depends on the effect:

| Effect | During the fade |
|---|---|
| **FILTER** | the frequency slides from neutral to your setting: the sweep plays itself |
| **EQ** | lows and highs rise or fall gradually |
| **GATE** | the chopping deepens little by little |
| **DELAY** | the sound gradually enters the delay |
| **ROLL, DRIVE, CRUSH, FREEZE** | crossfade between the direct sound and the effect |
| **TAPE** | on the way in, its own TIME knob sets the slide; FADE only acts on the way out |

Releasing before the end of the fade sends the effect back from where it is: a short press with a long FADE gives just a light touch.

### QUANT — staying in time

With QUANT lit, the start of **ROLL**, **TAPE** and **GATE** waits for the next sixteenth note. A press that is too short is not lost: the effect then plays for one sixteenth note. Releasing is always immediate.

The other effects always start right away.

---

## 4. The effects

Effects run in panel order, from left to right. FREEZE comes before all the others.

### FREEZE — hold the sound

Turns the sound of the moment into a **continuous pad**, which lasts for as long as the effect is on. Since it comes first in the chain, you can then filter, chop or saturate that pad.

FREEZE draws on the last two seconds: what has just been playing matters as much as the moment you press. To freeze another sound, release, wait for the end of the fade, then press again.

### ROLL — LEN / PITCH

Loops the **last fragment** played. The repeat starts as soon as you press.

- **LEN**: loop length, from 1/64 to 1 bar (default 1/16). Shortening it while looping gives an accelerating roll.
- **PITCH**: pitch added **at each repeat**, from −4 to +4 semitones. At the centre, the pitch does not change. The shift stops at two octaves.

### TAPE — TIME / SPEED

Slows down or reverses playback, like a tape.

- **TIME**: length of the slide, from 50 ms to 10 s (default 1 s).
- **SPEED**: the speed to reach.
    - **Centre**: full stop, the sound drops down to silence.
    - **Left**: reverse playback.
    - **Right**: down to half speed, one octave lower.

You can hold the effect for as long as you like: playback regularly returns to recent sound, through a crossfade. Fully right, TAPE therefore gives a continuous version of the sound one octave down.

### GATE — DIV / SHAPE

Chops the sound in time, without repeating it.

- **DIV**: length of one cycle, from 4 bars to 1/32 (default 1/8). Long cycles give a very slow tremolo.
- **SHAPE**: from a smooth wave (left) to a hard cut (right).

### DRIVE — DRIVE / TONE

- **DRIVE**: amount of saturation. The level is compensated: it stays roughly constant.
- **TONE**: softens the highs after the saturation, from 800 Hz to 20 kHz.

### CRUSH — RATE / BITS

Digital degradation. Turning right **degrades the sound more on both knobs**.

- **RATE**: lowers the sample rate, down to 200 Hz.
- **BITS**: lowers the resolution, from 16 to 2 bits.

### FILTER — FREQ / RESO

Two filters on one knob.

- **FREQ**: neutral at the centre. To the left, **low-pass** (the sound gets darker); to the right, **high-pass** (the sound gets thinner).
- **RESO**: emphasises the cutoff frequency.

### DELAY — TIME / FDBK

**Ping-pong** delay: echoes alternate between left and right, starting on the left.

- **TIME**: time between two echoes, from 1/32 to 1 bar, with triplets and dotted values (default: dotted eighth). Changing it while playing does not bend the pitch.
- **FDBK**: number of repeats. At 0 %, a single echo.

When you release, no more sound enters the delay, but the **echoes die away naturally**. At 100 %, they never do: turn FDBK down to stop them.

### EQ — LOW / HIGH

Two-band equaliser, **±15 dB** each, neutral at the centre: **LOW** for the lows (below about 200 Hz), **HIGH** for the highs (above about 3 kHz). By default LOW is at minimum: the button thins out the lows from the first press.

Being last, it also acts on the DELAY echoes.

---

## 5. Tempo and clock

ROLL, GATE, DELAY and QUANT follow the tempo. The **TAP** LED blinks on every quarter note.

- **Without a clock**: tap the tempo on **TAP**, at least twice, from 30 to 300 BPM (default 120). It is saved with the patch.
- **With a clock** in **CLOCK**: the module follows it and TAP is ignored. If the clock stops, the last tempo is kept.

Right-click › ***CLOCK input: one pulse is*** sets what one pulse is worth: **1/16** (default), 1/8, 1/4 or 24 PPQN.

A ROLL or DELAY length above 4 seconds (1 bar below 60 BPM) is halved: it stays in time.

---

## 6. MIX and output level

**MIX** balances all the effects against the input: the original sound on the left (**DRY**), the processed sound on the right (**WET**, default). With no effect active, it changes nothing.

**MIX CV** is added to the knob: 10 V = 100 %. With MIX at 0, an envelope or a 0–10 V LFO brings in all the effects in one gesture. A negative voltage lowers MIX.

At intermediate positions, the direct sound stays present under the effects: GATE dips the sound without cutting it, a stopped TAPE does not reach silence, and FREEZE lays its pad under whatever you keep playing.

A **soft limiter** protects the output when saturation, resonance and feedback add up. It only acts above 7 V.

---

## 7. Recipes

| Idea | Settings |
|---|---|
| **Freezing drone** | FADE 2 to 4 s, LATCH, **FREEZE**. Change the input sound, then release: the pad melts into the new sound. |
| **Filter wave** | FADE 5 to 10 s, **FILTER** to the left at about 25 %, RESO 40 %. Hold, release: the wave plays itself. |
| **Underground octave** | **TAPE**, SPEED fully right, TIME 2 s, MIX around 50 %: the original sound and its lower octave together. |
| **Giant tremolo** | **GATE**, DIV 1 or 2 bars, SHAPE to the left, LATCH. |
| **Backwards memory** | **TAPE**, SPEED fully left, with **DELAY** (FDBK 60 %). |
| **Drum roll** | QUANT, FADE at minimum, **ROLL** at 1/8, then LEN towards 1/32; PITCH slightly right to rise. |
| **Break** | **TAPE** at the centre, TIME 0.5 to 1 s, released on the downbeat. |
| **Sequenced effects** | a gate sequencer into **GATE** of ROLL, CRUSH and DELAY. |

For drones, a **reverb after HoldFX** extends the cuts made by GATE, ROLL and TAPE. Placed before, the reverb itself gets chopped, frozen or slowed down: a more radical result.

---

## 8. Using a MIDI controller

The panel follows the layout of a controller with 16 knobs, 8 pads and 4 arrows. HoldFX does not read MIDI itself: map its controls with VCV Rack's **MIDI-MAP** module (click a MIDI-MAP slot, touch a HoldFX control, then move the one on the controller).

1. Map the **16 knobs**, in the same order.
2. Map the **8 pads** to the eight effects, and the **4 arrows**: up = TAP, down = LATCH, left = FREEZE, right = QUANT.
3. MIDI-MAP only uses **CC** messages: set the controller's pads and arrows to CC, **momentary mode** (127 on press, 0 on release).
4. In the MIDI-MAP menu, turn **Smooth CC** off: otherwise LEN, DIV and TIME step through every value in between.

FADE and MIX have no set place: use the mouse, or map them to another controller. The module sends nothing back to the controller's LEDs: the state of the effects is shown on the panel.

**Example: Novation Launch Control (mk1).** Its 16 knobs, 8 pads and 4 arrows match the panel. In the Novation Components software, in a *User* template, set the pads to CC messages in momentary mode. HoldFX is an independent creation, neither affiliated with nor endorsed by Novation; any equivalent controller will do.

---

## 9. Good to know

- **Saved with the patch**: all settings, tempo, LATCH, QUANT and latched effects. The recorded sound is not, so **ROLL and FREEZE come back off**.
- **Right after loading**, ROLL and FREEZE wait until enough sound has been recorded; their button blinks.
- **Only one input patched** (IN L): it feeds both sides. The delay is still ping-pong.
- **Polyphonic inputs**: only the first channel is used.
- **Rack bypass** (right-click › Bypass, or Ctrl+E): IN L goes to OUT L and IN R to OUT R. Keep IN R patched if you need both outputs.

---

## 10. Specifications

| | |
|---|---|
| Format | 24 HP, VCV Rack 2 |
| Audio inputs / outputs | 2 / 2 (IN R normalled to IN L) |
| Other inputs | CLOCK, GATE × 8, MIX CV |
| FADE | 5 ms to 10 s |
| Tempo | 30 to 300 BPM (TAP) |
| ROLL loop, DELAY time | 4 s maximum |
| FILTER | low-pass 20 kHz to 40 Hz, high-pass 20 Hz to 8 kHz, 12 dB/octave |
| EQ | ±15 dB at 200 Hz and 3 kHz |
| Limiter | transparent up to 7 V, ceiling at 10.5 V |
| Memory | about 7 MB at 48 kHz |

---

## Appendix: 4ms MetaModule

HoldFX works the same way on the MetaModule: same panel, same effects, same settings.

<p align="center"><img src="img/HoldFX_mm_module.png" alt="HoldFX on the MetaModule screen, with latched effects" width="342"></p>

- **With a MIDI controller**: make the mappings in VCV Rack with MIDI-MAP (see [Using a MIDI controller](#8-using-a-midi-controller)), then export them with the patch. Only CC mappings are carried over.
- **The MetaModule's 12 knobs** are a good place for **FADE** and **MIX**.
- **Without a controller**: latch the effects you want in VCV Rack (except ROLL and FREEZE, which are not kept), then transfer the patch; or patch gates into the GATE inputs.
- **CLOCK resolution**: set it in **Options**, at the bottom of the module's parameter list.
- **Processor**: an inactive effect uses almost nothing. If the patch is heavy, avoid stacking too many effects at once.
- **Memory**: about 7 MB at 48 kHz, 14 MB at 96 kHz. If there is not enough, the module passes the sound through without effects.
