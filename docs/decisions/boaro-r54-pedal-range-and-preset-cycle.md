# BoarO R54 pedal range and preset-cycle control

## Decision

BoarO adopts a Taurus-style bass-pedal playing range on the FM-1:

- physical keybed range: MIDI `17–43`;
- ARP/OCTAVE off: `17–43`;
- ARP/OCTAVE on: `29–55`;
- OCT- and OCT+ cycle Variable, Toro, Tuba, and Bass with wraparound.

The FM-1 has 27 keys, so the inclusive base range is 27 notes: `43 - 17 + 1`.
The direct preset actions formerly assigned to FX, SEL, ENV, and LFO are
released for future features. The existing FX+HOME developer page chord
remains reserved.

## Rationale

The FM-1 keybed is being used as a compact bass-pedal surface rather than a
general piano keyboard. A single octave transpose provides the useful higher
register without reintroducing the wide piano-style range. Cycling modes with
the adjacent OCT buttons is playable from the panel and frees four crowded
function buttons for later BoarO features.

## Implementation boundary

R54 changes the native BoarO product layer and its host fixtures. It does not
alter the frozen Foundation or the R53 filter model. MIDI note handling remains
unchanged in this increment; the pedal-range transpose applies to the FM-1
keybed path. This boundary can be revisited if hardware testing demonstrates
that external MIDI should follow the same transpose.

No hardware flash is authorized by this source change alone.
