/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <libretro.h>
bool native_video_start(void);
void native_video_stop(void);
void native_video_movie(const void *data,unsigned w,unsigned h,size_t pitch,enum retro_pixel_format fmt);
bool native_video_present(void);
void native_video_report(void);

/* Close a frame opened by GPU freeze/readback while the emulation is paused. */
void native_video_checkpoint(void);

void native_video_suspend(void);
void native_video_cancel_suspended(void);
void native_video_resume(void);
