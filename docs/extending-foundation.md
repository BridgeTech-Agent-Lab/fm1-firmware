# Extending the FM-1 Native Instrument Foundation

This guide describes how to create a product firmware from the frozen
Foundation Probe without confusing the reusable platform work with a
product-specific instrument.

## Starting point

Use the `foundation-probe-v1.0.1` prerelease and preserve these inputs:

- `fm1-base` revision `4860f8cd8ae671a8f69cccf279fbc1c2dc475680`
- Recursive `felucca-bsp` submodule at the revision selected by that checkout
- The pinned toolchain and dependency setup in the Foundation workflow
- The native `fm1-base` `.fwsc` packaging path

The local `template/` directory is historical and is not the active target
foundation. Product work should begin from `foundation/` and the current
workflow structure.

## Product-layer responsibilities

A product application owns its:

- Audio voice and modulation model
- Encoder ranges and parameter mapping
- Button actions and page behavior
- Preset/state model and persistence policy
- Product display and terminology
- Host scenarios and product-specific acceptance tests
- Product metadata in `fm1.toml`

The Foundation supplies the FM-1 application lifecycle, audio callback,
keybed/touch path, MIDI plumbing, display primitives, encoder detents, host
simulator contract, and native package path.

## Performance input contract

Products that want the complete shared input path should use
`framework/input.h`. `FmInputPump` owns the repetitive plumbing: it edge
detects the physical-key mask, maps a key only when it is pressed, retains the
mapped note until release, applies MIDI source/channel/range policy, tracks
ownership across keybed and MIDI sources, and dispatches CC, realtime, and
panic events. The product supplies a key-to-note callback and note/CC/
realtime/panic callbacks; it remains responsible for deciding what a musical
transition does to its voice, arpeggiator, or gate.

Initialize it with `fm_input_pump_init()`, update its MIDI policy before
draining platform MIDI packets with `fm_input_pump_set_midi_policy()`, pass
each packet to `fm_input_pump_midi()`, and pass the current touch mask once per
foreground frame to `fm_input_pump_touch()`. Call `fm_input_pump_panic()` for
the product's panic action. The helper deliberately does not poll a platform
or generate audio, which keeps those lifecycle and musical decisions in the
product layer.

`framework/midi.h` normalizes MIDI note-on, note-off, and velocity-zero
note-on messages into `FmMidiNoteEvent` after applying the product's channel
and note-range policy. `framework/note.h` tracks ownership separately for the
physical keybed and MIDI, including repeated note-ons and the case where both
sources hold the same note. A product receives `became_held` and
`became_released` transitions and decides whether those transitions control a
gate, a pitch, an arpeggiator, or a mute state.

The tracker is source-independent: a release from one source does not close a
note that another source still owns. A long PLAY/STOP panic clears every
source and the product's downstream voice state. Starting transport while a
source is already held does not synthesize a new note event; products should
sample the tracker state when deciding whether PLAY opens or preserves a gate.

## Product bootstrap contract

Touch-enabled products must declare `APP_TOUCH` in `app.h`, include
`framework/touch.h`, call `fm_touch_enable()` once from `app_ui_init()`, call
`fm_touch_poll()` once from `app_frame()`, and read the current key mask with
`fm_touch_keys()`. The wrapper turns a missing `APP_TOUCH` declaration into a
clear compile-time error instead of a late native link failure. The Foundation
workflow also runs `tools/check_touch_contract.py` before installing the
toolchain, so a product with an incomplete lifecycle is rejected early.

The Foundation probe and its workflow are the reference starter structure:
copy the application overlay, framework headers, generated assets, host
scenario, and native workflow together, then change only the product-owned
voice, controls, UI, metadata, and tests.

The starter overlays the runtime implementation in `framework/instrument.c`
and includes it in the FM-1 unity build. Products using the timed
`FmInstrument` block-render contract therefore receive both its header and
implementation; products that render directly from `app_render()` can leave
that contract unused.

