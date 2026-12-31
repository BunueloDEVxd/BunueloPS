/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Included after tcache. Both ways share the original exact key, generation
 * and epoch guards. No cached pointer is dereferenced on a stale lookup. */
#ifndef BUNUELO_TEXMEMO_H
#define BUNUELO_TEXMEMO_H
#include <stdint.h>
/* Same identity as texture_for_slow: blend mode and inactive window
 * bits do not affect decoded texels. Direct-color requests have no CLUT.
 * Depth 3 follows the renderer's existing depth-2 fallback. */
static inline uint32_t bunuelo_memo_key(uint32_t page, uint32_t clut)
{
    unsigned depth = (page >> 7) & 3;
    if (depth == 3) depth = 2;
    return (page & 31u) | (depth << 7) |
        (depth < 2 ? ((clut & 0x7fffu) << 9) : 0u);
}
static inline uint32_t bunuelo_memo_window(uint32_t win)
{
    return (win & 0x3ffu) ? (win & 0xfffffu) : 0u;
}
static inline unsigned bunuelo_memo_set(uint32_t key)
{
    return (key ^ (key >> 9) ^ (key >> 15) ^ (key >> 7)) & 31u;
}
typedef struct {
    uint32_t key, win, generation, epoch;
    tcache *tex;
    int u0,u1,v0,v1;
} BunueloTexMemo;
static inline int bunuelo_memo_live(const BunueloTexMemo *m,uint32_t generation,uint32_t epoch)
{
    return m->generation==generation && m->epoch==epoch && m->tex!=0;
}
static inline int bunuelo_memo_match(const BunueloTexMemo *m,uint32_t key,uint32_t win,
 uint32_t generation,uint32_t epoch,int u0,int u1,int v0,int v1)
{
    return bunuelo_memo_live(m,generation,epoch) && m->key==key && m->win==win &&
        u0>=m->u0 && u1<=m->u1 && v0>=m->v0 && v1<=m->v1;
}
static inline unsigned bunuelo_memo_victim(const BunueloTexMemo m[2],
    uint32_t generation,uint32_t epoch,unsigned next)
{
    if(!bunuelo_memo_live(m,generation,epoch))return 0;
    if(!bunuelo_memo_live(m+1,generation,epoch))return 1;
    return next&1u;
}
#endif
