# Instrument architecture and BoarO assumptions

The reusable unit is an instrument that consumes timed events and renders mono audio into a caller-owned buffer. A host harness can exercise this interface with synthetic notes and controls. The FM-1 target adapter delivers the same events at the same sample frames. Each instrument owns its voice and its musical state. A second instrument can reuse the event scheduler without taking a dependency on BoarO's synthesis choices.

## Deliberately small software architecture

The project has three layers:

1. **Shared framework** — `framework/` contains the event and audio contract. It must not know whether the instrument is BoarO, Killer Bee or a future product.
2. **Product instruments** — `products/<instrument>/` contains the voice, controls, presets and product-local state. BoarO is the first product; Killer Bee should become a sibling, not a fork of the target layer.
3. **One FM-1 target boundary** — `platform/fm1/` and [`targets/fm1-v16/profile.toml`](../targets/fm1-v16/profile.toml) describe the pinned target build and the stock V16 reference. Display, MIDI, audio, persistence, packaging and recovery belong at this boundary or in the upstream foundation.

The project does not need a custom bootloader, a second hardware abstraction layer, or a general-purpose product framework before BoarO is proven. Host tests stay fast and reusable; target builds stay pinned; hardware-flash safety gates remain a separate procedure.

## Render one block

Initialize caller-owned `Boaro` state with `boaro_init` at 8,000–96,000 Hz and obtain a descriptor with `boaro_instrument`. A fixture at 48 kHz that renders 64 frames can start MIDI note 36 at offset 0, change Filter at offset 24, and release the note at offset 48. Pass those events and an independent 64-float output buffer to `fm_render_block`. The new Filter setting applies starting at sample 24. The release begins at sample 48 and its tail may span later blocks. Continue to use the same state for those blocks.

| Contract v1 field | Interpretation |
| --- | --- |
| Block and event count | 1–1,024 mono frames and 0–128 events per call. Events must be sorted by nondecreasing frame offset. Offsets range from 0 through `frames - 1`. Put an event at the block end at offset 0 of the following block. |
| Note ID and value | IDs 0–127 are MIDI note numbers. Note-on carries normalized velocity in `(0, 1]`. Note-off carries 0. A MIDI adapter must translate velocity-zero note-ons to note-offs. |
| Parameter ID and value | For a parameter change, the product descriptor supplies the ID, unit and inclusive range. Values must be finite. |
| Processing and errors | The block scheduler allocates no heap memory. The framework validates the entire event list, applies equal-offset events in submission order, and renders the samples between event offsets. On invalid input it returns `false` with output and instrument state intact. The caller owns the disjoint buffers and the lifetime of the trusted instrument descriptor, metadata and callbacks. |

## BoarO host voice

BoarO uses two saw oscillators, a mixer, a four-stage low-pass with bounded feedback, and separate filter and loudness contours. The host generates all audio from oscillator state and timestamped performance events. Each of the three fixed modes has an original voicing. Variable holds the player's editable voicing in memory for the life of the instance.

The voice starts idle. The prototype tracks a maximum of 128 distinct held keys. The most recent note-on has priority. Repeating a held key moves it to the front of that priority order. One note-off removes that key. If it was active, the voice falls back to the most recent still-held key, or begins its release when the list is empty. A note-off for an unheld key has no effect.

The first key sets pitch immediately. With Glide enabled, a legato change or fallback moves pitch linearly in Hz from its current value toward the new note. The duration is the active glide time rounded to whole samples. The two oscillators mix before filtering. MASTER scales the output after the loudness and velocity stages.

Loudness rises toward full level, then falls toward the stored sustain level. Releasing the last key uses a 30 ms full-scale release slope with Decay off and the voicing's loudness decay time with Decay on. The separate filter contour rises and then falls, temporarily opening the low-pass as set by contour amount. Opening live Filter brightens a held note in any mode. These envelope and pitch laws are provisional host choices.

At stored cutoff 0.5 and contour amount zero, live Filter moves the nominal cutoff from 80 to 4,000 Hz exponentially. Stored cutoff shifts that baseline by up to two octaves in either direction. At full amount the filter contour adds up to three octaves. The final cutoff stays between 20 Hz and 40% of sample rate. Emphasis feeds the final stage back to the input before the excitation is clamped. Each saw uses a polynomial correction at phase wrap and caps its frequency at 45% of sample rate. High-register timbre and correspondence to the reference circuit remain unmeasured.

