#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t rng = 0xabc12345;
static uint32_t next(void) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng;
}
static int32_t low(uint32_t a) { return (int16_t)a; }
static int32_t high(uint32_t a) { return (int16_t)(a >> 16); }
static uint32_t pack(int16_t a, int16_t b) {
    return (uint16_t)a | ((uint32_t)(uint16_t)b << 16);
}
static uint32_t old_mac(const int16_t *m, const int16_t *v, int32_t cv, unsigned sf) {
    uint64_t a = (uint64_t)(uint32_t)cv << 32;
    for (int i = 0; i < 3; ++i)
        a += (uint64_t)((int64_t)m[i] * v[i]) << 20;
    return (uint32_t)(a >> (20 + sf));
}
static uint32_t new_mac(uint32_t xy, int32_t z, uint32_t vxy, int16_t vz, int32_t cv, unsigned sf) {
    int64_t a = (int64_t)cv * 4096;
    a += (int64_t)low(xy) * low(vxy) + (int64_t)high(xy) * high(vxy);
    a += (int64_t)z * vz;
    return (uint32_t)((uint64_t)a >> sf);
}
static uint32_t old_light(const int16_t *m, const int16_t *v, unsigned sf) {
    int64_t a = (int64_t)m[0] * v[0] + (int64_t)m[1] * v[1] + (int64_t)m[2] * v[2];
    return (uint32_t)((uint64_t)a >> sf);
}
static uint32_t new_light(uint32_t xy, int32_t z, uint32_t vxy, int16_t vz, unsigned sf) {
    int64_t a = (int64_t)z * vz;
    a += (int64_t)low(xy) * low(vxy) + (int64_t)high(xy) * high(vxy);
    uint32_t lo = (uint32_t)a, hi = (uint32_t)((uint64_t)a >> 32);
    return sf ? (lo >> 12) | (hi << 20) : lo;
}
/* Model the conditional ARM compares. For any accepted CV the exact
 * intermediate 44-bit signed accumulator must never overflow. */
static int safe_cv(int32_t cv) {
    return (uint32_t)cv - 0x7f000000u > 0x02000000u;
}
static unsigned guarded_cases, fallback_cases;
static void check_guard(const int16_t *m, const int16_t *v, const int32_t *cv) {
    int fast = safe_cv(cv[0]) && safe_cv(cv[1]) && safe_cv(cv[2]);
    if (!fast) { ++fallback_cases; return; }
    ++guarded_cases;
    for (int i = 0; i < 3; ++i) {
        int64_t a = (int64_t)cv[i] * 4096;
        for (int j = 0; j < 3; ++j) {
            a += (int64_t)m[3*i+j] * v[j];
            if (a < -(INT64_C(1)<<43) || a >= (INT64_C(1)<<43)) {
                fprintf(stderr,"Unsafe overflow guard\n"); exit(1);
            }
        }
    }
}
static void check(const int16_t *m, const int16_t *v, const int32_t *cv) {
    check_guard(m,v,cv);
    uint32_t w[5] = {pack(m[0],m[1]),pack(m[2],m[3]),pack(m[4],m[5]),pack(m[6],m[7]),pack(m[8],0)};
    uint32_t xy[3] = {w[0], (w[1] >> 16) | (w[2] << 16), w[3]};
    int32_t z[3] = {low(w[1]),high(w[2]),low(w[4])};
    for (unsigned sf = 0; sf <= 12; sf += 12)
        for (int i = 0; i < 3; ++i) {
            if (old_light(m+3*i,v,sf) != new_light(xy[i],z[i],pack(v[0],v[1]),v[2],sf)) {
                fprintf(stderr,"Light mismatch row=%d sf=%u\n",i,sf); exit(1);
            }
            if (old_mac(m+3*i,v,cv[i],sf) != new_mac(xy[i],z[i],pack(v[0],v[1]),v[2],cv[i],sf)) {
                fprintf(stderr,"MAC mismatch row=%d sf=%u\n",i,sf); exit(1);
            }
        }
}
int main(void) {
    int16_t m[9], v[3];
    int32_t cv[3];
    for (unsigned t = 0; t < 1000000; ++t) {
        for (int i = 0; i < 9; ++i) m[i] = (int16_t)next();
        for (int i = 0; i < 3; ++i) { v[i] = (int16_t)next(); cv[i] = (int32_t)next(); }
        if (t < 512) {
            for (int i = 0; i < 9; ++i) m[i] = (t & (1u<<i)) ? INT16_MIN : INT16_MAX;
            for (int i = 0; i < 3; ++i) { v[i] = (t & (1u<<i)) ? INT16_MIN : INT16_MAX; cv[i] = (t & (8u<<i)) ? INT32_MIN : INT32_MAX; }
        }
        check(m,v,cv);
    }
    const int32_t edges[] = { INT32_MIN, INT32_MAX, -0x7f000001,
        -0x7f000000, -0x7effffff, 0, 0x7effffff, 0x7f000000, 0x7f000001 };
    for (unsigned a = 0; a < sizeof(edges)/sizeof(edges[0]); ++a)
        for (unsigned b = 0; b < sizeof(edges)/sizeof(edges[0]); ++b)
            for (unsigned c = 0; c < sizeof(edges)/sizeof(edges[0]); ++c) {
                cv[0]=edges[a]; cv[1]=edges[b]; cv[2]=edges[c];
                for (unsigned mask = 0; mask < 8; ++mask) {
                    for (int i=0; i<3; ++i) v[i]=(mask & (1u<<i)) ? INT16_MIN : INT16_MAX;
                    for (int i=0; i<9; ++i) m[i]=INT16_MIN;
                    check(m,v,cv);
                }
            }
    if (!guarded_cases || !fallback_cases) return 1;
    printf("GTE overflow guard: %u safe, %u fallback cases passed\n", guarded_cases, fallback_cases);
    puts("GTE MAC flagless: 6000000 MAC and 6000000 light row/shift comparisons passed");
    return 0;
}
