# Changelog

All notable changes to the plugin "reminiscence of the unattained".

## 2.7.0 - 2027-01

### Added
- **Pieghe** – expander for Panneggio (14 HP): position and amount of each of
  the five folds, each with attenuverter and CV input up to audio rate.
  Individual settings for all 16 channels, following the channel selected on
  Panneggio. At its default settings, and without Pieghe, the sound of
  Panneggio is unchanged.
- Azzardo: output MIX in the Noise section. A slider blends from white through
  a mixture of all three colors to dark, with the same power in every position.
  CV input with attenuverter; a polyphonic cable there also sets the number of
  noise channels (context menu: Auto).
- Bianca: adjustable gate length for GATE A and GATE B, from 0 to 100 % of the
  stage time. Each section has its own knob and a polyphonic CV input with
  attenuverter for the length per stage (10 V = 100 %); without a cable, B uses
  the CV of A. With Advance, the length follows the measured clock. At the
  default of 100 %, the gates behave as before.

### Changed
- Azzardo: Sample & Hold, Integrator and Noise are rearranged to make room for
  MIX. Cables in existing patches stay connected to the same jacks.
- Bianca is now 16 HP wide instead of 12 HP.

## 2.6.1 - 2026-12

### Changed
- The font Nunito-Bold is now loaded from Rack instead of being bundled with
  the plugin. The panels look the same.

## 2.6.0 - 2026-12

### Added
- **Panneggio** – wavefolder (12 HP), polyphonic with individual settings for
  all 16 channels:
  - Folder with five folding stages for any signal at IN.
  - Second shaper that turns a triangle at TRI into a stepped sawtooth. With
    only TRI patched, the folder is fed by a sine derived from it.
  - TIMBRE (amount of harmonics), SYMMETRY (even/odd harmonics) and ORDER
    (crossfade between folder and second shaper), each with attenuverter and
    CV input up to audio rate.
  - Context menu: oversampling up to 8x, two output stages (Circuit, Clean),
    extended symmetry range, lowpass and AC coupling switchable.
- Azzardo: width of the bell distribution at BELL selectable in the context
  menu (BELL width: Original, 75%, 50%). The narrower settings also suppress
  outliers. Existing patches are unchanged.
- Azzardo: output STEP for both Fluctuating channels. It always carries the
  sampled random value as hard steps, whatever the position of SHAPE, so a
  smooth and a stepped version of the same movement are available together.

### Changed
- Azzardo is now 24 HP wide (previously 20 HP) to make room for STEP. Cables
  and settings in existing patches are kept; if space is tight, Rack moves
  the neighbouring modules aside when loading.

## 2.5.1 - 2026-12

### Changed
- Ritornello: the Count now belongs to the stage where the loop begins, so the
  End can be moved live without moving the Count. The remaining passes carry
  on, and a mono cable applies to all loops. The previous assignment is
  available in the context menu (Count channel > End stage); patches saved with
  earlier versions keep it automatically.

## 2.5.0 - 2026-12

### Added
- **Azzardo** – random voltage source (20 HP), polyphonic, every channel with
  its own randomness:
  - Quantized: random voltages on 2 to 64 steps, even or bell-shaped
    distribution, number of steps by knob and CV.
  - Stored: random voltages with an even or a bell-shaped distribution; the
    bell can be shifted by knob and CV.
  - Fluctuating 1 and 2: random voltage from smooth to hard steps (SHAPE) with
    its own clock (0.05 to 50 Hz) or an external one, which RATE then divides
    or multiplies (/16 to x16). Pulse output, gate output with adjustable
    length, probability for both.
  - Sample & Hold with alternating outputs A and B, Integrator, and three
    noise colors.

## 2.4.0 - 2026-12

### Added
- Bianca: new PHASOR output per section. It rises from 0 to 10 V over one pass
  of the active stages (First to Last without Skip); stage time and slew curve
  shape the slope. Works with Sofonisba and Lucia.

### Changed
- Bianca: the two GATE jacks moved slightly to the left to make room for the
  PHASOR jacks. Panel width and existing cables are unchanged.
- Sofonisba/Lucia: slightly more space between the 12 preset buttons.
- Sofonisba: the preset column no longer touches the lower right screw; the
  stage columns and section B moved slightly to the left. Panel width,
  parameters, inputs and outputs are unchanged.
- Documentation: the ratchet warp blend is now described as the bipolar control
  it is (-100 to +100%).

## 2.3.0 - 2026-12

### Added
- **Scacchi** – stage panel for Lucia (125 HP): shows all 16 stages at once.
  Place it in the row directly above or below Lucia; the LINK light shows the
  connection. All controls act on Lucia's own parameters, so both always show
  the same values and everything is saved in Lucia. Clicking a stage number
  shows that stage in Lucia.

### Changed
- Lucia: larger stage legend and larger number in the stage selection knob;
  new SCACCHI light that shows which Lucia a Scacchi is docked to.

### Fixed
- Sofonisba/Lucia: moving a Voltage or Time slider, or resetting it with a
  double-click, can now be undone and redone.

## 2.2.1 - 2026-12

### Fixed
- Sofonisba is now 136 HP wide (previously 158 HP), so that Rack can render it
  at 400% zoom. Controls and labels keep their size; only empty space was
  removed. Parameters, inputs and outputs are unchanged. In existing patches,
  expanders and modules to the right of Sofonisba must be moved up against
  it again.

## 2.2.0 - 2026-12

### Changed
- Sofonisba/Lucia: a sloped Sustain, Enable or Stop stage now glides to its
  target during the hold and waits there (previously the output stayed at the
  start value until the hold ended). TOUT (Reference) is unchanged.
