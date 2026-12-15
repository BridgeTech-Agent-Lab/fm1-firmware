# NRDLR dedicated repository migration

NRDLR was migrated from this repository's `products/nrdlr-fm1/` tree into its
canonical repository:

[`BridgeTech-Agent-Lab/nrdlr`](https://github.com/BridgeTech-Agent-Lab/nrdlr)

The standalone repository contains the NRDLR application, host scenario,
generated splash asset, asset generator, copied Foundation framework snapshot,
licensing notices, and its native CI workflow at the repository root. The
initial standalone snapshot was committed as `3c5fcb1` and passed native CI and
hardware flashing validation before this parent-repository cleanup.

The shared Foundation implementation remains in this repository. NRDLR uses
the pinned `charlesvestal/fm1-base` revision
`4860f8cd8ae671a8f69cccf279fbc1c2dc475680` and retains its own copied framework
headers and tests so its builds remain self-contained.

The old NRDLR source, splash asset, generator, and workflow are intentionally
removed here to prevent the two repositories from drifting. Future NRDLR work
belongs in the dedicated repository.
