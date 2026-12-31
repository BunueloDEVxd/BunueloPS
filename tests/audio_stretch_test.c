/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "audio_stretch.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static AudioRing ring;
static AudioStretch stretch;
static int16_t input[12000*2], output[4096*2];
int main(void){
    // Numerical PCM fixture, not a song: a deterministic alternating pattern.
    for(unsigned i=0;i<12000;i++){
        input[i*2]=(int16_t)((i%80<40)?12000:-12000);
        input[i*2+1]=(int16_t)(-input[i*2]);
    }
    audio_ring_reset(&ring);audio_stretch_reset(&stretch);
    audio_ring_write(&ring,input,12000);
    for(unsigned j=0;j<4;j++)assert(audio_stretch_render(&stretch,&ring,output+j*2048,1024,1.0f));
    assert(!memcmp(output,input,sizeof output));
    assert(ring.count==12000-4096+64);
    audio_ring_reset(&ring);audio_stretch_reset(&stretch);audio_ring_write(&ring,input,12000);
    for(unsigned j=0;j<4;j++)assert(audio_stretch_render(&stretch,&ring,output+j*2048,1024,0.5f));
    assert(ring.count==12000-2048+64);
    unsigned transitions=0;
    for(unsigned i=1;i<4096;i++){
        if((output[i*2]>0)!=(output[(i-1)*2]>0))transitions++;
        assert(output[i*2+1]==-output[i*2]);
    }
    // At half input speed, output must not drop to half the input frequency.
    assert(transitions>70&&transitions<130);
    audio_ring_reset(&ring);audio_stretch_reset(&stretch);audio_ring_write(&ring,input,12000);
    for(unsigned j=0;j<4;j++)assert(audio_stretch_render(&stretch,&ring,output+j*2048,1024,0.25f));
    assert(ring.count==12000-1024+64);
    transitions=0;
    for(unsigned i=1;i<4096;i++){
        if((output[i*2]>0)!=(output[(i-1)*2]>0))transitions++;
        assert(output[i*2+1]==-output[i*2]);
    }
    assert(transitions>70&&transitions<130);
    audio_ring_reset(&ring);audio_stretch_reset(&stretch);audio_ring_write(&ring,input,10);
    assert(!audio_stretch_render(&stretch,&ring,output,1024,0.5f));assert(ring.count==10&&!stretch.valid);
    puts("Audio stretch: unity PCM exact, half/quarter-speed duration and pitch fixture, stereo, starvation passed");
}
