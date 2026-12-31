/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <inttypes.h>
#include "core.h"
#include "../third_party/pcsx_rearmed/frontend/bunuelo_primitive_prof.h"
#include "standard_profile.h"
#include "video.h"
#include "frame_pacing.h"
#include "adaptive_quality.h"
#include "pica_video.h"
#include "pica_raster.h"
extern void bunuelo_gpu_pica_rect_set(BunueloPicaRects hook);
extern void bunuelo_gpu_pica_sprite_set(BunueloPicaSprite hook);
#include "audio.h"

#define ROOT "sdmc:/3ds/BunueloPS"
#define OLD_ROOT "sdmc:/3ds/OldPSX"
#define GAMES ROOT "/games"
#define BIOS ROOT "/bios"
#define SAVES ROOT "/saves"
#define MAX_GAMES 256
#define PATH_CAP 1024
#define EXIT_KEYS (KEY_L|KEY_R|KEY_START)
int __ctr_svchax=0;  // no elevated permissions, no kernel hacks
u32 __stacksize__=1024*1024;
typedef struct { char *name; bool old; } Game;
static Game games[MAX_GAMES];
static bool old_bios, bios_candidate;
// Production defaults are fixed in the selector. The low-level
// experimental paths remain in the core for future regression tests.
static const unsigned pica_choice=0;
static bool pica_active;
static BlitPageCache top_pages;
static bool top_full_flush;
static uint32_t full_flushes,partial_flushes;
static bool top_invalidated;
static aptHookCookie top_apt_cookie;
static void top_apt_hook(APT_HookType hook,void *param){
    (void)hook;(void)param;
    __atomic_store_n(&top_invalidated,true,__ATOMIC_RELEASE);
}
static const bool audio_requested=true;
static AudioMode audio_mode=AUDIO_VARIABLE;
static const char *audio_names[]={"TONO","FIJO","VARIABLE"};
static const char *skip_names[]={"0","1","2","GPU","PRES"};
static AdaptiveQuality quality;
static unsigned video_calls, video_images, video_rejected, video_source,video_dupe,pica_images;
static unsigned image_w, image_h, nonblack;
static u64 blit_ticks,run_ticks,present_ticks;
static bool sample_picture;
static size_t image_pitch;
static unsigned game_count;
static u32 keys;
static touchPosition touch;
static unsigned frames;
static bool presented, presentation_pressure;
static unsigned present_streak,present_omitted;
static int cmp(const void *a,const void *b) {
    const Game *ga=a,*gb=b;
    int c=strcasecmp(ga->name,gb->name);
    return c?c:(int)ga->old-(int)gb->old;
}
static bool is_game(const char *s) {
    const char *ext=strrchr(s,'.');
    return ext && (!strcasecmp(ext,".cue")||!strcasecmp(ext,".iso")||
        !strcasecmp(ext,".pbp")||!strcasecmp(ext,".exe")||!strcasecmp(ext,".chd"));
}
static void clean_name(char *dest,size_t cap,const char *src) {
    size_t i=0;
    for (;src[i] && i+1<cap;i++) {
        unsigned char c=src[i];
        dest[i]=(c<32||c==127)?'?':c;
    }
    dest[i]=0;
}
static void scan(const char *folder,bool old) {
    DIR *d=opendir(folder);
    if (!d) return;
    struct dirent *e;
    while(game_count<MAX_GAMES && (e=readdir(d))) {
        if(!is_game(e->d_name))continue;
        char p[PATH_CAP]; struct stat st;
        int n=snprintf(p,sizeof p,"%s/%s",folder,e->d_name);
        if(n<0||n>=(int)sizeof p||stat(p,&st)||!S_ISREG(st.st_mode))continue;
        // Prefer the new folder when the same filename occurs twice.
        bool duplicate=false;
        for(unsigned i=0;i<game_count;i++)if(!strcasecmp(games[i].name,e->d_name)){duplicate=true;break;}
        if(duplicate)continue;
        char *name=strdup(e->d_name);
        if(name)games[game_count++]=(Game){name,old};
    }
    closedir(d);
}
// Mirror the core's initial header/size check (not a proof of authenticity).
static bool find_bios(const char *folder) {
    DIR *d=opendir(folder); if(!d)return false;
    struct dirent *e; bool found=false;
    while((e=readdir(d))) {
        if(e->d_name[0]=='.')continue;
        char path[PATH_CAP]; struct stat st;
        int n=snprintf(path,sizeof path,"%s/%s",folder,e->d_name);
        if(n<0||n>=(int)sizeof path||stat(path,&st)||!S_ISREG(st.st_mode)||
           (st.st_size!=512*1024 && st.st_size!=4*1024*1024))continue;
        FILE *f=fopen(path,"rb"); if(!f)continue;
        unsigned char hdr[0x12c+13];
        bool ok=fread(hdr,1,sizeof hdr,f)==sizeof hdr &&
            (!memcmp(hdr+1,"\x00\x08\x3c\x3f",4)||!memcmp(hdr+0x12c,"PS compatible",13));
        fclose(f); if(ok){found=true;break;}
    }
    closedir(d);return found;
}
static void draw_menu(unsigned idx) {
    consoleClear();
    printf("BunueloPS 0.10.8 | Old 3DS\n");
#ifdef BUNUELO_JIT
    printf("CPU automatica: JIT / INT\n");
#else
    printf("CPU: interprete de respaldo\n");
#endif
    printf("BIOS: %s\n",bios_candidate?(old_bios?"detectada (OldPSX)":"detectada"):"NO detectada - HLE");
    printf("Y: Audio %s (cambiar modo)\n",audio_names[audio_mode]);
    printf("\nJUEGOS\n\n");
    if(!game_count)printf("No se encontraron juegos.\n/3ds/BunueloPS/games/\n\nSTART para cerrar.\n");
    else {
        const unsigned visible=14;
        unsigned first=idx>=visible?idx-visible+1:0;
        for(unsigned i=first;i<game_count&&i<first+visible;i++) {
            char name[37];clean_name(name,sizeof name,games[i].name);
            printf("%c%s %s\n",i==idx?'>':' ',games[i].old?"*":" ",name);
        }
        printf("\n%u/%u  ARR/ABA: seleccionar\n",idx+1,game_count);
        printf("A: jugar   START: cerrar\n");
    }
}
static void video(const void *data,unsigned w,unsigned h,size_t pitch) {
    video_calls++;
    if(!data){video_dupe++;return;}
    video_source++;
    // A skipped presentation never suppresses a PS1 raster operation.
    // Never drop the first image, a resolution change, or two consecutive
    // real images. A NULL duplicate does not count as a dropped image.
    if(presentation_skip(frame_skip==4&&presentation_pressure,
       image_w==w&&image_h==h&&image_pitch==pitch,video_images!=0,&present_streak)){
        present_omitted++;return;
    }
    u64 start=svcGetSystemTick();
    image_w=w;image_h=h;image_pitch=pitch;
    if(pica_active){
        if(pica_video_draw(data,w,h,pitch,pixel_format)){
            pica_images++;video_images++;presented=true;
            blit_ticks+=svcGetSystemTick()-start;return;
        }
        core_note("PICA draw fallback size=%ux%u fmt=%d\n",w,h,pixel_format);
        pica_video_stop();pica_active=false;blit_page_reset(&top_pages);
    }
    uint16_t fw,fh;
    uint16_t *fb=(uint16_t*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&fw,&fh);
    if(__atomic_exchange_n(&top_invalidated,false,__ATOMIC_ACQ_REL))blit_page_reset(&top_pages);
    bool changed_borders=true;
    if(fw==SCREEN_H&&fh==SCREEN_W&&blit_psx_cached(&top_pages,fb,data,w,h,pitch,pixel_format,&changed_borders)) {
        top_full_flush|=changed_borders;
        image_w=w;image_h=h;video_images++;presented=true;
        // Sample only at report time, not on every drawn frame.
        if(sample_picture){
            nonblack=0;
            for(unsigned x=40;x<360;x+=8)
               for(unsigned y=0;y<240;y+=8)
                  if(fb[x*240+y])nonblack++;
        }
    } else video_rejected++;
    blit_ticks+=svcGetSystemTick()-start;
}
static void poll(void) { /* HID sampled before retro_run */ }
static int16_t input(unsigned port,unsigned dev,unsigned index,unsigned id) {
    if(port || dev!=RETRO_DEVICE_JOYPAD || index)return 0;
    switch(id) {
    case RETRO_DEVICE_ID_JOYPAD_UP:return !!(keys&(KEY_DUP|KEY_CPAD_UP));
    case RETRO_DEVICE_ID_JOYPAD_DOWN:return !!(keys&(KEY_DDOWN|KEY_CPAD_DOWN));
    case RETRO_DEVICE_ID_JOYPAD_LEFT:return !!(keys&(KEY_DLEFT|KEY_CPAD_LEFT));
    case RETRO_DEVICE_ID_JOYPAD_RIGHT:return !!(keys&(KEY_DRIGHT|KEY_CPAD_RIGHT));
    case RETRO_DEVICE_ID_JOYPAD_A:return !!(keys&KEY_A);
    case RETRO_DEVICE_ID_JOYPAD_B:return !!(keys&KEY_B);
    case RETRO_DEVICE_ID_JOYPAD_X:return !!(keys&KEY_X);
    case RETRO_DEVICE_ID_JOYPAD_Y:return !!(keys&KEY_Y);
    case RETRO_DEVICE_ID_JOYPAD_L:return !!(keys&KEY_L);
    case RETRO_DEVICE_ID_JOYPAD_R:return !!(keys&KEY_R);
    case RETRO_DEVICE_ID_JOYPAD_L2:return !!(keys&KEY_TOUCH)&&touch.py>=128&&touch.px<112;
    case RETRO_DEVICE_ID_JOYPAD_R2:return !!(keys&KEY_TOUCH)&&touch.py>=128&&touch.px>=208;
    case RETRO_DEVICE_ID_JOYPAD_START:return !!(keys&KEY_START);
    case RETRO_DEVICE_ID_JOYPAD_SELECT:return !!(keys&KEY_SELECT);
    default:return 0;
    }
}
static void load_card(const char *path) {
    void *mem=retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t size=retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if(!mem||!size)return;
    FILE *f=fopen(path,"rb");
    if(!f){
        char bak[PATH_CAP+8]; snprintf(bak,sizeof bak,"%s.bak",path);
        f=fopen(bak,"rb");
    }
    if(!f)return;
    if(!fseek(f,0,SEEK_END)&&ftell(f)==(long)size&&!fseek(f,0,SEEK_SET)){
        void *buf=malloc(size);
        if(buf){if(fread(buf,1,size,f)==size)memcpy(mem,buf,size);free(buf);}
    }
    fclose(f);
}
static bool save_card(const char *path) {
    void *mem=retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t size=retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if(!mem||!size)return false;
    char tmp[PATH_CAP+8],bak[PATH_CAP+8];
    snprintf(tmp,sizeof tmp,"%s.tmp",path); snprintf(bak,sizeof bak,"%s.bak",path);
    FILE *f=fopen(tmp,"wb");if(!f)return false;
    bool ok=fwrite(mem,1,size,f)==size;
    if(fflush(f))ok=false;
    if(fclose(f))ok=false;
    if(!ok){remove(tmp);return false;}
    struct stat st;
    bool had=stat(path,&st)==0;
    if(had){remove(bak);if(rename(path,bak)){remove(tmp);return false;}}
    if(rename(tmp,path)){if(had)rename(bak,path);return false;}
    return true;
}
static void message_wait(const char *s) {
    consoleClear();printf("%s\n\nSTART: volver al selector.\n",s);
    gfxFlushBuffers();
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        gspWaitForVBlank();
    }
}
static void clear_top(void) {
    blit_page_reset(&top_pages);
    // Clear both pages so the previous game cannot flash on the next load.
    for(unsigned page=0;page<2;page++){
        uint16_t w,h;
        uint8_t *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
        if(fb){size_t n=(size_t)w*h*2;memset(fb,0,n);GSPGPU_FlushDataCache(fb,n);}
        gfxScreenSwapBuffers(GFX_TOP,false);gspWaitForVBlank();
    }
}
static void play(const Game *game) {
    drc_requested=false;
    blit_page_reset(&top_pages);full_flushes=partial_flushes=0;
    quality=(AdaptiveQuality){0};
    frames=video_calls=video_images=video_rejected=video_source=video_dupe=pica_images=image_w=image_h=nonblack=0;
    image_pitch=0;keys=0;presented=false;presentation_pressure=false;present_streak=present_omitted=0;
    blit_ticks=run_ticks=present_ticks=0;sample_picture=true;
    audio_sink=NULL;
    const char *name=game->name;
    const char *folder=game->old?OLD_ROOT "/games":GAMES;
    const char *card_folder=game->old?OLD_ROOT "/saves":SAVES;
    char path[PATH_CAP],card[PATH_CAP],display[38];
    if(snprintf(path,sizeof path,"%s/%s",folder,name)>=(int)sizeof path ||
       snprintf(card,sizeof card,"%s/%s.srm",card_folder,name)>=(int)sizeof card){
        message_wait("Ruta demasiado larga.");return;
    }
    clean_name(display,sizeof display,name);
    consoleClear();printf("Cargando:\n%s\n\n",display);
    // Preserve the preceding run log for comparisons.
    remove(ROOT "/bunuelo-prev.log");rename(ROOT "/bunuelo.log",ROOT "/bunuelo-prev.log");
    core_log=fopen(ROOT "/bunuelo.log","w");
    static char sd_log_buffer[256*1024];
    int log_buffer_ok=core_log&&setvbuf(core_log,sd_log_buffer,_IOFBF,sizeof sd_log_buffer)==0;
    system_dir=old_bios?OLD_ROOT "/bios":BIOS;save_dir=card_folder;
    bios_mode="auto";
    bios_boot_logo=false;
    core_note("BunueloPS 0.10.8\ngame=%s\nbios_dir=%s candidate=%d profile=%s legacy_gpu=%d skip=%u audio=%d clock=%s gpu_skipline=%d fast_effects=%d fast_lighting=%d pica=%u hires_downscale=%d preset=%s\n",
        path,system_dir,bios_candidate,"Auto directo",legacy_gpu,frame_skip,audio_requested,psx_clock,gpu_skipline,fast_effects,fast_lighting,pica_choice,downscale_hires,"TURBO EXP");
    // Old3DS hardware regression: keep GPU synchronous in this release.
    gpu_thread_requested=false;
    core_note("gpu_thread_requested=%d\n",gpu_thread_requested);
    core_note("connect_core begin\n");
    gfxFlushBuffers();
    connect_core(video,poll,input);
    if(retro_api_version()!=RETRO_API_VERSION){message_wait("API incompatible.");goto done;}
    u64 load_begin=osGetTime();
    core_note("retro_init begin\n");retro_init();
    core_note("retro_init OK ms=%" PRIu64 "\n",(uint64_t)(osGetTime()-load_begin));
#ifdef BUNUELO_JIT
    {
        consoleClear();printf("Comprobando memoria JIT...\n");gfxFlushBuffers();
        int js=bunuelo_jit_prepare();
        drc_requested=js==1;
        core_note("jit_preflight=%d; using %s\n",js,drc_requested?"JIT":"interpreter");
    }
#endif
    struct retro_game_info info={.path=path};
    u64 game_load_begin=osGetTime();
    core_note("retro_load_game begin\n");
    if(!retro_load_game(&info)){
        core_note("retro_load_game FAILED\n");
        retro_deinit();message_wait("No se pudo cargar.\nRevise CUE, BIOS y bunuelo.log.");goto done;
    }
    uint32_t diag[7]; bunuelo_get_diag(diag);
    core_note("retro_load_game OK: BIOS=%s boot=%" PRIu32 " PC=%08" PRIx32 " ms=%" PRIu64 " CPU=%s\n",
              diag[4]?"HLE":"REAL",diag[5],diag[0],(uint64_t)(osGetTime()-game_load_begin),diag[6]?"JIT":"INT");
    bool threaded_gpu=bunuelo_gpu_async_active()!=0;
    core_note("gpu_thread_active=%d\n",threaded_gpu);
    retro_set_controller_port_device(0,RETRO_DEVICE_JOYPAD);
    bunuelo_gpu_cache_set(1);
    bunuelo_gpu_fast_div_set(true);
    core_note("gpu_exact_div=1\n");
    core_note("render_cache mode=PAL sprite_entries=0 palette_entries=128\n");
    core_note("fixed_profile=turbo_exp clock=35 adaptive_skip=1 pressure_on_pct=110 pressure_off_pct=90 variable_rate_floor=25%%\n");
    core_note("blit_implementation=paired32_little_endian_cached_borders\n");
    load_card(card);
    consoleClear();
    struct retro_system_av_info av; retro_get_system_av_info(&av);
    bool audio_ok=audio_requested&&audio_start(av.timing.sample_rate,audio_mode);
    if(audio_ok)audio_sink=audio_push;
    pica_active=pica_choice!=0&&pica_video_start(pica_choice==2);
    if(pica_choice&&!pica_active)gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
    core_note("PICA requested=%u active=%d\n",pica_choice,pica_active);
    // Compatibility isolation: don't initialize C3D/C2D or install raster
    // callbacks. The experimental code remains available for host testing.
    core_note("PICA raster requested=0 ready=0 reason=compatibility_isolation\n");
    core_note("audio requested=%d active=%d rate=%.0f mode=%s\n",audio_requested,audio_ok,av.timing.sample_rate,audio_names[audio_mode]);
    printf("Juego: %s\nBIOS:%s CPU:%s GPU:%s\nAudio:%s Salto:%s\nL+R+START: guardar/menu\n\n",display,diag[4]?"HLE":"REAL",diag[6]?"JIT":"INT",threaded_gpu?"DUAL":legacy_gpu?"ant.":"CPU",audio_ok?"SI":(audio_requested?"ERROR":"NO"),skip_names[frame_skip]);
    printf("B cruz / A circulo\nY cuadrado / X triangulo\nL/R gatillos PS1\n");
    // Two large 112x112 touch targets (visible 104x104 outlines).
    for(unsigned row=17;row<=29;row++){
        const char *l=row==17||row==29?"+-----------+":row==23?"|    L2     |":"|           |";
        const char *r=row==17||row==29?"+-----------+":row==23?"|    R2     |":"|           |";
        printf("\x1b[%u;1H%s\x1b[%u;27H%s",row,l,row,r);
    }
    double fps=av.timing.fps; if(fps<10 || fps>120)fps=60;
    u64 begin=osGetTime(),last_report=begin,last_ui=begin;
    unsigned report_frames=0,report_swaps=0,ui_frames=0,ui_swaps=0,swaps=0;
    unsigned ui_source=0,report_source=0;
    const u64 period=(u64)((double)SYSCLOCK_ARM11/fps+0.5);
    u64 deadline=svcGetSystemTick(),work_ema=period;
    u64 interval_run=0,interval_blit=0,interval_present=0,interval_audio=0,interval_work=0,interval_sleep=0;
    unsigned pressure_frames=0;
    bool load_pressure=false;
    uint64_t worker[2];bunuelo_gpu_worker_take(worker);
    uint64_t prof[6];bunuelo_profile_take(prof);
    BunueloPrimitiveProfile primitives[BPR_TOTAL];bunuelo_gpu_primitive_take(primitives);
    uint32_t raster_reset[8];bunuelo_gpu_stats_take(raster_reset);
    (void)bunuelo_gpu_skip_take();
    uint32_t blit_stats[2];blit_psx_stats_take(blit_stats);
    core_note("AV fps=%.2f base=%ux%u\n",fps,av.geometry.base_width,av.geometry.base_height);
    core_note("retro_run first BEGIN\n");
    gfxFlushBuffers();
    core_note("log_policy=deferred_256k_exit_flush buffer_ok=%d interval_ms=5000\n",log_buffer_ok);
    core_log_defer(true);
    u64 previous_report_ticks=0;
    while(aptMainLoop()&&!core_shutdown){
        hidScanInput();keys=hidKeysHeld();hidTouchRead(&touch);
        if((keys&EXIT_KEYS)==EXIT_KEYS)break;
        presented=false;top_full_flush=false;presentation_pressure=load_pressure;sample_picture=frames==0||osGetTime()-last_report>=5000;
        if(frame_skip==3){
            // The core's AUTO callback is driven by measured processing
            // pressure, not DSP queue depth (which also varies with audio mode).
            // Works with audio disabled and avoids unnecessary video loss.
            bool warmed=frames>=12;
            core_audio_status(warmed,100,warmed&&load_pressure);
        }
        if((frame_skip==3||frame_skip==4)&&frames>=12&&load_pressure)pressure_frames++;
        u64 before_blit=blit_ticks,before_present=present_ticks;
        u64 tick=svcGetSystemTick();retro_run();
        u64 after_run=svcGetSystemTick(),run=after_run-tick;
        run_ticks+=run;interval_run+=run;frames++;
        if(frames==1)core_note("retro_run first RETURN\n");
        if(presented){
            u64 p=svcGetSystemTick();
            if(!pica_active){
                uint8_t *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
                // First write to each page includes both borders; subsequent
                // writes touch only the contiguous central 320 columns.
                Result flush;
                if(top_full_flush){
                    full_flushes++;
                    flush=GSPGPU_FlushDataCache(fb,SCREEN_W*SCREEN_H*2);
                }else{
                    partial_flushes++;
                    flush=GSPGPU_FlushDataCache(fb+VIDEO_BORDER_W*SCREEN_H*2,VIDEO_ACTIVE_W*SCREEN_H*2);
                    if(R_FAILED(flush)){
                        full_flushes++;
                        flush=GSPGPU_FlushDataCache(fb,SCREEN_W*SCREEN_H*2);
                    }
                }
                if(R_FAILED(flush))blit_page_reset(&top_pages);
                gfxScreenSwapBuffers(GFX_TOP,false);
            }
            swaps++;
            present_ticks+=svcGetSystemTick()-p;
        }
        u64 audio_begin=svcGetSystemTick();
        audio_pump();
        u64 work_end=svcGetSystemTick(),work=work_end-tick;
        interval_audio+=work_end-audio_begin;
        interval_blit+=blit_ticks-before_blit;
        interval_present+=present_ticks-before_present;
        interval_work+=work;
        if(work>period*4)work=period*4;
        work_ema=(work_ema*7+work)/8;
        load_pressure=frame_skip_pressure(load_pressure,work_ema,period);
        if(frames>30){
            unsigned previous=quality.level;
            if(adaptive_update(&quality,work_ema,period)!=previous){
                bunuelo_gpu_set_quality(quality.level);
                core_note("quality level=%u frame=%u work_pct=%u\n",quality.level,frames,(unsigned)(work_ema*100/period));
            }
        }
        // Pace against a short deadline, not the total lifetime of the game.
        // Retain up to four frame periods of debt, then resynchronize.
        u64 now_tick=svcGetSystemTick();
        deadline=frame_deadline(deadline,period,now_tick);
        if(now_tick<deadline){
            svcSleepThread((s64)((deadline-now_tick)*1000000000ULL/SYSCLOCK_ARM11));
            interval_sleep+=svcGetSystemTick()-now_tick;
        }
        u64 now=osGetTime();
        if(now-last_ui>=1000){
            u64 dt=now-last_ui;
            unsigned er=(unsigned)((u64)(frames-ui_frames)*10000/dt);
            unsigned vr=(unsigned)((u64)(swaps-ui_swaps)*10000/dt);
            AudioStats as;audio_get_stats(&as);
            unsigned sr=(unsigned)((u64)(video_source-ui_source)*10000/dt);
            printf("\x1b[11;1HFPS VID:%u.%u EMU:%u.%u       \n",vr/10,vr%10,er/10,er%10);
            printf("Audio:%uHz cortes:%u    \n",as.rate,as.underruns);
            printf("FUENTE:%u.%u %s omit:%u    \n",sr/10,sr%10,pica_active?"PICA":"CPU",present_omitted);
            printf("Video:%ux%u Q%u %s    \n",image_w,image_h,quality.level,"FULL");
            ui_frames=frames;ui_swaps=swaps;ui_source=video_source;last_ui=now;
            uint8_t *bottom=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
            GSPGPU_FlushDataCache(bottom,320*240*gspGetBytesPerPixel(gfxGetScreenFormat(GFX_BOTTOM)));
        }
        if(frames==1||now-last_report>=5000){
            u64 report_start=svcGetSystemTick();
            u64 elapsed=now-begin,dt=now-last_report;
            if(!dt)dt=1;
            unsigned er=(unsigned)((u64)(frames-report_frames)*10000/dt);
            unsigned vr=(unsigned)((u64)(swaps-report_swaps)*10000/dt);
            unsigned avg=elapsed?(unsigned)((u64)frames*10000/elapsed):0;
            unsigned n=frames-report_frames;
            unsigned sr=(unsigned)((u64)(video_source-report_source)*10000/dt);
            last_report=now;report_frames=frames;report_swaps=swaps;report_source=video_source;
            bunuelo_get_diag(diag);
            core_note("ms=%" PRIu64 " frames=%u fps=%u.%u video_fps=%u.%u avg=%u.%u pc=%08" PRIx32 " cycle=%" PRIu32
                      " sr=%08" PRIx32 " cause=%08" PRIx32 " hle=%" PRIu32
                      " video=%u images=%u swaps=%u rejected=%u size=%ux%u pitch=%zu fmt=%d lit=%u\n",
                      (uint64_t)elapsed,frames,er/10,er%10,vr/10,vr%10,avg/10,avg%10,diag[0],diag[1],diag[2],diag[3],diag[4],
                      video_calls,video_images,swaps,video_rejected,image_w,image_h,image_pitch,pixel_format,nonblack);
            blit_psx_stats_take(blit_stats);
            core_note("blit_stats paired=%u other=%u\n",blit_stats[0],blit_stats[1]);
            core_note("surface_flush full=%u partial=%u\n",full_flushes,partial_flushes);
            full_flushes=partial_flushes=0;
            core_note("video_stats source_fps=%u.%u source=%u duplicates=%u omitted=%u pica=%u\n",
                sr/10,sr%10,video_source,video_dupe,present_omitted,pica_images);
            core_note("mean_ms run(includes blit)=%.2f blit=%.2f present=%.2f\n",
                (double)run_ticks*1000.0/SYSCLOCK_ARM11/frames,
                (double)blit_ticks*1000.0/SYSCLOCK_ARM11/frames,
                (double)present_ticks*1000.0/SYSCLOCK_ARM11/frames);
            double unit=1000.0/SYSCLOCK_ARM11/n;
            core_note("interval_ms core=%.2f blit=%.2f present=%.2f audio_pump=%.2f work=%.2f sleep=%.2f pressure=%u/%u present_omitted=%u skipped_primitives=%" PRIu32 "\n",
                (interval_run-interval_blit)*unit,interval_blit*unit,interval_present*unit,
                interval_audio*unit,interval_work*unit,interval_sleep*unit,pressure_frames,n,present_omitted,bunuelo_gpu_skip_take());
            bunuelo_gpu_worker_take(worker);
            core_note("gpu_worker active=%d batches=%" PRIu64 " wall_ms_per_frame=%.3f\n",
                threaded_gpu,worker[0],worker[1]*unit);
            bunuelo_profile_take(prof);
            if(prof[0]){
                double t=1000.0/SYSCLOCK_ARM11/prof[0];
                uint64_t parts=prof[2]+prof[3]+prof[4]+prof[5];
                core_note("profile_ms sampled=%" PRIu64 " execute=%.2f gpu_cmd=%.2f spu_mix=%.2f vout=%.2f jit_cache=%.2f other=%.2f\n",
                    prof[0],prof[1]*t,prof[2]*t,prof[3]*t,prof[4]*t,prof[5]*t,
                    prof[1]>parts?(prof[1]-parts)*t:0.0);
            }
            bunuelo_gpu_primitive_take(primitives);
            if(prof[0]&&!threaded_gpu){
                static const char *names[BPR_COUNT]={"flat_tex","gouraud_tex","sprite","poly_untex","tile","line","fill","state"};
                // One batched log write per interval. Each group is commands/samples/estimated ms.
                char line[640]={0};size_t pos=0;
                int written=snprintf(line,sizeof line,"gpu_primitive sampled_frames=%" PRIu64,prof[0]);
                if(written>0 && (size_t)written<sizeof line)pos=(size_t)written;
                for(unsigned k=0;k<BPR_COUNT;k++){
                    double ms=bunuelo_primitive_ms(&primitives[k],prof[0],SYSCLOCK_ARM11/1000.0);
                    written=snprintf(line+pos,sizeof line-pos," %s=%" PRIu32 "/%" PRIu32 "/%.3f",
                        names[k],primitives[k].commands,primitives[k].samples,ms);
                    if(written<0||(size_t)written>=sizeof line-pos)break;
                    pos+=(size_t)written;
                }
                core_note("%s\n",line);
                const char *modes[BPR_TEX_MODES]={"raw","flat","flat_d","gouraud","gouraud_d","quad_sprite"};
                char detail[1024]={0};
                pos=0;
                written=snprintf(detail,sizeof detail,"gpu_texture sampled_frames=%" PRIu64,prof[0]);
                if(written>0 && (size_t)written<sizeof detail)pos=(size_t)written;
                for(unsigned k=0;k<BPR_TEX_COUNT;k++){
                    const BunueloPrimitiveProfile *p=&primitives[BPR_COUNT+k];
                    if(!p->commands)continue;
                    double ms=bunuelo_primitive_ms(p,prof[0],SYSCLOCK_ARM11/1000.0);
                    written=snprintf(detail+pos,sizeof detail-pos," %ubpp_%s=%" PRIu32 "/%" PRIu32 "/%.3f",
                        4u<<(k/BPR_TEX_MODES),modes[k%BPR_TEX_MODES],p->commands,p->samples,ms);
                    if(written<0||(size_t)written>=sizeof detail-pos)break;
                    pos+=(size_t)written;
                }
                core_note("%s\n",detail);
            }
            interval_run=interval_blit=interval_present=interval_audio=interval_work=interval_sleep=0;pressure_frames=0;
            AudioStats as;audio_get_stats(&as);
            uint32_t raster[8];bunuelo_gpu_stats_take(raster);
            uint32_t cs[8];bunuelo_gpu_cache_take(cs);
            core_note("cache_stats sprite_hit=%u sprite_miss=%u sprite_invalid=%u sprite_bypass=%u palette_hit=%u palette_miss=%u palette_invalid=%u palette_reject=%u\n",cs[0],cs[1],cs[2],cs[3],cs[4],cs[5],cs[6],cs[7]);
            core_note("quality_stats level=%u lowres_images=0\n",quality.level);
            core_note("raster_stats flat_tex=%u gouraud_tex=%u sprites=%u untex=%u flattened=%u palette_hits=%u palette_rejected=%u other=%u\n",
                raster[0],raster[1],raster[2],raster[3],raster[4],raster[5],raster[6],raster[7]);
            pica_raster_report();
            core_note("audio_stats received=%" PRIu64 " dropped=%" PRIu64 " underruns=%u buffered=%u rate=%u ratio=%u%%\n",
                as.received,as.dropped,as.underruns,as.buffered,as.rate,as.ratio_pct);
            const double tick_ms=1000.0/SYSCLOCK_ARM11;
            // Keep report data in stdio's large RAM buffer. No explicit
            // SD flush in gameplay; stdio can write if it fills, or on error.
            core_note("log_stats previous_report_ms=%.3f explicit_flush=0\n",
                previous_report_ticks*tick_ms);
            previous_report_ticks=svcGetSystemTick()-report_start;
        }
    }
    u64 exit_flush_start=svcGetSystemTick();
    core_log_defer(false);
    core_note("log_exit_flush_ms=%.3f\n",(svcGetSystemTick()-exit_flush_start)*1000.0/SYSCLOCK_ARM11);
    AudioStats final_audio;audio_get_stats(&final_audio);
    core_note("final_audio received=%" PRIu64 " dropped=%" PRIu64 " underruns=%u buffered=%u rate=%u ratio=%u%%\n",
        final_audio.received,final_audio.dropped,final_audio.underruns,final_audio.buffered,final_audio.rate,final_audio.ratio_pct);
    audio_sink=NULL;audio_stop();
    pica_raster_report();
    bunuelo_gpu_pica_rect_set(NULL);
    bunuelo_gpu_pica_sprite_set(NULL);
    pica_raster_stop();
    pica_video_stop();pica_active=false;
    consoleClear();printf("Guardando y volviendo al menu...\n");gfxFlushBuffers();
    bool saved=save_card(card);
    if(quality.level)bunuelo_gpu_set_quality(0);
    retro_unload_game();retro_deinit();
    core_note("fin: frames=%u, guardado=%d\n",frames,saved);
    if(!saved)message_wait("No se pudo guardar la tarjeta.\nRevise espacio y SD.");
done:
#ifdef BUNUELO_JIT
    bunuelo_jit_release();
#endif
    drc_requested=false;
    if(core_log){fclose(core_log);core_log=NULL;}
}
int main(void) {
    bunuelo_standard_profile_apply();
    gfxInitDefault();
    aptHook(&top_apt_cookie,top_apt_hook,NULL);
    gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM,false);
    gfxScreenSwapBuffers(GFX_TOP,false);
    gspWaitForVBlank();
    consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir(ROOT,0777);mkdir(GAMES,0777);mkdir(BIOS,0777);mkdir(SAVES,0777);
    scan(GAMES,false);scan(OLD_ROOT "/games",true);
    qsort(games,game_count,sizeof games[0],cmp);
    bios_candidate=find_bios(BIOS);
    if(!bios_candidate&&find_bios(OLD_ROOT "/bios")){old_bios=true;bios_candidate=true;}
    unsigned selected=0;draw_menu(selected);
    while(aptMainLoop()){
        hidScanInput();u32 down=hidKeysDown();
        if(down&KEY_START)break;
        // Only audio remains adjustable: its tone/latency trade-off
        // still depends on the speed of each game.
        if(down&KEY_Y){
            audio_mode=audio_mode==AUDIO_VARIABLE?AUDIO_TONE:AUDIO_VARIABLE;
            draw_menu(selected);
        }
        if(game_count){
            if(down&KEY_DUP){selected=(selected+game_count-1)%game_count;draw_menu(selected);}
            if(down&KEY_DDOWN){selected=(selected+1)%game_count;draw_menu(selected);}
            if(down&KEY_A){
                play(&games[selected]);
                if(!aptMainLoop())break;
                clear_top();draw_menu(selected);gfxFlushBuffers();
                // Do not interpret the exit chord or A used in a game as a menu command.
                while(aptMainLoop()){
                    hidScanInput();
                    if(!(hidKeysHeld()&(EXIT_KEYS|KEY_A)))break;
                    gspWaitForVBlank();
                }
                continue;
            }
        }
        gfxFlushBuffers();gspWaitForVBlank();
    }
    for(unsigned i=0;i<game_count;i++)free(games[i].name);
    aptUnhook(&top_apt_cookie);gfxExit();return 0;
}
