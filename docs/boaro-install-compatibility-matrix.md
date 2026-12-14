# BoarO Installation Compatibility Handoff

Status: research and validation handoff  
Date: 2026-12-12  
Release context: BoarO `v1.0.0`; the pre-automation validation image was
manually identified as `R72`

## Purpose

This document records what we know about installing BoarO on the different FM-1 hardware and bootloader combinations. It is intentionally more conservative than the final public installation page: a package manifest declaring compatibility is not the same as successful hardware validation.

The public goal remains a one-stop installation experience for musicians who should not need to understand flash IDs, bootloaders, package formats, or recovery protocols. These details exist here so that future work can turn that complexity into reliable preflight checks and clear user-facing decisions.

## Hardware variants

The FM-1 exists with at least two relevant flash variants:

| Flash ID | Practical description | Current BoarO evidence |
|---|---|---|
| `0x856014` | Older Puya-flash FM-1; this is the project test unit | BoarO v1.0.0 works on the unit using stock V16 and M-Flasher; the tested pre-automation image was R72 |
| `0xB36014` | Newer UC25HQ80-flash FM-1 | No complete BoarO hardware validation yet |

The newer flash is not merely a different label. Community firmware history shows that software can boot on the newer hardware while still failing to save persistently or refusing updates. Therefore, booting and producing sound are necessary but insufficient compatibility tests.

Relevant research:

