# FM-1 Firmware

This repository contains the native custom-firmware foundation and development
projects for the M-VAVE FM-1:

- **FM-1 Native Instrument Foundation** — the reusable services and probe
  application used by future instruments.
- **NRDLR / The Nerdler** — a working native drone-synth prototype built on
  the Foundation.

BoarO has graduated to its own repository:
[`BridgeTech-Agent-Lab/boaro`](https://github.com/BridgeTech-Agent-Lab/boaro).
Its releases, source, installer, documentation, and Firmware Hub metadata are
maintained there. This repository retains only the migration record and Git
history needed to understand the earlier development path.

The projects are built through the native [`fm1-base`](https://github.com/charlesvestal/fm1-base)
packaging path. They do not transplant an application into the stock V16
package.

## Current status

### BoarO — maintained in its dedicated repository

BoarO is a released retro low-register bass instrument. Its canonical source,
release assets, browser installer, user manual, and Firmware Hub listing now
live in the [dedicated BoarO repository](https://github.com/BridgeTech-Agent-Lab/boaro).
The migration is documented in
[`docs/migrations/boaro-dedicated-repository.md`](docs/migrations/boaro-dedicated-repository.md).

### Foundation — current development baseline

The Foundation is the reusable native layer for future FM-1 instruments. The
current baseline includes:

- native package generation from the pinned `fm1-base` revision;
- the seven-encoder control and acceleration services;
- gesture routing, soft-takeover support, MIDI channel and note-range policy,
  and MIDI panic handling;
- a `-4…+4` onboard-keybed transpose range while retaining full `0–127`
  external-MIDI acceptance;
- display redraw/signature infrastructure with a full 240×240 canvas;
- a 240×240 raster Foundation splash screen shown for three seconds at boot;
- composited button/key LED services;
- latest non-panic MIDI CC number/value diagnostics on the Foundation DEV screen;
- versioned persistence headers and deferred/coalesced save scheduling for
  products that opt into storage;
- a monophonic band-limited saw probe with FM-1 keybed and MIDI input.

The Foundation remains a reusable development baseline rather than a finished
public synthesizer. The current [`foundation-v1.0.2` validation release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/foundation-v1.0.2)
includes the live MIDI CC diagnostic and has been tested on FM-1 hardware with
USB MIDI note and CC input. The older
[`foundation-probe-v1.0.1` release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/foundation-probe-v1.0.1)
is retained as historical validation evidence.

### NRDLR — working prototype

NRDLR is a native drone synthesizer driven by a moving mathematical field. The
keybed is deliberately disconnected as a pitch source; its LEDs form a moving
visual wave synchronized with the drone. The prototype includes the graphical
240×240 display, raster splash screen, expressive controls, PLAY/STOP state LED,
panic handling, and bounded trigonometric voices.

NRDLR has passed native host and hardware-prototype testing, but it is not yet
a public release. Its source and control map are in
[`products/nrdlr-fm1/`](products/nrdlr-fm1/).

## Build and CI

The pinned upstream foundation revision is:

```text
4860f8cd8ae671a8f69cccf279fbc1c2dc475680
```

The current product workflows are:

- [`foundation-native-probe.yml`](.github/workflows/foundation-native-probe.yml)
- [`nrdlr-native-probe.yml`](.github/workflows/nrdlr-native-probe.yml)

Each workflow checks out the pinned `fm1-base` repository recursively, overlays
the project application, builds the native `.fwsc`, runs host tests, verifies
package identity and audio evidence, and creates a handoff candidate containing
`README.md`, `SHA256SUMS`, and the firmware package at its root.

With the repository's CI environment prepared, the target commands are:

```sh
.venv/bin/python tools/build.py foundation --no-ble
.venv/bin/python tools/build.py foundation --host

.venv/bin/python tools/build.py nrdlr --no-ble
.venv/bin/python tools/build.py nrdlr --host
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
| [`products/nrdlr-fm1/`](products/nrdlr-fm1/) | NRDLR drone-synth prototype |
| [`framework/`](framework/) | Shared control, display, encoder, gesture, LED, and MIDI services |
| [`docs/fm1-native-foundation.md`](docs/fm1-native-foundation.md) | Foundation scope and validation contract |
| [`docs/extending-foundation.md`](docs/extending-foundation.md) | Guidance for future instruments |
| [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) | Redistribution and licensing checklist |

## Licensing

The Foundation is built on the pinned `fm1-base` project, which is licensed
file-by-file under MPL-2.0 and includes additional component notices. Review
the upstream [`LICENSING.md`](https://github.com/charlesvestal/fm1-base/blob/main/LICENSING.md)
and preserve the applicable notices when redistributing source or firmware.
The Foundation application files identify themselves as MPL-2.0. See
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for this project's
redistribution checklist and optional-component licensing notes.
