/* Verify the table and the exact quotient model of both ARM RTPT and RTPS paths. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../third_party/psx3d_core/libpcsxcore/psxcommon.h"
#include "../third_party/psx3d_core/libpcsxcore/gte_divider.h"

static uint32_t clamp(uint32_t v) { return v >= 0x20000 ? 0x1ffff : v; }
static unsigned shift_depth(unsigned d) { return d ? (unsigned)__builtin_clz(d)-16 : 16; }
/* Exact original ARM reciprocal sequence including the invalid numerator. */
static uint32_t old_quotient(unsigned h, unsigned d)
{
    unsigned s=shift_depth(d), nd=(d<<s)|0x8000;
    int valid=h<2*d;
    unsigned seed=(valid ? gte_divider_tab[((nd&0x7fff)+64)>>7] : 0)+257;
    unsigned err=((128u-seed*nd)>>8)&0x1ffff;
    unsigned r=(seed*err+128)>>8;
    int32_t n=valid ? (int32_t)(h<<s) : -(int32_t)(1u<<s);
    return clamp((uint32_t)(((int64_t)r*n+32768)>>16));
}
static uint32_t new_quotient(unsigned h, unsigned d)
{
    unsigned s=shift_depth(d);
    int valid=h<2*d;
    unsigned r=valid ? bps_gte_recip[(d<<s)&0x7fff] : 0x10000;
    int32_t n=valid ? (int32_t)(h<<s) : -(int32_t)(1u<<s);
    return clamp((uint32_t)(((int64_t)r*n+32768)>>16));
}

int main(void)
{
    uint32_t state=0x31415926;
    unsigned checked=0;
    bps_gte_init_recip();
    for(unsigned d=0;d<=65535;d++) {
        unsigned max=2*d>65535 ? 65535 : 2*d;
        unsigned hlist[]={0,1,32767,32768,65535,max,max?max-1:0,d,d/2};
        for(unsigned i=0;i<sizeof(hlist)/sizeof(*hlist);i++) {
            unsigned h=hlist[i];
            uint32_t q=new_quotient(h,d);
            assert(q==old_quotient(h,d));
            assert(q==(h<2*d ? clamp(DIVIDE(h,d)) : 0x1ffff));
            checked++;
        }
    }
    for(unsigned i=0;i<2000000;i++) {
        state=state*1664525u+1013904223u; unsigned d=state>>16;
        state=state*1664525u+1013904223u; unsigned h=state>>16;
        assert(new_quotient(h,d)==old_quotient(h,d));
        checked++;
    }
    /* Check every normalized reciprocal directly with numerator chosen to
       retain the full 17-bit value, without going through final clamp. */
    for(unsigned d=0x8000;d<=0xffff;d++) {
        unsigned seed=gte_divider_tab[(d-0x8000+64)>>7]+257;
        unsigned err=((128u-seed*d)>>8)&0x1ffff;
        assert(bps_gte_recip[d-0x8000]==(seed*err+128)>>8);
    }
    printf("RTPT/RTPS reciprocal: 32768 entries, %u quotient cases PASS\n",checked);
}
