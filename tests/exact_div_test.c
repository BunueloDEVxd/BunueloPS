// SPDX-License-Identifier: GPL-2.0-or-later
#include "bunuelo_exact_div.h"
#include <assert.h>
#include <stdio.h>
#include <limits.h>
int main(void){
    uint32_t state=0x193d786au;
    unsigned count=0;
    for(int32_t d=1;d<=1024;d++){
        int32_t edge[]={INT32_MIN,INT32_MIN+1,-d-1,-d,-d+1,-1,0,1,d-1,d,d+1,INT32_MAX-1,INT32_MAX};
        for(unsigned i=0;i<sizeof(edge)/sizeof(edge[0]);i++){assert(bunuelo_exact_div(edge[i],d)==edge[i]/d);count++;}
        for(unsigned i=0;i<16384;i++){
            state=state*1664525u+1013904223u;
            int32_t n=(int32_t)state;
            assert(bunuelo_exact_div(n,d)==n/d);count++;
        }
    }
    for(int32_t d=-512;d<0;d++)assert(bunuelo_exact_div(12345678,d)==12345678/d);
    printf("Exact division: %u positive-denominator comparisons + 512 negative fallback checks passed\n",count);
}
