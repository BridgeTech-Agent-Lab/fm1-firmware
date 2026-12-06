# Linux community FM-1 Dinghy build

This repository now includes `.github/workflows/linux-community-firmware-build.yml`, a proof-of-concept GitHub Actions workflow that builds the documented community example firmware, Dinghy, on an Ubuntu-hosted runner.

## Pinned sources

- `mvave-fm1` reference revision: `5607a600be7184f566dee46f0e53afb5595d0d48`
- Dinghy source revision: `14cda7a85d867d9fce7fdc1359b811866cad360e`
- Dinghy repository: `https://github.com/zvenson/dinghy`

## Build flow

The workflow uses the same container/build flow documented by `maxfridbe/mvave-fm1`:

1. `./mvave-build.sh fetch-vendor`
2. `./mvave-build.sh image`
3. `./mvave-build.sh clone dinghy`
4. `git -C src/dinghy fetch --depth 1 origin 14cda7a85d867d9fce7fdc1359b811866cad360e`
5. `git -C src/dinghy checkout --detach 14cda7a85d867d9fce7fdc1359b811866cad360e`
6. `./mvave-build.sh build dinghy`

The workflow records the source revisions, vendor SHA-256 hashes, and the resulting `.fwsc` SHA-256 in the GitHub Actions step summary. It uploads the `.fwsc` and its SHA-256 file only if the build succeeds.

## Constraints

- Uses an Ubuntu GitHub-hosted runner.
- Downloads vendor toolchain files only during the workflow run.
- Does not commit vendor toolchains, SDK binaries, or proprietary firmware.
- Does not use the BoarO code, the official `fm1_open` Windows toolchain, or M-Flasher.
- Does not access or flash hardware.
- Does not modify repository settings, secrets, or environments.
