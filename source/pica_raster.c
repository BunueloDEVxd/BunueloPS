/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "pica_raster.h"
#include "core.h"
#include "pica_tile.h"
#define SIDE BUNUELO_PICA_SIDE
extern void bunuelo_gpu_pica_rect_set(BunueloPicaRects hook);
static C3D_RenderTarget *target;
static uint16_t *readback,*reference;
static C3D_Tex sprite_tex;
static bool sprite_alloc,sprite_enabled;
static uint16_t *decoded,*cached,*packed;
static unsigned cached_w,cached_h,sprite_attempts,sprite_accepted,sprite_rejected,sprite_slow,sprite_hits;
static uint64_t sprite_gpu_ticks,sprite_cpu_ticks,sprite_copy_ticks;
extern void bunuelo_gpu_pica_sprite_set(BunueloPicaSprite hook);
static bool initialized,enabled;
static unsigned orientation,attempts,accepted,rejected,slow;
static uint64_t gpu_ticks,cpu_ticks,copy_ticks;
static unsigned expand5(unsigned x){return (x<<3)|(x>>2);}
static unsigned index_at(unsigned x,unsigned y,unsigned mode){
    if(mode&4){unsigned t=x;x=y;y=t;}
    if(mode&1)x=SIDE-1-x;
    if(mode&2)y=SIDE-1-y;
    return y*SIDE+x;
}
static uint16_t pixel(unsigned x,unsigned y,unsigned mode){return readback[index_at(x,y,mode)]>>1;}
static bool transfer_target(void){
    C3D_SyncDisplayTransfer((u32*)target->frameBuf.colorBuf,GX_BUFFER_DIM(SIDE,SIDE),
        (u32*)readback,GX_BUFFER_DIM(SIDE,SIDE),
        GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|
        GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB5A1)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB5A1)|
        GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    return R_SUCCEEDED(GSPGPU_InvalidateDataCache(readback,SIDE*SIDE*2));
}
static bool render(const BunueloPicaRect *r,unsigned n,unsigned ox,unsigned oy){
    if(!C3D_FrameBegin(0))return false;
    C2D_SceneBegin(target);
    bool ok=true;
    for(unsigned i=0;i<n;i++){
        unsigned c=r[i].color;
        // Reverse R/B at the shader input: packed RGB5A1 >> 1 is PS1 BGR555.
        uint32_t rgba=C2D_Color32(expand5(c>>10),expand5((c>>5)&31),expand5(c&31),255);
        if(!C2D_DrawRectSolid(r[i].x-ox,r[i].y-oy,0,r[i].w,r[i].h,rgba)){ok=false;break;}
    }
    C2D_Flush();
    C3D_FrameEnd(0);
    C3D_FrameSync();
    if(!ok)return false;
    return transfer_target();
}
static void fill_reference(const BunueloPicaRect *r,unsigned n,unsigned ox,unsigned oy){
    for(unsigned i=0;i<n;i++){
        unsigned x=r[i].x-ox,y=r[i].y-oy;
        for(unsigned dy=0;dy<r[i].h;dy++){
            uint16_t *p=reference+(y+dy)*SIDE+x;
            for(unsigned dx=0;dx<r[i].w;dx++)p[dx]=r[i].color;
        }
    }
}
static bool validate(const BunueloPicaRect *r,unsigned n,unsigned ox,unsigned oy,unsigned mode){
    for(unsigned i=0;i<n;i++)
        for(unsigned y=r[i].y-oy;y<r[i].y-oy+r[i].h;y++)
            for(unsigned x=r[i].x-ox;x<r[i].x-ox+r[i].w;x++)
                if(pixel(x,y,mode)!=reference[y*SIDE+x])return false;
    return true;
}
// A one-entry cache is keyed by actual decoded texels (including STP), not
// the VRAM address alone. Changed CLUT or texture content invalidates it.
static bool render_sprite(unsigned w,unsigned h){
    unsigned n=w*h;
    if(cached_w==w&&cached_h==h&&!memcmp(decoded,cached,n*2))sprite_hits++;
    else{
        for(unsigned i=0;i<n;i++)packed[i]=(uint16_t)((decoded[i]&0x7fff)<<1)|1;
        if(!pica_tile565(sprite_tex.data,BUNUELO_SPRITE_SIDE,BUNUELO_SPRITE_SIDE,packed,w,h,w*2))return false;
        C3D_TexFlush(&sprite_tex);
        memcpy(cached,decoded,n*2);cached_w=w;cached_h=h;
    }
    if(!C3D_FrameBegin(0))return false;
    C2D_SceneBegin(target);
    const Tex3DS_SubTexture sub={.width=w,.height=h,.left=0,.right=(float)w/BUNUELO_SPRITE_SIDE,
        .top=1.0f,.bottom=1.0f-(float)h/BUNUELO_SPRITE_SIDE};
    C2D_Image img={&sprite_tex,&sub};
    bool ok=C2D_DrawImageAt(img,0,0,0,NULL,1,1);
    C2D_Flush();C3D_FrameEnd(0);C3D_FrameSync();
    return ok&&transfer_target();
}
static bool verify_sprite(unsigned w,unsigned h){
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
        if(pixel(x,y,orientation)!=(decoded[y*w+x]&0x7fff))return false;
    return true;
}
static bool texture_probe(void){
    size_t bytes=BUNUELO_SPRITE_SIDE*BUNUELO_SPRITE_SIDE*2;
    decoded=malloc(bytes);cached=malloc(bytes);packed=malloc(bytes);
    if(!decoded||!cached||!packed)return false;
    if(!C3D_TexInit(&sprite_tex,BUNUELO_SPRITE_SIDE,BUNUELO_SPRITE_SIDE,GPU_RGBA5551))return false;
    sprite_alloc=true;C3D_TexSetFilter(&sprite_tex,GPU_NEAREST,GPU_NEAREST);
    const unsigned w=43,h=37;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
        decoded[y*w+x]=(uint16_t)(((x*37u+y*133u)^(x*y*17u))&0x7fff);
    decoded[0]=0;decoded[1]=0x8000;decoded[2]=0xffff;
    if(!render_sprite(w,h)||!verify_sprite(w,h))return false;
    // Reuse exactly the same texture, then mutate one texel to check invalidation.
    if(!render_sprite(w,h)||!verify_sprite(w,h))return false;
    decoded[9]^=0x7fff;
    return render_sprite(w,h)&&verify_sprite(w,h);
}
bool pica_raster_sprite_ready(void){return sprite_enabled;}
bool pica_raster_sprite(uint16_t *dst,const uint8_t *src,const uint16_t *clut,unsigned w,unsigned h,unsigned depth,unsigned odd){
    if(!sprite_enabled||!dst||!src||!clut||!w||!h||w>BUNUELO_SPRITE_SIDE||h>BUNUELO_SPRITE_SIDE||
       (depth!=4&&depth!=8)||odd>1)return false;
    sprite_attempts++;
    uint64_t t=svcGetSystemTick();
    bunuelo_sprite_decode(decoded,src,clut,w,h,depth,odd);
    uint64_t cpu=svcGetSystemTick()-t;sprite_cpu_ticks+=cpu;
    t=svcGetSystemTick();
    bool ok=render_sprite(w,h)&&verify_sprite(w,h);
    uint64_t gpu=svcGetSystemTick()-t;sprite_gpu_ticks+=gpu;
    if(!ok){
        sprite_rejected++;sprite_enabled=false;bunuelo_gpu_pica_sprite_set(NULL);
        core_note("PICA sprite fallback mismatch attempt=%u\n",sprite_attempts);
        return false;
    }
    t=svcGetSystemTick();
    // Zero texel leaves VRAM unchanged; the source STP bit is copied exactly.
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        uint16_t c=decoded[y*w+x];
        if(c)dst[y*1024+x]=pixel(x,y,orientation)|(c&0x8000);
    }
    uint64_t copy=svcGetSystemTick()-t;sprite_copy_ticks+=copy;sprite_accepted++;
    if(gpu+copy>cpu*2)sprite_slow++;
    if(sprite_slow>=3){sprite_enabled=false;bunuelo_gpu_pica_sprite_set(NULL);
        core_note("PICA sprite auto fallback: overhead high\n");}
    return true;
}
void pica_raster_stop(void){
    enabled=false;sprite_enabled=false;
    if(initialized){
        C3D_FrameSync();
        if(sprite_alloc){C3D_TexDelete(&sprite_tex);sprite_alloc=false;}
        if(target){C3D_RenderTargetDelete(target);target=NULL;}
        C2D_Fini(); C3D_Fini();
        initialized=false;
    }
    if(readback){linearFree(readback);readback=NULL;}
    free(reference);reference=NULL;
    free(decoded);decoded=NULL;free(cached);cached=NULL;free(packed);packed=NULL;
}
bool pica_raster_start(void){
    pica_raster_stop();
    attempts=accepted=rejected=slow=0;gpu_ticks=cpu_ticks=copy_ticks=0;
    cached_w=cached_h=sprite_attempts=sprite_accepted=sprite_rejected=sprite_slow=sprite_hits=0;
    sprite_gpu_ticks=sprite_cpu_ticks=sprite_copy_ticks=0;
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){core_note("PICA raster init failed C3D\n");return false;}
    if(!C2D_Init(64)){C3D_Fini();core_note("PICA raster init failed C2D\n");return false;}
    initialized=true;
    C2D_Prepare();
    target=C3D_RenderTargetCreate(SIDE,SIDE,GPU_RB_RGBA5551,-1);
    readback=linearAlloc(SIDE*SIDE*2);
    reference=malloc(SIDE*SIDE*2);
    if(!target||!readback||!reference){core_note("PICA raster allocation failed\n");pica_raster_stop();return false;}
    memset(readback,0,SIDE*SIDE*2);
    GSPGPU_FlushDataCache(readback,SIDE*SIDE*2);
    // Asymmetric overlapping rectangles, all channels, full coverage and edges.
    const BunueloPicaRect fixture[]={{0,0,SIDE,SIDE,0x4210},{9,13,75,109,0x001f},
        {55,40,130,39,0x03e0},{170,110,86,146,0x7c00},{1,2,7,3,0x1234},
        {253,251,3,5,0x7fff},{121,192,40,16,0}};
    unsigned n=sizeof(fixture)/sizeof(fixture[0]);
    fill_reference(fixture,n,0,0);
    bool drawn=render(fixture,n,0,0);
    if(drawn)for(orientation=0;orientation<8;orientation++)
        if(validate(fixture,n,0,0,orientation)){enabled=true;break;}
    core_note("PICA raster selftest draw=%d exact=%d orientation=%u pixels=%u\n",drawn,enabled,orientation,SIDE*SIDE);
    if(!enabled)pica_raster_stop();
    else{sprite_enabled=texture_probe();core_note("PICA sprite selftest exact=%d cache_hits=%u\n",sprite_enabled,sprite_hits);sprite_hits=0;}
    return enabled;
}
bool pica_raster_rects(uint16_t *vram,const BunueloPicaRect *r,unsigned n){
    if(!enabled)return false;
    unsigned ox,oy,w,h;
    if(!bunuelo_rect_bounds(r,n,&ox,&oy,&w,&h))return false;
    attempts++;
    // Validate every touched pixel during the initial hardware experiment;
    // if the target differs, no PS1 VRAM has been modified, so UNAI replays.
    uint64_t t=svcGetSystemTick();
    fill_reference(r,n,ox,oy);
    uint64_t cpu=svcGetSystemTick()-t;
    cpu_ticks+=cpu;
    t=svcGetSystemTick();
    bool ok=render(r,n,ox,oy)&&validate(r,n,ox,oy,orientation);
    uint64_t gpu=svcGetSystemTick()-t;gpu_ticks+=gpu;
    if(!ok){rejected++;enabled=false;bunuelo_gpu_pica_rect_set(NULL);core_note("PICA raster fallback mismatch batch=%u\n",attempts);return false;}
    t=svcGetSystemTick();
    for(unsigned i=0;i<n;i++)
        for(unsigned dy=0;dy<r[i].h;dy++){
            uint16_t *dst=vram+(r[i].y+dy)*1024+r[i].x;
            for(unsigned dx=0;dx<r[i].w;dx++)
                dst[dx]=pixel(r[i].x-ox+dx,r[i].y-oy+dy,orientation);
        }
    uint64_t copy=svcGetSystemTick()-t;copy_ticks+=copy;accepted++;
    // This is a conservative diagnostic, not a fair GPU/CPU benchmark:
    // reference writes are tightly packed and GPU time includes verification.
    if(gpu+copy>cpu*2)slow++;
    if(slow>=3){enabled=false;bunuelo_gpu_pica_rect_set(NULL);core_note("PICA raster auto fallback: overhead high (%u slow batches)\n",slow);}
    return true;
}
void pica_raster_report(void){
    const double ms=1000.0/SYSCLOCK_ARM11;
    core_note("PICA raster enabled=%d attempts=%u accepted=%u rejected=%u slow=%u gpu_verify_ms=%.3f cpu_reference_ms=%.3f copy_ms=%.3f\n",
        enabled,attempts,accepted,rejected,slow,gpu_ticks*ms,cpu_ticks*ms,copy_ticks*ms);
    core_note("PICA sprite enabled=%d attempts=%u accepted=%u rejected=%u slow=%u hits=%u gpu_verify_ms=%.3f decode_ms=%.3f copy_ms=%.3f\n",
        sprite_enabled,sprite_attempts,sprite_accepted,sprite_rejected,sprite_slow,sprite_hits,sprite_gpu_ticks*ms,sprite_cpu_ticks*ms,sprite_copy_ticks*ms);
}
