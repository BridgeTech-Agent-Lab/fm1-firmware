# BoarO native product layer

This directory is the native BoarO product layer built from the frozen FM-1
Native Instrument Foundation. It establishes BoarO-specific identity,
metadata, workflow, host-test boundaries, synthesis, controls, and Product UI.

The product provides two band-limited oscillators, a B interval, A/B mix, a
shared low-pass filter, mapped loudness and filter contours, and the Toro,
Tuba, Bass, and Variable states. Variable edits are retained during the
session. The Product UI provides three raster-backed screens, live controls,
waveform and envelope displays, the VCF response display, and a developer
inspection mode.
Page encoder values are currently bounded to 128
positions: bipolar controls use -64…63, while ordinary parameter controls use
0…127 before they are mapped into DSP ranges. The low-pass cutoff starts at
127 (fully open), the amplitude sustain target follows held notes, and new
gates restart the attack with an extended Decay release range. The UI shows
live Gate state separately from the Glide and Decay flags.

Preset persistence is committed shortly after you change presets with the
`PRESET` encoder, once the encoder has settled. BoarO restores the selected
preset and the Variable working controls after power-up. Big Filter starts
fully open at `127` on power-up. Turning the unit off immediately after an
encoder change, before the brief save-settle period completes, discards that
unsaved change. Big Filter, Glide, Decay, and the performance octave are not
persisted.

The canonical release version is defined in `version.h` as `1.0.2`; the splash
renders the compact display form `VERSION: 1.0` in the lower-right position
shown by `docs/ui/boaro/boaro-splash-version-position.png`.
BoarO's community identity namespace is `FM-1_7265`: development packages
report `FM-1_726500`, and release packages append the three two-digit version
components. For example, the next package built as version `1.0.3` will report
`FM-1_7265010003`. The already-published v1.0.2 package retains its original
`FM-1_1200` identity until it is replaced by a deliberately rebuilt release.
The Developer UI identifies a build as `BOARO 1.0 g<short-commit>`. CI
generates that commit identity; standalone local builds use `local`.
During normal operation, holding `EDIT` for approximately 1.5 seconds opens a
preliminary credits and notices page. `OCT-` or `OCT+` returns to Product
Screen 1. Holding `EDIT` during power-on remains reserved for Developer UI
mode.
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
three seconds before the Product or Developer UI starts. The forthcoming
`boaro-v1.0.2` package is intended to preserve that validated behavior on the
identified `0x856014` FM-1 unit.

The physical control LEDs use fm1-base's multiplexed light layers. BoarO gives
the panel and keybed a low glow, promotes active Glide, Decay, Octave, page,
Developer UI, and PLAY states to the bright layer, and lights the currently
held or in-range MIDI-selected key brightly. The LED brightness behavior is
independent of the on-screen octave shading.

The `PRESET` encoder cycles Variable, Toro, Tuba, and Bass and saves the
selected patch. `SEL` cycles the three Product UI screens. `OCT-` selects the
low performance range and `OCT+` selects the high performance range; they are
an always-on pair rather than an on/off toggle. `FX` and `ARP` are currently
reserved for future features. In Developer UI, the diagnostic mapping retains
direct B-Mix-A access on `PRESET`, while `OCT-` and `OCT+` retain the diagnostic
preset-cycle behavior.

Short-press `GLO` to open the MIDI Management page. BoarO starts on receiving
channel 1; turn `K1` to select any channel from 1 through 16. The selected
channel applies to USB, TRS, and Bluetooth MIDI input. Short-press `GLO` again
to return to Product Screen 1. The selected channel is stored with BoarO
settings.

External MIDI note-ons and note-offs are accepted only in MIDI range `17..55`,
the union of BoarO's LOW (`17..43`) and HIGH (`29..55`) performance ranges.
This keeps external controllers in the instrument's bass register regardless of
the currently selected range. The FM-1 touch keybed retains its normal
LOW/HIGH behavior.

BoarO recognizes MIDI CC 123 (All Notes Off) and CC 120 (All Sound Off) on
the selected channel. A long press of `PLAY/STOP` performs a local hard panic:
it clears MIDI and physical note ownership, stops the gate and envelopes, and
preserves all patch, range, and MIDI-channel settings.

The approved enhanced Product UI masters are in
[`docs/ui/boaro/enhanced-screens/`](../../docs/ui/boaro/enhanced-screens/),
with the 240×240 integration and palette-reduction decision recorded in
[`docs/decisions/boaro-enhanced-product-ui.md`](../../docs/decisions/boaro-enhanced-product-ui.md).
The conceptual Product UI wireframes are in
[`docs/ui/boaro/`](../../docs/ui/boaro/). They define three approximate screens:
Performance, Volume, and Filter. They are placement references for the next
UI implementation phase, not final pixel dimensions.

The application source begins as a product snapshot of `foundation/`. Future
changes must keep Foundation regression coverage and should be deliberate
about whether behavior belongs in the reusable foundation or in BoarO.
