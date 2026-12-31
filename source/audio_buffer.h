/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_AUDIO_BUFFER_H
#define BUNUELO_AUDIO_BUFFER_H
#include <stdint.h>
#include <stddef.h>
#define AUDIO_RING_FRAMES 16384u
typedef struct {
    int16_t pcm[AUDIO_RING_FRAMES*2];
    unsigned read,count;
    uint64_t received,dropped;
} AudioRing;
void audio_ring_reset(AudioRing *r);
void audio_ring_write(AudioRing *r,const int16_t *pcm,size_t frames);
unsigned audio_ring_read(AudioRing *r,int16_t *pcm,unsigned frames);
float audio_rate_next(float old,float produced_ratio,unsigned buffered,unsigned target);
float audio_rate_next_variable(float old,float produced_ratio,unsigned buffered,unsigned target);
#endif
