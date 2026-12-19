# FM-1 Native Instrument Foundation

This repository contains the reusable native instrument foundation for the
M-VAVE FM-1. It provides shared control, display, encoder, gesture, LED, MIDI,
and persistence services, along with a small Foundation probe application used
to validate those services on host and FM-1 hardware.

![Foundation splash screen](foundation-splash.png)

The Foundation is built through the native
[`fm1-base`](https://github.com/charlesvestal/fm1-base) packaging path. It
produces a complete native `.fwsc` package and does not transplant an
application into the stock V16 package.

## Current Foundation baseline

The current Foundation includes:

- native package generation from the pinned `fm1-base` revision;
- the seven-encoder control and acceleration services;
- gesture routing, soft-takeover support, MIDI channel and note-range policy,
  and MIDI panic handling;
- normalized MIDI note events and a source-independent keybed/MIDI ownership
  tracker for duplicate notes, overlapping sources, release ordering, and
  product-selected gate or pitch policy;
- a callback-driven input pump that combines touch edge detection, retained
  key mappings, MIDI source policy, realtime/CC dispatch, and panic recovery;
- a `-4…+4` onboard-keybed transpose range while retaining full `0–127`
  external-MIDI acceptance;
- display redraw/signature infrastructure with a full 240×240 canvas;
- a 240×240 raster Foundation splash screen shown for three seconds at boot,
  with a centered generated `VERSION: DEV` or release-version label;
- a manifest-driven raster asset pipeline with deterministic generated headers
  and compressed-byte budgets;
- a reusable release preflight for package identity, manifest metadata,
  checksums, and exact candidate handoff structure;
- a declared resource-budget gate for flash, RAM, pool, RAM-text, and the
  static audio-callback timing/safety contract;
- composited button/key LED services;
- latest non-panic MIDI CC number/value diagnostics on the Foundation DEV screen;
- a reusable, audio-neutral FX management shell with registered effect slots,
  FX entry/page cycling, HOME exit, SELECT effect bypass, and K1–K4 parameter
  routing;
- a descriptor-based short-page router: GLO cycles the three Foundation MIDI
  pages, FX opens its page, the active entry button remains lit, HOME exits,
  and declared octave/ARP performance controls remain available on short
  pages, with range-based directional LED availability levels;
- a higher-level page controller that centralizes short-page routing, declared
  exit handling, performance-button availability, and active-page LED
  composition, plus reusable family position/count metadata for `current/total`
  page indicators;
- callback-driven standard renderers for Credits, MIDI, FX, and inert stub
  pages, with product-owned typography/color bridges, optional decoration, and
  consistent multi-page family indicators. Stub pages use their declared
  family name as the title rather than a generic placeholder;
- inert two-page stub families for EDIT, ENV, LFO, SAVE, REC, and SEQ so new
  products can exercise the complete short-page routing contract;
- a reusable MIDI input-source policy with ALL, OFF, USB, and TRS/MIDI modes;
  Bluetooth remains intentionally deferred to a future Foundation generation;
- an optional absolute MIDI CC-to-control router. Products declare their CC
  map and retain ownership of applying values, dirty-state tracking, and
  persistence;
- a fixed-point LFO service with up to 16 product-selected slots, five
  waveforms, free-running rate, depth, offset, polarity, reset, retrigger,
  and note-triggered delay support;
- an optional normalized LFO control layer mapping product-owned 7-bit values
  to rate, depth, offset, delay, waveform, enable, polarity, and retrigger;
- a two-slot LFO reference integration: LFO 1 modulates oscillator pitch and
  LFO 2 modulates oscillator amplitude. Each page uses K1 for rate, K2 for
  depth, K3 for waveform, K4 for delay, and SELECT for enable/disable. Both
  slots default OFF and note-triggered delay ranges from 0 to 2000 ms;
- a reusable Credits content descriptor showing the generated development or
  release package identity alongside Foundation attribution;
- a clocked arpeggiator with adjustable 40–240 BPM internal timing, MIDI clock
  support, straight/triplet divisions, four playback types, and ARP-button
  activation, implemented through the reusable `framework/arp.h` service;
- versioned persistence headers and deferred/coalesced save scheduling for
  products that opt into storage, plus a product-owned schema/migration
  boundary for evolving explicit payload formats;
- a monophonic band-limited saw probe with FM-1 keybed and MIDI input.

The Foundation remains a reusable development baseline rather than a finished
public synthesizer. The current
[`foundation-v1.0.4` validation release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/foundation-v1.0.4)
includes the live MIDI CC diagnostic and has been tested on FM-1 hardware with
USB MIDI note and CC input. The older
[`foundation-probe-v1.0.1` release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/foundation-probe-v1.0.1)
is retained as historical validation evidence.

## Build and CI

The pinned upstream foundation revision is:

```text
4860f8cd8ae671a8f69cccf279fbc1c2dc475680
```

The current workflow is:

- [`foundation-native-probe.yml`](.github/workflows/foundation-native-probe.yml)
- [`foundation-web-candidate.yml`](.github/workflows/foundation-web-candidate.yml)

The Foundation workflow checks out the pinned `fm1-base` repository recursively,
overlays the Foundation application, builds the native `.fwsc`, runs host tests,
verifies package identity and audio evidence, and creates a handoff candidate
containing `README.md`, `SHA256SUMS`, and the firmware package at its root.

The web workflow can be run manually against a published Foundation release.
It verifies the release package and checksum, renders the version and package
identity into the browser installer, and produces a deployable website
candidate for end-to-end validation.

With the repository's CI environment prepared, the target commands are:

```sh
.venv/bin/python tools/build.py foundation --no-ble
.venv/bin/python tools/build.py foundation --host
```

The host executable and native package are diagnostic build outputs. A
successful build is not authorization to flash hardware; review the generated
candidate and checksum first, then authorize a separate hardware preflight.

Older `attempt*`, `phase-a`, and exploratory Foundation workflows and documents
remain in the repository as historical evidence. They are not current product
build paths.

## Hardware and recovery safety

The normal installation path writes the application package only. It does not
replace the FM-1 bootloader or factory region. Before installing a development
candidate, inspect the exact package, verify its SHA-256, keep stable power
connected, close other MIDI applications, and retain a known recovery path.

The two known flash IDs, `0x856014` and `0xB36014`, must be treated as separate
hardware validation cases. A package manifest can declare both IDs, but success
on one unit does not by itself prove behavior on the other. Product-specific
compatibility and recovery records belong with the product repository.

## Repository guide

| Path | Purpose |
| --- | --- |
| [`foundation/`](foundation/) | Reusable native FM-1 Foundation probe |
| [`framework/`](framework/) | Shared control, display, encoder, page router, Credits, arpeggiator, FX-shell, LFO, gesture, input, LED, MIDI, and note-ownership services |
| [`docs/fm1-native-foundation.md`](docs/fm1-native-foundation.md) | Foundation scope and validation contract |
| [`docs/extending-foundation.md`](docs/extending-foundation.md) | Guidance for future instruments |
| [`docs/foundation-todo.md`](docs/foundation-todo.md) | Reusable-work backlog from Foundation and product integrations |
| [`docs/foundation-compatibility.md`](docs/foundation-compatibility.md) | Compatibility contract and validation boundary |
| [`docs/foundation-compatibility.json`](docs/foundation-compatibility.json) | Machine-readable compatibility matrix |
| [`docs/foundation-lfo-contract.md`](docs/foundation-lfo-contract.md) | Reusable LFO behavior and product integration contract |
| [`docs/midi-cc-policy.md`](docs/midi-cc-policy.md) | MIDI CC allocation and product mapping policy |
| [`templates/native-product/`](templates/native-product/) | Copyable product app and CI starter |
| [`tools/create_native_product.py`](tools/create_native_product.py) | Generate a configured starter repository |
| [`docs/migrations/`](docs/migrations/) | Historical product repository migrations |
| [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) | Redistribution and licensing checklist |

## Related projects and migration history

BoarO is a released retro low-register bass instrument maintained in its
[dedicated repository](https://github.com/BridgeTech-Agent-Lab/boaro), which
contains its canonical source, release assets, browser installer, user manual,
and Firmware Hub metadata. Its migration record is in
[`docs/migrations/boaro-dedicated-repository.md`](docs/migrations/boaro-dedicated-repository.md).

NRDLR / The Nerdler is a native drone-synth prototype maintained in its
[dedicated repository](https://github.com/BridgeTech-Agent-Lab/nrdlr). Its
source, workflow, assets, and release history are no longer duplicated here.
Its migration is recorded in
[`docs/migrations/nrdlr-dedicated-repository.md`](docs/migrations/nrdlr-dedicated-repository.md).

## Licensing

The Foundation is built on the pinned `fm1-base` project, which is licensed
file-by-file under MPL-2.0 and includes additional component notices. Review
the upstream [`LICENSING.md`](https://github.com/charlesvestal/fm1-base/blob/main/LICENSING.md)
and preserve the applicable notices when redistributing source or firmware.
The Foundation application files identify themselves as MPL-2.0. See
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for this project's
redistribution checklist and optional-component licensing notes.
