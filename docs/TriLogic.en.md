# TRILOGIC — User Guide

**Module: TriLogic** · 18 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule))

<p align="center"><img src="img/TriLogic_panel.png" alt="TriLogic panel in VCV Rack" width="324"></p>

TriLogic combines **three LFOs with variable waveform** and an **analog logic section**. Each LFO covers, with a single knob, the whole range from very slow LFO (100 s per cycle) to audio (2 kHz). It has a single output, whose shape morphs continuously from sine to smooth random, and a level attenuator.

The logic section compares the LFOs in pairs, LFO 1 with LFO 2, then LFO 2 with LFO 3, and provides four combinations: AND, OR, XOR and MIX.

TriLogic is inspired by the **Halo** module by Vostok Instruments. It is an independent design, neither affiliated with nor endorsed by Vostok Instruments; the name is only mentioned to credit the inspiration.

TriLogic also derives from the Quad Logic LFO (NotTooClone). It no longer has the LO/HI switch or the fixed TRI/SQR outputs, and has three LFOs instead of four.

---

## 1. Quick start

1. Patch **OUT** of LFO 1 to a modulation destination: a filter cutoff, for example. By default, you get a 1 Hz sine, ±5 V.
2. Turn **FREQ**: the left half of the travel covers 0.01 to 1 Hz, and 20 Hz comes at three quarters.
3. Turn **SHAPE**: the waveform goes from sine to triangle, ramps, square, then random.
4. Set the amplitude with **LEVEL**.
5. Patch **AND** or **XOR** of the **LFO 1·2** row: these outputs combine LFO 1 and LFO 2. Set both LFOs to close frequencies to get slowly evolving patterns.

Default settings: FREQ at 1 Hz (orange mark), SHAPE on sine, LEVEL at maximum.

---

## 2. The panel

The panel has four bands:

- **LFO 1, LFO 2, LFO 3**: three identical rows, from left to right.
  - **FREQ**, the large knob surrounded by its Hz marks.
  - **SHAPE**, surrounded by the seven waveforms, each at the position where you get it.
  - The column of **CV inputs**: FREQ in cyan, SHAPE below it.
  - The **LEVEL** knob.
  - The **OUT output** in its orange frame, with its LED above it.
- **LOGIC**: eight outputs in two rows, LFO 1·2 and LFO 2·3. The columns give the operation: AND, OR, XOR, MIX.

Colour code: orange marks the titles, the outputs and the default frequency mark. Cyan marks the frequency input.

---

## 3. An LFO row

| Control | Role |
|---|---|
| **FREQ** (knob) | Frequency from 0.01 Hz to 2 kHz. Marks: 0.01 · 0.1 · **1 Hz** · 10 · 100 · 2k. Rack's tooltip shows the value in Hz, and you can also type it in. |
| **SHAPE** (knob) | Continuous morph between the seven waveforms drawn around the knob. The tooltip gives the name of the waveform, or the two neighbouring waveforms and the proportion between them. |
| **FREQ** (input, cyan) | Frequency CV in **1 V/oct**, added to the knob: +1 V doubles the frequency, −1 V halves it. |
| **SHAPE** (input) | Shape CV, added to the knob: **10 V covers the whole travel**, and 1 V is worth about 0.6 of a waveform. |
| **LEVEL** | Attenuator from 0 to 100 %. It acts on OUT, on the LED **and** on the signal sent to the logic section. |
| **OUT** + LED | Output ±5 V × LEVEL. The LED lights green for positive values and red for negative ones. |

### Frequency law

The knob curve favours LFO frequencies: three quarters of the travel stay below 20 Hz.

| Knob position | 0 | 25 % | 50 % | 70 % | 75 % | 85 % | 100 % |
|---|---|---|---|---|---|---|---|
| Frequency | 0.01 Hz (100 s) | 0.1 Hz (10 s) | 1 Hz | 10 Hz | 20 Hz | 100 Hz | 2 kHz |

With CV, the range extends from 0.001 Hz to 4 kHz. Beyond that, it is limited to a quarter of the sample rate.

Each FREQ input drives only its own LFO. You can therefore send OUT of one LFO into the FREQ input of another without the first one modulating itself.

### The seven waveforms and the SHAPE morph

The seven waveforms are spread at equal intervals over the travel, in the order of the glyphs on the panel, from bottom left to bottom right:

