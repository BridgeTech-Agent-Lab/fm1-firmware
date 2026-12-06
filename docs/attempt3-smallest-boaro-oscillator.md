# Attempt 3: smallest BoarO oscillator

This manually triggered workflow overlays a deliberately small BoarO application onto the pinned `fm1-base` template.

The application contains only:

- one monophonic saw oscillator;
- MIDI note-on and note-off handling;
- last-note priority with held-note tracking;
- simple attack and release smoothing;
- stereo output through the existing FM-1 application contract.

It deliberately excludes the filter, second oscillator, presets, controls, persistence, glide, and Angry/Evil styles.

The workflow builds the target package, runs a matching host smoke test, and verifies the package identity. It does not flash hardware.
