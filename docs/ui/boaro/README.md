# BoarO Product UI wireframes

These SVGs are conceptual placement references for the BoarO Product UI. They
are not pixel-perfect specifications. The FM-1's active display is 240×240
pixels; the earlier 240×135 files are preserved as historical first-pass
references.

## Screens

- `screen-1-performance.svg` — active preset name, Big Volume, Tune, Beat,
  Glide amount, Big Filter, and the Glide, Decay, and Octave buttons.
- `screen-2-volume.svg` — B-Mix-A, B FREQ, Attack, Sustain, and Decay,
  grouped under Volume.
- `screen-3-filter.svg` — Cutoff, Emphasis, Contour Amount, Contour Attack,
  and Contour Decay, grouped under Filter.

The original SVGs above are source wireframes. The first visual-review
mockups use the `-mockup.svg` suffix and remain preserved. The current
approved 240×240 mockups use the `-240.svg` suffix:

- `screen-0-splash-mockup.svg` — white splash screen with the full-color
  left-facing boar and Medieval `BOARO` wordmark.
- `screen-1-performance-mockup.svg` — performance page with framed knobs,
  waveform, Glide rail, buttons, page indicators, and the grayscale pixel boar.
- `screen-2-volume-mockup.svg` — B-Mix-A, B Freq, and volume-envelope sliders.
- `screen-3-filter-mockup.svg` — Cutoff, Emphasis, and two-line Contour sliders.

Current approved 240×240 mockups:

- `screen-1-performance-240.svg` — full-height performance screen with the
  pedalboard visualization in the lower display area.
- `screen-2-volume-240.svg` — volume sliders with a lower envelope and range
  monitor.
- `screen-3-filter-240.svg` — filter sliders with a lower VCF response and
  low-pass status monitor.

The mockups are art-direction references, not firmware assets. They preserve
the intended grouping, spacing, labels, and visual hierarchy before the native
FM-1 graphics implementation is updated.

The splash mockup uses these supporting review assets:

- `boaro-splash-boar.png` — full-color rendered boar image.
- `boaro-splash-wordmark.png` — rendered Medieval `BOARO` wordmark.
- `UnifrakturCook-Regular.ttf` and `UnifrakturCook-OFL.txt` — the source font
  and its accompanying license record.

The original wireframes remain the placement references; do not overwrite them
when revising the mockups.

The word `PRESET` in the conceptual drawing represents the preset-name area;
the final UI should display only the active name: `VARIABLE`, `TORO`, `TUBA`,
or `BASS`, without a separate `PRESET` label.

The detailed visual direction is recorded in
[`boaro-visual-style-reference.md`](boaro-visual-style-reference.md). The
Behringer Toro front panel is used as a composition and era reference, not as
artwork to reproduce.

## Visual direction

BoarO uses white on matte black, with gray borders, secondary labels, and
disabled controls. The yellow/orange treatment is reserved for Killer Bee.

The wireframes distinguish knob-style controls from slider-style controls but
do not prescribe exact geometry, font sizes, or pixel measurements. The final
UI may show a temporary numeric value while a control is moving, while resting
on visual control positions and clear grouping.

The earlier native graphics pass used the wireframes as grouping references
and added reusable monochrome frames, segmented meters, control ticks, active
LEDs, page tabs, and button states. The approved 240×240 designs now use the
full display area and are the source for the next raster/native integration
pass.
