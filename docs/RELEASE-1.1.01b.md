# BunueloPS 1.1.01b — RE3 clock isolation

Physical log 20270102-033228: RE3 SLUS00923, real SCPH1001 BIOS,
JIT, PICA, 35% clock, full rendering. No state reload logged.
At 225428 ms, video FPS 16.60; at 230428 and 235428 ms, 60 emulation
FPS, zero GPU commands, zero pictures, zero visual FPS. Audio frames
continue; normal frontend exit and card saved. BIOS alone did not
prevent the reported symptom. None of these counters identifies the
instruction or mechanism that caused the missing GPU work.

One compatibility experiment: when RE3 is identified by its filename
before core initialization, request the standard PCSX3D clock "auto"
instead of 35%. CYCLE_MULT_DEFAULT=175 (~57.14%). In
frontend/libretro_core_options.h the option warns non-Auto clocks
may cause glitches or hangs. This is a hypothesis, not a confirmed fix.
No other settings change. The disc ID fallback still disables frameskip
for renamed SLUS00923 but cannot apply the pre-load clock override;
use the filename Resident Evil 3 - Nemesis (USA).cue from the log.

Use SCPH1001 and an in-game memory-card save, without loading old
save states. Repeat the sequence that caused the blackout, three times.
Enable DEV; log should report clock=auto, BIOS=REAL, FS0, JIT.
Other games retain the 35% clock. RE3 may run slower at Auto.
If the same freeze occurs, test the existing hold-X interpreter route
as a separate comparison and investigate the GPU interrupt/timing path.
No new GitHub package until stable 1.2.
