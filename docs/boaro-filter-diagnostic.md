# BoarO filter audio diagnostic

This is a host-only diagnostic for the R45 filter-control report. It does not
change the BoarO DSP or authorize hardware flashing.

`products/boaro-fm1/filter-diagnostic.txt` renders eight controlled recordings:

1. Big Filter closed/open with Cutoff fully closed.
2. Cutoff open with Big Filter fully closed.
3. Cutoff and Big Filter both open, verifying the fully-open Cutoff
   headroom saturation case.
4. Emphasis flat/high at the owner's resonance test point: Cutoff fully closed
   and Big Filter fully open.
5. Contour flat/open at the same fixed manual cutoff point.

Each case uses a fresh C4 note. The first two pairs isolate Big Filter and
Cutoff as separate contributions to one low-pass filter. The third pair
verifies the owner's observation that Big Filter has little or no audible
headroom when Cutoff is fully open. Emphasis and contour are tested with the
manual cutoff controls held fixed.

The two fully-open Cutoff captures reboot the host instrument independently so
their oscillator phase and filter state start from the same conditions.

Emphasis is modeled as resonance feedback rather than output level. Its
response is deliberately squared: the lower range remains restrained while
the top of the control can reach the higher feedback gain needed for
ladder-style self-oscillation. R45 raises the maximum feedback from roughly
4× to roughly 8× because R44 produced resonance but did not sustain
oscillation on the hardware. Big Filter changes cutoff headroom; it does not
add resonance. The owner's hardware observation is that, with Big Filter fully
open, lowering Cutoff lowers the self-oscillation frequency, reaching roughly
880 Hz at the fully closed Cutoff setting.

The workflow compares the WAVs and records frame counts, RMS,
first-difference brightness, and pairwise mean absolute difference in
`boaro-filter-diagnostic-evidence.txt`. Host capture can end on neighboring
audio-block boundaries, so pairwise differences use the shared interval while
rejecting materially different recording durations. A measurable isolated host
difference confirms that each control reaches the host DSP. The fully-open
headroom pair should now show little or no difference because the manual
cutoff model saturates at its maximum.
