/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PICA_TILE_H
#define BUNUELO_PICA_TILE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool pica_tile565(uint16_t *dst,unsigned tw,unsigned th,const void *src,
                  unsigned w,unsigned h,size_t pitch);
#endif
