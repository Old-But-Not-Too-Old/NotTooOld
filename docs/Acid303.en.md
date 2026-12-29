# ACID 303 — User Guide

**Module: Acid303** · 12 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Acid303_panel.png" alt="Acid303 panel in VCV Rack" width="216"></p>

Acid303 is an **acid bass voice**: an oscillator (saw or square), a resonant low-pass filter that "squelches", a filter envelope and an amplifier, with the two gestures that make this sound, **accent** and **slide** (gliding from one note to the next). It has no built-in sequencer: it is played from any sequencer that provides a pitch, a gate, and ideally an accent and a slide.

Acid303 is inspired by the Roland **TB-303**. It is an independent design, neither affiliated with nor endorsed by Roland; the name is only mentioned to credit the inspiration.

---

## 1. Quick start

1. Patch a sequencer's pitch output into **V/OCT**, its gate output into **GATE**, and **OUT** to your mixer.
2. Start the sequencer: you hear a filtered bass.
3. Turn **CUTOFF** and **RESO**: this is where it all happens. Raise **ENV MOD** so that each note "opens up", and set its length with **DECAY**.
4. If your sequencer has accent and slide outputs, patch them into **ACCENT** and **SLIDE**.

---

## 2. The panel

- **Top**: the four playing inputs, **V/OCT**, **GATE**, **ACCENT** and **SLIDE**.
- **CV strips**: for CUTOFF, RESO, ENV MOD and SLIDE, a small attenuverter knob (marked − to +) and a **CV** input.
- **Main section**: TUNE, CUTOFF (the big knob), RESO; ENV MOD, DECAY, ACCENT; SLIDE, the **WAVE** switch and VOLUME.
- **Bottom**: the **OUT** (the sound) and **ENV** (the envelope) outputs in the orange frame.

---

## 3. Controls

| Control | Range | Default | Role |
|---|---|---|---|
| **TUNE** | −7 to +7 semitones | 0 (orange mark) | Oscillator tuning. |
| **WAVE** | SAW / SQR | SAW (down) | Saw or square (a slightly asymmetric square, obtained by shaping the saw). |
| **CUTOFF** | 40 Hz to 2.5 kHz | 316 Hz | Filter cutoff frequency, before the envelope. |
| **RESO** | 0 to 100 % | 30 % | Resonance. Goes up to the characteristic squeal, without ever self-oscillating. |
| **ENV MOD** | 0 to 100 % | 50 % | How far the filter opens on each note (up to 4.5 octaves above CUTOFF). |
| **DECAY** | 0.2 to 2 s | 0.4 s | Fall time of the filter envelope. |
| **ACCENT** | 0 to 100 % | 50 % | Accent intensity (see §5). |
| **SLIDE** | 0 to 500 ms | 60 ms | Glide time between two tied notes (see §6). |
| **VOLUME** | 0 to 100 % | 70 % | Output level. |

The filter has a slope of about 18 dB per octave and saturates gently when pushed: the higher the resonance, the rougher the sound.

---

## 4. Gate and envelope

- **GATE** opens the amplifier as long as it is high (above 1 V). The note stops when the gate falls.
- Each **rising edge** of the gate restarts the **filter envelope**: a very short attack (3 ms), then a fall set by DECAY.
- If the gate **stays high** from one note to the next, the envelope is not restarted: the notes are **tied** (legato). This is what makes slide possible.

The **ENV** output gives this envelope, from 0 to 10 V, accents included: handy to modulate another module in time with the bass.

---

## 5. Accent

The **ACCENT** input is read when the gate rises. Any voltage above 0.5 V accents the note, more so as the voltage rises (10 V = maximum accent). An accented note:

- has a **short** filter envelope (about 200 ms), whatever DECAY is set to;
- gets an extra **filter kick** (up to 2.5 octaves);
- is **louder** (up to +50 %).

The **ACCENT** knob sets the amount of the last two effects. Accents **build up**: over several accented notes close together, the filter kick rises from note to note, which gives acid lines their characteristic "wow".

---

## 6. Slide

As long as the **SLIDE** input is high (above 1 V), the pitch no longer jumps from one note to the next: it **glides**, at the speed set by the SLIDE knob (0 to 500 ms). When SLIDE is low, the pitch follows V/OCT instantly.

For a classic slide, the sequencer must do two things on the note that slides into the next: keep the **gate high** until the next note (no new attack), and set **SLIDE** high.

---

## 7. CV inputs

Each CV input goes through the attenuverter above it (centre: no effect; right: positive; left: inverted):

| Input | Attenuverter fully clockwise |
|---|---|
| **CUTOFF CV** | 1 V/octave: the cutoff follows the notes' pitch if you also patch V/OCT here. |
| **RESO CV** | 10 V sweeps the whole range of RESO. |
| **ENV MOD CV** | 10 V sweeps the whole range of ENV MOD. |
| **SLIDE CV** | 1 V adds 50 ms to the slide time. |

V/OCT follows the 1 V/octave standard, 0 V = C4.

---

## 8. Usage ideas

- **Classic acid line**: low CUTOFF (around 10 o'clock), RESO 70 %, ENV MOD 60 %, short DECAY, accents and slides from the sequencer; slowly turn CUTOFF and RESO while the line plays.
- **Round bass**: WAVE SQR, RESO 10 %, ENV MOD 20 %, DECAY 1 s.
- **Breathing filter**: a slow LFO on CUTOFF CV, attenuverter around 30 %.
- **Keyboard tracking**: V/OCT multed to CUTOFF CV, attenuverter fully clockwise: the timbre stays the same across the keyboard.
- **More grit**: OUT through a saturation (overdrive) before the mixer.

---

## Appendix: 4ms MetaModule

Acid303 works the same way on the MetaModule: same panel, same controls, same sound. The module is light on CPU: the filter and envelope coefficients are only recomputed every eighth sample.
