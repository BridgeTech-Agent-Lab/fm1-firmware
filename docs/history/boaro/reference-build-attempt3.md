# BoarO Attempt 3 reference build

This record preserves the successful Attempt 3 target build as a technical
reference. It is not a release recommendation and it is not approved for
installation on hardware.

## Artifact

The retained CI artifact is `attempt3-smallest-boaro-oscillator-evidence-11`.
Its package is:

| Field | Value |
| --- | --- |
| File | `template-usb.fwsc` |
| Size | 616,816 bytes |
| SHA-256 | `410008c27712b2981ff88fa6bf9c2183e6155332ba5a43887c0171ad960a9d52` |
| Package identity | `FM-1_1100` |
| Foundation | `charlesvestal/fm1-base` at `4860f8cd8ae671a8f69cccf279fbc1c2dc475680` |
| Repository revision | `963d234` (`Set BoarO FM-1 device identity prefix`) |

The artifact also contains `firmware.json`, `firmware-usb.json`, and
`sizes.json`. The target size evidence reports 70,012 bytes of flash, 25,044
bytes of RAM, 69,716 bytes of pool, 3,408 bytes of RAM text, and a 581,564-byte
application slot.

## What it proves

- The pinned `fm1-base` target build can compile, link, package, and emit a
  nonempty `.fwsc` after the smallest BoarO oscillator is overlaid.
- The application source can avoid unavailable target `math.h`, string, and
  floating-point helper dependencies by using the integer-only probe voice.
- The package container and its checksums can be decoded and verified offline.

## What it does not prove

- It has not been flashed or tested on an FM-1.
- It does not establish compatibility with the owner's older `0x856014`
  unit, its stock M-VAVE bootloader, or any other FM-1 cohort.
- It is not yet a verified bootloader-preserving package for the older unit.
- The generated manifest still carries the foundation's `template`/`fm1-base`
  identity fields, so it is not ready for public distribution.

## Packaging caution

Offline inspection identified two package entries: `flash.bin` (602,112
bytes, covering the physical image through `0x093000`) and `ota.bin` (13,660
bytes). The decoded `flash.bin` contains `uboot.boot`, `isd_config.ini`,
`app.bin`, `cfg_tool.bin`, and configuration directory entries. This is a
normal `fm1-base` package structure, but its effective write and erase behavior
has not been proven for the stock bootloader on the older `0x856014` unit.

Keep this artifact for comparison and possible later validation on compatible
FM-1 variants. Do not flash it as part of the older-unit bring-up.
