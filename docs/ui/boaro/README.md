# BoarO Product UI wireframes

These SVGs are conceptual placement references for the BoarO Product UI. They
are not pixel-perfect specifications. The firmware implementation must adapt
their relative placement and grouping to the FM-1's 240×135 display.

## Screens

- `screen-1-performance.svg` — active preset name, Big Volume, Tune, Beat,
  Glide amount, Big Filter, and the Glide, Decay, and Octave buttons.
- `screen-2-volume.svg` — B-Mix-A, B FREQ, Attack, Sustain, and Decay,
  grouped under Volume.
- `screen-3-filter.svg` — Cutoff, Emphasis, Contour Amount, Contour Attack,
  and Contour Decay, grouped under Filter.

The original SVGs above are source wireframes. Approved visual-review mockups
use the `-mockup.svg` suffix and remain separate from those wireframes:

- `screen-0-splash-mockup.svg` — white splash screen with the full-color
  left-facing boar and Medieval `BOARO` wordmark.
- `screen-1-performance-mockup.svg` — performance page with framed knobs,
  waveform, Glide rail, buttons, page indicators, and the grayscale pixel boar.
- `screen-2-volume-mockup.svg` — B-Mix-A, B Freq, and volume-envelope sliders.
- `screen-3-filter-mockup.svg` — Cutoff, Emphasis, and two-line Contour sliders.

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

R60 is the first arcade-style graphics pass: it uses the wireframes as
grouping references and adds reusable monochrome frames, segmented meters,
control ticks, active LEDs, page tabs, and button states within the FM-1's
small display canvas. The visual language is intentionally native and crisp:
it uses drawing primitives rather than bitmap artwork so the same components
can be reused by future products.
