/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_AUDIO_H
#define BUNUELO_AUDIO_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef struct{
    uint64_t received,dropped,stretch_ticks;
    unsigned underruns,buffered,rate,ratio_pct,stretch_blocks;
} AudioStats;
typedef enum { AUDIO_TONE=0, AUDIO_FIXED=1, AUDIO_VARIABLE=2, AUDIO_AUTO=3 } AudioMode;
bool audio_start(double rate,AudioMode mode);
void audio_stop(void);
void audio_suspend(void);
void audio_pump(void);
void audio_get_stats(AudioStats *stats);
size_t audio_push(const int16_t *samples, size_t frames);
#endif
void audio_set_volume(unsigned percent,bool mute);
