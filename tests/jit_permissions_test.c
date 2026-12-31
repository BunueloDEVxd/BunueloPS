/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "bunuelo_jit_permissions.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const uint32_t a=0x0848a000u, n=0x00401000u;
    /* Exact local/remote permission discrepancy observed on hardware. */
    assert(bunuelo_permission_end(a,0,a,n,3,5,0,a,n,7,5)==(uint64_t)a+n);
    assert(bunuelo_permission_end(a,0,a,n,7,5,0,a,n,7,5)==(uint64_t)a+n);
    assert(!bunuelo_permission_end(a,0,a,n,3,5,0,a,n,3,5));
    assert(!bunuelo_permission_end(a,0,a,n,7,5,0,a,n,3,5));
    assert(!bunuelo_permission_end(a,0,a,n,3,5,-1,a,n,7,5));
    assert(!bunuelo_permission_end(a,-1,a,n,3,5,0,a,n,7,5));
    assert(!bunuelo_permission_end(a,0,a,n,1,5,0,a,n,7,5));
    assert(!bunuelo_permission_end(a,0,a,n,3,5,0,a+4096,n,7,5));
    assert(!bunuelo_permission_end(a,0,a,n,3,5,0,a,n,7,4));
    assert(!bunuelo_permission_end(a,0,a,n,3,5,0,a,0,7,5));
    assert(bunuelo_permission_end(a,0,a,n,3,5,0,a,4096,7,5)==(uint64_t)a+4096);
    assert(!bunuelo_permission_end(0xfffff000,0,0xfffff000,0x2000,3,5,0,0xfffff000,0x2000,7,5));
    assert(bunuelo_permission_end(a,0,a,n,3,4,0,a,n,7,4)==(uint64_t)a+n);
    assert(!bunuelo_permission_end(a,0,a,n,3,4,0,a,n,7,5));
    assert(!bunuelo_permission_end(a,0,a,n,3,3,0,a,n,7,3));
    puts("JIT permissions: 15 cases passed");
    assert(!bunuelo_cache_near_image(0x083b9000,0x401000,0x100000,0x566760));
    assert(bunuelo_cache_near_image(0x00500000,0x401000,0x100000,0x950000));
    assert(bunuelo_arm_branch_in_range(0x04000000,0x02000008));
    assert(!bunuelo_arm_branch_in_range(0x04000000,0x02000004));
    assert(bunuelo_arm_branch_in_range(0x04000000,0x06000004));
    assert(!bunuelo_arm_branch_in_range(0x04000000,0x06000008));
    assert(!bunuelo_arm_branch_in_range(0x100000,0x100001));
    assert(!bunuelo_cache_near_image(0xfffff000,0x4000,0x100000,0x200000));
    puts("ARM branch range: 8 cases passed");
    return 0;
}
