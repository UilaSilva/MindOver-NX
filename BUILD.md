# Build from source — status and reproducibility

> **This private review snapshot is not independently buildable.** Do not treat the historical private build below as a reproducible public build or as a download source.

## What was tested privately

On 2026-12-02, the maintainer's isolated Windows staging copy completed 649 Ninja steps with exit code 0 and generated an ARM64/Horizon NRO and ELF. The NRO passed structural validation. The staging build used a local prebuilt Mesa/NVK Horizon SDK and existing host shader tools that are not included here. It was not physically tested on Switch. Its results are not a clean build of this repository.

No Mesa/NVK build, CMake configuration, or game recompilation was run as part of the GitHub preparation task.

## Reference revisions and tool versions

| Component | Reference used |
| --- | --- |
| MindOver-Recomp | `0b764025cf4914678f8f273e51ab919bcf921e09` |
| cott-nx | `400ed601666a9710c83153397b393a202e3bbb42` |
| ReXGlue runtime submodule | `923c1a593104d6c28747fed55122390b44e512d3` |
| ReXGlue Windows CLI | Official v0.10.0 release; ZIP SHA-256 `ad4485da853fbe932e9f5dbb643f9b5fe85dc73775ebbad4df6879fe6df0c11b` |
| Mesa/NVK source base used privately | `1a8c1a66d6fd8d65f10107c4627ffc3606ba5631` |
| devkitPro updater / libnx | 3.0.3 / 4.12.0 on the maintainer PC |
| CMake / Ninja / Python / devkitA64 GCC | 4.5.1 / 1.13.2 / 3.14.10 / 16.1.0 on the maintainer PC |

The included MindOver-Recomp and cott-nx files retain their upstream license texts and notices. The two local Mesa patches were withheld from this snapshot because their own provenance/licensing review is unfinished.

## Why this repository cannot currently build the port

1. It does not contain the redistribution-cleared Mesa/NVK Horizon SDK or host shader executables (`glslangValidator`, `spirv-opt`, `spirv-val`).
2. The two Mesa patches used by the private staging build are not included.
3. Twenty-one files with unmapped origin were withheld; some are required by the complete platform overlay.
4. The private generated game code is intentionally excluded. Every user would need to generate it locally from their own lawful XEX, and that output must remain private.
5. No clean build from this GitHub snapshot has been run or claimed.

Do not copy a private SDK, binary, generated code, or game asset into this repository to bypass these blockers. Do not use a remote service to process commercial game files.

## Game files and local code generation

Only use a copy you are legally entitled to use. The verified XEX identity is Title ID `565507FA`, Media ID `62E15E8E`, version `0.0.0.1`, 6,004,736 bytes, SHA-256 `1D61E3502C945F5742A94F439E1BC4A95CCCA978EE7058D9CAC9224D3CEC8F9D`. Other revisions are untested.

The game's original disc contents and generated C++ are not in this repository. The local development flow used the official ReXGlue v0.10.0 Windows CLI with the compatible manifest and wrote generated output to a private ignored directory. Do not commit or upload that output. The game verification/code-generation helper files are not all present in this curated snapshot; do not treat this section as a complete executable procedure.

## Reproducing the port build

There is no safe, complete set of build commands for this snapshot because required source and licensed dependencies are absent. A clean source package, Mesa/NVK license/source audit, and hardware validation would be required before claiming reproducibility or preparing an end-user release.
