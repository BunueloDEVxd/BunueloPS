/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PICA_RASTER_H
#define BUNUELO_PICA_RASTER_H
#include "../third_party/pcsx_rearmed/plugins/gpu_unai/bunuelo_pica_rect.h"
#include "../third_party/pcsx_rearmed/plugins/gpu_unai/bunuelo_pica_sprite.h"
bool pica_raster_sprite_ready(void);
bool pica_raster_sprite(uint16_t *dst,const uint8_t *src,const uint16_t *clut,unsigned w,unsigned h,unsigned depth,unsigned odd);
bool pica_raster_start(void);
void pica_raster_stop(void);
bool pica_raster_rects(uint16_t *vram,const BunueloPicaRect *r,unsigned n);
void pica_raster_report(void);
#endif
