/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_FILL16_H
#define BUNUELO_FILL16_H
#include <stdint.h>
#include <string.h>
/* dst is 16-bit aligned; raw is the native representation of one LE pixel.
 * memcpy avoids aliasing between the 16-bit VRAM and the packed word. */
static inline void bunuelo_fill16(void *dst, uint32_t count, uint16_t raw)
{
    unsigned char *p = (unsigned char *)dst;
    if (!count) return;
    if ((uintptr_t)p & 2u) {
        memcpy(p, &raw, 2);
        p += 2;
        --count;
    }
    p = (unsigned char *)__builtin_assume_aligned(p, 4);
    const uint32_t pair = (uint32_t)raw | ((uint32_t)raw << 16);
    while (count >= 8) {
        memcpy(p, &pair, 4);
        memcpy(p+4, &pair, 4);
        memcpy(p+8, &pair, 4);
        memcpy(p+12, &pair, 4);
        p += 16;
        count -= 8;
    }
    while (count >= 2) {
        memcpy(p, &pair, 4);
        p += 4;
        count -= 2;
    }
    if (count) memcpy(p, &raw, 2);
}
#endif
