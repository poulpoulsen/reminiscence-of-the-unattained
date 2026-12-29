# Panneggio – Wavefolder

Module in the plugin *reminiscence of the unattained* · 12 HP · polyphonic up to 16 channels · as of 2026-12-29

> **Note:** Panneggio is an independent work, heavily inspired by the wonderful Buchla world of modules. There is no affiliation with any manufacturer; all trademarks belong to their owners. It is based on the schematics of an analogue oscillator from the late 1970s (referred to below as the "reference documentation" or "original"). Only the waveshaping is modelled, not the whole oscillator.
>
> *Panneggio* is Italian for drapery, the folds of cloth in a painting.

---

## Contents

1. [Overview](#pa-overview) ([[#1. Overview|Obsidian]])
2. [Panel](#pa-panel) ([[#2. Panel|Obsidian]])
3. [What feeds which shaper?](#pa-inputs) ([[#3. What feeds which shaper?|Obsidian]])
4. [TIMBRE](#pa-timbre) ([[#4. TIMBRE|Obsidian]])
5. [SYMMETRY](#pa-symmetry) ([[#5. SYMMETRY|Obsidian]])
6. [ORDER](#pa-order) ([[#6. ORDER|Obsidian]])
7. [Control voltages](#pa-cv) ([[#7. Control voltages|Obsidian]])
8. [Polyphony](#pa-poly) ([[#8. Polyphony|Obsidian]])
9. [Context menu](#pa-menu) ([[#9. Context menu|Obsidian]])
10. [Technical details](#pa-tech) ([[#10. Technical details|Obsidian]])
11. [Patch ideas](#pa-patches) ([[#11. Patch ideas|Obsidian]])
12. [Notes and quirks](#pa-notes) ([[#12. Notes and quirks|Obsidian]])
13. [Design decisions](#pa-decisions) ([[#13. Design decisions|Obsidian]])

---

<a id="pa-overview"></a>

## 1. Overview

Panneggio turns simple waveforms into sounds rich in harmonics. It has two shapers:

- **The folder** folds the peaks of a wave back instead of clipping them. The louder the signal at the folder, the more folds appear. A sine works best.
- **The second shaper** needs a triangle. It turns it into a sawtooth with a small step in the middle.

`TIMBRE` and `SYMMETRY` act on both shapers, `ORDER` crossfades from the folder to the second shaper.

**Quick start:** triangle of a VCO to `TRI`, `OUT` to the mixer. Turn up `TIMBRE`, then move `ORDER`.

---

<a id="pa-panel"></a>

## 2. Panel

| Element | Function |
|---|---|
| `CHANNEL`, `ACTIVATE` | choose the channel whose values the knobs show, see [Polyphony](#pa-poly) ([[#8. Polyphony\|Obsidian]]) |
| `TIMBRE` | amount of harmonics, 0 to 100 % |
| `SYMMETRY` | balance of even and odd harmonics, −100 to +100 % |
| `ORDER` | crossfade, 0 % = folder, 100 % = second shaper |
| `ATT` | attenuverter for the `CV` jack below, centre = off |
| `CV` | control input, adds to the knob |
| `IN` | audio input of the folder |
| `TRI` | triangle input |
| `OUT` | output, about ±5 V |

Blue labels belong to the folder, red ones to the second shaper.

---

<a id="pa-inputs"></a>

## 3. What feeds which shaper?

The patched cables decide:

| Patched | Folder receives | Second shaper receives | `ORDER` |
|---|---|---|---|
| only `IN` | `IN` | nothing | no effect, only the folder is heard |
| only `TRI` | a sine shaped from `TRI` | `TRI` | crossfades between two sounds of the same pitch |
| `IN` and `TRI` | `IN` | `TRI` | crossfades between two independent sounds |

"Only `TRI`" corresponds to the original. Both shapers then run exactly in phase.

**Triangle at `TRI`:** the expected level is 10 V peak to peak. An offset does no harm, a highpass removes it. A triangle from 0 to 10 V, as many LFOs provide, therefore works too. Quieter triangles leave the second shaper short of level, louder ones make it stronger.

---

<a id="pa-timbre"></a>

## 4. TIMBRE

### Folder

`TIMBRE` sets how loud the signal arrives at the folder. At 0 % a sine stays a sine. Above that, five folding stages come in one after another. With ±5 V at `IN` they start at about these positions:

| Folding stage | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| `TIMBRE` | 7 % | 28 % | 48 % | 67 % | 91 % |

Louder signals are folded more, even beyond what 100 % gives at ±5 V.

### Second shaper

`TIMBRE` crossfades from the sine to the sawtooth. The shape is largely complete at about 50 %; beyond that it only gets sharper. The level stays at about ±5 V over the whole knob range.

![Waveforms of the second shaper](figures/Panneggio_SecondShaper.svg)<br>
*`OUT` with `ORDER` at 100 %, 110 Hz triangle at `TRI`. Vertical volts, horizontal milliseconds.*

---

<a id="pa-symmetry"></a>

## 5. SYMMETRY

`SYMMETRY` shifts the balance of even and odd harmonics in both shapers.

| Position | Folder | Second shaper at high `TIMBRE` |
|---|---|---|
| centre | odd harmonics only, hollow sound | odd harmonics only |
| towards the ends | even harmonics are added | even harmonics dominate, the sound moves up by almost an octave |

Left and right sound the same, the wave is only mirrored. The difference becomes audible when the signal is mixed with others or modulates something.

For the folder, the [context menu](#pa-menu) ([[#9. Context menu|Obsidian]]) offers a larger range (*Symmetry range*). It changes nothing for the second shaper.

---

<a id="pa-order"></a>

## 6. ORDER

`ORDER` crossfades between the shapers: 0 % is the folder alone, 100 % the second shaper alone. In the middle both contribute equally. The curve is slightly S-shaped, so little changes near the ends.

`ORDER` only has an effect with a cable at `TRI`.

---

<a id="pa-cv"></a>

## 7. Control voltages

| Input | Range | Effect with `ATT` at +100 % |
|---|---|---|
| `TIMBRE` `CV` | 0 to 10 V | 10 V = full knob range |
| `SYMMETRY` `CV` | ±5 V | 5 V = from the centre to either end |
| `ORDER` `CV` | 0 to 10 V | 10 V = full knob range |

- `ATT` is bipolar: in the centre (default) the CV has no effect, to the left it is inverted.
- The CV adds to the knob, and the sum stops at the ends of the range. For the full upward sweep set `TIMBRE` and `ORDER` to 0 %; for both directions set `SYMMETRY` to the centre.
- Bipolar CV works at `TIMBRE` and `ORDER` too: ±5 V moves the knob position by ±50 %, best from the centre.
- All CV inputs respond without lag, up to audio rate.

---

<a id="pa-poly"></a>

## 8. Polyphony

Each of the 16 channels has its own values for all six knobs. The panel always shows one channel:

1. Choose the channel with the `CHANNEL` knob. The number turns orange.
2. Press `ACTIVATE`. The knobs now show the values of this channel, and the number turns green.

Right-click a knob and choose **Apply to all 16 channels** to copy its value to all channels.

With the setting Auto, the number of channels follows the input with the most channels, CV inputs included. A mono cable affects all channels.

---

<a id="pa-menu"></a>

## 9. Context menu

| Entry | Options | Default |
|---|---|---|
| **Oversampling** | Auto / None / 2x / 4x / 8x | Auto |
| **Output stage** | Circuit / Clean | Circuit |
| **Symmetry range** | Normal / Extended | Normal |
| **Output lowpass** | on / off | on |
| **AC-coupled TRI input** | on / off | on |
| **AC-coupled output** | on / off | on |
| **Channels** | Auto / 1–16 | Auto |

- **Oversampling:** higher values reduce aliasing and need more CPU time. Auto uses 4x at 44.1 and 48 kHz, 2x at 88.2 and 96 kHz, and none above that.
- **Output stage:** concerns the folder only. *Circuit* follows the original circuit: a limiter rounds the folds, and the level stays fairly even across pitch and `TIMBRE`. *Clean* limits only when overdriven. High notes become much quieter there because of the lowpass.
- **Symmetry range:** *Extended* shifts the signal at the folder by up to ±2 V instead of ±0.6 V.
- **Output lowpass:** a gentle lowpass (1.3 kHz, 6 dB per octave) after the folder, as in the original. Without it the folder sounds sharper.
- **AC-coupled TRI input:** 1 Hz highpass that removes an offset from the triangle. Switch it off for triangles below about 5 Hz; the triangle then really has to be ±5 V.
- **AC-coupled output:** 1 Hz highpass at the output. Switch it off for slow control voltages.

The settings apply to all channels and are saved with the patch.

---

<a id="pa-tech"></a>

## 10. Technical details

- **Folder:** five stages in parallel with a direct path, thresholds and slopes calculated from the component values in the reference documentation. The corners of the curve are averaged over each sample (ADAA), which reduces aliasing in addition to the oversampling.
- **Second shaper:** the triangle passes through two diodes, which creates the step around 0 V. At every peak of the triangle the sign flips, hence the jumps. A peak counts as reached once the triangle has moved back by 50 mV.
- **Spikes at the jumps:** they come from minBLEP, which limits the jumps to the available frequency range. They are not a sign of clipping.
- **Crossfade in the second shaper:** characteristic of a typical optocoupler; the reference documentation does not name the exact type. A level compensation keeps the peak at 5 V.
- **Latency:** about 35 samples (0.7 ms) at 48 kHz with 4x, at most 4 samples without oversampling.
- **CPU time:** four channels are calculated at once. A cable at `TRI` roughly doubles the load.
- **Bypass:** `IN` → `OUT`.

---

<a id="pa-patches"></a>

## 11. Patch ideas

- **Classic timbre sweep:** triangle to `TRI`, `ORDER` at 0 %, an envelope to `TIMBRE` `CV`. The sound opens and closes much as with a filter, but with moving harmonics.
- **Breathing symmetry:** a slow LFO (±5 V) to `SYMMETRY` `CV`, `ATT` turned up a little.
- **Two voices, one knob:** VCO 1 to `IN`, the triangle of VCO 2 to `TRI`, slightly detuned or tuned to an interval. `ORDER` fades between them.
- **Wandering timbre:** `OUT` of Azzardo Fluctuating to `ORDER` `CV`, `SHAPE` to the left.
- **Metallic:** a second oscillator at audio rate to `TIMBRE` `CV` or `SYMMETRY` `CV`.
- **Chord with individual colours:** polyphonic triangle to `TRI`, a different value of `TIMBRE` and `ORDER` for each channel.
- **Waveshaper for LFOs:** slow triangle to `TRI`, *AC-coupled TRI input* and *AC-coupled output* off. `ORDER` and `SYMMETRY` give unusual modulation curves.

---

<a id="pa-notes"></a>

## 12. Notes and quirks

- **`ORDER` does nothing:** there is no cable at `TRI`.
- **CV has no effect:** `ATT` is in the centre (default, 0 %).
- **The output is flat at the top and the lower half is missing:** the triangle has an offset and *AC-coupled TRI input* is off.
- **After patching `TRI` it takes a moment until the curve is centred:** with an offset triangle the highpass needs just under a second.
- **Harmonics even though `TIMBRE` is at 0 %:** with `SYMMETRY` near either end, or with a very loud signal, the folder already reaches its first threshold.
- **Other waveforms at `TRI`:** allowed. The second shaper only looks at voltage and direction. Sawtooth and square give rough, less predictable sounds.
- **An LFO as sound source:** fine for trying things out. A VCO sounds cleaner on high notes.

---

<a id="pa-decisions"></a>

## 13. Design decisions

- **A module of its own instead of a whole oscillator.** Rack has very good VCOs. This way, quite different sources can be shaped too.
- **Separate inputs for the two shapers.** In the original both are fed by the same oscillator. With only `TRI` patched it is the same here; with both cables they become two independent sounds.
- **`SYMMETRY` is bipolar.** In the original it moves in one direction only. The centre is now the symmetrical sound.
- **`TIMBRE` without a dead zone.** In the original, the first part of the knob does nothing for the second shaper.
- **CV without lag.** The optocouplers of the original respond with a delay. Without it, fast modulation is possible; if you prefer it slower, put a slew limiter in front.
- **Constant level in the second shaper.** With the assumed optocoupler curve alone it would become more than twice as loud when turned up. But the reference documentation gives the same level at both ends, and it is easier to play this way.
- **Circuit and Clean.** Both remain available. Circuit sounds rounder and is the default.
- **Highpass at `TRI`.** In my first test an LFO with 0 to 10 V was patched to the input, and half of the wave was missing. That should not happen to anyone else.
