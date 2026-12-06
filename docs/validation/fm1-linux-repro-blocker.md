# FM-1 Linux reproduction blocker

**Status:** blocked.

This repository documents a requested Linux-containerized reproduction of the unchanged official `m-vave/fm1_open` firmware-only build, but the verified upstream materials do not expose a Linux firmware build path for that source revision.

## Verified pins

| Input | Pin |
| --- | --- |
| Target repository | `BridgeTech-Agent-Lab/fm1-firmware` |
| Target branch | `main` |
| Target branch head at start of run | `1f2245eb4a58cafce39e443442394953a79837eb` |
| Official firmware source of truth | `m-vave/fm1_open` |
| Pinned fm1_open source revision | `4c7496daac04a95ff10d1afdcc8f9ead2dbabc41` |
| Linux/container reference | `maxfridbe/mvave-fm1` |
| Reference container files | `docker/Containerfile`, `mvave-build.sh`, `.github/workflows/build.yml`, `readme/build-container.md` |

## Exact blocker

The official `m-vave/fm1_open` README states that firmware builds require the Windows x64 JieLi toolchain 2.5.3 and `FM1_PI32_TOOLCHAIN` pointing at a Windows `pi32` folder containing `bin/clang.exe`. It does not document a Linux or containerized firmware build path for the unchanged FM-1 source tree.

The Linux reference repository explicitly notes that its container is **not for `fm1_open`** and that `fm1_open` needs the Windows toolchain 2.5.3. That makes the referenced Linux container/toolchain path unavailable for the requested firmware-only reproduction.

## Reproduction result

No build was attempted with a substitute compiler or unverified SDK/toolchain.

| Item | Result |
| --- | --- |
| Build command | Not run; blocked before execution |
| Output filename | Not produced |
| Package hash | Not produced |
| Hardware access | Not used |
| Flashing | Not used |
| M-Flasher | Not used |
| BoarO code | Not touched |
| Windows toolchain | Not used |
| Standalone BoarO framework | Not used |

## Required follow-up to unblock

Provide a verified Linux PI32v2 toolchain/container path that the official `m-vave/fm1_open` source revision supports, together with the exact SDK revision and build command that the upstream project accepts on Linux. Until then, the correct result is to stop rather than substitute another compiler or SDK.