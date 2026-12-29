# DUET — User Guide

**Module: Duet** · 16 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/Duet_panel.png" alt="Duet panel in VCV Rack" width="288"></p>

Duet is a **dual digital VCO**. Its two sections, OSC 1 and OSC 2, are identical and each offers 20 synthesis algorithms.

The principle is simple: in each section, you choose an algorithm with **ALGO**, then shape the sound with a single knob, **PARAM**. The rest is classic: octave, tuning, sync.

The variety comes from the **interactions between the two sections**, and they need no cable:

- the PARAM input of each section receives the output of the other;
- OSC 2 syncs to OSC 1 (as soon as its SYNC switch is not on OFF);
- OSC 2 follows the note of OSC 1.

Opening an attenuverter is all it takes for one oscillator to modulate the other.

---

## 1. Quick start

1. Patch **OUT 1** (or **MIX**) to your mixer, through a VCA if needed. You hear OSC 1 in Saw/Tri at C4.
2. Patch a sequencer or a keyboard into **V/OCT 1**. OSC 2 follows the same note, because V/OCT 2 is normalled to V/OCT 1.
3. Turn **ALGO 1** to go through the 20 algorithms, then **PARAM 1** to change the timbre.
4. Listen to **MIX**: OSC 2 plays a sine one octave higher.
5. Open **CV AMT 1**, the attenuverter above the PARAM 1 jack. OSC 2 then modulates the timbre of OSC 1, with no cable.

Default settings:

- OSC 1 in Saw/Tri, OSC 2 in Sine one octave higher (OCT 2 on +1);
- PARAM at 50 %, TUNE and attenuverters at the centre;
- sync on OFF.

---

## 2. The panel

The two sections are mirrored: OSC 1 on the left, OSC 2 on the right. Shared controls and jacks are at the bottom.

### 2.1 A section (OSC 1 or OSC 2)

| Element | Role |
|---|---|
| **ALGO** (stepped knob) | Algorithm selection, 20 positions. The tooltip shows its name. |
| **PARAM** (large orange knob) | The algorithm's parameter, 0 to 100 %. Its effect is described in §3. |
| **OCT** (stepped knob) | Octave, from −4 to +4. At the centre, 0 V gives C4. |
| **TUNE** | Continuous tuning over ±½ octave (±6 semitones) around the selected octave. At the centre, the octave is exact. |
| **SYNC** (3-position switch) | **OFF** (down), **HARD** or **SOFT** (up), see §7. The source is printed next to it: **SYNC FROM SYNC IN** for OSC 1, **SYNC FROM OSC 1** for OSC 2. |
| **SYNC LED** | Flashes at every sync event received (if SYNC is not on OFF). |

### 2.2 Shared row

| Element | Role |
|---|---|
| **CV AMT** (left, on the PARAM 1 jack) | Attenuverter of the PARAM 1 CV, from −100 % to +100 %. At 100 %, ±5 V moves PARAM by ±50 %. |
| **FM MODE** | Role of the FM input: **TZ** (down), **LIN** or **VCA** (up). See §6. |
| **FM AMT** | Attenuverter of the FM input (OSC 1 only). |
| **CV AMT** (right, on the PARAM 2 jack) | Attenuverter of the PARAM 2 CV. |

Each attenuverter sits just above its jack. At the centre, it lets no CV through. On the left, the CV is inverted.

### 2.3 Inputs and outputs

8 inputs, from left to right: **V/OCT 1, PARAM 1, ALGO 1, FM, SYNC, ALGO 2, PARAM 2, V/OCT 2**.
The internal links are printed in small type under the jacks: "OUT 2", "> OSC 1", "OUT 1", "V/OCT 1" (§8).

4 outputs, on an inverted background: **OUT 1, SUB, MIX, OUT 2**. OUT 1, SUB and OUT 2 have an LED (§9).

---

## 3. The 20 algorithms

