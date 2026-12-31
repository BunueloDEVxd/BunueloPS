/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef OLDPSX_VIDEO_H
#define OLDPSX_VIDEO_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <libretro.h>
#define SCREEN_W 400
#define SCREEN_H 240
#define VIDEO_ACTIVE_W 320
#define VIDEO_BORDER_W 40
typedef struct { uint16_t *pages[2]; unsigned next; } BlitPageCache;
void blit_page_reset(BlitPageCache *cache);
bool blit_psx_cached(BlitPageCache *cache,uint16_t *dst,const void *src,unsigned w,unsigned h,size_t pitch,enum retro_pixel_format fmt,bool *full_flush);
void blit_psx_stats_take(uint32_t out[2]);
bool blit_psx(uint16_t *dst, const void *src, unsigned w, unsigned h,
              size_t pitch, enum retro_pixel_format fmt);
// 160x120 samples, expanded to 320x240; source VRAM is untouched.
bool blit_psx_half(uint16_t *dst,const void *src,unsigned w,unsigned h,size_t pitch,enum retro_pixel_format fmt);
// Presentation-only pressure policy; no effect on emulated GPU commands.
static inline bool presentation_skip(bool pressure,bool same_geometry,
                                     bool has_image,unsigned *streak){
    if(pressure&&same_geometry&&has_image&&!*streak){
        *streak=1;return true;
    }
    *streak=0;return false;
}
#endif
