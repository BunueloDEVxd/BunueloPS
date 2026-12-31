/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "pica_tile.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned power(unsigned n){unsigned v=8;while(v<n)v*=2;return v;}
static unsigned index_ref(unsigned x,unsigned y,unsigned tw){
    unsigned k=0;
    for(unsigned b=0;b<3;b++){k|=((x>>b)&1)<<(2*b);k|=((y>>b)&1)<<(2*b+1);}
    return ((y/8)*(tw/8)+x/8)*64+k;
}
int main(void){
    const unsigned modes[][2]={{256,240},{320,240},{512,240},{640,480},{7,5},{19,23},{1024,512}};
    for(unsigned i=0;i<sizeof modes/sizeof modes[0];i++){
        unsigned w=modes[i][0],h=modes[i][1],tw=power(w),th=power(h);
        size_t pitch=w*2+3;
        uint8_t *src=malloc(pitch*h);uint16_t *dst=malloc(tw*th*2);
        assert(src&&dst);memset(src,0,pitch*h);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            uint16_t v=(uint16_t)(1+x*11+y*307);memcpy(src+y*pitch+2*x,&v,2);
        }
        assert(pica_tile565(dst,tw,th,src,w,h,pitch));
        for(unsigned y=0;y<th;y++)for(unsigned x=0;x<tw;x++){
            uint16_t expected=0;unsigned sy=th-1-y;
            if(sy<h&&x<w)memcpy(&expected,src+sy*pitch+2*x,2);
            assert(dst[index_ref(x,y,tw)]==expected);
        }
        free(src);free(dst);
    }
    puts("PICA tile: 7 modes, exact Morton placement, orientation, padding and odd pitch passed");
}
