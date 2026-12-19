# FM-1 Native Instrument Foundation

This foundation uses the successful native packaging path. It checks out the
pinned `fm1-base` repository recursively, keeps its `felucca-bsp` submodule,
copies the template application, and replaces only the application source,
header, and host scenario with a small foundation probe voice.

The workflow does not use the stock V16 package or legacy application-replacement
tooling. `fm1-base` emits the complete native `.fwsc`, including its matching loader and
metadata. External products such as
[NRDLR](https://github.com/BridgeTech-Agent-Lab/nrdlr) and future instruments
are intended to build on this layer rather than define it.

Foundation's community identity namespace is `FM-1_7266`. Development
packages report `FM-1_726600`; release packages append the major, minor, and
patch components as two digits each. Foundation is a reusable probe rather
than a finished public instrument, but keeping its identity unique prevents
future products and community listings from inheriting a shared base number.

## Scope

This is a single monophonic band-limited saw oscillator with MIDI note handling, onboard
FM-1 key sensing, a bounded envelope, and simple held-note fallback. The
current visible-probe increment adds a small native display showing the
foundation name, current MIDI note number and pitch name, MASTER level, and
input readiness. It is a
reusable foundation probe, not a finished product implementation. The
controller layer captures all seven encoder roles as reusable detent state and
shows their labels and values on the display; product-specific mappings and
pages remain future layers. The foundation also provides a product-neutral
MIDI message decoder and recognizes the standard All Sound Off and All Notes
Off panic controllers. The Foundation Probe applies that signal to its own
active state; a future instrument chooses its own voice topology and
user-facing panic gesture. The Foundation Probe also provides a long-press
PLAY/STOP panic gesture as a deliberately product-local interface example.
In developer mode, the lower-left display readout shows the most recently
accepted non-panic MIDI CC as `CC number:value`; each newer CC replaces the
previous readout. Panic controllers remain reserved for panic and are not
shown as ordinary CC diagnostics.
The MIDI service also provides a product-configurable note range: normal mode
can reject notes outside the instrument's declared range, while developer mode
can expose the complete MIDI range 0–127. Foundation runs in developer mode,
so its probe accepts every MIDI note.
The onboard 27-key transpose range is `-4…+4`; with the current keybed mapping
this reaches approximately MIDI `5…127`. External MIDI remains independently
available across the complete `0…127` range.
The same service supports selected-channel and Omni policies. Channel values
are zero-based inside the decoder and can be presented as channels 1–16 by a
product UI; developer mode bypasses the selected-channel restriction while
still rejecting invalid channel values.
The MIDI-management pages also expose a reusable external-input source policy:
ALL accepts USB and TRS/MIDI, OFF ignores external MIDI, and USB or TRS/MIDI
accept only that source. The policy is applied before notes, CC, clock,
transport, and external panic messages are handled. Bluetooth is intentionally
reserved for a future Foundation generation.
The Foundation probe also includes a minimal arpeggiator. ARP toggles it for
the current held-note set; the MIDI management page selects tempo, internal or
external MIDI clock, quarter/eighth/sixteenth/thirty-second and triplet
divisions, and UP, DOWN, PING-PONG, or RANDOM playback. MIDI clock transport
messages start, continue, and stop the sequence; PLAY/STOP panic clears both
the arpeggiator output and its held-note state.
The implementation is isolated in the header-only `framework/arp.h` service:
the product supplies note and silence callbacks, while the service owns held
notes, ordering, clock transport, timing, pattern selection, and deterministic
random playback. Future instruments can reuse that behavior without copying
Foundation's oscillator or UI code.

## LFO reference behavior

The Foundation probe exercises the reusable LFO service with two product-owned
slots. LFO 1 applies bounded bipolar modulation to oscillator pitch; LFO 2
applies bounded bipolar modulation to oscillator amplitude. Both slots default
OFF at boot, so the base oscillator remains predictable until a player
explicitly enables modulation with SELECT.

The LFO pages use:

- K1 for rate;
- K2 for depth;
- K3 for waveform;
- K4 for note-triggered delay from 0 to 2000 ms; and
- SELECT clockwise/counterclockwise for enable/disable.

The slots use note retrigger. A new note resets phase and waits for the
selected delay before modulation begins. Delay is ignored when retrigger is
disabled. This is a reference integration, not a mandatory UI or destination
mapping contract.

The shared control descriptor layer gives future products stable IDs, names,
units, finite ranges, defaults, flags, validation, and clamping without
assigning product-specific meanings to those controls. The shared encoder
service preserves fine single-detent movement, accelerates sustained turns,
and resets on reversal or idle. The control service also provides normalized
soft takeover for future products with absolute knobs; this probe uses the
relative encoder path because it has no absolute knobs.
The shared gesture router emits distinct press, release, short-press, and
one-shot long-press events. The Foundation Probe binds only the long PLAY/STOP
event to panic and keeps octave-button behavior product-local.
The display service provides the native 240×240 canvas contract, safe margin,
signature-based redraw gating, and explicit invalidation. Products can include
page, modal, raster, and dynamic-graph state in their signatures without
coupling those visual choices to the Foundation voice.
The current Foundation probe also uses the shared raster path for a 240×240
three-second boot splash sourced from `docs/ui/foundation/foundation-splash.png`.
CI generates `version.h` from the same tag used for package identity; the
splash displays `VERSION: DEV` on development candidates and the normalized
release version on tagged builds.
Raster assets are declared in `docs/ui/raster-assets.json` and generated by
`tools/generate_raster_assets.py`. The manifest records the target dimensions,
palette, generated-header path, and compressed-byte budget. CI runs the
generator in `--check` mode, so a hand-edited or stale generated header fails
before the native toolchain is installed. Products can add their own source
under `docs/ui/<product>/` and a corresponding manifest entry without copying
the compressor or inventing a second asset format.
The LED service composes bright and dim button/key masks while retaining
separate physical-key and MIDI-key masks, allowing each product to choose its
own glow and selection policy before calling the platform LED driver.

`tools/check_target_budget.py` consumes fm1-base's `sizes.json` and a
product-owned budget file. The budget checks application flash headroom,
`.data`/`.bss` RAM, pool, and RAM-text margins. It also checks the declared
audio callback for forbidden display/storage/allocation operations and an
explicit bounded-loop limit, then reports the callback's frame deadline and
the product's provisional percentage budget. This is a static CI gate; the
actual peak callback duration, underrun count, and control latency still need
an authorized hardware measurement before a product claims timing validation.

The Foundation budget is in `docs/foundation-resource-budget.json`. Its
capacities match the pinned fixed FM-1 linker map: 581,564 B application
flash, 96 KiB data/BSS RAM, 336 KiB pool, and 32 KiB RAM-text.

The persistence service provides versioned record headers, a schema/migration
boundary, and a deferred, coalesced save scheduler for products that opt into
`plat_store_load()` and `plat_store_save()`. Products define the payload bytes
and migration callback; `fm_persistence_schema_load()` validates magic, record
size, and supported version range before accepting a current record or asking
the product callback to migrate an older one. Payloads should use explicit
byte encoding rather than compiler-layout-dependent structs. The Foundation
probe initializes this service but does not persist its own encoder, octave,
note, or live-performance state.

The FX management shell provides an audio-neutral multi-effect UI contract.
Products can register up to eight named effect descriptors, each with up to
four clamped parameter slots. Foundation maps its registered slots to two FX
pages: `FX` enters and cycles those pages, `HOME` exits them, and K1–K4 route
to the selected page's four parameter values. The shell does not process
audio, choose effect algorithms, or persist values; those remain product
decisions.

The reusable page router in `framework/page.h` gives short pages explicit
entry/exit buttons, LED roles, and a declared performance-button mask. The
Foundation probe uses it for the two-page GLO MIDI family and preserves OCT−/
OCT+ and ARP on all short pages. HOME is the universal short-page exit;
long-press Credits remains isolated and also exits with HOME.
`fm_led_range_indicate()` expresses directional position in the active range
using off, dim, mid, and bright states; the same helper can represent a
product's non-octave range such as NRDLR parts.
The probe also includes inert two-page families for EDIT, ENV, LFO, SAVE, REC,
and SEQ. EDIT short press enters its family while EDIT long press remains the
Credits gesture.

Products should give each settings record a product-owned magic, schema
version, and byte count; define a minimum migratable version; reject records
that do not match; request a deferred save after an intentional persistence
boundary; and call `fm_persistence_tick()` from the foreground loop before
performing the actual `plat_store_save()`. Rapid encoder movement should
replace the countdown, leaving one physical write after the gesture settles.

## Gate

The workflow must pass native target build, host audio, onboard-key host
simulation, package identity, and non-silent PCM checks. The resulting
artifact must be reviewed and archived before any hardware installation is
considered. Hardware flashing remains a separate explicit authorization.
Foundation probe changes also require static review to confirm that the
working keybed, MIDI, oscillator, and MASTER paths remain intact.

## CI handoff

A successful `foundation-native-probe` run also creates a uniquely named
candidate artifact. The artifact contains exactly `README.md`, `SHA256SUMS`,
and `foundation-usb.fwsc` at its root. The README records the workflow run,
source revision, package identity, size, and hash; the checksum file is
verified in CI before upload. The separate evidence artifact retains host
audio, manifests, and test evidence. Hardware installation remains gated by
human preflight and explicit authorization.

The reusable `tools/release_preflight.py` checker performs the final handoff
validation. It requires the exact three-file candidate root, verifies the
SHA-256 entry against the package, checks manifest ID/name/license/source
metadata, and decodes the package identity to confirm the expected prefix and
version-derived suffix. Generated product starters receive the same checker.