## Logical control map v2

Send `FM_PARAMETER` events with the IDs below. Read back the effective value with `boaro_get_parameter(&voice, id, &value)`. The initial column describes a freshly initialized Variable voice. A recall selects the voicing while preserving live Filter, MASTER and the three performance switches. Patch edits apply only while Variable is selected. Returning to Variable restores its edits.

| ID | Control | Units and range | Initial |
| ---: | --- | --- | ---: |
| 1 | Filter, global live brightness | normalized 0–1 | 0.5 |
| 2 | MASTER, global level | linear gain 0–1 | 0.5 |
| 3 | Emphasis, filter feedback | normalized 0–1 | 0 |
| 4 | Stored cutoff | normalized 0–1 | 0.5 |
| 5 | Base range | octave shift −1, 0 or +1 (Lo, Med, Hi) | 0 |
| 6 | Glide time | 0–1,000 ms | 120 |
| 7 | Tuning | −100 to +100 cents | 0 |
| 8 | Beat, oscillator B fine detune | −40 to +40 cents | 5 |
| 9 | Oscillator B interval | −12 to +12 semitones, continuous | 0 |
| 10 | Mix, share of oscillator B | 0–1, A only to B only | 0.5 |
| 11 | Loudness attack | 1–1,000 ms | 5 |
| 12 | Loudness sustain | normalized 0–1 | 1 |
| 13 | Loudness decay | 1–2,000 ms | 30 |
| 14 | Filter contour amount | normalized 0–1 | 0 |
| 15 | Filter contour attack | 1–1,000 ms | 12 |
| 16 | Filter contour decay | 1–2,000 ms | 140 |
| 17 | Mode | 0 Variable, 1 Toro, 2 Tuba, 3 Bass | 0 |
| 18 | Glide enable | 0 off, 1 on | 0 |
| 19 | Decay enable | 0 off, 1 on | 0 |
| 20 | Performance Octave | 0 native, 1 up one octave | 0 |

Mode, base range and the switches round in-range fractional values to the nearest choice, with ties going to the higher choice. Glide time belongs to the voicing. Glide enable acts across voicings. Variable base range and performance Octave contribute separate pitch shifts. Stored cutoff and live Filter have separate readbacks.

### Preset and Variable display

Toro, Tuba and Bass select the performance view. Big Filter (ID 1) and MASTER (ID 2) have the two primary sliders. The secondary chromatic pedal strip shows the active input key from `boaro_active_note`. A filled pedal and dot identify its pitch class. The adjacent note name, octave and MIDI number distinguish keys across the full range. Releasing the final key clears the marker as the audio enters its release. The fixed rows show the effective values for IDs 3–16 with a dimmed **fixed** label. Glide, Decay and performance Octave retain their global switches.

Every Variable recall opens page 1, including a recall from page 2 of Variable. Page 1 exposes base range, glide time, tuning, beat detune, B interval and mix, and loudness attack, sustain and decay. Page 2 exposes stored cutoff, emphasis, and filter contour amount, attack and decay. The global controls remain accessible on both pages. Page selection belongs to the display. The synth owns all musical values and note priority.

The Python/Tk panel starts one `boaro-probe --panel` process and reads control names, units and bounds from `--controls`. The process sends an initial state, then accepts a line containing `on KEY VELOCITY`, `off KEY` or `set ID VALUE`. Each valid event goes through `fm_render_block`. Its response contains the active MIDI note (−1 at rest) followed by effective values in schema order. This local pipe keeps widgets and redraws out of the audio engine. The panel advances the voice one sample per event for readback. The score renderer supplies timed audio output.

### Absolute knob pickup

Keep one zero-initialized `BoaroPickup` per absolute knob. Call `boaro_pickup_sample(&pickup, &voice, id, position, offset, &event)` with a normalized knob position for a continuous control. Dispatch an emitted event through the framework before polling that knob again. Binding a different control, recalling a mode or changing the logical target rearms pickup. Clear the pickup object to model a new binding to the same control.

