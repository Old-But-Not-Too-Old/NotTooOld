# MIX MATRIX 8x4 — User Guide

**Module: Mix Matrix 8x4** · 26 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo

<p align="center"><img src="img/MixMatrix8x4_panel.png" alt="Mix Matrix 8x4 panel in VCV Rack" width="468"></p>

Mix Matrix 8x4 is an eight-channel **mixer**: four **stereo** channels and four **mono** channels, mixed down to a **stereo master output**. Each channel also has **three stereo auxiliary sends**, taken before the fader, to feed effects (reverb, delay…) or build submixes.

Each channel has its own input gain, pan, mute and solo buttons, fader and level meter.

---

## 1. Quick start

1. Patch your sources: stereo into the **L** and **R** inputs of channels 1 to 4, mono into the **IN** input of channels 5 to 8.
2. Patch the **MASTER OUT L** and **R** outputs to your audio interface.
3. Set each channel's level with its **fader** and place it with **PAN**.
4. To add reverb: patch the outputs of send **1** (top of the orange column) into a reverb's input, bring the reverb's output back into a free stereo channel, and set how much reverb each channel gets with its **orange** knob.

At first, gain, faders and master are at 0 dB, PAN is centred, and the three sends are closed.

---

## 2. The panel

**The eight channels** (columns 1 to 8, STEREO then MONO), from top to bottom:

- the inputs: **L** and **R** (channels 1 to 4) or **IN** (channels 5 to 8);
- **GAIN**: the input gain;
- three coloured knobs: the sends to **1** (orange), **2** (cyan) and **3** (magenta);
- **PAN**;
- **M** (mute, red) and **S** (solo, yellow);
- the channel's **fader** and level meter.

**The SENDS section** (right, three coloured columns): for each send, the **L** and **R** outputs, the send's overall level knob and its meter.

**MASTER OUT**: the overall level knob, the L and R meters, and the **L** and **R** outputs.

---

## 3. A channel

| Control | Range | Default | Role |
|---|---|---|---|
| **GAIN** | −∞ to +12 dB | 0 dB | Input gain, before everything else. Brings up a quiet source or tames a loud one. |
| **Send 1, 2, 3** | −∞ to +3 dB | closed | How much of the channel goes to each send. |
| **PAN** | left ↔ right | centre | Stereo channels: **balance** (to the left, the right side goes down; the left side stays at its level). Mono channels: **constant-power pan** (−3 dB on each side at the centre). |
| **M** | on / off | off | Mutes the channel, including its sends. |
| **S** | on / off | off | Solo: as soon as at least one channel is soloed, only the soloed channels are heard. Mute wins over solo. |
| **Fader** | −∞ to +6 dB | 0 dB | Level of the channel in the master. |

**Inputs**: on a stereo channel, if only one of the two inputs is patched, its signal goes to both sides (a mono source on a stereo channel). A polyphonic cable is summed into a single signal. A channel with no input patched is not processed.

**Signal order**: input → GAIN → mute / solo → sends → PAN → fader → master. The sends are therefore **pre-fader**: lowering a channel's fader does not change what it sends to the reverb.

---

## 4. The sends

Each send sums, in stereo, what the eight channels send to it. A stereo channel sends its L and R sides separately; a mono channel sends the same signal to both sides (PAN does not affect the sends).

The send's level knob (−∞ to +3 dB, default 0 dB) sets its output. A send with no output patched is not processed.

Typical use: send → input of an effect set to 100 % wet → effect return on a free stereo channel. Each source's amount of effect is set with its send knobs, the overall effect level with the return channel's fader.

---

## 5. The master

The master level knob goes from −∞ to +3 dB (default 0 dB). The master outputs and the send outputs go through a **soft limiter**: above about 5 V, the signal is progressively compressed and never exceeds 9 V. It prevents harsh clipping, but a mix that hits it often is too loud: lower the faders or the master.

---

## 6. Level meters

Each meter has 8 LEDs. **0 dB is 5 V**, the usual level of an audio signal in Rack.

| LED | Threshold |
|---|---|
| red (top) | 0 dB (5 V) |
| yellow | −3 and −6 dB |
| green | −12, −18, −24, −36, −48 dB |

- Channel meter: after the fader and PAN.
- Send meter: on the send output.
- Master meters: before the limiter. If the red LED lights up often, the limiter is working.

---

## 7. Usage ideas

- **Live mix**: drums and bass on the mono channels, stereo synths on channels 1 to 3, reverb return on channel 4.
- **Three effects**: send 1 to a reverb, send 2 to a delay, send 3 to a parallel saturation.
- **Monitor mix**: send 3 as a headphone output, with its own balance of each channel, independent of the faders.
- **Submix**: send a few channels to one send to process them together (bus compression), then bring the result back on a channel.

---

## Appendix: 4ms MetaModule

Mix Matrix 8x4 works the same way on the MetaModule: same panel, same controls. Unpatched channels and sends are not processed: on the MetaModule, only patch what you need.
