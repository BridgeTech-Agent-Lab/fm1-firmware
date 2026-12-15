# Attempt 4: V16-shaped BoarO package

This workflow is the first CI build for the older stock-bootloader target. It
does not modify or invoke the Attempt 3 workflow.

It loads and verifies the shared `targets/fm1-v16/profile.toml` and compiles the
existing smallest BoarO oscillator using its verified application interval. It
then uses the official
M-VAVE V16 package as the template and runs `tools/v16_package.py` to replace
only `app.bin`. The resulting package retains the official V16 identity,
loader, flash header, and non-application regions.

The workflow performs host and target builds, checksum verification, package
adaptation, and offline protected-region checks. It does not flash hardware.

This is a packaging and compatibility experiment, not a hardware-release
approval. A successful run would establish that the target application can be
built for the V16 slot and inserted into a stock-shaped package. It would not
yet prove that a custom application boots or that the stock updater will write
the candidate safely.
