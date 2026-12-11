# BoarO provisional preset map

This document defines the current implementation targets for the three fixed
presets and the initial Variable mode. Values are provisional and may be
adjusted during final tuning against the owner's TORO and the reference WAVs.

Variable is an editable mode, not a fourth fixed preset. It begins from the
Toro-like baseline but leaves its stored controls active. Toro, Tuba, and Bass
are fixed preset states; their stored synthesis controls are locked while the
approved live controls remain available.

## Current map

FM-1 values are the approximate normalized values used by the current product
layer. Source values marked `0–10` came from the TORO panel scale. A bipolar
source value maps approximately to `−64…63`; a unipolar value maps to
`0…127`.

| Parameter | Toro | Variable initial | Tuba | Bass |
| --- | ---: | ---: | ---: | ---: |
| Tune | `0` ← source 5 | `0` ← source 5 | `inherit*` | `inherit*` |
| Beat | `+13` ← source 6 | `+13` ← source 6 | `inherit*` | `inherit*` |
| Glide amount | `64` ← source 5 | `64` ← source 5 | `inherit*` | `inherit*` |
| B-Mix-A | `0` ← source 5 / 50–50 | `0` ← source 5 / 50–50 | `−64` / A only | `0` / 50–50 |
| B FREQ | `−39` ← hardware startup tuning | `−39` ← hardware startup tuning | `inherit*`, inaudible | `−39`, slight flat detune |
| Attack | `0` | `0` | `inherit*` | `inherit*` |
| Sustain | `86` ← source 6.8 | `86` ← source 6.8 | `inherit*` | `inherit*` |
| Decay | `50` ← source 3.9 | `50` ← source 3.9 | `inherit*` | `inherit*` |
| Cutoff | `64` ← source 5 | `64` ← source 5 | `16` ← 1.25 | `17` ← 1.3 |
| Emphasis | `27` ← source 2.1 | `27` ← source 2.1 | `44` ← 3.5 | `29` ← 2.3 |
| Contour Amount | `50` ← source 3.9 | `50` ← source 3.9 | `67` ← 5.25 | `102` ← 8 |
| Contour Attack | `48` ← source 3.8 | `48` ← source 3.8 | `76` ← 6 | `27` ← 2.1 |
| Contour Decay | `24` ← source 1.9 | `24` ← source 1.9 | `75` ← 5.9 | `0` |
| Big Filter | `127` ← source 10 | `127` ← source 10 | Global/live | Global/live |

`inherit*` means a provisional Toro baseline inheritance, not a recovered
factory value.

## Mode behavior

### Variable

Variable starts from the Toro-like baseline with B FREQ at the hardware-tuned
startup value `−39`. All stored controls are editable,
including B-Mix-A, B FREQ, loudness controls, cutoff, emphasis, and filter
contour controls. The Variable octave control remains separate from the FM-1
performance Octave buttons.

### Toro

Toro recalls the baseline above. Its stored synthesis controls are fixed. The
player can still change Tune, Beat, the global Big Filter, Glide, Decay, and
performance Octave according to the approved control map.

### Tuba

Tuba sets B-Mix-A to A-only. Oscillator B remains modeled and its Beat/B FREQ
state still exists, but B contributes zero audio through the mixer. The supplied
Tuba filter values make the initial voicing darker than Toro. Unlisted values
inherit the Toro baseline provisionally.

### Bass

Bass mixes A and B equally and uses B FREQ `−39`, the current encoder position
for a very small flat near-unison detune. Its supplied filter values provide a
darker initial voicing with a stronger contour amount and zero contour decay.
Unlisted values inherit the Toro baseline provisionally.

## Evidence status

- Toro baseline: owner-confirmed from the supplied Variable settings and the
  owner's close Toro match, including Contour Amount 3.9.
- Variable baseline: owner-confirmed starting point, with the B FREQ adjustment
  confirmed by the first R24 hardware listening test; later personal edits are
  allowed.
- Tuba overrides: owner-provided initial slider values; B-only mix is
  owner-confirmed behavior.
- Bass overrides: owner-provided initial slider values; B-Mix-A and B FREQ are
  owner-provided target positions.
- Inherited Tuba/Bass values: implementation hypotheses.
- Final acoustic match: not yet established.

## Final-tuning rule

Do not silently change these values while implementing other features. Any
audible correction should update this map with the observed reason, source,
new value, and whether the value is owner-confirmed, measured, or still a
hypothesis.
