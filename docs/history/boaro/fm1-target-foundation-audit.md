# FM-1 Target Foundation Audit

Date: 2026-12-10

Status: Audit recorded; hardware flashing remains gated

## Finding

The repository previously treated `FM-1_016` as though it were the compiler/runtime target identity. That is incorrect.

The official M-VAVE package is identified as `FM-1_016` and is the stock V16 reference for the tested unit. The pinned `fm1-base` build system documents `id_prefix` as a package/version field: development builds use a development suffix and release builds append release numbers. The upstream template at the pinned revision uses an `FM-1_11` prefix and describes development output as `FM-1_1100`.

Therefore:

- `FM-1_016` is the stock package/version reference;
- `FM-1_1100` is not automatically evidence of a different hardware board;
- package identity and runtime/board compatibility must be verified separately;
- the first controlled candidates should use the known stock identity `FM-1_016`;
  fm1-base's development identity must not be inherited accidentally.

References:

- [Pinned upstream `template/fm1.toml`](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/template/fm1.toml)
- [Pinned upstream `tools/build.py` identity documentation](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/tools/build.py)
- [Pinned upstream FM-1 flash support](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/device/fm1_flash_ok.h)
- [Local official FM-1 016 package review](stock-fm1-016-package-review.md)

## Verified hardware and stock reference

| Item | Value |
|---|---|
| Unit identity | `4150354433333615` |
| Flash ID | `0x856014` |
| Flash part | Puya P25Q80, 1 MiB |
| Chip key | `0x980F` |
| Stock package | `FM-1.fwsc`, identity `FM-1_016` |
| Stock package SHA-256 | `d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5` |
| Stock application interval | `[0x004000, 0x0A9000)` |
| Verified full-flash backup | `fm1-20261205-174030.bin` |
| Backup SHA-256 | `a5dfa2673924b3ebbbb47b3470bafb85cc53b883e2cf6838649401f7ce28b1a8` |

The pinned `fm1-base` target policy accepts both the tested Puya `0x856014` part and the newer `0xB36014` part. That is hardware support evidence, not proof that every application built from the foundation will boot on the tested unit.

## What the repository currently does

The current workflows:

1. check out `charlesvestal/fm1-base` at `4860f8cd8ae671a8f69cccf279fbc1c2dc475680` with recursive submodules;
2. install its pinned target dependencies;
3. copy the upstream template into a local application directory;
4. overlay the BoarO application source;
5. build and package through the upstream target path;
6. in Attempt 4, replace the application payload inside the official V16 package structure.

This is materially better than a standalone host framework, but it still requires an explicit foundation proof. The existing CI results prove compilation, linking, packaging, and host behavior. They do not prove that the exact BoarO application starts correctly on the tested hardware.

## Corrections required before another hardware candidate

The next implementation work must:

1. keep the pinned `fm1-base` and pinned BSP/toolchain revisions explicit;
2. record the recursive submodule commit actually used by the build;
3. make the hardware flash policy and chip-key checks visible in CI;
4. make the application/package identity relationship explicit without pretending that it is a board revision;
5. compare the candidate application layout against the official V16 reference interval `[0x004000, 0x0A9000)`;
6. verify the target linker/app-slot configuration used for the candidate;
7. retain the m-bootloader and protected factory/key regions;
8. reject generic `template`/`fm1-base` branding in a BoarO release artifact;
9. require a clean target build and independent artifact review before any hardware write.

## Important non-conclusion

This audit does not establish that the earlier `FM-1_1100` identifier caused the failed boot. It establishes that identity was interpreted incorrectly and therefore could not be used as a valid compatibility test. The earlier candidate remains rejected because its runtime behavior was not validated, not because its development package identifier alone proves incompatibility.

## Next gate

The next safe task is a repository-only target-foundation proof that emits a manifest containing:

- pinned base and BSP commits;
- target compiler and linker details;
- flash support and chip key;
- app start/end and protected ranges;
- package identity and application identity;
- generated artifact hashes;
- host and target test results.

No firmware will be flashed as part of that task.

