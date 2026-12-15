# The Firmware Hub readiness record

This document tracks the evidence needed before submitting BoarO to The
Firmware Hub. It deliberately separates repository evidence from hardware
claims so an unperformed test cannot be mistaken for a release qualification.

## Repository-side evidence

- [x] Open source license at the repository root: [`LICENSE`](../LICENSE).
- [x] Third-party and upstream notices retained in
  [`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md).
- [x] BoarO metadata at the repository root: [`fmhub.json`](../fmhub.json).
- [x] Square 240×240 BoarO card image named by `fmhub.json`.
- [x] No carried samples, sample banks, ROMs, or recordings; therefore the
  `sounds` field is intentionally omitted.
- [x] BoarO has a GitHub release with a firmware package.
- [x] BoarO's new identity namespace is `FM-1_7265`.
- [x] The native build includes the fm1-base update-loader package member.

## Hardware evidence still required for the public Hub claim

The Hub's required hardware statement is: install BoarO from stock V15,
install it from another firmware, and demonstrate that the unit can leave
BoarO again. Record each run with the exact FM-1 unit, flash JEDEC ID, stock
firmware/package identity, installed loader, package identity, host/browser,
and result.

| Run | Starting firmware | Flash ID | BoarO package identity | Leave/restore result | Evidence |
| --- | --- | --- | --- | --- | --- |
| A | Stock V15 | TBA | TBA | TBA | Pending controlled run |
| B | Another firmware | TBA | TBA | TBA | Pending controlled run |

Existing development hardware tests are valuable engineering evidence, but
they do not fill this table unless the starting firmware and return path are
recorded. The current public BoarO v1.0.2 package also predates the unique
`FM-1_7265` release identity. A deliberately rebuilt release must replace it
before submission.

## Submission handoff

After the unique-identity release and the two controlled hardware runs:

1. Submit the repository through The Firmware Hub's FM-1 form.
2. Open the confirmation link sent by the Hub.
3. Add the returned short `verify` token to `fmhub.json`.
4. Push the token and confirm that the Hub recognizes the repository and
   newest `.fwsc` release.

Until step 3, `fmhub.json` intentionally has no fabricated verification token.
