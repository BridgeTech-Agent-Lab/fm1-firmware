# Attempt 3: smallest BoarO oscillator

This automatically triggered workflow copies the pinned `fm1-base` template into a `boaro/` application directory and overlays a deliberately small BoarO application there.

The application contains only:

- one monophonic saw oscillator;
- MIDI note-on and note-off handling;
- last-note priority with held-note tracking;
- simple attack and release smoothing;
- stereo output through the existing FM-1 application contract.

It deliberately excludes the filter, second oscillator, presets, controls, persistence, glide, and Angry/Evil styles.

The workflow invokes `tools/build.py boaro`, explicitly sets the application `id`, `name`, repository, and site metadata to BoarO values, runs a matching host smoke test, and verifies those values in the generated manifest. It does not flash hardware.
