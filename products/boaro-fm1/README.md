# BoarO native product skeleton

This directory is the first native BoarO product layer built from the frozen
FM-1 Native Instrument Foundation. It currently preserves the Foundation
probe voice and control behavior while establishing BoarO-specific identity,
metadata, workflow, and host-test boundaries.

It is intentionally not the completed BoarO instrument. The first controller
mapping increment establishes Page 1/Page 2 labels, preset-button state,
Glide, Decay, and performance Octave state. The current synthesis increment
provides two band-limited oscillators, a B interval, A/B mix, a lightweight
mapped filter, and mapped loudness attack, sustain, and decay. The provisional
Toro, Tuba, and Bass fixed states now recall stored control values while
Variable edits are retained separately. Taurus style modeling, filter-envelope
behavior, and final synthesis behavior will be added in later increments.
Page encoder values are currently bounded to 128
positions: bipolar controls use -64…63, while ordinary parameter controls use
0…127 before they are mapped into DSP ranges. The low-pass cutoff starts at
127 (fully open), the amplitude sustain target follows held notes, and new
gates restart the attack with an extended Decay release range. The UI shows
live Gate state separately from the Glide and Decay flags.

The current graphics candidate visibly identifies itself as `BOARO R72`.
The canonical release version is defined in `version.h` as `1.0.0`; the splash
renders the compact display form `VERSION: 1.0` in the lower-right position
shown by `docs/ui/boaro/boaro-splash-version-position.png`.
During normal operation, holding `EDIT` for approximately 1.5 seconds opens a
preliminary credits and notices page. `OCT-`, `OCT+`, or `FX` returns to
Product Screen 1. Holding `EDIT` during power-on remains reserved for
Developer UI mode.
Normal boot renders the Product UI, while holding `EDIT` during boot selects
the Developer UI. Product Screens 1–3 now use the approved 240×240 raster
mockups as their visual base. The firmware overlays live preset names, knob
and slider positions, button state, range state, active-note information, and
a low-rate filtered-output waveform trace on Screen 1, a live volume-envelope
curve on Screen 2, and a live estimated VCF response curve on Screen 3.
The full-color BoarO splash is also a 240×240 packed raster generated from
`docs/ui/boaro/boaro-splash-master.png`. The raster source PNGs and
deterministic C-header generators live in `ui/` and
`tools/generate_boaro_ui_assets.py` / `tools/generate_boaro_splash_assets.py`.
It is displayed once through fm1-base's `APP_SPLASH` hook for approximately
three seconds before the Product or Developer UI starts.
The candidate remains host-build-only until its artifact is reviewed and
explicitly authorized for hardware.

The conceptual Product UI wireframes are in
[`docs/ui/boaro/`](../../docs/ui/boaro/). They define three approximate screens:
Performance, Volume, and Filter. They are placement references for the next
UI implementation phase, not final pixel dimensions.

The application source begins as a product snapshot of `foundation/`. Future
changes must keep Foundation regression coverage and should be deliberate
about whether behavior belongs in the reusable foundation or in BoarO.
