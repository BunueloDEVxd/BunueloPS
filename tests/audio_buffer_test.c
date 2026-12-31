/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "audio_buffer.h"
#include <assert.h>
#include <stdio.h>
static AudioRing r;
static int16_t in[(AUDIO_RING_FRAMES+512)*2],out[AUDIO_RING_FRAMES*2];
int main(void){
    for(unsigned i=0;i<AUDIO_RING_FRAMES+512;i++){in[i*2]=(int16_t)i;in[i*2+1]=(int16_t)(-((int)i));}
    audio_ring_reset(&r);
    audio_ring_write(&r,in,735);audio_ring_write(&r,in+735*2,289);
    assert(r.received==1024&&r.count==1024&&r.dropped==0);
    assert(audio_ring_read(&r,out,1024)==1024);
    for(int i=0;i<1024;i++){assert(out[2*i]==i&&out[2*i+1]==-i);}
    audio_ring_write(&r,in,AUDIO_RING_FRAMES-300);
    assert(audio_ring_read(&r,out,AUDIO_RING_FRAMES-500)==AUDIO_RING_FRAMES-500);
    audio_ring_write(&r,in+(AUDIO_RING_FRAMES-300)*2,300);
    assert(r.count==500);
    assert(audio_ring_read(&r,out,500)==500);
    for(unsigned i=0;i<500;i++)assert(out[i*2]==(int16_t)(AUDIO_RING_FRAMES-500+i));
    audio_ring_reset(&r);
    audio_ring_write(&r,in,2048);
    audio_ring_write(&r,in,AUDIO_RING_FRAMES+512);
    assert(r.count==AUDIO_RING_FRAMES&&r.dropped==2560);
    assert(audio_ring_read(&r,out,AUDIO_RING_FRAMES)==AUDIO_RING_FRAMES);
    assert(out[0]==512&&out[(AUDIO_RING_FRAMES-1)*2]==AUDIO_RING_FRAMES+511);
    assert(audio_ring_read(&r,out,1)==0);
    float slow=1.0f;
    for(int i=0;i<10;i++)slow=audio_rate_next(slow,0.60f,5120,5120);
    assert(slow>0.59f&&slow<0.62f);
    for(int i=0;i<40;i++)slow=audio_rate_next(slow,1.0f,5120,5120);
    assert(slow>0.99f&&slow<=1.0f);
    assert(audio_rate_next(1.0f,0.1f,0,5120)>=0.45f);
    assert(audio_rate_next(1.06f,3.0f,16384,5120)<=1.06f);
    assert(audio_rate_next(1.0f,0.60f,1000,7168)<0.8f);
    assert(audio_rate_next(0.65f,1.0f,14000,7168)>0.8f);
    // Production rate measured against an ideal DSP at several speeds.
    // The old 45% floor cannot sustain 23/60 or 17/60 FPS.
    const float fps[]={60,58,55,45,34,23,17,60};
    float var=1.0f;
    for(unsigned i=0;i<sizeof fps/sizeof *fps;i++){
        float expected=fps[i]/60.0f;
        for(int step=0;step<40;step++)var=audio_rate_next_variable(var,expected,7168,7168);
        assert(var>expected-0.005f&&var<expected+0.005f);
    }
    assert(audio_rate_next_variable(0.25f,0.1f,0,7168)==0.25f);
    assert(audio_rate_next(0.45f,0.1f,0,7168)==0.45f);
    // Continuous queue model, 125 ms steps at 44.1 kHz. Not a hardware
    // DSP simulation: ignores wave-buffer granularity, SD stalls and jitter.
    float queue=7168.0f, est=1.0f, rate=1.0f;
    const float sequence[]={60,58,55,45,34,23,17,60,17,60};
    for(unsigned i=0;i<sizeof sequence/sizeof *sequence;i++){
        float produced=sequence[i]/60.0f;
        for(unsigned step=0;step<40;step++){
            queue+=5512.5f*(produced-rate);
            assert(queue>0.0f&&queue<AUDIO_RING_FRAMES);
            est=0.45f*est+0.55f*produced;
            rate=audio_rate_next_variable(rate,est,(unsigned)queue,7168);
        }
    }
    puts("VARIABLE: ideal queue model 60/58/55/45/34/23/17/60/17/60 FPS; TONO floor unchanged");
    puts("Audio ring: aggregation, wrap, overflow, stereo, recovery and rate bounds passed");
    return 0;
}
