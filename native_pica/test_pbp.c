#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cover_pbp.h"
static void put32(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=x>>(8*i);}
int main(void){
    uint8_t h[40]={0,'P','B','P'};uint32_t start,len;
    for(unsigned i=0;i<8;i++)put32(h+8+4*i,40+i*100);
    assert(pbp_icon_span(h,800,&start,&len)&&start==140&&len==100);
    assert(!pbp_icon_span(h,739,&start,&len));
    put32(h+16,139);assert(!pbp_icon_span(h,800,&start,&len));
    put32(h+16,140);assert(!pbp_icon_span(h,800,&start,&len));
    put32(h+16,240);h[0]=1;assert(!pbp_icon_span(h,800,&start,&len));
    h[0]=0;for(unsigned i=2;i<8;i++)put32(h+8+4*i,2*1024*1024+i*100);
    assert(!pbp_icon_span(h,3*1024*1024,&start,&len));
    puts("PBP: bounds, sections, missing icon, magic, size cap PASS");
}
