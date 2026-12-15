# Official FM-1 016 package review

This records the offline review of the official M-VAVE package used for the
FM-1 016 stock baseline. The package was downloaded from M-VAVE's official
Downloads page on 6 December 2026 and was not installed.

## Source and digest

| Field | Value |
| --- | --- |
| Source page | <https://www.m-vave.com/download> |
| Direct package URL | <https://yms-file-store.oss-cn-hongkong.aliyuncs.com/software/firmware/FM-1.fwsc> |
| Advertised release | FM-1 V16, dated 2026-10-21 |
| Local temporary path | `/private/tmp/FM-1-stock-v16.fwsc` |
| Package size | 718,196 bytes |
| SHA-256 | `d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5` |
| Package identity | `FM-1_016` |

The temporary file should be copied into controlled backup storage if it is to
be retained beyond this session. It must not be committed to this source
repository.

## Decoded package structure

The outer package decodes to a valid UFW container with eight entries and a
valid container header checksum. The relevant entries are:

| Entry | Size | Meaning |
| --- | ---: | --- |
| `flash.bin` | 692,224 bytes | Physical image from offset `0x000000` through `0x0A8FFF` |
| `info.log` | 0 bytes | Package metadata entry |
| `isd_config.ini` | 4,622 bytes | Separate package metadata/configuration |
| `ota.bin` | 19,969 bytes | M-VAVE update loader |
| `script.ver` | 27 bytes | Package metadata |
| `farg.cfg` | 5 bytes | Package metadata |
| `blimit.bin` | 144 bytes | Package metadata |
| `tail.bin` | 64 bytes | Package metadata |

The decoded `flash.bin` contains a boot image entry, `uboot.boot`, at physical
offset `0xA0`, plus `isd_config.ini` and the application directory. Its app
directory contains `app.bin`, `cfg_tool.bin`, the DX7 data region, and stock
reserved regions. This confirms that the official package is a complete stock
package, not an application-only package.

## Comparison with this unit

The `flash.bin` application interval `[0x004000, 0x0A9000)` has SHA-256:

`c47d8895963c070f9334efd6a617d7aae5daf8480ffcf3438ffb634c03de8ef7`

The identical interval in the verified post-recovery full-flash backup
`FM-1_backups/2026-12-05-stock-after-recovery/fm1-20261205-174030.bin` has the
same SHA-256. A byte comparison found zero differences across all 675,840
bytes in that interval.

The package and backup differ in the preceding boot/header area. Therefore,
the stock package confirms the application layout for this unit, but it does
not by itself prove that a custom package may replace or preserve the stock
bootloader safely.

## Decision

This is strong evidence for the target's stock application interval and gives
us a trusted FM-1 016 comparison package. It does not authorize flashing the
BoarO package. The next packaging task is to determine whether the stock
loader accepts a custom application while preserving the boot/header area, or
whether a separate bootloader-preserving package profile is required.
