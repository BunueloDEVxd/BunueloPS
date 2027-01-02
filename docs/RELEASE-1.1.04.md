# BunueloPS 1.1.04 — RTPT rounded multiply on ARM11

Baseline: Pepsiman Japan v1.1.03c DEV JIT AUTO clock 35,
24 intervals 62.263–178.712 s: 43.817 emulation FPS, 10.670 visual
FPS, execute 21.132 ms, GPU 7.615 ms, GTE raw estimate 7.649 ms,
RTPT 2.884 ms, MVMVA 1.132 ms. Last two intervals GPU 14.380 ms,
GTE 5.423 ms. Dino Crisis control (21 intervals): 59.751/26.139 FPS,
execute 13.501 ms, GTE raw 5.384 ms, GPU 3.641 ms. These are inclusive
timings and different scenes, not controlled comparisons.

One experiment only: in the existing exact ARMv6 RTPT reciprocal lookup
path, replace the three signed 64-bit rounded products and extraction with
SMMLAR. For reciprocal R in [65536,131072] and normalized signed N,
signed(R<<15)=(R-131072)*32768; SMMLAR on doubled N accumulating doubled N
is bit-equivalent to (R*N+32768)>>16. Negative N on zero/overflow depth
still goes through the same unsigned clamp. Both flagged and flagless
RTPT assemble the same change; flags, table, projection and slow path
are otherwise untouched. This removes six instructions from this
section (15 to 9); it does not prove a hardware speedup. No change to
RTPS, MVMVA, PICA, frame skip, clock, audio, card/save or HOME.
The host model checks all 32768 table entries and 2589824 quotient cases
before and after saturation; actual ARM execution is not validated by it.
TMD increment 1036 -> 1037, app displays 1.1.04.
Test Pepsiman same run in DEV/AUTO; Dino Crisis control; RE1 deferred.
