/* Model both ARM11 NCLIP paths: full 64-bit signed flags and low MAC0. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
static uint32_t rng=0xa2b3c4d5;
static uint32_t next(void) { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng; }
static uint32_t pack(int16_t x,int16_t y) { return (uint16_t)x|((uint32_t)(uint16_t)y<<16); }
static int32_t x(uint32_t p) { return (int16_t)p; }
static int32_t y(uint32_t p) { return (int16_t)(p>>16); }
static int64_t cross(uint32_t a,uint32_t b) { return (int64_t)x(a)*y(b)-(int64_t)y(a)*x(b); }
static uint32_t flags_old(int64_t a) {
    return a>INT32_MAX?0x80010000u:a<INT32_MIN?0x80008000u:0;
}
static uint32_t flags_new(int64_t a) {
    uint32_t lo=(uint32_t)a;
    int32_t hi=(int32_t)((uint64_t)a>>32);
    int32_t sign=(lo&0x80000000u)?-1:0;
    return hi>sign?0x80010000u:hi<sign?0x80008000u:0;
}
static unsigned positive,negative;
static void check(uint32_t a,uint32_t b,uint32_t c) {
    int64_t old=(int64_t)x(a)*(y(b)-y(c))+(int64_t)x(b)*(y(c)-y(a))+(int64_t)x(c)*(y(a)-y(b));
    int64_t n=cross(a,b)+cross(b,c)+cross(c,a);
    uint32_t nf=(uint32_t)cross(a,b)+(uint32_t)cross(b,c)+(uint32_t)cross(c,a);
    if(old!=n || nf!=(uint32_t)old || flags_old(old)!=flags_new(n)){
        fprintf(stderr,"NCLIP mismatch\n");exit(1);
    }
    if(old>INT32_MAX)positive++;
    if(old<INT32_MIN)negative++;
}
int main(void){
    for(unsigned i=0;i<1000000;i++) {
        uint32_t a=next(), b=next(), c=next();check(a,b,c);
    }
    const int16_t edge[]={INT16_MIN,INT16_MIN+1,-1024,-1,0,1,1023,INT16_MAX-1,INT16_MAX};
    for(unsigned i=0;i<531441;i++){
        unsigned q=i;
        int16_t p[6];
        for(unsigned j=0;j<6;j++){p[j]=edge[q%9];q/=9;}
        check(pack(p[0],p[1]),pack(p[2],p[3]),pack(p[4],p[5]));
    }
    if(!positive||!negative)return 1;
    printf("GTE NCLIP: 1531441 triangle cases; overflow positive=%u negative=%u PASS\n",positive,negative);
    return 0;
}
