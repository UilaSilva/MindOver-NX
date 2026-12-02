# Provenance inventory

`PROVENANCE.csv` lists relative path, size, and SHA-256 for each included payload file except itself. It also records upstream revision/path and comparison results where available. `SHA256SUMS.txt` excludes itself and `PROVENANCE.csv`; the provenance inventory includes the checksum file and excludes only itself.

The inventory describes this curated private review snapshot, not every file in the maintainer's private project. The original prepared folder contained 21 files with unmapped origin and two Mesa patches under licensing review; these are not in this GitHub snapshot. No private game data, generated code, binaries, or caches are included.

Upstream revisions: MindOver-Recomp `0b764025cf4914678f8f273e51ab919bcf921e09`; cott-nx `400ed601666a9710c83153397b393a202e3bbb42`; Mesa/NVK base referenced by private test builds `1a8c1a66d6fd8d65f10107c4627ffc3606ba5631` (Mesa patches intentionally withheld).

Provenance is technical documentation, not legal advice. See `LICENSES.md` before any public redistribution.
