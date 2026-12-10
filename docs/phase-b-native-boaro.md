# Phase B: native BoarO oscillator

Phase B uses the successful Phase A native packaging path. It checks out the
pinned `fm1-base` repository recursively, keeps its `felucca-bsp` submodule,
copies the template application, and replaces only the application source,
header, and host scenario with the smallest BoarO oscillator.

The workflow does not use the stock V16 package or `tools/v16_package.py`.
fm1-base emits the complete native `.fwsc`, including its matching loader and
metadata.

## Scope

This is a single monophonic saw oscillator with MIDI note handling, onboard
FM-1 key sensing, a bounded envelope, and simple held-note fallback. The
current Phase C.1 increment adds a small native display showing the BoarO name,
current note, MASTER level, and input readiness; it does not change the audio
path. It is a foundation probe, not the BoarO product implementation.

## Gate

The workflow must pass native target build, host audio, onboard-key host
simulation, package identity, and non-silent PCM checks. The resulting
artifact must be reviewed and archived before any hardware installation is
considered. Hardware flashing remains a separate explicit authorization. Phase
C.1 also requires static review of the display-only change to confirm that the
working keybed, MIDI, oscillator, and MASTER paths remain intact.
