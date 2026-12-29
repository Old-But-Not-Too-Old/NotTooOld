# OCTOLOOPER ST — User Guide

**Module: OctoLooper ST** · 32 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · 4 stereo + 4 mono tracks

<p align="center"><img src="img/OctoLooper_ST_panel.png" alt="OctoLooper ST panel in VCV Rack" width="576"></p>

**OctoLooper ST** is the stereo version of [OctoLooper](OctoLooper.md): an 8-track audio and CV looper for **VCV Rack 2**, in which **tracks 1 to 4 can record and play stereo loops**. Tracks 5 to 8 are mono, exactly as on OctoLooper.

Everything else is shared with OctoLooper: per-track **REC** / **CLEAR**, variable speed (`-2.00x` to `+2.00x`), **DRY/WET** overdub/replace, trigger-controlled first recording, **EOC** output, and the global **RESET SPEED** glide.

---

## Key Features

- **4 Stereo + 4 Mono Tracks:** Tracks 1–4 have **L** and **R** jacks on **IN** and **OUT**. Each of them switches to stereo automatically when both inputs are patched, and behaves as a mono track otherwise. Tracks 5–8 have one **IN** and one **OUT**.
- **Phase-Locked Stereo:** On a stereo track, L and R share the same playhead, speed, state and fades, so the two sides of a loop can never drift apart, even at varispeed or in reverse.
- **Long Loops:** Up to `120 s` per track (see [Maximum Loop Length & Memory](#maximum-loop-length--memory)).
- **Overdub or Replace with DRY/WET:** While **Punch-In** is active, the track records the **DRY/WET** mix (what you hear on **OUT**): `0%` replaces, `100%` leaves the loop untouched, anything in between overdubs. On a stereo loop, L and R are processed the same way.
- **RGB Record / Punch Feedback:** Grey = empty (or clearing), Red = first recording or Punch-In, Green = playing.
- **Variable Speed (`-2.00x` to `+2.00x`):** Forward and reverse playback with linear interpolation and snap zones at `0.00x` and `1.00x`.
- **Global Speed Reset:** One button glides the **SPEED** of all 8 tracks back to `1.00x`, linearly, over `0.1 s` to `60 s`. Touching a track's **SPEED** during the glide hands that track back to you.
- **Click-Free Transitions:** Short fades (about `2.7 ms` at 48 kHz) at loop boundaries, at the start of the first recording and around Punch-In; **CLEAR** fades out over `20 ms`.
- **End-of-Cycle (`EOC`) Trigger Output:** `10 V`, `1 ms` pulse each time the playhead wraps around the loop.

---

## Panel Layout & Controls

OctoLooper ST occupies **32 HP** (`162.56 mm × 128.5 mm`). A header band at the top holds the module title and the global **RESET SPEED** controls. Below it, a label column on the left is followed by 8 track columns (`1` through `8`). In columns 1–4, the **IN** and **OUT** rows have two jacks each, marked **L** (left) and **R** (right).

### Global Controls (Header)

| Label | Type | Description |
| :--- | :--- | :--- |
| **RESET TIME** | Knob (`0.1 s` to `60 s`, default `2 s`) | Duration of the glide back to `1.00x` started by **RESET SPEED**. The scale is exponential, so short times are easy to set precisely. The value is read when **RESET SPEED** is pressed. |
| **RESET SPEED** | Illuminated Button | Glides the **SPEED** of all 8 tracks back to `1.00x`, linearly, from each track's current position, over the **RESET TIME** duration. The light stays on while at least one track is still gliding. |

### Per-Track Controls & Jacks (Top to Bottom)

| Label | Type | Description |
| :--- | :--- | :--- |
| **REC** | Illuminated Button (`RGB`) | Starts/stops the initial recording. Once a loop exists, toggles **Punch-In** on and off. |
| **CLEAR** | Momentary Button | Erases the loop (fade-out over `20 ms`), returns the track to the empty state and resets **SPEED** to `1.00x`. On tracks 1–4 it also releases the mono/stereo choice (see below). |
| **SPEED** | Knob (`-2.00x` to `+2.00x`) | Playback speed and direction. `0.00x` at 12 o'clock, `1.00x` just before 3 o'clock, with small snap zones at both. In VCV Rack, right-click to type an exact value. |
| **DRY/WET** | Knob (`0%` to `100%`) | Blends the dry input (`0%`) with the loop (`100%`). Also sets what **Punch-In** records. |
| **IN** | Input — tracks 1–4: **L** and **R** / tracks 5–8: single jack | Audio or CV. On tracks 1–4, patch **L** only (or **R** only) for mono, both for stereo. |
| **RECORD** | Trigger Input | Starts/stops the **first** recording pass while the track is empty. Ignored once a loop exists. |
| **OUT** | Output — tracks 1–4: **L** and **R** / tracks 5–8: single jack | The `DRY/WET` mix, clamped to `±10 V`. On a mono loop, **L** and **R** carry the same signal. |
| **EOC** | Trigger Output | `10 V`, `1 ms` pulse every time the playhead wraps past the start or end of the loop. |

---

## Mono or Stereo? (Tracks 1–4)

A track's mode is decided **when its first recording starts**, then kept for as long as the loop exists:

| Inputs patched when recording starts | Loop recorded as | What comes out |
| :--- | :--- | :--- |
| **L** and **R** | **Stereo** | **OUT L** plays the left side, **OUT R** the right side. |
| **L** only | Mono (from L) | The same mono signal on **OUT L** and **OUT R**. |
| **R** only | Mono (from R) | The same mono signal on **OUT L** and **OUT R**. |
| none | Mono (silence) | Silence on both outputs. |

What happens if you change the patching later:

- **While the track is empty**, it follows the inputs live: with both inputs patched, the dry signal passes through in stereo; otherwise it passes through in mono.
- **Mono loop, then you patch the second input:** the loop stays mono until you **CLEAR** the track and record again. A mono track always takes its input from **L** when **L** is patched, and from **R** only when **L** is not: if you recorded from **R** and then patch **L**, the dry signal and **Punch-In** now use **L** and **R** is ignored.
- **Stereo loop, then you unplug one input:** the loop keeps playing in stereo. The unplugged side simply receives `0 V`, which matters only for the dry part of **DRY/WET** and for what **Punch-In** records on that side.

> **Tip:** To record in stereo, patch **both** inputs **before** pressing **REC** (or sending the first **RECORD** trigger). To switch a track between mono and stereo, **CLEAR** it first.

Tracks 5–8 are always mono and work exactly like OctoLooper's tracks.

---

## Maximum Loop Length & Memory

The maximum length is **`120 s` per track**. A stereo-capable track (1–4) reserves two buffers, one per side, whether you use it in stereo or not, so OctoLooper ST uses **12 buffers** (8 + 4) instead of 8, about `138 MB` of RAM per instance at 48 kHz.

- Loops are stored as 16-bit samples (resolution about `0.3 mV`), which is plenty for audio and for 1 V/oct CV. Signals beyond `±10 V` are clipped.
- Every instance has its own buffers. If you only need mono tracks, **OctoLooper** uses about a third less memory.
- If the system cannot provide the full amount of memory, a track automatically gets a shorter maximum length (half, quarter, …) instead of failing. A stereo track always keeps its two sides at the same length. A track that cannot be allocated at all stays inactive.
- When the maximum length is reached during the first recording, the loop closes automatically and starts playing.
- Loops are **not saved** with the patch. They are lost when the patch is closed or reloaded, and when the sample rate changes.

---

## Operating Workflows

### 1. Recording a Stereo Loop
1. Patch the left and right outputs of your source into **IN L** and **IN R** of track 1, 2, 3 or 4.
2. Patch **OUT L** and **OUT R** to your mixer or audio interface.
3. Press **REC** (**LED turns Red**), play, then press **REC** again to close the loop (**LED turns Green**).

> **Note:** During the first recording there is no loop to play yet, so **OUT** carries only the dry signal: at `DRY/WET = 100%` you hear silence while recording. Lower **DRY/WET** to monitor the input.

### 2. Trigger-Controlled Recording (`RECORD` input)
1. Make sure the track is **empty** (after loading the patch or after **CLEAR**).
2. Send a first trigger to **RECORD** to start recording, a second one to stop it and start playback.
3. Once a loop exists, triggers are ignored, so the loop cannot be interrupted by accident. Use **REC** for **Punch-In**.

The **REC** button and the **RECORD** input can be mixed freely for the first pass.

### 3. Punch-In: Replace or Overdub (`REC` + `DRY/WET`)
1. While a loop is playing (**Green**), press **REC** to enter **Punch-In** (**Red**).
2. The track writes the **DRY/WET** mix into the loop at the playhead position:

   | DRY/WET | Result of Punch-In |
   | :--- | :--- |
   | `0%` | **Replace:** the loop is overwritten with the input. |
   | between | **Overdub:** input and existing loop are crossfaded. |
   | `100%` | **No change:** the loop is rewritten as it is. |

3. Press **REC** again to leave **Punch-In**.

On a stereo loop, **IN L** is written into the left side and **IN R** into the right side. On a mono loop, a single input is used: **L** if it is patched, otherwise **R** (see [Mono or Stereo?](#mono-or-stereo-tracks-14)).

The mix is a crossfade, not a sum, so the level does not build up from pass to pass. At speeds other than `1.00x`, the same position may be written several times in a row, and the loop converges faster toward the input.

### 4. Varispeed, Reverse and Freeze (`SPEED`)
- **`1.00x`:** normal speed (snap zone around it).
- **Toward `0.00x`:** slower, then stopped at 12 o'clock (snap zone). **OUT** holds the sample at the playhead and no **EOC** pulses are sent.
- **Below `0.00x`:** reverse playback, down to `-2.00x`.
- **Above `1.00x`:** faster, up to `+2.00x`.

Both sides of a stereo loop always move together.

### 5. Returning to Unity Speed (`RESET SPEED`)
1. Set **RESET TIME** to the glide duration (`0.1 s` for a near-instant return, up to `60 s` for a slow drift).
2. Press **RESET SPEED**. Every track whose **SPEED** is not already `1.00x` glides linearly to `1.00x`, and all tracks arrive at the same moment, whatever their starting value. The knobs move on screen, and the button light stays on until the last track arrives.
3. Moving a track's **SPEED** during the glide (or double-clicking it, typing a value, or pressing that track's **CLEAR**) stops the glide on **that track only**. The other tracks keep gliding.
4. Pressing **RESET SPEED** again during a glide restarts it from the current positions, with the current **RESET TIME**.

> **Note:** During the glide, the snap zones of **SPEED** are bypassed so the speed change is perfectly smooth: a track starting in reverse passes through `0.00x` without pausing, and arrives at `1.00x` without a final jump.

### 6. Clearing a Track (`CLEAR`)
- **CLEAR** fades the loop out over `20 ms` (the dry signal keeps passing), then the **REC** LED returns to **Grey** and **SPEED** to `1.00x`.
- On an empty track or during the first recording, the track is reset immediately.
- **CLEAR** has priority over recording and Punch-In. **REC** is ignored during the fade-out.
- On tracks 1–4, the next recording chooses mono or stereo again from the inputs patched at that moment.

---

## Tips

- **Stereo FX returns:** Record the stereo output of a reverb or delay on tracks 1–4 to keep its width, then play with **SPEED** for pitched-down or reversed washes.
- **Mono sources on stereo tracks:** A mono source patched into **IN L** gives a mono loop on both **OUT L** and **OUT R**. You can feed a stereo mixer directly without a splitter.
- **CV looping:** Loops are stored unfiltered, so CV, LFOs and stepped sequences can be looped like audio. The loop boundary has a short fade (about `2.7 ms`) to `0 V` that is inaudible on audio but creates a brief dip on CV. Loops that end near `0 V` work best. On tracks 1–4, two related CVs patched to **L** and **R** (for example pitch and gate) are looped together and stay perfectly in sync.
- **Chaining tracks:** Use **EOC** to drive other modules or the **RECORD** input of another (empty) track for polyrhythmic setups.
- **Performance and memory:** All buffers are allocated up front, so CPU usage stays flat during performance. Mono tracks (and stereo tracks in mono mode) cost no more CPU than on OctoLooper. Keep the RAM figures above in mind when using several instances.

---

## Appendix: 4ms MetaModule

OctoLooper ST is designed for real-time stability on the MetaModule. The panel and controls are the same as in VCV Rack; only the maximum loop length changes:

| Build | Max length per track | RAM for one OctoLooper ST (48 kHz) |
| :--- | :--- | :--- |
| 4ms MetaModule | `60 s` | about `69 MB` |
| VCV Rack | `120 s` | about `138 MB` |

- The MetaModule has 512 MB of RAM shared with its firmware, other plugins and the patch, and every instance has its own buffers. If you only need mono tracks, **OctoLooper** uses about a third less memory.
- All buffers are allocated up front, so CPU usage stays flat during performance.
