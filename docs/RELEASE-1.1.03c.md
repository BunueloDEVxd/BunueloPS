# 1.1.03c — remove GTE profiling emission in normal mode

CTR 051925 (1.1.03b, AUTO/clock35/DEV) vs 045922 (1.1.01e AUTO):
19 intervals 126–219 s: 59.635/59.615 EMU, 13.538/13.032 VID,
14.937/14.821 ms execute, 1.120/1.122 ms RTPS raw estimate.
No demonstrated RTPS gain. Existing exact table change retained;
not claiming a speed gain. On latest run sampled execute 15.994 ms,
unsampled 14.762 ms (not a causal measurement: workloads can differ).

Single change: remove both GTE instrumentation calls AND their runtime
guards from generated JIT code when DEV is off. Gate code emission,
not merely timing at runtime. Set flag before retro_init, which clears
translation cache on init; DEV only toggled in selector. DEV emission
and measurements remain unchanged; normal log still provides FPS,
audio, generic timings, frameskip. Suppress GTE-specific rows when off
rather than report misleading zeros.
No change to GTE arithmetic, PICA, clock, frameskip, audio or saves.
Expected benefit applies to all JIT titles, not interpreter.
A/B same track FS0: 1.1.03b DEV off vs 1.1.03c DEV off. Normal mode
buffers log, exit to selector to persist. Inspect both logs.
