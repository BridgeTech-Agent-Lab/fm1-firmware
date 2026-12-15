# BoarO FM-1 Firmware Project Post-Mortem

## Summary

The BoarO project produced a useful host prototype, a reproducible FM-1 foundation build, BoarO source integration, and a working GitHub-based agent workflow. It did not produce a verified BoarO firmware package or reach hardware testing.

The project was abandoned after approximately $80 of agent usage because the target build procedure and dependencies were not independently validated before implementation work began. The main process failure was allowing iterative CI troubleshooting to replace a complete technical feasibility check.

No hardware was flashed, no stock firmware backups were altered, and no production release was made.

## Intended outcome

Build and validate a custom M-VAVE FM-1 firmware named BoarO, initially based on a Taurus/Toro-style mono synthesizer concept, then prepare it for a controlled hardware smoke test.

## What was completed

- Agent team, roles, permissions, GitHub connections, and sandbox practices were established.
- A host-side BoarO prototype was created and tested.
- The pinned Linux `fm1-base` foundation build succeeded in GitHub Actions.
- A minimal BoarO application was integrated into the `fm1-base` template tree.
- Target-only math dependencies were adapted for the FM-1 environment.
- GitHub Actions workflows, pull requests, artifact handling, and review gates were exercised.
- A Windows GitHub Actions experiment and a Linux foundation-build experiment were documented.
- The project repository retained the source, CI history, reports, and unsuccessful workflow evidence.

## What was not completed

- No verified BoarO target firmware build.
- No BoarO `.fwsc` package.
- No BoarO package SHA-256 or confirmed write regions.
- No complete target-build dependency verification.
- No hardware smoke test.
- No Angry/Evil production presets or final release package.

## Important technical distinction

The successful `fm1-base` artifact was a valid foundation artifact, but it was not BoarO firmware. Its metadata identified it as the `fm1-base` template. It should never have been treated as evidence that the BoarO target build was complete.

## Key failure sequence

### 1. Host success was treated as stronger evidence than it was

The host prototype and host tests passed. That proved the sound-design logic could run in a host environment, but it did not prove that the same code could compile against the FM-1 target SDK, runtime, linker, or packaging format.

### 2. The target foundation was not validated first

Before implementing BoarO against the target, the following should have been independently verified:

- Complete `fm1-base` source with submodules.
- Target BSP and loader sources.
- Target compiler and headers.
- Target math/runtime support.
- Complete AC79 SDK.
- Linker configuration.
- Firmware-only packaging.
- Reproducible target artifact generation.

Instead, implementation and CI integration proceeded while several of these prerequisites were still assumptions.

### 3. Windows toolchain experiment

The `fm1_open` Windows workflow attempted to download JieLi’s Windows PI32v2 toolchain 2.5.3, verify its compiler hash, and build the unchanged official firmware. The installer did not produce the expected compiler at `C:\JL\pi32\bin\clang.exe`, so the workflow stopped before producing firmware.

This was a toolchain-reproduction experiment, not a BoarO build.

### 4. Linux workflow troubleshooting became incremental patching

Several Linux workflow attempts failed because of workflow and source-layout issues, including:

- Incorrect working-directory assumptions.
- Missing `uv` setup.
- Incomplete submodule contents.
- An invalid or unavailable SDK repository path.
- A preflight check that checked `sdk/AC79_SDK/include_lib` even though the repository had been initialized directly in `sdk`.

The final preflight correction still failed. Therefore, the exact SDK acquisition and target build path remained unverified.

## Root causes

### Process root cause

We started implementation and CI work before establishing a complete, independently reproducible target build procedure.

### Coordination root cause

The human operator was placed in the role of translating agent output, diagnosing workflow failures, and deciding the next technical fix. Agents should have performed that investigation and returned a single validated plan before execution began.

### Technical root cause

The project combined a host prototype with a target firmware ecosystem that required additional components: the FM-1 BSP, target runtime, linker/build rules, JieLi tooling, and the full AC79 SDK from Gitee. Host compatibility did not imply target compatibility.

### Interface root cause

The Agents interface made sessions difficult to monitor, interrupt, resume, and inspect. Short session windows encouraged rushed prompts and made sandbox-only deliverables risky. This increased the chance of losing context and repeating work.

## What went well

- No hardware was touched during the failed target work.
- The stock firmware and backups were preserved.
- Pull requests provided recoverable history instead of hidden local changes.
- The host prototype and foundation build are useful salvageable assets.
- GitHub Actions exposed failures more cheaply than repeated high-cost agent sessions.
- The project discovered a real architectural boundary between host development and target firmware development.

## What should have happened

The correct order was:

1. Ask Architecture and Development to identify the complete target build path.
2. Ask QA to define a clean-build acceptance test.
3. Ask Security to review source, SDK, and secret-handling boundaries.
4. Have DevOps implement one workflow only after that procedure was validated.
5. Run a cheap dependency preflight.
6. Build the unchanged official or foundation target.
7. Build a minimal target application.
8. Only then integrate BoarO.
9. Review the resulting `.fwsc` before any hardware authorization.

## Reusable lessons

- A passing host test is not a passing embedded-target test.
- A passing foundation build is not a passing product build.
- Every artifact must identify its source, product, target, commit, and hash.
- A preflight must validate the exact dependency and path used by the real build.
- CI should be designed and reviewed before it is run repeatedly.
- Agents must leave durable outputs in GitHub or a downloadable artifact before a session ends.
- The human should approve gates, not debug toolchains.
- Expensive reasoning models should be reserved for validated workflows and high-value review.
- When a prerequisite is unverified, stop before implementation rather than patching downstream errors.

## Final status

The BoarO firmware project is abandoned at the target-foundation/target-build stage.

The repository remains a useful archive and may support future work if a complete, independently validated FM-1 build procedure is established first. Any future restart should begin with a small, low-cost target-build proof of concept—not another BoarO implementation attempt.
