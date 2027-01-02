# 1.1.03 — CTR AUTO frame cadence experiment

Xenogears deferred, MKT audio already validated with 1.1.01e, RE3 fix retained.
Two CTR USA SCUS94426 logs are AUTO clock 35, real BIOS, JIT.
From samples 120–232 s: latest 045922 at 75% level: 11 intervals,
59.72 emu/15.13 visual FPS, 14.789 ms execute, 3.007 ms GPU.
At 50%: 9 intervals, 59.52 emu/10.58 visual FPS, 14.794 ms execute,
2.441 ms GPU. Not controlled scenes. Older log supports similar pattern.
The exact unchanged AUTO 100->75 first reduction requires 2 successive
24-vblank windows >100% budget. For SCUS94426 only, 75->50 now waits
4 instead of 2 such windows; >120% remains immediate 50%; recovery
and manual skip unchanged. This reduces short overload-triggered
50% cadence, but sustained overload still protects audio/speed.
May slow emulation for up to an extra ~0.8 s during moderate overload;
no claimed improvement until same-track console comparison.
No GPU, GTE, clock, audio, save or other-game behavioral changes.
Test CTR in AUTO on same track, then Pepsiman baseline; private ZIP.