| # | Algorithm | What PARAM does (0 → 100 %) |
|---|---|---|
| 1 | **Saw/Tri** | Triangle → saw. |
| 2 | **Sine** | Symmetry. At 50 %, pure sine; toward the ends, steep rise or fall ("soft saw"). |
| 3 | **Square/Pulse** | Duty cycle, from 50 % (square) to 5 % (thin pulse). |
| 4 | **Quad saw** | 4 saws at the same frequency, phase-shifted. At 0, a single, louder saw. Toward 100 %, each saw is shifted by ¼ cycle: hollow sound. Modulating PARAM gives a PWM-like effect on saws. |
| 5 | **Additive odd** | Odd harmonics 1, 3, 5… 13 (7 sines). PARAM adds the partials one by one, from sine toward square. |
| 6 | **Additive even** | Fundamental + even harmonics 2, 4… 12: stacked octaves, organ sound. |
| 7 | **Additive all** | Harmonics 1 to 7: from sine toward saw. |
| 8 | **Unison square** | 3 detuned squares, from 0 to ±30 cents. The law is quadratic: the start of the travel is fine. |
| 9 | **Unison saw** | 5 detuned saws, same law: "supersaw" sound. |
| 10 | **Crush saw** | Saw reduced in number of levels, from 24 to 3. |
| 11 | **Crush sine** | Sine reduced in number of levels, from 24 to 3. |
| 12 | **Sync square** | Square hard-synced to a hidden master oscillator. PARAM sets the slave / master ratio, from 1 to 8: the typical sync sweep. |
| 13 | **Sync pulse** | Like 12, with a 25 % pulse. |
| 14 | **Sync saw** | Like 12, with a saw. |
| 15 | **Sync tri** | Triangle in soft sync (direction reversal), ratio 1 → 8: softer. |
| 16 | **Sync sine** | Sine in soft sync, ratio 1 → 8. |
| 17 | **Ring** | Two multiplied sines. PARAM sets the ratio of the 2nd sine, from 0.5 to 8: metallic sounds, bells. |
| 18 | **Noise LP** | White noise into a resonant low-pass. PARAM sets the resonance, from 0 to almost self-oscillation. |
| 19 | **Noise BP** | Noise into a band-pass. PARAM sets the width, from 4 octaves to 1/12 octave. |
| 20 | **Noise reso** | Noise into a resonator, Q from 2 to 500: "tuned" noise, whistles. |

Notes:

- **The noises are playable.** The pitch (V/OCT, OCT, TUNE) sets the cutoff frequency. With Noise reso and PARAM around 90 %, you can play whistled melodies. Sync does not act on the noises.
- **Self-sync (12 to 16)**: the ratio stays constant when the note changes, so the timbre tracks the keyboard.
- **Even level**: all algorithms come out at roughly the same level (3.2 V RMS ± 2 dB at PARAM 50 %). Changing ALGO does not make the volume jump. The additive algorithms, Quad saw and the noises also compensate for PARAM.
- **Click-free change**: changing ALGO or SYNC goes through a 5 ms fade.

---

## 4. Choosing the algorithm by CV (ALGO 1 and ALGO 2 inputs)

The voltage **offsets** the algorithm selected on the knob:

- **0.5 V per algorithm**: +1 V moves forward by two algorithms, −0.5 V back by one;
- at 0 V, the knob position plays;
- **the list is circular**: after 20 comes 1. A ramp or a slow LFO goes through the whole list without hitting an end;
- a small hysteresis prevents a noisy CV from hesitating between two algorithms;
- the change is click-free.

The input is meant for changing timbre rhythmically (sequencer, S&H), not for audio-rate modulation. PARAM keeps its value from one algorithm to the next.

The tooltip of the ALGO knob shows the knob position. To find out what is really playing (knob + CV), hover over the ALGO jack: it shows "Playing: …".

---

## 5. Tuning

- 0 V = **C4** (261.63 Hz) with OCT on 0 and TUNE at the centre.
- **OCT** moves in octaves, from −4 to +4. **TUNE** covers ±6 semitones continuously: fifth, fourth, or slight detune around unison.
- **An unpatched V/OCT 2 receives V/OCT 1**: OSC 2 follows the note of OSC 1, with its own OCT and its own TUNE. The interval between the two oscillators is therefore set with OCT 2 and TUNE 2.
- By default, OSC 2 is one octave above OSC 1.

---

## 6. FM (FM input, OSC 1)

The **FM** input and the **FM AMT** attenuverter act on OSC 1. **FM MODE** chooses their role:

| Position | Effect |
|---|---|
| **TZ** (down) | Linear **through-zero** FM. The frequency of OSC 1 is multiplied by (1 + I × v/5), with I from 0 to 4 depending on FM AMT. Below zero, the waveform is read backwards. The timbre stays stable across the whole keyboard: this is the FM of bell sounds and metallic basses. On the noises, it modulates the cutoff. |
| **LIN** | Light exponential FM, ±1 octave at most for ±5 V: vibrato, gentle modulations. |
| **VCA** (up) | The input sets the level of OSC 1: 0 to 5 V gives 0 to 100 %, FM AMT included. **With no cable, the VCA is open.** |

For FM between the two sections, patch **OUT 2** into **FM**, set OSC 2 to Sine and open FM AMT. OCT 2 and TUNE 2 give the harmonic ratios (OSC 2 at +1 oct, +1 oct + a fifth with TUNE 2 on +7 semitones… beyond +6, go to the next octave and lower TUNE).

---

## 7. Sync

Each section has its own SYNC switch, with a fixed source:

- **OSC 1 ← SYNC input.** With no cable in SYNC, OSC 1's SYNC switch has no effect. The threshold is 1.5 V; the input re-arms below 0.1 V.
- **OSC 2 ← OSC 1**, always, whether or not the SYNC input is patched. OSC 2 syncs to every cycle of OSC 1: it takes the pitch of OSC 1, and its own tuning (OCT 2, TUNE 2) sets the timbre.
- **Cascade**: if OSC 1 is itself hard-synced to the SYNC input, each reset of OSC 1 also resyncs OSC 2.

