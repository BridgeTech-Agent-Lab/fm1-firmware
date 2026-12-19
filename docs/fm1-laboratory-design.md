# The Laboratory Design

## Purpose

The Laboratory is a dedicated FM-1 instrument for generating controlled audio
signals and inspecting them on the device. It is a development and tuning
instrument rather than a replacement for Foundation or a conventional musical
synthesizer.

The Laboratory gives the Effects Library a repeatable place to be tested:

```text
signal generator → selected effect chain → measurement tap → output
                                      └→ oscilloscope display
```

Foundation remains the reusable instrument foundation. The Laboratory is a
separate product built from it.

## Initial scope

### Function generator

The first generator should provide:

- sine;
- triangle;
- sawtooth/ramp-up;
- square.

Frequency should be selectable from a MIDI note and/or a dedicated control.
The generator should provide a stable amplitude and avoid hidden envelope
behavior so effects can be compared consistently. DC offset is useful for
later filter and nonlinear-effect work but is not required for the first MVP.

### Effect chain

The Laboratory should be able to:

- select an effect from the pinned Effects Library revision;
- bypass it;
- change its declared parameters;
- reset it;
- compare bypassed and enabled output;
- test one effect at a time before testing a chain.

The first implementation should use an internal signal path. External or USB
audio input can be added after the platform's input behavior is confirmed.

### Oscilloscope

The 240×240 display should show a downsampled time-domain trace from a chosen
tap. The first version should support:

- pre-effect signal;
- post-effect signal;
- stable trigger selection;
- adjustable time window;
- peak and RMS readouts;
- clipping or out-of-range indication.

The display is a diagnostic visualization, not a calibrated laboratory-grade
oscilloscope. Its sample window, scaling, and trigger rules must be documented
so results are comparable between builds.

## Suggested controls

The exact mapping remains open, but the UI should make the test path obvious.
A reasonable first arrangement is:

- SELECT — waveform or effect selection;
- PRESET — generator frequency or test-note selection;
- K1–K4 — active effect parameters;
- FX — effect page;
- HOME — universal exit;
- PLAY/STOP — generator start/stop or panic, according to the Foundation
  transport contract.

The display should always identify the active waveform, frequency, effect,
bypass state, and measurement tap. A user should not have to infer which
signal is being viewed from the shape alone.

## Signal quality requirements

The generator must use target-safe fixed-point arithmetic and bounded work in
the audio callback. Sine should use a fixed-point lookup table. Saw and square
should use band-limited discontinuity correction. Triangle should be derived
from a band-limited source rather than using an uncorrected aliased ramp.

The Laboratory workflow should record:

- waveform identity;
- generator frequency and amplitude;
- selected effect and parameter values;
- Foundation revision;
- Effects Library revision;
- resource-budget report;
- host waveform evidence;
- hardware validation notes.

## Repository and build model

The Laboratory should be generated from the native product starter as its own
repository. Its workflow should pin both:

- the Foundation/fm1-base revision;
- the Effects Library revision.

The normal Foundation build must not acquire Laboratory effects as a hidden
dependency. A temporary `fx-lab` branch may add experimental modules and UI;
accepted effects should then be consumed from a tagged Effects Library
revision.

## Development phases

1. Create the Laboratory product skeleton and verify the Foundation baseline.
2. Add the four waveform generator modes and host waveform evidence.
3. Add the oscilloscope tap, trigger, scaling, peak, and RMS diagnostics.
4. Add one pinned Effects Library module and bypass/parameter controls.
5. Add additional modules one at a time with resource and hardware tests.
6. Record repeatable tuning data before promoting an effect into the shared
   library.

## Open decisions

- Final repository and package identity.
- Whether the first scope trace is pre/post switchable or two simultaneous
  traces.
- Whether MIDI notes control frequency while the keybed only gates the test
  signal.
- Whether external USB audio input is available and worth adding.
- The first Effects Library module to integrate.
- Whether Laboratory is a public Firmware Hub instrument or a developer-only
  validation tool.
