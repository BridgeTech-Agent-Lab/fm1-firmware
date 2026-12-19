# MIDI CC Allocation Policy

This document records the MIDI Control Change findings used by Foundation and
its products. It is a design policy, not a replacement for the official MIDI
specifications. Research checked 2026-12-19.

## The short answer

MIDI does not have a General MIDI-style universal map for arbitrary synthesizer
parameters such as oscillator shape, mathematical field, spread, or LFO rate.
General MIDI and GM2 standardize a useful set of common performance and sound
controllers, but manufacturers still define product-specific parameter maps.

NRDLR's current CC 20–26 map is therefore valid as a documented product
profile, but those numbers do not have universal meanings:

| CC | NRDLR parameter |
|---:|---|
| 20 | Field |
| 21 | Trig function |
| 22 | Shape |
| 23 | Spread |
| 24 | Motion |
| 25 | Root |
| 26 | Trig variation |

CC 20–31 are currently listed by the MIDI Association as undefined 7-bit
controllers. They are not reserved channel-mode messages, which makes them a
reasonable compact private block, but the MIDI Association could assign future
meaning to currently undefined numbers. A product must always publish its map.

## Standard ranges and families

The MIDI Association's MIDI 1.0 table gives these broad families:

| Range | Meaning | Foundation policy |
|---|---|---|
| 0–15 | Bank, performance, volume, pan, expression, and effect controls | Use only when the product has that same semantic meaning |
| 16–19 | General Purpose Controllers 1–4 | Suitable for arbitrary product parameters when a general-purpose profile is preferred |
| 20–31 | Currently undefined MSB controllers | Suitable for a documented compact product-private block |
| 32–63 | LSB companions for 0–31 | Reserve as optional high-resolution companions; do not treat them as unrelated controls |
| 64–69 | Pedals and hold/legato switches | Preserve their standard switch semantics |
| 70–79 | Sound Controllers 1–10 | Good candidates for timbre, attack, release, brightness, decay, or vibrato when those meanings fit |
| 80–83 | General Purpose Controllers 5–8 | Suitable for additional general-purpose product parameters |
| 84 | Portamento Control | Preserve its standard meaning when implemented |
| 91–95 | Effects depth/send family | Use for effect send/depth semantics, not arbitrary effect algorithm parameters |
| 96–101 | Data increment/decrement, NRPN, and RPN selection | Do not consume as ordinary one-message product controls |
| 102–119 | Currently undefined controllers | Possible private space, but less compactly conventional than 20–31 |
| 120–127 | Channel Mode Messages | Never use for product parameters |

The 0–31 controls have corresponding LSB controls at 32–63. A future product
that needs more than 128 steps can define an MSB/LSB pair, but the receiver and
controller must agree on the 14-bit assembly and update timing. Foundation's
current shared CC helper intentionally handles absolute 7-bit values only.

## What “universal” means in practice

There are three different compatibility goals:

1. **Universal semantic compatibility.** Use a standard meaning such as CC 1
   for modulation, CC 7 for channel volume, CC 10 for pan, CC 11 for
   expression, CC 71 for timbre/resonance-like control, CC 72 for release, CC
   73 for attack, CC 74 for brightness/cutoff, or CC 75 for decay. This is
   valuable when the product parameter genuinely matches the established
   meaning.
2. **General-purpose controller compatibility.** Use CC 16–19 or 80–83 and
   publish which product parameter each one controls. This communicates that
   the destination is assignable rather than claiming a false universal
   meaning.
3. **Product-profile compatibility.** Use a contiguous private block such as
   NRDLR's CC 20–26. This is easiest to configure on a Pyramid or Faderfox,
   easiest to document, and least likely to collide with common performance
   controls. It is not plug-and-play across unrelated instruments.

No CC choice makes an arbitrary parameter universally self-describing. A
controller still needs a device-specific template, manual, MIDI chart, or
future discovery mechanism.

## Recommendation for our products

- Keep NRDLR's CC 20–26 mapping for now. Its controls do not map cleanly to
  the fixed meanings of volume, pan, brightness, attack, or release, and the
  contiguous block is practical for Pyramid and Faderfox templates.
- Reserve CC 16–19 and 80–83 as a possible Foundation general-purpose profile
  for products that want recognizable “GPC” slots rather than a private block.
- Use standard semantic CCs when a future product has a true match. For
  example, a filter cutoff should prefer CC 74, an envelope attack CC 73, and
  an envelope release CC 72 rather than inventing private numbers.
- Use CC 1 for broad performance modulation only when the destination is a
  modulation amount or macro, not as a claim that every product's LFO rate is
  CC 1.
- Keep LFO rate, waveform, delay, retrigger, and effect algorithm parameters
  product-owned unless a product profile explicitly documents them.
- Keep effect send/depth controls separate from effect-specific parameters.
  CC 91–95 describe standardized effect-depth semantics; they do not define
  how a bit crusher, Bass Balls model, or Germanium overdrive must work.
- Do not allocate 120–127, 96–101, or bank/data-entry controls to ordinary
  product parameters. Foundation already excludes 120–127 from its shared
  CC route helper.
- Treat incoming CC as absolute 0–127 values by default, filter by the
  selected MIDI channel, apply changes immediately, and document whether a
  product supports reset, pickup, smoothing, or high-resolution pairs.

## Reset, panic, and channel behavior

CC 120 is All Sound Off, CC 121 is Reset All Controllers, and CC 123 is All
Notes Off. CC 124–127 are additional channel-mode messages. These are not
ordinary sound parameters and must remain available for safety and transport
behavior.

Control Change messages are channel messages: the receiver should apply them
only on the selected MIDI channel unless the product deliberately offers an
omni mode. A product's MIDI chart should state its default channel and whether
channel selection changes both notes and CC messages.

## Future policy

For each new product, choose the smallest suitable allocation class:

1. standard semantic CC, if the meaning truly matches;
2. Foundation GPC profile, if the control is arbitrary but intended to be
   reusable across products; or
3. product-private block, if the controls are distinctive to that instrument.

The release documentation should list decimal CC number, parameter name,
value direction, range conversion, channel behavior, and whether the control
is absolute, switch-like, relative, or high-resolution.

## Sources

- [MIDI 1.0 Control Change Messages](https://midi.org/midi-1-0-control-change-messages)
- [Summary of MIDI 1.0 Messages](https://midi.org/summary-of-midi-1-0-messages)
- [About MIDI, Part 3: MIDI Messages](https://midi.org/about-midi-part-3midi-messages)
- [General MIDI 2](https://midi.org/general-midi-2)
- [Sound Controller Defaults (Revised)](https://midi.org/sound-controller-defaults-revised)
