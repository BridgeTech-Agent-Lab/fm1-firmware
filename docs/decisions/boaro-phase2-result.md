# BoarO Phase 2 host prototype decision

**The host prototype meets the approved technical definition of done.** A player can write a timed score, recall Toro, Tuba or Bass on a held note, sweep live Filter and return to their edited Variable sound. The host renders the score through the shared FM-1 dispatcher. Deterministic tests cover the state changes and their effect on the audio. The next decision is review of this PR. [Phase 1 exit criteria](boaro-phase1-result.md) · [Build and play a score](../../README.md)

## Review evidence

| Phase 2 criterion | Verified result |
| --- | --- |
| One playable monophonic voice | Two synthesized saws feed a four-stage low-pass with separate loudness and filter contours. Tests cover pitches, tuning, B mix and interval, glide, released-key fallback and release to silence. The A4 fixture measured 440.37 Hz. |
| Three fixed states and retained Variable | Fixed edits left all three fixed profiles intact. Variable restored edited cutoff, sustain, base range and glide time. The smallest RMS difference between any pair of mode renders was 0.0996 full scale, above the 0.01 host threshold. |
| Versioned controls and pickup | Schema v2 exposes 20 stable IDs with units, defaults and effective-value readback. Global live Filter and MASTER survive recall. Base range and performance Octave combine independently. MASTER at 0.25 scales each sample by 0.25, and zero mutes every sample. The pickup test includes a coarse crossing near maximum MASTER and verifies that small subsequent movements produce small level changes. |
| Live Filter, glide and contours | The minimum bright-to-dark normalized first-difference energy ratio across four modes was 13.37 against a 1.5 threshold. In a 300 ms glide from 220 to 440 Hz, two intermediate windows measured 234.1 and 328.8 Hz. The filter-contour brightness ratio was 3.49 near the attack peak and 1.00 after decay. These figures describe team-authored signals. |
| Repeatable host build | Native GCC 12.2.0 passed six inherited C groups, nine Phase 2 C groups and the Python CLI suite. The same suites passed under AddressSanitizer and UndefinedBehaviorSanitizer. GCC static analysis completed without diagnostics. Two clean source directories in the digest-verified Linux/amd64 GCC userland produced byte-identical renderer and test executables and WAVs. This session ran the pinned userland via chroot. The README supplies the equivalent Docker command. |
| Deterministic, bounded rendering | Different block partitions produced identical samples. Output stayed finite and bounded at 8 and 96 kHz in the extreme-control tests. The CLI tests decoded the emitted WAV, checked exact silence and event order, and exercised malformed scores, event limits and output suppression on rejection. |

The original demo contains 96,000 mono PCM16 frames at 48 kHz. Its float peak was 0.361621 and RMS was 0.094764. Its SHA-256 was `b610a33aaf2e0cc6f3c070898690afbf77381e913eee3fea2bd52669066db432` in both pinned builds and on the native host. The documented one-second custom score finished in Variable with live Filter at 0.85 and MASTER at 0.5.

## Decisions and ownership

| Decision | Owner and rationale |
| --- | --- |
| Keep the shared event/render contract at v1 and version BoarO controls separately | Architecture and UX defined the logical map and pickup behavior. The host uses the existing dispatcher for notes and controls. Public readback exposes the mode and switches. Physical button bindings and fixed recall opening page 2 await a paper result and sponsor decision. |
| Use independently authored voicings, last-held priority and linear-Hz legato glide | Development built a playable, repeatable model from behavioral descriptions. The three fixed profiles are read-only. Variable keeps its edits in instance memory. Separate stored cutoff, live Filter and emphasis model different actions. |
| Test both state and rendered audio | QA and Data wrote synthetic acceptance cases. Positive signal windows, mute assertions, pairwise mode differences and contour measurements let reviewers distinguish a working control from a value that changes only in memory. |
| Cap the effect of a small movement after knob pickup | Integration review reproduced a jump toward full MASTER after a large crossing very near the end stop. The final mapping anchors the crossing at the recalled value and limits subsequent change to the normalized distance moved. The new regression passed in both builds and under sanitizers. |
| Keep the host build and provenance reproducible | Security reviewed input limits, dependencies, output handling and original fixture provenance. Technical Writer supplied a working score and the control and build guides. The CTO verified integration, the security regression checks and the two clean builds. |

## Evidence limits and sponsor review

The ordinary owner recordings describe the four preset/reference sounds. The dedicated Big Filter Knob and documented button actions are meaningful where known. The legacy filename suffixes do not establish controlled Octave, Decay, Glide or Filter pairs. The separate Variable sweep records Emphasis moving from 2.1 to 10, followed by live Filter from 10 to 0. The host test reproduces that ordering with original inputs. It does not infer a cutoff law, timing curve, resonance Q or self-oscillation threshold from the file. [Reference interpretation](boaro-cto-feasibility.md)

Circuit fidelity, listener preference and physical usability remain indeterminate. The physical page gesture, SAVE/Decay feedback and fixed recall opening page 2 still need an approved UX decision. FM-1 I/O, ABI, latency, headroom, persistence and recovery remain unverified. The sponsor's next action is to review this host prototype. Any hardware validation or firmware release work requires a separate approval after that review.

The approved allocation was five pooled person-days, a maximum of $50 in agent use and $0 external cash. The work used the CTO session and four delegated workstreams within the labor allocation. External cash incurred was $0. Provider billing is unavailable in this session, so the actual agent charge and compliance with the $50 ceiling await reconciliation. The host implementation has no outstanding technical blocker for PR review.
