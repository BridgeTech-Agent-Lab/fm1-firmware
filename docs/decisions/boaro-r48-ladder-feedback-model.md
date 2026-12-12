# BoarO R48 ladder-feedback model

## Decision

R48 returns BoarO to native 44.1 kHz processing and replaces the previous raw
four-stage feedback path with a more stable ladder-inspired model:

- Four cascaded filter stages remain in place.
- The fourth-stage feedback tap passes through the smooth nonlinear transfer.
- Each stage input passes through the same smooth bounded transfer.
- The feedback strength and Cutoff/Big Filter controls remain unchanged.

The model is a behavioral digital approximation. It is not a claim to reproduce
the transistor-level Moog ladder circuit or proprietary implementation details.

## Reason

R47 restored the external 44.1 kHz contract and processed internally at 2×,
but the hardware still exhibited the same aliasing. That result suggests the
problem is not solved by sample-rate multiplication alone. The observed sharp
thresholds and hysteresis are more consistent with an overdriven nonlinear
feedback loop or digital limit cycle.

R48 applies smooth nonlinear behavior inside the ladder stages and at the
feedback tap. This avoids the abrupt transfer discontinuity of the prior hard
clamp while retaining the high Emphasis range needed for resonance testing.

## Validation

R48 must pass the existing host controls, filter WAV diagnostics, and package
checks. Hardware comparison should repeat the R45/R46 test at Emphasis `96`,
Big Filter `127`, Contour Amount `0`, A-only, MIDI note `90`, and Cutoff
`43`–`48`. The desired result is reduced aliasing with audible resonance and
self-oscillation preserved.
