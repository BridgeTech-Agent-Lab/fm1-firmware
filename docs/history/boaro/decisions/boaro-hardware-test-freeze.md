# BoarO hardware-test candidate freeze

Status: **rejected for further flashing**

Date: 2026-12-10

The FM-1 unit was restored to verified official V16 stock firmware after both
diagnostic candidates below produced a black screen. M-Flasher continued to
recognize the unit in the deeper download mode, so the bootloader and recovery
path remained available. Neither candidate is approved for another hardware
write.

## Rejected candidates

| Candidate | Package SHA-256 | Application SHA-256 | Result |
|---|---|---|---|
| BoarO silent boot probe, Attempt 5 artifact 5 | `061d7017145ef1fba184407e9de39173a73e8a7062b422b58b41167434063d67` | `24138f001f59aa4b9ecff9cc7b87f25c56df4868533fb48825679be90e1cdf07` | Black screen; M-Flasher recovery remained available |
| Untouched `fm1-base` foundation, Attempt 6 artifact 2 | `af0fed52b496a64a05686b25e3ee9083ff364677bc9afd23630fbcecc66dee72` | `003de759c55990acc6a8cc9b63a48b0295fd2d10d8e1013facde60b2436bc540` | Black screen; M-Flasher recovery remained available |

Both packages were built from the pinned `fm1-base` foundation, adapted into the
official V16 package structure, identified as `FM-1_016`, and passed offline
protected-region checks. Their shared black-screen result means the failure is
not currently attributable to BoarO oscillator code.

## Preserved evidence

- Attempt 5 evidence: `attempt5-boaro-boot-probe-evidence-5`
- Attempt 6 evidence: `attempt6-fm1-base-foundation-smoke-evidence-2`
- Active candidate copies are retained only for audit:
  - `firmware/candidates/boaro/attempt5-artifact-5/`
  - `firmware/candidates/foundation/attempt6-artifact-2/`
- The official V16 recovery package remains under `firmware/official/m-vave/FM-1_016/`.

## Next gate

No additional application features or hardware writes are authorized until a
repository-only comparison explains the `fm1-base` application/runtime and
official V16 package boundary. The next investigation must compare startup,
linker layout, application interval, loader/runtime assumptions, and package
directory metadata.
