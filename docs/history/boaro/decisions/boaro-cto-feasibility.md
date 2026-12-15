# BoarO CTO feasibility decision

**Recommendation — REVISE and return to the sponsor.** BoarO is a credible first instrument for the M-VAVE FM-1. One monophonic voice could serve three fixed sounds and one editable sound. The target is a circuit-accurate behavioral emulation to the extent that the reference circuits and authorized observations can be understood and modeled cleanly. Complete the paper check and evidence review within the remaining validation allocation. Defer firmware authorization until the sponsor reviews the result. Device fit and recovery require a later bench decision.

## Scope approved for review

Evaluate an original keyboard bass instrument that models the understood behavior of the owner's TORO circuitry. The Taurus 205A provides historical context. Toro, Tuba and Bass are fixed recall states. Variable retains its edited settings across recalls. A global live Filter and MASTER serve all four modes. Glide, Decay and performance Octave are visible switches. Variable base range, stored cutoff and glide time have separate meanings. The goal is fast recall and expressive control while playing. Polyphony, effects and a browser installer fall outside this estimate. Circuit accuracy remains bounded by public documentation, authorized measurements and clean-room implementation; unsupported details must be marked unknown rather than invented.

The sponsor confirmed the two corrected December 5 handoffs as authoritative. Current authorization covers this planning decision and its documentation PR. The prior validation allocation covers reference work and the paper task. [BoarO-Research-Report.md, §§1, 5–8, 16](https://drive.google.com/file/d/1oWLqvPrboAzUtcq5u4UGqs4bE4RTsDzN/view) · [BoarO-TORO-validation-plan.md, §§1, 5–7](https://drive.google.com/file/d/1YCyoFS9Nnn-ZVKKzKGV7zA0By8F7G7G6/view)

## Evidence and uncertainty

| Class | Finding and decision consequence |
| --- | --- |
| Confirmed facts | The WAVs are preset/reference recordings made through the TORO interface. They provide useful evidence of the audible results of the Toro, Tuba, Bass and Variable modes, including interface-button use for Octave, Decay and Glide where those actions are known. Legacy filenames are not a controlled test manifest. The separate Variable sweep records Emphasis 2.1→10 followed by live Filter 10→0. |
| Measurements | The CRO decoded 30 distinct mono, 44.1 kHz, 16-bit WAVs. There are 7 Toro, 7 Tuba, 7 Bass, 8 ordinary Variable and one 19.070 s compound sweep. For the tested equal-length pairs, frame-aligned correlation exceeded 0.9999998 and residual RMS ranged from −81.15 to −81.11 dBFS. This supports grouping related exports. The report measured audio files. FM-1 measurements are pending. |
| Assumptions | The estimate assumes an available developer, a lawfully usable SDK, an existing recoverable lab unit and a line or digital capture path. Re-estimate if an assumption fails. |
| Hypotheses | A circuit-informed model of two saw oscillators, separate loudness and filter contours, and four independently voiced states can reproduce the reference behavior within FM-1 resource limits. A live Filter within reach may make BoarO quicker to shape than a generic FM-1 bass patch. |
| Open questions | The compound sweep lacks a synchronized control trace. Cutoff mapping, resonance Q, self-oscillation, glide law, note priority and retrigger remain unresolved. Player preference, the physical page gesture and device headroom also need tests. |
| Recommendations | Use optional listening material only where provenance supports the claim. Build acceptance cases from team-authored events and original signals. This gives BoarO and future instruments a test path independent of owner recordings. Mark unsupported fidelity comparisons indeterminate. |

The research report gives the native PCM method, comparison windows and limits of pitch and spectral inference. [Research report, §§3–4](https://drive.google.com/file/d/1oWLqvPrboAzUtcq5u4UGqs4bE4RTsDzN/view)

## Framework, repository structure and ownership

The README identifies BoarO as the first target of a reusable FM-1 platform. At the reviewed base, `16152a748325feb251896823110a10a3f641ea9d`, the repository contains introductory files only. The following paths are proposed. Build a separate image per instrument. Begin with ordered note/control events, stable parameter IDs and units, and a block-render interface common to host and device. Extract shared DSP when a second instrument needs it.

| Proposed path | Responsibility |
| --- | --- |
| `platform/fm1/` | Architecture and Development own SDK entry points, key/MIDI/control input, audio scheduling, display, storage, clocks and resource instrumentation. |
| `framework/` | Architecture owns event and parameter formats, the block-render contract and patch versioning. Keep device calls outside the product voice. |
| `products/boaro/` | Development owns mono priority, release fallback, retrigger and glide. The voice module contains the oscillator pair, mixer, resonant filter and two contours. The state and control modules manage three fixed presets, the Variable buffer, page bindings, pickup and text feedback. |
| `tests/host/`, `tests/target/`, `docs/validation/` | QA and Data own original event fixtures, tolerances, bench procedure and results. Technical Writer uses the same map revision for the player card and instructions. |

## QA and acceptance

1. **Paper and evidence review.** The proposed map assigns FX/SEL/ENV/LFO to Variable/Toro/Tuba/Bass and HOME/SAVE/ARP to Glide/Decay/performance Octave. Page 1 covers pitch and loudness. The proposal has fixed recall opening page 2, which includes stored cutoff and global live Filter; this is not approved product behavior. One internal player starts from edited Variable, recalls Toro, brightens a held note, finds Filter from page 1, uses the three switches and returns. Pass unassisted with Variable edits intact, live Filter at its new value, MASTER unchanged and visible Decay feedback on SAVE. Log revision, time, prompts and wrong turns. For any acceptance claim using a recording, Data locks its hash, provenance, cue frames, windows and method. QA independently decodes native PCM and checks the unrounded result.
2. **Host behavior.** Freeze input IDs, units, initial states, sample-frame times and expected outcomes. Exercise overlapping and repeated notes, held-key release, rapid mode changes, extreme resonance and knob pickup. Require correct note fallback, zero stuck notes, bounded output and no abrupt jump on pickup. Measure pitch, glide, envelopes and frequency balance against the approved BoarO design. Legacy filenames supply no control settings or pass thresholds.
3. **Player benefit.** The later target is at least 5 of 6 players recalling a fixed voice and sweeping Filter in 30 seconds, and using the switches and restoring Variable in 60 seconds. Where cleared, matched listening material exists, use a competent generic bass as a level-matched comparator. The proposed criterion is at least 5 of 6 judging BoarO closer on at least 3 of 4 gestures, with median similarity at least 5/7. Missing matched material limits the fidelity claim. Behavioral and runtime tests use team-generated inputs. [Research report, §11](https://drive.google.com/file/d/1oWLqvPrboAzUtcq5u4UGqs4bE4RTsDzN/view) · [Validation plan, §§4–6](https://drive.google.com/file/d/1YCyoFS9Nnn-ZVKKzKGV7zA0By8F7G7G6/view)

## Engineering risks and required hardware validation

All thresholds below are proposed. Record the board revision, flash ID, toolchain, binary digest and measurement method. Before a device write, obtain separate bench authorization, designate the operator, and verify a stock backup and recovery path.

| Risk | Evidence required before claiming support |
| --- | --- |
| FM-1 toolchain | Compare FM1 Open and its separately licensed binary engine, Felucca's GPL environment, fm1-base and Dinghy. Select on licensing, reproducible clean build, host testing, storage and installed-loader preservation. Pin tools and dependencies from verified sources. The reported AC791N/WL82-family target and emulator are starting points. Verify the ABI, linker map and packager on the intended revision. |
| CPU and timing | Record actual sample rate and frames per block. Deadline in seconds = frames ÷ sample rate. Run 30 minutes at high resonance and detune with rapid UI/MIDI and permitted storage activity. Require peak callback time ≤75% of the deadline, zero underruns and p95 control-to-sound latency ≤20 ms on the physical FM-1. |
| RAM and flash | Account for static RAM, stack and heap high-water, and event/audio buffers under load. Check package size against usable application flash after loader and storage reservations. Provisionally retain ≥20% of usable RAM and ≥20% of usable application flash. |
| DSP and controls | Replay identical host/device stimuli. Check pitch/timing, high-emphasis stability, aliasing, clicks, bass energy, physical pickup and held-note page access. Start with a bounded four-pole low-pass. Compare nonlinear or oversampled versions only for a repeatable audible defect, then remeasure callback cost. |
| Persistence and recovery | For each claimed flash ID, verify save after a full power cycle, boot-region preservation, return to stock and interrupted-update recovery under explicit bench approval. The report identifies `0x856014` and `0xB36014` as candidates. Limit compatibility to variants that pass. |

## Clean-room, licensing and release

Security records the origin and license of each software dependency and SDK binary, plus the provenance of code, presets, fixtures and artwork. Implementers receive independently written behavioral descriptions and original test inputs. Keep raw and derived owner audio in approved internal research storage. Exclude proprietary firmware extraction, copied presets, sampled loops and copied manufacturer assets. External listening, publication, public naming and redistribution require rights review and sponsor approval.

A future release requires a verified firmware-only `.fwsc`, SHA-256, exact tested M-Flasher version, supported IDs, source/toolchain revisions, notices, and tested backup and return-to-stock instructions preserving the bootloader. Following an approved implementation handoff, DevOps owns release operations in a separate session. [Research report, §§8–9, 16](https://drive.google.com/file/d/1oWLqvPrboAzUtcq5u4UGqs4bE4RTsDzN/view)

## Phased plan for CTO approval and non-profit budget

| Phase | Accountable owner | Exit and approval |
| --- | --- | --- |
| 0. Close prior validation | CTO with Data, QA and UX | Reconcile pooled time, record the paper result and classify evidence as pass, fail or indeterminate. Revise the binding if Filter is unreachable or SAVE is mistaken for storage. Return to the sponsor at the existing cap. |
| 1. Foundation and feasibility package | Architecture with Development and Security | Within five pooled person-days, produce a reproducible toolchain, shared framework skeleton, minimal host DSP harness and feasibility package. Document target I/O, parameter/event contracts, memory/resource assumptions, licensing and recovery requirements. No hardware flashing, firmware publication or full product implementation. Return for approval before Phase 2. |
| 2. Prototype on the host | Development with QA | With sponsor implementation authorization and CTO plan approval, deliver one playable voice, four states and the versioned map. Pass deterministic state and signal tests. Return unresolved fidelity or usability claims for a scope decision. |
| 3. Validate one target variant | QA with Development and Data | With explicit hardware authorization, reproduce host expectations on the physical panel and pass timing, resource, persistence and recovery tests. Revise the design or supported variants on failure. |
| 4. Decide release scope | Sponsor with CTO, QA, Security and Technical Writer | Review player evidence, tested variants, rights, known risks and recovery instructions. Authorize distribution and a separate DevOps handoff only for a cleared package. |

**Approved allocation.** Reference validation has a ceiling of 8 pooled person-hours over two working days and $0 incremental cash. Thirty minutes are reserved for plan preparation and specialist input, leaving a documented balance of **450 minutes / 7.5 person-hours**. No owner recording, Data analysis or UX walkthrough time has been logged yet, so the practical balance remains approximately 7.5 hours. The **$2.92 CTO session cost** and CRO research-session cost are tracked separately from the validation labor budget. The CTO reconciles time before scheduling remaining checks.

**Later implementation estimate.** The earlier 12–24 person-day estimate for phases 1–3 remains a planning estimate only. Phase 1 is separately capped at **5 pooled person-days**, no new external cash spending and **$50 maximum agent-use cost**. It may create framework and test code, but not a product firmware image. Phase 2 and later implementation, hardware work, participant recruitment and release operations require separate estimates and authorization.

## Decision log and next approval

| Decision | Status and owner |
| --- | --- |
| Reference interpretation | **Settled by sponsor.** The files are valid preset/reference evidence, including audible results from Toro interface buttons and the Big Filter Knob where known. Legacy filenames are not isolated A/B metadata. No new owner A/B recordings are required for this phase. |
| Proceed versus revise | **CTO recommends revise.** Architecture and Development see a testable one-voice design. The paper task and independent QA results are pending. Close them within the existing cap or return the partial result when it is exhausted. |
| Foundation, DSP and supported hardware | **Open.** Architecture and Security compare foundations. Development and QA start with the simplest circuit-informed voice model that the evidence supports. Add nonlinear or more expensive filter processing only when circuit analysis or a repeatable audible defect justifies it. The FM-1 and a recoverable stock image are available for a later authorized bench phase, but this phase may not flash hardware. |
| Next sponsor vote | **Approved: Phase 1 for BoarO.** Limit it to **5 pooled person-days**, no new external cash spending, and an **agent-use ceiling of $50**. Phase 1 may produce a reproducible toolchain, shared framework skeleton, minimal host DSP harness and feasibility package. It may not flash hardware, publish firmware or begin full product implementation. Return for approval before exceeding the limits or entering Phase 2. |
