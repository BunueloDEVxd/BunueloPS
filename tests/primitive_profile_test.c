/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "bunuelo_primitive_prof.h"
int main(void)
{
    unsigned counts[BPR_COUNT+1]={0};
    for(unsigned c=0;c<256;c++)counts[bunuelo_primitive_class(c)]++;
    assert(counts[BPR_FLAT_TEX]==8 && counts[BPR_GOURAUD_TEX]==8);
    assert(counts[BPR_SPRITE]==16 && counts[BPR_POLY_UNTEX]==16);
    assert(counts[BPR_TILE]==16 && counts[BPR_LINE]==32);
    assert(counts[BPR_FILL]==1 && counts[BPR_STATE]==6);
    assert(counts[BPR_COUNT]==153);
    assert(bunuelo_primitive_class(0x2c)==BPR_FLAT_TEX);
    assert(bunuelo_primitive_class(0x3c)==BPR_GOURAUD_TEX);
    assert(bunuelo_primitive_class(0x64)==BPR_SPRITE);
    assert(bunuelo_primitive_class(0xa0)==BPR_COUNT);
    assert(bunuelo_texture_class(0,0)==BPR_TOTAL);
    for(unsigned depth=1;depth<=3;depth++){
        unsigned cf=depth<<5,base=BPR_COUNT+(depth-1)*BPR_TEX_MODES;
        assert(bunuelo_texture_class(cf,0)==base);
        assert(bunuelo_texture_class(cf|1,0)==base+1);
        assert(bunuelo_texture_class(cf|0x201,0)==base+2);
        assert(bunuelo_texture_class(cf|0x81,0)==base+3);
        assert(bunuelo_texture_class(cf|0x281,0)==base+4);
        assert(bunuelo_texture_class(cf|0x200,1)==base+5);
        assert(bunuelo_texture_class(cf|0x11e|1,0)==base+1);
    }
    uint32_t state=0x9e3779b9u; unsigned samples=0;
    for(unsigned i=0;i<160000;i++)samples+=bunuelo_primitive_sample(&state);
    assert(samples>9500 && samples<10500);
    BunueloPrimitiveProfile p={160,10,20000};
    assert(bunuelo_primitive_ms(&p,4,1000.0)==80.0);
    p.samples=0;assert(bunuelo_primitive_ms(&p,4,1000.0)==-1.0);
    p.commands=0;assert(bunuelo_primitive_ms(&p,4,1000.0)==0.0);
    printf("primitive profile classifier, sparse sampling and estimate OK (%u/160000)\n",samples);
}
