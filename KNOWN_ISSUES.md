# Known issues — v1.0.0 private review snapshot

- No NRO is hosted in this repository. The installation guides describe an unverified external reference and assume an authorized working NRO.
- A fresh independent SD installation has not been physically validated. The game verifier checks the XEX and 13 RCF file sizes, not all game resources.
- The owner reports small stutters during some enemy defeat effects at stock clocks.
- This curated repository is not a complete or independently buildable source release.
- A matching Mesa/NVK Horizon SDK and host shader tools are not packaged.
- Two Mesa patches and 21 source files with unmapped origin were withheld pending provenance/license review.
- The isolated private test build was structurally validated but not run on the Switch during public packaging.
- The owner's private v1.0.0 OLED results are owner-reported and were not independently reproduced for this repository.
- Only XEX Title ID `565507FA`, Media ID `62E15E8E`, version `0.0.0.1` was checked; other releases and updates are untested.
- The full campaign, local co-op and stable 30/60 FPS are not confirmed.
- The Switch controls were reported functional, but a complete public button mapping is not available.

See [BUILD.md](BUILD.md), [LICENSES.md](LICENSES.md), and [PUBLICATION-SCOPE.md](PUBLICATION-SCOPE.md).
