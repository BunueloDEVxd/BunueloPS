// SPDX-License-Identifier: GPL-2.0-or-later
// BunueloPS: bounded, synchronous, content-validated render cache.
// All raw snapshots are compared before reuse; no write hooks can be missed.
#ifndef BUNUELO_RENDER_CACHE_H
#define BUNUELO_RENDER_CACHE_H
#include <string.h>
// 0=off, 1=palette only, 16/32/64=experimental sprite + palette.
static unsigned bunuelo_cache_entries=1;
static uint32_t bunuelo_cache_stats[8];
// sprite hit/miss/invalidation/bypass; palette hit/miss/invalidation/rejection
struct BunueloSpriteEntry {
    u32 texture,palette;
    u8 w,h,depth,odd,state,opaque; // 0 empty, 1 seen, 2 filled
    u8 raw[32*32];
    le16_t clut[256], pixels[32*32];
};
struct BunueloPaletteEntry {
    uintptr_t address;
    u32 light;
    unsigned n,kind;
    bool filled, valid;
    le16_t original[256], result[256];
};
static BunueloSpriteEntry bunuelo_sprites[64];
static constexpr unsigned BUNUELO_DEFAULT_PALETTE_SLOTS=128;
static BunueloPaletteEntry bunuelo_palettes[BUNUELO_DEFAULT_PALETTE_SLOTS];
static BunueloPaletteEntry bunuelo_palette_scratch;
static inline void bunuelo_cache_reset()
{
    memset(bunuelo_sprites,0,sizeof bunuelo_sprites);
    memset(bunuelo_palettes,0,sizeof bunuelo_palettes);
    memset(bunuelo_cache_stats,0,sizeof bunuelo_cache_stats);
}
static inline u32 bunuelo_mix(u32 x){
    x ^= x>>16; x *= 0x7feb352du; x ^= x>>15; return x;
}
// n is 16/256. kind separates ARM sprite (5-bit modulation) and polygons.
static inline BunueloPaletteEntry *bunuelo_palette_lookup(const le16_t *src,unsigned n,u32 light,unsigned kind,bool &hit)
{
    if(!bunuelo_cache_entries){hit=false;return &bunuelo_palette_scratch;}
    uintptr_t address=(uintptr_t)src;
    unsigned slots=bunuelo_cache_entries==1?BUNUELO_DEFAULT_PALETTE_SLOTS:
        (bunuelo_cache_entries>32?32:bunuelo_cache_entries);
    unsigned idx=bunuelo_mix((u32)(address>>1) ^ (light*37u) ^ (n<<11) ^ (kind<<19))&(slots-1);
    BunueloPaletteEntry &e=bunuelo_palettes[idx];
    bool key=e.filled && e.address==address && e.n==n && e.light==light && e.kind==kind;
    hit=key && !memcmp(e.original,src,n*sizeof(le16_t));
    if(hit){bunuelo_cache_stats[4]++;return &e;}
    bunuelo_cache_stats[5]++;
    if(key)bunuelo_cache_stats[6]++;
    e.address=address;e.n=n;e.light=light;e.kind=kind;e.filled=false;e.valid=false;
    memcpy(e.original,src,n*sizeof(le16_t));
    return &e;
}
static inline void bunuelo_palette_finish(BunueloPaletteEntry *e,bool valid){
    e->filled=true;e->valid=valid;
    if(!valid && bunuelo_cache_entries)bunuelo_cache_stats[7]++;
}
static inline bool bunuelo_rect_overlap(unsigned a,unsigned aw,unsigned ah,unsigned b,unsigned bw,unsigned bh){
    unsigned ax=a%2048,ay=a/2048,bx=b%2048,by=b/2048;
    return ax<bx+bw && bx<ax+aw && ay<by+bh && by<ay+ah;
}
static inline bool bunuelo_clut_overlap(unsigned addr,unsigned len,unsigned dst,unsigned w,unsigned h){
    unsigned first=addr/2048,last=(addr+len-1)/2048;
    for(unsigned row=first;row<=last;row++){
        unsigned start=addr>row*2048?addr:row*2048;
        unsigned end=addr+len<(row+1)*2048?addr+len:(row+1)*2048;
        if(bunuelo_rect_overlap(start,end-start,1,dst,w,h))return true;
    }
    return false;
}
// Only raw, non-blended, non-masked 4/8bpp sprites in an unwrapped window.
static inline bool bunuelo_sprite_cache_draw(le16_t *dest,u32 w,const u8 *base,
        const gpu_unai_inner_t &inn,unsigned depth)
{
    if(bunuelo_cache_entries<16)return false;
    unsigned h=inn.y1-inn.y0,u=inn.u,v=inn.v;
    if(w<8||h<4||w>32||h>32||w*h<64||u>=256||v>=256||u+w>256||v+h>256||
       inn.ilace_mask||inn.mask_v00u!=0xff0000ffu){
        bunuelo_cache_stats[3]++;return false;
    }
    const u8 *vram=(const u8 *)gpu_unai.vram;
    uintptr_t vr=(uintptr_t)vram, tx=(uintptr_t)base, dp=(uintptr_t)dest, cp=(uintptr_t)inn.CBA;
    if(tx<vr||dp<vr||cp<vr||tx-vr>=1048576u||dp-vr>=1048576u||cp-vr>=1048576u){
        bunuelo_cache_stats[3]++;return false;
    }
    unsigned odd=depth==4?(u&1):0;
    unsigned rowbytes=depth==4?(w+odd+1)/2:w;
    unsigned texture=(unsigned)(tx-vr)+v*2048+(depth==4?u/2:u);
    unsigned dst=(unsigned)(dp-vr),palette=(unsigned)(cp-vr),n=depth==4?16:256;
    if(texture>=1048576u||texture%2048+rowbytes>2048||texture/2048+h>512||
       dst%2048+w*2>2048||dst/2048+h>512||palette+n*2>1048576u||
       bunuelo_rect_overlap(texture,rowbytes,h,dst,w*2,h)||
       bunuelo_clut_overlap(palette,n*2,dst,w*2,h)){
        bunuelo_cache_stats[3]++;return false;
    }
    unsigned hash=bunuelo_mix(texture ^ (palette*33u) ^ (w<<23) ^ (h<<17) ^ (depth<<12) ^ odd);
    BunueloSpriteEntry &e=bunuelo_sprites[hash&(bunuelo_cache_entries-1)];
    bool key=e.state && e.texture==texture && e.palette==palette && e.w==w && e.h==h && e.depth==depth && e.odd==odd;
    // Do not decode one-off sprites: first encounter records the key only.
    if(!key){
        e.texture=texture;e.palette=palette;e.w=w;e.h=h;e.depth=depth;e.odd=odd;e.state=1;
        bunuelo_cache_stats[1]++;return false;
    }
    bool same=e.state==2 && !memcmp(e.clut,inn.CBA,n*2);
    const u8 *source=vram+texture;
    if(same)for(unsigned y=0;y<h;y++)
        if(memcmp(e.raw+y*rowbytes,source+y*2048,rowbytes)){same=false;break;}
    if(same)bunuelo_cache_stats[0]++;
    else{
        bunuelo_cache_stats[1]++;
        if(e.state==2)bunuelo_cache_stats[2]++;
        memcpy(e.clut,inn.CBA,n*2);
        bool opaque=true;
        for(unsigned y=0;y<h;y++){
            const u8 *row=source+y*2048;
            memcpy(e.raw+y*rowbytes,row,rowbytes);
            for(unsigned x=0;x<w;x++){
                unsigned index=depth==4?((row[(x+odd)>>1]>>(((x+odd)&1)*4))&15):row[x];
                le16_t c=e.clut[index];
                e.pixels[y*w+x]=c;opaque &= le16_raw(c)!=0;
            }
        }
        e.opaque=opaque;e.state=2;
    }
    for(unsigned y=0;y<h;y++,dest+=1024){
        const le16_t *row=e.pixels+y*w;
        if(e.opaque)memcpy(dest,row,w*2);
        else for(unsigned x=0;x<w;x++)if(le16_raw(row[x]))dest[x]=row[x];
    }
    return true;
}
#endif
