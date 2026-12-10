# BoarO Hardware-Flash Safety Gates

Status: Required before any future BoarO firmware is written to an FM-1

## Purpose

This document defines the minimum evidence and approval gates for installing a BoarO firmware image on real FM-1 hardware. It incorporates the lessons from the first failed BoarO installation, including the failure to distinguish a stock firmware package version from a community build/package identity.

The goal is not to make hardware flashing risk-free. The goal is to ensure that target compatibility, package boundaries, recovery, and operator approval are explicit before a write begins.

## Non-negotiable target requirement

The first target is the tested older FM-1:

| Property | Required value |
|---|---|
| FM-1 identity | `4150354433333615` for the current bench unit |
| Flash ID | `0x856014` |
| Chip key | `0x980F` |
| Stock reference package | `FM-1_016` / V16 |
| Application start | `0x04000` |

Every layer must agree with the target:

- source foundation and device/runtime layer;
- compiler, linker, and memory map;
- generated application metadata;
- embedded identity/version strings;
- package identity and manifest;
- installer validation and hardware preflight.

`FM-1_016` is the verified stock firmware/package version, not a compiler or board-runtime identifier. The pinned community foundation uses package identities such as `FM-1_1100` for development builds; that identity is not, by itself, evidence of a different board. The hard stop is an unexplained disagreement between the application’s foundation, package metadata, hardware support, memory map, and installer—not the mere presence of a development identity.

The following are still automatic stops when they appear unexpectedly or disagree with the approved build manifest:

- `template` or generic `fm1-base` metadata in a public BoarO package;
- an application identity different from the package identity;
- a runtime or device layer different from the pinned foundation;
- a flash-support policy that does not explicitly support `0x856014`;
- an unreviewed linker, app-slot, or protected-region configuration.

## Gate 1: foundation and target proof

Before building BoarO, the project must prove that it is modifying the pinned FM-1 target foundation rather than using a generic host framework or merely wrapping an incompatible application in a V16 package. The current candidate foundation is `charlesvestal/fm1-base` at `4860f8cd8ae671a8f69cccf279fbc1c2dc475680`, with its pinned `felucca-bsp` submodule and target toolchain. Its target hardware policy must accept the current unit’s `0x856014` Puya P25Q80 flash.

Required evidence:

- the exact source revision and target configuration are recorded;
- the official or otherwise verified `FM-1_016` device layer, runtime, linker, and packager are identified;
- the pinned toolchain builds the unchanged foundation;
- the build emits the expected application/package identity and memory layout;
- the target hardware policy explicitly accepts `0x856014`;
- the stock V16 application interval and protected regions are recorded as reference boundaries;
- the application entry point and hardware initialization path are documented.

If the foundation cannot produce a clean, target-specific build, stop. Do not compensate with package metadata edits.

## Gate 2: minimal application scope

The first BoarO application must change the smallest possible part of the known-good target:

- one monophonic oscillator or similarly small sound-source change;
- integer or otherwise target-supported arithmetic where practical;
- existing FM-1 display, controls, audio output, storage, and device initialization retained;
- no custom bootloader;
- no simultaneous redesign of the runtime, linker, package format, or recovery mechanism.

The first hardware image is a compatibility probe, not the complete BoarO product.

## Gate 3: host and target build evidence

The build must pass both host and target checks. Host success alone is insufficient.

Required checks include:

- host compilation and deterministic functional tests;
- target compilation with the pinned compiler;
- linker success with the approved FM-1 target memory map;
- application size within the verified app slot;
- RAM, flash, and real-time budget reported;
- no unresolved runtime or math-library symbols;
- target and host test inputs authored by the team;
- generated artifacts reproducible from a clean environment.

The build must fail if target identity checks fail. Identity warnings must not be downgraded to informational output.

## Gate 4: package and boundary verification

Before any hardware connection, an independent verification step must inspect the candidate package.

It must verify:

