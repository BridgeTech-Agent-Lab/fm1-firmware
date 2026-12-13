# BoarO filter audio diagnostic

This is a host-only diagnostic for the R53 resonance-ceiling report. It does not
change the BoarO DSP or authorize hardware flashing.

`products/boaro-fm1/filter-diagnostic.txt` renders eleven controlled recordings:

1. Big Filter closed/open with Cutoff fully closed.
2. Cutoff open with Big Filter fully closed.
3. Cutoff and Big Filter both open, verifying the fully-open Cutoff
   headroom saturation case.
4. Emphasis flat/high at the owner's resonance test point: Cutoff fully closed
   and Big Filter fully open.
5. Contour flat/open at the same fixed manual cutoff point.
6. A-only, 50/50, and B-only mixer positions under a difficult resonance
   setting, for the shared-filter topology probe.

Each case uses a fresh low C2 note (MIDI 36). The first two pairs isolate Big Filter and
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

## R45 hardware aliasing observation

The R45 hardware test produced audible aliasing at high resonance. This is a
listening observation from the identified FM-1, not a spectral measurement;
no new WAV capture was supplied.

Reported boundaries:

- With Cutoff at `30` or lower, aliasing begins at approximately Emphasis `96`
  and above.
- With Cutoff fully open at `127`, aliasing begins at approximately Emphasis
  `117` and above.
- At the lower-Cutoff boundary, the artifact was heard only while the
  envelope was in its decay stage.

These values are diagnostic observations, not product acceptance limits. They
indicate that the high-feedback nonlinear loop can create energy that folds
back at the FM-1's 44.1 kHz rate. The decay-stage correlation may also involve
time-varying filter or envelope state and must be isolated before assigning a
single root cause.

Before R46, no anti-aliasing correction had been applied. Candidate remedies
include internal oversampling, smoother drive shaping than the previous hard
clamp, and/or a frequency-aware Emphasis ceiling. Any correction must preserve
the audible Toro-style resonance and self-oscillation behavior.

R46 was the first host-only experiment for this observation. It replaced the
hard drive clamp with a bounded soft limit while retaining the R45 feedback
curve. It is intended to reduce newly generated high-frequency harmonics; it
does not claim to solve aliasing until the host evidence and hardware listening
test agree.

R47's 2× internal processing did not materially improve the hardware aliasing
result and is not retained in R48. R48 returns to native 44.1 kHz processing
and changes the filter feedback topology instead. The four stages now use a
smooth bounded nonlinear transfer, including the feedback tap, to approximate
the stabilizing behavior of a transistor ladder without the previous abrupt
drive clamp.

R51 remaps the visible Emphasis encoder range `0–127` to an effective DSP
range of `0–113`. The display continues to show the physical control value,
but the feedback model stays below the currently observed aliasing boundary.

## Fixed-preset Big Filter correction

Fixed presets do not expose Cutoff, so their stored Cutoff value must not become
an unchangeable lower bound for the global Big Filter. In Variable mode, the
calibrated compound Cutoff/Big Filter behavior remains unchanged. In Toro, Tuba,
and Bass, the Big Filter now scales the preset's existing baseline opening:

- Big Filter `127` preserves the previous preset voicing.
- Big Filter `0` reaches a heavily filtered but nonzero native minimum, avoiding
  digital silence after the four filter stages.
- Intermediate values provide a meaningful monotonic sweep.

The host fixture `fixed-filter-diagnostic.txt` exercises all three fixed modes
at closed, midpoint, and open Big Filter positions using a low C2 note in the
intended pedal register. Each capture waits for the preset's hidden filter
contour to decay before measuring the manual Big Filter. It compares the
resulting audio captures and performs
a dependency-free DFT over the settled 300 Hz–4 kHz band, which captures the
upper harmonics of the low C2 test note without measuring only the noise floor.
The closed position must reduce that upper-harmonic energy to less than 75% of the open position
for Toro, Tuba, and Bass. This is a host regression and does not by itself
establish hardware fidelity.

## R52 shared-filter topology experiment

R52 replaces the two parallel nonlinear filter paths with one shared
four-stage filter after the oscillator mixer. The two tracked oscillator VCA
branches are mixed first, then pass through one low-pass filter. The host diagnostic records
separate A-only, 50/50, and B-only captures at the same high-resonance
settings. This is a topology experiment, not yet a hardware acceptance result.

## R53 resonance ceiling experiment

R53 keeps the R52 shared-filter topology and remaps the visible Emphasis range
`0–127` to an effective DSP range of `0–104`. This reduces the maximum
feedback from `415040` to `351560` after R52 hardware testing found aliasing at
the highest resonance settings. The purpose is to retain useful
self-oscillation while moving the nonlinear loop away from its unstable edge.
