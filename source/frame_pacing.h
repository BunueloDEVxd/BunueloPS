/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_FRAME_PACING_H
#define BUNUELO_FRAME_PACING_H
#include <stdint.h>
#include <stdbool.h>
// Carry at most four frame periods of debt. If accumulated debt exceeds
// the limit, resynchronize; never try to replay seconds of lost wall time.
static inline uint64_t frame_deadline(uint64_t previous,uint64_t period,uint64_t now){
    uint64_t next=previous+period;
    if(now>next&&now-next>4*period)return now;
    return next;
}
// Do not request GPU skipping just because work is near its frame budget.
// Separate engagement and release thresholds prevent rapid mode changes.
static inline bool frame_skip_pressure(bool active,uint64_t work,uint64_t period){
    if(!period)return false;
    if(active)return work>=period*90/100;
    return work>period*110/100;
}
#endif
