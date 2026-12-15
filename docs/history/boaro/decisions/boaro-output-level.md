# BoarO output-level calibration

BoarO keeps its oscillator, VCA, and shared-filter state in a compact internal
sample range. The FM-1 foundation, however, expects an application render in
its signed 24-bit-ish `lr` range. The previous final output path applied the
master level but omitted the four-bit conversion from the BoarO filter range to
the foundation render range. That made BoarO materially quieter than the stock
instrument and than the reference recordings.

The final output path now restores that render-scale conversion after applying
the foundation-provided master value. It clamps the intermediate value before
the conversion and clamps the result below signed 24-bit full scale. The
master-volume curve is unchanged.

The host smoke test requires a sustained note to produce an output peak above
500,000 in the foundation render units. This is a calibration guard, not a
claim that the stock hardware output has a particular absolute dB level.

The initial hardware check should use a low monitor volume and exercise:

- Variable, Toro, Tuba, and Bass;
- A-only, B-only, and mixed oscillator output;
- high notes and the highest filter emphasis;
- Big Filter fully open and fully closed.

Any unexpected high-note spike or clipping is a release blocker.
