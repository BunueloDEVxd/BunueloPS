/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "core.h"
#include "video.h"
#include "../third_party/pcsx_rearmed/plugins/gpu_unai/bunuelo_pica_rect.h"
extern void bunuelo_gpu_pica_rect_set(BunueloPicaRects hook);
#include "../third_party/pcsx_rearmed/plugins/gpu_unai/bunuelo_pica_sprite.h"
extern void bunuelo_gpu_pica_sprite_set(BunueloPicaSprite hook);
static unsigned mock_calls;
static bool mock_reject;
static bool mock_pica(uint16_t *vram,const BunueloPicaRect *r,unsigned n){
    mock_calls++;
    if(mock_reject)return false;
    for(unsigned i=0;i<n;i++)for(unsigned y=0;y<r[i].h;y++)for(unsigned x=0;x<r[i].w;x++)
        vram[(r[i].y+y)*1024+r[i].x+x]=r[i].color;
    return true;
}
static bool mock_sprite(uint16_t *dst,const uint8_t *src,const uint16_t *clut,unsigned w,unsigned h,unsigned depth,unsigned odd){
    mock_calls++;
    if(mock_reject)return false;
    uint16_t decoded[BUNUELO_SPRITE_SIDE*BUNUELO_SPRITE_SIDE];
    bunuelo_sprite_decode(decoded,src,clut,w,h,depth,odd);
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
        if(decoded[y*w+x])dst[y*1024+x]=decoded[y*w+x];
    return true;
}
#include <assert.h>
#include <stdlib.h>
#include <string.h>
extern void bunuelo_gpu_raw4_test(bool enable);
extern unsigned bunuelo_gpu_raw4_calls(void);
extern void bunuelo_gpu_flat_fill_test(bool enable);
extern unsigned bunuelo_gpu_flat_fill_calls(void);
static unsigned calls,red,green,observed_width;
static size_t audio_frames;
static unsigned test_quality;
static uint32_t frame_hash, baseline_hash, sequence_hash, baseline_sequence;
static unsigned baseline_calls;
static bool adaptive_test;
static size_t audio_probe(const int16_t *p,size_t n){if(p)audio_frames+=n;return n;}
static uint16_t fb[SCREEN_W*SCREEN_H], baseline_pixels[SCREEN_W*SCREEN_H];
static void video(const void *data,unsigned w,unsigned h,size_t pitch){
    if(!data)return;
    if(blit_psx(fb,data,w,h,pitch,pixel_format)){
        calls++;if(w>observed_width)observed_width=w;
        unsigned count=0,gcount=0;
        frame_hash=2166136261u;
        for(unsigned i=0;i<SCREEN_W*SCREEN_H;i++){
            frame_hash=(frame_hash^fb[i])*16777619u;
            if((fb[i]&0xf800)>=0xd800 && !(fb[i]&0x07ff))count++;
            if((fb[i]&0x07e0)>=0x0600 && !(fb[i]&0xf81f))gcount++;
        }
        sequence_hash=(sequence_hash^frame_hash)*16777619u;
        if(gcount>green)green=gcount;
        if(count>red)red=count;
    }
}
static void poll(void){}
static int16_t input(unsigned p,unsigned d,unsigned i,unsigned id){(void)p;(void)d;(void)i;(void)id;return 0;}
int main(int argc,char **argv){
    assert(argc>=2);
    // Validate all three accepted formats and rotated black borders.
    uint32_t c32=0x00ff0000; uint16_t c16=0xf800,c15=0x7c00;
    assert(blit_psx(fb,&c32,1,1,4,RETRO_PIXEL_FORMAT_XRGB8888));
    assert(fb[40*240+239]==0xf800 && fb[0]==0);
    assert(blit_psx(fb,&c16,1,1,2,RETRO_PIXEL_FORMAT_RGB565));
    assert(fb[40*240+239]==0xf800);
    assert(blit_psx(fb,&c15,1,1,2,RETRO_PIXEL_FORMAT_0RGB1555));
    assert(fb[40*240+239]==0xf800);
    assert(!blit_psx(fb,&c16,1,1,1,RETRO_PIXEL_FORMAT_RGB565));
    core_log=stderr;
    if(getenv("BUNUELO_BIOS_DIR"))system_dir=getenv("BUNUELO_BIOS_DIR");
    audio_sink=audio_probe;
    gpu_thread_requested=getenv("BUNUELO_DUAL")!=NULL;
    if(getenv("BUNUELO_CLOCK"))psx_clock=getenv("BUNUELO_CLOCK");
    if(getenv("BUNUELO_SKIP"))frame_skip=(unsigned)atoi(getenv("BUNUELO_SKIP"));
    if(getenv("BUNUELO_LEGACY_GPU"))legacy_gpu=true;
    if(getenv("BUNUELO_SKIPLINE"))gpu_skipline=true;
    if(getenv("BUNUELO_FAST_EFFECTS"))fast_effects=true;
    if(getenv("BUNUELO_FAST_LIGHTING"))fast_lighting=true;
    if(getenv("BUNUELO_DOWNSCALE"))downscale_hires=true;
    if(getenv("BUNUELO_HLE"))bios_mode="HLE";
    printf("Profile: BIOS=%s GPU=%s skip=%u clock=%s skipline=%d\n",bios_mode,legacy_gpu?"legacy":"current",frame_skip,psx_clock,gpu_skipline);
    adaptive_test=getenv("BUNUELO_ADAPTIVE")!=NULL;
    unsigned repeat=getenv("BUNUELO_REPEAT")?(unsigned)atoi(getenv("BUNUELO_REPEAT")):1;
    if(!repeat||repeat>20)return 1;
    for(unsigned session=0;session<repeat;session++){
        test_quality=0;frame_hash=0;sequence_hash=2166136261u;
        calls=red=green=observed_width=0;audio_frames=0;
        const char *path=argv[1+session%(unsigned)(argc-1)];
        printf("Session %u: %s\n",session+1,path);
        connect_core(video,poll,input);
        retro_init();
        struct retro_game_info info={.path=path};
        if(!retro_load_game(&info)){fprintf(stderr,"Load failed\n");retro_deinit();return 1;}
        assert(bunuelo_gpu_async_active()==gpu_thread_requested);
        retro_set_controller_port_device(0,RETRO_DEVICE_JOYPAD);
        bool pica_test=getenv("BUNUELO_PICA_TEST")!=NULL;
        bool sprite_test=getenv("BUNUELO_PICA_SPRITE_TEST")!=NULL;
        mock_calls=0;mock_reject=session==2;
        if(sprite_test)bunuelo_gpu_pica_sprite_set(session?mock_sprite:NULL);
        if(pica_test)bunuelo_gpu_pica_rect_set(session?mock_pica:NULL);
        bool palette_test=getenv("BUNUELO_PALETTE_TEST")!=NULL;
        bool cache_test=getenv("BUNUELO_CACHE_TEST")!=NULL;
        bool div_test=getenv("BUNUELO_DIV_TEST")!=NULL;
        bool raw4_test=getenv("BUNUELO_RAW4_TEST")!=NULL;
        if(raw4_test)bunuelo_gpu_raw4_test(session!=0);
        bool flat_test=getenv("BUNUELO_FLAT_TEST")!=NULL;
        if(flat_test)bunuelo_gpu_flat_fill_test(session!=0);
        if(div_test)bunuelo_gpu_fast_div_set(session!=0);
        unsigned cache_slots=getenv("BUNUELO_CACHE_SLOTS")?(unsigned)atoi(getenv("BUNUELO_CACHE_SLOTS")):32;
        if(cache_test)bunuelo_gpu_cache_set(session?cache_slots:0);
        if(palette_test)bunuelo_gpu_palette_enable(session!=0);
        for(unsigned i=0;i<90;i++){
            if(frame_skip==3){
                bool low=(i%30)<10;
                core_audio_status(true,low?20:85,low);
            }
            if(adaptive_test && (i==0||i==25||i==40||i==75)){
                test_quality=i==25?1:i==40?2:0;
                bunuelo_gpu_set_quality(test_quality);
            }
            retro_run();
        }
        uint64_t worker[2];bunuelo_gpu_worker_take(worker);
        if(gpu_thread_requested){assert(worker[0]>0);printf("Async GPU worker batches: %llu\n",(unsigned long long)worker[0]);}
        printf("Video frames: %u; red pixels: %u; green pixels: %u; memory card: %zu bytes\n",calls,red,green,retro_get_memory_size(RETRO_MEMORY_SAVE_RAM));
        printf("Observed maximum source width: %u\n",observed_width);
        if(getenv("BUNUELO_EXPECT_WIDTH"))assert(observed_width==(unsigned)atoi(getenv("BUNUELO_EXPECT_WIDTH")));
        printf("Audio samples delivered: %zu\n",audio_frames);
        bool ok=calls>0&&red>500&&(!getenv("BUNUELO_MOTION")||green>500)&&audio_frames>0;
        uint32_t raster[8];bunuelo_gpu_stats_take(raster);
        printf("Raster: flat=%u gouraud=%u flattened=%u palette=%u rejected=%u hash=%08x\n",raster[0],raster[1],raster[4],raster[5],raster[6],frame_hash);
        if(adaptive_test){printf("Adaptive runtime switches 0/1/2/0; full output\n");bunuelo_gpu_set_quality(0);}
        if(getenv("BUNUELO_STRESS")){assert(raster[0]&&raster[1]);if(adaptive_test)assert(raster[4]);if(palette_test&&session)assert(raster[6]);}
        if(palette_test){if(!session){assert(!raster[5]);baseline_hash=frame_hash;baseline_sequence=sequence_hash;baseline_calls=calls;memcpy(baseline_pixels,fb,sizeof fb);}else{assert(raster[5]>0);assert(frame_hash==baseline_hash);assert(sequence_hash==baseline_sequence&&calls==baseline_calls);assert(!memcmp(baseline_pixels,fb,sizeof fb));puts("Palette path pixel-exact vs baseline");}bunuelo_gpu_palette_enable(true);}
        uint32_t cs[8];bunuelo_gpu_cache_take(cs);
        printf("Cache: sprite hit=%u miss=%u invalid=%u bypass=%u palette hit=%u miss=%u invalid=%u reject=%u sequence=%08x\n",cs[0],cs[1],cs[2],cs[3],cs[4],cs[5],cs[6],cs[7],sequence_hash);
        if(raw4_test){
            unsigned eligible=bunuelo_gpu_raw4_calls();
            if(!session){assert(!eligible);baseline_sequence=sequence_hash;baseline_calls=calls;memcpy(baseline_pixels,fb,sizeof fb);}
            else {assert(eligible>0);assert(sequence_hash==baseline_sequence&&calls==baseline_calls);assert(!memcmp(baseline_pixels,fb,sizeof fb));printf("Raw4 exact: %u optimized spans, identical frames and final pixels\n",eligible);}
            bunuelo_gpu_raw4_test(true);
        }
        if(flat_test){
            unsigned eligible=bunuelo_gpu_flat_fill_calls();
            if(!session){assert(!eligible);baseline_sequence=sequence_hash;baseline_calls=calls;memcpy(baseline_pixels,fb,sizeof fb);}
            else {assert(eligible>0);assert(sequence_hash==baseline_sequence&&calls==baseline_calls);assert(!memcmp(baseline_pixels,fb,sizeof fb));printf("Flat fill exact: %u optimized spans, identical frames and final pixels\n",eligible);}
            bunuelo_gpu_flat_fill_test(true);
        }
        if(div_test){
            if(!session){baseline_sequence=sequence_hash;baseline_calls=calls;memcpy(baseline_pixels,fb,sizeof fb);}
            else {assert(sequence_hash==baseline_sequence&&calls==baseline_calls);assert(!memcmp(baseline_pixels,fb,sizeof fb));puts("Exact division: sequence and final framebuffer identical");}
            bunuelo_gpu_fast_div_set(true);
        }
        if(cache_test){
            if(!session){
                assert(!(cs[0]|cs[1]|cs[4]|cs[5]));
                baseline_sequence=sequence_hash;baseline_calls=calls;
                memcpy(baseline_pixels,fb,sizeof fb);
            }else{
                // Palette hash includes the host VRAM pointer (ASLR). Depending
                // on its address, collisions may legitimately eliminate all
                // hits. The deterministic palette_capacity_test checks hits;
                // this integration test checks cache attempts and exact output.
                if(cache_slots==1){assert(!(cs[0]|cs[1]|cs[2]|cs[3]));assert(cs[5]);}
                else assert(cs[0]&&cs[1]&&cs[2]&&cs[3]&&cs[5]);
                if(!cs[4])puts("Palette cache: zero hits possible with host address collisions; checking exact output");
                assert(sequence_hash==baseline_sequence&&calls==baseline_calls);
                assert(!memcmp(baseline_pixels,fb,sizeof fb));
                puts(cache_slots==1?"Palette-only cache exact: all frame hashes and final pixels; sprite cache unused":"Render cache exact: all frame hashes and final pixels, source changes and overlap fallback");
            }
            bunuelo_gpu_cache_set(1);
        }
        if(pica_test||sprite_test){
            if(!session){
                baseline_sequence=sequence_hash;baseline_calls=calls;memcpy(baseline_pixels,fb,sizeof fb);
            }else{
                assert(mock_calls>0);
                assert(sequence_hash==baseline_sequence&&calls==baseline_calls&&!memcmp(baseline_pixels,fb,sizeof fb));
                printf("PICA %s hook %s: %u batches, identical frame sequence and pixels\n",sprite_test?"sprite":"rect",mock_reject?"fallback":"accepted",mock_calls);
            }
            bunuelo_gpu_pica_rect_set(NULL);
            bunuelo_gpu_pica_sprite_set(NULL);
        }
        retro_unload_game();retro_deinit();
        assert(!bunuelo_gpu_async_active());
        if(!ok)return 2;
    }
    return 0;
}
