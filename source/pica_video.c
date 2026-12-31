/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <citro2d.h>
#include <string.h>
#include "pica_video.h"
#include "pica_tile.h"
#include "core.h"

static C3D_RenderTarget *target;
static C3D_Tex tex;
static uint16_t *stage;
static unsigned tw,th;
static bool active,use_dma,checked_real,first_draw;
static unsigned last_w,last_h;

static unsigned pow2(unsigned n){unsigned v=8;while(v<n)v*=2;return v;}
static bool drain(void){
    if(!C3D_FrameBegin(0))return false;
    C3D_FrameEnd(0);return true;
}
static void free_texture(void){
    if(tw){C3D_TexDelete(&tex);tw=th=0;}
    if(stage){linearFree(stage);stage=NULL;}
}
static bool texture(unsigned w,unsigned h){
    unsigned nw=pow2(w),nh=pow2(h);
    if(nw==tw&&nh==th)return true;
    if(!drain())return false;
    free_texture();
    if(use_dma){stage=linearAlloc(nw*nh*2);if(!stage)return false;}
    if(!C3D_TexInit(&tex,nw,nh,GPU_RGB565)){
        if(stage){linearFree(stage);stage=NULL;}return false;
    }
    tw=nw;th=nh;C3D_TexSetFilter(&tex,GPU_NEAREST,GPU_NEAREST);
    if(stage)memset(stage,0,tw*th*2);
    checked_real=false;
    return true;
}
static bool upload(const void *pixels,unsigned w,unsigned h,size_t pitch){
    if(!texture(w,h))return false;
    if(use_dma){
        for(unsigned y=0;y<h;y++)
            memcpy(stage+y*tw,(const uint8_t*)pixels+y*pitch,w*2);
        GSPGPU_FlushDataCache(stage,tw*th*2);
        C3D_SyncDisplayTransfer((u32*)stage,GX_BUFFER_DIM(tw,th),
            (u32*)tex.data,GX_BUFFER_DIM(tw,th),
            GX_TRANSFER_FLIP_VERT(1)|GX_TRANSFER_OUT_TILED(1)|GX_TRANSFER_RAW_COPY(0)|
            GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565)|
            GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    }else{
        // Wait for the previous GPU read before writing the same texture.
        if(!drain())return false;
        if(!pica_tile565(tex.data,tw,th,pixels,w,h,pitch))return false;
        C3D_TexFlush(&tex);
    }
    return true;
}
static bool submit(unsigned w,unsigned h,uint8_t **written){
    if(!C3D_FrameBegin(0))return false;
    const Tex3DS_SubTexture sub={
        .width=w,.height=h,.left=0,.right=(float)w/tw,
        .top=1.0f,.bottom=1.0f-(float)h/th
    };
    C2D_Image img={&tex,&sub};
    C2D_TargetClear(target,C2D_Color32(0,0,0,255));
    C2D_SceneBegin(target);
    C2D_DrawRectSolid(0,0,0,40,240,C2D_Color32(0,0,150,255));
    C2D_DrawRectSolid(360,0,0,40,240,C2D_Color32(0,0,150,255));
    bool ok=C2D_DrawImageAt(img,40,0,0,NULL,320.0f/w,240.0f/h);
    C2D_Flush();
    if(written)*written=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
    C3D_FrameEnd(0);return ok;
}
// Read the exact framebuffer supplied to the queued display transfer, only
// after its completion. This checks output memory, not the physical LCD.
static int probe_output(uint8_t *fb,bool green_fixture){
    if(!fb||!drain()||gfxGetScreenFormat(GFX_TOP)!=GSP_BGR8_OES)return -1;
    if(R_FAILED(GSPGPU_InvalidateDataCache(fb,400*240*3)))return -1;
    unsigned lit=0;
    for(unsigned x=48;x<360;x+=16)
        for(unsigned y=8;y<240;y+=16){
            const uint8_t *p=fb+3*(x*240+239-y);
            if(green_fixture ? (p[1]>120&&p[0]<40&&p[2]<40) : (p[0]||p[1]||p[2]))lit++;
        }
    return (int)lit;
}
static unsigned probe_source(const void *src,unsigned w,unsigned h,size_t pitch){
    unsigned lit=0;
    for(unsigned y=0;y<12;y++)for(unsigned x=0;x<16;x++){
        uint16_t p;memcpy(&p,(const uint8_t*)src+(size_t)(y*h/12)*pitch+2*(x*w/16),2);
        if(p)lit++;
    }
    return lit;
}
void pica_video_stop(void){
    if(!active)return;
    drain();free_texture();
    C3D_RenderTargetDelete(target);target=NULL;
    C2D_Fini();C3D_Fini();active=false;
    gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
}
bool pica_video_start(bool dma){
    if(active)return true;
    use_dma=dma;
    // Use the default C2D screen target and its documented RGB8 transfer.
    // Do not re-link the target or mismatch the physical framebuffer format.
    gfxSetScreenFormat(GFX_TOP,GSP_BGR8_OES);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))goto fail;
    if(!C2D_Init(16)){C3D_Fini();goto fail;}
    C2D_Prepare();
    target=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    if(!target){C2D_Fini();C3D_Fini();goto fail;}
    active=true;checked_real=false;first_draw=false;last_w=last_h=0;
    uint16_t fixture[64*64];
    for(unsigned i=0;i<64*64;i++)fixture[i]=0x07e0;
    uint8_t *written=NULL;
    bool ok=upload(fixture,64,64,128)&&submit(64,64,&written);
    int lit=ok?probe_output(written,true):-1;
    core_note("PICA selftest mode=%s draw=%d output_green=%d format=%d\n",
              dma?"DMA":"TILE",ok,lit,gfxGetScreenFormat(GFX_TOP));
    if(lit<250){pica_video_stop();return false;}
    return true;
fail:
    gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
    return false;
}
bool pica_video_draw(const void *pixels,unsigned w,unsigned h,size_t pitch,
                     enum retro_pixel_format fmt){
    if(!active||!pixels||!w||!h||w>1024||h>512||
       fmt!=RETRO_PIXEL_FORMAT_RGB565||pitch<w*2||pitch>8192)return false;
    if(w!=last_w||h!=last_h){checked_real=false;last_w=w;last_h=h;}
    if(!upload(pixels,w,h,pitch))return false;
    unsigned lit=checked_real?0:probe_source(pixels,w,h,pitch);
    bool verify=!checked_real&&lit>=16;
    uint8_t *written=NULL;
    if(!submit(w,h,verify?&written:NULL))return false;
    if(!first_draw){core_note("PICA first draw OK (submitted)\n");first_draw=true;}
    if(verify){
        int out=probe_output(written,false);
        core_note("PICA imagecheck %ux%u source_lit=%u output_lit=%d\n",w,h,lit,out);
        if(out<=0)return false;
        checked_real=true;
    }
    return true;
}
