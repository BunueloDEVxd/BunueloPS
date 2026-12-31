/* SPDX-License-Identifier: GPL-2.0-or-later */
// Directly exercise the production cache with minimal renderer types.
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef uint16_t le16_t;
static inline uint16_t le16_raw(le16_t x){return x;}
struct gpu_unai_inner_t {
    int y0,y1;
    u32 u,v,ilace_mask,mask_v00u;
    const le16_t *CBA;
};
static struct {le16_t *vram;} gpu_unai;
#include "bunuelo_render_cache.h"

int main(){
    static_assert(BUNUELO_DEFAULT_PALETTE_SLOTS==128,"default palette capacity");
    le16_t clut[16]={1,2,3,4};
    const uintptr_t addr=(uintptr_t)clut;
    u32 a=1,b=2;
    const u32 key=(u32)(addr>>1)^(16u<<11);
    const u32 ha=bunuelo_mix(key^(a*37u));
    while(true){
        const u32 hb=bunuelo_mix(key^(b*37u));
        if((ha&31)==(hb&31) && (ha&127)!=(hb&127))break;
        ++b;assert(b<100000);
    }
    bool hit;
    bunuelo_cache_entries=32;bunuelo_cache_reset();
    BunueloPaletteEntry *e=bunuelo_palette_lookup(clut,16,a,0,hit);
    assert(!hit);bunuelo_palette_finish(e,true);
    e=bunuelo_palette_lookup(clut,16,b,0,hit);
    assert(!hit);bunuelo_palette_finish(e,true);
    e=bunuelo_palette_lookup(clut,16,a,0,hit);
    assert(!hit); // collision at 32
    bunuelo_cache_entries=1;bunuelo_cache_reset();
    e=bunuelo_palette_lookup(clut,16,a,0,hit);
    assert(!hit);e->result[0]=123;bunuelo_palette_finish(e,true);
    e=bunuelo_palette_lookup(clut,16,b,0,hit);
    assert(!hit);e->result[0]=456;bunuelo_palette_finish(e,true);
    e=bunuelo_palette_lookup(clut,16,a,0,hit);
    assert(hit&&e->valid&&e->result[0]==123);
    e=bunuelo_palette_lookup(clut,16,b,0,hit);
    assert(hit&&e->valid&&e->result[0]==456);
    clut[0]=99;
    e=bunuelo_palette_lookup(clut,16,b,0,hit);
    assert(!hit&&!e->valid&&bunuelo_cache_stats[6]==1);
    bunuelo_palette_finish(e,false);
    e=bunuelo_palette_lookup(clut,16,b,0,hit);
    assert(hit&&!e->valid); // cached rejection remains a fallback
    printf("Palette 128: collision avoided, content invalidation and rejection OK; +%zu B\n",
        sizeof(BunueloPaletteEntry)*(BUNUELO_DEFAULT_PALETTE_SLOTS-32));
}
