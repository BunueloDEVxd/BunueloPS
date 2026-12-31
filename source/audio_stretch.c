/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "audio_stretch.h"
#include <string.h>
#define SEARCH 64u
#define WINDOW (STRETCH_HOP*2u)
#define LOOK (WINDOW+SEARCH*2u)
void audio_stretch_reset(AudioStretch *s){s->valid=false;s->fraction=0;}
static void peek(const AudioRing *r,int16_t *out,unsigned n){
    unsigned first=n;
    if(first>AUDIO_RING_FRAMES-r->read)first=AUDIO_RING_FRAMES-r->read;
    memcpy(out,r->pcm+r->read*2,first*2*sizeof(int16_t));
    memcpy(out+first*2,r->pcm,(n-first)*2*sizeof(int16_t));
}
static void discard(AudioRing *r,unsigned frames){r->read=(r->read+frames)%AUDIO_RING_FRAMES;r->count-=frames;}
static unsigned match(const int16_t *tail,const int16_t *look){
    unsigned best=SEARCH;uint32_t score_best=UINT32_MAX;
    // Downsample the comparison, not the actual PCM; integer math on ARM11.
    for(unsigned off=0;off<=SEARCH*2;off+=4){
        uint32_t score=off>SEARCH?off-SEARCH:SEARCH-off;
        for(unsigned i=0;i<STRETCH_HOP;i+=8){
            int a=((int)tail[i*2]-(int)look[(off+i)*2])/256;
            int b=((int)tail[i*2+1]-(int)look[(off+i)*2+1])/256;
            score+=(uint32_t)(a*a+b*b);
        }
        if(score<score_best){score_best=score;best=off;}
    }
    return best;
}
bool audio_stretch_render(AudioStretch *s,AudioRing *r,int16_t *out,unsigned frames,float ratio){
    if(!out||!frames||frames%STRETCH_HOP||frames>2048||!(ratio>=0.25f&&ratio<=1.06f))return false;
    uint32_t step=(uint32_t)(ratio*STRETCH_HOP*65536.0f+0.5f);
    unsigned hops=frames/STRETCH_HOP;
    unsigned advance_max=(step+65535u)>>16;
    if(r->count<LOOK+(hops-1)*advance_max)return false;
    int16_t look[LOOK*2];
    for(unsigned h=0;h<hops;h++){
        peek(r,look,LOOK);
        // At exact unity the centered segment matches the previous tail,
        // preserving input PCM without expensive correlation searching.
        unsigned off=!s->valid?0:(step==STRETCH_HOP*65536u?SEARCH:match(s->tail,look));
        const int16_t *p=look+off*2;
        if(!s->valid)memcpy(out,p,STRETCH_HOP*2*sizeof(*out));
        else for(unsigned i=0;i<STRETCH_HOP;i++){
            int a=(int)i,b=(int)STRETCH_HOP-a;
            out[2*i]=(int16_t)(((int)s->tail[2*i]*b+(int)p[2*i]*a)/256);
            out[2*i+1]=(int16_t)(((int)s->tail[2*i+1]*b+(int)p[2*i+1]*a)/256);
        }
        memcpy(s->tail,p+STRETCH_HOP*2,sizeof s->tail);
        uint32_t f=s->fraction+step;unsigned advance=f>>16;s->fraction=f&65535u;
        if(!s->valid){advance-=SEARCH;s->valid=true;}
        discard(r,advance);out+=STRETCH_HOP*2;
    }
    return true;
}