- package CRCs and integrity checks;
- package identity is the approved BoarO development or release identity and matches the application identity;
- the stock `FM-1_016` package is used as the structural/reference comparison where a V16-shaped package is required;
- application begins at `0x04000`;
- application ends within the verified V16 application boundary;
- the bootloader area is unchanged from the approved stock foundation;
- the factory/key area is unchanged;
- no unexpected sectors are erased or written;
- the package chip key is `0x980F`;
- the candidate app and package identities agree;
- the candidate does not contain `template` or generic foundation markers in place of BoarO metadata;
- the exact artifact SHA-256 is recorded.

For the current stock package, the verified reference is:

```text
FM-1.fwsc
SHA-256: d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5
```

The BoarO candidate must be compared against this reference, not judged only by whether an installer accepts it.

## Gate 5: recovery readiness

No hardware write is authorized unless recovery has already been demonstrated or is immediately available.

Required recovery materials:

- a verified full-flash backup stored independently from the SD card;
- the verified official `FM-1_016` package;
- a known-good data-capable USB-C cable;
- M-Flasher or an equivalent working installer;
- Cardputer recovery/flasher available and charged;
- the target flash ID and chip key recorded;
- a written recovery sequence with the FM-1 power-switch orientation documented.

The current verified stock backup is:

```text
fm1-20261205-174030.bin
SHA-256: a5dfa2673924b3ebbbb47b3470bafb85cc53b883e2cf6838649401f7ce28b1a8
Size: 1,048,576 bytes
```

Any backup produced during a failed operation is evidence until its size, readback, and hash are independently verified. It must not silently replace the known-good restore image.

## Gate 6: installer preflight

Immediately before writing, the operator must inspect the installer’s final review screen.

The screen must explicitly show:

- the intended FM-1 target;
- the intended `FM-1_016` firmware identity;
- the correct flash ID or chip family;
- the exact write and erase ranges;
- bootloader preservation unless a separate bootloader change has been approved;
- automatic backup enabled;
- readback verification enabled.

Cancel if the screen shows a different target, an unexpected bootloader write, an unexpected range, or an unrecognized package.

## Gate 7: explicit hardware authorization

Build, packaging, and review do not constitute permission to flash hardware.

The final authorization must be separate and explicit after the artifact hash, target identity, installer review screen, and recovery path have been presented. A general statement such as “continue the project” is not sufficient authorization for a destructive hardware write.

The operator must be told exactly:

- what will be written;
- which sectors will change;
- whether the bootloader will change;
- what recovery will do if the application does not boot;
- what evidence must be captured afterward.

## Gate 8: controlled first hardware test

For the first BoarO image:

1. Use the verified pinned FM-1 target foundation and compare its layout against the official `FM-1_016` stock package.
2. Keep the existing m-bootloader and factory areas untouched.
3. Connect only the required hardware and close competing MIDI applications.
4. Start with the smallest playable application.
5. Keep the FM-1 powered and connected until the installer reports write and verification complete.
6. Capture the installer log, final flash map, artifact hash, and FM-1 behavior.
7. Test boot, display, keys, audio, USB enumeration, and basic controls before changing anything else.

If the unit does not boot, stop. Do not attempt a second custom image. Recover to the verified official stock firmware first, then analyze the evidence.

## Automatic stop conditions

Stop immediately if any of the following occurs:

- target foundation, hardware support, package identity, and application identity do not match the approved manifest;
- source, runtime, package, or manifest identities disagree;
- `template` or generic `fm1-base` appears unexpectedly in place of BoarO metadata;
- the build depends on an unverified linker or runtime;
- the package parser reports an unsupported or ambiguous format;
- the package exceeds the approved application slot;
- the installer proposes changing bootloader or factory sectors without approval;
- the write range is not independently explained;
- the recovery backup is missing or unverifiable;
- the installer cannot provide readback verification;
- the final screen differs from the reviewed plan;
- the operator is uncertain about any prompt.

## Design principle

Keep the proven recovery wheel. BoarO should be an application built on a pinned FM-1 target foundation, structurally checked against stock `FM-1_016`, and installed above a known recovery layer—not a simultaneous reinvention of the bootloader, runtime, package format, and synthesizer engine.

