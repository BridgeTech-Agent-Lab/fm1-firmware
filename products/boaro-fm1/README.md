# BoarO native product skeleton

This directory is the first native BoarO product layer built from the frozen
FM-1 Native Instrument Foundation. It currently preserves the Foundation
probe voice and control behavior while establishing BoarO-specific identity,
metadata, workflow, and host-test boundaries.

It is intentionally not the completed BoarO instrument. The first controller
mapping increment establishes Page 1/Page 2 labels, preset-button state,
Glide, Decay, and performance Octave state. The current synthesis increment
provides two band-limited oscillators, a B interval, A/B mix, a lightweight
mapped filter, and mapped loudness attack, sustain, and decay. The provisional
Toro, Tuba, and Bass fixed states now recall stored control values while
Variable edits are retained separately. Taurus style modeling, filter-envelope
behavior, and final synthesis behavior will be added in later increments.
Page encoder values are currently bounded to 128
positions: bipolar controls use -64…63, while ordinary parameter controls use
0…127 before they are mapped into DSP ranges. The low-pass cutoff starts at
127 (fully open), the amplitude sustain target follows held notes, and new
gates restart the attack with an extended Decay release range. The UI shows
live Gate state separately from the Glide and Decay flags.

The next diagnostic candidate visibly identifies itself as `BOARO R31` and
shows live A/B envelope levels and stage so a hardware test can verify the
running package and envelope state before evaluating its sound. R31 carries
the provisional Toro, Tuba, and Bass fixed states, Variable-state retention,
and fixed-mode encoder locking, and adds fixed-control display states and a compact
Taurus-style pedal keyboard view while notes are held. The developer UI also
uses `FX + HOME` to toggle Variable pages. R31 captures whether `EDIT` was held
during boot and displays a `DEV` badge when Developer UI mode is selected.
Normal boot renders Product Screen 1; the remaining Product UI screens are
subsequent increments. It remains a host-build candidate until its artifact is
reviewed.

The conceptual Product UI wireframes are in
[`docs/ui/boaro/`](../../docs/ui/boaro/). They define three approximate screens:
Performance, Volume, and Filter. They are placement references for the next
UI implementation phase, not final pixel dimensions.

The application source begins as a product snapshot of `foundation/`. Future
changes must keep Foundation regression coverage and should be deliberate
about whether behavior belongs in the reusable foundation or in BoarO.
