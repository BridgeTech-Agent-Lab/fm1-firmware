# BoarO filter audio diagnostic

This is a host-only diagnostic for the R32 filter-control report. It does not
change the BoarO DSP or authorize hardware flashing.

`products/boaro-fm1/filter-diagnostic.txt` renders four controlled recordings:

1. `boaro-filter-live-low.wav`: Cutoff, Big Filter, and Emphasis at minimum.
2. `boaro-filter-live-high.wav`: the same controls at maximum.
3. `boaro-filter-contour-flat.wav`: contour amount at zero.
4. `boaro-filter-contour-open.wav`: contour amount, attack, and decay at maximum.

Each case uses a fresh C4 note. The live pair tests controls that should affect
a held note immediately. The contour pair tests the event-driven filter
envelope and therefore uses separate note-on events.

The workflow compares the WAVs and records frame counts, RMS, first-difference
brightness, and pairwise mean absolute difference in
`boaro-filter-diagnostic-evidence.txt`. A zero or near-zero live-pair
difference would support the hypothesis that the target/runtime audio path is
not observing updated filter state. A measurable host difference would instead
leave the hardware/runtime path as the next suspect.
