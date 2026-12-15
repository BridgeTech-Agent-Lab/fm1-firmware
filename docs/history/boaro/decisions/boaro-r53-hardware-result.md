# BoarO R53 hardware result and baseline freeze

## Decision

Freeze R53 as the current stable BoarO baseline. Do not alter its proven
shared-filter topology or resonance ceiling while implementing the next product
features. Future filter work will be tracked as R54 or later.

R53 is a strong pre-release baseline, not a claim that the extreme resonance
corner is artifact-free.

## Hardware result

The identified FM-1 was tested with the archived R53 app-only package:

- Build ID: `BOARO R53`
- Package SHA-256: `541e6f235f4c6abe4fce7ac03c976d4463f7cb185659d794fc9eeb5c0e02e7e1`
- Shared-filter topology: confirmed functional
- A-only, 50/50, and B-only audio: functional
- Self-oscillation: present and useful
- Overall filter behavior: substantially improved over R52

## Known limitation

Audible aliasing remains under extreme resonance conditions:

- Cutoff and Big Filter both at or near `0`;
- Emphasis at or near `127`;
- B-only produces the most artifact, 50/50 less, and A-only the least.

The B-only result is consistent with oscillator B contributing higher-frequency
content to the nonlinear feedback loop. It does not indicate that the mixer or
B envelope path is disconnected.

## Deferred R54 investigation

The next filter revision should begin with host measurements that hold note,
B interval, mix, Cutoff, Big Filter, and Emphasis independently constant. The
candidate techniques are:

1. Oversample only the nonlinear filter loop, with proper low-pass decimation;
2. Evaluate a more stable zero-delay/TPT ladder model;
3. Use input-dependent feedback limiting only if the first two approaches do
   not fit FM-1 resource limits.

The earlier global Emphasis reductions are not to be repeated as the first
response. R53 already retains useful self-oscillation, and further global
ceiling reductions would trade away behavior without identifying the mechanism.

No R54 implementation or hardware test is authorized by this record.
