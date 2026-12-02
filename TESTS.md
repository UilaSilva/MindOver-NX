# Test status — version 1.0.0

## Owner-reported Switch OLED testing

The project owner reports that the v1.0.0 application opened on a physical Switch OLED and that startup, the main menu, gameplay in initially tested regions, audio, controls, save/load, and mutant possession worked. The owner reports improved performance, with small stutters during some enemy defeat effects at stock clocks.

These statements are owner-reported evidence. The packaging work did not repeat the test on the console. The full campaign, local co-op, 60 FPS, and a stable 30 FPS target are not confirmed.

## Host/build checks completed during packaging

- Existing ELF is ELF64 little-endian AArch64 (EM_AARCH64=183).
- The renamed private NRO has a valid NRO0/ASET structure.
- NACP title, version, and author were read back from the NRO.
- The JPEG icon was extracted from ASET and compared byte-for-byte with the private 256x256 source image.
- The NRO0 image payload was byte-identical to the previously validated NRO.
- The final NRO was not tested on the Switch after changing its title/icon metadata. The Homebrew Menu rendering of the new icon/title remains unverified on hardware.
- A clean build from the public source folder was not performed; see BUILD.md.