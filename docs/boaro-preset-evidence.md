# BoarO fixed-preset evidence

This record separates owner-confirmed settings from WAV-derived observations
and implementation hypotheses.

## Toro baseline and Variable startup

The owner confirms that the settings recorded in `toro_wavs/variable-settings.txt`
are also the fixed Toro voicing:

| Parameter | Toro baseline | Historical Variable state |
| --- | ---: | ---: |
| Tune | 5 | 5 |
| Beat | 6 | 6 |
| Glide | 5 | 5 |
| Variable octave | Med | Med |
| B-Mix-A | 5 | 5 |
| Oscillator B FREQ | 1.8 / hardware-tuned startup position | 1.8 / hardware-tuned startup position |
| Attack | 0 | 0 |
| Sustain Level | 6.8 | 6.8 |
| Decay | 3.9 | 3.9 |
| Cutoff | 5 | 5 |
| Emphasis | 2.1 | 2.1 |
| Contour Amount | 3.9 | 3.9 |
| Contour Attack | 3.8 | 3.8 |
| Contour Decay | 1.9 | 1.9 |
| Big Filter | 10 | 10 |

Interpretation:

- Toro recalls this fixed voicing.
- This table records the owner-confirmed Toro match and the historical
  Variable state before the current Bouncy Bass-derived startup experiment.
- Variable remains an editable mode, not a fourth fixed preset. Its current
  startup values are tracked in `docs/boaro-preset-map.md` and are provisional.
- Big Filter and MASTER remain live performance controls as specified by the
  product contract.

This is owner-confirmed control evidence, not a value inferred from the WAV
spectra.

## Tuba and Bass

No complete internal knob settings are currently available for Tuba or Bass.
The existing WAV analysis provides reference recordings and descriptive
profiles, not a unique inverse solution for the hidden preset states.

Known evidence:

- Both are audibly less bright than Toro according to the owner.
- The reference report measured representative low-frequency and spectral
  differences between the three groups.
- Published Taurus calibration describes oscillator unison for Taurus/Bass
  and B one octave above A for Tuba. This is historical calibration evidence,
  not proof of the owner's Behringer TORO preset implementation.

Initial Tuba and Bass parameter values must therefore be marked as
implementation hypotheses and judged against the supplied reference WAVs and
the owner's ears. They must not be presented as recovered factory settings.

## Implementation order

1. Implement Toro recall from the owner-confirmed baseline above.
2. Preserve the Toro values as Variable's initial editable state, including
   the shared B FREQ startup tuning.
3. Implement Tuba and Bass as separately stored fixed hypotheses.
4. Require distinct host renders and hardware listening checks for all three
   fixed modes.
5. Keep the final Tuba/Bass values provisional until their reference match is
   accepted in the final tuning round.
