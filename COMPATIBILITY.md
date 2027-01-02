# BunueloPS — Game Compatibility List

Compatibility reports for **Old Nintendo 3DS**. Results below were recorded during the **1.1 beta 1** testing cycle, with frameskip set to **AUTO**. The 1.1 release includes audio and selector improvements; individual results must be retested before changing these classifications.

Visual FPS indicates displayed frames, not necessarily emulation speed. Performance can vary by scene, game region, settings and console.

## Compatibility status

| Status | Meaning |
| --- | --- |
| 🟢 Perfect | No significant issues reported during testing. |
| 🟢 Stable | Playable with minor issues. |
| 🟡 Unstable | Playable but with noticeable performance or compatibility problems. |
| 🔴 Unplayable | Severe issues or insufficient performance. |

## Tested games

| Game | Visual FPS | Frameskip | Audio | Graphics / notes | Saving | Status |
| --- | --- | --- | --- | --- | --- | --- |
| Tomb Raider | 30 | AUTO | Good | Good | Works | 🟢 Perfect |
| Mortal Kombat Trilogy | 60 | AUTO | Noise in menus | Good | Works | 🟢 Stable |
| Dino Crisis | 24–30 | AUTO | Low pitch in demanding scenes | Good; slow cutscenes | Works | 🟡 Unstable |
| Resident Evil 2 | 13–30 | AUTO | Low pitch in demanding scenes | Good; slowdowns with multiple characters | Works | 🟡 Unstable |
| Silent Hill | 11–23 | AUTO | Low pitch in demanding scenes | Good | Works | 🟡 Unstable |
| Crash Team Racing | 7–20 | AUTO | Slow | Good | Works | 🟡 Unstable |
| Pepsiman | 15 | AUTO | Slow | Good | Works | 🔴 Unplayable |
| Resident Evil 3: Nemesis | 11–30 | AUTO | Low pitch in demanding scenes | Item box freezes the game; interface not displayed. Slowdowns with multiple characters. | Works | 🔴 Unplayable |

**Total:** 8 games — 1 perfect, 1 stable, 4 unstable, 2 unplayable.

## 1.2 testing updates

The table above is a historical 1.1 beta 1 snapshot, not a full 1.2 retest. The following observations were recorded during the 1.2 development cycle on Old 3DS:

| Game / issue | New observation | Build |
| --- | --- | --- |
| Resident Evil 3: Nemesis (USA, SLUS00923) | Item box/inventory fix confirmed by the tester. Full-game compatibility not established. | 1.1.01e |
| Mortal Kombat Trilogy (USA, SLUS00330) | Tester reported perfect audio and performance; final logged sample 59.60 visual FPS. | 1.1.01e |
| Crash Team Racing | AUTO cadence and RTPS/JIT changes retained; no controlled performance gain established. | 1.1.03c |
| HOME and game selector | Tester confirmed the final development build worked. | 1.1.05 |

Other historical classifications remain pending a new game-specific test. Please report results against 1.2.

## Submit a compatibility report

Open an [issue](https://github.com/BunueloDEVxd/BunueloPS/issues) with the following information:

- Game title and region:
- Console model (Old / New 3DS):
- BunueloPS version:
- Visual FPS (range and scene):
- Frameskip and audio mode:
- Audio:
- Graphics:
- In-game saving / save states:
- Crashes or freezes:
- Overall status:
- Additional notes:

Please do not attach BIOS files or game images. Reports are community observations, not guarantees of full-game compatibility.
