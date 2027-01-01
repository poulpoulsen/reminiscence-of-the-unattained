# Azzardo – Random Voltages

Module in the plugin *reminiscence of the unattained* · 24 HP · polyphonic up to 16 channels · as of 2026-12-27

> **Note:** Azzardo is an independent work, heavily inspired by the wonderful Buchla world of modules. There is no affiliation with any manufacturer; all trademarks belong to their owners. It is based on the schematics of an analogue random voltage module from the mid-1970s (referred to below as the "reference documentation" or "original").
>
> *Azzardo* is Italian for hazard or gamble, *gioco d'azzardo* means gambling – a counterpart to the chess names Partita and Scacchi.

---

## Contents

1. [Overview](#az-overview) ([[#1. Overview|Obsidian]])
2. [Panel](#az-panel) ([[#2. Panel|Obsidian]])
3. [Pulses and voltages: what triggers what?](#az-pulses) ([[#3. Pulses and voltages: what triggers what?|Obsidian]])
4. [Quantized](#az-quantized) ([[#4. Quantized|Obsidian]])
5. [Stored](#az-stored) ([[#5. Stored|Obsidian]])
6. [Fluctuating](#az-fluct) ([[#6. Fluctuating|Obsidian]])
7. [Sample & Hold](#az-hold) ([[#7. Sample & Hold|Obsidian]])
8. [Integrator](#az-integrator) ([[#8. Integrator|Obsidian]])
9. [Noise](#az-noise) ([[#9. Noise|Obsidian]])
10. [Polyphony](#az-poly) ([[#10. Polyphony|Obsidian]])
11. [Context menu](#az-menu) ([[#11. Context menu|Obsidian]])
12. [Technical details](#az-tech) ([[#12. Technical details|Obsidian]])
13. [Patch ideas](#az-patches) ([[#13. Patch ideas|Obsidian]])
14. [Notes and quirks](#az-notes) ([[#14. Notes and quirks|Obsidian]])
15. [Design decisions](#az-decisions) ([[#15. Design decisions|Obsidian]])

---

<a id="az-overview"></a>

## 1. Overview

Azzardo combines six sections, all to do with chance:

| Section | delivers | needs a pulse? |
|---|---|---|
| **Quantized** | random values on 2 to 64 fixed steps | yes |
| **Stored** | random values with an even or bell-shaped distribution | yes |
| **Fluctuating 1 / 2** | a wandering or stepped random voltage, plus pulses and gates | no, has its own clock |
| **Sample & Hold** | held values of any voltage, alternating between two outputs | yes |
| **Integrator** | a smoothed voltage with adjustable time | no |
| **Noise** | three colours of noise and a continuous blend of them | no |

All control voltages lie between 0 and 10 V. The sections are not connected internally; every connection is patched. Fluctuating can drive the other sections with its pulses, so no external clock is needed, but one can be connected.

---

<a id="az-panel"></a>

## 2. Panel

Inputs sit on the light background, outputs on dark plates.

### 2.1 Quantized and Stored

| Element | Function |
|---|---|
| `N` | number of steps, 1 to 6 (Quantized) |
| `DISTRIBUTION` | where the values at `BELL` cluster (Stored) |
| `ATT` | attenuverter for `CV`, centre = off |
| `PULSE` | input, generates a new random value |
| `CV` | controls `N` or `DISTRIBUTION`, adds to the knob |
| `2^N`, `N+1` | outputs of Quantized |
| `EVEN`, `BELL` | outputs of Stored |

### 2.2 Fluctuating 1 and 2

| Element | Function |
|---|---|
| `ATT` | attenuverter for `CV`, centre = off |
| `RATE` | clock, 0.05 to 50 Hz; divider and multiplier when `CLOCK` is patched |
| `GATE` (knob) | gate length as a share of the clock period |
| `PROB` | probability of pulse and gate |
| `SHAPE` | movement of `OUT`, left smooth, right hard steps |
| `CV` | controls `RATE`, adds to the knob |
| `CLOCK` | input for an external clock |
| `GATE` (jack), `PULSE`, `STEP`, `OUT` | outputs; `STEP` always jumps in hard steps, independent of `SHAPE` |

### 2.3 Sample & Hold, Integrator, Noise

| Element | Function |
|---|---|
| Sample & Hold `IN`, `PULSE` | the voltage being sampled, and the pulse that triggers the sampling |
| `ALL`, `A`, `B`, `PULSE A`, `PULSE B` | outputs |
| Integrator `TIME`, `ATT` | time, and attenuverter for `CV` |
| Integrator `IN`, `CV`, `OUT` | signal, time control, output |
| Noise `WHITE`, `PINK`, `DARK` | noise outputs |
| Noise slider | blend at `MIX`, left bright, right dark |
| Noise `ATT`, `CV` | attenuverter and input, controls the slider |
| Noise `MIX` | output of the blend |

### 2.4 LEDs

The red LEDs always show channel 1.

- **Quantized and Stored:** The LED flashes on every pulse, brighter for higher values. Without pulses it stays dark.
- **Fluctuating:** The LED follows the voltage at `OUT`. Below 2 V it is off, from 8 V it is fully lit.

---

<a id="az-pulses"></a>

## 3. Pulses and voltages: what triggers what?

Azzardo has two kinds of connections. **Pulses** decide *when* something happens. **Voltages** are the values themselves and trigger nothing.

| Jack | Type | Function |
|---|---|---|
| Fluctuating `CLOCK` | input, pulse | sets the clock of the channel (optional) |
| Fluctuating `PULSE` | output, pulse | signals each clock tick of the channel |
| Fluctuating `GATE` | output, gate | starts with the pulse, length set by the `GATE` knob |
| Fluctuating `STEP`, `OUT` | output, voltage | current random value as a step, or with the movement set by `SHAPE` |
| Quantized `PULSE` | input, pulse | generates new random values |
| Quantized `2^N`, `N+1` | output, voltage | current random value |
| Stored `PULSE` | input, pulse | generates new random values |
| Stored `EVEN`, `BELL` | output, voltage | current random value |
| Sample & Hold `IN` | input, voltage | the voltage being sampled |
| Sample & Hold `PULSE` | input, pulse | triggers the sampling |

Pulse inputs respond to the rising edge (from 1 V). The length of the pulse does not matter for triggering. The voltage has to fall to 0.1 V or below before the next pulse.

### Example: two voices without an external clock

1. Fluctuating 1 `PULSE` → Stored `PULSE`
2. Fluctuating 1 `PULSE` → Sample & Hold `PULSE` (second cable from the same output)
3. Stored `EVEN` → Sample & Hold `IN`
4. `A` → pitch of voice 1, `B` → pitch of voice 2
5. `PULSE A` → envelope of voice 1, `PULSE B` → envelope of voice 2

On every pulse Stored generates a new value, and Sample & Hold passes it to one of the two voices in turn. `RATE` sets the speed, `PROB` creates gaps. For tonal melodies, place a quantizer between `A` or `B` and the oscillator.

---

<a id="az-quantized"></a>

## 4. Quantized

Every pulse at `PULSE` generates a new random value, for both outputs at the same time. The values lie on fixed steps between 0 and 10 V. `N` sets how many steps there are:

| N | Steps at `2^N` | Steps at `N+1` |
|---|---|---|
| 1 | 2 | 2 |
| 2 | 4 | 3 |
| 3 | 8 | 4 |
| 4 | 16 | 5 |
| 5 | 32 | 6 |
| 6 | 64 | 7 |

- **`2^N`:** All steps are about equally likely.
- **`N+1`:** Middle steps are more likely than the outer ones, much like the sum of several dice.

**CV:** The voltage at `CV` is scaled by `ATT` and added to the knob. The sum decides:

| Knob (0–10 V) plus CV | N |
|---|---|
| below 0.2 V | 1 |
| 0.2 – 2.5 V | 2 |
| 2.5 – 4.7 V | 3 |
| 4.7 – 7.0 V | 4 |
| 7.0 – 9.3 V | 5 |
| from 9.3 V | 6 |

`N` acts immediately, not only on the next pulse. Changing `N` can therefore make the outputs jump between two pulses.

**Value entry by right-click:** `N` can be typed in as a number from 1 to 6. The tooltip shows both step counts.

---

<a id="az-stored"></a>

## 5. Stored

A pulse at `PULSE` generates a new random value, for `EVEN` and `BELL` at the same time. Both outputs hold their value until the next pulse. Without a pulse `EVEN` stays put; `BELL` then only changes when `DISTRIBUTION` is moved or controlled by CV.

- **`EVEN`:** All values between 0 and 10 V are equally likely (256 steps).
- **`BELL`:** Values cluster around a region that `DISTRIBUTION` shifts. Successive values are often close together: `BELL` wanders rather than jumps.

| `DISTRIBUTION` | Mean at `BELL` | 80 % of the values lie between |
|---|---|---|
| 0 % | 2.3 V | 0.3 and 4.9 V |
| 25 % | 2.4 V | 0.3 and 5.0 V |
| 50 % (default) | 4.9 V | 1.6 and 8.2 V |
| 75 % | 7.5 V | 4.8 and 9.6 V |
| 100 % | 7.6 V | 5.1 and 9.6 V |

The knob has most effect between 25 and 75 %. The voltage at `CV` is scaled by `ATT` and added; 12 V correspond to the full knob travel.

**Width of the bell:** By default the bell is as wide as in the original. In the middle position the values spread over almost the whole range, only slightly narrower than at `EVEN`. For a more pronounced cluster, choose 75 % or 50 % under *BELL width* in the [context menu](#az-menu) ([[#11. Context menu|Obsidian]]). The centre of the bell stays in the middle, and `DISTRIBUTION` keeps its full travel. 80 % of the values then lie between:

| `DISTRIBUTION` | Original | 75 % | 50 % |
|---|---|---|---|
| 0 % | 0.3 and 4.9 V | 0.2 and 3.8 V | 0.2 and 3.0 V |
| 25 % | 0.3 and 5.0 V | 0.2 and 3.9 V | 0.2 and 3.2 V |
| 50 % | 1.6 and 8.2 V | 2.6 and 7.2 V | 3.4 and 6.5 V |
| 75 % | 4.8 and 9.6 V | 5.9 and 9.7 V | 6.7 and 9.7 V |
| 100 % | 5.1 and 9.6 V | 6.2 and 9.7 V | 7.0 and 9.7 V |

At 75 % and 50 %, rare outliers are also drawn gently towards the middle. In the middle position all values therefore stay between 0.8 and 9.2 V (75 %) or 2.2 and 7.8 V (50 %).

The change takes effect immediately, even without a new pulse.

### What does BELL show when DISTRIBUTION moves without a pulse?

At any moment `BELL` carries exactly one voltage (with polyphony, one per channel). It depends on two things:

1. **the stored random value** drawn by the last pulse. It stays fixed until the next pulse.
2. **the current position of `DISTRIBUTION`**, including CV.

Moving `DISTRIBUTION` therefore does not generate a new random value. `BELL` keeps showing the stored value, converted with the current position. When the knob rests, the voltage rests too; turning it back brings back the same voltage.

**The window:** Think of `DISTRIBUTION` as a window sliding over the stored value. `BELL` shows how high up in the window the value currently lies: 0 V at the lower edge, 5 V in the middle, 10 V at the upper edge.

- **Value inside the window:** `BELL` rises evenly as the knob is turned up, about 1.1 V per volt at `DISTRIBUTION`.
- **Value outside the window:** `BELL` does not stay at 0 or 10 V but is **mirrored** at the edge and runs back. If the value lies a little above the upper edge, `BELL` shows correspondingly less than 10 V.

**Example:** The last pulse has drawn a middle value, and `DISTRIBUTION` is turned slowly from left to right. `BELL` shows one after the other:

| `DISTRIBUTION` | `BELL` | Position of the value |
|---|---|---|
| 0 % | 1.4 V | below the window, mirrored |
| 12 % | 0 V | at the lower edge, the voltage turns round here |
| 25 % | 1.7 V | inside the window |
| 50 % | 5.0 V | in the middle |
| 75 % | 8.3 V | inside the window |
| 88 % | 10 V | at the upper edge, the voltage turns round here |
| 100 % | 8.5 V | above the window, mirrored |

In between, the voltage glides without jumps. If the last pulse has drawn a lower or higher value, the turning points lie at other positions of the knob.

**Why mirrored instead of limited?** With limiting, many random values would pile up at exactly 0 or 10 V. Mirroring spreads them back into the range. Real limiting only happens in extreme cases, when a value lies so far outside that mirroring is not enough.

The stored value of `BELL` is not the voltage at `EVEN`. The same pulse generates both, but they are formed differently. `EVEN` does not respond to `DISTRIBUTION`.

### Using EVEN and BELL

`EVEN` and `BELL` are control voltages, for pitch or a filter for example. They do not trigger anything themselves. To start an envelope with every new value, send the same pulse to the envelope's trigger input as well.

---

<a id="az-fluct"></a>

## 6. Fluctuating

Two identical, independent random sources, each with its own clock. They run without any cable. Even at the same settings the two deliver different movements.

### 6.1 Clock: RATE and PULSE

`RATE` and the CV input set the speed, 0.05 to 50 Hz. One volt more almost exactly doubles the frequency. The CV input only has an effect when `ATT` is turned away from the centre.

`PULSE` sends a 1 ms trigger on every clock tick. At a fixed `RATE` the spacing is even. For use with an external clock see 6.5.

### 6.2 PROB

`PROB` sets how likely pulse and gate are: at 100 % they come every time, at 50 % on every second tick on average, at 0 % never. Pulse and gate are always dropped together. The voltages at `OUT` and `STEP` carry on unaffected.

### 6.3 GATE

`GATE` starts together with `PULSE` but stays on longer, for envelopes with a sustain phase for example. The `GATE` knob sets how much of the clock period the gate fills: 0 % fully left (no gate), the whole period except for a pause of 1 ms fully right. This pause always remains, so that every gate triggers anew.

The lower range is spread out so that short gates can be set precisely:

| Knob travel | Share of the period | at 0.1 Hz | at 1.6 Hz | at 50 Hz |
|---|---|---|---|---|
| 0 % | 0 % | no gate | no gate | no gate |
| 10 % | 1 % | 0.1 s | 6 ms | 1 ms |
| 25 % | 6 % | 0.6 s | 40 ms | 1.2 ms |
| 50 % | 25 % | 2.5 s | 158 ms | 5 ms |
| 71 % (default) | 50 % | 5 s | 316 ms | 10 ms |
| 90 % | 81 % | 8.1 s | 512 ms | 16 ms |
| 100 % | whole period | 10 s | 631 ms | 19 ms |

When `RATE` changes, the share stays the same, so the gate becomes shorter or longer along with the clock. The shortest gate lasts 1 ms. The tooltip shows the share of the clock period.

### 6.4 OUT, SHAPE and STEP

On every clock tick Fluctuating picks a new random value. `SHAPE` sets how `OUT` gets there:

- **Left (default):** `OUT` wanders smoothly, without jumps.
- **Middle:** `OUT` glides to the new value within about a third of the clock period and stays there until the next tick.
- **Right:** `OUT` jumps in hard steps, exactly together with `PULSE`.

In every position `OUT` uses almost the whole range from 0 to 10 V. From the middle onwards the voltage does not overshoot its target, which suits pitches. Above about 17 Hz `OUT` becomes more restless even in the smooth position.

**`STEP`** always delivers the same random value as a hard step, whatever the position of `SHAPE`. Smooth and hard movement are therefore available at the same time: `STEP` jumps with the clock, `OUT` follows. In the smooth position `OUT` often does not quite reach the value before the next one arrives; the two move alike but do not hit the same voltages. With `SHAPE` fully right, `STEP` and `OUT` are identical.

When `PROB` drops a pulse, `OUT` and `STEP` still move to the new value.

### 6.5 CLOCK: external clock

With a cable in `CLOCK`, the external clock sets the pace. Each channel has its own input: channel 1 can run in sync while channel 2 stays free.

**RATE then divides and multiplies the clock.** In the centre Fluctuating runs 1:1, to the left slower, to the right faster:

| left | | | | | | centre | | | | | | right |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| /16 | /8 | /6 | /4 | /3 | /2 | **×1** | ×2 | ×3 | ×4 | ×6 | ×8 | ×16 |

- **Example:** At /4 one tick comes on every fourth clock pulse, at ×4 four evenly spaced ticks come per clock pulse.
- **CV:** `CV` and `ATT` shift the step. With `ATT` fully right, about 0.83 V moves the clock on by one step.
- **Changes stay on the grid:** A new ratio takes effect from the next clock pulse.
- **Display:** The tooltip shows the ratio instead of hertz, for example `/4 clock` or `x2 clock`. It can also be typed in by right-click (`/4`, `x3`); values in between jump to the nearest available ratio.

**`GATE`, `PROB` and `SHAPE`** work as usual. The clock period that `GATE` and `SHAPE` refer to is measured from the distance between the last two clock pulses. Until the second pulse Azzardo assumes 0.5 s.

**The clock stops:** No more pulses and gates arrive. `STEP` holds the last value, `OUT` still moves there and then stays put.

**Which beat does the divided clock fall on?** Counting starts with the first clock pulse that arrives. After a pause of more than four clock intervals, counting starts again. When a sequencer stops and starts, the divided clock therefore falls on the first pulse again. There is no separate reset input.

**Irregular clocks:** Pulses with changing distances work too. Because Azzardo does not know the next distance, gate length and multiplied ticks follow the previous one.

---

<a id="az-hold"></a>

## 7. Sample & Hold

`IN` receives the voltage that values are taken from: a random value, an LFO, noise or any other voltage. `IN` triggers nothing. Without a pulse at `PULSE` all outputs stay put, whatever happens at `IN`.

When a pulse arrives, the voltage at `IN` is taken over and held:

- **`ALL`** shows the value of every pulse.
- **`A`** and **`B`** alternate: first pulse to `A`, second to `B`, third to `A`. Each therefore holds its value for two pulses.
- **`PULSE A`** and **`PULSE B`** pass on the input pulse alternately, at its original length.

**Sampling window:** From the pulse onwards the memory follows the input for about 7 ms and then holds. This also catches a value that the same pulse has only just generated. For audio signals and very fast pulses (from about 140 per second) the context menu offers a short window of 0.1 ms.

---

<a id="az-integrator"></a>

## 8. Integrator

The integrator limits how fast a voltage may change. Steps become ramps: large jumps run in a straight line, the last 0.6 V or so ease out gently.

- **`TIME`:** time for a distance of 10 V, 10 ms to 10 s. Smaller jumps take correspondingly less time.
- **`CV`:** scaled by `ATT` and added to the knob. A higher voltage means a longer time.

**Fast signals** come out only weakly, because the integrator acts like a lowpass. At `TIME` 10 ms the output manages at most 1 V per millisecond. At 1 kHz the signal already turns round after half a millisecond, and by then the output has hardly moved. Calculated for a sine with 5 V peak:

| Frequency | `TIME` 10 ms | `TIME` 0.32 s (centre) |
|---|---|---|
| 1 Hz | 5.0 V | 5.0 V |
| 10 Hz | 5.0 V | 0.75 V |
| 100 Hz | 2.4 V | 0.08 V |
| 1 kHz | 0.24 V | 0.007 V |

**Noise** consists mainly of fast components. The darker it is and the shorter `TIME`, the more remains. Calculated with Azzardo's own noise, about 1.7 V RMS at the input:

| Noise | `TIME` 10 ms | `TIME` 0.32 s (centre) | `TIME` 10 s |
|---|---|---|---|
| `WHITE` | 0.16 V | 0.03 V | 0.005 V |
| `PINK` | 1.0 V | 0.42 V | 0.08 V |
| `DARK` | 1.7 V | 0.31 V | 0.03 V |

For a strong, slow random voltage made from noise, send the noise to Sample & Hold first and its output into the integrator.

---

<a id="az-noise"></a>

## 9. Noise

| Output | Sound |
|---|---|
| `WHITE` | equal energy per hertz, bright |
| `PINK` | equal energy per octave, balanced |
| `DARK` | low frequencies only, falls by 6 dB per octave; quieter again below about 14 Hz |

All three outputs have about the same level, roughly 1.7 V RMS, regardless of the sample rate. Unlike the control voltages, Noise is bipolar.

### MIX: blending the three colours

The slider blends continuously through the three colours, and the result appears at `MIX`. In the left, middle and right positions the handle sits exactly below `WHITE`, `PINK` and `DARK`. Except at the two ends, all three always take part:

| Slider | `WHITE` | `PINK` | `DARK` |
|---|---|---|---|
| 0 % (left) | 100 % | – | – |
| 25 % | 56 % | 38 % | 6 % |
| 50 % (default) | 25 % | 50 % | 25 % |
| 75 % | 6 % | 38 % | 56 % |
| 100 % (right) | – | – | 100 % |

The middle is therefore a mixture, not pure pink. Pure pink remains available at `PINK`.

**Equal power:** In every position `MIX` has the same RMS level as the single outputs, roughly 1.7 V. In terms of voltage, blending makes it neither louder nor quieter. To the ear the right side still sounds quieter, because most of `DARK` lies below the audible range. The single jacks behave in the same way.

**CV:** The voltage at `CV` is scaled by `ATT` and added to the slider. 10 V correspond to the full travel. The handle itself does not move.

---

<a id="az-poly"></a>

## 10. Polyphony

The knobs apply to all channels together. **Every channel has its own randomness.** Different settings per channel come from polyphonic CV.

**Channel count in the Auto setting:**

| Section | follows |
|---|---|
| Quantized, Stored | `PULSE` and `CV`, whichever has more channels |
| Fluctuating | `CV` and `CLOCK` of both channels, shared by 1 and 2 |
| Sample & Hold | `IN` and `PULSE`, whichever has more channels |
| Integrator | `IN` and `CV`, whichever has more channels |
| Noise | `CV` for `MIX`, otherwise 1; applies to all four outputs |

For Quantized, Stored, Fluctuating and Noise the channel count can be fixed to 1 to 16 in the context menu. **A single mono pulse** then clocks all channels and each delivers its own values, for example 16 different random voltages on one cable.

A mono cable acts on all channels. If a polyphonic cable carries fewer channels than are running, the remaining ones get 0 V.

---

<a id="az-menu"></a>

## 11. Context menu

| Entry | Options | Default |
|---|---|---|
| **BELL width** | Original / 75% / 50% | Original |
| **Sample & hold window** | 7 ms / 0.1 ms | 7 ms |
| **Channels quantized** | Auto / 1–16 | Auto |
| **Channels stored** | Auto / 1–16 | Auto |
| **Channels fluctuating** | Auto / 1–16 | Auto |
| **Channels noise** | Auto / 1–16 | Auto (1 channel without a cable in `CV`) |

The settings are saved with the patch.

---

<a id="az-tech"></a>

## 12. Technical details

- **Randomness from shift registers:** Like the original, Quantized and Stored use shift registers with feedback (17 and 15 bits). The sequence repeats after 131,071 and 32,767 pulses; at one pulse per second that is a good 36 and 9 hours. Because bits reappear in other positions a few pulses later, successive values are slightly related. That is part of the character.
- **`BELL`:** weighted sum of all 15 register stages, kept in range by folding as in the original: values beyond the limit are folded back, not cut off. *BELL width* compresses the sum around its mean before folding and gently limits large deviations.
- **Fluctuating:** Both channels sample the same noisy triangle oscillation, each with its own clock. A second-order lowpass follows whose cutoff moves with the clock; the ratios come from datasheet values of the original's optocouplers. Changes of `RATE` respond with a slight lag (2.5 ms upwards, 35 ms downwards).
- **External clock:** With a cable in `CLOCK` each channel draws its own evenly distributed random values instead of sampling the triangle. Otherwise both channels would be identical on the same clock. The lag of `RATE` does not apply.
- **`SHAPE`:** opens the filter exponentially up to one hundred times the clock. Fully right, the sampled value is output directly.
- **`STEP`:** the sampled value before the filter, 0 to 10 V. In the original this voltage only exists inside the circuit.
- **Voltage range of `OUT`:** The smoother the filter, the smaller the movement would become. A gain around 5 V compensates for this and eases gently into the limits at 0 and 10 V. In calculations, `OUT` lies between 0.8 and 9.3 V for 90 % of the time in the smooth position, up to about 17 Hz.
- **`MIX`:** shares (1−x)², 2x(1−x) and x² for `WHITE`, `PINK` and `DARK`, where x is the slider position from 0 to 1. The three colours are made from the same white noise and are therefore related; simply added, the sum would be up to 2 dB too loud along the way, slightly more at high sample rates. Azzardo calculates this relationship for the current sample rate and compensates for it.
- **`GATE`:** If a CV suddenly raises `RATE` a lot, a gate can start up to 1 ms after the pulse so that the pause is kept.
- **Saving:** The patch stores the register states of Quantized and Stored, the values of Sample & Hold and the state of the integrator. After loading they continue from there. Fluctuating and Noise start afresh each time.
- **New module and Initialize:** start at a random position.
- **Bypass:** integrator `IN` → `OUT`.

---

<a id="az-patches"></a>

## 13. Patch ideas

- **Wandering stage address:** Fluctuating `OUT` (`SHAPE` left, slow `RATE`) into the stage address CV input of Sofonisba, fast pulses into Strobe and all stages set to Slope. The address wanders across all 16 stages and the pitch glides between neighbouring ones – an organic, string-like movement.
- **Smooth and hard from one source:** `SHAPE` left, `STEP` through a quantizer to pitch, `OUT` to a filter or a position in space. The timbre wanders after the melody.
- **Two alternating voices:** see the example in [Pulses and voltages: what triggers what?](#az-pulses) ([[#3. Pulses and voltages: what triggers what?|Obsidian]]).
- **Random melody with articulation:** Fluctuating `OUT` with `SHAPE` from the middle onwards through a quantizer to pitch, `GATE` to the envelope. `GATE` goes from staccato to legato, `PROB` adds rests. The pitch also changes during the rests.
- **Pausing pitch and envelope together:** Instead of `OUT`, send the pulse to Stored `PULSE` and use `EVEN` for pitch. When a pulse is dropped, the note stays put as well.
- **Random tempo:** Fluctuating 1 `OUT` into the `CV` input of Fluctuating 2, `ATT` slightly up – the clock of channel 2 speeds up and slows down.
- **Randomness in time:** the sequencer clock into `CLOCK` of both channels, channel 1 at ×1 for fast steps (`SHAPE` right), channel 2 at /8 for a slowly wandering voltage (`SHAPE` left).
- **Rhythmic rolls:** a clock into `CLOCK`, `RATE` in the centre, a random voltage into `CV` with a little `ATT` – the clock jumps between /2, ×1, ×2 and ×3 but stays on the grid. `PULSE` or `GATE` to a short envelope.
- **Steps with glide:** Stored `EVEN` into the integrator; `TIME` sets how long the voltage takes to reach the new value.
- **A chord from one pulse:** **Channels stored** set to 4, a mono pulse at `PULSE`, `EVEN` through a polyphonic quantizer into a polyphonic oscillator. Every pulse gives four new notes.
- **Finer and finer steps:** a slow LFO (0–10 V) into Quantized `CV`, `N` fully left, `ATT` fully right – two values gradually become 64.
- **Shifting mood:** a slow envelope into Stored `CV` – `BELL` moves as a whole from low to high values.
- **Wind and surf:** Fluctuating `OUT` (`SHAPE` left, slow `RATE`) into `CV` of Noise, `ATT` slightly up, `MIX` into a filter or VCA – the noise grows brighter and darker by itself.
- **Noise as a random source:** `WHITE` into Sample & Hold `IN`, a clock into `PULSE` – the classic random staircase, centred on 0 V.

---

<a id="az-notes"></a>

## 14. Notes and quirks

- **Quantized, Stored or Sample & Hold do not move:** There is no pulse at the `PULSE` input. These sections have no clock of their own.
- **CV has no effect:** `ATT` is in the centre (default, 0 %).
- **`EVEN` or `BELL` does not trigger an envelope:** intended, they are voltages. Send the pulse to the trigger input as well.
- **At N = 1, `2^N` and `N+1` both have only two steps:** Their values can still differ.
- **No gate, but pulses:** The `GATE` knob is fully left.
- **Neither pulse nor gate:** `PROB` is fully left.
- **`OUT` moves although `PROB` is at 0:** intended, `PROB` only affects pulse and gate.
- **Fluctuating seems to stand still:** At the lowest `RATE` one clock period lasts 20 seconds. With a cable in `CLOCK` the channel only runs on clock pulses.
- **`RATE` no longer shows hertz:** There is a cable in `CLOCK`; the knob then sets the ratio to the clock.
- **Noise through the integrator is almost silent:** intended, see [Integrator](#az-integrator) ([[#8. Integrator|Obsidian]]).
- **`MIX` sounds quieter on the right:** intended, the power is the same, but with `DARK` most of it lies below the audible range.
- **`ALL` follows the input instead of holding when pulses are fast:** The pulses arrive faster than the sampling window. Choose 0.1 ms in the context menu.
- **Double-clicking `RATE` gives 1.58 Hz:** This is the middle of the knob travel. Because the knob is exponential, it is the geometric mean of 0.05 and 50 Hz. Round values can be typed in by right-click.

---

<a id="az-decisions"></a>

## 15. Design decisions

- **Shift registers instead of plain random numbers.** The slight relationships between successive values make up the character of the original.
- **True pink noise at `PINK`.** The component values read from the schematic give a darker noise than labelled there; I followed the label.
- **`MIX` with a slider.** Not present in the original. While patching I missed a continuous transition between the three colours. All three take part at the same time, not just the two neighbours, and the power stays the same everywhere.
- **Polyphonic with shared knobs,** without a channel selection as on Minerva or Partita. Every channel has its own randomness anyway; differences come from polyphonic CV.
- **Attenuverters on the CV inputs.** Not present in the original, but always useful.
- **`PULSE` and `PROB` on Fluctuating.** Not present in the original, inspired by another Rack module. They free Azzardo from needing an external clock.
- **`CLOCK` per channel, `RATE` as divider and multiplier.** Not present in the original. This needs no further knob, and the channels can run at different ratios or partly free.
- **`GATE` with its own knob.** The length can be set independently of `RATE`, as a share of the clock period rather than in milliseconds. The gate therefore fits at any tempo, and a pause of one trigger width always remains at the end.
- **Pulse and gate are dropped together.** `PROB` only sets the density, not the length.
- **`SHAPE` from smooth to hard.** Smooth is the default; for other purposes I wanted steps as well.
- **`STEP` as an output of its own.** Not brought out in the original, inspired by another Rack module. Smooth and hard movement can be used at the same time. The panel has grown from 20 to 24 HP for it.
- **Full voltage range in the smooth position.** Without compensation `OUT` mostly stayed between 2 and 8 V. As a stage address for Sofonisba it hardly reached the outer stages.
- **Sampling window of 7 ms as in the original.** In Rack it also makes up for the delay with which a new value arrives over a cable.
- **`DISTRIBUTION` with a slightly larger range,** so that the centred bell sits in the middle of the knob.
- **Selectable width of the bell.** The bell of the original was too wide for me. The original remains the default so that existing patches sound the same.
- **LEDs flash instead of showing the voltage.** Quantized and Stored hold their value, so a plain voltage display was lit all the time.
