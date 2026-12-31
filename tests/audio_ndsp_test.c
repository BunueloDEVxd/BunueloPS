/* Host simulation of actual audio.c queue. Not a physical 3DS DSP. */
#include "3ds.h"
#include "audio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static u64 ms;
static float dsp_rate;
static ndspWaveBuf *queue[8];
static unsigned nqueue,pos,sequence;
static double consumption;
u64 osGetTime(void){return ms;}
Result ndspInit(void){return 0;}
void ndspExit(void){}
void *linearAlloc(size_t n){return malloc(n);}
void linearFree(void *p){free(p);}
void ndspSetOutputMode(int mode){(void)mode;}
void ndspChnReset(int ch){(void)ch;nqueue=pos=sequence=0;consumption=0;}
void ndspChnSetInterp(int ch,int interp){(void)ch;(void)interp;}
void ndspChnSetRate(int ch,float rate){(void)ch;dsp_rate=rate;}
void ndspChnSetFormat(int ch,int format){(void)ch;(void)format;}
void ndspChnSetMix(int ch,float *mix){(void)ch;(void)mix;}
u16 ndspChnGetWaveBufSeq(int ch){(void)ch;return nqueue?queue[0]->sequence_id:0;}
u32 ndspChnGetSamplePos(int ch){(void)ch;return pos;}
void ndspChnWaveBufAdd(int ch,ndspWaveBuf *b){
    (void)ch;assert(nqueue<8);b->sequence_id=++sequence;
    b->status=nqueue?NDSP_WBUF_QUEUED:NDSP_WBUF_PLAYING;queue[nqueue++]=b;
}
void ndspChnWaveBufClear(int ch){(void)ch;for(unsigned i=0;i<nqueue;i++)queue[i]->status=NDSP_WBUF_DONE;nqueue=pos=0;}
void DSP_FlushDataCache(void *p,size_t n){(void)p;(void)n;}
void core_note(const char *fmt,...){(void)fmt;}
static void consume(void){
    consumption+=dsp_rate*.005;unsigned frames=(unsigned)consumption;consumption-=frames;
    while(nqueue&&frames){
        unsigned avail=queue[0]->nsamples-pos;
        if(frames<avail){pos+=frames;break;}
        frames-=avail;queue[0]->status=NDSP_WBUF_DONE;pos=0;
        memmove(queue,queue+1,--nqueue*sizeof(*queue));
        if(nqueue)queue[0]->status=NDSP_WBUF_PLAYING;
    }
}
int main(void){
    static int16_t input[512*2];
    double produced=0;unsigned signal=0;
    assert(audio_start(44100,AUDIO_AUTO));
    const unsigned fps[]={60,58,55,45,34,23,17,15,60};
    for(unsigned k=0;k<sizeof fps/sizeof *fps;k++){
        AudioStats before,after;
        for(unsigned i=0;i<2000;i++){
            ms+=5;consume();
            produced+=44100*.005*fps[k]/60.0;unsigned count=(unsigned)produced;produced-=count;
            for(unsigned j=0;j<count;j++){int16_t v=signal++%80<40?12000:-12000;input[2*j]=v;input[2*j+1]=-v;}
            audio_push(input,count);audio_pump();
            if(i==999)audio_get_stats(&before);
        }
        audio_get_stats(&after);
        printf("AUTO %u fps ratio=%u%% DSP=%u underruns=%u late=%u buffered=%u dropped=%llu\n",fps[k],after.ratio_pct,after.rate,after.underruns,after.underruns-before.underruns,after.buffered,(unsigned long long)after.dropped);
        assert(after.rate==44100);
        assert(after.underruns==before.underruns);
        assert(after.dropped==before.dropped);
        assert(after.buffered>0);
    }
    audio_stop();puts("AUTO simulated fixed-pitch DSP steady-state PASS");
}
