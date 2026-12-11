# BoarO research: Taurus/TORO loudness envelope

Status: implemented and hardware-confirmed in BoarO R21; broader product
validation remains pending

Date: 2026-12-11

This record captures the envelope research that follows the first BoarO
hardware tests. It separates published target behavior from our clean-room
implementation decision. It does not claim that the current firmware already
implements the behavior described here.

## Target behavior established by documentation

The Taurus 205A and Behringer TORO expose three loudness controls:

- Attack
- Sustain Level
- Decay

They also provide a separate Decay foot/button switch. This is an ASD-style
loudness contour rather than a conventional four-knob ADSR.

The published TORO guide describes the following ranges and functions:

- Attack: approximately 5–560 ms
- Sustain Level: held loudness level
- Decay: approximately 50 ms–2.8 s
- Decay switch: enables or disables the decaying release behavior

The Taurus manual describes the same operating model: Attack controls the
onset, Sustain Level controls the loudness while the note is held, and Decay
controls how the sound dies after release when the Decay switch is enabled.
With Decay disabled, release is immediate.

Sources:

- [Behringer TORO Quick Start Guide](https://www.manualowl.com/m/Behringer/TORO/Manual/701689?page=11)
- [Moog Taurus Model 205A Owner’s and Service Manual](https://static1.squarespace.com/static/5b8ede67f8370ad56d7d0d50/t/61ba6d5c48451242d52a8f14/1639607652978/Moog%2BTaurus%2BModel%2B205A%2BOwners%2B%26%2BService%2BManual.pdf)

## Agreed BoarO state machine

```text
IDLE
  │ first note pressed
  ▼
ATTACK
  │ reaches Sustain Level
  ▼
SUSTAIN
  │ all notes released + Decay OFF + Decay=0
  ├──────────────────────────────► IDLE
  │
  │ all notes released + Decay OFF + Decay>0
  ├──────────────────────────────► DECAY_RELEASE (short range)
  │
  │ all notes released + Decay ON
  ▼
DECAY_RELEASE
  │ reaches zero
  ▼
IDLE
```

The initial implementation will use these rules:

1. A gate transition from off to on starts Attack from zero.
2. Attack rises toward the selected Sustain Level.
3. Sustain holds while at least one note remains held.
4. With Decay OFF and the Decay control at zero, releasing the final held note
   closes the VCA promptly.
5. With Decay OFF and the Decay control above zero, releasing the final held
   note enters `DECAY_RELEASE` using a deliberately short range.
6. With Decay ON, releasing the final held note enters `DECAY_RELEASE` using
   the full range.
7. `DECAY_RELEASE` moves the VCA level to zero at the selected Decay rate.
8. A new note after the gate has closed starts a fresh Attack.
9. A new note while another note remains held is initially treated as legato;
   it does not retrigger the envelope.

This is deliberately not a standard ADSR. The target does not expose a
separate held-note Decay stage or a separate Release knob. A conventional
ADSR would add a peak, a fall from that peak to Sustain while the gate remains
high, and a separate Release stage. That would be a different design choice.

## Parameter mapping

The FM-1 controls use 128 positions for ordinary parameters:

| Control | UI range | Target behavior |
| --- | ---: | --- |
| Attack | 0–127 | approximately 5–560 ms, low to high |
| Sustain | 0–127 | VCA level, silence to full level |
| Decay | 0–127 | approximately 50 ms–2.8 s, short to long |
| SAVE / Decay button | on/off | immediate release versus decaying release |

The exact curve from an encoder position to time will be nonlinear or
otherwise shaped as needed to make the useful musical range easy to control.
The published endpoints are the behavioral targets; the intermediate curve
will be validated by listening tests and host measurements.

## Why the first implementation was misleading

The first envelope implementation stored the three control values and applied
an amplitude multiplier, but it did not represent explicit envelope stages.
In particular:

- Attack moved directly toward the Sustain target.
- There was no explicit `DECAY_RELEASE` state.
- The Decay button changed a UI flag without selecting the release behavior.
- Envelope tests checked parameter state more directly than they checked the
  audio envelope over time.

That explains why Sustain could be heard as attenuation while Attack and
Decay did not reliably sound like Taurus-style articulation.

## Implementation and tests

The envelope increment adds an explicit stage field and host tests that measure
stage transitions over simulated time. Tests prove or are intended to prove:

- Attack rises after a fresh gate.
- Attack time changes measurably with the Attack control.
- Sustain changes the held VCA level.
- Decay OFF at zero reaches silence promptly after final note-off.
- Decay OFF above zero produces a short measurable release tail.
- Decay ON produces a measurable release tail.
- Higher Decay values produce longer release times.
- Repeated notes after full release restart from zero.
- Legato note changes do not unexpectedly retrigger the envelope.

The current implementation adds the explicit stage field and these host tests;
the resulting package still requires hardware listening validation.

Following hardware listening evidence, the next correction applies the same
VCA gain explicitly to both oscillator branches before their mix contribution
is combined. This is a diagnostic-oriented implementation choice intended to
make the shared amplitude contour unambiguous on the target. It also refines
Decay OFF so a zero Decay control is immediate while a nonzero control retains
a short tail; Decay ON retains the full release range.

After hardware testing showed that B-only release still behaved like a gate,
the implementation gives each oscillator an explicit VCA envelope level. The
two levels are driven by the same ASD state and parameters, but B now has its
own release-applied gain rather than relying on a single shared value at the
mix boundary. The target diagnostic correction also isolates the filtered A
and B branches before their independent VCAs and final mix, so the B-only
signal cannot bypass its release gain through a shared filter/output state.

R21 exposed the remaining phase-lifecycle defect. On final note-off,
`refresh_pitch()` was setting oscillator B's phase increment to zero while
preserving oscillator A's increment. B's envelope therefore fell visibly but
multiplied a frozen waveform phase. R21 retains both phase increments through
release. The identified FM-1 now produces the expected audible B-only release
tail with Decay enabled. The full decision record is in
[`boaro-r21-release-fix.md`](decisions/boaro-r21-release-fix.md).

The filter contour is a separate future envelope. The Taurus documentation
describes independent contour amount, contour attack, and contour decay
controls for dynamic filter movement; those controls should not be conflated
with the loudness state machine.

## Hardware identity cue

Because package filenames and installer labels can remain identical across
iterations, each diagnostic candidate should display a unique visible build
identifier. The next candidate displays `BOARO R28` in the upper-left UI and
shows live A/B envelope levels and the current stage. While a note is held it
also shows a compact Taurus-style pedal keyboard; fixed-mode controls are dimmed
when they do not affect the selected sound. In Variable mode, the developer
`FX + HOME` chord toggles between Page 1 and Page 2 without changing Glide.
Holding `EDIT` during boot selects the Developer UI and displays a `DEV` badge.
The
operator must confirm that identifier after reboot before reporting audio
behavior; a different identifier means the wrong package is running.

## Clean-room boundary

This research uses public manuals and authorized behavioral observations. It
does not reproduce proprietary source code, confidential schematics, or
implementation details. The state machine is a behavioral model chosen to
match documented controls and audible behavior.
