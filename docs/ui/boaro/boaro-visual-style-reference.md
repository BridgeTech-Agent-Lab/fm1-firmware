# BoarO visual style reference

## Purpose

This document records the visual direction for the BoarO Product UI before
the next graphics implementation pass.

The primary visual reference is the Behringer Toro front-panel photograph:

`/Users/jeffa/CODE/BridgeTechDynamics/FM-1/toro-front-panel.webp`

The photograph is a style and composition reference. It is not a source of
firmware artwork and should not be copied literally.

## What the Toro panel teaches us

The Toro panel feels like a coherent instrument because it uses a strong
composition rather than a collection of equal-sized controls:

- matte-black outer panel;
- gunmetal or slate-gray functional sections;
- bright white or silver structural lines;
- large framed groups for Volume, Filter, and Presets;
- labeled rails with tick marks for slider controls;
- large, visually dominant Volume and Filter controls;
- square illuminated buttons with clear active states;
- condensed, futuristic labeling;
- a dedicated logo and identity area; and
- asymmetrical grouping that follows the instrument's physical controls.

This is the quality gap identified after R60: R60 has functional graphical
elements, but its equal-sized cards do not yet form a convincing instrument
composition.

## BoarO visual language

BoarO should evoke a retro 1980s electronic instrument or arcade control
panel while remaining its own product.

### Palette

- matte black background;
- white primary labels and active controls;
- gray or gunmetal structural borders;
- dim gray inactive controls;
- optional restrained highlight color for transient state feedback.

The yellow/orange palette remains reserved for Killer Bee. BoarO should stay
primarily monochrome unless a later design decision deliberately adds an
accent color.

### Graphic motifs

Candidate motifs include:

- a stylized BoarO boar-head mark;
- a splash-screen boar emblem inspired by `🐗`, rendered as original pixel art
  rather than relying on an embedded Unicode emoji glyph;
- angular oscillator or waveform traces;
- pedal-keyboard or low-register markings;
- segmented meters and tick marks;
- inset panel borders;
- small indicator lamps;
- stepped or pixel-like geometry; and
- restrained CRT/arcade details.

These motifs should support the controls rather than become decoration that
reduces legibility.

## What we may borrow

We may borrow the Toro panel's visual grammar:

- section hierarchy;
- line weight relationships;
- framed groupings;
- control-rail treatment;
- button-state contrast;
- condensed technical labeling; and
- the idea that one or two controls visually anchor each screen.

## What must remain original

BoarO must not copy:

- Behringer or Toro branding;
- the Toro logo or boar artwork;
- the exact panel artwork;
- the exact typography or trade dress; or
- a pixel-for-pixel reproduction of the physical panel.

The BoarO logo and display composition should be original while remaining
inspired by the same era and instrument-design vocabulary.

## FM-1 implementation constraints

The firmware display is only 240×135 pixels for the current Product UI
canvas. The implementation should therefore favor crisp native primitives:

- rectangles and line-like geometry;
- small pixel-art sprites;
- segmented meters;
- compact custom symbols;
- existing foundation fonts; and
- strip-based rendering through the native `cv_*` drawing path.

Large photographic or gradient assets are not appropriate for the device UI.
A small hand-authored monochrome BoarO logo may be embedded as pixel data or
rendered from compact drawing primitives.

## Next deliverable

The next graphics task is to redesign
`docs/ui/boaro/screen-1-performance.svg` as a 240×135 art-direction mockup.
It should preserve the established control mapping while introducing:

- a coherent framed instrument composition;
- a BoarO identity/logo area;
- grouped Tune, Beat, Glide, and Big Filter controls;
- a visually dominant Big Filter treatment;
- a clear preset-name treatment; and
- Toro-inspired rails, ticks, and button grouping.

After that mockup is approved, the firmware will receive a second native
graphics pass based on the approved composition. Screens 2 and 3 will then
inherit the same visual system.
