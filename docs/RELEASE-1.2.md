# BunueloPS 1.2

Stable release based on the developer build 1.1.05, confirmed working by the console tester. The core is based on 1.1.03c; the 1.1.04 and 1.1.04b performance experiments were reverted.

## What's new since 1.1
- Developer mode: L + R + SELECT in the game selector enables diagnostic information.
- Resident Evil 3 (USA, SLUS00923): fix for the item box/inventory freeze.
- Mortal Kombat Trilogy: audio and performance confirmed working in the 1.1.01e test.
- CTR AUTO frameskip cadence adjustment and exact RTPS reciprocal lookup; GTE profiling code is omitted from JIT output outside developer mode.
- Faster selector transitions by retaining visible cover entries and the cover index, displaying loading/closing status, and avoiding redundant memory card writes.
- Revised HOME suspension and cancelled-application cleanup; the tester confirmed the development build worked.
- No new core, rendering, clock or audio behavior changes since 1.1.05. No quantified global performance increase is claimed.

## Installation
- CIA: install BunueloPS.cia through FBI on compatible custom firmware.
- 3DSX: extract the SD ZIP and copy its 3ds directory to the SD root.
- Keep your existing BIOS, games, covers and saves. Back up saves first.
- Title ID remains 000400000F5B5000. CIA TMD version is 2048 (internal monotonic installer version; public version remains 1.2).
- BIOS and game images are not included.

## Known limitations
- Visual FPS, audio, and compatibility remain game- and scene-dependent, especially for demanding 3D scenes on Old 3DS.
- Not all games or regions have been retested.
- See [compatibility reports](../COMPATIBILITY.md).
- The HOME and selector fixes were validated by the tester on 1.1.05; 1.2 changes version labels and CIA version metadata only.
