# BoarO R41 filter arithmetic fix

## Observation

R40 runtime telemetry proved that the FM-1 audio callback received changing
filter values (`FQ` and `FB`), while hardware listening still reported no
audible filter response. The host diagnostic produced large live-filter and
contour WAV differences from the same source.

## Root cause addressed

The four filter stages used signed 32-bit multiplication for
`(drive - state) * filter_q16`. The bounded operands can reach approximately
`131070 * 32768`, which exceeds the signed 32-bit range. The emphasis feedback
path used the same unsafe arithmetic form. Host compiler wrapping happened to
produce useful output, but that behavior was not portable to the PI32v2 target.

## Correction

R41 uses a split fixed-point multiply that preserves Q16 scaling without
requiring a 64-bit runtime helper or signed overflow. The filter topology,
control mapping, and parameter ranges are unchanged.

R41 is a diagnostic correction candidate, not a release candidate. Hardware
validation still requires the visible `BOARO R41` identifier and the existing
recovery/flash safety gates.
