/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_GTE_PROFILE_H
#define BUNUELO_GTE_PROFILE_H
#include <stdint.h>
enum { BPS_GTE_RTPS, BPS_GTE_RTPT, BPS_GTE_MVMVA, BPS_GTE_NCLIP,
       BPS_GTE_LIGHT, BPS_GTE_OTHER, BPS_GTE_GROUPS };
typedef struct {
    unsigned calls[BPS_GTE_GROUPS], samples[BPS_GTE_GROUPS];
    unsigned long long ticks[BPS_GTE_GROUPS];
} BunueloGteProfile;
static inline unsigned bunuelo_gte_group(unsigned opcode)
{
    switch(opcode&63u){
    case 0x01:return BPS_GTE_RTPS;
    case 0x30:return BPS_GTE_RTPT;
    case 0x12:return BPS_GTE_MVMVA;
    case 0x06:return BPS_GTE_NCLIP;
    /* Normal/color/depth-cue lighting calculations. */
    case 0x13:case 0x14:case 0x16:case 0x1b:case 0x1c:
    case 0x1e:case 0x20:case 0x3f:return BPS_GTE_LIGHT;
    default:return BPS_GTE_OTHER;
    }
}
static inline int bunuelo_gte_sample(uint32_t *state)
{
    *state=*state*1664525u+1013904223u;
    return (*state>>27)==0;
}
static inline double bunuelo_gte_est_ticks(const BunueloGteProfile *p,unsigned group)
{
    return p->samples[group] ? (double)p->ticks[group]*p->calls[group]/p->samples[group] : 0.0;
}
#endif
