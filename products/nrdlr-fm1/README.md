# NRDLR / The Nerdler

NRDLR is the first native FM-1 drone-synth prototype built on the reusable
Foundation services. It turns a moving mathematical field into a mono drone:
each active part accumulates phase, selects a bounded trigonometric waveform,
and contributes to the output while the keybed remains unused for pitch input.

The keybed is deliberately not a pitch source. Its LEDs are used as a visual
wave. A single illuminated key travels
back and forth with the field position, so the light show follows the drone's
clock rather than a played note.

The PLAY/STOP indicator is green while the drone is idle and red while it is
running.

## Provisional FM-1 mapping

The mapping is intentionally documented here so it can be revised after the
first hardware listening pass:

| FM-1 control | NRDLR parameter |
| --- | --- |
| SELECT | Field (0–7) |
| K1 | Spread (0–100%) |
| K2 | Motion / Clock (0.05–12000 Hz, exponential) |
| K3 | Root (80–8000 Hz) |
| K4 | Trig Variation (0–100%) |
| ALGO | Trig Function (sine, cosine, bounded tangent, mixed) |
| PRESET | Shape (−1…+1) |
| OCT− / OCT+ | Parts down / up (1–8) |
| PLAY/STOP | Start / stop |
| SAVE | Hold / release parameter updates |
| HOME | Reset defaults |
| long PLAY/STOP | Panic |

This is a native prototype, not a finished public release. The first CI
candidate is for host and hardware validation of the engine, controls, display,
and LED wave before any product UI or release packaging is attempted.

The five continuous performer controls use 7-bit logical resolution (127
steps, with Shape signed). The firmware expands those steps back into the
high-resolution audio ranges internally. This keeps the full encoder travel
within a few turns while retaining the engine's fixed-point precision.
