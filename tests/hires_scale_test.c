#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "cspace.h"
static uint16_t rgb(uint16_t p){
    return ((p&31)<<11)|((p&0x3e0)<<1)|((p&0x7c00)>>10);
}
int main(void){
    uint16_t src[512];_Alignas(4) uint16_t dst[322];
    static const unsigned map[10]={0,2,4,5,7,8,10,12,13,15};
    for(unsigned x=0;x<512;x++)src[x]=(uint16_t)((x*1237+17)&0x7fff);
    src[0]=31;src[511]=0x7c00;
    dst[320]=0xcafe;dst[321]=0xbeef;
    bgr555_to_rgb565_512_to_320(dst,src,320);
    for(unsigned x=0;x<320;x++)assert(dst[x]==rgb(src[(x/10)*16+map[x%10]]));
    assert(dst[0]==0xf800&&dst[319]==0x001f);
    assert(dst[320]==0xcafe&&dst[321]==0xbeef);
    puts("Hi-res 512 -> 320: full-width patterned line, both edges and output bounds passed");
}
