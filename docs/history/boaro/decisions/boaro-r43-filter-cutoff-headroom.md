# BoarO R43 filter cutoff headroom model

R43 updates the provisional target DSP model using the owner's controlled TORO
observation:

- Cutoff fully open makes Big Filter inaudible because no cutoff headroom
  remains.
- Cutoff fully closed with Big Filter fully open is approximately half open.
- Cutoff and Big Filter therefore control one bounded low-pass VCF path; they
  are not independent serial filters.

The implementation maps Cutoff to the primary opening, then lets Big Filter
use up to half of the remaining opening. The filter contour is applied after
that manual cutoff value and remains independently testable. This is a
behavioral approximation, not a claim of recovered proprietary circuitry.

The host fixture verifies the endpoint values and retains the isolated WAV
comparisons. Hardware validation remains required to determine whether this
mapping is close enough to the owner's TORO.
