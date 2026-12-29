# GRAINLITE — User Guide

**Module: GrainLite** · 22 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono input, stereo output

<p align="center"><img src="img/GrainLite_panel.png" alt="GrainLite panel in VCV Rack" width="396"></p>

GrainLite is a **granular processor**: it cuts the incoming sound into small fragments (the **grains**) and plays them back overlapping, changing their pitch, playback direction and position in the stereo image. The result ranges from textures, pads and clouds of sound to chopped echoes.

It has two modes:

- **LIVE**: GrainLite listens to the input all the time and takes its grains from the last few seconds played.
- **SAMPLE**: you record a passage (up to 8 s), then GrainLite plays its grains within that recording.

---

## 1. Quick start

1. Patch a sound into **AUDIO IN** (a voice, a loop, a synth playing held notes) and **OUT L** / **OUT R** to your mixer.
2. Leave the switch on **LIVE**: you already hear a cloud of grains.
3. Turn **SIZE** (grain length) and **DENSITY** (grains per second).
4. Raise **SCATTER** and **PITCH RND** for a more diffuse sound, and **REVERSE** to play some grains backwards.
5. Press **FREEZE**: the sound is frozen, and the grains keep moving over what was captured.

---

## 2. The panel

- **Top right**: the **GRAINS** LED, brighter when many grains play at once.
- **Row 1**: POSITION, SIZE, DENSITY, PITCH, SCATTER, PITCH RND.
- **Row 2**: REVERSE, SHAPE, WINDOW, SPREAD, MIX, and the **LIVE / SAMPLE** switch.
- **CV area**: POS CV, SIZE CV and DENS CV, each with its attenuverter; **FREEZE** and **REC** (lit button + gate input); **V/OCT**.
- **Bottom**: the AUDIO IN and TRIG inputs, and the **OUT L** / **OUT R** outputs in the green frame.

---

## 3. The grains

| Control | Range | Default | Role |
|---|---|---|---|
| **POSITION** | 0 to 100 % | 50 % | Where the grains are taken from. In LIVE: at 100 % from what was just played, at 0 % from the start of the window (WINDOW). In SAMPLE: from the start (0 %) to the end (100 %) of the recording. |
| **SIZE** | 5 ms to 1 s | 42 ms | Length of a grain. Short: a grainy texture, almost a buzz. Long: the original sound is recognisable. |
| **DENSITY** | 1 to 100 grains/s | 10 | Number of grains started per second. The timing of each grain varies a little at random, to avoid a mechanical effect. |
| **PITCH** | −24 to +24 semitones | 0 | Transposition of the grains. |
| **SCATTER** | 0 to 100 % | 0 % | Random spread of each grain's position around POSITION. |
| **PITCH RND** | 0 to 1 octave | 0 | Random variation of each grain's pitch, up or down. |
| **REVERSE** | 0 to 100 % | 0 % | Probability that a grain plays backwards. |
| **SHAPE** | 0 to 100 % | 30 % | Shape of a grain's envelope. At 0 %: bell-shaped, very soft. At 100 %: almost rectangular, punchier. |
| **WINDOW** | 50 ms to 8 s | ~1.1 s | LIVE only: how much recent sound the grains can be taken from. |
| **SPREAD** | 0 to 100 % | 50 % | Stereo width: each grain is placed at random between left and right, within the limit set by SPREAD. At 0 %, everything is centred. |
| **MIX** | 0 to 100 % | 100 % | Dry / grains balance. At 100 %, you only hear the grains. |

GrainLite plays at most **12 grains at a time**. If SIZE and DENSITY are both high, the extra grains are skipped: the sound does not get any denser, but it does not overload either. The output level is compensated automatically according to how many grains overlap, and softly limited to about ±5 V.

---

## 4. LIVE mode and FREEZE

In **LIVE**, the input is recorded continuously into a memory of a few seconds. Grains are taken from the window set by **WINDOW**, going back in time from the present moment.

**FREEZE** (button, or a gate above 1 V on the FREEZE input) stops the recording: the memory keeps the last few seconds and the grains keep moving through them. The blue LED shows that the sound is frozen. FREEZE has no effect in SAMPLE mode.

---

## 5. SAMPLE mode and REC

In **SAMPLE**, GrainLite plays its grains within a recording you make yourself:

1. Set the switch to **SAMPLE**.
2. Press **REC** (or send a gate into the REC input): the red LED lights up and recording starts at the beginning of the memory. The grains are silent while recording.
3. Press REC again (or release the gate) to stop. The grains then play within that passage.

A recording lasts at most **8 seconds**; beyond that, it stops on its own. Each new recording replaces the previous one. A recording that is too short (under about 20 ms) stays silent. The recording is not saved with the patch.

---

## 6. Inputs

- **AUDIO IN**: the sound to process (mono).
- **TRIG**: when this input is patched, DENSITY is no longer used. Each trigger (above 2 V) starts **one** grain. Patch a clock here for rhythmic grains, or a sequencer's gates.
- **V/OCT**: transposes the grains by one octave per volt, on top of PITCH.
- **POS CV, SIZE CV, DENS CV**: the voltage is multiplied by the attenuverter above it, then added to the knob. With the attenuverter fully clockwise, **10 V sweeps the whole range** of the knob. These attenuverters are **fully clockwise by default**: the CV acts as soon as you patch it.
- **FREEZE** and **REC**: gates (above 1 V) that act like the matching buttons.

---

## 7. Usage ideas

- **Pad from a single note**: SIZE 300 ms, DENSITY 20, SCATTER 30 %, PITCH RND 0.1, SPREAD 100 %, then FREEZE.
- **Shimmering octaver**: PITCH +12, SIZE 80 ms, DENSITY 30, MIX 50 %.
- **Chopped echo**: SIZE 60 ms, TRIG patched from a 16th-note clock, POSITION 70 %, WINDOW 2 s.
- **Deconstructed loop**: SAMPLE mode, record one bar of drums, REVERSE 40 %, a slow LFO on POS CV.
- **Cloud**: SIZE 20 ms, DENSITY 100, SCATTER 100 %, SHAPE 0 %.

---

## Appendix: 4ms MetaModule

- GrainLite works the same way on the MetaModule: same panel, same controls.
- Its sound memory takes 2 MB, reserved when the module is loaded.
- The CPU load depends mostly on how many grains play at once (SIZE × DENSITY, at most 12).
