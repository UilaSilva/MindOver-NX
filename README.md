# MindOver-NX

### Crash: Mind Over Mutant — Native Nintendo Switch Port

![Version](https://img.shields.io/badge/version-1.0.0-blue) ![Platform](https://img.shields.io/badge/platform-Nintendo%20Switch-red) ![Architecture](https://img.shields.io/badge/architecture-ARM64-informational) ![Graphics](https://img.shields.io/badge/graphics-Vulkan-7c4dff)

[English](README.md) · [Português brasileiro](README-PT-BR.md)

> **Private review snapshot.** This repository is private and is not an end-user release. It contains no game files and no NRO. Some source files and Mesa patches were withheld because their origin or redistribution terms are not yet documented. Do not make this repository public or present it as a reproducible build.

---

## Contents

- [About](#about)
- [Features](#features)
- [Development Status](#development-status)
- [Download and Play](#download-and-play)
- [System Requirements](#system-requirements)
- [Game Compatibility](#game-compatibility)
- [Installation](#installation)
- [Performance](#performance)
- [Controls](#controls)
- [Known Issues](#known-issues)
- [Troubleshooting](#troubleshooting)
- [Build from Source](#build-from-source)
- [Report a Bug](#report-a-bug)
- [Credits](#credits)
- [License](#license)
- [Disclaimer](#disclaimer)

---

## About

MindOver-NX is an unofficial ARM64 homebrew port of the Xbox 360 game *Crash: Mind Over Mutant*. Its architecture combines static recompilation, a game-specific PDDI/Vulkan renderer, and Nintendo Switch Horizon services. It is not a traditional emulator.

## Features

The project owner reports the following in the private v1.0.0 build:

- Native ARM64 execution on Nintendo Switch.
- A game-specific Vulkan renderer.
- Switch controller input, audio, save/load, and mutant possession in tested gameplay areas.
- A compatibility path for existing `switch/mindover-nx-boot/` game and save folders.

These are owner-reported results, not an independent validation of the full campaign.

## Development Status

The owner reports that v1.0.0 reached the original game menu and ran gameplay on a physical Switch OLED. The principal game development is complete.

This GitHub repository is a **private, curated review snapshot**, not a complete source release. A clean build from the repository has not been demonstrated. The README and documentation do not imply that the included source subset is sufficient to compile or run the game.

## Download and Play

Already have a working NRO you are authorized to use? Follow the [English installation guide](HOW_TO_INSTALL.txt) or [Brazilian Portuguese guide](COMO_INSTALAR.txt). The maintainer-provided external reference is documented there. No executable or game files are hosted in this repository; the external file and redistribution rights have not been verified. The source snapshot remains incomplete and cannot independently generate the NRO.

## System Requirements

For running an existing working NRO: a homebrew-capable Nintendo Switch, Homebrew Menu, SD card space for the complete extracted original Xbox 360 game and saves/cache, your own compatible lawful game copy, and a computer or other means to transfer files. The tested hardware was the owner's Switch OLED. Build tools are not needed to run a working NRO. Python 3 is optional for the game verifier.

## Game Compatibility

Only the following Xbox 360 executable was checked during development:

| Field | Verified value |
| --- | --- |
| Game | *Crash: Mind Over Mutant* — Xbox 360 |
| Title ID | `565507FA` |
| Media ID | `62E15E8E` |
| XEX version | `0.0.0.1` |
| `default.xex` size | `6,004,736` bytes |
| `default.xex` SHA-256 | `1D61E3502C945F5742A94F439E1BC4A95CCCA978EE7058D9CAC9224D3CEC8F9D` |
| ISO SHA-256 used by the owner | `11D0B15FE08057D763A0E90857DE0DEB96BA15432F5345AEA53FDE4668500FAD` |

The ISO's USA/Europe region was inferred from its filename and was not verified from its contents. Other releases and title updates are untested. No game image or executable is hosted here.

## Installation

See the full [step-by-step English guide](HOW_TO_INSTALL.txt) or [Portuguese guide](COMO_INSTALAR.txt).

1. Obtain a working NRO from an authorized source and verify its hash against the reference in the guide.
2. Extract your own compatible Xbox 360 disc image with a suitable XISO extractor. Keep **all** game files and original subdirectories, not just the XEX and 13 RCFs checked by the verifier.
3. Optionally run `py -3 .\\scripts\\verify_game.py --game-dir "C:\\Games\\game"` from the repository folder.
4. Copy `crash.nro` and the complete `game/` folder to `SD:/switch/mindover-nx/`. The optional default TOML is at [config/mindover-nx.default.toml](config/mindover-nx.default.toml); rename it to `mindover-nx.toml` on the SD card.
5. Launch via Homebrew Menu in application mode (hold **R** while opening an installed game). A forwarder is optional.

Existing `switch/mindover-nx-boot/` installations should retain their existing data/config/saves. Back up saves. Do not duplicate the game data.

A new independent installation has not yet been physically tested.

## Performance

The owner reports good fluidity in tested scenes with overclock and occasional stutters during some enemy defeat effects at stock clocks. No benchmark package is published here. Stable 30 FPS throughout the campaign, 60 FPS, and full-campaign performance are not claimed.

## Controls

The owner reports that Switch controller input worked in tested gameplay. A complete, independently verified button-by-button mapping is not available in this repository; follow the game's on-screen prompts.

## Known Issues

- This private review snapshot is incomplete and cannot currently be treated as a reproducible build.
- A matching Mesa/NVK Horizon SDK and host shader tools are not packaged.
- Twenty-one files with unmapped origin and two Mesa patches with unresolved provenance/licensing were withheld from this snapshot.
- No NRO is hosted in this repository and no GitHub release has been created. The external reference in the installation guide is unverified.
- Only one XEX identity is verified; other regions/updates and the full campaign are unconfirmed.
- No stable 30 FPS or 60 FPS claim is made.

See [KNOWN_ISSUES.md](KNOWN_ISSUES.md) and [PUBLICATION-SCOPE.md](PUBLICATION-SCOPE.md).

## Troubleshooting

1. **No NRO in the repository:** expected. See the installation guide for the authorized-NRO prerequisite; build notes are incomplete.
2. **Do not see existing saves:** keep the original `switch/mindover-nx-boot/user/` and `mindover-nx.toml`; do not move or duplicate them.
3. **Running from Album has limited memory:** try Homebrew Menu in application mode by holding **R** while opening an installed game.
4. **Forwarder does not launch:** the owner's working setup used the simple filename `crash.nro` and disabled screenshot/video capture. This is not confirmed as a universal fix.
5. **Report a bug:** use the [issue form](.github/ISSUE_TEMPLATE/bug_report.yml), remove personal paths from logs, and never attach game files or generated code.

## Build from Source

The repository contains build notes, but this curated snapshot is **not independently buildable**. The fresh private test build used local Mesa/NVK and shader-tool inputs that are not included; the two Mesa patches and 21 unmapped files were also withheld. No Mesa/NVK compilation was performed for this publication task, and no clean build from this GitHub snapshot is claimed.

See [BUILD.md](BUILD.md) for the tested tool versions, upstream revision pins, and the exact blockers. The ReXGlue CLI must be used only with a game copy kept locally by its owner; generated C++ must never be committed or uploaded.

## Report a Bug

Use the [GitHub bug report form](.github/ISSUE_TEMPLATE/bug_report.yml). Include the port version, Switch model, handheld/docked mode, overclock status, campaign location, reproduction steps, and sanitized logs if available. Do not attach credentials, personal account data, ISO/XEX/RCF assets, saves, or generated recompilation output.

## Credits

- [MindOver-Recomp](https://github.com/Maxilure/MindOver-Recomp) — game recompilation and native-renderer reference; GPL-3.0-or-later source is identified in the included notices.
- [cott-nx](https://github.com/talesaraujo/cott-nx) and [Xenia](https://github.com/xenia-project/xenia) — Switch platform code and BSD notices where applicable.
- [ReXGlue](https://github.com/rexglue/rexglue-sdk) — recompilation runtime/tooling.
- [Mesa](https://gitlab.freedesktop.org/mesa/mesa), [Nouveau](https://nouveau.freedesktop.org/), [libnx](https://github.com/switchbrew/libnx), and [devkitPro](https://devkitpro.org/) — graphics and homebrew infrastructure.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the included source revisions and notices. Credits do not imply endorsement.

## License

This is a mixed-license source tree. There is **no blanket root license**. The included MindOver-Recomp-derived files carry their upstream GPL-3.0-or-later terms; the included cott-nx SDK-derived files carry the applicable BSD-3-Clause notices. Project-local files have no public license grant in this private review repository. See [LICENSES.md](LICENSES.md) and preserve all per-component notices.

## Disclaimer

MindOver-NX is an unofficial community project and is not affiliated with, endorsed by, or sponsored by Activision, Nintendo, Microsoft, or the Crash Bandicoot rights holders. All trademarks and game copyrights belong to their respective owners. Use only game files from a copy you are legally entitled to use in your jurisdiction.
