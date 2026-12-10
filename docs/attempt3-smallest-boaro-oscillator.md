# Attempt 3: smallest BoarO oscillator

This automatically triggered workflow copies the pinned `fm1-base` template into a `boaro/` application directory and overlays a deliberately small BoarO application there.

The application contains only:

- one monophonic saw oscillator;
- MIDI note-on and note-off handling;
- last-note priority with held-note tracking;
- simple attack and release smoothing;
- stereo output through the existing FM-1 application contract.

It deliberately excludes the filter, second oscillator, presets, controls, persistence, glide, and Angry/Evil styles.

The workflow loads and verifies the shared `targets/fm1-v16/profile.toml`, invokes `tools/build.py boaro`, uses the profile's development identity prefix, sets the USB product to `BoarO FM-1`, updates the repository/site metadata, runs a matching host smoke test, and verifies the source and generated manifest. It does not flash hardware.
