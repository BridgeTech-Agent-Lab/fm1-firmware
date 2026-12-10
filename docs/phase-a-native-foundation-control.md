# Phase A: native fm1-base foundation control

This is the first experiment in the corrected firmware path.

The workflow checks out the pinned `fm1-base` repository recursively, which
includes its pinned `felucca-bsp` submodule. It then invokes fm1-base's own
build system to produce the complete template package.

The workflow deliberately does not:

- download or modify official V16 firmware;
- change the fm1-base application boundary;
- use `tools/v16_package.py`;
- transplant an application into a stock package;
- flash or connect to hardware.

## Expected evidence

The run must produce:

- one native `.fwsc` package emitted by fm1-base;
- the package manifest and SHA-256 hash;
- the native package identity and metadata;
- a focused host smoke WAV;
- confirmation that the stock V16 payload-transplant path was not used.

This is a repository and CI validation step only. A successful run does not
authorize hardware installation. Hardware review begins only after the
package, loader, flash ranges, chip-key behavior, and recovery plan have been
inspected.

## Next gate

If the native package builds and passes inspection, review the artifact before
authorizing one controlled hardware test. If it fails, do not add BoarO code;
fix the native foundation first.
