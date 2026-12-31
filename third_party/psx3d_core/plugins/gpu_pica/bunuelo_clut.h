/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_CLUT_H
#define BUNUELO_CLUT_H
#include <stdbool.h>
#include <stdint.h>
/* OR of the palette words. A partially reused atlas entry must remain
 * conservative if any previous tiles could contain STP texels. */
static inline bool bunuelo_clut_opaque(uint16_t bits,bool old_tiles,bool previous)
{
    return !(bits & 0x8000u) && (!old_tiles || previous);
}
static inline bool bunuelo_clut_can_opaque(bool known,unsigned depth,unsigned mask,bool decoded)
{
    return known && depth < 2 && !(mask & 3u) && decoded;
}
#endif
