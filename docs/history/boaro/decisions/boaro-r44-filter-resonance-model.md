# BoarO R44 filter-resonance model

## Decision

R44 replaces the previous linear Emphasis-to-feedback mapping with a squared
response and a larger maximum feedback gain:

```text
emphasis_q16 = Emphasis * 65535 / 127
feedback_q16 = ((emphasis_q16 * emphasis_q16) >> 16) * 4
```

At Emphasis 127, the resulting value is 262136 in the firmware's Q16-style
diagnostic units. The value remains safe for the bounded signed filter state
and permits the nonlinear filter model to approach self-oscillation.

Big Filter remains separate from resonance. It changes the available cutoff
headroom; it does not increase feedback gain. This matches the hardware
observation that Big Filter has little additional audible effect when Cutoff is
fully open, while it still changes the filtered tone when Cutoff is closed.

## Evidence and scope

This is a behavioral DSP approximation, not a claim of circuit identity. The
decision is based on the R43 hardware observations:

- Cutoff and Big Filter audibly affect the same low-pass filter.
- Contour audibly changes the filter response.
- Maximum Emphasis produces self-oscillation at a high audible frequency.
- Lowering Cutoff lowers that oscillation, reaching approximately 880 Hz at
  the owner's fully closed Cutoff test point with Big Filter fully open.

The R44 host diagnostic uses that resonance test point for the flat/high
Emphasis pair and expects the new maximum feedback telemetry. The next
hardware check must confirm that the response is audible, controllable, and
does not become unstable or excessively loud across the Emphasis range.
