# BoarO R46 soft drive limit

## Decision

R46 replaces the abrupt filter-drive clamp with a bounded soft limit. Drive
values up to the nominal signed filter range are unchanged. Values above that
range transition smoothly toward a maximum of 1.5 nominal ranges.

The R45 feedback curve is unchanged. This isolates the experiment to the
nonlinear drive shape that can generate high-frequency harmonics and aliasing.

## Terminology and scope

This record calls the operation a soft limit or nonlinear drive shaping. It is
not intended as a marketing description of the sound, and it does not claim
that a transistor or tube circuit is being reproduced exactly.

## Validation

R46 must first pass the existing native build, host control tests, filter WAV
diagnostics, and package checks. The key comparison is the R45 hardware
boundary: Cutoff `43`–`47` with Emphasis `96`, Big Filter `127`, Contour
Amount `0`, and MIDI note `90`. Hardware testing must verify that resonance
and self-oscillation remain present while the reported aliasing is reduced.

No hardware flash is authorized by this document.
