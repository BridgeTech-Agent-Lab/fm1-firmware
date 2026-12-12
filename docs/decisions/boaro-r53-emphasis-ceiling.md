# BoarO R53 resonance ceiling experiment

## Observation

R52's shared-filter topology substantially improved the 50/50 oscillator
case. Hardware testing still found aliasing at the extreme setting: visible
Emphasis `127` with low Cutoff and high Big Filter, and also with lower Big
Filter at a wider Cutoff range. The instrument now has useful self-oscillation,
so preserving the full R52 feedback ceiling is not necessary.

## Change

R53 keeps the shared-filter signal path and maps the visible Emphasis range to
a lower effective DSP range:

```text
effective_emphasis = visible_emphasis * 104 / 127
```

At visible Emphasis `127`, expected feedback telemetry is `351560`, compared
with R52's `415040`.

## Validation

Host validation keeps the A-only, 50/50, and B-only mix probe. Hardware review
should repeat the difficult edge cases:

- visible Emphasis `127`, Big Filter `90–127`, Cutoff below `35`;
- visible Emphasis `127`, Big Filter `10`, Cutoff below `60`;
- representative low, middle, and high notes at A-only, 50/50, and B-only.

This is a resonance compromise hypothesis, not an acceptance result. No
hardware flash is authorized by the source change itself.
