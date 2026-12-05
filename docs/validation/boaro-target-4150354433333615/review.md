# BoarO candidate preparation • unit 4150354433333615

**Blocked before target link.** The [target manifest](target-manifest.json) records the six supplied identifiers. The source builds a Linux BoarO voice and a standalone PI32V2 dispatcher object. The device entry point, linked application, linker map and firmware-only package are outstanding. Package SHA-256, write/erase ranges and package-level stock-bootloader preservation remain unknown. The stock loader and both backups were untouched throughout this session.

## Build evidence

Source revision `1311128fb8ae3a80fc50b442395651cc1ab23730` includes the merged validation plan. Source files used for these checks were retrieved at that SHA and verified against their Git blob identities. The plan lists the SDK, target ABI, linked application, partition map and packaging recipe as outstanding. [Merged plan](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/pull/7) · [Build manifest requirements](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/blob/1311128fb8ae3a80fc50b442395651cc1ab23730/docs/validation/boaro-hardware-validation-plan.md#build-manifest) · [Target foundations](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/blob/1311128fb8ae3a80fc50b442395651cc1ab23730/docs/target-foundations.md)

| Check | Result from this run |
| --- | --- |
| Host regression | `make BUILD=<fresh-dir> all test probe` with GCC 12.2.0, GNU Make 4.3 and Python 3.12.12 passed 6 framework groups, 9 Phase 2 groups, CLI tests and the headless panel session. Tk GUI tests skipped because there was no display. The WAV contains 96,000 mono PCM16 frames at 48 kHz, SHA-256 `b610a33aaf2e0cc6f3c070898690afbf77381e913eee3fea2bd52669066db432`. |
| Compiler and dispatcher | `sh platform/fm1/check-toolchain.sh <pinned-archive>` passed with Clang 23.1.6, release `pi32v2-23.1.6-2`. The script checked the archive digest, the JieLi PI32V2 ELF machine, relocatable file type and exported `fm_render_block`. The object SHA-256 was `8b2f934e6206a7ac43068a25a7ef0aa55893169a5663d6e8b47e56f87bac8406`. |
| BoarO voice | Compiling `products/boaro/boaro.c` with the same target compiler and flags exited 1 at line 3 with `fatal error: 'math.h' file not found`. The repo supplies no target math runtime, device adapter or link recipe for this voice. |
| Candidate byte checks | Blocked. There are no package bytes to hash or decode, and no linked payload to match to a second build. ELF entry point and load ranges, package records and checksums, model/key compatibility, protected-sector exclusion and application headroom have no candidate result. |
| Hardware cases | Not run. The supplied identity was accepted as given. This session had zero device connections, writes or erases. M-Flasher was reviewed as source only. |

The following reproduces the voice compile from the source root with the verified probe compiler. Set `PI32_BIN` to its extracted `bin` directory. The manifest identifies the compiler revision and archive digest. [Probe script](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/blob/1311128fb8ae3a80fc50b442395651cc1ab23730/platform/fm1/check-toolchain.sh) · [BoarO voice](https://github.com/BridgeTech-Agent-Lab/fm1-firmware/blob/1311128fb8ae3a80fc50b442395651cc1ab23730/products/boaro/boaro.c#L3)

```sh
"$PI32_BIN/clang" --target=pi32v2 -mcpu=ac791n -std=c11 -Os -ffreestanding \
  -Wall -Wextra -Werror -I. -c products/boaro/boaro.c -o /tmp/boaro-voice.o
```

## Package contents and protected sectors

The shortlisted `fm1-base` packager embeds the SDK's `uboot.boot` at offset `0xA0` in the flash image. Its default container also carries `ota.bin`, a separate update loader. Adopting that recipe unchanged would put bootloader bytes in the deliverable. The repository names the foundation as a candidate for evaluation and provides no BoarO port for it. [Pinned packager](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/tools/fm1pkg_make.py#L133) · [Container members](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/tools/fm1pkg_make.py#L200)

In M-Flasher 0.12.1 at `41a9767d3eeb0e9e44ff2230150ca6a3a66f832a`, the firmware operation excludes the first 16 KiB. Its allowed interval begins at `0x4000` and ends at the length of the package's inner flash image. The code uses 4 KiB sectors and recognizes the changed data layout in FM-1 016. Establishing the upper bound for BoarO requires actual package bytes and the applicable protected-storage map. [Format and sector constants](https://github.com/jvitkauskas/m-flasher/blob/41a9767d3eeb0e9e44ff2230150ca6a3a66f832a/src/formats.rs#L5) · [Firmware operation](https://github.com/jvitkauskas/m-flasher/blob/41a9767d3eeb0e9e44ff2230150ca6a3a66f832a/src/ops.rs#L360) · [016 layout recognition](https://github.com/jvitkauskas/m-flasher/blob/41a9767d3eeb0e9e44ff2230150ca6a3a66f832a/src/boards.rs#L133)

## Independent review

All three reviewers examined manifest SHA-256 `ca6c6f4c6f4826086c3518300ddd86cd2b30767bff98a111e619323e881a1c76`. Their dispositions apply to the build record. Candidate review remains blocked.

| Reviewer | Finding |
| --- | --- |
| Architecture | Confirmed the six identity fields, source pin, compiler probe and failed voice compile. The application ABI, linker map and package-derived flash ranges have no verified implementation for this build. Accepted the manifest's treatment of those fields as unknown. |
| QA | Parsed the manifest with duplicate-key rejection and checked the flash capacity and null package fields. Independently rehashed the compiler archive and host WAV, decoded the WAV format and checked the logs. No candidate exists for independent decode, payload reproduction or sector checks. |
| Security | Checked the packager's embedded SDK loader and the installer's exclusion of the boot area. The installer's behavior alone cannot establish firmware-only container contents. Accepted the recorded session preservation and withheld package compatibility and preservation sign-off. |

## Decision and next action

1. **Retrieve the verified build configuration.** The build owner can supply an immutable revision or kit with the BoarO device adapter, SDK and compatible math runtime, linker script and firmware-only packager. Architecture needs the applicable FM-1 016 partition and protected-sector map, including erase geometry. A layout record or link is sufficient. Neither backup is a build input.
2. **Build and check offline.** Development records the pins, licences, command, map and clean build logs. QA and Security independently decode the container, check every member, verify model and key compatibility, compare all programmed and sector-rounded erase intervals against protected areas, and match the application from two clean builds. Boot, measured timing and recovery are later bench observations.
3. **Present the candidate for human PR review.** Include the bytes, byte count, SHA-256, expected write regions, loader-preservation evidence and specialist findings. Any subsequent hardware action requires separate, explicit human approval after package review.
