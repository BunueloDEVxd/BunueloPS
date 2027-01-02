# BunueloPS 1.1.01d — RE3 VRAM tracking isolation

1.1.01c console log shows GPU walking active, but at ~41.9 s video=0,
GPU command time=0. DMA2 CHCR=00000200 (start bit clear) and MADR=8019c000
after a VRAM->RAM DMA, no outstanding GPU DMA event; pending=0x802
(CDR command event and counter). These snapshots do not prove that
GPU read data or CD state caused the game to stop drawing.
The previous progressive DMA test failed to prevent the black screen and
the recorded scene throughput was lower (not controlled A/B).
Revert its game database entry. Relative to 1.1.01b the single new
behavioral experiment is use existing PICA_DEBUG_RTT_OLD for RE3 only,
preventing transition to fine RTT tracking. This exercises the older
readback/cache path, not a different renderer. Could regress graphics
or performance; no claim of fix. Other games retain normal auto tracking.
New DEV-only snapshot includes EPC/RA, CD command/IRQ/FIFO, upcoming
CD events, C0 rect and GPU DMA read requested/consumed words.
Snapshots cannot establish a full execution trace. No save format change.
Use JIT, Auto, real BIOS, DEV; open baul from a clean in-game save
rather than cross-version state if possible. Wait 15 seconds if black.
