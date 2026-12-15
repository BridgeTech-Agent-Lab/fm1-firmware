# BoarO R52 shared-filter topology experiment

## Observation

The fixed presets sound good, but high-resonance hardware testing produces
substantial aliasing when both oscillators are mixed at 50/50. The previous
implementation filtered oscillator A and oscillator B through separate
nonlinear four-stage feedback paths and mixed their outputs afterward.

That topology can create two independent nonlinear feedback loops. A single
oscillator test can therefore pass while the combined signal still exposes
aliasing generated inside the two parallel loops.

## Change

R52 changes the signal path to:

```text
oscillator A -> VCA A ┐
                       ├-> mixer -> one nonlinear low-pass filter -> output
oscillator B -> VCA B ┘
```

The two envelope state variables remain independent audio gains, but they are
driven by the same ASD state and parameters. Their branches are mixed before
the shared filter, preserving the earlier B-only release correction while
matching the Toro's single-filter architecture more closely.

## Host validation

The filter diagnostic adds fresh, reset-state captures for A-only, 50/50, and
B-only mixing at the same high-resonance settings. It verifies that the
captures are non-silent and that the mix positions produce distinct output.
The host result is necessary but not sufficient: it does not prove that the
FM-1 hardware is free of aliasing.

## Hardware gate

No hardware flash is authorized by this change. If CI passes, the next review
is package preflight followed by a separately authorized R52 hardware test at
50/50, A-only, and B-only mix positions across representative low and high
notes.
