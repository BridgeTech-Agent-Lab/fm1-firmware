# Circuit Modeling Strategy

## Purpose

Analog circuit emulation is one of the places where firmware development can
become dominated by subjective listening, repeated builds, and uncertain
parameter adjustments. For difficult nonlinear circuits, we should define a
separate modeling phase before changing the instrument firmware.

The goal is not to ask a more capable model to write production code. The goal
is to have a dedicated modeling/research pass produce an evidence-based,
machine-readable behavioral description that the DSP implementation can use.

This strategy applies especially to:

- the ladder filter;
- Germanium Overdrive;
- Bass Balls-style twin dynamic filters;
- future nonlinear filters, distortions, envelope filters, and related analog
  circuit recreations.

## Initial handoff: gather evidence first

Before modeling begins, the project handoff must collect as much direct
evidence as possible. The model must not infer an exact circuit from a product
name alone.

The evidence package should include, when available:

- schematics, service documents, and verified circuit topology;
- bill of materials and component values;
- known component tolerances and substitutions;
- supply voltage and signal-level information;
- reference recordings at known settings;
- bypass, clean, and processed recordings;
- frequency sweeps and impulse or step responses;
- recordings for every available control at several signal levels;
- measurements of gain, headroom, noise floor, cutoff, resonance, and clipping;
- photographs or notes describing switch positions and control travel;
- the exact hardware revision used for the measurements.

Reference recordings should be accompanied by a settings sheet containing
sample rate, input note or frequency, input amplitude, control positions,
signal path, recording device, and any external equipment in the chain.

## Division of responsibility

The work should be separated into three phases:

1. **Research and modeling** — identify the topology, nonlinearities, useful
   abstractions, parameter mappings, and expected tolerances.
2. **DSP implementation** — convert the approved behavioral model into
   efficient FM-1 code and expose only the controls the product needs.
3. **Hardware validation** — compare the implementation with the real circuit
   or reference recordings and record deviations.

The expensive reasoning/modeling pass should deliver data and a specification,
not directly edit application code. This keeps subjective circuit work
reviewable and lets us iterate on curves and coefficients without rebuilding
and flashing firmware for every hypothesis.

## Required modeling deliverables

Each circuit model should produce a directory with at least:

```text
modeling/<circuit-name>/
  behavioral-spec.md
  parameter-curves.json
  golden-vectors.json
  validation-plan.md
```

`behavioral-spec.md` should explain the chosen abstraction, what evidence
supports it, what is intentionally omitted, and how each user control maps to
the model.

`parameter-curves.json` should contain deterministic lookup data or fitted
coefficients suitable for interpolation in the target DSP implementation.

`golden-vectors.json` should contain fixed inputs and expected outputs for
important operating points, including clean, nominal, extreme, and boundary
conditions.

`validation-plan.md` should define listening tests, measurement tests,
acceptable deviation, and the hardware evidence still required.

## Circuit-specific targets

### Ladder filter

The model should characterize cutoff and resonance response, resonance gain,
self-oscillation threshold, saturation behavior, envelope modulation, and
behavior near the minimum and maximum cutoff settings.

### Germanium Overdrive

The model should characterize the static nonlinear transfer curve, asymmetric
clipping, bias behavior, gain and headroom relationship, supply-voltage
influence, frequency response, and the interaction between Gain, Bias, and
Volts.

### Bass Balls-style filter

The model should characterize the envelope follower attack and release, the
response control, the relationship between the two dynamic filters, filter
frequency and Q movement, and the effect of the distortion switch. Reference
recordings should include both clean and distorted modes at several playing
levels.

## Acceptance criteria

Before implementation, the modeling report should answer:

- Which observed behaviors are essential to the musical identity?
- Which behaviors are safe to approximate?
- What is the control-to-parameter mapping?
- What are the valid and safe operating bounds?
- What data can be represented as a table, and what requires a runtime
  equation?
- What deviations are acceptable before the result is considered a failure?
- Which claims still require hardware measurements?

The firmware implementation should then be tested against the golden vectors
on the host before hardware flashing. Hardware builds should confirm the model
and tune final perceptual details, rather than discover the basic operating
range from scratch.

## Guiding principle

Better modeling reduces iteration; it does not eliminate listening. The model
provides structure, measurements, equations, tables, and explicit tolerances.
The final decision remains an informed comparison between the real reference
and the instrument being built.
