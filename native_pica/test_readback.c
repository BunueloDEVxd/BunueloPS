#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/plugins/gpu_pica/bunuelo_readback.h"
static unsigned morton(unsigned x,unsigned y) {
    return (x&1)|((y&1)<<1)|((x&2)<<1)|((y&2)<<2)|((x&4)<<2)|((y&4)<<3);
}
static uint16_t reference(uint16_t p) {
    return ((p>>11)&31)|(((p>>6)&31)<<5)|(((p>>1)&31)<<10)|((p&1)<<15);
}
int main(void) {
    uint16_t src[64],dst[8*16];
    for(unsigned base=0;base<65536;base+=64) {
        for(unsigned i=0;i<64;i++)src[i]=base+i;
        for(unsigned flip=0;flip<2;flip++) {
            for(unsigned i=0;i<128;i++)dst[i]=0x1234;
            bunuelo_read_tile(dst,16,src,flip);
            for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++){
                assert(dst[y*16+x]==reference(src[morton(x,flip?7-y:y)]));
                assert(dst[y*16+x+8]==0x1234);
            }
        }
    }
    puts("readback: all 65536 words, 2 orientations, stride guard PASS");
}
