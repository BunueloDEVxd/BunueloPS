/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PICA_SPRITE_H
#define BUNUELO_PICA_SPRITE_H
#include <stdint.h>
#include <stdbool.h>
#define BUNUELO_SPRITE_SIDE 128
typedef bool (*BunueloPicaSprite)(uint16_t *dst,const uint8_t *src,const uint16_t *clut,
    unsigned w,unsigned h,unsigned depth,unsigned odd);
// Source bounds and aliasing must already be validated by the caller.
static inline void bunuelo_sprite_decode(uint16_t *out,const uint8_t *src,const uint16_t *clut,
    unsigned w,unsigned h,unsigned depth,unsigned odd){
    for(unsigned y=0;y<h;y++){
        const uint8_t *row=src+y*2048;
        for(unsigned x=0;x<w;x++){
            unsigned i=x+odd;
            out[y*w+x]=clut[depth==4?((row[i>>1]>>((i&1)*4))&15):row[x]];
        }
    }
}
#endif
