# BoarO external MIDI low-register restriction

## Decision

BoarO accepts external MIDI note-on and note-off messages only for MIDI notes
`17..55`, inclusive.

This is the union of the two user-facing performance ranges:

- LOW: `17..43`
- HIGH: `29..55`

The MIDI restriction is fixed and does not change when the user selects LOW or
HIGH. A controller can therefore address either supported performance range,
but cannot turn BoarO into a full-range piano voice by sending notes above 55
or below 17.

Out-of-range note messages are ignored, including their note-offs. MIDI channel
selection remains unchanged, and channel-wide panic messages (CC 123 and CC
120) still apply regardless of note range.

The FM-1 touch keybed keeps its existing LOW/HIGH behavior. This restriction is
only for external MIDI input.

## Test boundary

The host fixture checks both accepted boundaries (`17`, `55`) and rejected
neighbors (`16`, `56`). Hardware validation should repeat those four notes over
USB/TRS MIDI, then verify that CC 123 and PLAY/STOP panic still clear any
accepted stuck notes.
