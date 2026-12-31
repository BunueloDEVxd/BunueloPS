/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "bunuelo_fill16.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint32_t seed=1;
    _Alignas(4) uint16_t dst[1032], expected[1032];
    unsigned cases=0;
    for(unsigned offset=2;offset<=3;offset++)
        for(unsigned n=0;n<=1024;n++)
            for(unsigned c=0;c<8;c++){
                seed=seed*1664525u+1013904223u;
                uint16_t raw=c==0?0:c==1?0xffff:c==2?0x8000:c==3?0x0080:(uint16_t)(seed>>16);
                memset(dst,0xa5,sizeof dst);memset(expected,0xa5,sizeof expected);
                for(unsigned i=0;i<n;i++)expected[offset+i]=raw;
                bunuelo_fill16(dst+offset,n,raw);
                assert(!memcmp(dst,expected,sizeof dst));
                ++cases;
            }
    printf("Flat fill: %u cases, both alignments, all lengths, guard pixels intact\n",cases);
}
