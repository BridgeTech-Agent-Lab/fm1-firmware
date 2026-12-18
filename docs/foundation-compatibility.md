# Foundation compatibility record

The machine-readable source of truth is
[`foundation-compatibility.json`](foundation-compatibility.json). It records
the pinned `fm1-base` revision, the application feature and lifecycle contract,
the 240×240 display, known flash variants, and the current hardware-validation
boundary.

CI validates this record against `foundation/app.h`, `foundation/app.c`, the
shared framework headers, and the native workflow before installing the target
toolchain. Run the same check locally with:

```sh
python3 tools/check_foundation_compatibility.py \
  --matrix docs/foundation-compatibility.json \
  --header foundation/app.h \
  --source foundation/app.c \
  --workflow .github/workflows/foundation-native-probe.yml
```

The Puya `0x856014` unit is hardware-validated. The UC25HQ80 `0xB36014`
variant is recognized by the compatibility record but remains explicitly
pending separate Foundation hardware validation.
