# Attempt 2: smallest target application

This manually triggered workflow uses the exact pinned `fm1-base` foundation from Attempt 1. It makes one harmless source-level application change and updates the package metadata for identification:

- adds a global compile marker to `template/app.c`: `boaro_target_probe_marker`

- firmware name: `BOARO-TARGET-PROBE`
- tagline: `BoarO target application probe`

It then rebuilds the target package and runs the upstream host tests. The workflow does not overlay the local BoarO source, change runtime behavior, or flash hardware.

Success establishes that a controlled application source modification can pass through the target compile, link, and packaging path with a distinct identity. It does not yet establish that BoarO DSP code can build or that the package is approved for hardware.
