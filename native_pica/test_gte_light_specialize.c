/* Test actual specialized C handlers against the same generic handler
 * with runtime SF/LM, including all CP2 register side effects. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BPS_TEST_LIGHT_SPECIALIZE 1
#include "../third_party/psx3d_core/libpcsxcore/gte.c"
static uint32_t state=0x91872345;
static uint32_t next(void) { state^=state<<13; state^=state>>17; state^=state<<5; return state; }
typedef void (*generic_fn)(psxCP2Regs *, int, int);
typedef void (*special_fn)(psxCP2Regs *, u32);
/* volatile indirect call ensures the reference sees runtime SF/LM. */
static noinline void compare(psxCP2Regs input, generic_fn generic, special_fn special, int lm)
{
    psxCP2Regs a=input,b=input;
    generic_fn volatile ref=generic;
    ref(&a,12,lm);
    special(&b,0);
    if(memcmp(&a,&b,sizeof(a))) { fputs("GTE triple specialization mismatch\n",stderr);exit(1); }
}
int main(void) {
    for(unsigned i=0;i<100000;i++) {
        psxCP2Regs input;
        for(unsigned j=0;j<32;j++) { input.CP2D.r[j]=next(); input.CP2C.r[j]=next(); }
        /* Use both arbitrary full-width register contents and modest
         * translations, typical of ordinary lighting. */
        if(i&1) for(unsigned j=13;j<16;j++) input.CP2C.r[j]&=0xfff;
        compare(input,gteNCCT,NM(gteNCCT_sf1lm0),0);
        compare(input,gteNCCT,NM(gteNCCT_sf1lm1),1);
        compare(input,gteNCDT,NM(gteNCDT_sf1lm0),0);
        compare(input,gteNCDT,NM(gteNCDT_sf1lm1),1);
        compare(input,gteNCT,NM(gteNCT_sf1lm0),0);
        compare(input,gteNCT,NM(gteNCT_sf1lm1),1);
    }
    puts("GTE triple light specialization: 600000 full CP2 comparisons PASS");
    return 0;
}
