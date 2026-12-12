# BoarO visual style reference

## Purpose

This document records the approved visual direction for the BoarO Product UI
before the next firmware graphics implementation pass.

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
- a grayscale 18×14 pixel boar profile derived from `🐗` for the Product UI;
- a full-color left-facing boar image for the white splash-screen mockup;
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

The FM-1's active firmware display is 240×240 pixels. The implementation
should therefore use the full square canvas while favoring crisp, readable
retro graphics:

- rectangles and line-like geometry;
- small pixel-art sprites;
- segmented meters;
- compact custom symbols;
- existing foundation fonts; and
- strip-based rendering through the native `cv_*` drawing path when memory or
  transfer timing requires it; the full-frame canvas is now available.

Large photographic or gradient assets are not appropriate for the device UI.
A small hand-authored monochrome BoarO logo may be embedded as pixel data or
rendered from compact drawing primitives. The full-color image is currently
approved only for splash-screen review; the eventual firmware splash should
use an FM-1-appropriate raster or native primitive representation.

## Approved mockup set

The approved art-direction set is:

- `screen-0-splash-mockup.svg` — full-color boar splash on white with a
  Medieval `BOARO` wordmark;
- `screen-1-performance-mockup.svg` — framed performance controls and the
  grayscale pixel boar identity;
- `screen-2-volume-mockup.svg` — five vertical sliders with the `VOLUME`
  grouping under Attack, Sustain, and Decay; and
- `screen-3-filter-mockup.svg` — five vertical filter sliders with the
  downward-facing `FILTER / CONTOUR` brace above them.

The current approved 240×240 set is:

- `screen-1-performance-240.svg` — performance controls with a lower
  pedalboard and active-note area;
- `screen-2-volume-240.svg` — volume controls with a lower envelope monitor;
- `screen-3-filter-240.svg` — filter controls with a lower VCF response
  monitor.

The original `screen-1-performance.svg`, `screen-2-volume.svg`, and
`screen-3-filter.svg` files remain source wireframes. The approved mockups use
the `-mockup.svg` suffix so later visual revisions do not clobber the source
references.

The mockup wordmark is rendered from Unifraktur Cook. The repository includes
the font and its license record in this directory; the upstream source is
https://github.com/cyrealtype/UnifracturCook. The font and the full-color
splash image are currently design-review assets only and are not yet part of a
firmware build.

The implementation deliverable is now raster/native integration of the
approved 240×240 screens, with live control overlays and host review before
controlled hardware validation. The deterministic conversion is maintained by
`tools/generate_boaro_ui_assets.py`; it quantizes the approved PNGs to the
small monochrome palette and emits the generated C header consumed by the
BoarO product build.
