/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef OLDPSX_CORE_H
#define OLDPSX_CORE_H
#include <libretro.h>
#include <stdio.h>
extern enum retro_pixel_format pixel_format;
extern bool core_shutdown;
extern FILE *core_log;
extern const char *system_dir, *save_dir;
extern const char *bios_mode;
extern bool bios_boot_logo, legacy_gpu, gpu_skipline, fast_effects, fast_lighting, downscale_hires;
extern unsigned frame_skip;
extern bool drc_requested, gpu_thread_requested;
int bunuelo_gpu_async_active(void);
void bunuelo_gpu_barrier(void);
void bunuelo_gpu_worker_take(uint64_t out[2]);
extern const char *psx_clock;
extern retro_audio_sample_batch_t audio_sink;
void bunuelo_gpu_set_quality(unsigned level);
void bunuelo_gpu_cache_set(unsigned entries);
void bunuelo_gpu_fast_div_set(bool enabled);
void bunuelo_gpu_cache_take(uint32_t out[8]);
void bunuelo_gpu_stats_take(uint32_t out[8]);
void bunuelo_gpu_palette_enable(bool enabled);
#ifdef __3DS__
void bunuelo_get_diag(uint32_t out[7]);
void bunuelo_profile_take(uint64_t out[6]);
uint32_t bunuelo_gpu_skip_take(void);
#ifdef BUNUELO_JIT
int bunuelo_jit_prepare(void);
void bunuelo_jit_release(void);
#endif
#endif
void core_audio_status(bool active,unsigned occupancy,bool underrun);
void core_note(const char *fmt, ...);
void core_log_defer(bool enabled);
int core_log_flush(void);
void core_log_capture_begin(char *buffer,size_t capacity);
void core_log_capture_end(void);
void connect_core(retro_video_refresh_t video, retro_input_poll_t poll,
                  retro_input_state_t input);
#endif
