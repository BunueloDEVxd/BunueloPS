/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_IRQ_SCAN_H
#define BUNUELO_IRQ_SCAN_H
#include <stdint.h>
/* Caller guarantees a nonzero snapshot. Lowest set bit first, same as the
 * original shift-and-test loop. ARMv6 lowers ctz to isolate + clz. */
static inline unsigned bunuelo_irq_pop(uint32_t *bits)
{
    uint32_t b=*bits;
#if defined(__GNUC__) || defined(__clang__)
    unsigned i=(unsigned)__builtin_ctz(b);
#else
    unsigned i=0;
    while(!(b & (1u << i)))i++;
#endif
    *bits=b & (b-1u);
    return i;
}
static inline uint32_t bunuelo_next_event(uint32_t cycle,uint32_t bits,
    const uint32_t *event_cycles,int32_t max_delta)
{
    int32_t min=max_delta;
    while(bits){
        unsigned i=bunuelo_irq_pop(&bits);
        int32_t delta=(int32_t)(event_cycles[i]-cycle);
        if(delta>0 && delta<min)min=delta;
    }
    return cycle+(uint32_t)min;
}
/* Periodic RCNT/SPU events are frequent. Min is order-independent, so
 * take these two fixed indices out of the bit-scan; all other bits remain. */
static inline uint32_t bunuelo_next_event_periodic(uint32_t cycle,uint32_t bits,
    const uint32_t *events,int32_t max_delta,unsigned rcnt,unsigned spu)
{
    const uint32_t rm=1u<<rcnt, sm=1u<<spu;
    if (bits & rm) {
        int32_t d=(int32_t)(events[rcnt]-cycle);
        if(d>0 && d<max_delta)max_delta=d;
    }
    if (bits & sm) {
        int32_t d=(int32_t)(events[spu]-cycle);
        if(d>0 && d<max_delta)max_delta=d;
    }
    return bunuelo_next_event(cycle,bits & ~(rm|sm),events,max_delta);
}
static inline int bunuelo_irq_periodic_only(uint32_t bits,unsigned rcnt,unsigned spu)
{
    return !(bits & ~((1u<<rcnt)|(1u<<spu)));
}
#endif
