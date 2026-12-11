# BoarO filter runtime diagnostic

This diagnostic candidate does not change the filter algorithm. It exposes the
values calculated inside `app_render` so a hardware test can distinguish a
control/UI problem from an audio-runtime problem.

In Developer UI, the diagnostic line shows:

- `FQ`: effective filter coefficient, 512–32768;
- `FB`: emphasis feedback value, 0–30000;
- `FE`: filter contour envelope, displayed as a 0–127 value.

The host fixture also asserts the expected runtime values at controlled
endpoints:

- live low: `FQ=512`, `FB=0`;
- live high: `FQ=32768`, `FB=30000`;
- flat contour: `FQ=512`;
- open contour: `FQ>512` and `FE>0`.

Interpretation of the hardware test:

1. If the displayed filter controls change but `FQ`, `FB`, or `FE` do not,
   the audio callback is not seeing the updated state.
2. If the runtime telemetry changes but the tone does not, the target audio
   path is executing the values but the audible output path is suspect.
3. If both telemetry and tone change, the earlier report was a test/setup
   issue rather than a missing filter connection.
