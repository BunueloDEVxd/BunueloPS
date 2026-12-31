/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_AUDIO_STRETCH_H
#define BUNUELO_AUDIO_STRETCH_H
#include "audio_buffer.h"
#include <stdbool.h>
#define STRETCH_HOP 256u
typedef struct {
    int16_t tail[STRETCH_HOP*2];
    uint32_t fraction;
    bool valid;
} AudioStretch;
void audio_stretch_reset(AudioStretch *s);
/* Render whole hops at fixed output rate using overlap-add of input samples.
 * ratio = source frames per output frame. False leaves ring/state unchanged. */
bool audio_stretch_render(AudioStretch *s,AudioRing *r,int16_t *out,unsigned frames,float ratio);
#endif
