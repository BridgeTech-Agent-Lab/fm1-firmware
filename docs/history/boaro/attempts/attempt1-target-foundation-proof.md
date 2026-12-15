# Attempt 1: target-foundation proof

This workflow is intentionally narrower than a BoarO build.

[`attempt1-target-foundation-proof.yml`](../.github/workflows/attempt1-target-foundation-proof.yml) checks out the pinned upstream `fm1-base` repository, including recursive submodules, validates [`targets/fm1-v16/profile.toml`](../targets/fm1-v16/profile.toml) against that foundation, installs its locked dependencies, installs the pinned target dependencies, builds the unchanged upstream template, runs the upstream host tests, and records the resulting target package and hashes.

It does not overlay the local `template/` directory, compile BoarO, modify the upstream source, flash hardware, or authorize a firmware release.

## Interpretation

Success establishes only that this pinned foundation can be acquired and can produce its own target artifact in a clean Linux runner. It does not establish that BoarO can build on it.

Failure should be treated as a foundation/dependency blocker. Do not patch downstream application code in response; record the exact failed acquisition, path, tool, or build step first.

The uploaded evidence should include the source and submodule revisions, toolchain lock hash, target-foundation manifest, build log, firmware manifest, package size, and package SHA-256. The profile check verifies the current bench unit's `0x856014` flash support and the documented boot, application-reference, and factory ranges. It does not authorize hardware flashing.