| Position | Effect |
|---|---|
| **OFF** (down) | no sync |
| **HARD** | **Hard sync**: the phase restarts from zero at every event |
| **SOFT** (up) | **Soft sync**: the playback direction reverses at every event. Softer than hard sync. |

---

## 8. Internal links: playing without cables

These connections link the sections. They stay active when the outputs are patched.

| Jack or control | Receives | Effect |
|---|---|---|
| **PARAM 1** (unpatched jack) | **OUT 2** | Open CV AMT 1: OSC 2 modulates the timbre of OSC 1, at audio rate (waveform FM, complex timbres). With OSC 2 very low (OCT 2 on −4), the modulation becomes a slower beating. |
| **PARAM 2** (unpatched jack) | **OUT 1** | The same in the other direction. Both at once create a cross-modulation that can become chaotic. |
| **SYNC 2** (always) | **OSC 1** | Set SYNC 2 to HARD: OSC 2 syncs to OSC 1. Raise OCT 2 / TUNE 2 for the classic sync sweep. |
| **V/OCT 2** (unpatched jack) | **V/OCT 1** | OSC 2 follows the note of OSC 1. |

### Patch ideas

- **Classic sync**: OSC 2 in Saw/Tri at 100 %, SYNC 2 on HARD, OSC 1 playing the note. Modulate TUNE 2 for the sync scream. Listen to OUT 2.
- **Animated timbre**: a slow external LFO into PARAM 1, or OSC 2 very low (OCT 2 on −4) with CV AMT 1 half open. Try it with Quad saw, Unison saw or Additive.
- **Thick unison**: both sections in Unison saw, TUNE 2 slightly offset, listen to MIX.
- **Two voices**: one sequence into V/OCT 1, another into V/OCT 2: two independent oscillators.
- **Melodic noise**: OSC 1 in Noise reso, PARAM around 90 %, a sequence on V/OCT 1.

---

## 9. Outputs, levels and LEDs

| Output | Signal |
|---|---|
| **OUT 1, OUT 2** | About ±5 V peak (≈ 3.2 V RMS); squares are brought down to ±3.5 V so they do not sound louder. |
| **SUB** | Square one octave below OSC 1, ±5 V. |
| **MIX** | (OUT 1 + OUT 2) / 2. |

- A soft limiter acts above 8 V. No output exceeds ±10 V, even with extreme FM or cross-modulation.
- The outputs have 2 samples of delay, the price of anti-aliasing. This is inaudible, and SUB is delayed by the same amount to stay aligned.
- **OUT 1 / OUT 2 LEDs**: two-colour, they follow the signal (green = positive, red = negative).
- **SUB LED**: follows the square.
- **SYNC LED** of each section: flashes at every sync event received. For OSC 2 with SYNC on HARD or SOFT, it stays lit continuously, since OSC 1 sends it an event at every cycle.

---

## 10. Context menu

A single convenience setting: **Fixed random seed**.

- Checked, the random generator always restarts from the same seed. The noises and the starting phases of the unisons are identical every time the patch is loaded.
- Unchecked (default), each instance has its own seed.
- The setting is saved in the patch.

**Randomize** (Rack menu) randomises ALGO, PARAM, SYNC, FM MODE and the attenuverters. It does not touch OCT or TUNE: the timbre changes without detuning the module.

---

## 11. Troubleshooting

| Symptom | Likely cause |
|---|---|
| OSC 1 silent | FM MODE on VCA with a cable in FM, and FM AMT at the centre or the voltage at 0 V. |
| CV AMT open but nothing happens | The added CV pushes PARAM, already at its end stop; bring PARAM back toward 50 %. |
| The PARAM ← OUT normalling has no effect | The CV AMT attenuverter is at the centre. A cable in the PARAM jack also breaks the normalling. |
| OSC 2 does not follow the note of OSC 1 | A cable is patched into V/OCT 2. |
| OSC 1's SYNC does nothing | Nothing is patched into the SYNC input: OSC 1 only syncs to it. |
| Sync does nothing | SYNC switch on OFF, noise algorithm, or exact integer frequency ratio (the slave is already in phase). |
| OSC 2 sounds at the pitch of OSC 1 despite OCT 2 | SYNC 2 is on HARD or SOFT: OSC 2 is synced to OSC 1. |
| ALGO does not play what the knob shows | A voltage is present on the ALGO input. The jack shows the algorithm being played ("Playing: …"). |
| Polyphonic input | Duet is mono: only channel 1 is used. |

---

## Appendix: 4ms MetaModule

- The module is identical in Rack and on the MetaModule: same panel, no menu needed for the sound.
- The screen shows the algorithm name, the octave, the tuning in semitones and the SYNC position.
- The worst case for CPU is Unison saw on both sections.
