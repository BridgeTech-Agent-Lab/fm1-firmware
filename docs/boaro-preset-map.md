# BoarO provisional preset map

This document defines the current implementation targets for the three fixed
presets and the initial Variable mode. Values are provisional and may be
adjusted during final tuning against the owner's TORO and the reference WAVs.

Variable is an editable mode, not a fourth fixed preset. Its current startup
state is a provisional transcription of the Bouncy Bass patch diagram in the
official TORO Quick Start Guide; its stored controls remain active. Toro, Tuba,
and Bass are fixed preset states; their stored synthesis controls are locked
while the approved live controls remain available.

## Current map

FM-1 values are the approximate normalized values used by the current product
layer. Source values marked `0–10` came from the TORO panel scale. A bipolar
source value maps approximately to `−64…63`; a unipolar value maps to
`0…127`.

| Parameter | Toro | Variable initial | Tuba | Bass |
| --- | ---: | ---: | ---: | ---: |
| Tune | `0` ← source 5 | `0` ← source 5 | `inherit*` | `inherit*` |
| Beat | `+13` ← source 6 | `16` ← owner-approved Variable tuning / 50 bp | `inherit*` | `inherit*` |
| Glide amount | `18` ← final default | `18` ← final default | `inherit*` | `inherit*` |
| B-Mix-A | `0` ← source 5 / 50–50 | `0` ← source 5 / 50–50 | `−64` / A only | `0` / 50–50 |
| B FREQ | `−39` ← hardware startup tuning | `3` ← owner-approved Variable tuning / +6.95 st | `inherit*`, inaudible | `−39`, slight flat detune |
| Attack | `0` | `0` | `inherit*` | `inherit*` |
| Sustain | `86` ← source 6.8 | `127` ← Bouncy Bass diagram ≈10/10 | `inherit*` | `inherit*` |
| Decay | `50` ← source 3.9 | `25` ← Bouncy Bass diagram ≈2/10 | `inherit*` | `inherit*` |
| Cutoff | `64` ← source 5 | `25` ← Bouncy Bass diagram ≈2/10 | `16` ← 1.25 | `17` ← 1.3 |
| Emphasis | `27` ← source 2.1 | `51` ← Bouncy Bass diagram ≈4/10 | `44` ← 3.5 | `29` ← 2.3 |
| Contour Amount | `50` ← source 3.9 | `127` ← Bouncy Bass diagram ≈10/10 | `67` ← 5.25 | `102` ← 8 |
| Contour Attack | `48` ← source 3.8 | `64` ← Bouncy Bass diagram ≈5/10 | `76` ← 6 | `27` ← 2.1 |
| Contour Decay | `24` ← source 1.9 | `0` ← Bouncy Bass diagram ≈0/10 | `75` ← 5.9 | `0` |
| Big Filter | `127` ← source 10 | `127` ← source 10 | Global/live | Global/live |

`inherit*` means a provisional Toro baseline inheritance, not a recovered
factory value.

## Mode behavior

### Variable

Variable starts from the Bouncy Bass-derived state above, with Beat and B FREQ
adjusted to the owner-approved final-tuning values. Tune starts centered, Glide starts
at the current final default `18`, and all stored
controls are editable, including B-Mix-A, B FREQ, loudness controls, cutoff,
emphasis, and filter contour controls. The Variable octave control remains
separate from the FM-1 performance Octave buttons.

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
- Variable startup: provisional Bouncy Bass transcription from the official
  TORO Quick Start Guide's printed pages 44–45. Tune and Beat are centered;
  the diagram's approximate 0–10 slider positions are normalized to FM-1
  values. Hardware listening validation is still required.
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

## Bouncy Bass transcription note

The Variable startup values marked “Bouncy Bass diagram” are not recovered
factory data. They are approximate readings from the Bouncy Bass starter patch
shown in the official [TORO Quick Start Guide](https://images.thomann.de/pics/atg/atgdata/document/manual/565552_behringer_toro_qs_guide.pdf#page=23),
whose Tune and Beat controls are centered and whose sliders are drawn on a
0–10 scale. The current Variable Beat and B FREQ values are subsequent
owner-directed final-tuning adjustments from that initial transcription.
