/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PRIMITIVE_PROF_H
#define BUNUELO_PRIMITIVE_PROF_H
#include <stdint.h>

enum {
    BPR_FLAT_TEX, BPR_GOURAUD_TEX, BPR_SPRITE, BPR_POLY_UNTEX,
    BPR_TILE, BPR_LINE, BPR_FILL, BPR_STATE, BPR_COUNT,
    BPR_TEX_MODES = 6, BPR_TEX_COUNT = 3 * BPR_TEX_MODES,
    BPR_TOTAL = BPR_COUNT + BPR_TEX_COUNT
};
typedef struct {
    uint32_t commands, samples;
    uint64_t ticks;
} BunueloPrimitiveProfile;

/* GP0 command families handled by UNAI. Transfers are handled elsewhere. */
static inline unsigned bunuelo_primitive_class(unsigned cmd)
{
    if (cmd == 0x02) return BPR_FILL;
    if (cmd >= 0x20 && cmd <= 0x3f)
        return (cmd & 4) ? ((cmd & 0x10) ? BPR_GOURAUD_TEX : BPR_FLAT_TEX) : BPR_POLY_UNTEX;
    if (cmd >= 0x40 && cmd <= 0x5f) return BPR_LINE;
    if (cmd >= 0x60 && cmd <= 0x7f) return (cmd & 4) ? BPR_SPRITE : BPR_TILE;
    if (cmd >= 0xe1 && cmd <= 0xe6) return BPR_STATE;
    return BPR_COUNT;
}

/* Requested driver, before palette substitution. A texture-disabled
 * driver is not a valid textured polygon category. */
static inline unsigned bunuelo_texture_class(unsigned cf, int simplified)
{
    unsigned depth = (cf >> 5) & 3u;
    if (!depth) return BPR_TOTAL;
    unsigned mode = simplified ? 5u : !(cf & 1u) ? 0u :
        (cf & 128u) ? ((cf & 512u) ? 4u : 3u) :
        ((cf & 512u) ? 2u : 1u);
    return BPR_COUNT + (depth - 1u) * BPR_TEX_MODES + mode;
}

/* Fixed seed, nonzero xorshift state: approximately 1/16 commands, no
 * fixed command-index stride that would alias repeating display lists. */
static inline int bunuelo_primitive_sample(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *state = x;
    return (x & 15u) == 0;
}

/* Estimate per sampled emulation frame. -1 means insufficient data. */
static inline double bunuelo_primitive_ms(const BunueloPrimitiveProfile *p,
                                          uint64_t frames, double ticks_per_ms)
{
    if (!p->commands) return 0.0;
    if (!p->samples || !frames || ticks_per_ms <= 0.0) return -1.0;
    return (double)p->ticks / p->samples * p->commands / frames / ticks_per_ms;
}

#ifdef __cplusplus
extern "C" {
#endif
void bunuelo_gpu_primitive_take(BunueloPrimitiveProfile out[BPR_TOTAL]);
#ifdef __cplusplus
}
#endif
#endif