Generated repositories also include the project `LICENSE` and a
`THIRD_PARTY_NOTICES.md` file with the pinned `fm1-base` revision, recursive
board-support notice, and optional-component licensing checklist. Update that
notice before enabling Bluetooth, Ableton Link, Wi-Fi, fonts, storage, or
other optional components.

For a new repository, generate that structure from the checked starter:

```sh
python3 tools/create_native_product.py \
  --slug killerbee \
  --display-name "Killer Bee" \
  --id-prefix FM-1_7270 \
  --repository https://github.com/BridgeTech-Agent-Lab/killerbee \
  --output ../killerbee
```

The generator copies the reusable framework headers and unit tests, creates a
touch-enabled silent application, installs the early touch-contract checker,
and writes a product-specific workflow. The generated workflow pins the
Foundation base revision, creates development/release identities, runs every
shared framework test and the product host scenario, verifies the package and
identity, and uploads a root-level `README.md`, `SHA256SUMS`, and `.fwsc`
candidate. It builds with Bluetooth disabled unless the product later opts in
explicitly.

Generated product starters include `tools/generate_assets.py` and the shared
`tools/generate_raster_assets.py` implementation. Add a product-owned
`docs/ui/raster-assets.json` manifest and source images under
`docs/ui/<product>/`; run the wrapper locally to create the checked-in
headers. The starter workflow invokes the wrapper after installing Pillow and
reruns when any `docs/ui/**` file changes.

The starter also runs `tools/check_target_arithmetic.py` before installing the
target toolchain. The FM-1 target does not provide the compiler runtime helper
needed by arbitrary 64-bit division or remainder, so products should use
bounded 32-bit or fixed-point arithmetic. Wide multiplication and shifts remain
available when their bounds are explicit.

The starter also provides `version.h`. CI replaces its `DEV` fallback with
the version from a `product-vMAJOR.MINOR.PATCH` tag. Use
`PRODUCT_VERSION_LABEL` for splash and Credits displays so development and
release builds cannot silently disagree about their visible version.

## Browser installer and release workflow

Generated products also include `install.html`, a product-named Web MIDI
installer, the pinned FM-1 browser modules, and a
`<product>-web-candidate.yml` workflow. Publishing a tag named
`<product>-vMAJOR.MINOR.PATCH` makes that workflow download the matching
release package and `SHA256SUMS`, verify the package hash, render the version
and package identity into the installer, validate the browser payload, attach
`<product>-web-vMAJOR.MINOR.PATCH.tar.gz` to the release, and upload a
deployable candidate artifact.

Use `tools/deploy-web-assets.sh --check <archive>` before deployment. The
deployment form copies only `install.html`, `downloads/`, `web/`, and
`SHA256SUMS`, so a separately maintained manual page or artist stylesheet is
left alone. The installer writes the application update path only; it does
not expose bootloader or factory-region operations.

## FX management shell

`framework/fx.h` provides an audio-neutral `FmFxShell`. A product registers
static `FmFxDescriptor` records containing an effect name and up to four
`FmControlDescriptor` parameter slots. The shell owns selected-effect state,
parameter defaults, clamping, and K1–K4 adjustment routing; the product owns
the actual DSP and decides when to apply the values.

The Foundation probe exposes the reference interaction: `FX` enters and cycles
the two FX pages, `HOME` exits them, and K1–K4 edit the four parameter slots.
Its two displayed slots are intentionally inert placeholders so the reusable
UI/control contract can be tested without claiming that Foundation contains an
effect. A product should register named effects and connect the returned values
to its own audio graph.

For bounded directional controls, `framework/led.h` provides
`fm_led_range_indicate()`. It is value-agnostic: a product may use it for
octave travel, waveform parts, register selection, or opt out and retain its
own LED policy.

## Optional MIDI CC routing

`framework/cc.h` provides `fm_midi_cc_route_value()` for products that want
absolute MIDI CC control. Declare `FmMidiCcRoute` entries that connect CC
numbers `0–119` to `FmControlDescriptor` IDs. The helper maps the incoming
`0–127` value to the control's inclusive range and returns the ID/value pair.
The input pump has already applied source and channel policy, while the
product remains responsible for applying the value to its voice, marking
settings dirty, and deciding whether it should be persisted. CC `120–127`
remain reserved for channel-mode and panic behavior.

