# BunueloPS 1.1.03b — exact RTPS reciprocal lookup

CTR latest console log 050950 is FS0, not AUTO. Compare 19 samples
126–219 s to AUTO 045922: 58.012/59.615 emu FPS, 21.214/13.032 visual FPS;
16.404/14.821 ms execute, 4.136/2.766 ms GPU, 4.731/4.687 ms estimated
GTE. RTPS 1.120 ms, RTPT 1.225 ms, NCLIP 1.158 ms (FS0). Not controlled
identical scenes, GTE raw estimate includes profiling overhead.
1.1.03 AUTO-specific experiment not validated by the FS0 run.

One behavioral experiment: in the ARMv6 RTPS sf1/lm0 fast paths (with
and without flags), reuse the pre-existing exact normalized reciprocal
table already used for RTPT. Replace the reciprocal refinements but
keep the original final rounded multiply/clamp, invalid divide flag,
IR flags, SZ FIFO and remaining projection. No new table allocation.
Other architectures, RTPS fallback, clock, frameskip policy, PICA,
audio, save formats and RE3 compatibility unchanged.
Host check verifies 32768 normalized reciprocal entries and 2589824
quotient cases, not execution of actual ARM code. No speed claim.
Compare same CTR track in FS0 and test Pepsiman. Xenogears deferred.
