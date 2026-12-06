# BoarO target build blocker

- Repository: `BridgeTech-Agent-Lab/fm1-firmware`
- Branch: `boaro/target-math-fix`
- PR: `https://github.com/BridgeTech-Agent-Lab/fm1-firmware/pull/17`

## Verified source layout

- `fm1-base@4860f8cd8ae671a8f69cccf279fbc1c2dc475680` tracks `bsp` as a git submodule in `.gitmodules`.
- The missing files belong in the `felucca-bsp` submodule at `bsp/loader/loader.c` and `bsp/loader/crt0_ldr.S`.
- I verified those files exist in the pinned `felucca-bsp` tree at `7a9d4da25e966b7635b6282f6da87025a4568e7e`.
- The initial tarball checkout of `fm1-base` omitted the submodule contents, so `bsp/loader/*` was absent until the submodule tree was unpacked.

## Build-mode inspection

- `tools/build.py` documents four build modes: default target package, `--host`, `--web`, and `--rfm1`.
- Its target path still calls `radio_units()` for the package build, and the code path is gated by the toolchain/platform, not by `ble` or `ble_central` being false.
- `template/fm1.toml` and `docs/FIRMWARE-JSON.md` document `ble` and `ble_central` as feature flags, but not as a switch that disables the AC79 SDK requirement for the target build.
- Existing examples in `fm1-base` use `--no-ble` to omit Bluetooth from the package metadata, but there is no documented radio-free target build mode that bypasses the AC79 SDK checkout entirely.

## BoarO configuration update

- `template/fm1.toml` now sets `ble = false` and `ble_central = false` so the BoarO minimal firmware no longer requests the radio features.
- This follows the documented `fm1.toml` feature schema in `docs/FIRMWARE-JSON.md` and the template examples in `template/fm1.toml`.

## Why the target build still stops

- `tools/setup_toolchain.sh` documents that `.toolchain/ac79-sdk` is only a sparse checkout of three SDK files and that Bluetooth/WiFi builds still need a whole checkout at `$AC79_SDK`.
- Even with `ble = false` and `ble_central = false`, `python3 tools/build.py template` still reaches `radio_units()` and fails while looking for the AC79 SDK's `include_lib` tree.
- The failure is:

```text
FileNotFoundError: [Errno 2] No such file or directory: '/root/fw-AC79_AIoT_SDK/include_lib'
```

## Required SDK source and revision

- The documented full SDK source is `https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git`.
- The pinned revision in `tools/toolchain.lock` is `AC79NN_SDK_V1.2.1_2023-12-13` with commit `d179b4484759423312073f5fbb232501aa491047`.
- `tools/setup_toolchain.sh` only checks out the three package files from that SDK; this environment does not have the complete checkout required by the target build.

## AC79 SDK preflight

- The workflow `.github/workflows/boaro-sdk-preflight.yml` now checks the complete AC79 SDK from the documented Gitee source and pinned commit before any firmware build runs.
- It records the SDK source URL, revision, commit, directory listing, and SHA-256 manifest as GitHub Actions artifacts.
- It does not upload the SDK tree itself, and it does not start the BoarO firmware build.

## Conclusion

- There is no documented no-radio build mode that avoids the full AC79 SDK for the target package build.
- The loader-source blocker was real and is resolved by using the complete pinned `felucca-bsp` source tree.
- The minimal no-radio BoarO build still requires the full AC79 SDK checkout at the documented source and revision.
- I did not invent, stub, or recreate any missing source files.
