# BoarO R21 release-path fix

**Status:** hardware-confirmed diagnostic fix  
**Candidate:** `boaro-native-skeleton-21`  
**Package SHA-256:** `c4037560541521f55fbdc8d68424337be0bc56d33791aa485e25abe64cabf653`

## Observed failure

With B-Mix-A set to B-only and Decay enabled, the FM-1 display showed `EB`
falling through the release stage, but the B oscillator sounded as though it
stopped immediately. A-only release behaved correctly. This was reproduced by
listening on the identified FM-1, not inferred from host output.

## Root cause

`refresh_pitch()` updated oscillator A's phase increment only while a note was
active, preserving A's increment during release. It handled oscillator B
differently by assigning zero to `phase_increment_b` when `voice.note < 0`.

Consequently, B's envelope continued to decrease, but B's waveform was frozen
at one phase. The release state was therefore visible in `EB` while the audio
path no longer produced an oscillating B signal.

## Correction

When a note is active, `refresh_pitch()` now updates both phase increments.
When the final note is released, both increments are retained. Both
oscillators therefore continue through the release envelope and become silent
only as their VCA levels reach zero.

This is a phase-lifecycle correction; it does not change the ASD parameter
ranges, mix law, filter, or button mapping.

## Evidence

- Attempt 21 native package build passed.
- Host package and envelope-routing checks passed.
- R21 visibly identifies itself on the FM-1.
- Hardware listening confirmed an audible B-only release tail with Decay on.
- The trusted full-flash backup remains
  `firmware/backups/fm1-20261210-153402.bin` with SHA-256
  `099997d9dcdadb35ec84f9e09bd35da36128ea8510e57e1d0a9395bc74ff80fa`.

## Test lesson

The earlier host test measured envelope-related WAV RMS values, but did not
assert that each isolated oscillator continued to produce AC waveform energy
after note-off. A state readout and a decaying RMS value are insufficient to
prove oscillator continuity.

Future oscillator tests must isolate A and B and verify, during release:

1. the displayed/state envelope falls;
2. the isolated oscillator continues to show nonzero AC energy at an expected
   pitch while its envelope is nonzero; and
3. the output reaches silence after the envelope completes.

Hardware listening remains authoritative for audible-path defects that host
tests cannot model.

## Next work boundary

R21 closes the current oscillator-release diagnostic. The next product work
should proceed one control family at a time: freeze the proven oscillator and
envelope path, then validate filter behavior, preset voicings, controller
pickup, and the Angry/Evil style differences separately. Each increment needs
its own host evidence, visible build identifier, archived package, and
authorized hardware test.
