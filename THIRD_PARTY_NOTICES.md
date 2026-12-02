# Third-party notices and credits

MindOver-NX is an independent, unofficial homebrew project. It is not affiliated with Nintendo, Activision, Radical Entertainment, or their partners.

## MindOver-Recomp

Project: https://github.com/Maxilure/MindOver-Recomp
Revision used: `0b764025cf4914678f8f273e51ab919bcf921e09`
Role: static recompilation, game-specific PDDI/native-renderer reference, decompilation, and effects.
License: the upstream repository includes GNU GPL v3. Included source files retain the upstream license text. See `PROVENANCE.csv` for file mapping.

## cott-nx / Xenia

Project: https://github.com/talesaraujo/cott-nx
Revision used: `400ed601666a9710c83153397b393a202e3bbb42`
Role: Switch platform, Xenos command processing, Vulkan and Horizon source.
The included SDK files carry BSD-3-Clause terms and Xenia notices. The corresponding notice is retained in the source tree; see `LICENSES.md`.

## ReXGlue

Project/releases: https://github.com/rexglue/rexglue-sdk
Runtime submodule used in private builds: `923c1a593104d6c28747fed55122390b44e512d3`.
The official v0.10.0 Windows CLI was used locally but is not bundled here. Get it only from the upstream release and follow its license.

## Mesa / NVK

Source project: https://github.com/danfromtico/mesa-switch
Base revision referenced by private builds: `1a8c1a66d6fd8d65f10107c4627ffc3606ba5631`.
No Mesa/NVK binary SDK or local Mesa patch is included. The patch series is withheld pending file-level provenance and licensing review. The private SDK's third-party archive-member map is incomplete, so do not redistribute that SDK based on this note.

## devkitPro, libnx, shader tools, and FFmpeg

These tools/libraries were used or referenced in private builds, but no compiled toolchain, shader binaries, or FFmpeg binary is bundled here. Obtain each dependency from its official source and comply with its license and notices. FFmpeg components used in the private build carry LGPL-2.1-or-later obligations and the Independent JPEG Group notice; no FFmpeg binary is included.

## Commercial game files

This project does not grant rights to *Crash: Mind Over Mutant*, its executable, characters, images, music, videos, or assets. Use only files from a copy you are legally entitled to use. Never commit or attach ISO/XEX/RCF files, generated recompilation code, saves, keys, or credentials.