While waiting, a knob that has yet to reach the logical setting leaves the sound intact. Reaching or crossing that setting emits its exact value, including when a knob step passes over it. A stationary knob after an overshoot leaves that value intact. Subsequent movement changes the setting by at most the same fraction of its range as the knob traveled. After a large overshoot, an end-to-end sweep restores the full range. A future panel adapter can use this protocol with an approved binding.

## Add an instrument

1. Create `products/<instrument>/` with an instance type, initialization routine and the callbacks declared in `framework/instrument.h`. Keep oscillator state, envelopes, note priority and control interpretation in the instance so separate instances can be tested independently.
2. Declare each parameter in an `FmParameter` table with a stable product-local numeric ID, unit, finite range and default. Point the descriptor at the table so the framework can validate incoming values. Keep the IDs when reordering a control page or changing a display label.
3. In a host fixture, initialize an instance, schedule a note and a parameter change at known sample frames, then release the note. Run the same timeline over different block sizes. Check sample placement, output bounds, note release and the product's own control semantics. Add the new product as a separate build target. Keep DSP local until two instruments need the same behavior.

### Future patch compatibility

The shared event contract (`FM_CONTRACT_VERSION`, v1) and BoarO's logical control schema (`BOARO_PATCH_VERSION`, v2) have separate version numbers. The host keeps Variable in RAM across recalls. For a future saved format, identify the instrument and the schema revision before decoding any parameter values. Persist stable parameter IDs with defined units. Define defaults or a migration for added fields, retain old IDs for their original meanings and reject unsupported revisions before applying a partial patch. Encoding, durability and migration tests belong with the first storage implementation. An in-memory C struct is sensitive to compiler layout and byte order.

## FM-1 adapter boundary

| Boundary | Responsibility of a future adapter |
| --- | --- |
| Clock, keys and MIDI | Timestamp inputs against the audio sample clock, preserve their ordering at ties and convert absolute time to offsets for the active block. Define how late input and queue overflow are reported. Preserve enough information on overflow to recover from a missed note-off. |
| Audio | Initialize with the measured sample rate, supply a writable block of the negotiated length, and convert mono floating-point samples into the device's native channel layout and sample format. Record callback timing and underruns. |
| Physical controls and display | Translate key, button and encoder gestures into product actions. Use logical pickup against the current value and publish switch and page feedback. Keep panel addresses and SDK calls outside the voice. |
| Persistence and recovery | Translate a versioned product patch into the verified storage region. Establish the loader boundary, actual flash ID, power-cycle behavior and stock recovery path under separate bench authorization. |

The callback deadline is `frames per block / sample rate` seconds. Reserve space for the instance, input queue, output blocks, stack and SDK buffers when a linker map and runtime high-water measurements are available. As provisional gates, the sponsor plan proposes at least 20% free usable RAM and application flash, peak callback time at most 75% of deadline, zero underruns in a 30-minute stress run, and p95 control-to-sound latency at most 20 ms. These measurements require a later bench run on the intended hardware revision. [Target foundations and compile-only probe](target-foundations.md)

## Reference evidence and open decisions

The supplied recordings document the Toro, Tuba, Bass and Variable presets on the owner's TORO. They support descriptions of interface-button actions and dedicated Big Filter Knob movement where the action is known. Legacy filename suffixes cannot establish isolated Octave, Decay, Glide or Filter A/B trials. The separate Variable recording documents Emphasis at 2.1 moving to 10, followed by live Filter moving from 10 to 0 on the panel scale. The lack of a synchronized gesture trace leaves the cutoff law, resonance Q and self-oscillation threshold indeterminate. Host test thresholds apply to this independently authored voice. [Feasibility and provenance record](decisions/boaro-cto-feasibility.md)

The current product map uses the `PRESET` encoder for patch cycling with save-on-load, `SEL` for Product and Developer UI page navigation, `OCT-`/`OCT+` as the always-on low/high performance-range pair, `HOME` for Glide, and `SAVE` for Decay. `FX`, `ARP`, `ENV`, and `LFO` remain available for future features. Developer UI retains its direct PRESET-to-B-Mix-A diagnostic mapping so the filter and mix fixtures remain controllable. Host tests exercise the event interface and graphical controls. Physical reachability, player preference, device headroom, persistence and recovery require later evidence. [Phase 1 decision and open gates](decisions/boaro-phase1-result.md)