## Short-page router

`framework/page.h` provides a fixed-size, descriptor-driven router for short
performance pages. Each descriptor declares an ID, family, entry button, exit
button, page kind, and the performance-button mask that remains active while
the page is visible. Repeated presses of the same entry button advance through
that family and wrap; another entry button jumps to its first page. The active
entry and exit buttons can be used directly by the product LED compositor.
The controller also exposes the active page's one-based family position and
family count, so a product can display a consistent `current/total` indicator
such as `2/3` without duplicating descriptor traversal logic. Single-page
families may omit the indicator.

New products should prefer `FmPageController` and its
`fm_page_controller_*()` helpers. The controller centralizes selecting a page
from a pressed entry button, consuming the declared exit button, exposing the
active performance-button mask, and adding entry/exit buttons to the bright LED
mask. The lower-level `FmPageRouter` API remains available for compatibility
and for products that need custom routing.

`framework/render.h` provides the standard callback-driven renderers for the
Credits, MIDI, FX, and stub-page contracts. A product supplies the small
platform bridge that maps shared text styles and rectangles to its fonts,
colors, and canvas primitives. The shared renderer fixes the layout and field
positions while models provide product-owned strings, effect descriptors, and
optional Credits decoration. This keeps a future synth's visual language
customizable without duplicating page geometry, page numbering, and exit/help
text.
The standard stub renderer uses the descriptor's entry-button name as its
title, so inert families appear as `EDIT`, `ENV`, `SAVE`, `REC`, or `SEQ`
instead of sharing a generic test-page title.

The Foundation probe demonstrates the contract with two GLO pages: MIDI
Management, MIDI Monitor, and MIDI Input. GLO cycles them, FX opens the FX
family, and HOME exits any short page. The MIDI Input page uses SELECT for the
reusable ALL/OFF/USB/TRS source policy; ALL preserves the Foundation default of
accepting both USB and TRS. OCT−/OCT+ are declared as active performance
controls on all MIDI pages and the FX page. A future product can grow a family
from one descriptor to five without changing the router. Long-press informational pages
such as Credits remain product-controlled modal pages and do not become part
of the short-page cycle accidentally.

## Credits and package identity

framework/credits.h defines the product-owned text contract for a Credits
page: product name, version/build label, package identity, author, platform,
license, footer, and exit button. The renderer remains product-owned so each
instrument can preserve its visual language. Foundation's workflow generates
the identity header from the development or release package version, giving
the page the identity that will actually be reported by the package.

## Build and review rules

1. Keep the foundation revision and recursive submodule pinned.
2. Make the product overlay explicit in the workflow.
3. Use machine-safe package IDs and executable names; human-readable display
   names belong in metadata or the UI.
4. Do not call private helpers from the upstream template unless they are
   copied deliberately and reviewed; the unity build can make private symbols
   look deceptively available.
5. Avoid unsupported target arithmetic, especially 64-bit division.
6. Add host tests before hardware testing for every control or state change.
7. Archive the exact package and SHA-256 before any flash.

## Licensing and attribution

The Foundation application files are MPL-2.0. Keep their SPDX headers and
make modified MPL-covered source available under the applicable terms.
Preserve the upstream `fm1-base` and `felucca-bsp` notices. Review
`THIRD_PARTY_NOTICES.md` before enabling optional Bluetooth, Wi-Fi, SD, font,
or Ableton Link features.

Do not imply endorsement by fm1-base contributors, Felucca contributors,
M-VAVE, JieLi, or any instrument manufacturer used as a sonic reference.

## Hardware boundary

A successful host build is not hardware authorization. The candidate must
have a package review, full-flash backup, M-Flasher preflight, and explicit
write authorization. The current validated unit has flash ID `0x856014` and
chip key `0x980F`; other flash variants require separate validation.
