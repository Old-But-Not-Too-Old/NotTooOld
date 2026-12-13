# HI-HAT — User Guide

**Module: Hi-Hat** · 12 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/HiHat_panel.png" alt="Hi-Hat panel in VCV Rack" width="216"></p>

Hi-Hat combines a **closed hi-hat (CH)** and an **open hi-hat (OH)**, each with its own trigger, controls and output, plus an output that mixes them. As on a drum kit, a closed hit **chokes** the open hi-hat if it is still ringing.

With every knob at its default position, it reproduces the hi-hats of the Roland **TR-909**: metallic partials, colour, envelope and 6-bit digital grain were measured on recordings. The module contains **no samples**: the sound is fully synthesized. Hi-Hat is an independent design, neither affiliated with nor endorsed by Roland; the name is only mentioned to credit the sound reference.

---

## 1. Quick start

1. Patch two sequencer gate outputs into **CH TRIG** and **OH TRIG**, and the **MIX** output to your mixer.
2. Start the sequencer: the closed hat cuts the open one, as on a drum machine. The **CH** and **OH** buttons also trigger by hand.
3. Turn **DECAY** on the OPEN side for a longer open hat, and **TONE** to make it darker or thinner.

---

## 2. The panel

- **CLOSED column** (left): TUNE, DECAY, LEVEL, the **CH** button and its LED.
- **Centre column** (shared by both sounds): TONE, METAL, GRIT, ACCENT and the **CHOKE** switch.
- **OPEN column** (right): TUNE, DECAY, LEVEL, the **OH** button and its LED.
- **CV area**: CH V/OCT, CH DECAY, OH DECAY, OH V/OCT; CH VEL, ACCENT, OH VEL.
- **Bottom**: the CH TRIG and OH TRIG inputs, and the **CH**, **OH** and **MIX** outputs in the orange frame.

The LEDs follow the envelope of each sound.

---

## 3. Per-sound controls (CH and OH)

| Control | Range | Default | Role |
|---|---|---|---|
| **TUNE** | −12 to +12 semitones | 0 | Pitch. All frequencies move together, like a sample played faster or slower; the length does not change. |
| **DECAY** | CH: 20 ms to 1 s · OH: 60 ms to 4 s | CH 162 ms · OH 357 ms | Length of the sound (time to fall to −60 dB). |
| **LEVEL** | 0 to 100 % | 80 % | Level. |

---

## 4. Shared controls

| Control | Range | Default | Role |
|---|---|---|---|
| **TONE** | −100 % to +100 % | 0 (neutral, orange mark) | To the left, a low-pass goes down from 20 kHz to 1.5 kHz: darker. To the right, a high-pass goes up from 20 Hz to 6 kHz: thinner. |
| **METAL** | 0 to 100 % | 50 % | Balance between metallic partials and noise. Less: more hiss, like analogue hats. More: more "bell". |
| **GRIT** | 0 to 100 % | 50 % (6 bits) | Digital grain. 0 %: clean. 0 to 50 %: from 16 down to 6 bits. 50 to 100 %: from 6 down to 3 bits, and the sample rate drops down to 8 kHz, like an old sampler. |
| **ACCENT** | 0 to +6 dB | +6 dB | Gain added to accented hits. |
| **CHOKE** | OFF / ON | ON | ON: a CH hit cuts the ringing OH in about 2 ms. OFF: both sounds overlap. |

With CHOKE ON, if CH and OH are triggered at the same time, the CH wins.

---

## 5. Inputs

- **CH TRIG / OH TRIG**: a rising edge (above 1 V) triggers the sound. A new hit restarts the sound.
- **CH V/OCT / OH V/OCT**: transpose the sound by one octave per volt (±5 V), on top of the TUNE knob.
- **CH DECAY / OH DECAY**: 1 V adds 10 % of the DECAY knob's travel (−10 V to +10 V cover the whole range).
- **CH VEL / OH VEL**: velocity from 0 to 10 V, read when the trigger arrives. A low velocity gives a softer **and** darker hit. **Unplugged = 10 V**: the normal hit.
- **ACCENT**: if this input is above 1 V when the trigger arrives, the hit is accented (see the ACCENT knob). It is shared by both sounds.

## 6. Outputs

- **CH** and **OH**: each sound on its own, about ±5 V peak.
- **MIX**: the sum of both, after LEVEL and choke.

---

## 7. Setting ideas

| Sound | Setting |
|---|---|
| Default hats | all knobs at their default value |
| Long open | OH DECAY 600 ms |
| Tight | CH DECAY 60 ms, OH DECAY 200 ms, TONE +20 % |
| Lo-fi | GRIT 85 %, TUNE −3 |
| More analogue | METAL 15 %, GRIT 0 %, TONE −15 % |
| Bells | METAL 100 %, OH DECAY 2 s, OH TUNE −7 |

For a livelier groove, send a varying velocity into CH VEL (a slow LFO or a sequencer's random output).

---

## Appendix: 4ms MetaModule

Hi-Hat works the same way on the MetaModule: same panel, same controls, same sound. The **CH** and **OH** buttons let you shape the sound without a sequencer. A sound that has died out no longer uses any CPU.
