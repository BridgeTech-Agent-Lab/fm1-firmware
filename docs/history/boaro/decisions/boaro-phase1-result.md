# BoarO Phase 1 feasibility decision

**5 December 2026 · Recommendation: approve a host-only Phase 2.** The team built the same reusable event dispatcher for a Linux host and the candidate AC791N processor. Two clean host builds produced byte-identical executables and audio. The host voice demonstrates that overlapping notes, live Filter and MASTER can be exercised and tested before selecting an FM-1 SDK. Circuit fidelity, physical usability and device fit remain open.

**Phase 1 delivery is complete for sponsor review.** The deliverable is source, tests, build instructions and this decision record. The branch targets `main` in `BridgeTech-Agent-Lab/fm1-firmware` from base `eab82b82e56a560c6d7ec0cae0aa1bdeaeca968e`. The authorized stop is an open PR. Hardware access, product firmware, deployment and release belong to later decisions. [Phase 1 authorization](boaro-cto-feasibility.md)

## What was verified

| Check | Observed result |
| --- | --- |
| Pinned host build | Two clean source directories in the digest-pinned Linux/amd64 GCC 12.2.0 userland passed `make BUILD=build/reference all test probe`. The test executables, render executables and WAVs were byte-identical across directories. The userland was extracted from verified OCI layers and run via chroot in this session. The README supplies the equivalent Docker command. |
| Framework and voice | All six C test groups passed on the pinned and native hosts. The second test instrument observes exact event offsets and ordering at ties. Invalid batches leave state and output intact. Replaying with different block boundaries gives identical samples. Overlapping and repeated keys fall back and release to silence. Full 128-key sweeps stay finite and bounded at 8 and 96 kHz, with maximum emphasis and both Filter endpoints. |
| Signal checks | On the 48 kHz synthetic A4 fixture, the period estimate was 440.37 Hz (440 Hz ±2% acceptance). The ratio of bright to dark normalized first-difference energy was 101.83 (minimum 1.5). MASTER at zero muted every sample. These thresholds track regressions in this voice. |
| End-to-end rendering | The probe emitted 24,000 mono PCM16 frames at 48 kHz. Float peak was 0.233384 and RMS 0.092020. Independent PCM readback checked the header, leading silence, a sounding interval and the final silent tail. WAV SHA-256 was `21b6a30c3e4e7503034b27ec0f89aaffafac7bc24a72cc3454ff2e05e7ce9a7f`. Native and pinned builds matched. |
| Memory access and undefined behavior | Native `make sanitize` passed all six test groups and rendered the fixture with AddressSanitizer and UndefinedBehaviorSanitizer enabled. |
| Target compiler | PI32V2 LLVM 23.1.6-2 compiled the actual framework with `-mcpu=ac791n`. Online and cached builds yielded a relocatable PI32V2 object exporting `fm_render_block`, SHA-256 `8b2f934e6206a7ac43068a25a7ef0aa55893169a5663d6e8b47e56f87bac8406`. The script passed shell syntax checking and rejected a bad archive before extraction. |

Run the [host build and probe](../../README.md) and the [target compiler check](../target-foundations.md) from the checkout root. All acceptance inputs are team-authored events. Existing owner WAVs remain optional reference material and played no part in these results.

## Decisions, risks and owners

| Decision or open question | Status, consequence and owner |
| --- | --- |
| Reuse across instruments | **Adopt for host development.** Architecture owns v1 event IDs, units and block semantics. A second instrument can implement the two callbacks and supply its own parameter table. Product state and DSP stay local to each instrument. [Extension guide](../architecture.md) |
| Basis for a playable voice | **Advance as a hypothesis.** Development owns a two-saw probe with one amplitude ramp and a bounded four-stage low-pass. Filter contour, glide law, retrigger, the three distinct fixed voicings, Variable retention, pickup, aliasing and audible fidelity need further work. Provisional gain, detune and note priority are original engineering choices. |
| Control map | **Paper result pending.** Fixed recall opening page 2 remains a proposal. UX and QA own the paper record for Filter access, SAVE/Decay feedback and return to edited Variable. The earlier validation allocation is separate. A binding needs evidence and explicit approval before becoming a product default. |
| SDK and target resources | **Board foundation deferred.** Architecture and Security compared FM1 Open, Felucca, fm1-base and Dinghy. Shortlist fm1-base for evaluation. Device math, ABI, audio scheduling and licensing require verification. For the candidate compiler, `sizeof(Boaro)` was 760 bytes and `sizeof(FmEvent)` 16 bytes, measured by compiling sized arrays and inspecting their symbols. One 1,024-float block and 128 events would bring those three allocations to 6,904 bytes. Stack, SDK, I/O queues and other buffers are additional. Actual RAM, flash and timing margins await a board. |
| Compatibility, rights and recovery | **No supported hardware variant yet.** A separately authorized bench must establish board and flash ID, verified stock backup, preserved bootloader, power-cycle persistence and return to stock. Security owns dependency and redistribution review. QA owns timing, headroom, latency, persistence and recovery evidence. [Bench gates](boaro-cto-feasibility.md) |

## Delivery status and allocation

Architecture and Security owned the target toolchain and foundation comparison (1.0 planned person-day). Development owned the framework and DSP probe (1.25). QA and Data owned deterministic fixtures and measurements (0.8). Technical Writer owned the maintainer guide (0.4). The CTO owned build integration, independent verification and sponsor review (1.0). That totals **4.45 planned person-days** with 0.55 held in reserve under the five-day cap.

Incremental external cash incurred was **$0**. The approved agent-use ceiling was **$50**. Actual billed agent usage is unavailable in this session and awaits reconciliation against the provider's statement. The previously reported $2.92 was from the earlier CTO decision session. It is separate from this phase. Technical delivery has no outstanding Phase 1 blocker. Sponsor authorization is the dependency for Phase 2.

## Next sponsor vote

**Approve or hold a host-only Phase 2 for up to five new pooled person-days, $0 incremental external cash and a new $50 agent-use ceiling.** These are proposed limits. Phase 1's allocation ends at this review.

If approved, Development would build one playable mono voice with Toro, Tuba, Bass and retained Variable state (2.5 days). Architecture and UX would specify the versioned logical controls and carry forward only approved bindings (0.75). QA and Data would verify overlapping notes, recall, live Filter and MASTER across recalls, glide, contours, bounded output and pickup using original fixtures (1.25). The CTO and Technical Writer would return the results and unresolved claims to the sponsor (0.5). Exit requires deterministic state and signal tests plus a record of any indeterminate fidelity or usability claim. Fixed page-2 recall requires its own approval following the paper test. A physical bench run requires a subsequent decision.
