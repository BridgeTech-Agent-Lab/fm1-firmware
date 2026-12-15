# BoarO R42 filter-output diagnostic

R40 showed that the filter controls reached the target render callback. R41
made the filter's Q16 arithmetic safe for the FM-1 target. Neither fact proves
that the target produced different samples at the audio output.

R42 therefore adds two readouts to Developer UI:

- `FO`: peak absolute sample from the final filter stage during the current
  render block;
- `AO`: peak absolute sample written to the `app_render` output buffer during
  the current render block.

The host fixture now isolates the one-filter control matrix:

- Big Filter low/high while Cutoff is fully closed;
- Cutoff low/high while Big Filter is fully closed;
- Big Filter low/high while Cutoff is fully open;
- Emphasis low/high with both manual cutoff controls fixed;
- Contour flat/open with both manual cutoff controls fixed.

The first, second, fourth, and fifth pairs must differ in the host. The
fully-open Cutoff pair is recorded without a pass/fail threshold because the
owner reports that Big Filter then has little or no audible headroom on the
TORO; the current provisional DSP model is expected to expose that mismatch.
This remains an observation-only build: it does not change the filter
algorithm or the hardware output path.

Interpretation of the hardware test:

1. `FQ`/`FB` change but `FO` does not: the target arithmetic or filter state
   update is still wrong.
2. `FO` changes but `AO` does not: the VCA, mix, or output scaling is wrong.
3. `AO` changes but the speaker does not: the problem is after `app_render`,
   in the platform mixer/output path or the test setup.
4. Both `FO` and `AO` change: the filter is producing different target audio;
   the remaining question is whether its range and control interaction match
   the TORO behavior.
