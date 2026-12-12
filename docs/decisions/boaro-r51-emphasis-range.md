# BoarO R51 Emphasis range adjustment

## Decision

R51 maps the full visible Emphasis encoder range of `0–127` to an effective
DSP range of `0–113`:

```text
effective_emphasis = visible_emphasis * 113 / 127
```

At visible Emphasis `127`, the expected feedback telemetry is `415040`.

## Reason

R49's effective ceiling of `96` was clean but left useful resonance headroom
unused. R50 raised the ceiling to `115`, but follow-up listening found
aliasing at that setting. R51 lowers the effective ceiling to `113` while
preserving more bite than the R49 ceiling.

This is a test hypothesis, not yet an acceptance result. R51 must be checked
across the full Cutoff and Big Filter ranges on hardware.

## Validation

Test visible Emphasis `127` at Cutoff values across the full sweep, especially
Cutoff `0`, `43–48`, and `127`, with Big Filter both `0` and `127`. Confirm
that the result remains clean and that resonance remains useful. If aliasing
returns, lower the effective ceiling or revisit the feedback model.
