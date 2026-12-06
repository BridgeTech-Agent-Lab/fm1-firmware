# fm1-base clean build

This repository now has a Linux GitHub Actions workflow that builds the unchanged fm1-base template from the pinned upstream revision `4860f8cd8ae671a8f69cccf279fbc1c2dc475680`.

Workflow: `.github/workflows/fm1-base-clean-build.yml`

What it does:

- Checks out `charlesvestal/fm1-base` recursively at the pinned revision.
- Runs `uv sync --frozen --group extras` from the fm1-base checkout.
- Uses `tools/setup_toolchain.sh --only jieli,ac79-sdk,node` from the fm1-base checkout.
- Builds the template with `.venv/bin/python tools/build.py template --no-ble`.
- Runs the upstream host tests with `tests/run_tests.sh`.
- Uploads build outputs on success: `.fwsc`, logs, `firmware.json`, and any SHA-256 files found under `template/build/`.

The workflow intentionally does not manually fetch any Jieli SDK repository. It relies on fm1-base's own setup script and lock file for pinned dependencies.