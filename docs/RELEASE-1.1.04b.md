# BunueloPS 1.1.04b — final 1.1.04 trial (combined)

Measurements: Pepsiman Japan, DEV/AUTO, between 60 and 153 seconds
(18 intervals v1.1.03c, 19 v1.1.04): 44.730/44.458 EMU FPS,
10.806/10.760 visual FPS, execute 20.732/20.878 ms, GPU
6.888/6.991 ms, RTPT 3.5935/3.5827 us per call (raw inclusive).
CTR DEV/AUTO at 75% draw level, 126–219.5 s (11/14 intervals):
59.697/58.610 EMU FPS, 15.300/14.138 visual FPS, GPU 3.098/3.360 ms.
No proven RTPT speedup. Dino Crisis ran with DEV off in 1.1.04, so not an
equivalent control. All three runs ended with a saved card.
Autosave took up to 1325 ms (Pepsiman) and 1335 ms (Dino Crisis).
Sources: console logs 055128, 063321, 051925, 063320, 054934, 064142.

Combined changes to finish 1.1.04:
- PICA TEV0: avoid re-emitting identical color/alpha combiner state across
  blend/mask/pass changes; preserve alpha blend, test, scissor, texture
  bindings, mask pass invalidation and ordering. New tev=reused/applied
  counters in PICA stats. 14400 equivalent-state pairs checked.
- ARM11 MVMVA cv3: for SF=1 use Z product followed by exact 64-bit
  SMLALD XY pair; for SF=0 use SMLAD modulo 2^32. No changes to other
  GTE mode semantics, flags or saturations. Existing MAC/light model
  checks signed packed products including extreme values; ELF confirms
  selected instructions. Existing RTPT experiment retained.
- Memory card: exact 128 KiB snapshot after successful primary load/write;
  skip an automatic SD write only when all bytes still match. Invalidate
  on new game, failed write, or backup recovery. Explicit state/pause/HOME
  and final saves unchanged; real changes may still cause stalls. Existing
  atomic replacement/backup retained. No background thread introduced.
  Logs include unchanged=1 for skipped autosaves.

No change to clock, frameskip, resolution, audio, compatibility overrides,
or HOME lifecycle. TMD 1038, same Title ID.
Host tests and CIA structural checks do not validate console performance.
No public release; validate Pepsiman, CTR, Dino Crisis and saves; then
continue with 1.1.05 HOME debugging.
