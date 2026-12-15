# BoarO R45 aliasing observation

## Status

Observed on hardware after the R45 app-only test. This record documents the
observation and does not authorize or implement a fix.

## Reported behavior

At high Emphasis, the filter produces audible aliasing artifacts:

| Cutoff | First reported aliasing region | Envelope context |
|---:|---:|---|
| `30` or lower | Emphasis `96` and above | Heard during decay |
| `127` | Emphasis `117` and above | Not yet isolated by stage |

The report is based on listening to the identified FM-1 running `BOARO R45`.
No WAV recording or spectral measurement was provided, so these are observed
control boundaries rather than instrumented frequency limits.

## Interpretation

BoarO runs its nonlinear filter at 44.1 kHz. At high feedback, the loop and
its bounded nonlinear drive can generate harmonics above Nyquist, which then
fold back into the audible band. The decay-only report at lower Cutoff may
also reflect time-varying envelope or filter state, so it is not yet proof of
a single aliasing mechanism.

This behavior is not automatically a product failure at the most extreme
resonance settings, but obvious aliasing during normal musical use would be
unacceptable. The desired target remains strong, controllable Toro-style
resonance and self-oscillation without a harsh digital artifact.

## Follow-up, before implementation

1. Repeat the boundary sweep with filter contour attack/decay held fixed.
2. Test whether the artifact follows Emphasis, Cutoff, or the filter-envelope
   decay independently.
3. Capture representative audio if possible and compare the spectrum around
   the reported boundaries.
4. Evaluate internal 2×/4× oversampling and smoother saturation as candidate
   remedies.
5. Re-test the full control range before choosing an Emphasis ceiling.

No DSP correction is included in this record.
