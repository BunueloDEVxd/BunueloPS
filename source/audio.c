/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <string.h>
#include "audio.h"
#include "audio_buffer.h"
#include "audio_stretch.h"
#include "core.h"
#define BUFFER_COUNT 8
#define BUFFER_FRAMES 1024
#define PREFILL_FRAMES (6*BUFFER_FRAMES)
#define TARGET_FRAMES (7*BUFFER_FRAMES)
static ndspWaveBuf wave[BUFFER_COUNT];
static int16_t *pcm;
static AudioRing ring;
static bool active,priming,fade_in;
static AudioMode mode;
static bool pitch_preserving(void){return mode==AUDIO_TONE||mode==AUDIO_AUTO;}
static AudioStretch stretch;
static float nominal,speed,estimate;
static u64 last_ms,last_received;
static unsigned underruns,stretch_blocks;
static uint64_t stretch_ticks;
static unsigned queued(void){
    unsigned n=0;
    for(unsigned i=0;i<BUFFER_COUNT;i++)
        if(wave[i].status==NDSP_WBUF_QUEUED||wave[i].status==NDSP_WBUF_PLAYING)n++;
    return n;
}
static unsigned pending(void){
    unsigned n=0;
    // Account for consumption in the current wave buffer when the DSP
    // reports a matching sequence and an in-range sample position.
    u16 seq=ndspChnGetWaveBufSeq(0);
    u32 pos=ndspChnGetSamplePos(0);
    for(unsigned i=0;i<BUFFER_COUNT;i++){
        if(wave[i].status==NDSP_WBUF_QUEUED)n+=BUFFER_FRAMES;
        else if(wave[i].status==NDSP_WBUF_PLAYING)
            n+=wave[i].sequence_id==seq&&pos<BUFFER_FRAMES?BUFFER_FRAMES-pos:BUFFER_FRAMES;
    }
    return n;
}
bool audio_start(double rate,AudioMode selected) {
    if(rate<8000||rate>96000)return false;
    Result rc=ndspInit();
    if(R_FAILED(rc)){core_note("ndspInit failed: %08lx\n",(unsigned long)rc);return false;}
    pcm=linearAlloc(BUFFER_COUNT*BUFFER_FRAMES*2*sizeof(int16_t));
    if(!pcm){ndspExit();return false;}
    memset(wave,0,sizeof wave);audio_ring_reset(&ring);audio_stretch_reset(&stretch);
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);ndspChnReset(0);
    ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
    nominal=(float)rate;speed=estimate=1.0f;
    ndspChnSetRate(0,nominal);ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={1.0f,1.0f};ndspChnSetMix(0,mix);
    for(unsigned i=0;i<BUFFER_COUNT;i++)wave[i].data_vaddr=pcm+i*BUFFER_FRAMES*2;
    mode=selected;priming=true;fade_in=true;underruns=stretch_blocks=0;stretch_ticks=0;last_ms=osGetTime();last_received=0;
    active=true;
    return true;
}
size_t audio_push(const int16_t *samples,size_t frames) {
    if(active){
        uint64_t dropped=ring.dropped;
        audio_ring_write(&ring,samples,frames);
        if(ring.dropped!=dropped)audio_stretch_reset(&stretch);
        // Queue audio during a long retro_run when a significant batch arrives.
        // The build uses synchronous SPU callbacks.
        if(ring.count>=3*BUFFER_FRAMES||(ring.count>=BUFFER_FRAMES&&queued()<2))audio_pump();
    }
    return frames;
}
void audio_pump(void){
    if(!active)return;
    unsigned q=queued();
    if(!priming&&!q){underruns++;priming=true;fade_in=true;audio_stretch_reset(&stretch);}
    u64 now=osGetTime(),dt=now-last_ms;
    if(mode!=AUDIO_FIXED&&dt>=125){
        float produced=(float)(ring.received-last_received)*1000.0f/(float)dt/nominal;
        if(produced>1.3f)produced=1.3f;
        // Ignore the initial game-loading interval; otherwise smooth input rate.
        estimate=0.45f*estimate+0.55f*produced;
        unsigned buffered=pitch_preserving()?(unsigned)(ring.count/speed)+pending():ring.count+pending();
        speed=(mode==AUDIO_VARIABLE||mode==AUDIO_AUTO)?
            audio_rate_next_variable(speed,estimate,buffered,TARGET_FRAMES):
            audio_rate_next(speed,estimate,buffered,TARGET_FRAMES);
        if(mode==AUDIO_VARIABLE)ndspChnSetRate(0,nominal*speed);
        // AUDIO_AUTO and AUDIO_TONE keep the nominal DSP playback frequency.
        last_ms=now;last_received=ring.received;
    }
    if(priming){
        unsigned threshold=pitch_preserving()?(unsigned)(PREFILL_FRAMES*speed):PREFILL_FRAMES;
        if(threshold<2048)threshold=2048;
        if(ring.count<threshold)return;
        priming=false;
    }
    for(unsigned i=0;i<BUFFER_COUNT;i++){
        if(wave[i].status!=NDSP_WBUF_FREE&&wave[i].status!=NDSP_WBUF_DONE)continue;
        int16_t *target=pcm+i*BUFFER_FRAMES*2;
        if(pitch_preserving()){
            float ratio=speed>0.985f&&speed<1.015f?1.0f:speed;
#ifdef __3DS__
            u64 start=svcGetSystemTick();
#endif
            bool ok=audio_stretch_render(&stretch,&ring,target,BUFFER_FRAMES,ratio);
#ifdef __3DS__
            if(ok)stretch_ticks+=svcGetSystemTick()-start;
#endif
            if(!ok)break;
            stretch_blocks++;
        }else{
            if(ring.count<BUFFER_FRAMES)break;
            audio_ring_read(&ring,target,BUFFER_FRAMES);
        }
        // Smooth the first 64 samples after starting/rebuffering.
        if(fade_in){
            for(unsigned f=0;f<64;f++){
                target[2*f]=(int16_t)((int32_t)target[2*f]*(int)f/64);
                target[2*f+1]=(int16_t)((int32_t)target[2*f+1]*(int)f/64);
            }
            fade_in=false;
        }
        DSP_FlushDataCache(target,BUFFER_FRAMES*2*sizeof(int16_t));
        wave[i].nsamples=BUFFER_FRAMES;wave[i].offset=0;wave[i].looping=false;
        ndspChnWaveBufAdd(0,&wave[i]);
    }
}
void audio_get_stats(AudioStats *s){
    *s=(AudioStats){0};
    if(!active)return;
    s->received=ring.received;s->dropped=ring.dropped;s->underruns=underruns;
    s->stretch_ticks=stretch_ticks;s->stretch_blocks=stretch_blocks;
    s->buffered=pitch_preserving()?(unsigned)(ring.count/speed)+pending():ring.count+pending();
    s->rate=(unsigned)(nominal*(mode==AUDIO_VARIABLE?speed:1.0f)+0.5f);
    s->ratio_pct=(unsigned)(speed*100.0f+0.5f);
}
/* Keep the DSP service alive during APT hook traversal; the library
 * will handle DSP sleep/wake. Discard pending old game audio only. */
void audio_suspend(void) {
    if(active)ndspChnWaveBufClear(0);
}
void audio_stop(void) {
    if(!active)return;
    ndspChnWaveBufClear(0);ndspExit();
    linearFree(pcm);pcm=NULL;active=false;
}
void audio_set_volume(unsigned percent,bool mute){
    if(!active)return;
    float v=mute?0.0f:(percent>100?100:percent)/100.0f;
    float mix[12]={v,v};ndspChnSetMix(0,mix);
}
