# Attempt 4: V16 package adapter

`tools/v16_package.py` creates a V16-shaped package from two inputs:

1. the official M-VAVE V16 `.fwsc` as the package template; and
2. a package containing a source `app.bin`.

The adapter replaces only the decoded source `app.bin` payload inside the
official V16 `flash.bin`, pads it to the V16 app entry size, updates the nested
directory checksums and outer UFW checksum, retains the official V16 loader,
flash header, and non-application regions, and carries the source application
identity into the package wrapper.

It performs no device I/O.

## Candidate safety gates

The CI candidate check is intentionally stricter than the structural package
test. It rejects:

- the SHA-256 of the previously flashed image that failed to boot;
- an application payload whose SHA-256 matches the previously flashed image;
- an unexpected package identity;
- generic `template`/`fm1-base` manifest identity instead of BoarO; or
- a manifest whose source and site do not point to this repository.

A package that passes these checks is still only an offline candidate. It does
not authorize flashing or prove that the application boots on hardware.

The workflow normalizes every generated firmware manifest to the BoarO identity
before uploading evidence, then verifies every manifest present in the build.
It also records a
source-to-binary diagnostic. It requires the
target disassembly to contain BoarO symbols and markers, including
`note_event`, `semitone_increment`, and `BOARO-OSC`, and records the source and
disassembly hashes. This distinguishes “the BoarO source was not compiled”
from “the compiled BoarO image itself does not boot.”

The smallest oscillator's render path uses bounded 32-bit fixed-point
arithmetic. The diagnostic rejects floating-point and 64-bit arithmetic helper
calls in the target disassembly as a static timing guard. This is not a
replacement for measuring the audio callback on hardware; it removes the
known expensive operations before that measurement.

## Offline tests

`tools/test_v16_package.py` passed against the saved official V16 package and
the successful Attempt 3 BoarO package. The tests verify:

- official package identity, size, and SHA-256;
- extraction of both stock and BoarO `app.bin` payloads;
- byte-identical stock-package round-trip;
- source application identity and package size retention;
- updated app payload and checksums;
- unchanged V16 flash header;
- unchanged official update-loader entry.

The generated local candidate was:

| Field | Value |
| --- | --- |
| Size | 718,196 bytes |
| Identity | source package identity |
| SHA-256 | `712cc5f111c81da9da9e00de94ec2f7f6290b1d14551791cc67f185438b5a559` |

The candidate is an offline packaging proof only. It was not flashed and is
not yet a release candidate. The next build must generate the BoarO target
application specifically for the V16 slot and run this adapter in CI before
any hardware decision.

## Attempt 4 artifact result

The fifth Attempt 4 run completed successfully. It compiled the oscillator
with `FM1B_APP_END=0xA9000`, passed the host smoke test, adapted the target
application into the official V16 package, and passed the protected-region
checks. A subsequent artifact review found that the wrapper identity was
`FM-1_016` while the BoarO application identity was `FM-1_1100`; that
candidate is retained as historical evidence but is superseded for hardware.

| Field | Value |
| --- | --- |
| Artifact | `attempt4-v16-boaro-package-evidence-5` |
| Candidate | `boaro-v16.fwsc` |
| Size | 718,196 bytes |
| Identity | `FM-1_016` (superseded) |
| SHA-256 | `c4083ab983cd6b5d8f96e669fb0a59f598df5bf93424db2cb8790d29eceb8d49` |
| Target app image | 70,000 bytes |
| V16 application slot | 671,676 bytes |
| Target RAM | 25,044 bytes |
| Target pool | 69,716 bytes |

The superseded candidate retained the official V16 update loader and flash
header, and its decoded bytes outside the V16 application interval
`[0x4000, 0xA9000)` matched the official V16 package. The adapter now carries
the source application's identity into the wrapper; the next CI run must
verify the corrected `FM-1_1100` identity. No candidate from run 5 is
authorized for flashing.

## Attempt 4 artifact 6 result

Artifact 6 passed the corrected identity and packaging review:

| Field | Value |
| --- | --- |
| Artifact | `attempt4-v16-boaro-package-evidence-6` |
| Candidate | `boaro-v16.fwsc` |
| Size | 718,196 bytes |
| Identity | `FM-1_1100` |
| SHA-256 | `7610a6d4312924dacb8dfe63c939f3276600aae485360842126eb0e014761f1b` |

The target binary contains the same `FM-1_1100` identity. The official V16
loader entry, V16 flash header, and all decoded bytes outside
`[0x4000, 0xA9000)` remain unchanged. This is the current offline candidate;
hardware flashing still requires an explicit bench decision.
