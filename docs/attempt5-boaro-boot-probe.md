# Attempt 5: BoarO boot probe

This diagnostic candidate contains only the FM-1 application lifecycle:

- minimal state initialization;
- a distinctive green display fill;
- silent stereo rendering;
- no MIDI input;
- no oscillator, filter, storage, or floating-point/audio processing.

Its purpose is to distinguish package/startup failures from BoarO audio-runtime
failures. It is not a product firmware and must not replace the current
offline safety gates.

The dedicated workflow packages it as `boaro-boot-probe-v16.fwsc` and applies
the same rejected-image, manifest, protected-region, identity, and checksum
checks used for the oscillator candidate.
