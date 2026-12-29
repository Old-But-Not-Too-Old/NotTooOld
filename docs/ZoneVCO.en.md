# ZoneVCO — User Guide

**Module: ZoneVCO** · 18 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/ZoneVCO_panel.png" alt="ZoneVCO panel in VCV Rack" width="324"></p>

ZoneVCO is an oscillator whose **waveform you sculpt piece by piece**. Each cycle is split into **four zones**. Each zone has its own source, width, level, repeats and treatment.

The point: you can work on **one part of the wave** and leave the rest alone. Folding a single zone, for example, enriches the sound while keeping a strong fundamental.

Around the zones, you will find:

- **two shapes, A and B**, and a **MORPH** to travel between them;
- an **internal** modulator and envelope: linear and exponential FM, AM, ring modulation;
- a **random** function you can dose, with locks and undo;
- **64 presets**, including 32 factory sounds.

You play it with a **Novation Launch Control** (first generation), or entirely with the mouse, on the screen.

ZoneVCO is inspired by the drawn-waveform idea of the **Graphic VCO** by Erica Synths. It is an independent creation, neither affiliated with nor endorsed by Erica Synths or Novation; these names are only mentioned to state the inspiration and the compatibility.

---

## Contents

1. [Quick start](#1-quick-start)
2. [How zones work](#2-how-zones-work)
3. [Reading the screen and the curves](#3-reading-the-screen-and-the-curves)
4. [FORM page](#4-form-page)
5. [TREAT page](#5-treat-page)
6. [GLOBAL page](#6-global-page)
7. [Shapes A and B, and MORPH](#7-shapes-a-and-b-and-morph)
8. [Random, locks and undo](#8-random-locks-and-undo)
9. [Presets](#9-presets)
10. [The Launch Control](#10-the-launch-control)
11. [With the mouse](#11-with-the-mouse)
12. [Panel, inputs and outputs](#12-panel-inputs-and-outputs)
13. [Recipes](#13-recipes)
14. [Context menu](#14-context-menu)
15. [Troubleshooting](#15-troubleshooting)
16. [Specifications](#16-specifications)
17. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch **OUT** to your mixer and your keyboard or sequencer to **V/OCT**. ZoneVCO is an oscillator: it sounds all the time, and an external VCA sets the volume.
2. Patch the same **gate** to **TRIG**. It starts the internal envelope, which moves the **tone** (not the volume).
3. On the screen, click **PRESETS**, then a slot. Try *Growl* (1-5), *Bell* (2-1) and *Ah to Ee* (3-4). **< BANK** and **BANK >** change bank, **BACK** returns to the settings.
4. On *Ah to Ee*, open the **GLOBAL** page and turn **MORPH**: the vowel goes from "ah" to "ee".
5. Click **RANDOM** a few times. If you preferred an earlier sound, **UNDO** brings it back.

To start from scratch: right-click > *Plain sound (sine), presets kept*. You get a pure sine, and the presets are untouched.

---

## 2. How zones work

One cycle of the wave is cut into four zones, always in the same order and always in the same colour:

| Zone | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| Colour | orange | yellow | green | blue |

At first, each zone reads **its own quarter** of the source: zone 1 reads the first quarter of the sine, zone 2 the second, and so on. Four identical "Sine" zones therefore make a perfect sine.

You then bend whatever you like, zone by zone. Two things to remember:

- **The pitch never moves** when you change the zones. Widening or repeating a zone changes the tone, not the note.
- **A break between two zones creates harmonics.** The sharper it is, the brighter the sound. The [SMTH](#smth-the-joints) setting softens it.

Here is the full signal path:

<p align="center"><img src="img/ZoneVCO_en_signal.svg" alt="Signal path in ZoneVCO: pitch, four zones, fold, AM, output, with the internal modulator and envelope" width="700"></p>

---

## 3. Reading the screen and the curves

<p align="center"><img src="img/ZoneVCO_en_screen.png" alt="The ZoneVCO screen, annotated" width="700"></p>

From top to bottom: the pages, the edited shape and the preset; the wave; the 16 settings of the page; the actions.

### The curves

The graph shows **one cycle** of the wave, from left to right. The horizontal line is zero.

| Element | What it shows |
|---|---|
| **Coloured curve** | **the wave you hear**: zones, MORPH, SMTH and FOLD, including the effect of CV and of the envelope |
| **Thin grey curve** | **the shape you are editing, alone** (A or B), without MORPH or FOLD. It appears when it differs from what you hear |
| **Coloured backgrounds** | the real width of each zone |
| **"MORPH 50"**, bottom right | the MORPH position, CV included. Nothing is shown at 0 while you edit A |

The curve does **not** show FM, AM or INT: these modulations change on every cycle, so a still drawing would be misleading. Hearing more than the curve shows is therefore normal.

**"B NOT HEARD"** means that you are editing B while MORPH is at 0: your changes are taken into account, but only A is heard. Raise MORPH. Conversely, "A NOT HEARD" appears if you edit A with MORPH at 100.

### The values

<p align="center"><img src="img/ZoneVCO_moved.png" alt="Zone 3 has just been set to three repeats: the value is shown in large type" width="480"></p>

When you turn a setting, its full name and value are shown in large type for one second. "A3 REPEAT 3" reads: shape **A**, zone **3**, REPEAT at **3**. Its cell turns amber.

A **greyed** value has no effect for now. This happens to MOD and INT when they target a treatment that is *Off*.

---

## 4. FORM page

<p align="center"><img src="img/ZoneVCO_form.png" alt="The FORM page" width="480"></p>

This page draws the wave. Each setting exists four times, once per zone, and separately for A and B.

### SRC, the source

<p align="center"><img src="img/ZoneVCO_en_sources.svg" alt="The five sources: Sine, Tri, Saw, Pulse, Noise" width="700"></p>

The waveform read by the zone. **Each zone reads only its own part**: with *Pulse*, zones 1 and 2 are high, zones 3 and 4 are low.

*Noise* is not a hiss: it is an irregular 16-point pattern, identical on every cycle. The sound is rough but keeps its note.

### WIDTH

<p align="center"><img src="img/ZoneVCO_en_width.svg" alt="Zone 2 narrow, normal and wide" width="700"></p>

The room the zone takes in the cycle. The value shown is the **real percentage of the cycle**.

The total is always 100%: widening a zone **squeezes the other three**, so their percentages change too. This is normal. A zone never goes below 1%.

### LEVEL

<p align="center"><img src="img/ZoneVCO_en_level.svg" alt="Zone 2 at 100, 40 and -100" width="700"></p>

From −100 to 100. At 0, the zone is flat. A **negative value flips the zone**, which creates a strong break at both ends.

### REP, the repeats

<p align="center"><img src="img/ZoneVCO_en_repeat.svg" alt="Zone 2 with 0, 1, 3 and 7 repeats" width="700"></p>

Adds 1 to 7 whole cycles of the source inside the zone. Both ends of the zone stay in place: no break is added.

This is the setting for **vowels**. A narrow, repeated zone creates a bump in the upper range, like the resonance of a mouth. The narrower the zone, or the more repeats, the higher the bump.

---

## 5. TREAT page

<p align="center"><img src="img/ZoneVCO_treat.png" alt="The TREAT page" width="480"></p>

On the left, one treatment per zone; on the right, what makes the zone move.

### TREAT and AMT, the treatment

<p align="center"><img src="img/ZoneVCO_en_treat.svg" alt="Fold, Crush and Mirror on zone 2, at 30, 60 and 100" width="700"></p>

**TREAT** picks the treatment, **AMT** doses it. They belong to each zone and each shape (A or B).

| TREAT | Effect | Character |
|---|---|---|
| **Off** | none, AMT does nothing | |
| **Fold** | the zone is amplified, then folded back when it goes too far | rich, thick, keeps the low end |
| **Crush** | the zone is reduced to a staircase | digital, dirty |
| **Mirror** | the zone is gradually read backwards; at 50 it is flat | brittle, hollow |

**Why fold a single zone?** Folding a whole sine only creates odd harmonics and weakens the fundamental. Folding a single zone creates **all** the harmonics, and the note stays solid.

### MOD and INT, making the zone move

These two settings are **depths**, from −100 to 100. They are **shared by A and B**.

| Setting | What moves the zone | Speed |
|---|---|---|
| **MOD** | the zone's **Z1 to Z4** input; if nothing is patched, the **internal envelope** | slow: envelope, LFO, sequencer |
| **INT** | the **internal modulator** (or the MOD input) | audio: a kind of FM limited to the zone |

Both act on the same target, chosen by **DEST** on the GLOBAL page: AMT, WIDTH or LEVEL.

**Example.** Zone 4: TREAT on *Fold*, AMT 10, MOD 60, DEST on *Amt*. On each TRIG, the fold opens and closes with the envelope. Patch an LFO to Z4: it takes the envelope's place, for this zone only.

---

## 6. GLOBAL page

<p align="center"><img src="img/ZoneVCO_global.png" alt="The GLOBAL page" width="480"></p>

These settings apply to the whole wave. They are shared by A and B.

| Setting | Range | Role |
|---|---|---|
| **MORPH** | 0 to 100 | from shape A to shape B ([§ 7](#7-shapes-a-and-b-and-morph)) |
| **SMTH** | 0 to 100 | softens the joints between zones |
| **FOLD** | 0 to 100 | folds the whole wave |
| **AM** | 0 to 100 | amplitude, then ring modulation |
| **RATIO** | 0.25 to 16 | frequency of the internal modulator, relative to the note |
| **FMLIN** | 0 to 4 | linear FM |
| **FMEXP** | 0 to 2 octaves | exponential FM |
| **RND** | 0 to 100 | strength of the RANDOM button ([§ 8](#8-random-locks-and-undo)) |
| **DEST** 1 to 4 | Amt, Width, Level | target of MOD and INT, zone by zone |
| **ATT** | 1 ms to 2 s | attack of the internal envelope |
| **DEC** | 5 ms to 10 s | decay of the internal envelope |
| **E>FM** | −100 to 100 | envelope to FMLIN |
| **E>FLD** | −100 to 100 | envelope to FOLD |

### SMTH, the joints

<p align="center"><img src="img/ZoneVCO_en_smooth.svg" alt="The same wave with SMOOTH at 0, 20, 60 and 100" width="700"></p>

At 0, the breaks between zones are sharp: a bright sound, a little aggressive in the high range. As you raise it, the edges of the zones melt into one another and the sound gets rounder. Think of it as the module's tone control; 10 by default.

### FOLD, the global fold

<p align="center"><img src="img/ZoneVCO_en_fold.svg" alt="A whole sine folded, FOLD at 0, 10, 30 and 60" width="700"></p>

The classic wavefolder, applied to the whole wave after the zones. It adds up with the zones' own *Fold*. It acts quickly: stay under 20 for a soft sound.

### The modulator: RATIO, FMLIN, FMEXP, AM

ZoneVCO contains a second oscillator, a sine, which follows the note. **RATIO** sets its frequency: at 2, it is one octave above. RATIO alone is not heard: you need to raise FMLIN, FMEXP, AM or one of the INT settings.

- **Whole RATIO** (1, 2, 3…): harmonic sound. **Fractional RATIO** (1.5, 3.5…): bells, metal. Values snap to simple ratios; the menu can free them.
- **FMLIN**: the note stays in tune. Above 1, the FM goes "through zero": the oscillator runs backwards at times, and the sound gets dense without drifting.
- **FMEXP**: wilder. The perceived note **shifts** as you open it, which is inherent to this type of FM.
- **AM**: from 0 to 50, the volume is modulated more and more. From 50 to 100, it slides towards ring modulation: the original note fades away.

A signal patched to the **MOD** input replaces this modulator everywhere.

### The internal envelope

It starts on each rising edge at **TRIG**, rises during ATT and falls during DEC. **With nothing in TRIG, it stays at zero**: MOD (without a cable in Z), E>FM and E>FLD then have no effect.

With a **negative** depth, the envelope subtracts instead of adding. FOLD at 30 and E>FLD at −30: the sound is soft at the attack, then opens up.

---

## 7. Shapes A and B, and MORPH

ZoneVCO holds **two complete waveforms**, A and B. **MORPH** travels between them: at 0 you hear A, at 100 you hear B.

<p align="center"><img src="img/ZoneVCO_en_morph.svg" alt="Going from A to B, from MORPH 0 to MORPH 100" width="700"></p>

### What happens in between

- **Widths slide.** A zone of 20% in A and 40% in B is about 30% halfway.
- **The content of each zone is crossfaded**: at 50, the zone plays a mix, half A and half B.

This has a useful consequence: A and B can have different sources, treatments or repeats, and **the transition is always gradual**. But it is not an average of the settings: between REP 3 and REP 7, you hear 3 and 7 mixed, not 5.

If a zone has a LEVEL of 100 in A and −100 in B, the two can cancel out in the middle: the zone flattens, then comes back flipped.

### What belongs to A and B, and what is shared

| Belongs to each shape | Shared by both |
|---|---|
| SRC, WIDTH, LEVEL, REP, TREAT, AMT | MOD, INT, DEST and the whole GLOBAL page |

### On the screen

Here is the *Ah to Ee* preset, with A being edited.

**MORPH 0** — You hear A: a single curve.

<p align="center"><img src="img/ZoneVCO_morph0.png" alt="MORPH at 0: the coloured curve is shape A" width="400"></p>

**MORPH 50** — You hear the mix. A stays visible in grey.

<p align="center"><img src="img/ZoneVCO_morph50.png" alt="MORPH at 50: the coloured curve is a mix, A is in grey" width="400"></p>

**MORPH 100** — You hear B. The screen warns you that A is not heard.

<p align="center"><img src="img/ZoneVCO_morph100.png" alt="MORPH at 100: the coloured curve is shape B, A is in grey" width="400"></p>

The **values** shown always belong to the edited shape, not to the mix. **A/B** changes the shape you edit; it does not change what you hear.

<p align="center"><img src="img/ZoneVCO_editb.png" alt="Editing B while MORPH is at 0: B NOT HEARD" width="480"></p>

### Building a good morph

1. Set shape **A** to your taste, with MORPH at 0.
2. **COPY**: A is copied to B. Both are identical, so MORPH does nothing yet.
3. **A/B** to edit **B**, and MORPH at 100 to hear it.
4. Change **one or two things** in B: a zone's REP, a width, a treatment. Or press **RANDOM**, with RND around 20 and the GLOBAL page locked.
5. Play **MORPH**, by hand or with CV.

Starting from a copy keeps A and B related, so the transition is musical. Two unrelated shapes sound more like a crossfade between two sounds.

### Morph with CV

The **MORPH** input adds to the setting, through the attenuverter on the panel. At +100%, 5 V cover the whole range.

| Modulation | MORPH | Attenuverter |
|---|---|---|
| ±5 V LFO | 50 | +50% for the full range back and forth |
| 0–10 V envelope | 0 | +50% |
| 0–10 V envelope, reversed | 100 | −50% |

---

## 8. Random, locks and undo

<p align="center"><img src="img/ZoneVCO_random.png" alt="After a RANDOM, with the GLOBAL page locked" width="480"></p>

**RANDOM** draws a new sound. **RND**, on the GLOBAL page, sets its strength:

| RND | Result |
|---|---|
| 5 to 20 | variations on the current sound |
| 30 (default) | a cousin, still recognisable |
| 100 | an entirely new sound |

The draw avoids silent sounds and limits the number of *Noise* or *Crush* zones.

**What RANDOM never touches**: the tuning (OCT, TUNE), MORPH, RND, and the other shape. If you are editing A, B stays intact.

**Locks** protect a whole page. Its name turns **red**. Right-click the tab, or hold the RANDOM pad and press the page's pad. A lock only blocks RANDOM: you can still turn the settings.

- **GLOBAL locked**: random redraws the wave but keeps your FM and your envelope.
- **FORM and TREAT locked**: the wave stays, everything around it changes.

**UNDO** goes back up to 16 steps: RANDOM, COPY, preset recall and setting moves. To redo, right-click UNDO or hold the pad. The history is not saved with the patch.

---

## 9. Presets

<p align="center"><img src="img/ZoneVCO_presets.png" alt="The preset view, bank 3" width="480"></p>

ZoneVCO has **64 slots: 8 banks of 8**. "3-4" reads bank 3, slot 4.

### Recalling and saving

| Action | On the controller | With the mouse |
|---|---|---|
| Open the view | pad 8 | **PRESETS** |
| Change bank | ▲ next, ▼ previous | **< BANK**, **BANK >** |
| **Recall** | the slot's pad | click the slot |
| **Save to an empty slot** | hold ► + pad | Shift + click |
| **Replace a filled slot** | hold ► + hold the pad for 1 s | Shift + click, twice within 3 s |
| Leave the view | ◄ | **BACK** |

Outside the view, the ◄ and ► arrows go to the previous or next filled preset.

Recalling is click-free, even on a held note, and **UNDO reverts it**. Saving cannot be undone, which is why a filled slot asks for confirmation.

Factory sounds can be replaced. Your own sounds are shown as "user".

**The star** after the number ("1-5\*") means that the sound has changed since it was recalled. Nothing is saved on its own: save it if you want to keep the new version.

### What a preset contains

| In the preset | Not in the preset |
|---|---|
| shapes A and B | OCT and TUNE: a recall does not transpose |
| MOD, INT and DEST | the MORPH and FOLD attenuverters |
| the whole GLOBAL page, **including MORPH**, except RND | RND, the locks, the edited shape |

### Where are they saved?

The 64 slots are **in the VCV Rack patch**, along with the current sound. So remember to save the patch. Another ZoneVCO has its own 64 slots.

To carry your sounds from one patch to another: right-click > *Save the preset bank to a file…*, then *Load a preset bank from a file…* in the other patch. The `.zonevco` file contains **all 64 slots**, and loading it replaces them all.

*Factory presets into the empty slots* restores the missing factory sounds without erasing yours. **Careful**: VCV Rack's *Initialize* command, on the other hand, restores the factory bank and erases your presets.

### The 32 factory sounds

| Slot | Bank 1: basses | Bank 2: bells, metal | Bank 3: vowels | Bank 4: dirty sounds |
|---|---|---|---|---|
| **1** | Rubber | Bell | Ah | Crushed |
| **2** | Quarter | Glass | Oh | Noise Tap |
| **3** | Sub Fold | Tin | Ee | Torn |
| **4** | Hollow | Gong | Ah to Ee | TZ Rage |
| **5** | Growl | Ring Bar | Talk | All Folds |
| **6** | Pluck | Chime | Nasal | Zone FM |
| **7** | Brass | Wood | Throat | Ring Mud |
| **8** | Wide Tri | Crystal | Mirror Pad | Broken |

Banks 5 to 8 are empty, for your own sounds. Nearly all factory sounds respond to **TRIG**, and most have a B shape: try **MORPH**.

---

## 10. The Launch Control

ZoneVCO is designed for the **first-generation Novation Launch Control** (16 knobs, 8 pads, 4 arrows), on its **factory template 1**.

### Connecting it

1. Plug in the controller, then add the module: it recognises the controller by name and picks the MIDI input and output itself.
2. Turn a knob: the **MIDI** light on the panel should come on and a value should change.
3. If nothing moves, choose the ports in the menu (*Controller MIDI input* and *output*), then *Select knob template: factory 1 (SysEx)*.

On Windows, a MIDI port can often be used by only one program, or one module, at a time.

### The knobs

The 16 knobs match the **16 cells of the screen**, in the same places. On FORM and TREAT, zones 1 to 4 take columns 1 to 4, then columns 5 to 8 again.

<p align="center"><img src="img/ZoneVCO_en_lc_form.svg" alt="Launch Control, FORM page" width="700"></p>

<p align="center"><img src="img/ZoneVCO_en_lc_treat.svg" alt="Launch Control, TREAT page" width="700"></p>

<p align="center"><img src="img/ZoneVCO_en_lc_global.svg" alt="Launch Control, GLOBAL page" width="700"></p>

**When you change page, shape or preset**, the knob positions no longer match the values. ZoneVCO closes the gap smoothly: the setting moves as soon as you turn, **without a jump**, and meets the knob position at the end of its travel. Trust the screen rather than the knob's marker.

On the very first move after the patch is loaded, the module only learns where the knob is: the next move takes effect.

### The pads and arrows

| Control | Action | Light |
|---|---|---|
| **1, 2, 3** | FORM, TREAT, GLOBAL page | bright green: page shown; red: page locked |
| **4** A/B | changes the edited shape | green: A; amber: B |
| **5** RANDOM | new draw, **on release** | amber |
| **hold 5 + 1, 2 or 3** | locks or unlocks the page, without drawing | the page turns red |
| **6** COPY | copies the edited shape to the other one | amber |
| **7** UNDO, short press | undoes | green if there is something to undo |
| **hold 7** for 0.6 s | redoes | |
| **8** PRESETS | opens the preset view | dim green |
| **◄ ►** | previous, next filled preset | red when pressed |
| **hold ▲ + knob** | returns this setting to its default | red when pressed |

COPY follows the edited shape: if you are editing **B**, B is copied to A. If that was a mistake, UNDO.

### In the PRESETS view

<p align="center"><img src="img/ZoneVCO_en_lc_presets.svg" alt="Launch Control in the PRESETS view" width="700"></p>

The eight pads become the eight slots of the bank: **green**, filled; **off**, empty; **amber**, preset being played; **red**, being replaced. The arrows stay dimly lit in red to remind you that you are in this view.

The view stays open after a recall, so you can step through sounds. The knobs keep acting on the last page shown.

---

## 11. With the mouse

Everything the controller does can also be done on the screen.

| Gesture | Effect |
|---|---|
| drag a value **up or down** | sets it; hold **Ctrl** for fine control |
| **double-click** a value | default value |
| click **FORM, TREAT, GLOBAL** | changes page |
| **right-click** FORM, TREAT, GLOBAL | locks or unlocks the page |
| click **A/B, RANDOM, COPY, UNDO, PRESETS** | same as the pads |
| **right-click UNDO** | redoes |

To move the module, grab it by the curve or by the panel.

---

## 12. Panel, inputs and outputs

### Knobs

| Knob | Role |
|---|---|
| **OCT** | octave, from −4 to +4 |
| **TUNE** | tuning, ±7 semitones |
| **MORPH** attenuverter | doses the MORPH input, from −100 to +100% |
| **FOLD** attenuverter | doses the FOLD input, from −100 to +100% |

The **MIDI** light comes on when the controller sends something.

### Inputs

| Input | Role |
|---|---|
| **V/OCT** | pitch, 1 V per octave; 0 V = middle C (C4, 261.63 Hz) |
| **SYNC** | hard sync: restarts the cycle, and the modulator with it |
| **TRIG** | starts the internal envelope |
| **MOD** | replaces the internal modulator everywhere: FMLIN, FMEXP, AM, INT. ±5 V = full scale |
| **MORPH**, **FOLD** | add to the setting; ±5 V = the whole range |
| **Z1 to Z4** | CV for each zone, dosed by its **MOD**, to its **DEST** target; 5 V = full scale |

A cable in Z1 replaces the internal envelope for zone 1 only. **With MOD at 0, the CV has no effect.**

### Outputs

| Output | Role |
|---|---|
| **MOD** | the modulator in use, ±5 V: to modulate another module in tune with the note |
| **OUT** | the sound, ±5 V nominal |

The volume is compensated when you change the settings, to avoid large differences between sounds. Modulations keep their dynamics.

---

## 13. Recipes

Unless stated otherwise, start from the neutral sound: right-click > *Plain sound (sine), presets kept*.

### A bass that bites on the attack
1. TREAT: zone 4 on **Fold**, **AMT** 10, **MOD** 60.
2. GLOBAL: **SMTH** 30, **DEC** 300 ms.
3. Gate to **TRIG**, **OCT** at −2. The fundamental stays solid while the top of the sound opens up.

### A voice that speaks
1. FORM: zone 1, **REP** 3; zone 2, **LEVEL** 40; zone 4, **LEVEL** 30.
2. GLOBAL: **SMTH** 50.
3. **COPY**, then **A/B**; in B, zone 1, **REP** 7 and a slightly smaller width.
4. **MORPH** at 50, slow LFO to the MORPH input, attenuverter at +50%.

### Pulse-width modulation (PWM)
1. FORM: all four **SRC** on **Pulse**.
2. GLOBAL: **DEST** 1 on **Width**. TREAT: **MOD** 1 at 50.
3. Slow LFO to **Z1**.

### A bell
1. GLOBAL: **RATIO** 3.5, **FMLIN** 0.15, **E>FM** 40, **DEC** 2.5 s.
2. Trigger to **TRIG**, and a long envelope on your VCA.

### One tone per step
Patch a sequencer's CV track to **MORPH**, or four tracks to **Z1 to Z4** with MOD raised: each step has its own waveform.

### Hunting for sounds
1. Recall a preset close to your idea.
2. **RND** around 30, then RANDOM until you like the wave. UNDO if you went too far.
3. **Lock** the page you are happy with and carry on with the others.
4. Lower **RND** to around 10 to refine, then **save** to a slot in banks 5 to 8.

---

## 14. Context menu

| Option | Role |
|---|---|
| **Recall preset** | recalls a filled slot |
| **Save to preset (replaces it)** | saves to a slot, **without asking for confirmation** |
| **Plain sound (sine), presets kept** | neutral sound; the presets are kept |
| **Random sound**, **Undo** | same as on the screen |
| **Save the preset bank to a file…** | saves the 64 slots to a file |
| **Load a preset bank from a file…** | replaces the 64 slots |
| **Factory presets into the empty slots** | puts the factory sounds back into the empty slots |
| **Quality (oversampling)** | x1, x2, x4 (default) or x8: the higher it is, the cleaner the high range and the heavier the CPU load |
| **Free modulator ratio** | continuous RATIO, without snapping to simple ratios |
| **MOD input: DC coupled** | the MOD input keeps DC. By default DC is removed, so that a fixed voltage does not detune the oscillator |
| **Controller MIDI input**, **output (LEDs)** | the controller's ports |
| **Resync controller LEDs** | restores the right lights, for instance after replugging the controller |
| **Select knob template: factory 1 (SysEx)** | sets the controller to the right template |

---

## 15. Troubleshooting

| Problem | What to check |
|---|---|
| A zone setting is not heard | The screen may say "NOT HEARD": you are editing the shape that MORPH mutes. |
| MORPH does nothing | A and B are identical. Change B ([§ 7](#building-a-good-morph)). |
| AMT does nothing | TREAT is *Off* for this zone. |
| MOD or INT is greyed | DEST is on *Amt* and TREAT is *Off*. Choose a treatment, or another target. |
| The envelope has no effect | It needs a trigger at TRIG, and MOD, E>FM or E>FLD away from 0. A cable in Z1–Z4 replaces the envelope for its zone. |
| RATIO is not heard | Raise FMLIN, FMEXP, AM or an INT. |
| The note drifts out of tune | Lower FMEXP. With *MOD input: DC coupled*, a fixed voltage at MOD also shifts the note. |
| The sound is too harsh in the high range | Raise SMTH, then set the quality to x8. Crush and sharp breaks stay rough: that is their character. |
| RANDOM barely changes anything | RND is low, or pages are locked (name in red). |
| The sound never stops | This is an oscillator: add a VCA after OUT. |
| The knobs do nothing | Check the MIDI ports in the menu and factory template 1. Another program may be using the controller. |
| The screen says "NO MIDI YET" | No message has arrived from the controller yet. This is normal if you do not have one. |
| The lights are wrong | Menu > *Resync controller LEDs*. |
| My presets are gone | They live in the patch: did you save it? *Initialize* erases them too. |

---

## 16. Specifications

- Monophonic oscillator. Only the first channel of a polyphonic cable is read.
- Output ±5 V nominal, softly limited above 8 V, 10 V at most.
- ×4 oversampling by default, from ×1 to ×8.
- 64 presets, 16 undo levels.
- CPU: 1 to 2% of a core on a recent PC, at ×4.
- The settings on the screen are not VCV Rack parameters: a module such as MIDI-Map cannot control them. To automate them, use the MORPH, FOLD and Z1 to Z4 inputs.

---

## Appendix: 4ms MetaModule

ZoneVCO makes the same sound on the MetaModule, with the same settings and the same presets.

<p align="center"><img src="img/ZoneVCO_mm_module.png" alt="ZoneVCO on the MetaModule screen" width="342"> <img src="img/ZoneVCO_mm_screen.png" alt="The ZoneVCO screen in full-screen view on the MetaModule" width="342"></p>

- **Controller**: the screen is not a touchscreen, so the **Launch Control** is what sets the sound. Plug it in over USB; pads, knobs and lights are the same as in VCV Rack.
- **Without a controller**: pick a sound from the module's menu (**Recall preset**), then play it with the tuning and the CV inputs (MORPH, FOLD, Z1 to Z4).
- **MetaModule knobs**: four settings can be mapped to them, Octave, Tune and the two attenuverters. To play MORPH by hand, send an adjustable voltage to the MORPH input and map its attenuverter to a knob.
- **Presets**: they live in the patch. **Save the patch** to keep them.
- **Quality**: ×2 by default, which is lighter. If the processor is overloaded, try ×1.
- **Shorter names on the screen**:

| MetaModule | VCV Rack | | MetaModule | VCV Rack |
|---|---|---|---|---|
| WID | WIDTH | | RAT | RATIO |
| LEV | LEVEL | | LIN | FMLIN |
| TRT | TREAT | | EXP | FMEXP |
| MRPH | MORPH | | E>FD | E>FLD |
