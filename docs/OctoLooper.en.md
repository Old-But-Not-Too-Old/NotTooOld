# OCTOLOOPER — User Guide

**Module: OctoLooper** · 32 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · mono

<p align="center"><img src="img/OctoLooper_panel.png" alt="OctoLooper panel in VCV Rack" width="576"></p>

**OctoLooper** is an 8-track audio and CV looper module for **VCV Rack 2**. Each of the 8 channels operates independently with a pre-allocated loop buffer (**up to 120 seconds per track** — see [Maximum Loop Length](#maximum-loop-length)), variable playback speed (`-2.00x` to `+2.00x`), linear dry/wet mixing, trigger-controlled initial recording, and an End-of-Cycle (EOC) trigger output.

---

## Key Features

- **8 Independent Tracks:** Record, loop, overdub/replace, and modulate audio or control voltages (CV) independently across 8 channels.
- **Long Loops:** Up to `120 s` per track. Buffers are allocated when the module is loaded or when the sample rate changes, never inside the audio loop, which keeps CPU and latency predictable.
- **Overdub or Replace with DRY/WET:** While **Punch-In** is active, the track records the signal that comes out of the **DRY/WET** stage (the same signal you hear on **OUT**). `0%` replaces the loop with the input, `100%` leaves the loop untouched, and anything in between mixes the input with the existing loop.
- **RGB Record / Punch Feedback:** Each track's illuminated `REC` button shows its state at a glance:
  - **Dim Grey:** Empty buffer (no active loop), or a `CLEAR` fade-out in progress.
  - **Bright Red:** Initial recording (`FIRST RECORD`) or active `PUNCH IN`.
  - **Bright Green:** Normal loop playback (`PLAYING`).
- **Trigger Recording (`RECORD`):** Start and stop the first recording pass from an external trigger when the track is empty.
- **Variable Speed (`-2.00x` to `+2.00x`):** Forward and reverse playback with linear interpolation, with snap zones around `0.00x` (stop) and `1.00x` (unity speed). Default is `1.00x`.
- **Click-Free Transitions:** Short fades (about `2.7 ms` at 48 kHz) at the loop boundaries, at the start of the first recording, and when entering/leaving **Punch-In** help prevent clicks. **CLEAR** fades the loop out over `20 ms`.
- **Global Speed Reset:** One button glides every track's **SPEED** back to `1.00x` from wherever it is, linearly, over a time set from `0.1 s` to `60 s`. Touching a track's **SPEED** knob during the glide hands that track back to you.
- **End-of-Cycle (`EOC`) Trigger Output:** Emits a `10 V`, `1 ms` pulse each time the playhead wraps around the loop boundary, in forward or reverse playback.

---

## Panel Layout & Controls

OctoLooper occupies **32 HP** (`162.56 mm × 128.5 mm`). A header band at the top holds the module title and the global **SPEED RESET** controls. Below it, a label column on the left is followed by 8 identical vertical track columns (`1` through `8`).

### Global Controls (Header)

| Label | Type | Description |
| :--- | :--- | :--- |
| **RESET TIME** | Knob (`0.1 s` to `60 s`, default `2 s`) | Duration of the glide back to `1.00x` started by **RESET SPEED**. The scale is exponential, so short times are easy to set precisely. The value is read when **RESET SPEED** is pressed. |
| **RESET SPEED** | Illuminated Button | Glides the **SPEED** of all 8 tracks back to `1.00x`, linearly, from each track's current position, over the **RESET TIME** duration. The light stays on while at least one track is still gliding. |

### Per-Track Controls & Jacks (Top to Bottom)

| Label | Type | Description |
| :--- | :--- | :--- |
| **REC** | Illuminated Button (`RGB`) | Starts/stops the initial recording. Once a loop exists, toggles **Punch-In** on and off. Color reflects the track state (Grey = empty, Red = recording/punching, Green = playing). |
| **CLEAR** | Momentary Button | Erases the loop (the wet signal fades out over `20 ms`), returns the track to the empty state, and resets **SPEED** to `1.00x`. Has priority over recording and punch-in. |
| **SPEED** | Knob (`-2.00x` to `+2.00x`) | Sets playback speed and direction. `1.00x` is just before 3 o'clock, `0.00x` is at 12 o'clock, `-2.00x` is fully counter-clockwise (7 o'clock) and `+2.00x` fully clockwise (5 o'clock). Small snap zones hold the knob at exactly `0.00x` and `1.00x`. In VCV Rack, right-click the knob to type an exact value. |
| **DRY/WET** | Knob (`0%` to `100%`) | Blends the dry input (`0%`) with the loop playback (`100%`). Also controls what **Punch-In** records (see below). |
| **IN** | Audio / CV Input | Main signal input. Accepts audio or CV (pitch, modulation, envelopes). |
| **RECORD** | Trigger Input | Starts/stops the **first** recording pass while the track is empty or recording its first pass. Ignored once a loop exists. |
| **OUT** | Audio / CV Output | The `DRY/WET` mix, clamped to `±10 V`. |
| **EOC** | Trigger Output | `10 V`, `1 ms` pulse every time the playhead wraps past the start or end of the loop. |

---

## Maximum Loop Length

The maximum length is **`120 s` per track**, about `92 MB` of RAM for the 8 tracks at 48 kHz.

- Loops are stored as 16-bit samples, which is plenty for audio and for 1 V/oct CV (resolution of about `0.3 mV`). Signals beyond `±10 V` are clipped.
- Each OctoLooper instance in a patch uses its own set of buffers, so several instances multiply this figure.
- If the system cannot provide the full amount of memory, a track automatically gets a shorter maximum length (half, quarter, …) instead of failing. If a track cannot be allocated at all, it stays inactive.
- When the maximum length is reached during the first recording, the loop closes automatically and starts playing.
- Loops are **not saved** with the patch. They are lost when the patch is closed or reloaded, and also when the sample rate changes.

---

## Operating Workflows

### 1. Manual Recording & Loop Playback
1. Patch an audio or CV source into **IN**.
2. Press **REC** once to start the initial recording (**LED turns Red**). The loop length is the time you record, up to the maximum length of your build.
3. Press **REC** a second time to close the loop and start playback (**LED turns Green**).

> **Note:** During the first recording pass there is no loop to play back yet, so **OUT** carries only the dry signal: at `DRY/WET = 100%` you hear silence while recording. Set **DRY/WET** lower than `100%` if you want to monitor the input while recording.

### 2. Trigger-Controlled Recording (`RECORD`)
1. Make sure the track is **empty** (after loading the patch or after **CLEAR**).
2. Send a **first trigger** into **RECORD** to start recording (**LED turns Red**).
3. Send a **second trigger** into **RECORD** to stop recording, set the loop length and start playback (**LED turns Green**).
4. Once a loop exists (`PLAYING` or `PUNCH IN`), triggers on **RECORD** are ignored, so the loop cannot be interrupted by accident. Use the **REC** button for **Punch-In**.

The **REC** button and **RECORD** input can be mixed freely for the first pass (for example, start with the button and stop with a trigger).

### 3. Punch-In: Replace or Overdub (`REC` + `DRY/WET`)
1. While a loop is playing (**LED is Green**), press **REC** to enter **Punch-In** (**LED turns Red**).
2. While **Punch-In** is active, the track continuously writes into the loop at the playhead position. What is written is the signal at **OUT**, i.e. the **DRY/WET** mix of the input and the existing loop, so **DRY/WET** decides the result:

   | DRY/WET | Result of Punch-In |
   | :--- | :--- |
   | `0%` | **Replace:** the loop is overwritten with the input signal. |
   | between | **Overdub:** the input and the existing loop are crossfaded (for example at `50%`, half input and half existing loop). |
   | `100%` | **No change:** the loop is rewritten as it is. |

3. Press **REC** again to leave **Punch-In** (**LED returns to Green**). Short fades at entry and exit avoid clicks.

Things to know:

- The mix is a **crossfade, not a sum**: input and loop level are scaled down as you move the knob, so the loop level does not build up from pass to pass.
- You can move **DRY/WET** while punching in. Each pass writes whatever the knob was set to at that moment.
- Punch-In works at any speed, but when **SPEED** is not `1.00x` (or is stopped) the same loop position may be written several times in a row, so the mixing is applied repeatedly and the loop converges faster toward the input.

### 4. Varispeed, Reverse, and Freeze (`SPEED`)
- **Default (`1.00x`):** Normal forward speed. A small snap zone around `1.00x` makes it easy to return to unity speed.
- **Slowing down and stop (`1.00x` → `0.00x`):** Turning counter-clockwise reduces speed toward 12 o'clock, where a snap zone holds exactly `0.00x`. The playhead stops and **OUT** holds the single sample at that position (for audio this is a constant level, i.e. silence). No **EOC** pulses are emitted while stopped.
- **Reverse (`0.00x` → `-2.00x`):** Continuing counter-clockwise past 12 o'clock plays the loop backward, up to `-2.00x` at full travel.
- **Fast forward (`1.00x` → `+2.00x`):** Turning clockwise from `1.00x` speeds up forward playback, up to `+2.00x` at full travel.

### 5. Returning to Unity Speed (`RESET SPEED`)
1. Set **RESET TIME** to the glide duration you want (`0.1 s` for a near-instant return, up to `60 s` for a slow drift).
2. Press **RESET SPEED**. Every track whose **SPEED** is not already `1.00x` glides linearly to `1.00x` in exactly that time, whatever its starting value. A track at `-2.00x` travels further than one at `1.50x`, but both arrive at the same moment. The knobs move on screen as the glide runs, and the button light stays on until the last track arrives.
3. Moving a track's **SPEED** knob during the glide (or double-clicking it, typing a value, or pressing that track's **CLEAR**) stops the glide on **that track only**. Your manual setting wins and the other tracks keep gliding.
4. Pressing **RESET SPEED** again during a glide restarts it from the current positions, with the current **RESET TIME**.

> **Note:** During the glide, the snap zones of **SPEED** are bypassed so the speed change is perfectly smooth: a track starting in reverse passes through `0.00x` without pausing, and arrives at `1.00x` without a final jump.

### 6. Clearing a Track (`CLEAR`)
- Press **CLEAR** to erase the loop: the loop fades out over `20 ms` (the dry signal keeps passing through), then the **REC** LED returns to **Grey** and **SPEED** is reset to `1.00x`.
- During the first recording, or on an empty track, **CLEAR** resets the track immediately.
- **CLEAR** has priority over recording and punch-in. **REC** is ignored while the fade-out is running.

---

## Tips

- **CV looping:** Signals are stored without filtering, so you can record and speed-shift modulation CV, LFOs or stepped sequences like audio. Be aware that the loop boundary has a short fade (about `2.7 ms`) to `0 V` to avoid clicks. This is inaudible on audio, but on CV it creates a brief dip to `0 V` once per cycle. For CV, a loop length that ends on a clean boundary of your modulation (or a signal that is already near `0 V` at the boundary) works best.
- **Layering sounds:** Use **DRY/WET** between `20%` and `70%` while punching in to build up layers without erasing what is already in the loop. Use `0%` when you want to replace a section.
- **Clock-synced first recording:** Patch a clock or sequencer gate into **RECORD** of an empty track to start and stop the first recording in time with your patch. Because **RECORD** only acts on the first pass, it will not affect the loop afterwards.
- **Chaining tracks:** Patch the **EOC** output of one track to other modules (sequencers, envelopes, other **RECORD** inputs) to create polyrhythmic patterns from loops of different lengths. Note that an **EOC** pulse sent to **RECORD** of another track only has an effect while that track is empty or recording its first pass.
- **Performance and memory:** All buffers are allocated up front, when the module is loaded or when the sample rate changes, so CPU usage stays flat during performance and does not depend on the loop length. If you use several OctoLooper instances, keep the total RAM in mind (see [Maximum Loop Length](#maximum-loop-length)).

---

## Appendix: 4ms MetaModule

OctoLooper is designed for real-time stability on the MetaModule (ARM Cortex-A7). The panel and controls are the same as in VCV Rack; only the maximum loop length changes:

| Build | Max length per track | RAM for 8 tracks (48 kHz) |
| :--- | :--- | :--- |
| 4ms MetaModule | `60 s` | about `46 MB` |
| VCV Rack | `120 s` | about `92 MB` |

- The MetaModule has 512 MB of RAM shared with its firmware, other plugins and the patch. Each OctoLooper instance has its own buffers: with several instances, keep the total RAM in mind.
- All buffers are allocated up front: CPU usage stays flat during performance and does not depend on the loop length.
