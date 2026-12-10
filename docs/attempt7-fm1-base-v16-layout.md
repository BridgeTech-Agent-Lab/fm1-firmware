# Attempt 7: `fm1-base` with the V16 application boundary

Attempt 7 builds the untouched pinned `fm1-base` template, but explicitly sets
the foundation's `app_end` to `0x97000` before compiling. This is derived from
the official V16 `app.bin` size of `597,928` bytes. The enclosing V16
`flash.bin` still ends at `0xA9000`.

The workflow then adapts the rebuilt source application into the official V16
package with identity `FM-1_016`. It must prove that the rebuilt source app
fits the official V16 app slot, allowing only the adapter's documented removal
of trailing padding, before producing a candidate.

The full upstream test suite is not used as a single pass/fail gate here: some
fixtures intentionally probe the default `0x93000` data map and therefore fail
when `app_end` is deliberately changed. Attempt 7 runs a focused host smoke
test and retains the relevant V16 layout and package checks instead.

No BoarO application code is included and no hardware operation is performed.
