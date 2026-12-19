# FM-1 Effects Library Design

## Purpose

The Effects Library is a separate, optional collection of product-neutral DSP
modules for native FM-1 instruments. It keeps concrete effect algorithms out
of Foundation while allowing multiple products to share implementations that
have been tested and tuned once.

The eventual repository may be named `fm1-effects`. The name and repository
location are not yet final.

## Architectural boundary

Foundation owns the reusable management contract:

- effect registration and selection;
- bypass state;
- parameter descriptors and ranges;
- page and encoder routing;
- lifecycle and resource-budget expectations.

The Effects Library owns reusable DSP modules. A product explicitly selects
which modules it links and registers. A Foundation-based product does not
inherit every effect in the library.

Products continue to own effects that are highly instrument-specific or whose
behavior is still being modeled. BoarO's Germanium OD and Bass Balls models,
and NRDLR's Bit Crusher, may move into the library only after their interfaces
and sound are stable enough to share.

## Effect contract

Each module should provide a product-neutral descriptor containing:

- a stable effect identifier and display name;
- parameter descriptors, defaults, units, and legal ranges;
- state size and initialization/reset behavior;
- bypass behavior;
- a bounded sample or block-processing callback;
- explicit sample-rate assumptions;
- declared flash, RAM, and callback-cost expectations.

The processing API must not depend on Foundation UI, platform display calls,
storage, MIDI, or a particular product's voice structure. A product supplies
the audio buffer and owns wet/dry routing, effect order, persistence, and
automation policy.

The initial API should use fixed-point arithmetic appropriate for the FM-1
target. Floating-point math, unbounded loops, target-unsafe wide division, and
hidden allocation are not acceptable in the audio callback.

## Candidate modules

Initial candidates, in order of confidence:

1. Bit Crusher — NRDLR prototype.
2. Germanium OD — BoarO prototype.
3. Bass Balls-style twin-filter effect — BoarO prototype.
4. Additional effects only after a product demonstrates a clear need.

An effect should be extracted only when at least two products need the same
behavior, or when Laboratory testing shows that the module is sufficiently
stable to become a shared reference implementation.

## Testing strategy

Every module should have deterministic host tests using fixed input signals:

- impulse;
- silence;
- constant/DC input;
- sine waves at several frequencies;
- saw, square, and triangle signals when relevant.

Tests should cover bypass identity, finite output, bounded peaks, parameter
endpoints, reset behavior, and no unexpected DC or runaway feedback. The
module should also report enough evidence for the Laboratory to display input
and output peak/RMS measurements.

The Laboratory is the preferred hardware tuning environment. It can check an
effect out of the library temporarily by pinning a branch or commit without
adding that effect to Foundation's normal build.

## Versioning and integration

Products must pin an exact Effects Library commit or release tag. They must
not build against the library's moving `main` branch. A product workflow
should record:

- the library revision;
- the Foundation revision;
- the selected effect modules;
- the resulting resource-budget report.

Experimental work may use an `fx-lab` branch in the product or library. Once
an effect is accepted, the product should consume a tagged library revision
and retain its own integration tests.

## Non-goals

The library is not:

- a universal preset or parameter-mapping system;
- a replacement for Foundation's FX page shell;
- a collection of unvalidated circuit guesses;
- a guarantee that two products will expose identical controls;
- a place for product-specific UI or release metadata.

## Open decisions

- Final repository name and ownership.
- Whether modules are header-only or use separate `.c` sources.
- Whether the first release contains only one proven module or several.
- Exact block-processing and stereo conventions.
- How Laboratory records reference recordings and measured circuit data.
