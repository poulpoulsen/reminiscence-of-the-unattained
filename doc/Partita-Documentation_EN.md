# Partita – 10-Band Filter Bank (with expander Campi)

Module in the plugin *reminiscence of the unattained* · 22 HP · polyphonic up to 16 channels · expander Campi 16 HP · as of 2026-12-08

> **Note:** Partita is an independent work, heavily inspired by the wonderful Buchla world of modules. There is no affiliation with any manufacturer; all trademarks belong to their owners. It is based on the schematic of a fixed ten-channel filter bank from the early 1970s and on a published analysis of its bandpass filters (referred to below as the "reference documentation" or "original").
>
> The name comes from Sofonisba's painting "The Chess Game", which shows her sisters Lucia, Minerva and Europa playing chess – the odd and even bands are coloured on the panel like the squares of a chessboard. The expander **Campi** is named after Bernardino Campi, Sofonisba's first teacher.

---

## Contents

1. [Overview](#pa-overview) ([[#1. Overview|Obsidian]])
2. [Panel](#pa-panel) ([[#2. Panel|Obsidian]])
3. [Bands and signal flow](#pa-bands) ([[#3. Bands and signal flow|Obsidian]])
4. [Waveform and phase](#pa-phase) ([[#4. Waveform and phase|Obsidian]])
5. [Polyphony and channel selection](#pa-poly) ([[#5. Polyphony and channel selection|Obsidian]])
6. [Campi – envelope followers and bandwidth](#pa-campi) ([[#6. Campi – envelope followers and bandwidth|Obsidian]])
7. [Context menu](#pa-menu) ([[#7. Context menu|Obsidian]])
8. [Technical details](#pa-tech) ([[#8. Technical details|Obsidian]])
9. [Patch ideas](#pa-patches) ([[#9. Patch ideas|Obsidian]])
10. [Notes and quirks](#pa-notes) ([[#10. Notes and quirks|Obsidian]])
11. [Design decisions](#pa-decisions) ([[#11. Design decisions|Obsidian]])

---

<a id="pa-overview"></a>

## 1. Overview

Partita splits a signal into ten fixed frequency bands: a lowpass (A), eight bandpasses from 200 Hz to 3.2 kHz (B–I) and a highpass (J). Each band has

- a **level knob** (audio taper, like a logarithmic pot),
- a **LEVEL CV input** that attenuates the knob by voltage,
- an **individual output** (`BAND OUT`) that delivers the band independently of the knob.

The sum of all bands is available at `SUM`, and additionally split into `ODD` (bands A C E G I) and `EVEN` (bands B D F H J). With all knobs at maximum the spectrum at `SUM` stays close to the input. Lowering individual bands cuts notches into the spectrum – hence the relationship to comb filters. Moving the bands by CV creates talking, formant-like timbres.

All filters are computed from the component values of the original, including the alternating polarity of the bands and the input and output stages.

Two polyphonic jacks bundle the bands on one cable each: `LVL POLY` controls the levels of all ten bands, `BANDS` outputs the ten band signals. In the context menu the coupling highpasses can be switched off (**DC-coupled**); band A then passes DC and slow control voltages as well.

The expander **Campi** provides an envelope as a control voltage for each band and carries the controls for the **bandwidth** of bandpasses B–I (Q, also via CV and per channel). Together with a second Partita the envelopes make a vocoder, see [Campi – envelope followers and bandwidth](#pa-campi) ([[#6. Campi – envelope followers and bandwidth|Obsidian]]).

---

<a id="pa-panel"></a>

## 2. Panel

All inputs and outputs are polyphonic; at `LVL POLY` and `BANDS`, however, the channels of the cable stand for the bands, not for voices (see 3.7 and 3.8). The ten level knobs apply **per channel**, see [Polyphony and channel selection](#pa-poly) ([[#5. Polyphony and channel selection|Obsidian]]).

### 2.1 Header

| Element | Function |
|---|---|
| `CHANNEL` (left) | selects channel 1–16 whose values the knobs should show; green digit = shown, amber = not yet applied |
| `ACTIVATE` (right) | applies the channel selection: the knobs jump to the stored values of that channel |

### 2.2 Band columns A–J

Ten columns on a 10 mm grid. Bands A C E G I are labelled in blue (colour of Section A), B D F H J in orange (colour of Section B) – like the squares of a chessboard and matching the `ODD` and `EVEN` outputs.

From top to bottom:

| Row | Function |
|---|---|
| Letter and frequency | band name A–J and nominal frequency as on the original panel (`100` … `7k`) |
| Level knob | level of the band in `SUM`/`ODD`/`EVEN`, shown in dB; left = muted (`-inf`), centre = −20 dB, right = 0 dB (default) |
| `LEVEL CV` | control voltage for the band level, attenuates the knob (0–10 V) |
| `BAND OUT` (dark plate) | band signal, **before** knob and CV |

**Value entry by right-click:** The level can be typed in dB (e.g. `-6` or `-12.5`); values below −120 dB or `-inf` give silence.

### 2.3 Inputs and outputs

| Jack | Signal |
|---|---|
| `IN` (INPUTS frame) | audio input |
| `LVL POLY` (INPUTS frame) | levels of all bands on one cable: channel 1–10 = band A–J, adds to the knob, bipolar (see 3.7) |
| `BANDS` (dark plate) | band signals A–J of the displayed voice on a 10-channel cable, before knob and CV (see 3.8) |
| `ODD` (dark plate) | sum of bands A C E G I, after knob and CV |
| `EVEN` (dark plate) | sum of bands B D F H J, after knob and CV |
| `SUM` (dark plate) | sum of all bands: `ODD` + `EVEN` |

---

<a id="pa-bands"></a>

## 3. Bands and signal flow

### 3.1 The ten bands

| Band | Type | Nominal frequency | Q | Polarity |
|---|---|---|---|---|
| A | 3rd-order lowpass | 100 Hz (−3 dB at ≈ 160 Hz) | – | inverted |
| B | bandpass | 200 Hz | 4.5 | inverted |
| C | bandpass | 350 Hz | 5.4 | not inverted |
| D | bandpass | 500 Hz | 5.9 | inverted |
| E | bandpass | 700 Hz | 5.4 | not inverted |
| F | bandpass | 1 kHz | 6.0 | inverted |
| G | bandpass | 1.4 kHz | 5.2 | not inverted |
| H | bandpass | 2 kHz | 7.0 | inverted |
| I | bandpass | 3.2 kHz | 3.7 | not inverted |
| J | 3rd-order highpass | 7 kHz per panel (−3 dB at ≈ 3.9 kHz) | – | not inverted |

The Q of the bandpasses is the original calibration. With Campi it can be changed per band from ⅛× to 16×, see 6.4.

The panel labels of A and J follow the original and are only approximate: the lowpass reaches somewhat higher, the highpass starts considerably earlier than labelled. The bandpasses sit exactly on their nominal frequency.

**Polarity:** As in the original, A, B, D, F and H are fed from the input signal, C, E, G, I and J from an inverted copy. Neighbouring bands therefore mostly have opposite polarity (exceptions: A/B and I/J). This smooths the sum in the transitions and is part of the sound, see [Waveform and phase](#pa-phase) ([[#4. Waveform and phase|Obsidian]]).

### 3.2 Level knobs

The knobs have an audio taper like the logarithmic pot of the original: gain = position^3.32. The centre is therefore at −20 dB, a quarter at −40 dB. The tooltip shows the value in dB.

| Position | Level |
|---|---|
| 100 % | 0 dB (default) |
| 75 % | −8.3 dB |
| 50 % | −20 dB |
| 25 % | −40 dB |
| 0 % | muted |

The knobs act on `SUM`, `ODD` and `EVEN`, **not** on the individual outputs.

### 3.3 LEVEL CV

The voltage at `LEVEL CV` attenuates the knob – the knob is the maximum level:

- **10 V** = knob value (no attenuation)
- **unpatched** = same as 10 V
- **0 V or negative** = muted
- in between exponential, about **6 dB per volt**

| Voltage | Attenuation |
|---|---|
| 10 V | 0 dB |
| 9 V | −6 dB |
| 8 V | −12 dB |
| 5 V | −30 dB |
| 1 V | ≈ −60 dB |
| 0 V | muted |

The curve is shifted so that it ends exactly at zero at 0 V; above about 1 V it is practically a pure 6 dB-per-volt curve. Campi's outputs use the same curve – Campi A–J into LEVEL CV A–J therefore transfers level differences in the right proportion.

A mono cable at `LEVEL CV` acts on all channels.

To control all ten levels with one cable, or to raise bands above the knob setting, use `LVL POLY` (see 3.7). `LEVEL CV` still attenuates afterwards.

### 3.4 Individual outputs `BAND OUT`

Each individual output delivers the band right after the filter, **before** the level knob and LEVEL CV – as in the original. This lets you tap single bands and process them externally, regardless of what is heard in the sum. The polarity follows the table in 3.1. The same signals are available bundled at `BANDS` (see 3.8).

### 3.5 ODD, EVEN and SUM

`ODD` (A C E G I) and `EVEN` (B D F H J) are two interleaved partial sums, each after knob and CV. `SUM` is exactly `ODD` + `EVEN`.

With all knobs at maximum the frequency response of `ODD` and `EVEN` shows notches of about 14–18 dB between their own bands – where a band of the other group sits. Spread over two channels (e.g. `ODD` left, `EVEN` right) this gives a wide stereo image that adds up to the full spectrum again in mono.

The summed frequency response is not entirely flat: between 150 Hz and 4 kHz it varies by a few dB. This is inherent in the design (see 4).

### 3.6 Levels

Partita is not an attenuator: at the band centre the bands are slightly **above** the input level. Computed with the engine at 48 kHz, sine with 5 V peak, all knobs at maximum:

| Band (test frequency) | `BAND OUT` | `SUM` |
|---|---|---|
| A (60 Hz) | +0.2 dB | +1.5 dB |
| B (200 Hz) | +3.3 dB | +4.9 dB |
| C – G | +1.9 dB | +1.9 … +2.5 dB |
| H (2 kHz) | +3.4 dB | +1.6 dB |
| I (3.2 kHz) | +1.8 dB | +4.8 dB |
| J (10 kHz) | −0.2 dB | +0.8 dB |

A 10 Vpp signal can therefore come out at `SUM` with almost 18 Vpp. There is no limiting; the following mixer or VCA should be able to handle this.

As in the original, input and output are AC-coupled (highpass about 10 Hz each): DC offsets are removed. For control voltages this can be switched off in the context menu, see 3.9.

### 3.7 LVL POLY (polyphonic level input)

Jack `LVL POLY` in the INPUTS frame. One cable controls the levels of all ten bands: channel 1 = band A … channel 10 = band J. Channels above 10 are ignored, missing channels count as 0 V. A **mono cable** acts on all bands equally.

- **Adds to the knob:** The knob position is converted into the equivalent control voltage (knob fully down = 0 V, 0 dB = 10 V). The voltage at `LVL POLY` is added, the sum is limited to 0–10 V and converted into a level with the same curve as `LEVEL CV` (6 dB per volt, see 3.3).
- **Bipolar:** Positive voltage raises the level (up to 0 dB at most), negative voltage lowers it. Without a cable or at 0 V, exactly the knob setting applies.
- **Knob at zero:** `LVL POLY` then has full control; 10 V gives full level.
- **Same for all voices:** The channels of `LVL POLY` are bands, not voices. The value applies to all voices, and `LVL POLY` does not count towards the number of voices (see 5).
- The individual `LEVEL CV` A–J inputs still attenuate afterwards as usual.

| Knob | −3 V | 0 V | +3 V | +10 V |
|---|---|---|---|---|
| 0 dB | −18 dB | 0 dB | 0 dB | 0 dB |
| −20 dB (centre) | −39 dB | −20 dB | −2 dB | 0 dB |
| fully down | muted | muted | −43 dB | 0 dB |

### 3.8 BANDS (polyphonic output)

Jack `BANDS` on the dark plate in the OUTPUTS frame. It carries the ten band outputs A–J on one cable with 10 channels: channel 1 = band A … channel 10 = band J. Like `BAND OUT`, `BANDS` is taken **before** level knob and CV; polarity as in 3.1.

Because the channels of the cable are used for the bands, `BANDS` carries **one voice** only: the displayed one, i.e. the one selected with `CHANNEL` and confirmed with `ACTIVATE`. If fewer voices are running than the displayed number, `BANDS` outputs 0 V.

### 3.9 DC coupling

Right-click the module → **DC-coupled (no 10 Hz highpass)**. The setting is saved with the patch; default is off.

Like the reference circuit, Partita has a coupling capacitor at the input and one before the summed outputs. Both act as highpass filters at about 10 Hz and keep DC and very slow fluctuations away from the outputs. With **DC-coupled** these two highpasses are removed; the input and output stages become plain amplifiers.

Only one band benefits from this: **A**, the lowpass. It passes DC and slow modulation. All other bands still block DC because their filters themselves have a capacitor in the signal path (bandpasses B–I and highpass J pass nothing at 0 Hz). This makes Partita usable for control voltages as well: band A and `ODD`/`SUM` carry the slow part, the other bands the faster ones.

#### Why DC at the input produces voltages at the outputs

Example: 1 V DC at the input, level knob A at 0 dB, nothing patched into `LEVEL CV` A. The outputs then show

- `BAND OUT` A −1.18 V,
- `ODD` and `SUM` −1.34 V each,
- `EVEN` and all other band outputs 0 V.

At DC, capacitors carry no current. What remains are the resistor ratios of the amplifier stages the signal passes on its way from input to output:

1. **Input stage (inverting):** gain −39k / 33k = **−1.18**. 1 V becomes −1.18 V. This voltage feeds the left column of the filter bank, to which band A belongs.
2. **Band A (lowpass with voltage follower):** At DC no current flows through the filter capacitors, nothing drops across the resistors, and the follower passes the voltage unchanged: gain **1**. Hence −1.18 V at `BAND OUT` A (+1.45 dB). The band output sits before level knob and CV, so they have no effect here.
3. **All other bands:** Bandpasses B–I and highpass J have a capacitor in the signal path and output nothing at 0 Hz, i.e. **0 V**. DC coupling does not change this, since these capacitors belong to the filters, not to the coupling stages.
4. **Summing path:** At DC only band A arrives here. It passes two inverting stages:
   - summing amplifier: −56k / 33k = **−1.70**
   - output stage: −22k / 33k = **−0.67**
   - together: (−1.70) × (−0.67) = **+1.13**; the two inversions cancel.
5. **Result:** `SUM` = −1.18 × 1 × 1.13 = **−1.34 V** (+2.5 dB). Band A belongs to `ODD` (A C E G I), the other `ODD` bands contribute nothing at 0 Hz, so `ODD` = `SUM`. `EVEN` (B D F H J) contains only bands that block DC and stays at 0 V.

The **negative sign** is not a bug but follows the circuit: the left column is inverted once in the input stage, the summing path inverts twice, leaving one inversion overall (see also the polarity in 3.1). Control voltages sent through Partita therefore come out **inverted** and slightly amplified at A, `ODD` and `SUM` (A ×1.18, `SUM` ×1.34). Level knob A and `LEVEL CV` A act on `ODD` and `SUM` as usual, not on `BAND OUT` A.

Without DC coupling the two coupling capacitors block, and DC at the input gives 0 V at all outputs.

**Note:** With DC coupling, a DC component (offset) of an audio signal also appears at A, `ODD` and `SUM`. For pure audio use, leave the option off.

---

<a id="pa-phase"></a>

## 4. Waveform and phase

Partita noticeably changes the shape of a waveform even with all level controls at maximum, while the spectrum at the SUM output stays close to the input. A sawtooth, for example, does not come out as a sawtooth: the steep edge disappears and spikes with a short ringing appear instead.

This is not a bug but a property of any filter bank of this kind:

- **Phase shift per band:** Each bandpass shifts the phase of the harmonics in its range by more than 180°. Harmonics between two bands receive contributions from both bands with different phase.
- **Alternating polarity:** Neighbouring bands mostly have opposite polarity (as in the reference circuit, see 3.1). In the transitions their contributions add or cancel, which also causes the ripple of a few dB in the summed frequency response.
- **Different delays:** Narrow bandpasses at low frequencies delay more than the high ones. As a rough guide, the delay at the band centre is Q/(π·f): about 7 ms at 200 Hz, 2 ms at 1 kHz, 0.4 ms at 3.2 kHz. The fundamental therefore arrives later than the upper harmonics.

A waveform such as a sawtooth only exists when all harmonics keep a specific phase relationship. When that relationship shifts, the shape changes even though the level of each harmonic stays almost the same. A spectrum analyser therefore shows hardly any difference, an oscilloscope a clear one.

A sine wave stays a sine wave; it is only shifted and, depending on frequency, slightly louder or quieter.

The ear is not very sensitive to static phase shifts, so with all controls fully up the signal still sounds close to the original. The character of the filter bank becomes audible as soon as bands are lowered or modulated by CV.

---

<a id="pa-poly"></a>

## 5. Polyphony and channel selection

Partita processes up to 16 channels. Each channel has its own values for all ten level knobs (160 knobs in total) – e.g. a different timbre for every voice.

**Operation as on Minerva:**

1. Select the channel with `CHANNEL` (digit turns amber).
2. Press `ACTIVATE` – the knobs now show the values of that channel (digit green).
3. Adjust the knobs; they act on this channel only.

**Right-clicking a level knob** offers three entries, each undone in one step:

| Entry | copies the value to |
|---|---|
| **Apply to all 16 channels** | the same band in all channels |
| **Apply to all 10 bands** | all bands of the displayed channel |
| **Apply to all bands and channels** | all 160 knobs |

Applying "bands" and then "channels" does **not** reach all knobs, because "channels" only affects the band of the clicked knob. For "everything to one value" use the third entry.

**Channel count:** By default it follows the input with the most channels – `IN`, one of the ten `LEVEL CV` inputs or, with Campi docked, one of the eight `Q CV` inputs (Auto, at least 1). `LVL POLY` does not count, because its channels are bands. In the context menu it can be fixed to 1–16.

- A mono signal at `IN` is fed to all channels. With a polyphonic CV cable this creates several differently filtered versions of the same signal.
- If a polyphonic cable carries fewer channels than are running, the remaining ones get 0 V – at `LEVEL CV` this means: muted.

**"(channel n)" in tooltips:** A knob's tooltip names the channel whose values are currently displayed – not how many channels are running.

**`BANDS` follows the display:** The polyphonic output `BANDS` carries the bands of the displayed channel. Switching with `CHANNEL`/`ACTIVATE` therefore also changes the voice at `BANDS`.

**Processing in groups of four:** Partita always processes four channels at once internally. 1–4 channels therefore cost the same; the load only rises in steps from 5, 9 and 13 channels.

---

<a id="pa-campi"></a>

## 6. Campi – envelope followers and bandwidth

Campi (16 HP) has two halves:

- **left:** an envelope as a control voltage for each of the ten bands. It measures the band signal right after the filter, i.e. before the level knob and LEVEL CV: Campi shows what is in the input signal, regardless of the knob settings.
- **right** (`BANDWIDTH`): a knob and a CV input for the Q, i.e. the bandwidth, of each bandpass B–I, see 6.4.

### 6.1 Panel

| Element | Function |
|---|---|
| `LINK` | lights up while Campi is served by a Partita |
| **ATTACK** | rise time 1–100 ms (default 5 ms), shared by all bands |
| **RELEASE** | fall time 10 ms–2 s (default 100 ms), shared by all bands |
| `ENVELOPE OUT` A–J | ten outputs in two columns: left A C E G I (blue), right B D F H J (orange), row by row in band order (A B / C D / … / I J) |
| `BANDWIDTH` B–I | one row per bandpass: band name, knob `Q`, input `Q CV` |

### 6.2 Outputs

- **Logarithmic, 1 V per 6 dB.** A fully driven band (10 Vpp sine at the band centre) gives just under 10 V, 6 dB quieter gives 1 V less, silence 0 V. With a long attack the voltage follows the average rather than the peaks (up to about 0.65 V less).
- The curve matches Partita's LEVEL CV inputs: Campi outputs A–J of one Partita into LEVEL CV A–J of a second Partita transfer the spectrum of the first signal onto the second (vocoder).
- **Polyphonic:** as many channels as the Partita.
- ATTACK and RELEASE only act on level changes. With a steady signal the voltage stays still (e.g. 6.2 V with a sawtooth), and the knobs show no visible effect.

### 6.3 Docking

- Campi to the **right** of a Partita always belongs to it.
- Campi to the **left** of a Partita belongs to it if there is no other Partita to the left of Campi and the Partita has no Campi of its own on its right.
- A Partita serves at most one Campi.
- In the row "Partita 1 | Campi | Partita 2", Campi belongs to Partita 1 – the usual vocoder layout.
- Without a Partita all outputs are at 0 V and `LINK` is dark.
- The followers are only computed while at least one Campi output is patched. When the first cable is plugged in, they start at 0 V.
- The bandwidth applies as soon as Campi is docked (`LINK` lit), regardless of the jacks. Without Campi the bands run at their original Q.

### 6.4 Bandwidth (Q)

The `Q` knob of a band multiplies the original Q by a factor. Higher Q means a narrower band: at twice the Q the band is half as wide. The frequency stays fixed.

| Knob position | Factor | Band F (1 kHz): Q | −3 dB width |
|---|---|---|---|
| left | ¼× | 1.5 | ≈ 1 octave |
| centre (default) | 1× | 6.0 | ≈ ¼ octave |
| — | 2× | 12 | ≈ ⅛ octave |
| right | 8× | 48 | ≈ 1/32 octave |

The tooltip shows factor and Q, e.g. `Band F (1 kHz) Q: 2× (Q 12.0)`. A factor can be typed in via right-click (e.g. `3`); **Apply to all 8 bands** copies the value to all bandpasses (one undo step).

**`Q CV`:**

- bipolar and added to the knob, **1 V = factor 2**: +1 V halves the bandwidth, −1 V doubles it
- 0 V when unpatched
- **per channel:** a polyphonic cable gives every voice its own bandwidth, a mono cable acts on all channels
- knob and CV together are limited to **⅛× to 16×**; the knob alone covers ¼× to 8×

**Level:** A narrower band passes less energy. To keep it sounding about equally loud, the peak at the band centre rises by **3 dB per doubled Q** by default. A broadband signal (noise, sawtooth) therefore stays about equally loud overall, while a sine at the band centre gets louder. This can be changed in Campi's context menu, see [Context menu](#pa-menu) ([[#7. Context menu|Obsidian]]).

| Factor | Peak, default (+3 dB) | constant | like the trimmer (+6 dB) |
|---|---|---|---|
| ¼× | −6 dB | 0 dB | −12 dB |
| 1× | 0 dB | 0 dB | 0 dB |
| 2× | +3 dB | 0 dB | +6 dB |
| 8× | +9 dB | 0 dB | +18 dB |
| 16× | +12 dB | 0 dB | +24 dB |

These values add to the levels in 3.6 and also apply to the individual outputs `BAND OUT`.

**Ringing:** The narrower the band, the longer it rings after an impulse (time constant about Q/(π·f)). At 8× this is roughly 60 ms at 200 Hz and 9 ms at 2 kHz, twice that at 16×. The bands never oscillate on their own, not even at 16×.

**Sum:** Wide bands overlap more. Because of the alternating polarity (3.1) the sum then shows deeper dips between the bands. Narrow bands leave gaps and make the comb-filter character more obvious.

**Campi envelopes:** The followers' reference level is calculated for the original Q. With a different Q the voltage for the same signal shifts according to the band's level.

---

<a id="pa-menu"></a>

## 7. Context menu

| Entry | Options | Default |
|---|---|---|
| **Channels** | Auto / 1–16 | Auto |
| **DC-coupled (no 10 Hz highpass)** | on / off | off |

The settings are saved with the patch, as are the selected and the displayed channel. For DC coupling see 3.9.

**Campi:**

| Entry | Options | Default |
|---|---|---|
| **Band peak level vs. Q** | Constant peak / +3 dB per doubled Q / +6 dB per doubled Q (like the trimmer) | +3 dB per doubled Q |

Applies to all bandpasses and is saved with the patch. "+6 dB" matches the behaviour of the trimmer in the original (the peak rises with Q), "Constant peak" keeps the peak fixed (the band gets quieter overall the narrower it is).

---

<a id="pa-tech"></a>

## 8. Technical details

- **Model:** Each band is computed independently; the taps of the input divider are ideal (no loading by the neighbouring bands). The bandpasses are 3rd-order active filters; their transfer function comes from the component values, the trimmer settings from the reference documentation. Lowpass and highpass are 3rd-order Sallen-Key filters.
- **Discretisation:** Each filter is split into a biquad and a first-order section and converted bilinearly with prewarping to the band centre (lowpass to 100 Hz, highpass to 4 kHz). For bandpasses B–I the biquad part runs as a trapezoidal SVF (state-variable filter); at the original Q it is mathematically identical to the bilinear biquad (measured difference below −70 dB, rounding only). The very high poles of the feedback capacitors (28–72 kHz) are replaced near the Nyquist limit by a matched first-order filter, so that there is no treble loss at 15–18 kHz at 44.1/48 kHz.
- **Accuracy:** Against the analogue model at 44.1/48/96/192 kHz up to 0.2 × sample rate at most 0.9 dB deviation, `SUM` up to 15 kHz within ±0.55 dB; peaks on the nominal frequency (±0.3 %).
- **Deviation from the complete circuit:** In the real device the bands load each other. Compared with an analysis of the complete circuit, the model deviates at `SUM` by 0.6 dB on average, at most 1.9 dB, mainly above 3 kHz and in the dips.
- **Input/output stage:** input −1.18 (+1.45 dB) with a highpass at about 10 Hz; output with a coupling highpass at about 10 Hz and the level correction of the last stage noted in the original (together ×1.13). With **DC-coupled** both stages become plain gains without highpass (see 3.9).
- **Sample rate:** On a change the coefficients are recomputed and all filter states are reset. Toggling **DC-coupled** only recomputes the coefficients; the filters keep running, so there is no click.
- **Polyphony:** The coefficients are shared by all channels; each block of four channels has its own state and is processed with SIMD. The knob curve is only recomputed on change; an unpatched LEVEL CV input is not computed.
- **`LVL POLY`:** On every knob change the equivalent voltage is computed (inverse of the CV curve, knob fully down = 0 V). With a cable, the level of each sample results from knob voltage + poly CV through the CV curve; without a cable nothing extra is computed.
- **Bandwidth:** In the SVF the frequency stays fixed and Q is changed only through k = 1/Q. It can therefore be modulated every sample and per channel without redesigning coefficients, and the filter stays stable under any modulation (tested with random jumps between ⅛× and 16× on every sample). At all factors the peak stays within 0.2 % of the nominal frequency. Extra cost: practically none with Campi and no `Q CV`, about half again as much with CV on all eight bands.
- **Campi:** rectifier plus attack/release smoothing per band, followed by a logarithm. Reference level per band = peak of the band signal for a 10 Vpp sine at the band centre (A: 60 Hz, J: 10 kHz). Campi only carries jacks and knobs; followers and bandwidth are computed by Partita.
- **Bypass:** `IN` → `SUM`.

---

<a id="pa-patches"></a>

## 9. Patch ideas

- **Vocoder:** Partita 1 | Campi | Partita 2 side by side. Speech or a drum loop into `IN` of Partita 1, Campi A–J into `LEVEL CV` A–J of Partita 2, a harmonically rich carrier (sawtooth, noise, chord) into `IN` of Partita 2. `SUM` of Partita 2 sounds with the spectrum of the first signal. Short ATTACK (2–5 ms) for intelligibility, RELEASE 50–150 ms.
- **Talking timbres:** Sawtooth into `IN`, a few bands lowered, slow LFOs (with offset, 0–10 V) into two or three neighbouring `LEVEL CV` inputs – the formants wander.
- **Spectral sequencer:** Outputs of Sofonisba or Lucia (0–10 V) into several `LEVEL CV` inputs. Each stage gives a different timbre; with Slope the transitions glide.
- **Envelope on the highs:** An envelope (e.g. Europa) into `LEVEL CV` H, I and J – bright attack, dark decay. The low bands stay at knob level without cables.
- **Wide stereo:** `ODD` left, `EVEN` right. In mono this adds up to the full spectrum again.
- **Ten voices from noise:** Noise into `IN`, the individual `BAND OUT` outputs into ten VCAs or low-pass gates (e.g. Anna-Maria) – each band becomes its own tuned noise voice.
- **Comb effect:** Lower every second band completely (or listen only to `ODD` or `EVEN`) – the spectrum gets regular gaps.
- **Each voice its own colour:** Polyphonic signal into `IN`, different knob values per channel via `CHANNEL`/`ACTIVATE`.
- **Resonance sweep:** All `Q` knobs far right (e.g. 6×), a slow bipolar LFO into several `Q CV` – the filter bank moves between smooth pass-through and ringing single tones. With impulses or short clicks at `IN` it sounds like tuned resonators.
- **Wide attack, narrow decay:** An envelope (e.g. Europa) inverted via an attenuverter into `Q CV` – the attack is broadband, during the decay the bands close in.
- **Wide bands like the later rebuild:** A later rebuild of the circuit omits the voltage divider at the input; there the bandpasses receive about 20 dB more signal and have to be calibrated to about Q 1.2–1.4 for the same summed level – three to five times as wide as in the original. Campi gets you this character: all `Q` knobs fully left (¼×, Q about 0.9–1.7) and "Constant peak" in Campi's context menu. The bands then overlap strongly, and Partita sounds more like a graphic equaliser than a comb filter. Not modelled is the clipping of individual bands at high levels that can occur in that rebuild.
- **Own bandwidth per voice:** Polyphonic velocity or aftertouch into `Q CV` – harder notes sound narrower and more tonal.
- **Campi as a modulation source:** Campi J (highs) into a trigger or gate input via a comparator – sibilants or hi-hats trigger events. Campi A (bass) as ducking CV for a VCA.
- **Spectrum on one cable:** Combine ten LFOs or sequencer stages into one 10-channel cable with a merge module and patch it into `LVL POLY` – all knobs at −20 dB, the modulation raises and lowers the bands around this centre. A mono LFO at `LVL POLY` moves all bands together (a tremolo that keeps the knob ratios).
- **Vocoder with one cable:** Campi A–J via a merge module (channels 1–10) into `LVL POLY` of the second Partita, its knobs fully down – Campi alone controls the levels.
- **Process bands individually:** `BANDS` into a polyphonic VCA, reverb or delay; the ten bands are treated there as ten voices, e.g. each with its own modulation. Then recombine with a polyphonic mixer.
- **Split a control voltage:** With **DC-coupled**, a random or noisy control voltage into `IN` – band A delivers the slow contour (inverted, see 3.9), bands B–J the fast parts.

---

<a id="pa-notes"></a>

## 10. Notes and quirks

- **Waveform on the scope changed, spectrum the same:** intended, see [Waveform and phase](#pa-phase) ([[#4. Waveform and phase|Obsidian]]).
- **Individual output does not react to the knob:** intended, `BAND OUT` is before knob and CV.
- **Band muted although the knob is open:** `LEVEL CV` has a cable with 0 V or a negative voltage – or a polyphonic cable with fewer channels than are running.
- **Bipolar LFO at `LEVEL CV`:** The negative half mutes the band. For an even swing use a unipolar LFO (0–10 V) or an offset.
- **Unpatched = 10 V:** A band without a CV cable sounds at the knob value.
- **A and J reach differently than labelled:** lowpass A is −3 dB at about 160 Hz, highpass J at about 3.9 kHz (panel: 100 and 7k, as in the original).
- **`SUM` louder than the input:** up to about +5 dB at the band centre, see 3.6.
- **No control voltages:** input and output remove DC (highpass about 10 Hz). Switch on **DC-coupled** in the context menu, see 3.9.
- **With DC-coupled, voltage at A, `ODD` and `SUM` although only DC is at the input:** intended; band A passes DC, inverted and slightly amplified (1 V gives −1.18 V at A, −1.34 V at `ODD`/`SUM`). Explanation in 3.9.
- **Offset at the output with DC-coupled:** the audio signal has a DC component; switch the option off for audio.
- **`LVL POLY` does not raise any further:** with the knob at 0 dB the level is already at maximum; positive voltage only acts below that.
- **`LVL POLY` with too few channels:** missing bands get 0 V, i.e. exactly the knob setting (not muted as with `LEVEL CV`).
- **`BANDS` outputs 0 V:** the displayed voice is not running (e.g. channel 5 displayed, but only 4 voices active).
- **"Apply to all 10 bands", then "Apply to all 16 channels", and some knobs still differ:** the second entry only affects one band. For all 160 knobs use "Apply to all bands and channels".
- **Campi knobs without visible effect:** ATTACK and RELEASE only show on level changes, not with a steady signal.
- **Bandwidth has no effect:** Campi is not docked (`LINK` dark) – without Campi the original Q applies. A and J (low-/highpass) have no Q control.
- **Band rings for a long time:** intended at high factors, see 6.4. It cannot oscillate on its own.
- **Band much louder at high Q:** default behaviour (+3 dB per doubled Q). For a constant peak choose "Constant peak" in Campi's context menu.
- **Campi outputs 0 V, `LINK` dark:** no suitable neighbour, or the Partita already serves another Campi (see 6.3).

---

<a id="pa-decisions"></a>

## 11. Design decisions

- **Simplified model with independent bands.** The complete circuit would be a coupled system with twelve states per bus, three to four times as expensive and harder to test and extend. The deviation at `SUM` is 0.6 dB on average. The basis is the original schematic with the voltage divider at the input, not a later rebuild without divider (where the bands are considerably wider).
- **Trimmer settings from the reference documentation.** The trimmer values come from a published analysis; with them all bandpasses sit on their nominal frequency with the Q of the original.
- **Polarity as in the original.** The alternating polarity of the bands is kept, even though it changes the waveform (see 4). Phase compensation by allpass would not be faithful to the original and is not planned.
- **CV attenuates, knob = maximum level.** 10 V equals the knob value, unpatched counts as 10 V. A band without a cable stays playable as usual, and a modulation source can never raise it above the set level.
- **Exponential CV curve, 6 dB per volt,** fully off at 0 V. A linear CV would have squeezed the musically important range between −20 and −60 dB into a few hundred millivolts.
- **Level knobs with audio taper,** like the logarithmic pot of the original; centre −20 dB. Rotary knobs instead of sliders, default 0 dB.
- **Individual outputs before knob and CV,** as in the original.
- **Additional outputs `ODD` and `EVEN`.** Not present in the original. The interleaved partial sums are useful for stereo and comb effects; `SUM` remains exactly their sum.
- **Polyphonic following the Minerva pattern.** Up to 16 channels, all level knobs per channel via `CHANNEL`/`ACTIVATE`. In addition to "Apply to all 16 channels" I wanted "Apply to all 10 bands"; since the two in sequence do not reach all knobs, "Apply to all bands and channels" was added.
- **Envelope followers as a separate expander (Campi).** Inspired by a follower expander of another filter bank module in Rack. Shared ATTACK/RELEASE knobs instead of ten pairs, logarithmic output matching `LEVEL CV`, so that Partita → Campi → Partita is a vocoder without conversion. Campi computes nothing itself (like Bianca); the followers run in Partita, and only while a Campi output is patched.
- **Bandwidth on Campi.** In the original mainly one trimmer sets the Q, but it also shifts frequency and level and makes the band oscillate near the end stop. As a control I wanted the Q alone. The knobs sit on Campi, widened to 16 HP for this: no further expander, no chain detection, and Partita keeps its width.
- **One Q knob per band, global; CV per channel.** Eight more knobs per channel would hardly be usable with `CHANNEL`/`ACTIVATE`. For different bandwidths per voice, use a polyphonic cable at `Q CV`.
- **Factor on the original Q, ¼× to 8×, centre = original.** Old patches sound unchanged. With CV (1 V = factor 2, bipolar, additive) at most ⅛× to 16× – a hard limit instead of self-oscillation.
- **Peak +3 dB per doubled Q as default.** With a constant peak narrow bands would get quieter overall, with +6 dB (like the trimmer) very loud at high factors. The middle way keeps noise and harmonically rich signals about equally loud; the other two behaviours are available in the context menu.
- **Trapezoidal SVF instead of a biquad.** Same curve at the original Q, but Q can be modulated per sample while the filter stays stable; the processing cost stays practically the same.
- **Docking rule for Campi.** Right before left, a Partita serves at most one Campi; this makes Campi in "Partita 1 | Campi | Partita 2" belong unambiguously to the first Partita.
- **Outputs on a dark plate,** as on Europa and Asdrubale; `ODD` and `EVEN` in lightened section colours.
- **Bypass `IN` → `SUM`.**
- **DC coupling as an option.** The coupling highpasses of the reference circuit remain the default; they can be switched off so that band A passes slow control voltages as well. I deliberately kept the inversion of the left column, even though control voltages come out inverted as a result.
- **`LVL POLY` adds instead of attenuating.** Unlike `LEVEL CV`, the poly input adds to the knob setting and is bipolar, so one cable can raise or lower a whole spectrum. Its channels stand for bands, so the value applies to all voices.
- **`BANDS` for the displayed voice.** One cable cannot carry ten bands for sixteen voices; I chose the voice currently shown on the panel.
