# BoarO target build blocker

- Repository: `BridgeTech-Agent-Lab/fm1-firmware`
- Branch: `boaro/target-math-fix`
- PR: `https://github.com/BridgeTech-Agent-Lab/fm1-firmware/pull/17`

## Verified source layout

- `fm1-base@4860f8cd8ae671a8f69cccf279fbc1c2dc475680` tracks `bsp` as a git submodule in `.gitmodules`.
- The missing files belong in the `felucca-bsp` submodule at `bsp/loader/loader.c` and `bsp/loader/crt0_ldr.S`.
- I verified those files exist in the pinned `felucca-bsp` tree at `7a9d4da25e966b7635b6282f6da87025a4568e7e`.
- The initial tarball checkout of `fm1-base` omitted the submodule contents, so `bsp/loader/*` was absent until the submodule tree was unpacked.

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

## Conclusion

- The loader-source blocker was real and is resolved by using the complete pinned `felucca-bsp` source tree.
- The minimal no-radio BoarO build still requires a complete AC79 SDK checkout because the current target build path unconditionally consumes that SDK tree.
- I did not invent, stub, or recreate any missing source files.
