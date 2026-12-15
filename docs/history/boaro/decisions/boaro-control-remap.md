# BoarO control remap

## Decision

The user-facing BoarO controls now have these assignments:

- `PRESET` encoder cycles Variable, Toro, Tuba, and Bass, saving the selected
  mode once the encoder has settled.
- `SEL` cycles the three Product UI screens and switches Developer UI pages.
- `OCT-` selects the low performance range.
- `OCT+` selects the high performance range.
- The range buttons are mutually exclusive and always leave one range active.
- `FX` is reserved for future DSP.
- `ARP` is reserved for a future arpeggiator.

The Product UI does not use PRESET as a parameter control. The Developer UI
retains its direct PRESET-to-B-Mix-A diagnostic mapping so the existing filter
and mix fixtures remain controllable; its OCT buttons retain diagnostic preset
cycling for fixed-mode coverage.

Preset and MIDI-channel changes are applied immediately but use a short
30-frame deferred-save window. Rapid movement therefore coalesces into one
storage write instead of writing once per detent.

## Rationale

Patch selection is a global action rather than a page parameter. The adjacent
OCT buttons are more useful as an always-on low/high performance-range pair,
and releasing FX and ARP preserves room for later DSP and arpeggiator work.

## Verification

Host coverage checks all four preset transitions, save-on-load behavior, both
range selections and repeated presses that must not turn the range off. It
also verifies that FX and ARP do not change the Product UI screen or range.
