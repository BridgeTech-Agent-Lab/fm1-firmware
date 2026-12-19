# FM-1 native product starter

This directory is a small, copyable starting point for a new native FM-1
instrument. It is deliberately a product skeleton, not a finished voice.

The generated repository includes an MPL-2.0 `LICENSE` and a
`THIRD_PARTY_NOTICES.md` file documenting the pinned `fm1-base` platform,
recursive board support, and optional component obligations.

Use `tools/create_native_product.py` from the Foundation repository to create
a new product repository with this starter, the shared framework headers and
tests, the touch-contract checker, and a configured native CI workflow.

The generated product owns:

- `__PRODUCT_DIR__/app.c` and `__PRODUCT_DIR__/app.h`;
- `__PRODUCT_DIR__/version.h`, with a CI-generated `DEV` or release version;
- `__PRODUCT_DIR__/tests/basic.txt`;
- product metadata and any generated raster assets;
- `tools/generate_assets.py` and the shared deterministic raster generator;
- `tools/check_target_arithmetic.py`, which rejects target-unsafe wide
  division before the SDK build;
- `resource-budget.json` and `tools/check_target_budget.py`, which check the
  generated flash/RAM report and enforce the audio-callback safety contract;
- the copied `framework/` services, runtime sources, and tests;
- the native workflow under `.github/workflows/`.

The starter app intentionally enables touch input and calls the Foundation
touch wrappers in the required lifecycle hooks. Replace its silent audio and
minimal host expectations with the product's voice and controls only after
the first native package builds.

The generated workflow builds without Bluetooth (`--no-ble`). Bluetooth is an
explicit later platform choice, not an accidental dependency of a new
instrument.

The starter includes the optional timed block-render contract from
`framework/instrument.h`. Its implementation is overlaid and included in the
FM-1 unity build, so a product can use `FmInstrument` and `fm_render_block()`
without adding a second linker-specific source path.

The generated `version.h` is replaced during every CI build. Development
builds expose `PRODUCT_VERSION_LABEL` as `VERSION: DEV`; a tag such as
`__PRODUCT_SLUG__-v1.0.0` exposes `VERSION: 1.0.0`. Use that label anywhere
the product displays its version.

To add raster assets, create `docs/ui/raster-assets.json` and place source
images under `docs/ui/<product>/`. Run `tools/generate_assets.py` locally and
commit the generated headers. CI reruns the generator and fails if the
checked-in headers are stale or exceed their declared byte budgets.
