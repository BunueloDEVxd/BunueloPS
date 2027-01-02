/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <citro2d.h>
#include <string.h>
#include "native_video.h"
#include "core.h"
#include "pica_tile.h"
#include "../third_party/psx3d_core/plugins/gpu_pica/gpu_pica.h"
extern const unsigned char pica_shbin[];
extern const unsigned int pica_shbin_size;
static C3D_RenderTarget *top;
static C3D_Tex movie;
static u16 *movie_stage;
static bool movie_pending, movie_logged, movie_lit, movie_checked;
extern bool pica_rgb24_active(void);
extern unsigned pica_guard_take(void);
extern void (*pica_guard_checkpoint)(void);
static void guard_checkpoint(void){core_note("PICA queue guard: first early submission completed\n");core_log_flush();}
static bool c3d,c2d,opened,active,movie_valid,first,first_gpu;
static unsigned mw,mh, gpu_count,cpu_count,blank_count,probe_count,shown_gpu;
static bool probe_lit;
static int probe_output(uint8_t *fb,bool green){
    if(!fb||gfxGetScreenFormat(GFX_TOP)!=GSP_BGR8_OES)return -1;
    if(C3D_FrameBegin(0))C3D_FrameEnd(0);
    C3D_FrameSync();
    if(R_FAILED(GSPGPU_InvalidateDataCache(fb,400*240*3)))return -1;
    int lit=0;
    for(unsigned x=48;x<360;x+=16)for(unsigned y=8;y<240;y+=16){
        const uint8_t *p=fb+3*(x*240+239-y);
        lit+=green?(p[1]>120&&p[0]<40&&p[2]<40):(p[0]||p[1]||p[2]);
    }
    return lit;
}
static void open_frame(void){
    if(opened)return;
    C3D_FrameBegin(0);
    opened=true;pica_frame_started();
}
static void end_frame(void){
    if(!opened)return;
    pica_prepare_present();C3D_FrameEnd(0);pica_frame_ended();opened=false;
}
void native_video_checkpoint(void){if(active)end_frame();}
/* Called on the main thread, before libctru releases GSP rights.
 * Do not destroy render targets/PS1 VRAM during a HOME transition. */
void native_video_suspend(void){
    if(!active)return;
    end_frame();
    /* Citro3D APT suspend hook runs next and waits for the GX queue.
     * Do not wait for two VBlanks during APT transition. */
}
/* APT cancellation after completed suspend: queue already drained by
 * Citro3D hook. Detach its queue callback while GSP service is still alive.
 * No render submission, pica_exit, C2D draw or VBlank wait. */
