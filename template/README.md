# BoarO

BoarO is a minimal FM-1 firmware voice on top of fm1-base. It keeps the platform layer, simulator, packaging and test harness from fm1-base and swaps in a compact monophonic synth voice with two oscillators, a filter, loudness and filter envelopes, and basic glide.

## Build and test

From the fm1-base directory:

```sh
tools/build.py template --host
template/build/host/template_host template/tests/basic.txt template/build/host
```

## Notes

- `template/app.c` implements the BoarO voice and the minimal app contract.
- `template/fm1.toml` identifies the firmware as BoarO for packaging and metadata.
- `template/tests/basic.txt` exercises note handling, envelopes, oscillator mix, filter response and glide.
