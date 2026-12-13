# PAN — User Guide

**Module: PAN** · 16 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule))

<p align="center"><img src="img/Pan_panel.png" alt="PAN panel in VCV Rack" width="288"></p>

PAN is a **four-channel stereo mixer**. Each channel takes two signals, A and B, moves from one to the other with **X-FADE**, then places the result in the stereo image with **PAN**. The four channels are summed to a **stereo L / R output**.

Both controls of each channel have their own CV input, so PAN is just as useful for mixing audio as for moving sounds around the stereo field or blending modulations together.

PAN is inspired by the **X-PAN** module by Make Noise. It is an independent design, neither affiliated with nor endorsed by Make Noise; the name is only mentioned to credit the inspiration.

---

## 1. Quick start

1. Patch a signal into input **A** of channel 1, and **OUT L** / **OUT R** to your mixer or audio interface.
2. Turn **PAN**: the sound moves from left to right.
3. Patch a second signal into **B** and turn **X-FADE**: you move gradually from A to B.
4. Patch an LFO into the **CV** input below PAN: the sound moves on its own.

Default settings: X-FADE in the middle (half A, half B), PAN at the centre (orange marks).

---

## 2. The panel

- **Channels 1 to 4**: four identical columns, from top to bottom:
  - inputs **A** and **B**;
  - **X-FADE** (from A to B) and its **CV** input;
  - **PAN** (from L to R), the large knob, and its **CV** input.
- **MIX**: the **OUT L** and **OUT R** outputs in their orange frame, each with its LED above it.

Colour code: orange marks the titles, the outputs and the default position of the knobs. Cyan marks the CV inputs.

---

## 3. How it works

### X-FADE
**Linear** crossfade: fully left, only A passes; fully right, only B; in the middle, the average of both. An unpatched input reads 0 V, so with A alone, X-FADE acts as an attenuator (full level on the left, silence on the right).

### PAN
**Constant-power** panning: at the centre, each side receives the signal at −3 dB, and the perceived level stays the same across the whole travel. Fully left, the signal comes out on L only.

### CV inputs
The voltage is **added** to the knob position: **8 V = full travel**. With the knob fully left, a 0 to 8 V CV sweeps the whole range; with the knob at the centre, ±4 V is enough to go from one end to the other. The result is limited to both ends.

### Outputs and LEDs
The four channels are summed with no saturation and no filtering: PAN is DC-coupled and can process CV. If several strong signals add up, the output can exceed ±10 V: turn the sources down in that case.

The LED of each output lights **green** according to the level (full brightness at 5 V peak) and turns **red** above 10 V peak.

A channel with neither A nor B patched is not computed.

---

## 4. Ideas

- **4-channel stereo mixer**: one source per channel on A, X-FADE fully left, PAN to place each source.
- **8-input mono mixer**: A and B on every channel, X-FADE in the middle.
- **Auto-pan**: a slow LFO on the PAN CV, knob at the centre, ±4 V amplitude.
- **Timbre morphing**: two outputs of an oscillator (sine and saw) on A and B, an envelope on the X-FADE CV.
- **Modulation blending**: two LFOs on A and B, OUT L used as a CV. PAN fully left to get the signal at full amplitude.

---

## Appendix: 4ms MetaModule

PAN works the same way on the MetaModule: same panel, same controls and same CV inputs.
