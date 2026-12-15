# FM-1 Firmware

This repository contains native custom-firmware projects for the M-VAVE FM-1:

- **BoarO** — a released retro low-register bass instrument.
- **FM-1 Native Instrument Foundation** — the reusable services and probe
  application used by future instruments.
- **NRDLR / The Nerdler** — a working native drone-synth prototype built on
  the Foundation.

The projects are built through the native [`fm1-base`](https://github.com/charlesvestal/fm1-base)
packaging path. They do not transplant an application into the stock V16
package.

## Current status

### BoarO 1.0.2 — released

BoarO is the current public release. It provides:

- Variable, Toro, Tuba, and Bass presets;
- two oscillators, B interval, mix, glide, envelopes, and a shared resonant
  low-pass filter;
- three raster-backed 240×240 Product UI screens with live waveform, envelope,
  and filter displays;
- USB, TRS, and Bluetooth MIDI input with selectable receiving channel;
- low-register external-MIDI protection, preset/settings persistence, LED
  feedback, and a long-press PLAY/STOP panic function;
- the Foot of Geddy Lee easter egg and an on-device credits page.

The release page is [`install.html`](install.html). It provides a browser-based
installer and a manual package download. The installer requires a secure browser
with Web MIDI support, such as Chrome or Edge, and performs an application-only
update. It does not write a bootloader or factory region.

BoarO has been hardware-tested on FM-1 units reporting flash ID `0x856014`.
The release package also declares support for the known `0xB36014` variant;
that variant remains a separate validation case rather than an assumption based
on the `0x856014` tests. The installer is deliberately simple for users, while
the engineering compatibility notes remain in
[`docs/boaro-install-compatibility-matrix.md`](docs/boaro-install-compatibility-matrix.md).

Release resources:

- [BoarO v1.0.2 release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/boaro-v1.0.2)
- [`products/boaro-fm1/`](products/boaro-fm1/)
- [`docs/boaro-manual.html`](docs/boaro-manual.html)
- [`downloads/boaro-usb.fwsc`](downloads/boaro-usb.fwsc)

BoarO is being prepared for submission to The Firmware Hub. The repository
now contains the Hub metadata in [`fmhub.json`](fmhub.json), but the published
v1.0.2 package still uses its original `FM-1_1200` identity. The next BoarO
release must be rebuilt with the reserved `FM-1_7265` namespace and must be
accompanied by the controlled stock-V15 and alternate-firmware hardware runs
listed in [`docs/firmware-hub-readiness.md`](docs/firmware-hub-readiness.md).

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
- a monophonic band-limited saw probe with FM-1 keybed and MIDI input.

The Foundation is a development baseline, not a public product release. The
historical [`foundation-probe-v1.0.1` release](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/releases/tag/foundation-probe-v1.0.1)
records an earlier validation point; the source in [`foundation/`](foundation/)
is newer than that tag.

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
- [`boaro-native-skeleton.yml`](.github/workflows/boaro-native-skeleton.yml)
- [`nrdlr-native-probe.yml`](.github/workflows/nrdlr-native-probe.yml)

Each workflow checks out the pinned `fm1-base` repository recursively, overlays
the project application, builds the native `.fwsc`, runs host tests, verifies
package identity and audio evidence, and creates a handoff candidate containing
`README.md`, `SHA256SUMS`, and the firmware package at its root.

With the repository's CI environment prepared, the target commands are:

```sh
.venv/bin/python tools/build.py foundation --no-ble
.venv/bin/python tools/build.py foundation --host

.venv/bin/python tools/build.py boaro --no-ble
.venv/bin/python tools/build.py boaro --host

.venv/bin/python tools/build.py nrdlr --no-ble
.venv/bin/python tools/build.py nrdlr --host
```

The host executable and native package are diagnostic build outputs. A
successful build is not authorization to flash hardware; review the generated
candidate and checksum first, then authorize a separate hardware preflight.

Older `attempt*`, `phase-a`, and exploratory workflows and documents remain in
the repository as historical evidence. They are not the current Foundation,
BoarO, or NRDLR build paths.

## Hardware and recovery safety

The normal installation path writes the application package only. It does not
replace the FM-1 bootloader or factory region. Before installing a development
candidate, inspect the exact package, verify its SHA-256, keep stable power
connected, close other MIDI applications, and retain a known recovery path.

The two known flash IDs, `0x856014` and `0xB36014`, must be treated as separate
hardware validation cases. A package manifest can declare both IDs, but success
on one unit does not by itself prove behavior on the other. See the detailed
compatibility and historical safety records in:

- [`docs/boaro-install-compatibility-matrix.md`](docs/boaro-install-compatibility-matrix.md)
- [`docs/boaro-hardware-flash-safety-gates.md`](docs/boaro-hardware-flash-safety-gates.md)
- [`docs/target-profile-fm1-4150354433333615.md`](docs/target-profile-fm1-4150354433333615.md)

## Repository guide

| Path | Purpose |
| --- | --- |
| [`foundation/`](foundation/) | Reusable native FM-1 Foundation probe |
| [`products/boaro-fm1/`](products/boaro-fm1/) | Released BoarO product layer |
| [`products/nrdlr-fm1/`](products/nrdlr-fm1/) | NRDLR drone-synth prototype |
| [`framework/`](framework/) | Shared control, display, encoder, gesture, LED, and MIDI services |
| [`docs/fm1-native-foundation.md`](docs/fm1-native-foundation.md) | Foundation scope and validation contract |
| [`docs/extending-foundation.md`](docs/extending-foundation.md) | Guidance for future instruments |
| [`docs/boaro-manual.html`](docs/boaro-manual.html) | BoarO user manual |
| [`docs/ui/`](docs/ui/) | Product visual references and source artwork |
| [`install.html`](install.html) | BoarO browser installer and release page |
| [`web/`](web/) | Browser installer and vendored FM-1 Web MIDI support |
| [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) | Redistribution and licensing checklist |

## Licensing

The Foundation is built on the pinned `fm1-base` project, which is licensed
file-by-file under MPL-2.0 and includes additional component notices. Review
the upstream [`LICENSING.md`](https://github.com/charlesvestal/fm1-base/blob/main/LICENSING.md)
and preserve the applicable notices when redistributing source or firmware.
The Foundation application files identify themselves as MPL-2.0. See
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for this project's
redistribution checklist and optional-component licensing notes.
