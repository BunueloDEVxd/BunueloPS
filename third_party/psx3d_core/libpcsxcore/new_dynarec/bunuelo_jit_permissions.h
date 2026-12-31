/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_JIT_PERMISSIONS_H
#define BUNUELO_JIT_PERMISSIONS_H
#include <stdint.h>

/* 3DS permission bits: R=1 W=2 X=4; code state=4 or private state=5.
 * Both queries must cover the requested address. The process-handle
 * query must explicitly report execute; the local query must report RW.
 * Return the end of their intersection, or zero when not confirmed. */
static inline uint64_t bunuelo_permission_end(
    uint32_t addr, int32_t local_rc, uint32_t local_base, uint32_t local_size,
    uint32_t local_perm, uint32_t local_state, int32_t process_rc,
    uint32_t process_base, uint32_t process_size, uint32_t process_perm,
    uint32_t process_state)
{
    uint64_t le=(uint64_t)local_base+local_size;
    uint64_t pe=(uint64_t)process_base+process_size;
    if(local_rc || process_rc || (local_perm&3)!=3 || (process_perm&7)!=7 ||
       (local_state!=4 && local_state!=5) || local_state!=process_state ||
       addr<local_base || addr<process_base || addr>=le || addr>=pe ||
       le>UINT64_C(0x100000000) || pe>UINT64_C(0x100000000))
        return 0;
    return le<pe?le:pe;
}
/* ARM B/BL immediate: signed 24-bit word offset from PC+8. */
static inline int bunuelo_arm_branch_in_range(uint32_t from, uint32_t to)
{
    int64_t delta=(int64_t)to-(int64_t)from-8;
    return !((from|to)&3) && delta>=-INT64_C(33554432) && delta<INT64_C(33554432);
}
/* Conservatively require all addresses of the cache to reach the entire
 * linked image. Check both endpoints, since the displacement is monotonic. */
static inline int bunuelo_cache_near_image(uint32_t cache_start, uint32_t cache_size,
                                           uint32_t image_start, uint32_t image_end)
{
    uint64_t cache_end=(uint64_t)cache_start+cache_size;
    if(cache_size<4 || (cache_size&3) || image_end<=image_start ||
       image_end-image_start<4 || cache_end>UINT64_C(0x100000000))
        return 0;
    uint32_t last=(uint32_t)(cache_end-4);
    uint32_t image_last=(image_end-1)&~UINT32_C(3);
    return bunuelo_arm_branch_in_range(cache_start,image_start) &&
           bunuelo_arm_branch_in_range(cache_start,image_last) &&
           bunuelo_arm_branch_in_range(last,image_start) &&
           bunuelo_arm_branch_in_range(last,image_last);
}
#endif
