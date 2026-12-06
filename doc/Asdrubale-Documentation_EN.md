# Asdrubale – Frequency Shifter and Balanced Modulator

Module of the plugin *reminiscence of the unattained* · 20 HP · polyphonic up to 16 channels · as of 2026-12-06

> **Note:** Asdrubale is an independent work, heavily inspired by the wonderful Buchla world of modules. There is no affiliation with any manufacturer; all trademarks belong to their respective owners. It is based on schematics and documents of an analog frequency shifter with balanced modulator from the early 1970s (referred to below as "reference documentation" or "the original").
>
> The name comes from Asdrubale Anguissola, the only brother of Sofonisba.

---

## Contents

1. [Overview](#as-overview) ([[#1. Overview|Obsidian]])
2. [Panel](#as-panel) ([[#2. Panel|Obsidian]])
3. [Frequency shifter](#as-fs) ([[#3. Frequency shifter|Obsidian]])
4. [Balanced modulator](#as-bm) ([[#4. Balanced modulator|Obsidian]])
5. [Polyphony and channel selection](#as-poly) ([[#5. Polyphony and channel selection|Obsidian]])
6. [Context menu](#as-menu) ([[#6. Context menu|Obsidian]])
7. [Technical details](#as-tech) ([[#7. Technical details|Obsidian]])
8. [Patch ideas](#as-patches) ([[#8. Patch ideas|Obsidian]])
9. [Notes and quirks](#as-notes) ([[#9. Notes and quirks|Obsidian]])
10. [Design decisions](#as-decisions) ([[#10. Design decisions|Obsidian]])

---

<a id="as-overview"></a>

## 1. Overview

Asdrubale combines two devices in one module:

- **Frequency shifter** (upper section): shifts every frequency component of a signal by the same amount in hertz – upwards (`SUM`) and at the same time downwards (`DIFF`). Unlike a pitch change, the spacing between partials stays the same while their ratios change. Harmonic sounds become inharmonic, bell-like or metallic; small shifts (a few hertz) create beating and phasing-like movement. A built-in sine oscillator provides the reference (1 Hz … 1 kHz); alternatively an external reference can be used.
- **Balanced modulator** (lower section): a ring modulator (`RING`) plus a voltage-controlled crossfader (`VAR`) that moves continuously between the unprocessed input signal and the ring modulation.

Both sections can be used independently. If the reference input of the balanced modulator is left empty, it receives the internal oscillator of the frequency shifter – ring modulation without an extra module.

By default the phase shifters are modelled from the component values of the original (**Analog** mode). As with the original, a faint residual sideband remains audible. The **Ideal** mode in the context menu suppresses it almost completely.

---

<a id="as-panel"></a>

## 2. Panel

All inputs and outputs are polyphonic. All knobs and switches (except channel selection) are set **per channel**, see [Polyphony and channel selection](#as-poly) ([[#5. Polyphony and channel selection|Obsidian]]).

### 2.1 Header

| Element | Function |
|---|---|
| `CHANNEL` (left of the name) | selects the channel 1–16 whose values the knobs should show |
| `ACTIVATE` (right of the name) | applies the channel selection: the knobs jump to the stored values of that channel |

### 2.2 Frequency shifter (upper section, blue)

**Typing values (right-click):** All Asdrubale knobs, including those of the balanced modulator, accept typed values with either a comma or a point as the decimal separator (`7,5` and `7.5` are the same). The **REFERENCE** knob also accepts the frequency as a note:

- **Number in Hz:** e.g. `261.6` or `440`
- **Note name:** e.g. `c4`, `a#3`, `db5` – sets the frequency of that note (C4 = 261.6 Hz, A4 = 440 Hz)
- **Note name with "v":** e.g. `c4v` or `a4v` – works the same here as without the "v"

Values outside 1 Hz … 1 kHz are clamped (e.g. `c6` = 1046 Hz → 1 kHz). Note names require a recent version of Rack.

Row of knobs, each with its input jack below (REF SOURCE has two jacks below it: `GATE` on the left, `REF` on the right):

| Knob | Jack below | Function |
|---|---|---|
| **CTRL** (small, ⊖/⊕) | `CTRL` | attenuverter for the control voltage at `CTRL`; full ⊕ = +100 Hz/V, centre = no effect, full ⊖ = −100 Hz/V |
| **REFERENCE** (large) | `SIG` | frequency of the internal oscillator, 1 Hz … 1 kHz, exponential; centre ≈ 31.6 Hz. `SIG` is the audio input of the frequency shifter |
| **FM** (small) | `MOD` | attenuator for `MOD`, per channel, cubic curve; tooltip and text entry in percent ("% of MOD"). No effect without a cable at `MOD` |
| **REF SOURCE** (INT/EXT) | `GATE`, `REF` | source of the reference: internal oscillator (INT) or the signal at `REF` (EXT). With `GATE` patched, the gate switches per channel (high = EXT) and the switch is locked, see [Reference: internal or external](#as-ref) ([[#3.2 Reference: internal or external\|Obsidian]]) |

Outputs (dark plate):

| Jack | Signal |
|---|---|
| `DIFF` | input signal shifted down (frequency − reference) |
| `SUM` | input signal shifted up (frequency + reference) |
| `REF OUT` | sine of the internal oscillator, ±5 V – even when REF SOURCE is set to EXT |

### 2.3 Balanced modulator (lower section)

| Element | Function |
|---|---|
| **MODULATION** (small, ⊖/⊕, above `CTRL`) | attenuverter for the control voltage at `CTRL` of the lower section |
| **ZERO – RING** (large) | base position of the crossfade at `VAR`: left = unprocessed signal, right = full ring modulation |
| `CTRL` | control voltage for the crossfade; 0 … 10 V = full travel (with MODULATION at full ⊕) |
| `SIG` | audio input of the balanced modulator |
| `REF` | reference (modulator) for the ring modulation; empty → internal oscillator of the frequency shifter (can be switched off) |

Outputs (dark plate):

| Jack | Signal |
|---|---|
| `RING` | ring modulation `SIG` × `REF` |
| `VAR` | crossfade between `SIG` and `RING` |

---

<a id="as-fs"></a>

## 3. Frequency shifter

### 3.1 How it works

Two parallel allpass chains split the input signal into two components that are about 90° apart in phase across the whole audio range. As in the original, the reference passes through a second, identical network. Two multipliers and a summer then produce:

- **SUM** – only the upper sideband: every partial is raised by the reference frequency.
- **DIFF** – only the lower sideband: every partial is lowered by the reference frequency.

Example: 1 kHz sine at `SIG`, REFERENCE 200 Hz → `SUM` 1200 Hz, `DIFF` 800 Hz.

Level: a ±5 V signal with the internal reference (±5 V) gives ±5 V at `SUM` and `DIFF`.

A ring modulator would deliver both sidebands at once (800 Hz **and** 1200 Hz); the frequency shifter separates them.

**Important:** the signal to be shifted goes into `SIG` of the **upper** section. `SIG` of the lower section only affects `RING` and `VAR`.

<a id="as-ref"></a>

### 3.2 Reference: internal or external

**What the reference is:** The frequency shifter moves every frequency in the input signal by the same amount in hertz. That amount is supplied by the reference – a sine at exactly this frequency. A reference of 100 Hz means: 1000 Hz becomes 1100 Hz at `SUM` and 900 Hz at `DIFF`. The **REF SOURCE** switch ("source of the reference") determines where this sine comes from:

- **INT** (default): the internal sine oscillator is the reference. Frequency via REFERENCE, `CTRL` and `MOD`.
- **EXT**: the signal at `REF` is the reference. Since the reference also passes through a phase network, not only sine waves but also complex signals work. The result is a kind of single-sided ring modulation (only sum or only difference frequencies).
- **EXT with nothing patched to `REF`** = silence at `SUM` and `DIFF` (as in the original).

`REF OUT` always carries the internal oscillator, regardless of REF SOURCE.

**Switching by gate (`GATE`):** Instead of using the switch, REF SOURCE can also be switched by voltage, per channel:

- Gate **high** = EXT, gate **low** = INT. Schmitt trigger: high from 1 V, low again only below 0.1 V – noisy or slowly falling voltages do not chatter.
- With `GATE` patched, **only the gate** counts. The switch is then shown faded, cannot be operated and displays the state set by the gate. Its own value stays stored and applies again as soon as the cable is removed.
- **Polyphonic:** channel 1 of the gate cable switches channel 1, and so on. A mono gate switches all channels together. Channels not carried by the gate cable (e.g. channels 5–16 with a 4-channel gate) stay on INT.
- With channel count "Auto", `GATE` counts as well: a 16-channel gate turns on 16 frequency shifters.
- Switching is **hard** (no crossfade) – rhythmically sharp, but it can click.

**Tooltip of the switch with the gate patched:**

```
Reference source (channel 1): External (gate)
Gate patched, switch inactive:
Ch 1 Ext   Ch 2 Ext   Ch 3 Ext
```

- The first line names the channel **whose switch is currently displayed** (selected with `CHANNEL`/`ACTIVATE`) – not the number of active channels. "(gate)" shows that the value comes from the gate.
- Below it, all active channels are listed with their state, four per line. The display updates live.
- Without a gate cable the tooltip shows only the switch value of the displayed channel, as before.

### 3.3 REFERENCE, CTRL and MOD

The reference frequency is made up of:

**Reference = REFERENCE knob + CTRL voltage × CTRL knob × 100 Hz/V + 1 kHz × (MOD voltage ÷ 5 V)³ × FM knob³**

The REFERENCE knob is exponential: left 1 Hz, centre ≈ 31.6 Hz, right 1 kHz. The tooltip shows the frequency in Hz.

`CTRL` and `MOD` both change the reference frequency – the frequency by which the signal is shifted and which appears at `REF OUT`. They differ as follows:

| | `CTRL` | `MOD` |
|---|---|---|
| Knob | CTRL, ⊖/⊕ (attenuverter, can invert) | FM, 0 … 100 % (attenuator, cubic curve) |
| Response | linear: 100 Hz/V | cubic: ±5 V = ±1 kHz (with FM at 100 %) |
| DC voltage | has an effect (permanent detuning) | also has an effect (DC-coupled) |
| Typical use | setting the reference or moving it slowly, e.g. from an envelope or sequencer | modulation: LFO where small excursions act finely and large ones strongly |

`CTRL` is linear (Hz per volt), `MOD` is cubic; neither input is V/Oct.

**Response of `MOD`** (FM at 100 %): the shift grows with the cube of the voltage, keeping its sign. Small voltages therefore act very finely, large ones very strongly:

| Voltage at `MOD` | Shift |
|---|---|
| ±1 V | ±8 Hz |
| ±2.5 V | ±125 Hz |
| ±5 V | ±1 kHz |
| ±10 V | ±8 kHz (limited to a quarter of the internal rate) |

A sine LFO at `MOD` therefore lingers near the set reference and swings far out quickly at its peaks.

Each channel follows its own voltage in the polyphonic cable and is attenuated by its own FM knob, see [FM knob as attenuator](#as-fm) ([[#3.4 FM knob as attenuator|Obsidian]]).

Without through-zero (default) the reference stops at **1 Hz** if the sum would fall below that. With through-zero it continues into negative frequencies, see [Through-zero and folding](#as-tz) ([[#3.5 Through-zero and folding|Obsidian]]).

**Example:** REFERENCE 200 Hz, FM 100 %, LFO ±5 V at `MOD`, 1 kHz sine at `SIG`:

| LFO | Reference | SUM |
|---|---|---|
| +5 V | 200 + 1000 = 1200 Hz | 2200 Hz |
| 0 V | 200 Hz | 1200 Hz |
| −5 V, without through-zero | stays at 1 Hz | 1001 Hz |
| −5 V, with through-zero | −800 Hz | 200 Hz |

In a spectrum analyser the faint residual sideband (1000 Hz − reference, about 40 dB lower in Analog mode) also moves, running downwards – don't mistake it for the main line.

<a id="as-fm"></a>

### 3.4 FM knob as attenuator

The FM knob attenuates the voltage at `MOD`, cubically: **factor = knob³**. This behaves exactly as if the signal were scaled down by a linear attenuator before `MOD` – a knob turned halfway halves the voltage, which reduces the shift to one eighth.

| Knob | Factor | ±5 V LFO gives |
|---|---|---|
| 25 % | 1.6 % | ±16 Hz |
| 50 % | 12.5 % | ±125 Hz |
| 75 % | 42 % | ±422 Hz |
| 100 % | 100 % | ±1 kHz |

- **Per channel:** like all knobs, FM has its own value for each channel, default 0. A channel whose FM knob is at 0 stays unmodulated – even if its channel in the cable at `MOD` carries a voltage. Right-click → **Apply to all 16 channels** applies the value to all channels.
- **Tooltip:** it shows the factor as "% of MOD"; with `MOD` patched the response is listed below, without a cable a note that the knob has no effect. Typed values are taken as percent (e.g. `12.5` for a knob turned halfway).
- **Without a cable at `MOD`** the knob has no effect.

<a id="as-tz"></a>

### 3.5 Through-zero and folding

A **negative frequency** means the reference oscillator runs backwards. At `REF OUT` (a single sine) this cannot be seen; only the phase is inverted. The frequency shifter, however, uses cosine and sine together and can therefore tell the direction of rotation: with a negative reference, `SUM` shifts down and `DIFF` shifts up.

With **FM through zero** (context menu) the shift glides continuously under modulation from "up" through "no shift" to "down". Without it, it stops at 1 Hz. The option applies to the sum of REFERENCE, `CTRL` and `MOD`.

Passing through 0 Hz is click-free, even under fast modulation and with both phase networks. To achieve this, the phase deviation of the network is faded out smoothly below about 3 Hz: near zero the quadrature is exactly 90°, and from about 10 Hz upward the deviation applies as usual. The residual sideband in Analog mode is therefore preserved.

Example: 1 kHz sine at `SIG`, REFERENCE fully left (1 Hz), CTRL knob at full ⊕:

| CV at `CTRL` | Reference | SUM | DIFF |
|---|---|---|---|
| −1 V | −99 Hz (through-zero only) | 901 Hz | 1099 Hz |
| 0 V | 1 Hz | 1001 Hz | 999 Hz |
| +1 V | 101 Hz | 1101 Hz | 899 Hz |
| +5 V | 501 Hz | 1501 Hz | 499 Hz |

**Folding:** if the reference is higher than the signal frequency, `DIFF` would become a negative frequency. It is heard as a positive one: with reference 1201 Hz and a 1 kHz signal, `DIFF` sits at 201 Hz and rises again as the reference keeps rising. The original behaves the same way. In Analog mode the residual sideband (here 2201 Hz) is about 26 dB lower – don't mistake it for the main line in the analyser.

<a id="as-phase"></a>

### 3.6 Phase network: Analog or Ideal

| Mode | Structure | Phase difference | Suppression of the opposite sideband |
|---|---|---|---|
| **Analog** (default) | two allpass chains with 6 and 5 stages, pole frequencies from the component values of the original | 90° ± approx. 10° | approx. 20–46 dB, depending on signal and reference frequency |
| **Ideal** | two chains with 11 stages each, numerically optimised | 90° ± 0.03° (5 Hz … 20 kHz) | more than 60 dB |

In **Analog** mode the opposite sideband remains faintly audible. This is part of the sound of the original: the shift sounds slightly "smeared", and under modulation a faint shadow moves in the opposite direction. Measurements (1 kHz sine): reference 100 Hz → SUM approx. 32 dB, DIFF approx. 20 dB; reference 200 Hz → SUM approx. 42–46 dB.

In **Ideal** mode the opposite sideband has practically disappeared – for clean, technical shifts.

---

<a id="as-bm"></a>

## 4. Balanced modulator

### 4.1 RING

`RING` = `SIG` × `REF` (scaled; two ±5 V signals give ±5 V). Sum and difference frequencies of both inputs are produced, while the input frequencies themselves disappear. Example: 1 kHz at `SIG`, 200 Hz at `REF` → 800 Hz and 1200 Hz.

### 4.2 VAR: crossfade with MODULATION, CTRL and ZERO – RING

`VAR` crossfades between the unprocessed signal at `SIG` and the ring modulation. The crossfade position is:

**Position = ZERO–RING knob + CTRL voltage × MODULATION ÷ 10 V**, limited to 0 (unprocessed signal) to 1 (full ring modulation).

The large knob sets the starting point; the control voltage moves away from it. MODULATION is an **attenuverter** for `CTRL` (like ⊖/⊕ on the frequency shifter); in its centre position the control voltage has no effect.

- **Negative CV** (MODULATION at ⊕) moves towards the unprocessed signal – audible only if ZERO – RING is not fully left.
- **MODULATION at ⊖** inverts the effect: positive voltage pulls towards the signal. Typical use: ZERO – RING fully right, MODULATION at ⊖ → a gate at `CTRL` fades the ring modulation out for as long as it is high.

| ZERO – RING | MODULATION | CV | Result |
|---|---|---|---|
| left (zero) | ⊕ | positive | gate fades the ring modulation in |
| left (zero) | ⊕ or ⊖ | negative or positive | no effect (already at the end stop) |
| right (ring) | ⊖ | positive | gate fades the ring modulation out |
| centre | ⊕ | bipolar, e.g. LFO ±5 V | swings around the centre, full travel |

As in the original, knob and control voltage are added and together drive two light-dependent resistors (vactrols) working in opposite directions. Their inertia is modelled: fading in is fast (approx. 2.4 ms), gliding back is slower (approx. 50 ms). Fast gates therefore sound soft, without clicks. The timing is an approximation (same values as Anna-Maria), since the circuitry around the vactrols could not be read reliably from the reference documentation.

### 4.3 Reference of the balanced modulator

- `REF` patched: the signal at `REF` is the modulator.
- `REF` empty, option **Modulator REF normalled to internal oscillator** on (default): the internal oscillator of the frequency shifter is the modulator – the same sine as at `REF OUT`, controlled by REFERENCE, `CTRL` and `MOD` of the upper section. This also applies when REF SOURCE above is set to EXT.
- `REF` empty, option off: no reference – `RING` stays silent, `VAR` only passes the signal portion.

---

<a id="as-poly"></a>

## 5. Polyphony and channel selection

Asdrubale processes up to 16 channels. Each channel has its own values for all six knobs/switches (CTRL, REFERENCE, FM, REF SOURCE, MODULATION, ZERO – RING) – e.g. a different shift for each voice.

**Operation as on Minerva:**

1. Select the channel with `CHANNEL`.
2. Press `ACTIVATE` – the knobs now show the values of that channel.
3. Adjust the knobs; they only affect this channel.

**Right-click** on a knob or switch → **Apply to all 16 channels** copies the current value to all channels (one undo step).

**Channel count:** by default each section follows the input with the most channels (Auto). In the context menu the channel count of each section can be fixed at 1–16. Internally, as many channels run as the larger section needs, because the oscillator of the frequency shifter can also provide the reference for the balanced modulator.

A mono cable at a control input affects all channels.

**"(channel n)" in tooltips:** All knobs and switches name the channel whose values are currently displayed – not how many channels are running.

**Controlling each channel individually:** All inputs are polyphonic; each channel reads its own voltage from the cable. This lets you modulate 16 frequency shifters independently:

1. Plug up to 16 separate CV sources (LFOs, envelopes, sequencer tracks) into a **Merge** module → one cable with 16 channels.
2. Patch this cable to `CTRL` or `MOD` (or `GATE`) – channel 1 controls frequency shifter 1, channel 2 frequency shifter 2, and so on.
3. A mono cable at `SIG` is enough; it feeds all channels → 16 differently shifted versions of the same signal.
4. `SUM`/`DIFF` carry 16 channels: send them to a polyphonic mixer or spread them to separate cables with **Split** (e.g. for a stereo panorama).

Inputs can be mixed, e.g. `CTRL` with 16 channels and `MOD` mono as a shared modulation (turn up the FM knob on all channels for this). If a polyphonic cable carries fewer channels than are running, the remaining ones get 0 V. The same applies to the balanced modulator (`CTRL`, `SIG`, `REF` below).

**CPU load in groups of four:** Internally Asdrubale always processes four channels at once. 1–4 channels therefore cost the same; the load only rises in steps at 5, 9 and 13 channels. 16 channels need about a third of what 16 individually processed channels would.

---

<a id="as-menu"></a>

## 6. Context menu

These settings apply to the whole module and are saved with the patch.

| Entry | Options | Default |
|---|---|---|
| **Phase network** | Analog / Ideal | Analog |
| **FM through zero** | off / on | off |
| **Modulator REF normalled to internal oscillator** | on / off | on |
| **Channels frequency shifter** | Auto / 1–16 | Auto |
| **Channels balanced modulator** | Auto / 1–16 | Auto |

See [Phase network: Analog or Ideal](#as-phase) ([[#3.6 Phase network: Analog or Ideal|Obsidian]]) and [Through-zero and folding](#as-tz) ([[#3.5 Through-zero and folding|Obsidian]]).

---

<a id="as-tech"></a>

## 7. Technical details

- **Pole frequencies in Analog mode:** chain A (6 stages) 0.234 Hz / 3.19 Hz / 31.9 Hz / 319 Hz / 3.50 kHz / 48.2 kHz; chain B (5 stages) 1.1 Hz / 11 Hz / 110 Hz / 1.1 kHz / 11 kHz. The poles of the two chains interleave, offset by a factor of ≈ 3.2 (√10).
- **Oversampling:** the chains extend to almost 50 kHz. To keep the phase relationship correct at 44.1/48 kHz, the frequency shifter runs internally at twice the rate below an 88 kHz sample rate (own half-band filter, flat up to 18 kHz, images attenuated by at least 62 dB). From 88 kHz upwards it runs without oversampling. **Latency** of the frequency shifter at 44.1/48 kHz: about 0.5 ms.
- The **balanced modulator** runs at the normal sample rate. Ring modulation with an audio-rate reference can therefore alias slightly at high frequencies – as with most ring modulators in Rack.
- **Input coupling:** `SIG` and `REF` of the frequency shifter are AC-coupled as in the original (high-pass approx. 1 Hz); any DC offset is removed.
- **Oscillator:** sine ±5 V, phase in double precision. Lower limit without through-zero: 1 Hz.
- **Bypass:** upper `SIG` → `SUM`, lower `SIG` → `VAR`.
- **CPU load:** the engine uses SIMD to process four channels at once (groups 1–4, 5–8, 9–12, 13–16); the oscillator runs per channel in double precision. Rack CPU meter at 44.1 kHz: 1–4 channels approx. 1.6–1.9 %, 16 channels approx. 5 % (13 % before the SIMD conversion). Values from my own computer; other systems will differ.

---

<a id="as-patches"></a>

## 8. Patch ideas

- **Stereo space / rotating effect:** `SUM` to the left channel, `DIFF` to the right, REFERENCE at a few hertz (fully left = 1 Hz). The sound seems to circle in space.
- **Barber-pole phasing:** mix the shifted signal with the unprocessed original, REFERENCE 0.5–3 Hz. One half via `SUM`, the other via `DIFF` gives opposing movements.
- **Bells and metal:** a harmonically rich signal (saw, square) at `SIG`, REFERENCE 50–300 Hz – the partials lose their harmonic relationship.
- **Harmonic shift with a tracking reference:** set REF SOURCE to EXT and patch a sine oscillator to `REF` that receives the same V/Oct as the sound source, but offset. The shift then keeps the same ratio to the fundamental for every note played, and the sound stays harmonic:
  - Reference = fundamental (same V/Oct): at `SUM` the partials sit at 2f, 3f, 4f … The fundamental is missing, the pitch stays, the sound becomes thinner.
  - Reference one octave lower (−1 V): `SUM` and `DIFF` contain only odd multiples of f/2. The sound appears an octave lower and hollow.
  - Other integer ratios (e.g. f/3, −1.585 V) also stay harmonic. The perceived pitch then usually lies at the common divisor (for f/3 an octave plus a fifth below the fundamental), not at a transposed fundamental.

  Frequency shifters with a V/Oct input work the same way internally. In Analog mode the faint residual sideband remains audible.
- **Fixed reference on a note – harmonic only for "related" notes:** set REF SOURCE to INT and REFERENCE to the frequency of a note, e.g. 261.6 Hz (C4; type it in via right-click). Feed a harmonically rich signal to `SIG` and play a melody. Whether the result at `SUM` sounds harmonic depends on the ratio between the shift and the note played:
  - C3, C4, C5 (ratio 2 : 1, 1 : 1, 1 : 2): harmonic; with C5 it sounds an octave lower and hollow.
  - G4 (≈ 2 : 3): almost harmonic, very slightly off.
  - E4 (≈ 4 : 5): rather inharmonic.
  - F#4 (≈ 0.707 : 1, no simple ratio): clearly bell-like.

  The spacing between the partials always stays the same (the frequency of the note played). What changes is only whether the shifted partials still lie on multiples of a common fundamental. The result is a melody in which some notes sound clean and others metallic – depending on their interval to the reference note.
- **Living shift:** LFO (0.5–8 Hz) at `MOD`, FM 50–75 %. With through-zero the shift swings through zero.
- **Each voice with its own swing:** polyphonic LFO (own phase or rate per channel) at `MOD`, FM knob set differently per channel – each channel swings around its reference by a different amount.
- **Audio FM:** a second oscillator (50–500 Hz) at `MOD` creates dense, metallic spectra. The cubic response additionally shapes the modulating signal (a sine gains its third harmonic).
- **Controlled ring modulation:** envelope at `CTRL` of the balanced modulator, MODULATION ⊕, ZERO – RING left → the ring modulation fades in with every note and then glides back.
- **Dropping the ring modulation:** ZERO – RING right, MODULATION ⊖, gate at `CTRL` → the unprocessed signal is heard while the gate is high.
- **Wandering sound cloud from one signal:** REFERENCE at a few hertz on all channels, channel count 16. 16 slow LFOs at slightly different rates via Merge to `CTRL`, a mono signal at `SIG`. `SUM` into a polyphonic mixer with panning – each channel wanders differently, creating a wide, constantly moving cloud.
- **Switching the reference in time:** a clock or gate sequence at `GATE`, a second oscillator at `REF`. The shift jumps in time between the internal sine (INT) and the external signal (EXT); polyphonically via Merge, even with its own rhythm per channel.
- **One oscillator for everything:** leave `REF` of the balanced modulator empty – frequency shifter and ring modulator run from the same internal oscillator; additionally use `REF OUT` as an LFO or audio signal elsewhere.

---

<a id="as-notes"></a>

## 9. Notes and quirks

- **REF SOURCE set to EXT, but nothing at `REF`:** `SUM` and `DIFF` are silent (as in the original). This also applies when the gate switches to EXT.
- **REF SOURCE switch faded and unresponsive:** a cable is plugged into `GATE` – then only the gate counts. Remove the cable and the switch works again.
- **Tooltip shows "channel 1" although several channels are running:** it refers to the displayed channel; the list below shows all channels.
- **Switching via `GATE` clicks:** intended (hard switching). For smooth transitions, change the reference via `CTRL`/`MOD` instead.
- **Signal at the wrong `SIG` jack:** the frequency shifter only processes `SIG` of the upper section.
- **Residual sideband in the analyser:** in Analog mode the opposite sideband is visible about 20–46 dB lower and moves in the opposite direction under modulation. This is intended; for a clean measurement choose Ideal mode.
- **`MOD` only affects channel 1:** the FM knob of the other channels is still at 0 (default). Select the channel and turn it up, or right-click → Apply to all 16 channels.
- **A constant voltage at `MOD` acts permanently** (DC-coupled), like at `CTRL` – only with a cubic response.
- **Shift in hertz, not transposition:** the frequency shifter adds the same amount in hertz to every partial. A setting that shifts e.g. C4 to F4 (+87.6 Hz) does not produce an interval for any other note. Even for C4 itself the overtones do not land on those of F4 (2nd partial 610.9 Hz instead of 698.5 Hz) – hence the inharmonic sound. For a harmonic shift that follows the note, see the patch idea [Harmonic shift with a tracking reference](#as-patches) ([[#8. Patch ideas|Obsidian]]).
- **`CTRL` (linear, Hz/V) and `MOD` (cubic) are not V/Oct** – a keyboard pitch CV does not produce a musically tuned shift.
- **`REF OUT` shows no negative frequency:** with through-zero the sine looks the same for negative and positive reference; the difference only shows at `SUM`/`DIFF`.
- **Folding:** reference higher than the signal frequency → `DIFF` rises again instead of falling further.
- **Residual sideband near 0 Hz (through-zero, Analog mode):** below about 3 Hz the shift is as clean as in Ideal mode. A real network would let both sidebands merge there; this is deliberately faded out for a click-free zero crossing.

---

<a id="as-decisions"></a>

## 10. Design decisions

- **Note names with "v" in a Hz field:** In Rack, `c4v` stands for a voltage (C4 = 0 V). In the Hz field of REFERENCE this would give 0 Hz. Since I habitually type notes this way, an entry ending in "v" is converted to the frequency of the note here.
- **Analog allpass chains as default.** I wanted to recreate the original, not just any frequency shifter. The pole frequencies come from the component values in the reference documentation; the residual sideband is part of the sound. The precise network is available as the "Ideal" option.
- **Polyphonic, following the Minerva pattern.** Up to 16 channels, all knobs adjustable per channel via channel selection and ACTIVATE, "Apply to all 16 channels" on right-click.
- **No separate oscillator section for the balanced modulator.** If its `REF` is empty, it receives the internal oscillator of the frequency shifter (can be switched off). This keeps the panel at 20 HP, and ring modulation works without an extra module.
- **REFERENCE exponential (1 Hz … 1 kHz).** A linear knob would have squeezed the musically important range below 50 Hz into a few millimetres.
- **Control inputs:** frequency shifter 1 V = 100 Hz, added to the knob; balanced modulator 0 … 10 V = full travel from zero to ring.
- **`MOD` cubic, DC-coupled, FM knob as attenuator.** At first `MOD` was AC-coupled and linear as in the original (200 Hz/V × FM knob³). Testing with a polyphonic LFO showed that only channel 1 was modulated – the FM knobs of the other channels were at 0. I wanted each channel simply to follow its own voltage, with the same curve as the knob: 1 kHz × (V ÷ 5 V)³, ±5 V = ±1 kHz, because most LFOs work with ±5 V. The high-pass was dropped so that slow LFOs also get their full swing. The FM knob stays per channel and attenuates cubically (factor = knob³) – it feels like a linear attenuator in front of the jack. Through-zero remains an option in the context menu.
- **Incompatible with older patches:** patches with a cable at `MOD` sound different from before (different response, no high-pass).
- **Additional `REF OUT` jack** for the internal oscillator.
- **All outputs single.** The original has every output twice; in Rack several cables can be plugged into one output.
- **Oversampling only for the frequency shifter.** The phase response of the chains needs twice the rate at 44.1/48 kHz; the balanced modulator has no phase networks and runs at the base rate.
- **Vactrol timing as in Anna-Maria** (approx. 2.4 ms in, approx. 50 ms back) as an approximation, since the circuitry in the original could not be read reliably.
- **EXT without a cable = silence,** as in the original (no automatic fallback to INT).
- **20 HP panel:** header as on the other modules, channel selection left and right of the name; each input jack of the frequency shifter sits below its knob (below REF SOURCE, `GATE` and `REF` side by side with the switch centred above them); outputs on a dark plate.
- **SIMD for polyphony.** The engine processes four channels at once. With 16 channels the load in Rack dropped from 13 % to about 5 %; the sound is bit-identical to the previous version. With 1–4 channels it gains nothing, but costs nothing either. The oscillator stays per channel in double precision, so that even 1 Hz does not drift.
- **Gate input for REF SOURCE.** I wanted to be able to switch the reference source per channel by voltage. With `GATE` patched, only the gate counts (no combination with the switch) – clearer when patching. Schmitt trigger 0.1 V / 1 V, as usual for gates in Rack. Hard switching instead of a crossfade: rhythmically sharp and without extra CPU load (a crossfade would need a second reference network per channel).
- **Gate states in the tooltip.** The locked switch shows the gate state of the displayed channel, the tooltip shows all channels – so even with 16 channels you can see which ones are currently on EXT.
- **Click-free through-zero.** Passing through 0 Hz produced audible clicks in both modes. The cause was the modelled phase deviation of the network: it was only recalculated every 32 samples, jumped during fast zero crossings and has a kink at 0 Hz. It is now tracked continuously (table, 1 ms smoothing) and faded out below about 3 Hz. The original cannot pass through zero, so there is no reference behaviour to follow. A sign function, as is common in VCAs, does not help here: the reference is not zero at 0 Hz, so a sign flip would itself be a jump. Sideband suppression and CPU load are unchanged.