| Position | 0 % | 17 % | 33 % | 50 % | 67 % | 83 % | 100 % |
|---|---|---|---|---|---|---|---|
| Waveform | Sine | Triangle | Ramp up | Ramp down | Square | Stepped random | Smooth random |

Between two neighbouring waveforms, the transition is continuous. The sound never jumps when you turn the knob:

1. **Sine → Triangle**: crossfade.
2. **Triangle → Ramp up**: the peak slides toward the end of the cycle.
3. **Ramp up → Ramp down**: the peak moves back toward the start of the cycle, passing through the triangle again.
4. **Ramp down → Square**: the slope gets steeper until it becomes a pulse.
5. **Square → Stepped random**: crossfade. Stepped random is a sample & hold that draws a new value at each cycle.
6. **Stepped random → Smooth random**: the move from one value to the next gets longer until it takes the whole cycle.

All waveforms are in phase: minimum at the start of the cycle, maximum at mid-cycle. The square is high during the first half of the cycle. You can therefore change waveform without shifting the LFOs relative to one another.

At audio rate, steep edges (square, ramp drops, random jumps) last at least two samples, which limits aliasing. At LFO frequencies, they stay perfectly sharp.

---

## 4. LOGIC section

Two rows of four outputs:

- **LFO 1·2** row: A = LFO 1, B = LFO 2.
- **LFO 2·3** row: A = LFO 2, B = LFO 3.

LFO 2 therefore takes part in both rows.

| Output | Formula | Range (LEVEL at 100 %) |
|---|---|---|
| **AND** | minimum(A, B) | ±5 V |
| **OR** | maximum(A, B) | ±5 V |
| **XOR** | maximum − minimum (distance between A and B) | 0 to 10 V |
| **MIX** | average (A + B) / 2 | ±5 V |

A and B are the LFO signals **after LEVEL**, that is, exactly what comes out of their OUT jacks. LEVEL is therefore also used to set how much of each LFO goes into the logic. With LFO 1 at 100 % and LFO 2 at 30 %:

- MIX 1·2 is dominated by LFO 1;
- AND and OR cut LFO 1 with a reduced version of LFO 2.

What the operations do:

- With **two squares**, AND, OR and XOR behave like real logic gates. AND is high when both LFOs are high, OR when at least one is. XOR goes up to 10 V when they differ and drops to 0 V when they are equal.
- With **continuous waveforms** (sine, ramps, smooth random), you get "analog" combinations. AND always follows the lower of the two signals, OR the higher. XOR measures the distance between them and MIX averages them.
- The outputs are only computed if at least one jack of their row is patched.

---

## 5. Patch ideas

- **Slow modulation that never repeats**: set the three LFOs between 0.05 and 0.3 Hz, on different waveforms. Use **MIX 1·2** and **MIX 2·3** as two related but distinct modulations.
- **Polymetric rhythms**: put the three LFOs on square (SHAPE at 67 %), at frequencies in simple ratios, for example 1, 1.5 and 2 Hz. XOR 1·2 and AND 2·3 then produce gates.
- **Cross-modulation**: send OUT of LFO 2 into FREQ of LFO 1 and set the depth with LEVEL of LFO 2. If LFO 2 is on stepped random, the speed of LFO 1 changes at every cycle of LFO 2.
- **Evolving waveform**: send OUT of a very slow LFO 3 into the SHAPE input of LFO 1. LFO 1 then slowly goes through its seven waveforms.
- **Audio**: at 100 Hz or more, OUT becomes a variable-waveform oscillator. XOR and MIX of two slightly detuned LFOs give beating and ring-modulator-like timbres.

---

## 6. Technical notes

- Outputs: ±5 V × LEVEL; XOR: 0 to 10 V × LEVEL.
- Processing adapts to the patching: a waveform that feeds neither OUT, nor the LED, nor the logic is not computed. The phases always keep running, to preserve the relationships between LFOs.
- The **Initialize** menu item restores the default settings and resets the three phases to zero.
- For developers: the panel and positions are generated by `tools/TriLogic/make_panel.py`, the DSP is in `src/TriLogicDsp.hpp` and the tests in `tests/TriLogic_test.cpp`.

---

## Appendix: 4ms MetaModule

The module is identical on the MetaModule, with the same controls and the same behaviour. It has no context menu.
