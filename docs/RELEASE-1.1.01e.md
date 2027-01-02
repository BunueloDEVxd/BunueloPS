# BunueloPS 1.1.01e — RE3 CD-ROM orphan seek experiment

Console 1.1.01d, SLUS00923 real BIOS, JIT, FS0, auto clock:
at 293846–298894 ms, VRAM C0 read requested/consumed 16384 words,
remaining rows zero. 60 emulated FPS and zero visual FPS on freeze.
CD command 09 (Pause), IRQ 0, drive SEEK (7), status 42, reading 0,
no pending CDREAD event and repeated CDR command event. No new GPU work.

The core rejects Pause while SEEK. cdrWrite1 may replace a pending
SeekL/P second response, leaving the seek state without a completion.
That sequence is a hypothesis, not captured command history.

Restore automatic RTT (1.1.01b baseline). Only for SLUS00923, when
handling Pause with SEEK and no active reading/playback or queued
CDREAD/CDR completion, clear orphaned seek state and use the existing
Pause path (ACK then Complete). Real active seeks retain NOTREADY.
Log the recovery when triggered. Other titles unchanged. No save format
change. This is a compatibility experiment, not a verified hardware fix.
