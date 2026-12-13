# BoarO Geddy Lee Foot Easter Egg

Status: deferred product feature; not implemented in the current release.

## Concept

When the user performs a long press of `GLO` during normal BoarO operation, a
single footprint from the `👣` emoji appears over the currently highlighted
pitch-class box on the pedal-board display. The footprint should follow the
active pitch-class highlight as notes are played.

The joke is a small tribute to Geddy Lee's famously expressive bass-playing
footwork. It is intentionally an easter egg rather than a primary control or
status indicator.

## Proposed behavior

- Trigger: long press of `GLO` during normal Product UI operation.
- Display: one footprint, not the full two-print emoji sequence if the raster
  budget requires selecting a single print.
- Position: centered over the active pitch-class key box.
- Lifetime: remain visible while the easter-egg mode is active, or until the
  next relevant UI reset; choose the least surprising behavior during testing.
- Audio: no effect on synthesis, MIDI, presets, persistence, or controls.
- Developer UI and boot mode: no special behavior required.

## Implementation notes

The footprint will need to be converted into a small monochrome raster that
fits the FM-1's 240×240 display and existing BoarO palette. Preserve the
ordinary four-level octave shading underneath it. Add a host test for the long
press trigger and active-key positioning before hardware validation.
