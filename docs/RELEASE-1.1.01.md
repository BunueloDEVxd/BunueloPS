# BunueloPS 1.1.01 — 1.2 development route

Experimental candidate based on 1.1. Title ID unchanged (000400000F5B5000),
TMD version 1029. No claim that RE3 is fixed on hardware.

## Developer mode

Hold L + R and press SELECT on the game selector. Repeat to disable.
This is a session switch; it resets on application restart. No new public
settings or changes to input mapping. The bottom screen shows selector
diagnostics (cover directory scans, number of games, stereo state) and,
during play, visual FPS (VID), emulated frames per second (EMU), JIT/INT,
PICA and target draw percentage (not a measured display percentage).
The second line alternates core/GPU/SPU times and output/DSP time, audio
ratio and cumulative underruns. GPU and SPU are included in CORE, not
additional time; GPU/SPU estimates span the current 5-second log window.
The panel preserves the touch controls. Save/load feedback temporarily
replaces the detail line. DEV writes each completed 5-second profiling report
to SD, unlike the normal RAM-buffered policy. Such writes can introduce
short pauses, so measure performance with DEV disabled for controlled A/B.
The last completed interval survives a subsequent hang if the SD write
completed; it cannot capture a hang inside retro_run itself.

## Resident Evil 3 — compatibility experiment

Source observation: gpulib/gpu.c do_cmd_list_skip can discard primitives
before an eventual VRAM copy or read. Transfers themselves are already
protected, but previously skipped drawing cannot be reconstructed.
Hypothesis: interface/baúl failure may be related to skipped drawing;
no RE3 console trace is available to establish the cause.
For recognized RE3 filenames (Resident Evil 3, Biohazard 3, RE3 Nemesis,
RE3.cue/chd/pbp/iso) and disc executable ID SLUS00923, force FS0 at launch.
If the game is renamed and undetected, select FS0 in Settings or rename
the image/cue pair correctly; use the log to see whether the profile matched.
The configured frameskip for other games is not changed. Core clock,
PICA accuracy, JIT, audio, HOME handling and saved data unchanged.
Full rendering may reduce FPS for RE3. This is a compatibility isolation
test, not proof that the freeze is corrected.

## Test on physical hardware

1. Back up SD saves/config; install the CIA over 1.1 or run the 3DSX.
2. Enable DEV. Load RE3; confirm D100% (FS0), JIT and PICA.
3. From an in-game save before entering the inventory or storage box,
   open/close inventory and box, transfer an item, exit and re-enter both
   at least 3 times. Note whether input/audio continue if the picture freezes.
4. Copy /3ds/BunueloPS/bunuelo.log **before launching another game**.
   If the console hangs and needs reboot, copy it before the next launch;
   a partial log may end before the failure.
5. Test Dino Crisis inventory and Castlevania as regression checks.
   If RE3 still hangs, the next isolation test is JIT vs interpreter and
   clock/VRAM diagnostics. Holding X while launching is existing INT override;
   interpreter is expected to be very slow.

## Route to 1.2

- 1.1.01: DEV and RE3 compatibility experiment, physical validation pending.
- 1.1.02: Mortal Kombat Trilogy audio noise; separate SPU, output stretch
  and buffer underruns, reproduce on identical scene; test audio modes.
- 1.1.03: CTR and Pepsiman 3D; measure GTE, renderer, transfers and JIT.
- 1.1.04: multiple animated characters; optimize measured dominant
  GTE/JIT/renderer path, compare visual FPS and emulation speed.
- 1.1.05: long-session HOME crash, inspect dump against exact ELF, APT/DSP/GSP
  lifecycle, memory/stack and prolonged suspend/close tests.
- 1.2: publish after compatibility, audio and HOME regression tests.
