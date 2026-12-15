# FM-1 target development and foundation review

## Reproduce the target compiler check

From the checkout root on x86-64 Linux, run the following command. The online path uses HTTPS, curl, a POSIX shell, GNU tar with xz support, sha256sum, and standard Unix utilities. Allow about 300 MiB of temporary space. Both paths verify the same archive before extraction.

```sh
sh platform/fm1/check-toolchain.sh
```

For an offline build with the original archive already on disk, use the second form.

```sh
sh platform/fm1/check-toolchain.sh /path/to/pi32v2-llvm-23.1.6-2-linux-x64.tar.xz
```

The check compiles the actual framework dispatcher with C11, `-ffreestanding -Os --target=pi32v2 -mcpu=ac791n`. It verifies that the object is relocatable, its ELF machine is JieLi PI32V2, and it defines the public render function. The script removes the temporary compiler and object on exit. It uses Clang's freestanding headers only. The historical host probe uses host math functions. A device port will need a compatible math implementation and a measured cost per block.

| Input or observation | Value |
| --- | --- |
| Compiler origin | `jvitkauskas/pi32v2-llvm`, release `pi32v2-23.1.6-2`, Clang 23.1.6, compiler revision `ecf4f2342f853ba6e18b22ea1ea50720a9b491eb` |
| Linux x64 archive SHA-256 | `b9aa6878a3e9863d54f7dea96ec5dd2e4f438b02a1503f7b042fa601bb5e4c22`, matched to upstream release asset digest |
| Tool licensing | Apache-2.0 with LLVM exceptions, package includes its license. The optional PI32V2 runtime has separate MIT-0 terms. The probe links no runtime. |
| Verification on Debian 12 x86-64 | Fresh download and cached archive both produced the same framework object. Substituting an empty archive failed the checksum check before extraction. |

The compiler is an independent open-source PI32V2 backend. Emitting an AC791N object tests source portability. The device's ABI, calling convention at an SDK boundary, link layout, audio format and math library remain unverified. The physical board, storage reservations and installed loader will determine which SDK and packager can be used later. [Compiler release](https://github.com/jvitkauskas/pi32v2-llvm/releases/tag/pi32v2-23.1.6-2) · [License](https://github.com/jvitkauskas/pi32v2-llvm/blob/ecf4f2342f853ba6e18b22ea1ea50720a9b491eb/llvm/LICENSE.TXT) · [Toolchain and CPU options](https://github.com/jvitkauskas/pi32v2-isa/blob/058b89bb835d12b194a9f13f51ec153c1d6cc24b/docs/TOOLCHAIN.md)

## Host build dependencies

The pinned Docker Official Image for GCC supplies the host compiler and userland. GCC 12.2.0 and GNU Make 4.3 use GPLv3-or-later terms. Applicable GCC runtime files carry the GCC Runtime Library Exception. GNU binutils supplies the assembler and linker under its component licenses, principally GPLv3-or-later. The host executables use glibc 2.31, including libm, principally LGPL-2.1-or-later. Native sanitizer builds use the GCC distribution's libasan and libubsan under their component notices. The PR contains original source and fetch instructions. Component licenses and notices need review before distributing tools or linked artifacts. The [developer setup](../README.md) identifies the tested image digest. [GCC license](https://gcc.gnu.org/onlinedocs/gcc/Copying.html) · [GCC runtime exception](https://www.gnu.org/licenses/gcc-exception-3.1.html) · [glibc license](https://sourceware.org/glibc/manual/latest/html_node/Copying.html)

## Foundation candidates

These are documentary comparisons at the linked revisions. Keep the host voice independent of all four. Shortlist fm1-base for a future board-adapter evaluation because its simulator can exercise the same app and its file-level license permits an isolated adapter. Compare Dinghy if the smaller template and its GPL terms fit the eventual distribution decision. Adopting either requires a pinned dependency/notice inventory and evidence for the installed loader, storage map and worst-case timing.

| Foundation | Developer and test fit | License, storage and loader considerations |
| --- | --- | --- |
| FM1 Open | Official simulator/preview and a manifest-checked Windows build. This revision requires JieLi 2.5.3 and the matching Source + SDK kit. | GPL-3.0-only app code with an SDK linking permission. The binary engine has separate terms. Factory projects, voices and sample partitions imply reservations that a custom instrument must account for. Archive the matching manifest and review per-component rights before adoption. [Build and storage](https://github.com/m-vave/fm1_open/tree/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41) · [App license](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/LICENSE.md) · [Binary terms](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/THIRD_PARTY.md) |
| Felucca | Full synthesizer, host regression suite and emulated controls. Build and test paths include storage and loader behavior. | GPL-3.0-only project, MPL-2.0 board support, MIT engines and other component notices. Its multi-engine application and update system introduce more scope than the Phase 1 voice requires. [Build and tests](https://github.com/hugelton/Felucca/blob/a099e112dafc1654127ad5c9e560257dd0d31159/BUILDING.md) · [Licensing](https://github.com/hugelton/Felucca/blob/a099e112dafc1654127ad5c9e560257dd0d31159/LICENSING.md) |
| fm1-base | Same app runs in a host simulator and browser. Platform covers audio, MIDI, panel and storage. | Primarily MPL-2.0. Optional components have separate terms. Upstream documents different erase behavior between loader versions and application sizes. Check both partitions and loader identity. [Platform and flash layout](https://github.com/charlesvestal/fm1-base/tree/4860f8cd8ae671a8f69cccf279fbc1c2dc475680) · [Licensing](https://github.com/charlesvestal/fm1-base/blob/4860f8cd8ae671a8f69cccf279fbc1c2dc475680/LICENSING.md) |
| Dinghy | Small example voice with host tests for its app, flash maps and update path. Storage, USB and panel drivers come with the template. | GPL-3.0-only with inherited notices. Its packager reads three JieLi AC79 SDK files with separate terms. Review the exact dependency versions, flash map and update loader. [Platform and tests](https://github.com/zvenson/dinghy/tree/14cda7a85d867d9fce7fdc1359b811866cad360e) · [Licensing](https://github.com/zvenson/dinghy/blob/14cda7a85d867d9fce7fdc1359b811866cad360e/LICENSING.md) |

## Provenance and the next device gate

The team wrote the framework, prototype, provisional control values and synthetic test events for this study from behavioral descriptions. Generated signals originate in the host voice. No SDK binary, manufacturer code, patch data, extracted firmware, artwork or owner audio is included. Research recordings and derivatives stay in approved internal storage. Public naming, distribution and any external listening require rights review and sponsor approval.

A future target adapter must translate timestamped panel and MIDI input, deliver bounded audio buffers, and own display and persistence outside the audio callback. Hardware approval must name a bench operator, a single board revision, and a flash ID. Before the first write, verify the stock backup, the preserved boot region, and a recovery path. Only the later authorized bench can establish power-cycle persistence, return to stock, and interrupted-update recovery for each supported ID. `0x856014` and `0xB36014` are candidates. Require a measured callback deadline, control latency, and reserved RAM/flash margin before claiming fit. [Historical sponsor decision and provisional acceptance thresholds](history/boaro/decisions/boaro-cto-feasibility.md)
