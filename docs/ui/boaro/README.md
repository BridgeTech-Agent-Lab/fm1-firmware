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

The SVGs remain art-direction references. The approved 240×240 screens are
also rasterized into `products/boaro-fm1/ui/screen-*-240.png` and converted
by `tools/generate_boaro_ui_assets.py` into the generated
`products/boaro-fm1/ui/boaro_ui_assets.h` firmware asset. The firmware draws
the raster base and adds live control overlays; the source PNGs and generator
must remain in sync when the approved artwork changes. The generator stores
two 4-bit palette pixels per byte and uses a small 4 KiB-window LZ stream, so
the three full-screen images remain practical for the FM-1 application size.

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

The native implementation uses the approved 240×240 raster screens as the
visual base, then overlays live preset names, control positions, button state,
range state, and active-note information. The Developer UI remains a separate
diagnostic view. The product raster is redrawn only when its visible state
changes so the asset does not become a per-audio-frame rendering burden.
