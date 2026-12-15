# BoarO Phase 2 technical kickoff

**Approved scope · 5 December 2026.** Phase 2 is host-only. Its deliverable is a playable monophonic BoarO on Linux, with two circuit styles, four recall states, a preset performance view and repeatable tests at 48 kHz. This record governs Phase 2 scope and acceptance. The [Phase 2 prototype result](boaro-phase2-result.md) records earlier observations. Passing those checks establishes a baseline for the voice and recall behavior. Verification of Angry and Evil requires evidence for each style.

## Approved decisions

| Subject | Decision |
| --- | --- |
| Circuit styles | **Angry** follows the **Taurus 205A** circuit model. **Evil** follows the **Behringer TORO** circuit model. Preserve each style’s identity. Where the models differ and BoarO needs one shared behavior, prioritize TORO. |
| Evidence | Use only the existing WAVs and documented behavior as reference evidence. Do not request or create new recordings. Where the evidence is ambiguous, follow the applicable circuit model and label the choice as model-derived. If the model also leaves the question open, document the assumption and its audible consequence. |
| Preset recall | Toro, Tuba and Bass have fixed voicings. Variable holds the player’s edits. Wherever recall supports persistent state or plans for it, preserve those edits through fixed recalls and restore them on return to Variable. The current host keeps them for the life of the instance. Future saved-state designs must preserve the same recall behavior. |
| Performance view | Recalling a fixed preset opens the dedicated preset performance view. Show a Taurus-style pedal keyboard and the active note. Keep **Big Filter** and **MASTER** prominent and live. Show fixed voicing controls dimmed, labelled as fixed and read-only. Returning to Variable opens its editable first page. This resolves the earlier host page-2 proposal. |
| Test rate | Use **48 kHz** for host acceptance fixtures, sample-frame timing and reported signal measurements. Preserve existing WAVs at their native rate. Existing tests at other rates provide additional coverage. |

## Host deliverables and ownership

| Order | Deliverable | Owner and handoff |
| --- | --- | --- |
| 1 | A behavior table for Angry and Evil covering the oscillator mix, filter and emphasis, contours, glide and note handling. Identify shared behavior, circuit differences, the source of each choice and any unresolved detail. | Architecture and Data give Development and QA the same expectations and evidence references. |
| 2 | A host voice and versioned logical controls for the four recall states. Keep the editable Variable voicing, fixed voicings and global performance controls distinct. Big Filter adjusts live brightness independently of stored cutoff. MASTER acts across recalls. | Development uses the existing event/render contract. Architecture owns control meanings and state lifetime. |
| 3 | A preset view driven by the voice’s effective values. The keyboard indicates the sounding input key while held, falls back to the previous held key on release and clears after the last key-up. A note readout and a fixed label carry the information conveyed by highlighting and dimming. | UX Designer and Graphics Designer specify the interaction and visual states. Development connects them to voice readback. QA and Technical Writer use the same states for the walkthrough and player guide. |
| 4 | A reproducible 48 kHz host verification record and instructions to run the voice, play the panel and repeat the checks. | QA and Data record results, fixture inputs and limitations. Technical Writer maintains the instructions. The CTO reviews the evidence against the criteria below. |

The [host guide](../../README.md) describes the score renderer and panel. The [architecture guide](../architecture.md) defines the event contract, control IDs, pickup and instance state.

## Assumptions, risks and exclusions

- The existing reference set describes TORO presets and some known gestures. Legacy filenames do not identify isolated switch tests. The Variable sweep moves Emphasis first and Big Filter second. Without a synchronized control trace, exact cutoff response, resonance and self-oscillation remain uncertain. Data records which conclusions come from a WAV, documented behavior or a circuit assumption. [Reference interpretation](boaro-cto-feasibility.md)
- The host’s current glide law, note priority and contour timing are testable starting points. Historical regression results alone cannot establish circuit fidelity or listener preference. Architecture records unresolved differences alongside the affected style.
- The host panel can demonstrate recall, note feedback and live control access. Physical FM-1 button assignments, panel reachability, target timing, memory headroom and power-cycle persistence remain open for a separately authorized hardware phase.
- Phase 2 excludes target SDK integration, device builds and flashing, storage or recovery work on hardware, firmware packaging and release. Reference audio stays in its approved location. This kickoff PR is documentation only. It authorizes no repository administration, workflow or environment changes, deployment or additional spending.

## Completion criteria

1. **Circuit behavior.** For each style, QA can replay the same 48 kHz note and control sequence, identify the expected behavior from the table and record the observed result. Each known divergence identifies the circuit followed and why. Model-derived expectations and unresolved fidelity claims remain visible in the result.
2. **Recall under a held note.** Edit Variable, hold a note, recall Toro, Tuba and Bass in turn, then return to Variable. Each fixed preset opens its performance view and resists voicing edits. Big Filter and MASTER respond while playing and retain their latest values through recall. Variable restores its edited values.
3. **Panel feedback.** Play two overlapping keys and release them in reverse order. Verify the keyboard marker and note readout at each step, including the idle state. Check that the fixed labels are legible, the fixed controls are dimmed, and Big Filter and MASTER are keyboard-accessible.
4. **State and sound.** At 48 kHz, verify distinct fixed voicings, pitch and glide, contour response, live filter response, MASTER mute, release to silence and bounded output at control extremes. Replaying the same timed events across different block boundaries produces identical samples. Record expected and observed state as well as signal results.
5. **Review record.** QA identifies the host revision, test commands, sample rate, results and outstanding assumptions. The CTO records any unmet criterion and its owner before reporting completion. The immediate review is of this kickoff document. Hardware and release decisions remain separate.
