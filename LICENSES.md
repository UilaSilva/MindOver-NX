# License and redistribution status

This is a mixed-source repository. **There is no blanket root license.** A file without a license grant is not automatically open source. This repository is private and prepared for owner review; its private upload is not permission to redistribute it publicly.

## Identified upstream components

- **MindOver-Recomp-derived files** included in this snapshot map to revision `0b764025cf4914678f8f273e51ab919bcf921e09`. Its root `LICENSE` is GNU GPL version 3. Included derivatives retain the upstream license file and notices. Any later public distribution must preserve the GPL terms and complete source obligations for the affected work.
- **cott-nx SDK-derived files** map to revision `400ed601666a9710c83153397b393a202e3bbb42`; the included SDK `LICENSE` provides BSD-3-Clause terms and the relevant Xenia notices. Preserve all three BSD conditions and disclaimers.
- **ReXGlue** is an external runtime/tool, not bundled as a binary here. Use the license from the exact upstream revision/package.
- **FFmpeg, Mesa/NVK and shader tools** were used in private builds, but their complete binaries/source/license payloads are not included in this repository.

## Files withheld from this snapshot

- Twenty-one source files whose origin could not be mapped to a specific upstream revision or a confirmed local license.
- Two Mesa patches whose authorship, provenance, and redistribution terms still need review.
- ISO, XEX, RCF, generated game C++, saves, logs, private NRO/ELF, and compiled dependencies.

## Project-local files

Local project source and documentation remain without a public license grant in this private snapshot. Do not apply GPL-3.0 globally or assume those files may be reused. Before changing repository visibility or creating a public release, record the owner's chosen license for each original file and resolve all third-party derivations.

`PROVENANCE.csv` is a technical file inventory, not a legal opinion or blanket permission. For individual files, consult the original component license and the source revision listed there.