void native_video_cancel_suspended(void){
    if(!c3d)return;
    pica_open_frame=NULL;pica_guard_checkpoint=NULL;
    core_note("APT HOME cancel: C3D_Fini begin\n");core_log_flush();
    C3D_Fini();
    c3d=active=opened=false;
    core_note("APT HOME cancel: C3D_Fini returned\n");core_log_flush();
}
/* Called after aptMainLoop returns: GSP rights and Citro3D state restored. */
void native_video_resume(void){
    if(!active)return;
    pica_state_lost();
    first=false; // force display on next emulated frame, even if unchanged.
}
static void drain(void){
    end_frame();
    if(C3D_FrameBegin(0))C3D_FrameEnd(0);
    C3D_FrameSync();
}
void native_video_stop(void){
    if(c3d)drain();
    pica_open_frame=NULL;pica_guard_checkpoint=NULL;
    if(c3d&&c2d)C2D_Prepare();
    if(c3d)pica_exit();
    if(movie_stage)linearFree(movie_stage);
    movie_stage=NULL;
    if(movie.data)C3D_TexDelete(&movie);
    memset(&movie,0,sizeof movie);
    if(top)C3D_RenderTargetDelete(top);
    top=NULL;
    if(c2d)C2D_Fini();
    if(c3d)C3D_Fini();
    c3d=c2d=active=opened=movie_valid=false;
    gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
}
bool native_video_start(void){
    movie_pending=movie_logged=movie_lit=movie_checked=false;first=first_gpu=probe_lit=false;gpu_count=cpu_count=blank_count=probe_count=shown_gpu=0;
    gfxSetScreenFormat(GFX_TOP,GSP_BGR8_OES);
    if(!C3D_Init(0x80000))goto fail;
    c3d=true;
    if(!C2D_Init(64))goto fail;
    c2d=true;C2D_Prepare();
    top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    if(!top)goto fail;
    if(!pica_init(pica_shbin,pica_shbin_size)||!pica_game_begin(true))goto fail;
    if(!C3D_TexInit(&movie,1024,512,GPU_RGB565))goto fail;
    movie_stage=linearAlloc(1024*512*2);if(!movie_stage)goto fail;
    memset(movie_stage,0,1024*512*2);
    C3D_TexSetFilter(&movie,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&movie,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    pica_async=pica_double_buffer=false;pica_open_frame=open_frame;pica_guard_checkpoint=guard_checkpoint;
    active=true;
    // Known visible test (green) before any core commands.
    C3D_FrameBegin(0);C2D_TargetClear(top,C2D_Color32(0,255,0,255));C2D_SceneBegin(top);
    C2D_DrawRectSolid(0,0,0.5f,400,240,C2D_Color32(0,255,0,255));C2D_Flush();
    uint8_t *testfb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
    C3D_FrameEnd(0);
    core_note("PICA selftest output_green=%d linear_free=%lu\n",probe_output(testfb,true),(unsigned long)linearSpaceFree());
    return true;
fail:
    native_video_stop();return false;
}
void native_video_movie(const void *data,unsigned w,unsigned h,size_t pitch,enum retro_pixel_format fmt){
    if(!active||!pica_rgb24_active()){movie_valid=movie_pending=false;return;}
    if(!data||!w||!h||w>1024||h>512||fmt!=RETRO_PIXEL_FORMAT_RGB565||pitch<w*2)return;
    // Wait for any previous transfer before recycling its CPU source.
    open_frame();
    unsigned rows=(h+7)&~7u;
    for(unsigned y=0;y<rows;y++){
        u16 *out=movie_stage+y*1024;
        if(y<h)memcpy(out,(const u8*)data+y*pitch,w*2);
        memset(out+(y<h?w:0),0,(1024-(y<h?w:0))*2);
    }
    GSPGPU_FlushDataCache(movie_stage,1024*rows*2);
    mw=w;mh=h;movie_pending=true;
    if(!movie_logged||!movie_lit){
        unsigned lit=0;for(unsigned y=0;y<h;y+=8)for(unsigned x=0;x<w;x+=8)lit+=movie_stage[y*1024+x]!=0;
        if(!movie_logged||lit){
            core_note("FMV RGB24 callback %ux%u pitch=%u format=%d source_lit=%u\n",w,h,(unsigned)pitch,fmt,lit);
            core_log_flush();movie_logged=true;movie_lit=lit!=0;
        }
    }
}
static void draw(C3D_Tex *tex,float l,float t,float r,float b,float w,float h){
    if(!w||!h)return;
    Tex3DS_SubTexture sub={(u16)w,(u16)h,l,t,r,b};
    C2D_Image image={tex,&sub};
    // PS1's bit 15 is a mask, NOT transparency in scanout.
    C2D_Flush();C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C2D_DrawImageAt(image,40,0,0.5f,NULL,320.0f/w,240.0f/h);
    C2D_Flush();
}
bool native_video_present(void){
    if(!active)return false;
    bool changed=pica_display_changed();
    if(!changed&&first&&!movie_pending){end_frame();return false;}
    open_frame();pica_prepare_present();
    C3D_Tex *tex=NULL;float l=0,t=0,r=0,b=0,w=0,h=0;
    int pic=pica_picture(&tex,&l,&t,&r,&b,&w,&h);
    C2D_Prepare();C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,
        GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);
    if(movie_pending&&pic==PICA_PIC_CPU){
        unsigned rows=(mh+7)&~7u;
        // PSX3D's own RGB565 linear-to-tiled transfer convention.
        // Explicit split keeps the transfer ordered before our draw.
        C3D_FrameSplit(0);
        GX_DisplayTransfer((u32*)movie_stage,GX_BUFFER_DIM(1024,rows),
            (u32*)movie.data,GX_BUFFER_DIM(1024,rows),
            GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(1)|GX_TRANSFER_RAW_COPY(0)|
            GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565)|
            GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
        movie_pending=false;movie_valid=true;
    }
    C2D_TargetClear(top,C2D_Color32(0,0,0,255));C2D_SceneBegin(top);
    if(pic==PICA_PIC_GPU&&tex){
        draw(tex,l,t,r,b,w,h);gpu_count++;
        if(!first_gpu){first_gpu=true;core_note("PICA first GPU picture submitted %ux%u\n",(unsigned)w,(unsigned)h);}
    }else if(pic==PICA_PIC_CPU&&movie_valid){
        draw(&movie,0,1,(float)mw/1024,1-(float)mh/512,mw,mh);cpu_count++;
    }else blank_count++;
    bool check=pic==PICA_PIC_GPU && !probe_lit && probe_count<5 && (++shown_gpu==1||shown_gpu%60==0);
    bool movie_check=pic==PICA_PIC_CPU&&movie_valid&&movie_lit&&!movie_checked;
    uint8_t *written=(check||movie_check)?gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL):NULL;
    pica_state_lost();C3D_FrameEnd(0);pica_frame_ended();opened=false;first=true;
    if(check){int lit=probe_output(written,false);probe_count++;probe_lit=lit>0;
        core_note("PICA imagecheck output_lit=%d size=%ux%u attempt=%u\n",lit,(unsigned)w,(unsigned)h,probe_count);
    }
    if(movie_check){movie_checked=true;core_note("FMV imagecheck output_lit=%d\n",probe_output(written,false));core_log_flush();}
    return pic==PICA_PIC_GPU||(pic==PICA_PIC_CPU&&movie_valid);
}
void native_video_report(void){
    char buf[1024]={0};pica_stats(buf,sizeof buf);
    core_note("pica_frames gpu=%u movie=%u blank=%u early_submits=%u %s\n",gpu_count,cpu_count,blank_count,pica_guard_take(),buf);
    gpu_count=cpu_count=blank_count=0;
}
