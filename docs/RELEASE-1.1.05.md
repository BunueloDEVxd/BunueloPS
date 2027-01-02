# BunueloPS 1.1.05 — 1.1.03c baseline, HOME and selector
The user measured lower perceived performance with 1.1.04b and chose
1.1.03c as the baseline. Reverted 1.1.04 SMMLAR RTPT and 1.1.04b
MVMVA CV3, TEV0 cache and full-card comparison changes. Retain 03c
RTPS lookup, JIT DEV-only GTE profiling and previous compatibility fixes.

Selector:
- Previous code freed all decoded covers, the art-directory index and
  rotated background on launching a game. Now keep only the selected
  five visible decoded/negative entries and the bounded index; free
  other decoded art and the temporary rotated background. On return
  visible art does not require a new SD lookup or decode. Final app exit
  still frees all. Retained heap: up to 5*32KiB plus index names.
- Show localized starting/returning status before synchronous operations.
  Replace blocking all-keys-release loop with per-key suppression of
  buttons already held at return. New inputs and APT/slider events remain
  live. Log PICA init, game load, close timing and previous selector draw.
- Avoid redundant lifecycle card save if the primary file was verified
  and core generation has not changed. Counter increment is in SaveMcd,
  covering SIO and HLE; invalidation on state load, failed or backup-only
  persistence. New cards and new writes still use atomic full write.
  No RAM snapshot or 1.1.04b content-equality autosave logic survives.
  Confirmation opening no longer forces a separate extra card write.
  Synchronous SD/CD/JIT startup/teardown still takes time.

HOME:
- At suspend, finish opened frame but omit redundant wait for both
  VBlank events; Citro3D 1.7.1 C3Di_AptEventHook waits/drains GX queue
  then disables VBlank callbacks before APT releases GPU rights.
- If APT cancels an already suspended game, detach Citro3D through
  C3D_Fini while GSP is still initialized (SDK RenderQueueExit waits
  the already-drained queue, clears callback, unbinds it, disables
  VBlank hooks, destroys targets). No draw, core GPU teardown, frame
  sync or reactivation on cancelled path. gfxExit still joins GSP.
  If physical rights unavailable without prior suspend, use previous
  no-GPU path. NDSP stops in original suspend hook.
- DEV log flushes at HOME begin/end and records C3D_Fini begin/return.
  Actual long-session crash cause not established without fresh dump.
- Sources inspected: libctru v2.7.0 source/services/apt.c, ndsp/ndsp.c,
  gfx.c; citro3d v1.7.1 source/base.c, renderqueue.c from devkitPro repos.

CIA TMD 1039; same Title ID; CIA and 3DSX. Do not publish until
physical tests: return/select/relaunch repeatedly, HOME after extended
play, resume, HOME then open another app. Save/restore real card and
check RE3. If crash, send Luma ARM11 dump, bunuelo.log and home-exit.log.
