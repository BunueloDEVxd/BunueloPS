#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef union {short buf[32];struct {short old[4],decode[28];};} sample_buf;
#include "../third_party/psx3d_core/plugins/dfsound/bunuelo_spu_unit.h"
typedef struct {uint32_t rng;unsigned calls,stop_at;} Context;
static uint32_t rand32(uint32_t *r){*r^=*r<<13;*r^=*r>>17;*r^=*r<<5;return *r;}
static int decode(void *p,int ch,sample_buf *s)
{
    Context *c=p;
    memcpy(s->old,s->decode+24,sizeof s->old);
    for(int i=0;i<28;i++)s->decode[i]=(short)(rand32(&c->rng)+(unsigned)ch);
    return ++c->calls==c->stop_at;
}
/* Previously used loop (reference for all constant pitches). */
static int ref(int *dst,Context *c,int ch,int n,sample_buf *sb,int *phase,int *pos,int sinc)
{
    int ns,d,ret=n,spos=*phase,sbpos=*pos+4;
    short fa=sb->buf[sbpos];
    for(ns=0;ns<n;ns++){
        dst[ns]=fa;
        spos+=sinc;
        if(spos<0x10000)continue;
        sbpos+=spos>>16;spos&=0xffff;
        if(sbpos>=32){
            sbpos-=28;d=decode(c,ch,sb);
            if(d&&ns<ret)ret=ns;
        }
        fa=sb->buf[sbpos];
    }
    *phase=spos;*pos=sbpos-4;return ret;
}
int main(void)
{
    uint32_t rng=0xc0b0128;
    for(unsigned trial=0;trial<20000;trial++){
        sample_buf a,b;Context x={rand32(&rng)|1,0,rand32(&rng)%35+1},y=x;
        for(int i=0;i<32;i++)a.buf[i]=(short)rand32(&rng);
        b=a;int pos=rand32(&rng)%28,p2=pos,phase=rand32(&rng)&0xffff,original=phase,ch=rand32(&rng)%24;
        int da[1024],db[1024],n=rand32(&rng)%1024;
        assert(bunuelo_spu_unit_eligible(0x10000,phase,pos));
        int r=ref(da,&x,ch,n,&a,&phase,&pos,0x10000);
        int s=bunuelo_spu_unit_samples(db,decode,&y,ch,n,&b,&p2);
        assert(r==s&&pos==p2&&phase==original);
        assert(x.calls==y.calls&&x.rng==y.rng);
        assert(!memcmp(&a,&b,sizeof a)&&!memcmp(da,db,n*sizeof(int)));
    }
    assert(!bunuelo_spu_unit_eligible(0x8000,0,0));
    assert(!bunuelo_spu_unit_eligible(0x10000,65536,0));
    assert(!bunuelo_spu_unit_eligible(0x10000,0,-1));
    assert(!bunuelo_spu_unit_eligible(0x10000,0,28));
    for(unsigned trial=0;trial<40000;trial++){
        sample_buf a,b; Context x={rand32(&rng)|1,0,rand32(&rng)%35+1},y=x;
        for(int i=0;i<32;i++)a.buf[i]=(short)rand32(&rng);
        b=a;
        int pos=rand32(&rng)%28,p2=pos,phase=rand32(&rng)&0xffff,f2=phase;
        int ch=rand32(&rng)%24,n=rand32(&rng)%1024,da[1024],db[1024];
        int sinc=rand32(&rng)&0x3ffff;
        static const int boundaries[]={0,1,16,0x8000,0xffff,0x10000,0x10001,0x3fff0,0x3ffff};
        if(trial%4==0)sinc=boundaries[(trial/4)%9];
        assert(bunuelo_spu_phase_eligible(sinc,phase,pos));
        int r=ref(da,&x,ch,n,&a,&phase,&pos,sinc);
        int t=bunuelo_spu_phase_samples(db,decode,&y,ch,n,&b,sinc,&f2,&p2);
        assert(r==t&&pos==p2&&phase==f2);
        assert(x.calls==y.calls&&x.rng==y.rng);
        assert(!memcmp(&a,&b,sizeof a)&&!memcmp(da,db,n*sizeof(int)));
    }
    assert(!bunuelo_spu_phase_eligible(-1,0,0));
    assert(!bunuelo_spu_phase_eligible(0x40000,0,0));
    assert(!bunuelo_spu_phase_eligible(1,65536,0));
    assert(!bunuelo_spu_phase_eligible(1,0,28));
    assert(!bunuelo_spu_phase_eligible(1,0,-1));
    puts("SPU phase: 40000 randomized comparisons, samples/state/callbacks identical PASS");
    puts("SPU unit pitch: 20000 randomized comparisons, samples/state/callbacks identical PASS");
}
