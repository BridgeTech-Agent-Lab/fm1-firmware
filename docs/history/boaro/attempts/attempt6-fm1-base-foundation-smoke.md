# Attempt 6: untouched `fm1-base` foundation smoke package

This experiment builds the pinned `fm1-base` template without overlaying any
BoarO application code. It then replaces only the application payload inside
the official V16 package structure and explicitly assigns the stock package
identity `FM-1_016`.

The purpose is diagnostic:

- If this package boots, the foundation and package path are viable and the
  earlier failure is in our application integration.
- If it fails, the problem remains in the foundation, target runtime, linker,
  package adapter, or startup contract.

This workflow performs no hardware operation and does not authorize flashing.
The resulting package is a diagnostic control, not BoarO firmware.
