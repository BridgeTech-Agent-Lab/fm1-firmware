# Foundation Probe v1.0.1 validation record

This records the Foundation Probe v1.0.1 baseline used before product-specific
instrument development.

## Build identity

| Field | Value |
| --- | --- |
| Release tag | `foundation-probe-v1.0.1` |
| Package | `foundation-usb.fwsc` |
| Package SHA-256 | `ec1f58a9dd81deb1c0d884f4c8fe1c6e9f48cbeccdd17abaf172da9cbb466d76` |
| Package size | 616,816 bytes |
| `fm1-base` revision | `4860f8cd8ae671a8f69cccf279fbc1c2dc475680` |
| Manifest | `foundation` / `FM1 Foundation` |
| Build mode | Native `fm1-base`, USB-only, no stock V16 payload transplant |
| Build evidence | `foundation-native-probe-evidence-10` |

## Target hardware

| Field | Value |
| --- | --- |
| Tested unit | Identified FM-1 unit |
| Flash ID | `0x856014` |
| Chip key | `0x980F` |
| Bootloader handling | No bootloader write authorized or performed |
| Package identity shown by installer | `FM-1_1200` |

## Observed behavior

The Foundation Probe v1.0.1 was installed using M-Flasher after preflight and
verified readback. The unit booted and displayed `FOUNDATION`. The following
behavior was observed on the tested unit:

- Audio output worked.
- The 27-key range responded.
- `OCT-` and `OCT+` selected offsets from −2 through +2.
- The encoder labels and values appeared on the display.
- The band-limited probe oscillator sounded substantially cleaner in the upper
  register than the earlier naïve saw.

Earlier Foundation-line hardware testing also verified MASTER response and
TRS MIDI input. USB MIDI remains a separate test item.

## Boundaries

This record does not establish compatibility with every FM-1. In particular,
the newer `0xB36014` flash variant requires independent validation. It also
does not establish final BoarO sound fidelity, final control usability, or
production-release readiness.
