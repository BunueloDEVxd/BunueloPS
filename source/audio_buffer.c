/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "audio_buffer.h"
#include <string.h>
static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
void audio_ring_reset(AudioRing *r){r->read=r->count=0;r->received=r->dropped=0;}
void audio_ring_write(AudioRing *r,const int16_t *pcm,size_t frames){
    if(!pcm||!frames)return;
    r->received+=frames;
    if(frames>AUDIO_RING_FRAMES){
        size_t excess=frames-AUDIO_RING_FRAMES;
        r->dropped+=excess;pcm+=excess*2;frames=AUDIO_RING_FRAMES;
    }
    if(frames+r->count>AUDIO_RING_FRAMES){
        unsigned excess=(unsigned)frames+r->count-AUDIO_RING_FRAMES;
        r->read=(r->read+excess)%AUDIO_RING_FRAMES;r->count-=excess;r->dropped+=excess;
    }
    unsigned pos=(r->read+r->count)%AUDIO_RING_FRAMES;
    unsigned first=(unsigned)frames;
    if(first>AUDIO_RING_FRAMES-pos)first=AUDIO_RING_FRAMES-pos;
    memcpy(r->pcm+pos*2,pcm,first*2*sizeof(int16_t));
    memcpy(r->pcm,pcm+first*2,(frames-first)*2*sizeof(int16_t));
    r->count+=(unsigned)frames;
}
unsigned audio_ring_read(AudioRing *r,int16_t *pcm,unsigned frames){
    if(frames>r->count)frames=r->count;
    unsigned first=frames;
    if(first>AUDIO_RING_FRAMES-r->read)first=AUDIO_RING_FRAMES-r->read;
    memcpy(pcm,r->pcm+r->read*2,first*2*sizeof(int16_t));
    memcpy(pcm+first*2,r->pcm,(frames-first)*2*sizeof(int16_t));
    r->read=(r->read+frames)%AUDIO_RING_FRAMES;r->count-=frames;
    return frames;
}
static float audio_rate_next_bound(float old,float produced_ratio,unsigned buffered,unsigned target,float lower){
    if(!target)return 1.0f;
    float error=((float)buffered-(float)target)/(float)target;
    float desired=clamp(produced_ratio+0.16f*clamp(error,-1.0f,1.0f),lower,1.06f);
    // Respond faster to starvation than to recovery; limit pitch changes.
    float weight=desired<old?0.75f:0.50f;
    return clamp(old+(desired-old)*weight,lower,1.06f);
}
float audio_rate_next(float old,float produced_ratio,unsigned buffered,unsigned target){
    return audio_rate_next_bound(old,produced_ratio,buffered,target,0.45f);
}
float audio_rate_next_variable(float old,float produced_ratio,unsigned buffered,unsigned target){
    return audio_rate_next_bound(old,produced_ratio,buffered,target,0.25f);
}
