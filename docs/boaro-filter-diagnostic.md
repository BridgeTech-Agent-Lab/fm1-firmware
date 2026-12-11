# BoarO filter audio diagnostic

This is a host-only diagnostic for the R42 filter-control report. It does not
change the BoarO DSP or authorize hardware flashing.

`products/boaro-fm1/filter-diagnostic.txt` renders eight controlled recordings:

1. Big Filter closed/open with Cutoff fully closed.
2. Cutoff open with Big Filter fully closed.
3. Cutoff and Big Filter both open, recording the fully-open Cutoff
   headroom case separately.
4. Emphasis flat/high with both manual cutoff controls at midpoint.
5. Contour flat/open with both manual cutoff controls at midpoint.

Each case uses a fresh C4 note. The first two pairs isolate Big Filter and
Cutoff as separate contributions to one low-pass filter. The third pair is
recorded because the owner's TORO has little or no audible Big Filter headroom
when Cutoff is fully open; it is evidence, not yet a pass/fail criterion for
the current provisional DSP mapping. Emphasis and contour are tested with the
manual cutoff controls held fixed.

The workflow compares the WAVs and records RMS, first-difference brightness,
and pairwise mean absolute difference in
`boaro-filter-diagnostic-evidence.txt`. A measurable isolated host difference
confirms that each control reaches the host DSP. The fully-open headroom pair
is retained for comparison with the owner's hardware observation rather than
being declared correct automatically.
