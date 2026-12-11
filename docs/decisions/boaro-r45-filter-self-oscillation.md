# BoarO R45 self-oscillation adjustment

## Decision

Raise the maximum Emphasis feedback ceiling from approximately 4× in R44 to
approximately 8× in R45 while retaining the squared Emphasis response:

```text
emphasis_q16 = Emphasis * 65535 / 127
feedback_q16 = ((emphasis_q16 * emphasis_q16) >> 16) * 8
```

At Emphasis 127, the expected diagnostic value is `524272`.

## Reason

R44 passed the host tests and produced audible hardware resonance, but the
owner did not hear sustained self-oscillation. The current filter is a
discrete four-stage low-pass loop. Its feedback gain must exceed the loop
threshold at the selected cutoff before it will continue oscillating rather
than merely accentuating the driven oscillator.

The change affects only the Emphasis-to-feedback ceiling. Cutoff and Big
Filter remain responsible for the filter's frequency/headroom behavior, and
the squared response keeps the lower Emphasis range less aggressive.

## Validation

R45 requires a fresh host build and diagnostic pass before hardware testing.
On hardware, enter Developer Page 2, set Cutoff fully closed and Big Filter
fully open, then hold a note while increasing Emphasis. At high Emphasis the
filter should produce a clear sustained tonal oscillation; lowering Cutoff
should lower its frequency. Stop if it becomes unstable, excessively loud, or
produces an unsafe output transient.
