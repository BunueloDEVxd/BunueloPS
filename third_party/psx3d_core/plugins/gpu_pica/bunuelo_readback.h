/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_READBACK_H
#define BUNUELO_READBACK_H
#include <stdint.h>
#include <stdbool.h>
static inline uint16_t bunuelo_pixel_ps1(uint16_t p)
{
    return (p >> 11) | (((p >> 6) & 31) << 5) |
        (((p >> 1) & 31) << 10) | ((p & 1) << 15);
}
/* Native 8x8 Morton tile, source is known aligned to its first texel. */
static inline void bunuelo_read_tile(uint16_t *dst, unsigned stride,
                                      const uint16_t *src, bool flip)
{
    static const unsigned char rows[8]={0,2,8,10,32,34,40,42};
    for (unsigned r=0;r<8;r++,dst+=stride) {
        const uint16_t *row=src+rows[flip?7-r:r];
        dst[0]=bunuelo_pixel_ps1(row[0]);  dst[1]=bunuelo_pixel_ps1(row[1]);
        dst[2]=bunuelo_pixel_ps1(row[4]);  dst[3]=bunuelo_pixel_ps1(row[5]);
        dst[4]=bunuelo_pixel_ps1(row[16]); dst[5]=bunuelo_pixel_ps1(row[17]);
        dst[6]=bunuelo_pixel_ps1(row[20]); dst[7]=bunuelo_pixel_ps1(row[21]);
    }
}
#endif