- Slope after Strobe also glides on a stopped section ("String Patch").

### Added
- Voltage slider shows a patched VOLT EXT CH CV (Amilcare): blue fill up to
  the CV level, tooltip "Ext A (CV)" … "Ext D (CV)" / "Int (CV)".

## 2.1.0 – 2026-12

Patch compatibility: the parameters, inputs and outputs of Sofonisba, Lucia,
Amilcare and Bianca are unchanged. Patches saved with 2.0.0 load and play as before.

### Added – new modules
- **Europa** – quad function generator with VCA. Four independent
  Delay/Attack/Hold/Release generators, One-Shot/Sustain modes, loop with gate
  or free-running, delay and release levels, level/hold/rate CV, OR outputs per
  pair, quadrature follow and coupled-decay handshake mode, phasor mode with
  ratio p/q and offset, optional minBLEP antialiasing for level jumps.
- **Minerva** – dual voltage processor. Attenuverter, crossfader between two
  inputs with CV and offset, +5 V switch, polyphonic with individual settings for
  all 16 channels; context menu: M range, output limiting (off/soft/hard),
  DC blocker per section.
- **Elena** – control voltage processor. Two transfer-curve sections with input
  select, 0 V/10 V points and breakpoint (per channel, polyphonic), selectable
  input/output range (0–10 V, ±5 V, ±10 V, unlimited), six slew limiters (pairs
  C/D, E/F, G/H) with rate/time mode and auto-pulse, optional DC blocker.
- **Anna-Maria** – quad low-pass gate with Lowpass/Both/VCA modes, vactrol-style
  response, threshold/depth, feedback resonance, tuned V/Oct resonator, wet/dry,
  optional saturation, circuit variant selectable in the context menu; IN 1 is
  normalled to IN 2–4 (can be switched off in the context menu).
- **Ritornello** – loop expander for Sofonisba and Lucia. Loop begin/end
  markers per stage via gate inputs, pass counter (1 V = 2 passes, up to 10),
  nested loops, EXIT trigger, DONE trigger when the overall loop is finished,
  remaining-pass CV (REST) and display per section.
- **Asdrubale** – frequency shifter and balanced modulator. Analog-style
  all-pass phase networks (precise "Ideal" network selectable), internal sine
  reference 1 Hz–1 kHz with CTRL (1 V = 100 Hz) and MOD input, external
  reference with INT/EXT switch or per-channel GATE, click-free through-zero
  option, REF OUT; outputs DIFF, SUM, RING and VAR (crossfade from dry signal to ring
  modulation with vactrol-style response, modulator reference normalled to the
  internal oscillator). MOD is DC-coupled and cubic per channel
  (±5 V = ±1 kHz), the FM knob acts as a cubic attenuator. Polyphonic with
  individual settings for all 16 channels.
- **Partita** – fixed 10-band filter bank modelled from the component values of
  an early-1970s design: lowpass, eight bandpasses (200 Hz – 3.2 kHz) and
  highpass with the original alternating polarity. Level knob (audio taper) and
  exponential level CV (6 dB/V, knob = maximum) per band, individual band
  outputs before the level controls, ODD/EVEN/SUM outputs. Polyphonic with
  individual settings for all 16 channels; right-click "Apply to all 16
  channels", "Apply to all 10 bands" and "Apply to all bands and channels".
  Polyphonic level input LVL POLY (channels 1–10 = bands A–J, added to the
  knob, bipolar, same for all voices) and polyphonic output BANDS (bands A–J
  of the displayed voice on one 10-channel cable); context menu option
  "DC-coupled" removes the 10 Hz coupling highpasses so that band A also
  passes control voltages.
- **Campi** – expander for Partita (16 HP): one envelope output per band,
  logarithmic (1 V per 6 dB, matching Partita's level CV, e.g. for a vocoder
  with two Partitas), shared attack and release, polyphonic. Plus a Q knob and
  Q CV per bandpass B–I: factor ¼×–8× on the original Q (CV 1 V = factor 2,
  per channel, limited to ⅛×–16×, no self-oscillation); peak level vs. Q
  selectable in the context menu (constant, +3 dB or +6 dB per doubled Q).

### Changed
- All twelve modules have redesigned panels: SVG graphics with a common
  layout, colour scheme and typeface, framed sections, dark output plates and
  complete labelling of controls and jacks (generated from the widget
  positions, labels converted to paths).
- Sofonisba (now 158 HP) and Lucia (now 53 HP) are wider than before, so that
  the labels of the control and jack columns stay readable. In existing
  patches they may overlap their right-hand neighbour.
- Sofonisba/Lucia: the broadcast context menu on the nine modifier buttons now
  offers separate "Set … on all stages" and "Clear … on all stages" entries; each
  broadcast is undone in one step (Ctrl+Z).
- Expanders: the host now finds expanders through a chain of up to three
  modules per side (Amilcare, Bianca, Ritornello in any order).
- Sofonisba/Lucia: in the limited ranges L0–L8 the voltage sliders show
  semitones around the window centre (default), semitones above the window
  bottom, note names or volts; selectable in the context menu, with matching
  tooltip and right-click entry.
### Fixed
- Broadcast changes are handed to the audio thread instead of being written
  from the GUI thread.
- Lower CPU load: expander detection uses a cached pointer comparison instead of
  a `dynamic_cast` per sample.

### Documentation
- Documentation (German and English) for every module in `doc/`; the
  expanders are described in the document of their host module (Amilcare and
  Bianca with Sofonisba, Campi with Partita).

## 2.0.0 – 2026-11

Initial version (submitted to the VCV Library, not published): Sofonisba,
Lucia, Amilcare, Bianca.
