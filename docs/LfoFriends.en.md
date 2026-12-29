# 8 LFO FRIENDS — User Guide

**Module: 8 LFO Friends** · 32 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono (channel 1 of each input)

<p align="center"><img src="img/LfoFriends_panel.png" alt="8 LFO Friends panel in VCV Rack" width="576"></p>

8 LFO Friends is a bank of eight independent low-frequency oscillators sharing a small set of global controls:
a clock input, a reset input, a global frequency modulation, a global waveform *curve*, and a global *phase spread*.
Each LFO has its own waveform morph, frequency (or clock ratio), level and offset, and two outputs (normal and inverted).

---

## 1. Panel overview

### Top section – global controls

| Control | Type | Description |
|---|---|---|
| **CLOCK** | Input (trigger) | Tempo clock. When a cable is patched, all LFOs switch to *clock mode* (see §3). |
| **RESET** | Input (trigger) | Restarts all LFOs at phase 0 (see §7). |
| **FREQ MODULATION – CV** | Input | Modulates the frequency (or ratio) of all 8 LFOs. |
| **FREQ MODULATION – ATVT** | Attenuverter | Scales the FREQ CV from −1 (inverted) through 0 (off) to +1 (full). |
| **CURVE** | Knob | Shapes the segments of ramp/triangle waveforms: logarithmic ← linear → exponential. |
| **CURVE – CV / ATVT** | Input / attenuverter | CV control of the curve amount. |
| **PHASE** | Knob | Phase shift between consecutive LFOs, 0 to 45°. |
| **PHASE – CV / ATVT** | Input / attenuverter | CV control of the phase shift amount. |

Each **ATVT** (attenuverter) knob has a small tick at its top marking the centre (zero) position, with **−** on the left and **+** on the right. At centre the CV has no effect. Turn right to apply it normally, turn left to apply it inverted. All three ATVT knobs default to **0**, so a freshly added module ignores its CV inputs until you turn them up.

### LFO section – 8 columns (numbered 1–8)

From top to bottom, each column has:

| Control | Description |
|---|---|
| **WAVE** | Continuous waveform morph (see §4). |
| **FREQ** | Frequency in Hz (no clock) or clock ratio (clock patched). |
| **OFFS** | Output offset, −5 V to +5 V. |
| **LVL** | Output level (attenuator), 0 to 1. |
| **OUT** | LFO output. |
| **INV** | Inverted LFO output (in the light frame, below OUT). |

---

## 2. Output signal

For each LFO:

```
OUT = (5 V × LVL × waveform) + OFFS
INV = −OUT
```

- With LVL = 1 and OFFS = 0, the output swings ±5 V.
- The maximum possible range is **−10 V to +10 V** (LVL = 1 with OFFS = ±5 V). The output can never exceed these limits, whatever the settings.
- INV is the exact negative of OUT, **offset included** (so an LFO with a +5 V offset gives −5 V on INV).

**Unipolar recipes**

| Wanted range | LVL | OFFS |
|---|---|---|
| 0 to +10 V | 1.0 | +5 V |
| 0 to +5 V | 0.5 | +2.5 V |
| −5 to +5 V (default) | 1.0 | 0 V |
| Small vibrato around a fixed voltage | 0.1 | 0 V (or any bias) |

---

## 3. Frequency: two modes

The mode is selected automatically by the **CLOCK** jack: nothing patched = free mode; cable patched = clock mode.

### 3.1 Free mode (no clock patched)

- The FREQ knob sets the frequency from **0.02 Hz to 400 Hz**, on an exponential scale (the knob centre is about 2.8 Hz).
- **FREQ MODULATION CV** follows **1 V/octave**, scaled by the ATVT: with ATVT at +1, +1 V doubles every LFO's frequency, −1 V halves it.
- Frequencies are internally capped at 2 kHz for safety.

### 3.2 Clock mode (clock patched)

