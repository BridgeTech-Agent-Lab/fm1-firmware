# Foundation TODO

This is the reusable-work backlog for future FM-1 instruments. These items
are intentionally separate from product-specific sound design and UI.

## Bootstrap contract

- [x] Provide a documented product starter template, or a checked helper, that
  enables `APP_TOUCH` in `app.h`, calls `touch_on(1)` during UI initialization,
  calls `touch_poll()` once per foreground frame, and exposes `touch_keys()`.
  A product that includes `touch.h` without the `APP_TOUCH` declaration can
  compile successfully and still fail at the native link stage.
- [x] Add a bootstrap CI check that fails early with a clear message when a
  product uses touch input without enabling the touch service.
- [x] Provide a small product workflow skeleton covering source overlay,
  generated assets, pinned Foundation revision, package identity, host smoke,
  checksums, and candidate handoff artifacts. `tools/create_native_product.py`
  generates it from `templates/native-product/`.
- [x] Add a machine-readable compatibility checklist for the pinned
  `fm1-base` revision, including required app feature defines, lifecycle hooks,
  display assumptions, and known flash variants.
- [x] Generate a shared product version header from the same tag used for
  package identity, exposing `PRODUCT_VERSION_LABEL` as `VERSION: DEV` on
  development builds and the release version on tagged builds.
- [x] Overlay and integrate runtime framework sources, including
  `framework/instrument.c`, instead of copying only framework headers.
- [x] Include project `LICENSE` and `THIRD_PARTY_NOTICES.md` files in the
  generated starter, with the pinned Foundation revision and optional-feature
  licensing guidance.
- [x] Add an early target-arithmetic check for unsupported wide division,
  remainder, and compiler-extension operations that can otherwise fail late
  at the pi32v2 link stage.

## Reusable performance input

- [x] Add a reusable callback-driven input pump that combines touch edge
  detection, MIDI decoding and source filtering, note ownership, release
  ordering, realtime/CC dispatch, and panic recovery. Products provide only a
  key-to-note mapper and musical note callback; the helper retains pressed
  touch notes so octave changes cannot redirect their later release.
- [x] Extract a product-neutral note-event service for physical keys and MIDI:
  selected-channel filtering, note-on, note-off, velocity-zero note-on,
  duplicate-note counting, full `0–127` policy, and panic clearing.
- [x] Add a reusable gate-source tracker that can combine physical keys and
  MIDI notes without coupling note numbers to pitch generation. Products
  should be able to choose held-key gating, mute gating, or pitch mapping.
- [x] Document the transport/gate contract, including what happens when a
  source is already held while PLAY starts or stops.
- [x] Add shared host fixtures for overlapping sources, repeated notes,
  release ordering, channel changes, and panic recovery.

## Reusable page and control contracts

- [x] Add a higher-level page controller over the descriptor router. It
  centralizes short-page entry selection, declared exit handling, performance
  controls, and entry/exit LED composition while preserving the low-level
  router for compatibility.
- [x] Provide a modal-page input helper with explicit entry and exit controls,
  LED indication, and a product-declared list of performance controls that
  remain active on short-press pages. `framework/page.h` provides the fixed
  descriptor/router contract; long-press modal pages remain product-isolated.
- [x] Make the OCT−/OCT+ behavior a declared product policy so short-press
  MIDI/FX pages can preserve it while long-press informational pages can
  remain intentionally limited. The page descriptor carries the policy as a
  performance-button mask.
- [x] Provide a standard Credits-page helper showing product name, version,
  generated package identity, Foundation attribution, and the universal HOME
  exit convention. framework/credits.h supplies the product-owned content
  descriptor.
- [x] Provide a standard MIDI-management page model for channel selection,
  clock/tempo controls, CC monitoring, source selection (ALL/OFF/USB/TRS),
  and future CC-to-parameter routing. Bluetooth remains reserved for a future
  Foundation generation rather than being presented as an unavailable option.
- [x] Provide an optional absolute MIDI CC-to-parameter router. Products
  declare CC-to-control routes; the helper scales inclusive `0–127` values,
  leaves application/dirty-state policy product-owned, and reserves
  channel-mode CCs for panic and transport behavior.
- [x] Provide callback-driven standard renderers for Credits, MIDI, FX, and
  inert stub pages. Products supply typography, color, and optional decoration;
  the shared renderer owns the layout contract and field placement.
- [x] Provide a reusable persistence schema/migration helper. Products own
  explicit payload bytes and migration callbacks; `framework/persistence.h`
  validates the envelope, accepts current records, and migrates supported older
  versions before the existing deferred-write service saves them.
- [x] Add a target resource and callback budget gate. `sizes.json` is checked
  against product-owned flash/RAM/pool/RAM-text budgets, unsafe callback
  operations and unbounded loop growth are rejected statically, and the
  remaining hardware timing measurement is explicitly identified as a bench
  task.

## Reusable modulation

- [x] Add a fixed-point LFO bank with up to 16 product-selected slots, sine,
  triangle, rising/falling saw, and square waveforms, free-running rate,
  depth, offset, polarity, reset, retrigger, and deterministic host tests.
- [x] Add an optional normalized LFO control state that maps product-owned
  7-bit controls to rate, depth, offset, waveform, polarity, enable, and
  retrigger settings without imposing a UI, MIDI, or persistence policy.
- [ ] Add product-owned modulation routes so LFOs can target synth and FX
  parameters without overwriting stored/manual values. Products must define
  range mapping, smoothing, and MIDI CC policy.
- [ ] Add random/sample-and-hold LFO waveforms after a product demonstrates a
  useful musical requirement.

## Assets, identity, and release readiness

- [x] Standardize the raster asset pipeline: source images live under
  `docs/ui/<product>/`, `docs/ui/raster-assets.json` declares each asset, and
  `tools/generate_raster_assets.py` produces checked-in headers with a
  deterministic `--check` mode and per-asset compressed-byte budget. The
  generated product starter now includes the generator, wrapper, and asset
  workflow trigger.
- [x] Generate a reusable identity display path so development and release
  package identities can be shown on-device without product-specific string
  handling. The Foundation workflow generates identity.h from the package
  version and the Credits descriptor consumes it.
- [x] Add a reusable release preflight that verifies identity prefix,
  version-derived package identity, manifest license, source URL, artifact root
  structure, and SHA-256 handoff files. `tools/release_preflight.py` is used by
  the Foundation workflow and copied into generated product starters.
- [x] Keep a Foundation compatibility matrix for `fm1-base` revisions,
  feature defines, flash IDs, and hardware validation status.
- [x] Provide a reusable web-installer and release workflow in the starter.
  Generated products receive a versioned installer template, pinned Web MIDI
  modules, release-package/hash validation, a tagged-release website archive,
  and a deployable candidate artifact plus `tools/deploy-web-assets.sh`.

## Lessons from NRDLR

NRDLR demonstrated that these concerns are reusable Foundation boundaries, not
drone-specific features: touch-service activation, source-independent gate
tracking, short-page performance controls, Credits identity display, generated
raster assets, and release-oriented CI checks. The next product should be able
to opt into each through a documented helper or template rather than copying
and rediscovering the integration rules.
