/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Include after sample_buf. Exact 1:1 pitch, no-interpolation specialization.
 * Fractional phase remains constant at a step of 0x10000. Block decoder must
 * still run at the end of the last sample even if no further output is needed. */
#ifndef BUNUELO_SPU_UNIT_H
#define BUNUELO_SPU_UNIT_H
static inline int bunuelo_spu_unit_eligible(int sinc,int spos,int sbpos)
{
    return sinc==0x10000 && (unsigned)spos<0x10000u && (unsigned)sbpos<28u;
}
static inline int bunuelo_spu_unit_samples(int *dst,
 int (*decode_f)(void *,int,sample_buf *),void *ctx,int ch,int ns_to,
 sample_buf *sb,int *sbpos_p)
{
    int ns=0,pos=*sbpos_p,ret=ns_to;
    while(ns<ns_to){
        int count=28-pos;
        if(count>ns_to-ns)count=ns_to-ns;
        const short *src=sb->decode+pos;
        int *out=dst+ns;
        int i=0;
        /* Four at a time avoids sample-level phase/branch bookkeeping. */
        for(;i+4<=count;i+=4){
            out[i]=src[i];out[i+1]=src[i+1];
            out[i+2]=src[i+2];out[i+3]=src[i+3];
        }
        for(;i<count;i++)out[i]=src[i];
        ns+=count;pos+=count;
        if(pos==28){
            pos=0;
            int d=decode_f(ctx,ch,sb);
            if(d && ns-1<ret)ret=ns-1;
        }
    }
    *sbpos_p=pos;
    return ret;
}
/* All valid constant pitches: combine the block index and fractional phase.
 * At most one ADPCM boundary can be crossed per output sample. */
static inline int bunuelo_spu_phase_eligible(int sinc,int spos,int sbpos)
{
    return (unsigned)sinc<=0x3ffffu && (unsigned)spos<0x10000u
        && (unsigned)sbpos<28u;
}
static inline int bunuelo_spu_phase_samples(int *dst,
 int (*decode_f)(void *,int,sample_buf *),void *ctx,int ch,int ns_to,
 sample_buf *sb,int sinc,int *spos_p,int *sbpos_p)
{
    unsigned pos=((unsigned)*sbpos_p<<16)|(unsigned)*spos_p;
    int ret=ns_to;
    for(int ns=0;ns<ns_to;ns++){
        dst[ns]=sb->decode[pos>>16];
        pos+=(unsigned)sinc;
        if(pos>=(28u<<16)){
            pos-=28u<<16;
            if(decode_f(ctx,ch,sb) && ns<ret)ret=ns;
        }
    }
    *spos_p=(int)(pos&0xffffu);
    *sbpos_p=(int)(pos>>16);
    return ret;
}
#endif
