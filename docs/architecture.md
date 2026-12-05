# Instrument architecture and BoarO assumptions

The reusable unit is an instrument that consumes timed events and renders mono audio into a caller-owned buffer. A host harness can exercise this interface with synthetic notes and controls. A future FM-1 adapter can deliver the same events at the same sample frames. Each instrument owns its voice and its musical state. A second instrument can reuse the event scheduler without taking a dependency on BoarO's synthesis choices.

## Render one block

Initialize caller-owned `Boaro` state with `boaro_init` at 8,000–96,000 Hz and obtain a descriptor with `boaro_instrument`. A fixture at 48 kHz that renders 64 frames can start MIDI note 36 at offset 0, change Filter at offset 24, and release the note at offset 48. Pass those events and an independent 64-float output buffer to `fm_render_block`. The new Filter setting applies starting at sample 24. The release begins at sample 48 and its tail may span later blocks. Continue to use the same state for those blocks.

| Contract v1 field | Interpretation |
| --- | --- |
| Block and event count | 1–1,024 mono frames and 0–128 events per call. Events must be sorted by nondecreasing frame offset. Offsets range from 0 through `frames - 1`. Put an event at the block end at offset 0 of the following block. |
| Note ID and value | IDs 0–127 are MIDI note numbers. Note-on carries normalized velocity in `(0, 1]`. Note-off carries 0. A MIDI adapter must translate velocity-zero note-ons to note-offs. |
| Parameter ID and value | For a parameter change, the product descriptor supplies the ID, unit and inclusive range. Values must be finite. |
| Processing and errors | The block scheduler allocates no heap memory. The framework validates the entire event list, applies equal-offset events in submission order, and renders the samples between event offsets. On invalid input it returns `false` with output and instrument state intact. The caller owns the disjoint buffers and the lifetime of the trusted instrument descriptor, metadata and callbacks. |

## What the BoarO voice models

Two equal-weight saw oscillators feed a four-stage low-pass with bounded feedback. One saw uses twelve-tone equal temperament (A4 = 440 Hz), the other runs about five cents sharp. Each oscillator's pitch is capped at 0.45 times the sample rate. The saws have no anti-alias processing. The full-scale loudness ramp takes 5 ms to rise and 30 ms to fall. Legato notes continue from the current envelope level. A separate filter contour belongs to the later host prototype. These are original probe settings. The TORO's tuning, contour laws, resonance and self-oscillation behavior remain unvalidated.

| ID | Parameter | Units, default and effect |
| --- | --- | --- |
| 1 | Filter | Normalized 0–1, initial 0.5. The probe maps this global live control exponentially to 80–4,000 Hz, capped at 0.4 times the sample rate. |
| 2 | MASTER | Linear gain 0–1, initial 0.5. Scales the mono output after velocity and loudness. |
| 3 | Emphasis | Normalized 0–1, initial 0. Sets the feedback from the final filter stage. |

The voice starts idle. The prototype tracks a maximum of 128 distinct held keys. The most recent note-on has priority. Repeating a held key moves it to the front of that priority order. One note-off removes that key. If it was active, the voice falls back to the most recent still-held key, or begins its release when the list is empty. A note-off for an unheld key has no effect.

## Add an instrument

1. Create `products/<instrument>/` with an instance type, initialization routine and the callbacks declared in `framework/instrument.h`. Keep oscillator state, envelopes, note priority and control interpretation in the instance so separate instances can be tested independently.
2. Declare each parameter in an `FmParameter` table with a stable product-local numeric ID, unit, finite range and default. Point the descriptor at the table so the framework can validate incoming values. Keep the IDs when reordering a control page or changing a display label.
3. In a host fixture, initialize an instance, schedule a note and a parameter change at known sample frames, then release the note. Run the same timeline over different block sizes. Check sample placement, output bounds, note release and the product's own control semantics. Add the new product as a separate build target. Keep DSP local until two instruments need the same behavior.

### Future patch compatibility

The framework contract (`FM_CONTRACT_VERSION`) and BoarO's parameter schema (`BOARO_PATCH_VERSION`) are independently identified as v1. Phase 1 keeps state in memory. For a future saved format, identify the instrument and the schema revision before decoding any parameter values. Persist stable parameter IDs with defined units. Define defaults or a migration for added fields, retain old IDs for their original meanings and reject unsupported revisions before applying a partial patch. Encoding, durability and migration tests belong with the first storage implementation. An in-memory C struct is sensitive to compiler layout and byte order.

## FM-1 adapter boundary

| Boundary | Responsibility of a future adapter |
| --- | --- |
| Clock, keys and MIDI | Timestamp inputs against the audio sample clock, preserve their ordering at ties and convert absolute time to offsets for the active block. Define how late input and queue overflow are reported. Preserve enough information on overflow to recover from a missed note-off. |
| Audio | Initialize with the measured sample rate, supply a writable block of the negotiated length, and convert mono floating-point samples into the device's native channel layout and sample format. Record callback timing and underruns. |
| Physical controls and display | Translate key, button and encoder gestures into product actions. Implement pickup against the current logical value and publish switch and page feedback. Keep panel addresses and SDK calls outside the voice. |
| Persistence and recovery | Translate a versioned product patch into the verified storage region. Establish the loader boundary, actual flash ID, power-cycle behavior and stock recovery path under separate bench authorization. |

The callback deadline is `frames per block / sample rate` seconds. Reserve space for the instance, input queue, output blocks, stack and SDK buffers when a linker map and runtime high-water measurements are available. As provisional gates, the sponsor plan proposes at least 20% free usable RAM and application flash, peak callback time at most 75% of deadline, zero underruns in a 30-minute stress run, and p95 control-to-sound latency at most 20 ms. These measurements require a later bench run on the intended hardware revision. [Target foundations and compile-only probe](target-foundations.md)

## BoarO control ownership

| Intended product state | Behavior to preserve in a future host prototype |
| --- | --- |
| Toro, Tuba, Bass | Recall three independent fixed voicings. |
| Variable | Retain edits when recalling a fixed voicing and when returning to Variable. Base range, stored cutoff and glide time belong to the voice settings. |
| Global live Filter and MASTER | Apply the player's live filter setting and master level across recalls. Editing stored cutoff should leave the global Filter control at its own setting. |
| Glide, Decay, performance Octave | Expose the three switches with visible state. Glide time sets the rate of a glide, while the Glide switch enables the action. Performance Octave shifts the played range independently of the Variable base range. |

The **paper-test proposal** maps FX/SEL/ENV/LFO to Variable/Toro/Tuba/Bass and HOME/SAVE/ARP to Glide/Decay/performance Octave. It places pitch and loudness on page 1 and proposes that fixed recall opens page 2 for stored cutoff and global live Filter. The physical gesture and fixed page-2 recall await a paper result and sponsor approval. A future walkthrough should record whether the player can reach Filter from page 1, brighten a held note, recognize Decay feedback on SAVE, and recover their Variable edits with MASTER intact. The Phase 1 harness drives logical voice parameters directly. [Sponsor decision and paper task](decisions/boaro-cto-feasibility.md)
