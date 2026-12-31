/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Exact counter scheduling/reset, included after Rcnt and Rc* definitions.
 * No event is skipped or coalesced; all arithmetic retains 32-bit wrap. */
#ifndef BUNUELO_RCNT_FAST_H
#define BUNUELO_RCNT_FAST_H
#include <stdint.h>

static inline int32_t bunuelo_rcnt_delta(const Rcnt *r, uint32_t now)
{
    return (int32_t)(r->cycle - (now - r->cycleStart));
}

static inline uint32_t bunuelo_rcnt_next(const Rcnt *r, uint32_t now)
{
    int32_t a = bunuelo_rcnt_delta(r+0, now);
    int32_t b = bunuelo_rcnt_delta(r+1, now);
    int32_t c = bunuelo_rcnt_delta(r+2, now);
    int32_t d = bunuelo_rcnt_delta(r+3, now);
    int32_t ab = a < b ? a : b;
    int32_t cd = c < d ? c : d;
    int32_t min = ab < cd ? ab : cd;
    return min < 0 ? 0u : (uint32_t)min;
}

/* Returns the IRQ bits to OR into I_STAT after the reset. No callbacks run
 * during a reset; the old single-threaded state transition is preserved. */
static inline uint32_t bunuelo_rcnt_reset(Rcnt *r, uint32_t now)
{
    uint32_t mode = r->mode | RcUnknown10;
    uint32_t rate = r->rate;
    uint32_t overflow = rate << 16;
    uint32_t irq = 0;
    if (r->counterState == CountToTarget) {
        uint32_t elapsed = now - r->cycleStart;
        if (mode & RcCountToTarget) {
            uint32_t advance = r->target * rate;
            elapsed -= advance;
            r->cycleStart += advance;
        } else {
            r->cycle = overflow;
            r->counterState = CountToOverflow;
        }
        if ((mode & RcIrqOnTarget) &&
            ((mode & RcIrqRegenerate) || !r->irqState)) {
            irq = r->irq;
            r->irqState = 1;
        }
        mode |= RcCountEqTarget;
        if (elapsed < overflow) {
            r->mode = (uint16_t)mode;
            return irq;
        }
    }
    if (r->counterState == CountToOverflow) {
        uint32_t elapsed = now - r->cycleStart - overflow;
        uint32_t target = r->target * rate;
        r->cycleStart += overflow;
        if (elapsed < target) {
            r->cycle = target;
            r->counterState = CountToTarget;
        }
        if ((mode & RcIrqOnOverflow) &&
            ((mode & RcIrqRegenerate) || !r->irqState)) {
            irq |= r->irq;
            r->irqState = 1;
        }
        mode |= RcOverflow;
    }
    r->mode = (uint16_t)mode;
    return irq;
}
#endif
