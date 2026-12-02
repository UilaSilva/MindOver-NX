# Build dependencies and provenance pins

This repository is a curated private review snapshot, not a complete public build kit. It contains no generated game C++, NRO, ELF, toolchain binary, prebuilt Mesa/NVK SDK, or Mesa patch series.

| Component | Purpose | Reference used | State in this snapshot |
| --- | --- | --- | --- |
| MindOver-Recomp | Game recompilation, PDDI/native renderer, effects | `0b764025cf4914678f8f273e51ab919bcf921e09` | Selected source files included with GPL-3.0 license text; see file inventory. |
| cott-nx SDK | Switch/Xenos platform and Vulkan source | `400ed601666a9710c83153397b393a202e3bbb42` | Selected SDK source included with BSD/Xenia notices. |
| ReXGlue runtime source | Runtime linked into private ARM64 NRO | `923c1a593104d6c28747fed55122390b44e512d3` | Referenced only; no toolchain binary or generated game code included. |
| ReXGlue CLI | Local game-code generation | Official v0.10.0 Windows x64 release; ZIP SHA-256 `ad4485da853fbe932e9f5dbb643f9b5fe85dc73775ebbad4df6879fe6df0c11b` | Used locally; not bundled. |
| Mesa/NVK Horizon | Vulkan driver for Tegra X1 | Mesa base `1a8c1a66d6fd8d65f10107c4627ffc3606ba5631` | SDK binaries and patches withheld; license/source mapping is incomplete. |
| FFmpeg | Audio/video code | ReXGlue third-party revision `0604b464c7cb4ebc94940cf1f324a3b26b87717` | Compiled in private staging build; no binary bundled. Follow LGPL/IJG notices. |
| glslang / SPIRV-Tools | Host shader compilation and validation | Pinned upstream sources in private setup | Host executables not bundled; exact clean acquisition process is pending. |
| devkitPro / devkitA64 / libnx | ARM64 Horizon toolchain and SDK | Updater 3.0.3 / libnx 4.12.0 on maintainer PC | Not bundled; obtain from official devkitPro sources. |
| CMake / Ninja / Python | Host configuration/build | 4.5.1 / 1.13.2 / 3.14.10 on maintainer PC | Not bundled. Versions describe the tested PC only, not minimum requirements. |

## What the 2026-12-02 private build used

The isolated private staging build generated fresh code from the owner's local XEX, compiled FFmpeg and the Cott Xenos source, linked the game-specific runtime, and completed a serial ARM64/Horizon build. The resulting NRO passed structural validation. It used a local prebuilt Mesa/NVK SDK and host shader tools unavailable in this repository. It was not tested on the Switch and is not a clean build from this snapshot.

The local Mesa SDK's archives include Rust-compiled third-party code and do not carry a complete source/license payload. Their hashes were recorded in the private HANDOFF, but the binaries are not copied here. Do not redistribute them until the full archive-member source and license mapping is complete.

## Official source projects

- [MindOver-Recomp](https://github.com/Maxilure/MindOver-Recomp)
- [cott-nx](https://github.com/talesaraujo/cott-nx)
- [ReXGlue SDK and releases](https://github.com/rexglue/rexglue-sdk)
- [Mesa Switch source](https://github.com/danfromtico/mesa-switch)
- [devkitPro](https://devkitpro.org/)
- [XboxDev extract-xiso](https://github.com/XboxDev/extract-xiso)

Never commit an ISO, XEX, RCF/assets, generated recompilation code, saves, credentials, or a locally generated game NRO.
