# fm1-base Linux build

This repository now includes `.github/workflows/fm1-base-build.yml`, a GitHub Actions workflow that reproduces the documented `fm1-base` build path on an Ubuntu runner.

## Pinned source

- `fm1-base` revision: `4860f8cd8ae671a8f69cccf279fbc1c2dc475680`
- Upstream repository: `https://github.com/charlesvestal/fm1-base`
- Build target: `template`
- Checkout directory in the workflow: `fm1-base`

## Build flow

The workflow uses the documented Linux toolchain setup from `fm1-base` inside its own checkout directory:

1. `actions/checkout` of `charlesvestal/fm1-base` into `fm1-base`
2. `tools/setup_toolchain.sh --only jieli,ac79-sdk,node,python,osv-scanner` from `fm1-base`
3. `.venv/bin/python tools/build.py template` from `fm1-base`
4. `tests/run_tests.sh` from `fm1-base`

The workflow records the source revision, checkout directory, and resulting `.fwsc` SHA-256 in the GitHub Actions step summary. It uploads the generated `.fwsc` and its SHA-256 file only after a successful build.

## Constraints

- Builds the unchanged `template` application; no BoarO code is modified.
- Runs on a GitHub-hosted Ubuntu runner.
- Uses the pinned Linux toolchain and SDK inputs fetched during the workflow run.
- Runs the included host and simulator tests from `tests/run_tests.sh`.
- Does not access or flash hardware.
- Does not use M-Flasher.
- Does not modify `main`.
