# BunueloPS 1.1

Public release based on 1.1 beta 2, with the final version label. No emulator
core or runtime behavior changes were made after beta 2.

## Changes since 1.0
- Fixed the HOME application closing path by shutting down the GSP event thread before releasing memory.
- Stereoscopic 3D game selector, controlled with the console slider.
- Animated carousel with cover directory indexing, 24-cover LRU cache and continuous D-pad navigation.
- New AUTO audio mode using time stretching to maintain nominal playback pitch.
- Preserved JIT, PICA renderer, save states, memory cards and existing banner/icon.

## Compatibility
See [performance game list](https://docs.google.com/spreadsheets/d/1a4spGl04Ifa7b6z-9ViKsW8Kles3BkYQWuWRbdsg8Oo/edit).
Performance and compatibility vary between games, particularly demanding 3D
scenes. Resident Evil 3 inventory and other game-specific compatibility issues
remain unresolved; the list is not a claim of full compatibility.

## Installation
Back up your saves and configuration first. Install the CIA via FBI on
compatible CFW or copy the 3DSX to /3ds/BunueloPS/.
User-provided legally obtained BIOS and games are required; none included.
Title ID 000400000F5B5000 preserved; internal TMD version 1028.

## Validation
The beta 2 and final release share their runtime logic. Host tests and CIA
structural validation are not a substitute for testing on actual hardware.
Full test details are in [beta 1](RELEASE-1.1-beta1.md) and
[beta 2](RELEASE-1.1-beta2.md) notes. The final label build was not independently
tested on a physical console by the assistant.