- Send **one trigger per beat** (for example a 120 BPM clock). At ×1, an LFO completes **one cycle per clock pulse**.
- The FREQ knob then selects a **clock ratio** in 11 steps:

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Ratio | 1/32 | 1/16 | 1/8 | 1/4 | 1/2 | **1** | 2 | 4 | 8 | 16 | 32 |

  Fully left = slowest (divide by 32), centre = ×1, fully right = fastest (multiply by 32).

- **FREQ MODULATION CV** shifts the ratio selection: **1 V = 1 step** (scaled by the ATVT). Use it to sequence rhythmic divisions.
- **Tempo tracking:** the module measures the time between pulses and smooths small variations. A large tempo change (more than about +50 % or −34 %) is accepted immediately.
- **Phase locking:** the LFOs are re-synchronised on clock pulses. Multipliers restart on every pulse; dividers count pulses (for example ÷4 restarts every 4th pulse). LFOs therefore stay aligned with the beat instead of slowly drifting.
- **If the clock stops,** the LFOs keep running at the last measured tempo. Before the first two pulses have been received, the module assumes 120 BPM.
- Unpatching the cable returns to free mode.

---

## 4. Waveform morphing (WAVE)

The WAVE knob morphs continuously through five shapes. There is no square wave.

```
 0%        25%        50%        75%         100%
 Ramp down → Triangle → Ramp up → Sine → Smooth random
```

| Knob position | Result |
|---|---|
| 0 % (fully left) | Ramp down (falling saw) |
| 25 % | Triangle |
| 50 % | Ramp up (rising saw) |
| 50 – 75 % | Cross-fade from ramp up to sine |
| 75 % | Pure sine (default) |
| 75 – 100 % | Cross-fade from sine to smooth random |
| 100 % (fully right) | Pure smooth random |

From 0 to 50 % the three first shapes are a single triangle whose peak moves from the start of the cycle to its end, so the morph is smooth with no jumps.

**Smooth random:** at each cycle a new random target is drawn and the output glides toward it with an S-shaped interpolation. Each LFO has its own random sequence, so the 8 LFOs are uncorrelated. The sequence is the same every time the patch is loaded.

---

## 5. CURVE (global)

CURVE shapes the **rising and falling segments** of ramp-up, ramp-down and triangle waveforms (similar in spirit to the *Shape* control of Mutable Instruments Tides 2).

| CURVE position | Effect on each segment |
|---|---|
| Left (−) | **Logarithmic:** fast start, then flattens (rounded, "plucky" feel; triangle tops become round) |
| Centre | **Linear** |
| Right (+) | **Exponential:** slow start, then accelerates (pointed peaks on a triangle) |

- Both segments of a triangle are mirrored, so the shape stays symmetrical around the peak.
- CURVE does **not** affect the sine or smooth random parts of the morph.
- **CV:** the CURVE CV is multiplied by its ATVT and added to the knob. **5 V is full scale** (for example +5 V with ATVT at +1 moves the curve from centre to fully exponential). The total is limited to the knob's range.

---

## 6. PHASE (global)

PHASE offsets each LFO relative to the previous one, from **0° to 45°** per step.

- LFO 1 is the reference (offset 0°).
- LFO *n* is shifted by **(n − 1) × PHASE**. At maximum, LFO 8 is shifted by 7 × 45° = 315°.
- The shift is added to each LFO's own phase. It is most meaningful when LFOs share the same frequency or ratio, producing travelling or "wave-like" patterns across the bank.
- For smooth random, the phase moves the moment when a new random value is drawn.
- **CV:** the PHASE CV is multiplied by its ATVT and added to the knob. **10 V is full scale.**

---

## 7. RESET

- A rising edge (about 2 V; the trigger re-arms below 0.1 V) sets **all LFO phases to 0**, plus their phase spread offset.
- In clock mode, the divider counters are also reset, so every division restarts together.
- Smooth random does not jump: it starts gliding from its current value toward a new target.
- If a clock pulse and a reset arrive at the same time, the reset wins.

