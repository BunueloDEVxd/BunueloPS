#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/libpcsxcore/bunuelo_cd_cache.h"
typedef struct {unsigned seed;uint64_t size;int fail_bulk;unsigned calls;} Disk;
static unsigned char value(Disk *d,uint64_t x){return (unsigned char)((x*17+(x>>8)+d->seed)&255);}
static int read_fake(void *p,uint64_t off,void *out,unsigned len)
{
    Disk *d=p;d->calls++;
    if(d->fail_bulk && len>BCD_SECTOR)return -1;
    if(off>=d->size)return 0;
    if(len>d->size-off)len=(unsigned)(d->size-off);
    for(unsigned i=0;i<len;i++)((unsigned char*)out)[i]=value(d,off+i);
    return (int)len;
}
static void check(BcdCache *c,Disk *d,unsigned base,unsigned sector,int expected)
{
    unsigned char out[BCD_SECTOR];memset(out,0xa5,sizeof out);
    assert(bcd_read(c,read_fake,d,base,sector,out)==expected);
    for(int i=0;i<expected;i++)assert(out[i]==value(d,base+(uint64_t)sector*BCD_SECTOR+i));
    if(expected>0 && expected<(int)BCD_SECTOR)assert(out[expected]==0xa5);
}
int main(void)
{
    BcdCache c={0};Disk a={1,BCD_SECTOR*40+123,0,0},b={2,BCD_SECTOR*40,0,0};
    for(unsigned i=0;i<20;i++)check(&c,&a,0,i,BCD_SECTOR);
    assert(a.calls==4 && c.hit==16 && c.bulk==3);
    check(&c,&b,0,0,BCD_SECTOR);check(&c,&b,0,1,BCD_SECTOR);
    unsigned n=a.calls;check(&c,&a,0,19,BCD_SECTOR);assert(a.calls==n);
    check(&c,&a,0,39,BCD_SECTOR);check(&c,&a,0,40,123);check(&c,&a,0,41,-1);
    bcd_reset(&c);a.fail_bulk=1;check(&c,&a,0,0,BCD_SECTOR);check(&c,&a,0,1,BCD_SECTOR);assert(c.io==3);
    bcd_reset(&c);a.fail_bulk=0;check(&c,&a,17,0,BCD_SECTOR);check(&c,&a,17,1,BCD_SECTOR);check(&c,&a,0,1,BCD_SECTOR);
    bcd_reset(&c);a.seed=42;check(&c,&a,0,1,BCD_SECTOR);assert(c.hit==0);
    puts("CD cache: sequential, random, separate file/base, EOF and failed speculative read PASS");
}
