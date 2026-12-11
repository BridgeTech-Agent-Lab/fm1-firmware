# BoarO filter audio diagnostic

This is a host-only diagnostic for the R43 filter-control report. It does not
change the BoarO DSP or authorize hardware flashing.

`products/boaro-fm1/filter-diagnostic.txt` renders eight controlled recordings:

1. Big Filter closed/open with Cutoff fully closed.
2. Cutoff open with Big Filter fully closed.
3. Cutoff and Big Filter both open, verifying the fully-open Cutoff
   headroom saturation case.
4. Emphasis flat/high with both manual cutoff controls at midpoint.
5. Contour flat/open with both manual cutoff controls at midpoint.

Each case uses a fresh C4 note. The first two pairs isolate Big Filter and
Cutoff as separate contributions to one low-pass filter. The third pair
verifies the owner's observation that Big Filter has little or no audible
headroom when Cutoff is fully open. Emphasis and contour are tested with the
manual cutoff controls held fixed.

The two fully-open Cutoff captures reboot the host instrument independently so
their oscillator phase and filter state start from the same conditions.

The workflow compares the WAVs and records RMS, first-difference brightness,
and pairwise mean absolute difference in
`boaro-filter-diagnostic-evidence.txt`. A measurable isolated host difference
confirms that each control reaches the host DSP. The fully-open headroom pair
should now show little or no difference because the manual cutoff model
saturates at its maximum.