---

## 8. Workflow and patch ideas

### Quick start
1. Add the module. All LFOs run free at about 2.8 Hz with a sine wave and a ±5 V output.
2. Patch an LFO's **OUT** to a destination (filter cutoff, VCA, pan…).
3. Set **LVL** for the modulation depth and **OFFS** to centre the modulation around the value you want.
4. Choose the shape with **WAVE** and the speed with **FREQ**.

### Tempo-synced modulation bank
1. Patch your master clock (one pulse per beat) into **CLOCK**.
2. Set each LFO's **FREQ** to a different ratio (for example ÷4, ÷2, ×1, ×2…) for polyrhythmic movement locked to the tempo.
3. Patch the clock reset or "start" trigger into **RESET** so the pattern restarts with your sequence.

### Rolling phase cascade
1. Set all 8 FREQ knobs to the same value.
2. Raise **PHASE** to spread the LFOs from 0 to 315°. Use the 8 outputs on 8 parameters (or the 8 channels of a mixer/panner) to create motion travelling across the bank.
3. Modulate PHASE with a slow CV (ATVT raised) for a breathing, evolving cascade.

### Evolving curves
- Set WAVE around 25 % (triangle) or 0/50 % (ramps) and sweep **CURVE** to morph from rounded to spiky, or use a slow LFO on **CURVE CV**.

### Slow drifting randomness
- Set WAVE to 100 %, FREQ low (free mode, 0.02–0.2 Hz) for slowly wandering, uncorrelated CVs on all 8 channels.

### Clock-division sequencing
- In clock mode, patch a sequencer or stepped CV into **FREQ MODULATION CV** (ATVT at +1): each volt moves every LFO one ratio step.

### Inverted pairs
- Use **OUT** and **INV** of the same LFO on two parameters that should move in opposition (for example filter cutoff up while resonance goes down, or left/right panning).

---

## 9. Technical notes and limitations

- **CPU-friendly design:** knob and CV values are read about every 16 samples (≈3 kHz at 48 kHz). This is fine for LFO-rate modulation but means **audio-rate frequency modulation is not supported**. The waveforms are computed with cheap approximations (parabolic sine, rational curve function), and only the waveforms involved in the current morph are calculated.
- **Aliasing:** ramps and steep exponential curves at high frequencies (hundreds of Hz) can alias slightly. This is intentional to save CPU, and usually irrelevant for modulation use.
- **FREQ knob display:** the FREQ knob value is shown as a plain 0–1 number in both modes. Refer to §3 for the actual frequency or ratio.
- **Monophonic inputs:** only the first channel of polyphonic cables is read.
- **No LEDs / displays:** none, to preserve CPU.

---

## 10. Specifications

| Item | Value |
|---|---|
| Number of LFOs | 8 |
| Free-mode frequency | 0.02 Hz – 400 Hz (exponential), 1 V/oct CV |
| Clock ratios | 1/32, 1/16, 1/8, 1/4, 1/2, 1, 2, 4, 8, 16, 32 |
| Waveforms | Ramp down, triangle, ramp up, sine, smooth random (continuous morph, no square) |
| Output range | −10 V to +10 V maximum (default ±5 V) |
| Output formula | OUT = 5 V × LVL × wave + OFFS; INV = −OUT |
| Offset range | −5 V to +5 V |
| Level range | 0 to 1 |
| Phase spread | 0° – 45° per LFO (up to 315° on LFO 8) |
| CV scaling | FREQ: 1 V/oct (free) or 1 V/step (clock); CURVE: 5 V = full; PHASE: 10 V = full |
| Trigger thresholds | Low 0.1 V / High 2 V (Schmitt) |
| Width | 32 HP |

---

## Appendix: 4ms MetaModule

- The module is identical on the MetaModule: same panel, same controls, same behaviour.
- It has no LEDs or displays, which saves CPU and keeps the MetaModule screen readable.
