/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_ADAPTIVE_QUALITY_H
#define BUNUELO_ADAPTIVE_QUALITY_H
#include <stdint.h>
/* 0: baseline; 1: approximate lighting/dither; 2: also approximate textured Gouraud shading.
 * At most one transition per dwell; recover more slowly than we degrade.
 * Inputs are WORK ticks (sleep excluded), averaged by caller. */
typedef struct { unsigned level, high, low, dwell; } AdaptiveQuality;
static inline unsigned adaptive_update(AdaptiveQuality *a,uint64_t work,uint64_t period){
    if(!period)return a->level;
    if(a->dwell){a->dwell--;return a->level;}
    unsigned threshold=a->level==0?97:108;
    if(a->level<2 && work>period*threshold/100){
        a->low=0;
        if(++a->high>=16){a->level++;a->high=0;a->dwell=30;}
    }else if(a->level>0 && work<period*72/100){
        a->high=0;
        if(++a->low>=75){a->level--;a->low=0;a->dwell=60;}
    }else a->high=a->low=0;
    return a->level;
}
#endif
