# KICK 4 — User Guide

**Module: Kick 4** · 12 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo

<p align="center"><img src="img/Kick4_panel.png" alt="Kick 4 panel in VCV Rack" width="216"></p>

Kick 4 is a **kick drum with four synthesis engines**: FM, wavetable, resonator, and hybrid body + transient. The same knobs (PITCH, LENGTH, SUSTAIN, ATTACK, TONE, DRIVE) drive all four engines, but TONE and ATTACK act differently on each: switching engines changes the character, not the way you play it.

The 808 engine is inspired by the kick of the Roland **TR-808**. It is an independent design, neither affiliated with nor endorsed by Roland; the name is only mentioned to credit the inspiration.

---

## 1. Quick start

1. Patch a trigger (or gate) output into **TRIG**, and **OUT L** to your mixer (or OUT L and OUT R in stereo).
2. Pick an engine with **MODEL**: the matching LED lights up.
3. Set the pitch with **PITCH** and the length with **LENGTH**.
4. **ATTACK** sets the click at the start, **TONE** the colour, **DRIVE** the saturation.

---

## 2. The panel

- **Top**: the four engine LEDs (FM, WT, 808, HYB).
- **Row 1**: MODEL, PITCH (the big knob), LENGTH.
- **Row 2**: SUSTAIN, ATTACK, TONE.
- **Row 3**: DRIVE, LEVEL and the **TRIG** LED, which flashes on every hit.
- **CV area**: an attenuverter and an input for PITCH, LENGTH, TONE and DRIVE.
- **Bottom**: the TRIG, V/OCT and ACCENT inputs, and the **OUT L** / **OUT R** outputs in the orange frame.

---

## 3. The four engines (MODEL)

| LED | Engine | Sound | TONE acts on | ATTACK acts on |
|---|---|---|---|---|
| **FM** | 2-operator FM | round to biting, harmonics that die away with the note | the modulator ratio (4 zones: ×0.5, ×1, ×1.5, ×2) and the brightness left after the attack | the modulation depth at the start of the note |
| **WT** | wavetable | from a pure sine to a hard square, through triangle and saw | the waveform | a sweep of the waveform during the attack |
| **808** | resonator | warm sine, more or less saturated | the feedback and the internal saturation | only the pitch drop (shared by all engines) |
| **HYB** | hybrid | sine body + noise and click transient | the frequency of the transient noise (500 Hz to 8 kHz) | the level of the transient |

Switching engines while a sound is playing crossfades from one to the other in 7 ms, without a click.

---

## 4. Controls

| Control | Range | Default | Role |
|---|---|---|---|
| **PITCH** | 20 to 200 Hz | 50 Hz | Final pitch of the note. |
| **LENGTH** | 30 ms to 1.5 s | 250 ms | Length of the note (time to fall to −60 dB). |
| **SUSTAIN** | 0 to 100 % | 40 % | Shape of the envelope. At 0 %, the sound falls quickly (about a third of LENGTH): a short, dry hit. At 100 %, it lasts the whole LENGTH: a long "boom". |
| **ATTACK** | 0 to 100 % | 50 % | Strength of the attack: the note starts 4 to 8 times higher than PITCH and drops very quickly, plus the engine's own effect (see above). |
| **TONE** | 0 to 100 % | 50 % | Colour, specific to each engine (see above). |
| **DRIVE** | 0 to 100 % | 0 % | Saturation: more presence, then outright distortion. |
| **LEVEL** | 0 to 100 % | 80 % | Output level. A soft limiter keeps the output within ±5 V. |

The pitch drop lasts about 6 % of LENGTH (5 to 50 ms).

---

## 5. Inputs

- **TRIG**: a rising edge (above 2 V) triggers a hit. A new hit while the previous one is still sounding follows on without a click.
- **V/OCT**: added to PITCH, one octave per volt. Handy to tune the kick to the track or play a bass line.
- **ACCENT**: 0 to 10 V. **Unplugged**, the kick plays at its normal level. **Plugged**, the voltage sets the level (0.6 to 1.2 times the normal level) and, in FM, the strength of the attack. It is read continuously: send the voltage together with the trigger.
- **CV inputs** (PITCH, LENGTH, TONE, DRIVE): the voltage is multiplied by the attenuverter above it (centre: no effect; right: positive; left: inverted), then added to the knob. With the attenuverter fully clockwise, **10 V sweeps the whole range** of the knob.

---

## 6. Stereo outputs

- **OUT L**: the complete kick, mono.
- **OUT R**: the same kick, with everything above 120 Hz delayed by 1.2 ms. The low end is identical on both sides (centred and solid); only the attack widens slightly.

For a mono kick, use OUT L only.

---

## 7. Setting ideas

- **Round house kick**: 808, PITCH 50 Hz, LENGTH 300 ms, SUSTAIN 40 %, ATTACK 50 %.
- **Long sub**: 808, PITCH 40 Hz, LENGTH 1 s, SUSTAIN 100 %, ATTACK 20 %, TONE 0 %.
- **Dry techno**: HYB, LENGTH 150 ms, SUSTAIN 10 %, ATTACK 80 %, DRIVE 40 %.
- **Metallic FM kick**: FM, TONE around 80 %, ATTACK 100 %.
- **Tuned kick**: V/OCT patched from the bass sequencer's pitch output.

---

## Appendix: 4ms MetaModule

Kick 4 works the same way on the MetaModule: same panel, same controls, same sound. A kick that has died out uses almost no CPU.