- [FM-1 Firmware Developers' Wiki: Choosing a Base](https://fm1-dev.github.io/wiki/Choosing-a-Base.html)
- [M-VAVE community compatibility discussion](https://forum.m-vave.com/topic/89)
- [InfeKt-FM1 installation page](https://j0kerpack.github.io/InfeKt-FM1/install.html)

## Bootloader variants

### Stock bootloader

M-VAVE's stock bootloader starts the application and provides the normal boot chain. It does not provide the recovery menu or convenient key-triggered download mode supplied by m-bootloader.

The stock bootloader is nevertheless recoverable through the chip's built-in USB download mode. M-Flasher can communicate with that mode even when the application is broken or the display is black.

The project test unit has stock V16 / `FM-1_016` installed. Its stock bootloader has remained intact throughout the validated BoarO application-only tests.

### m-bootloader

m-bootloader is an optional open-source replacement bootloader. It adds:

- firmware checksum checks before boot;
- REC-at-power-on download mode;
- a recovery menu;
- MIDI/browser installation and backup paths;
- a way to recover without depending on the application starting successfully.

It is useful infrastructure, but it is not required to run BoarO and it does not automatically make BoarO compatible with either flash variant.

Installing it writes the boot area, replacing M-VAVE's stock bootloader. That is a materially different operation from an application-only firmware update. Current m-bootloader versions also have version-specific boot and clock behavior; version 1.2 had a known V16 configuration problem, so old m-bootloader versions must not be treated as interchangeable with current versions.

Relevant research:

- [m-bootloader project](https://github.com/jvitkauskas/m-bootloader)
- [M-Flasher project](https://github.com/jvitkauskas/m-flasher)
- [FM-1 Firmware Developers' Wiki: Boot Chain and Bootloaders](https://fm1-dev.github.io/wiki/Boot-Chain-and-Bootloaders.html)
- [FM-1 Firmware Developers' Wiki: Clocks and Power](https://fm1-dev.github.io/wiki/Clocks-and-Power.html)

## Compatibility matrix

Status meanings:

- **Green / validated**: tested on hardware with the stated combination and procedure.
- **Yellow / unvalidated**: technically plausible, but not approved for public claims.
- **Red / avoid**: a known incompatibility or an unsafe/undefined combination.

| FM-1 hardware | Bootloader | Installation path | BoarO status | Notes |
|---|---|---|---|---|
| `0x856014` | Stock V16 / `FM-1_016` | M-Flasher application-only update | **Green** | Validated on the project unit; BoarO boots and operates correctly. |
| `0x856014` | Stock V16 / `FM-1_016` | Browser installer | **Yellow** | The browser path exists in the repository but has not yet been hardware-tested. |
| `0x856014` | Stock V16 / `FM-1_016` | M-Flasher recovery after a broken application | **Green** | Recovery path was proven on the project unit. |
| `0x856014` | Stock V15 / `FM-1_015` | M-Flasher application-only update | **Yellow** | Not validated with BoarO. |
| `0x856014` | Current m-bootloader, version 1.3 or later | M-Flasher application-only update | **Yellow** | Expected to preserve m-bootloader, but not hardware-tested with BoarO. |
| `0x856014` | Current m-bootloader, version 1.3 or later | m-bootloader MIDI/browser mode | **Yellow** | m-bootloader supports this class of workflow; BoarO has not been tested through it. |
| `0x856014` | m-bootloader 1.2 | Any BoarO installation | **Red** | Known V16 configuration issue; do not use as a validation target. |
| `0xB36014` | Stock bootloader | M-Flasher application-only update | **Yellow** | BoarO package declares this flash ID, but no complete hardware evidence exists. |
| `0xB36014` | Stock bootloader | Browser installer | **Yellow** | The open installer accepts the package-declared variant; direct BoarO browser validation remains pending. |
| `0xB36014` | Current m-bootloader | M-Flasher application-only update | **Yellow** | Neither this exact combination nor BoarO behavior on the variant is validated. |
| `0xB36014` | Current m-bootloader | m-bootloader MIDI/browser mode | **Yellow** | Plausible, but untested with BoarO. |
| Either variant | Unknown or old community bootloader | Automatic installation | **Red** | Identify the bootloader and hardware before writing anything. |

## What is actually proven today

The strongest validated configuration is:

```text
FM-1 flash:       0x856014
Stock firmware:   V16 / FM-1_016
Bootloader:       stock V16 bootloader
Installer:        M-Flasher
Write scope:      application only
Result:           BoarO v1.0.0 boots and operates correctly
```

The BoarO `.fwsc` manifest currently declares both `0x856014` and `0xB36014`. That declaration is a build/package claim, not evidence that both variants have been tested.

The browser installer no longer blocks on a manually entered flash ID. It validates the FM-1 identity and package structure, then uses the application-only update path. The current browser implementation does not independently read the flash JEDEC ID, so the page must not claim that either variant has completed browser-path validation until that hardware test is run.

## Required validation before public easy installation

### Test A: browser path on the known unit

On the project unit:

1. Confirm the complete backup and its checksum.
2. Keep stock V16 and the stock bootloader installed.
3. Run the browser installer using a data-capable USB cable.
4. Verify the backup, application write, reboot, display, audio, keybed, controls, presets, and power cycle.
5. Confirm the bootloader remains stock and that M-Flasher recovery still works.

### Test B: identify a second unit

The friend's FM-1 can be identified read-only with M-Flasher before any write:

1. Enter download mode with REC while powering on.
2. Read the reported flash ID.
3. Do not select or write a firmware package.
4. Optionally create a complete backup.

If the unit is `0xB36014`, it becomes the primary second-variant validation target. If it is another `0x856014`, it still provides useful independent second-unit evidence.

### Test C: validate the second variant

For a `0xB36014` unit, validate:

- stock baseline boot and normal operation;
- BoarO first boot, display, audio, controls, and presets;
- power-cycle persistence;
- reinstall/update behavior;
- backup and restoration;
- recovery after a deliberately invalid application image;
- browser installation, after the M-Flasher path is understood.

### Test D: optional m-bootloader experiment

The project unit can be used for a controlled m-bootloader experiment, but only after confirming the full backup and restoration path. The order should be:

1. Keep stock V16 firmware installed.
2. Install a current m-bootloader using M-Flasher's explicit bootloader operation.
3. Test stock firmware boot, REC download mode, recovery menu, and M-Flasher recognition.
4. Install BoarO application-only without changing the boot area.
5. Test BoarO normal operation and recovery.
6. Restore the stock bootloader if the experiment is complete or any behavior is unclear.

This experiment is not required before testing BoarO on the second flash variant. It answers a separate question: whether BoarO behaves correctly when an optional recovery bootloader is already present.

## Public installation design goal

Users should not be asked to understand any of this matrix. The final page should:

1. connect to the FM-1;
2. identify the hardware and installation state;
3. create or verify a backup;
4. stop before writing if compatibility is uncertain;
5. write only the application unless the user explicitly chooses a separately documented bootloader operation;
6. verify the result and provide a recovery route.

The public page may offer the open application-only installer with clear recovery guidance, but it must not claim that every bootloader and flash combination has completed hardware validation.

## Current decision

The open installer accepts the known package-declared flash variants and does not install m-bootloader. Continue hardware testing and report the remaining validation gaps honestly; do not represent untested bootloader combinations as fully validated.
