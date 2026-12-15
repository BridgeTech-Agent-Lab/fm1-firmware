# BoarO R49 Emphasis safe-range remap

## Decision

R49 preserves the visible Emphasis encoder range of `0–127` but maps it to an
effective DSP range of `0–96` before calculating resonance feedback:

```text
effective_emphasis = visible_emphasis * 96 / 127
```

The display continues to report the physical control position. The DSP never
receives an effective Emphasis above `96`.

At visible Emphasis `127`, the expected feedback telemetry is `299560`, which
is the same effective resonance as visible Emphasis `96` was using in R48.

## Reason

R48 hardware testing found no audible aliasing at effective Emphasis `96` or
below across the tested Cutoff sweep. A slight artifact appeared at `98`, and
aliasing was consistently present by `108`. R49 therefore preserves the full
encoder travel without exposing the tested alias-producing region in normal
operation.

Fixed Toro, Tuba, and Bass preset values remain below the ceiling. Variable
mode retains full user control travel, with the upper physical range smoothly
compressed into the validated effective range.

## Validation

R49 requires the native host build, filter diagnostics, package checks, and a
hardware listening test. The hardware test should verify that the visible
Emphasis control reaches its maximum at encoder `127` without exceeding the
R48 effective resonance behavior.
