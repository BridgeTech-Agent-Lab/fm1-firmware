# BoarO enhanced Product UI backgrounds

The approved enhanced screen artwork lives in
`docs/ui/boaro/enhanced-screens/` as square RGB source images. They are
1254×1254 presentation masters, not firmware-sized assets.

For the FM-1 they are reduced to 240×240 and stored as the product sources:

- `products/boaro-fm1/ui/screen-1-performance-240.png`
- `products/boaro-fm1/ui/screen-2-volume-240.png`
- `products/boaro-fm1/ui/screen-3-filter-240.png`

`tools/generate_boaro_ui_assets.py` maps those sources into BoarO’s fixed
ten-color palette and emits `boaro_ui_assets.h`. The firmware then overlays
the live preset, controls, notes, pedal range, waveform, envelope, and VCF
data at the established 240×240 coordinates.

The enhanced backgrounds were checked against those overlay coordinates before
integration. Their richer gradients intentionally become restrained metallic
shading after palette reduction; this keeps the display artwork compatible
with the existing decoder and bounded flash budget.
