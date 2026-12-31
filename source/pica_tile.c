/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "pica_tile.h"
#include <string.h>
static unsigned morton3(unsigned x,unsigned y){
    return (x&1)|((y&1)<<1)|((x&2)<<1)|((y&2)<<2)|((x&4)<<2)|((y&4)<<3);
}
bool pica_tile565(uint16_t *dst,unsigned tw,unsigned th,const void *src,
                  unsigned w,unsigned h,size_t pitch){
    if(!dst||!src||!w||!h||w>tw||h>th||tw<8||th<8||tw>1024||th>512||
       (tw&(tw-1))||(th&(th-1))||pitch<w*2)return false;
    const uint8_t *in=src;
    for(unsigned by=0;by<th;by+=8)
        for(unsigned bx=0;bx<tw;bx+=8){
            uint16_t *out=dst+(size_t)by*tw+bx*8;
            // Texture origin is bottom-left; source origin is top-left.
            if(bx+8<=w && th-by<=h){
                // Every 2x2 quad is a contiguous four-pixel Morton block.
                for(unsigned y=0;y<8;y+=2){
                    const uint8_t *r0=in+(size_t)(th-1-by-y)*pitch+bx*2;
                    const uint8_t *r1=r0-pitch;
                    for(unsigned x=0;x<8;x+=2){
                        unsigned off=morton3(x,y);
                        memcpy(out+off,r0+x*2,4);
                        memcpy(out+off+2,r1+x*2,4);
                    }
                }
            }else if(bx>=w||th-by-8>=h){
                memset(out,0,128);
            }else{
                for(unsigned y=0;y<8;y++)
                    for(unsigned x=0;x<8;x++){
                        unsigned sx=bx+x,sy=th-1-(by+y);
                        uint16_t v=0;
                        if(sx<w&&sy<h)memcpy(&v,in+(size_t)sy*pitch+sx*2,2);
                        out[morton3(x,y)]=v;
                    }
            }
        }
    return true;
}
