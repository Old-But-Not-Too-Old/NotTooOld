# CLAP — User Guide

**Module: Clap** · 10 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Clap_panel.png" alt="Clap panel in VCV Rack" width="180"></p>

Clap is a synthesized **drum-machine hand clap**: a burst of a few filtered-noise impacts, close together like several hands that do not quite clap at once, followed by a decaying tail.

With every knob at its default position, it reproduces the clap of the Roland **TR-909**: the number of impacts, their spacing, the filter colour and the tail length were measured on recordings. Every element can be adjusted, towards a drier clap, a "crowd" or tuned noise. Clap is an independent design, neither affiliated with nor endorsed by Roland; the name is only mentioned to credit the sound reference.

---

## 1. Quick start

1. Patch a sequencer gate output into **TRIG**, and **OUT** to your mixer.
2. Start the sequencer: the clap plays with its default setting. The **HIT** button also triggers it by hand.
3. Turn **DECAY** to lengthen the tail, **CLAPS** and **SPREAD** to change the burst.
4. Double-click a knob to return it to its default value.

---

## 2. The panel

- **Row 1**: CLAPS, SPREAD, SNAP (the burst).
- **Row 2**: TONE, RESO and the MODE switch (the filter).
- **Row 3**: DECAY, MIX, LEVEL (the tail and the level).
- **Row 4**: HUMANIZE, DRIVE, ACCENT and the **HIT** button.
- **CV area**: a small attenuverter knob and an input for CLAPS, SPREAD, HUMAN., DECAY and MIX; a **V/OCT** input for TONE.
- **Bottom**: the TRIG (with its LED), ACC and CHOKE inputs, and the OUT output in the orange frame.

---

## 3. The burst

| Control | Range | Default | Role |
|---|---|---|---|
| **CLAPS** | 1 to 8 (stepped) | 4 | Number of impacts. The last one leads into the tail. At 1, a single impact followed by the tail. |
| **SPREAD** | 2 to 40 ms | 10 ms | Time between two impacts. Short: a tight clap. Long: a flam, or even a roll. |
| **SNAP** | 2 to 60 ms | 19 ms | Length of each impact (time to fall to −43 dB). Short: dry and punchy. Long: the impacts blend together. |
| **HUMANIZE** | 0 to 100 % | 0 % | Random variation of the timing (up to ±35 % of the spacing) and level (down to −50 %) of each impact. |

At HUMANIZE = 0, every hit is identical, as on a drum machine. Above that, each hit differs slightly: the sound becomes livelier, then takes on a "crowd" effect.

CLAPS, SPREAD and HUMANIZE are read when the clap is triggered: turning the knob does not change the burst that is already playing.

---

## 4. The filter

| Control | Range | Default | Role |
|---|---|---|---|
| **TONE** | 300 Hz to 6 kHz | 1350 Hz | Filter frequency. Higher: brighter. |
| **RESO** | Q from 0.5 to 8 | 1.3 | Resonance. High: the noise takes on a definite pitch. |
| **MODE** | BP / HP / LP | BP (down) | Band-pass, high-pass or low-pass. |

The tail has its own filter, which follows TONE and RESO slightly lower. In BP mode the tail also goes through a high-pass that gives it its original colour; in HP and LP this high-pass is removed.

The **V/OCT** input transposes TONE by one octave per volt (±5 V). With a high RESO, you can then play the clap as tuned noise from a sequencer.

---

## 5. The tail and the output

| Control | Range | Default | Role |
|---|---|---|---|
| **DECAY** | 20 ms to 2 s | 250 ms | Length of the tail. |
| **MIX** | 0 to 100 % | 50 % | Burst / tail balance. 0 %: burst only, very dry. 100 %: tail only, raised so that it stays audible. |
| **DRIVE** | 0 to 100 % | 0 % | Soft saturation: more body, then more grit. |
| **ACCENT** | 0 to +6 dB | +6 dB | Gain added to accented hits. |
| **LEVEL** | 0 to 100 % | 80 % | Output level. |

The **OUT** output gives about ±5 V peak at the default setting. The LED next to TRIG follows the envelope of the sound.

---

## 6. Inputs

- **TRIG**: a rising edge (above 1 V) triggers a hit. A new hit starts from scratch, without a click if the previous one is still sounding.
- **ACC**: if this input is above 1 V when the trigger arrives, the hit is accented (see ACCENT). The HIT button never plays accented.
- **CHOKE**: a trigger cuts the current sound in about 2 ms. Patch, for example, another instrument's trigger here so that it chokes the clap.
- **CV inputs** (CLAPS, SPREAD, HUMAN., DECAY, MIX): the voltage is multiplied by the attenuverter above it (centre: no effect; right: positive; left: inverted), then added to the knob. With the attenuverter fully clockwise, **10 V sweeps the whole range** of the knob. For CLAPS, 10 V adds 7 impacts.

---

## 7. Setting ideas

| Sound | Setting |
|---|---|
| Default clap | all knobs at their default value |
| Dry, older clap | CLAPS 3, SPREAD 8 ms, short DECAY, higher TONE |
| Big room | CLAPS 5, HUMANIZE 40 %, DECAY 600 ms |
| Crowd | CLAPS 8, SPREAD 25 ms, HUMANIZE 100 % |
| Noise tom | MODE BP, RESO fully up, low TONE, DECAY 400 ms; a note on V/OCT |

---

## Appendix: 4ms MetaModule

Clap works the same way on the MetaModule: same panel, same controls, same sound. The **HIT** button lets you shape the sound without a sequencer.
