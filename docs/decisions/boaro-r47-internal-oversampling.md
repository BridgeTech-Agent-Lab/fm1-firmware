# BoarO R47 internal oversampling

## Decision

R47 processes the oscillator and nonlinear filter at 2× the FM-1 output rate:

- External output: 44.1 kHz.
- Internal DSP rate: 88.2 kHz.
- Downsampling: average the two internal samples into one output sample.

The external FM-1 audio contract remains unchanged. Envelope and glide timing
remain expressed in external output samples, while oscillator phase and filter
state advance twice for each emitted sample.

## Reason

R46's soft drive limit did not provide enough evidence that the hardware
aliasing boundary had improved. Internal 2× processing raises the nonlinear
filter's working Nyquist frequency without requiring the FM-1 platform or USB
audio contract to change to 96 kHz.

The filter coefficient is converted to two half-rate steps so the cutoff
response remains approximately consistent with the external-rate model.

## Limits

This is an experiment, not a claim that 2× processing eliminates aliasing.
The target's real-time CPU margin remains unmeasured. R47 must pass host
tests, package checks, and hardware listening before it can be retained.
