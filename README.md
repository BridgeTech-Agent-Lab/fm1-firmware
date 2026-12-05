# FM-1 Firmware

Reusable firmware platform and instrument targets for the M-VAVE FM-1.

Initial product target: BoarO.

## Run the Phase 1 host probe

From the repository root on Linux, use GCC 12.2.0, GNU Make 4.3, the standard C library and libm. The host build works offline with no audio device or sample library.

```sh
make all test probe
```

`make all` builds `build/boaro-probe`. `make test` runs the automated framework and voice checks. `make probe` renders an original half-second, 48 kHz, signed 16-bit mono WAV to `build/boaro-probe.wav`. Run `./build/boaro-probe > /tmp/boaro.wav` to render it again. The program writes peak and RMS for the floating-point signal to standard error. The synthetic WAV is a development fixture.

To check memory access and undefined behavior on a native Linux host with GCC's sanitizer runtimes, run `make sanitize`. Set `BUILD` to a new directory for a clean build or a compiler change, for example `make BUILD=build/recheck all test probe`.

### Pinned development environment

The reference userland is the Linux/amd64 official GCC 12.2.0 image with GNU Make 4.3, GNU ld 2.35.2 and glibc 2.31. The digest selects the specific amd64 manifest. On an amd64 Linux machine with Docker, run the following in a clean checkout. Pulling the image is the only network step for the host build.

```sh
image='docker.io/library/gcc@sha256:8e3440ab6d1417a55c5c1bf91a244a566ddc178024fd8e1b26066cd68ac67130'
docker pull --platform linux/amd64 "$image"
docker run --rm --platform linux/amd64 --network none \
  --user "$(id -u):$(id -g)" -v "$PWD:/src" -w /src \
  "$image" make BUILD=build/reference all test probe
sha256sum build/reference/boaro-probe.wav
```

For the compile-only check with the pinned PI32V2 compiler, follow the [FM-1 target toolchain instructions](docs/target-foundations.md).

## Repository map

| Path | Purpose |
| --- | --- |
| `framework/instrument.{h,c}` | Versioned event and parameter contract, whole-block validation and sample-offset dispatch |
| `products/boaro/boaro.{h,c}` | Caller-owned mono voice, held keys and three probe controls |
| `tools/boaro_probe.c` | Scripted render through the framework's public entry point |
| `tests/host/test_main.c` | Original event fixtures and host assertions |
| `platform/fm1/` | Compile-only target toolchain check |
| `docs/architecture.md` | Extension guide and design assumptions |
| `docs/target-foundations.md` | Foundation comparison, toolchain provenance and device gates |
| `docs/decisions/` | Sponsor authorization and Phase 1 feasibility result |

The [Phase 1 feasibility report](docs/decisions/boaro-phase1-result.md) records verification evidence, open risks and the next sponsor vote. The [original decision](docs/decisions/boaro-cto-feasibility.md) gives the phased plan and spending limits.
