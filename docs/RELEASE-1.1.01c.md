# BunueloPS 1.1.01c — RE3 DMA timing experiment

User confirms the item box goes black even in interpreter mode. Prior log
1.1.01b (20270102-034709) shows 60 emulated FPS, zero video pictures and
zero GPU command time repeatedly at the failure, even with real BIOS,
default clock and FS0. INT log 20270102-035037 is ~6 emulated FPS;
the user observed the same black screen. This does not establish the
cause or rule out all CPU bugs, but a JIT-only failure is less plausible.

One behavioral change: add RE3 USA SLUS00923 to the existing GPU slow
linked-list database. This selects the pre-existing progressive DMA
walking path when GpuListWalking is Auto. In psxdma.c it schedules
GPU DMA completion and continuation events, rather than consuming
the entire chain immediately. In gpulib/gpu.c batching is already
bypassed for progress_addr != NULL. The database includes other games
with DMA/menu timing workarounds; RE3 is a new experimental entry.
No GPU renderer, clock, audio, save format or JIT changes from 1.1.01b.
Because DMA timing changes, speed may regress in RE3. No other game
receives the new hack.

DEV-only hw_diag adds read-only shadow register samples once per existing
5s interval: effective walking, I_STAT, I_MASK, DMA2 MADR/BCR/CHCR, DICR,
GPUSTAT shadow, pending events, GPU-idle delta and CP0 SR/CAUSE.
The values are snapshots, not an instruction or event trace.
PICA renderer is otherwise unchanged; not proof that the GPU caused it.

Test with JIT, real BIOS and Auto clock. Open item box from in-game save
(not a previous save state if possible); repeat 3 times. If black, wait
10-15s then exit from bottom UI and provide log. Verify hw_diag walk=1.
