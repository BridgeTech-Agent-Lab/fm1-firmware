# FM-1 Firmware

Status: active recovery and foundation-correction work. The first BoarO hardware candidate was rejected after recovery, and the target-foundation and hardware-flash gates are being rebuilt from that evidence. See [post-mortem](boaro-postmortem.md) and the [hardware-flash safety gates](docs/boaro-hardware-flash-safety-gates.md).

BoarO is the first instrument built on the shared FM-1 event and audio framework. The host prototype is complete; target-foundation correction precedes another hardware candidate. The reusable architecture is intentionally small: shared event/audio code, product-specific instruments, and one pinned FM-1 target profile.

## Open the BoarO panel

Run `make panel` on a Linux desktop with Python 3, Tkinter and a display. The panel opens in Variable. Select **Toro**, **Tuba** or **Bass** to recall that sound and open its performance view. Drag **Big Filter** to adjust live brightness or **MASTER** to change gain. Each fixed voicing parameter shows its recalled value and a dimmed **fixed** label. Glide, Decay and performance Octave remain available.

Click and hold a pedal or play the computer keys `A W S E D F T G Y H U J` for C2 through B2. A dot and the note readout identify the most recently held key. Release it to see the previous held key. Select **Variable** to reopen page 1 with your edits restored. **Pitch & loudness** and **Filter & contour** give access to all 14 voicing parameters. Use Tab to focus the controls and the arrow keys to move a focused slider.

The panel drives one native BoarO voice and displays its effective settings. Use the score renderer below for audible WAV output. Run `make test-panel` with a display to exercise the graphical controls. A headless Linux runner with Tkinter and Xvfb can use `xvfb-run -a make test-panel`.

## Build and test the host prototype

From the repository root, use GCC 12.2.0, GNU Make 4.3, the C standard library and libm. The command-line tests also use Python 3 and its standard library. All test inputs and oscillators are generated locally. The build works offline with no audio device or sample library.

```sh
make all test probe
make sanitize
```

`make test` checks the shared scheduler, BoarO state and audio, score input, and the panel session. The graphical tests also run when Tkinter and a display are available. `make probe` writes a two-second original phrase through all four modes to `build/boaro-probe.wav` as 48 kHz, signed 16-bit mono PCM. The renderer reports peak, RMS, final mode, Filter, MASTER and the three switch states on standard error. `make sanitize` repeats host checks with GCC's AddressSanitizer and UndefinedBehaviorSanitizer runtimes.

For a repeat build, start in a clean checkout or point `BUILD` at a fresh directory. This keeps earlier objects and changes in compiler flags out of the result.

```sh
make BUILD=build/recheck all test probe
cmp build/boaro-probe.wav build/recheck/boaro-probe.wav
```

## Play a score on the host

The score reader accepts absolute sample frames, starting at zero. At 48 kHz, frame 24,000 is half a second. This one-second score sets Variable's stored cutoff, plays a note, recalls Toro under the held key, opens live Filter, then returns to the edited Variable and releases the note.

```sh
./build/boaro-probe --controls
./build/boaro-probe --score 48000 > build/phrase.wav <<'SCORE'
0 set 4 0.35
0 on 45 0.8
12000 set 17 1
18000 set 1 0.85
30000 set 17 0
36000 off 45
SCORE
```

Use `FRAME on KEY VELOCITY`, `FRAME off KEY`, or `FRAME set ID VALUE`. Keys run from 0 to 127, and note-on velocity is greater than 0 and at most 1. The `--controls` listing supplies each parameter's name, ID, units and bounds. Keep rows in chronological order. Equal-frame rows execute in file order. Blank lines are accepted. A `#` starts a comment. Each line may contain up to 255 bytes before the newline.

`--score FRAMES` accepts 1–2,880,000 frames (up to 60 seconds), up to 4,096 events, and up to 128 events per aligned 64-frame block. Include enough frames after the last note-off to hear the release. The WAV stream goes to standard output, and diagnostics go to standard error.

## Pinned development environment

The reference userland is the Linux/amd64 official GCC 12.2.0 image with GNU Make 4.3, GNU ld 2.35.2 and glibc 2.31. The digest selects the specific amd64 manifest. On an amd64 Linux machine with Docker, run the following in a clean checkout. Pulling the image is the only network step for the host build.

```sh
image='docker.io/library/gcc@sha256:8e3440ab6d1417a55c5c1bf91a244a566ddc178024fd8e1b26066cd68ac67130'
docker pull --platform linux/amd64 "$image"
docker run --rm --platform linux/amd64 --network none \
  --user "$(id -u):$(id -g)" -v "$PWD:/src" -w /src \
  "$image" make BUILD=build/reference all test probe
sha256sum build/reference/boaro-probe.wav
```

## Source guide

| Path | Purpose |
| --- | --- |
| `framework/instrument.{h,c}` | Shared, versioned render contract and validation of sample-offset events |
| `products/boaro/` | Logical control schema, preset and Variable state, mono synthesis and pickup |
| `targets/fm1-v16/profile.toml` | Pinned FM-1 foundation, stock V16 reference, hardware and protected-range facts |
| `platform/fm1/` | Target-toolchain and FM-1 boundary work; no second application HAL |
| `tools/boaro_probe.c` | Host score renderer and interactive panel event dispatcher |
| `tools/boaro_panel.py`, `tools/boaro_session.py` | Graphical host panel and its connection to a native BoarO voice |
| `tests/host/` | Original framework, state and signal fixtures |
| `docs/architecture.md` | Control IDs and units, note and filter behavior, and instrument extension guide |
| `docs/decisions/` | Sponsor scope, reference interpretation and Phase 1–2 decisions |
| `docs/target-foundations.md` | Phase 1 target-toolchain study and later device gates |

The reference recordings describe four TORO sounds and documented player actions. The host voicings and acceptance tests use original settings and synthetic events. Circuit fidelity and physical control usability remain open. Hardware validation and firmware release require separate approval after review. [Phase 2 results and open decisions](docs/decisions/boaro-phase2-result.md) · [Control and evidence guide](docs/architecture.md)
