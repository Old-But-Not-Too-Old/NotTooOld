# GROOVE DRUMS — User Guide

**Module: Groove Drums** · 24 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule))

<p align="center"><img src="img/GrooveDrums_panel.png" alt="Groove Drums panel in VCV Rack" width="432"></p>

Groove Drums is a **rhythm sequencer** that plays classic **house** and **techno** drum patterns. It drives five voices: **kick**, **snare**, **clap**, closed hi-hat (**CH**) and open hi-hat (**OH**). It makes no sound itself: its gate and accent outputs trigger your drum modules.

You pick a **style**, then for each instrument a busier or sparser **variant**. The **VARIATION** knob adds ornaments, small mutations and fills, without ever losing the original pattern. **HUMANIZE** shifts the hits slightly for a less mechanical feel.

---

## Contents

1. [Quick start](#1-quick-start)
2. [The panel](#2-the-panel)
3. [Clock and tempo](#3-clock-and-tempo)
4. [Styles and variants](#4-styles-and-variants)
5. [Variation and fills](#5-variation-and-fills)
6. [Humanize](#6-humanize)
7. [Shift, Len and Gate](#7-shift-len-and-gate)
8. [Outputs](#8-outputs)
9. [Usage ideas](#9-usage-ideas)
10. [Appendix: 4ms MetaModule](#appendix-4ms-metamodule)

---

## 1. Quick start

1. Patch the **GATE** outputs of KICK, SNARE and CLAP, and **CH GATE** / **OH GATE** of HATS, into the trigger inputs of your drum modules.
2. With no clock patched, Groove Drums plays right away at **124 BPM** (**TEMPO** knob).
3. Turn **STYLE** to change genre; the change happens at the start of the next bar.
4. Turn each instrument's **VARIANT** knob for a simpler or busier pattern. Rack's tooltip shows the variant's name.
5. Raise **VARIATION** on one or two instruments to bring the rhythm to life.

---

## 2. The panel

- **MASTER** (left): TEMPO and the clock LED, STYLE, HUMANIZE, RATE; the STYLE (CV) and FILL inputs; in the bottom frame, the CLOCK and RESET inputs.
- **KICK, SNARE, CLAP**: one column per instrument, with its activity LED, VARIANT, VARIATION, SHIFT, LEN, GATE, the VAR CV input, and at the bottom the GATE and ACCENT outputs.
- **HATS**: the same column, with two LEDs (CH and OH) and four outputs: CH GATE, OH GATE, CH ACC, OH ACC. Both hi-hats share the same controls.

---

## 3. Clock and tempo

- **With no external clock**, Groove Drums follows its internal clock, set by **TEMPO** (30 to 240 BPM, default 124).
- **With a clock on CLOCK**, TEMPO is no longer used. If the clock stops, the sequencer stops too (it does not fall back to its internal clock).
- **RATE** tells what one pulse of the external clock stands for (one "step" = one 16th note):

| RATE | One pulse is | Use |
|---|---|---|
| /4 | 1/4 step | clock at 16 pulses per quarter note |
| /2 | 1/2 step | 32nd-note clock |
| **x1** (default) | 1 step | 16th-note clock |
| x2 | 2 steps | 8th-note clock |
| x3 | 3 steps | dotted-8th clock |
| x4 | 4 steps | quarter-note clock (one "beat") |
| /6 | 1/6 step | 24 pulses per quarter note (24 ppqn, DIN sync, MIDI) |

With x2, x3 and x4, the in-between steps are placed by measuring the time between two pulses.

- **RESET**: a trigger takes the sequencer back to the start of the bar. The next step (immediately with the internal clock, on the next pulse with an external clock) is the first beat.
- The **clock LED** flashes on every step.

---

## 4. Styles and variants

**STYLE** picks one of the five styles. The **STYLE** (CV) input is added to the knob: **2.5 V = one more style**. A style change takes effect at the start of the next bar.

Each instrument has **4 variants** per style, from the sparsest (1) to the busiest (4), picked with its **VARIANT** knob.

| Style | Kick variants | Snare | Clap | Hats |
|---|---|---|---|---|
| **1. Deep House** | Four, Pickup, Lazy, Skip | Soft back, Rim synco, Ghosted, Rim 3-3-2 | Backbeat, Flam, Late, Pushed | Open only, Eighths, Shuffle, Sparse open |
| **2. Classic House** | Four, Pickup, Jack, Push | Backbeat, Tail, Ghost 16, Chicago | Backbeat, Flam, 3-and, Tail | 909 16ths, Closed 8ths, Offbeat acc, Open 8ths |
| **3. Tech House** | Four, Ghosted, Rolling, Bounce | Backbeat, Pre-ghost, Ghost roll, Push | Backbeat, Long, Synco, Triple | Rolling 16, Shuffle, Groove, Sizzle |
| **4. Minimal Techno** | Four, Ghosted, Drop 14, Syncopated | Rim offbeat, Rim 3-3-2, Tick, Backbeat | Soft back, Beat 4, Offset, Sparse 32 | Offbeat tick, 16ths soft, Open off, Polymeter 3 |
| **5. Techno** | Four, Rumble, Drive, Pound | Backbeat, Ghost, Roll 32, Offbeat | Backbeat, Flam, Synco, Every beat | Offbeat open, 16th drive, 16th + open, Ride-ish |

Patterns are one bar (16 steps) or two bars (32 steps) long. For the hi-hats, an OH and a CH on the same step give an OH; a CH cuts the ringing OH (its gate output drops).

---

## 5. Variation and fills

Each pattern contains **accented** hits, **normal** hits and **ornaments** (ghost notes), which are only played with some variation. **VARIATION** (0 to 100 %) works in stages:

| VARIATION | What happens |
|---|---|
| 0 % | The exact pattern, without ornaments. |
| 1 to 33 % | Ornaments appear, more and more often. Accents move a little. |
| 34 to 66 % | In addition, occasional **mutations** specific to each instrument (about one per bar around 66 %), then back to the pattern on the next bar. |
| 67 to 100 % | In addition, **fills** on the last bar of every group of 4 bars, stronger every 8 bars. |

Mutations stay within each instrument's vocabulary:

- **Kick**: anticipation at the end of the bar, double hit, removal of an off-beat hit (the first beat is never removed).
- **Snare / Clap**: flam before the backbeat, neighbouring ghost note, roll of 2 to 4 16th notes at the end of the bar.
- **Hats**: OH moved by one 16th note, added pair of CH, removed CH, moved accent.

The pattern never drifts: each bar is rebuilt from the base pattern.

The **VAR CV** input is added to the VARIATION knob: **±5 V = ±100 %**.

**FILL input**: a trigger forces a big fill on all instruments, whatever the VARIATION setting. If it arrives during the first half of the bar, the fill plays at the end of that bar; otherwise, at the end of the next bar.

**Seed**: variations are random but reproducible: the same bar replays the same variations. The context menu (right-click) item **New variation seed** draws another series of variations. The seed is saved with the patch.

---

## 6. Humanize

**HUMANIZE** (0 to 100 %, shared by all instruments) delays each hit slightly, at random. At 100 %, the delay goes up to:

| Voice | Maximum delay |
|---|---|
| Kick | 1.5 ms (the kick stays tight) |
| Snare, Clap | 5 ms, with a tendency to play slightly behind |
| CH, OH | 8 ms |

Hits are never played early, only late. At high Humanize, a few accents also move (an accented hit may lose its accent, an off-beat may gain one), except the kick on the first beat.

---

## 7. Shift, Len and Gate

| Control | Range | Default | Role |
|---|---|---|---|
| **SHIFT** | −15 to +15 steps | 0 | Moves the pattern in time. +1: everything comes one 16th note later. |
| **LEN** | Auto, 1 to 64 steps | Auto | Cycle length. Auto: the pattern's length (16 or 32). Shorter: only the first steps of the pattern loop. Other than 16: the instrument drifts against the bar (polyrhythm). |
| **GATE** | 5 to 95 % of a step | 25 % | Length of the instrument's gates. |

Polyrhythm example: LEN 12 on the hats while the kick stays on Auto (16).

---

## 8. Outputs

Each voice has two outputs, at 10 V when active:

- **GATE**: a gate on every hit, as long as set by GATE.
- **ACCENT**: a gate of the same length, only on accented hits. Patch it into your drum module's accent input.

The activity LEDs light up on every hit.

---

## 9. Usage ideas

- **Full drum kit**: KICK GATE to a kick module, CLAP GATE and CLAP ACCENT to a clap's TRIG and ACC, CH GATE / OH GATE and CH ACC / OH ACC to a hi-hat pair with an accent input.
- **Evolving track**: a very slow LFO or a CV sequencer on the STYLE input, and an LFO on the hats' VAR CV.
- **Fills by hand**: a push button (or a trigger every 16 bars) on FILL.
- **Sync**: a drum machine's or MIDI sequencer's 24 ppqn clock on CLOCK (RATE /6), its start on RESET.

---

## Appendix: 4ms MetaModule

- Groove Drums works the same way on the MetaModule: same panel, same controls, same patterns.
- The **New variation seed** command is in the module's menu, if your MetaModule firmware version shows it. The seed is saved in the patch: a patch prepared in VCV Rack keeps it.
