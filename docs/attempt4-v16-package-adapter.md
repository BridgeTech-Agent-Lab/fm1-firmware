# Attempt 4: V16 package adapter

`tools/v16_package.py` creates a V16-shaped package from two inputs:

1. the official M-VAVE V16 `.fwsc` as the package template; and
2. a package containing a source `app.bin`.

The adapter replaces only the decoded source `app.bin` payload inside the
official V16 `flash.bin`, pads it to the V16 app entry size, updates the nested
directory checksums and outer UFW checksum, and retains the official V16
loader, flash header, and non-application regions.

It performs no device I/O.

## Offline tests

`tools/test_v16_package.py` passed against the saved official V16 package and
the successful Attempt 3 BoarO package. The tests verify:

- official package identity, size, and SHA-256;
- extraction of both stock and BoarO `app.bin` payloads;
- byte-identical stock-package round-trip;
- V16 identity and package size retention;
- updated app payload and checksums;
- unchanged V16 flash header;
- unchanged official update-loader entry.

The generated local candidate was:

| Field | Value |
| --- | --- |
| Size | 718,196 bytes |
| Identity | `FM-1_016` |
| SHA-256 | `712cc5f111c81da9da9e00de94ec2f7f6290b1d14551791cc67f185438b5a559` |

The candidate is an offline packaging proof only. It was not flashed and is
not yet a release candidate. The next build must generate the BoarO target
application specifically for the V16 slot and run this adapter in CI before
any hardware decision.
