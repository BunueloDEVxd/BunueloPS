/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PICA_VIDEO_H
#define BUNUELO_PICA_VIDEO_H
#include <stdbool.h>
#include <stddef.h>
#include <libretro.h>
bool pica_video_start(bool dma);
void pica_video_stop(void);
bool pica_video_draw(const void *pixels,unsigned w,unsigned h,size_t pitch,
                     enum retro_pixel_format fmt);
#endif
