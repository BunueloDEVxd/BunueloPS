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
#include <zlib.h>
#include "core.h"
#include "video.h"
#include "frame_pacing.h"
#include "native_video.h"
#include "menu_ui.h"
#include "re3_compat.h"
#include "../third_party/psx3d_core/plugins/gpulib/psx3d_frameskip.h"
#include "../third_party/psx3d_core/libpcsxcore/psx3d_prof.h"
#include "../third_party/psx3d_core/libpcsxcore/bunuelo_gte_profile.h"
extern BunueloGteProfile bunuelo_gte_prof;
extern int bunuelo_gte_emit_profile;
#include "audio.h"
#include "save_io.h"
#include "../third_party/psx3d_core/plugins/gpu_pica/gpu_pica_debug.h"
extern int pica_debug;
extern uint64_t pica_guard_ticks_take(void);
extern unsigned long long psx3d_irq_t[32];
extern unsigned int psx3d_irq_c[32];
extern unsigned long long bunuelo_cache_ticks, bunuelo_cd_ticks;
extern unsigned bunuelo_cache_calls, bunuelo_cd_calls;
extern unsigned bunuelo_spu_unit_n,bunuelo_spu_nointerp_n,bunuelo_spu_phase_n;
extern void bunuelo_cd_cache_stats(unsigned out[4]);
static bool home_interrupted;
static bool selector_restore;
static u64 selector_return_ms;
static void selector_apt_hook(APT_HookType type,void *unused){
    (void)unused;
    if(type==APTHOOK_ONRESTORE)selector_restore=true;
}
/* The hook executes on the main thread while APT still owns GSP and DSP.
 * The stack context remains alive until aptUnhook. */
typedef struct {const char *card;bool safe;CardPersist *persisted;bool saved,diagnostic;} HomeContext;
static bool save_card(const char *path);
static bool persist_card(const char *path,bool safe,CardPersist *p);
extern unsigned bunuelo_card_write_count;
static void game_apt_hook(APT_HookType type,void *unused){
    HomeContext *ctx=unused;
    if(type==APTHOOK_ONSUSPEND){
        /* Last registered hook runs before Citro3D's suspend hook. */
        home_interrupted=true;
        audio_sink=NULL;
        if(ctx->diagnostic)core_log_capture_end();
        core_note("APT HOME suspend: begin\n");
        core_log_flush();
        /* Persist the card before HOME can cancel the suspended process. */
        ctx->saved=persist_card(ctx->card,ctx->safe,ctx->persisted);
        audio_stop();  // stop NDSP while DSP is still accessible
        native_video_suspend();
        core_note("APT HOME suspend: card=%d, audio stopped, frame ended; SDK drains queue next\n",ctx->saved);
        core_log_flush();
    } else if(type==APTHOOK_ONRESTORE){
        /* Do not reinitialize services here: let all APT hooks finish first. */
        core_note("APT HOME restore notification\n");
    }
}
static void reset_core_profile(void) {
    psx3d_prof_on=0;
    memset(psx3d_prof_t,0,sizeof psx3d_prof_t);
    memset(psx3d_prof_c,0,sizeof psx3d_prof_c);
    memset(&bunuelo_gte_prof,0,sizeof bunuelo_gte_prof);
    memset(psx3d_irq_t,0,sizeof psx3d_irq_t);
    memset(psx3d_irq_c,0,sizeof psx3d_irq_c);
    bunuelo_cache_ticks=bunuelo_cd_ticks=0;
    bunuelo_cache_calls=bunuelo_cd_calls=0;
    bunuelo_spu_unit_n=bunuelo_spu_nointerp_n=bunuelo_spu_phase_n=0;
}

#define ROOT "sdmc:/3ds/BunueloPS"
#define OLD_ROOT "sdmc:/3ds/OldPSX"
#define GAMES ROOT "/games"
#define BIOS ROOT "/bios"
#define SAVES ROOT "/saves"
#define LEGACY_PICA "sdmc:/3ds/BunueloPS-PICA"
#define CURRENT_SAVES SAVES "/current"
#define MAX_GAMES 256
#define PATH_CAP 1024
int __ctr_svchax=0;  // no elevated permissions, no kernel hacks
u32 __stacksize__=1024*1024;
static Game games[MAX_GAMES];
static bool old_bios, bios_candidate;
static UiConfig config;
#define skip_requested config.frameskip
#define audio_mode ((AudioMode)config.mode)
#define CONFIG ROOT "/config.ini"
static bool shoulder_swapped,shoulder_block,input_block,dev_mode;
static int page=UI_HOME,mapping=-1;

static const char *tr(const char *es,const char *en){return config.english?en:es;}
static const bool audio_requested=true;
static const char *audio_names[]={"TONO","FIJO","VARIABLE","AUTO"};
static unsigned game_count;
static u32 keys;
static touchPosition touch;
extern void bunuelo_native_diag(uint32_t out[7]);
extern void bunuelo_native_hw_diag(uint32_t out[16]);
extern void bunuelo_gpu_read_trace_reset(int enabled);
extern void bunuelo_gpu_read_trace_get(uint32_t out[8]);
extern void bunuelo_cdr_diag(uint32_t out[9]);
extern int bunuelo_jit_prepare(void);
extern bool bunuelo_native_re3_full_draw(void);
extern bool bunuelo_native_ctr_auto_policy(void);
extern void bunuelo_jit_release(void);
extern unsigned bunuelo_card_write_count;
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
static const char *skip_name(void) { return skip_requested==2?"AUTO":skip_requested==3?"FS2":skip_requested==1?"FS1":"FS0"; }
static void flush_bottom(void){GSPGPU_FlushDataCache(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),320*240*2);}
static void draw_menu(unsigned idx) {
    menu_set_language(config.english);
    menu_update_stereo();
    menu_draw_top(games,game_count,idx);
    menu_draw_page(page,&config,mapping,false);
    if(dev_mode&&page==UI_HOME)menu_draw_dev_selector(game_count,menu_cover_directory_scans(),menu_stereo_active());
    gfxFlushBuffers();
    gfxScreenSwapBuffers(GFX_TOP,menu_stereo_active());
    gspWaitForVBlank();
}
static void redraw_settings(bool in_game){
    menu_draw_page(page,&config,mapping,in_game);flush_bottom();
}
static const u32 map_keys[10]={KEY_B,KEY_A,KEY_Y,KEY_X,KEY_START,KEY_L,KEY_R,0,0,KEY_SELECT};
static void persist(void){if(!ui_save(CONFIG,&config))core_note("config save failed\n");}
static bool settings_input(u32 down,touchPosition t,bool in_game){
    if(page==UI_HOME){
        if((down&KEY_TOUCH)&&menu_hit(t.px,t.py,70,82,180,60)){page=UI_SETTINGS;return true;}
        return false;
    }
    if(page==UI_MAP&&mapping>=0){
        if((down&KEY_TOUCH)&&menu_hit(t.px,t.py,3,3,34,24)){mapping=-1;return true;}
        for(unsigned i=0;i<10;i++)if(map_keys[i]&&(down&map_keys[i])){ui_assign(&config,mapping,i);mapping=-1;persist();return true;}
        return false;
    }
    if((down&KEY_B)||((down&KEY_TOUCH)&&menu_hit(t.px,t.py,3,3,34,24))){
        page=page==UI_SETTINGS?(in_game?UI_GAME:UI_HOME):UI_SETTINGS;mapping=-1;return true;
    }
    if(!(down&KEY_TOUCH))return false;
    if(page==UI_SETTINGS){
        if(menu_hit(t.px,t.py,6,36,308,30)){config.shoulder^=1;shoulder_swapped=config.shoulder;shoulder_block=true;}
        else if(menu_hit(t.px,t.py,6,70,308,30)){static const unsigned next[]={1,3,0,2};config.frameskip=next[config.frameskip];}
        else if(menu_hit(t.px,t.py,6,104,308,30))config.fps^=1;
        else if(menu_hit(t.px,t.py,6,138,308,30)){config.english^=1;menu_set_language(config.english);}
        else if(menu_hit(t.px,t.py,6,172,308,30)){page=UI_AUDIO;return true;}
        else if(menu_hit(t.px,t.py,6,206,308,30)){page=UI_MAP;return true;}
        else return false;
    }else if(page==UI_AUDIO){
        if(menu_hit(t.px,t.py,6,46,308,36))config.mode=(config.mode+1)%4;
        else if(menu_hit(t.px,t.py,122,92,44,36)){if(config.volume>=10)config.volume-=10;}
        else if(menu_hit(t.px,t.py,270,92,44,36)){if(config.volume<=90)config.volume+=10;}
        else if(menu_hit(t.px,t.py,6,138,308,36))config.mute^=1;
        else return false;
    }else if(page==UI_MAP){
        if(menu_hit(t.px,t.py,80,206,160,30)){UiConfig d=ui_defaults();memcpy(config.map,d.map,sizeof config.map);}
        else {for(int i=0;i<10;i++)if(menu_hit(t.px,t.py,i<5?6:162,36+33*(i%5),152,29)){mapping=i;return true;}return false;}
    }else return false;
    persist();return true;
}
static void video(const void *data,unsigned w,unsigned h,size_t pitch) {
    native_video_movie(data,w,h,pitch,pixel_format);
}
static void poll(void) { /* HID sampled before retro_run */ }
static int16_t input(unsigned port,unsigned dev,unsigned index,unsigned id) {
    if(port || dev!=RETRO_DEVICE_JOYPAD || index)return 0;
    if(input_block)return 0;
    switch(id) {
    case RETRO_DEVICE_ID_JOYPAD_UP:return !!(keys&(KEY_DUP|KEY_CPAD_UP));
    case RETRO_DEVICE_ID_JOYPAD_DOWN:return !!(keys&(KEY_DDOWN|KEY_CPAD_DOWN));
    case RETRO_DEVICE_ID_JOYPAD_LEFT:return !!(keys&(KEY_DLEFT|KEY_CPAD_LEFT));
    case RETRO_DEVICE_ID_JOYPAD_RIGHT:return !!(keys&(KEY_DRIGHT|KEY_CPAD_RIGHT));
    default:break;
    }
    static const unsigned ids[]={RETRO_DEVICE_ID_JOYPAD_B,RETRO_DEVICE_ID_JOYPAD_A,RETRO_DEVICE_ID_JOYPAD_Y,RETRO_DEVICE_ID_JOYPAD_X,RETRO_DEVICE_ID_JOYPAD_START,RETRO_DEVICE_ID_JOYPAD_L,RETRO_DEVICE_ID_JOYPAD_R,RETRO_DEVICE_ID_JOYPAD_L2,RETRO_DEVICE_ID_JOYPAD_R2,RETRO_DEVICE_ID_JOYPAD_SELECT};
    for(unsigned i=0;i<10;i++)if(id==ids[i]){
        unsigned target=i;
        if(shoulder_swapped){if(i==5||i==6)target=i+2;else if(i==7||i==8)target=i-2;}
        unsigned src=config.map[target];
        if(shoulder_block&&((i>=5&&i<=8)||(src>=5&&src<=8)))return 0;
        if(src==7)return !!(keys&KEY_TOUCH)&&menu_hit(touch.px,touch.py,5,100,137,107);
        if(src==8)return !!(keys&KEY_TOUCH)&&menu_hit(touch.px,touch.py,178,100,137,107);
        return !!(keys&map_keys[src]);
    }return 0;
}
/* Cards are independent from savestates. Prefer the new active copy,
 * then the previous PICA build, then older frontend cards. */
static bool load_card(const char *path,bool *primary){
    if(primary)*primary=false;
    void *mem=retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t n=retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if(!mem||n!=131072)return false;
    uint8_t *buf=malloc(n);if(!buf)return false;
    char bak[SAVE_PATH_CAP];snprintf(bak,sizeof bak,"%s.bak",path);
    bool ok=save_read_exact(path,buf,n)&&buf[0]=='M'&&buf[1]=='C';
    if(primary)*primary=ok;
    if(!ok)ok=save_read_exact(bak,buf,n)&&buf[0]=='M'&&buf[1]=='C';
    if(ok)memcpy(mem,buf,n);
    free(buf);
    if(ok)core_note("memory_card loaded %s bytes=%u\n",path,(unsigned)n);
    return ok;
}
static bool save_card(const char *path){
    const uint8_t *mem=retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t n=retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if(!mem||n!=131072||mem[0]!='M'||mem[1]!='C')return false;
    bool ok=save_write_atomic(path,NULL,0,mem,n);
    core_note("memory_card write result=%d bytes=%u path=%s\n",ok,(unsigned)n,path);
    return ok;
}
static bool persist_card(const char *path,bool safe,CardPersist *p){
    if(!safe)return false;
    unsigned gen=bunuelo_card_write_count;
    if(!card_needs_write(p,gen)){
        core_note("memory_card lifecycle already persisted generation=%u\n",gen);
        return true;
    }
    bool ok=save_card(path);
    card_persist_result(p,gen,ok);
    return ok;
}
/* State buffers use linear memory temporarily: the old3DS heap can become
 * fragmented. Each slot has its own file; no shared slot or stale buffer. */
static int state_io(const char *card,const char *legacy,unsigned slot,bool load){
    char path[SAVE_PATH_CAP],old[SAVE_PATH_CAP];
    if(!save_state_path(path,sizeof path,card,slot)||!save_state_path(old,sizeof old,legacy,slot))return 0;
    size_t n=retro_serialize_size();
    core_note("state begin slot=%u load=%d bytes=%u linear_free=%lu\n",slot,load,(unsigned)n,(unsigned long)linearSpaceFree());
    core_log_flush();
    if(!n||n>8*1024*1024){core_note("state invalid size\n");return 0;}
    unsigned char *data=linearAlloc(n);bool linear=data!=NULL;
    if(!data)data=malloc(n);
    if(!data){core_note("state allocation failed\n");core_log_flush();return 0;}
    int result=0;
    native_video_checkpoint();
    if(load){
        bool ok=save_state_read_backup(path,data,n),migrated=false;
        if(!ok){ok=save_state_read_backup(old,data,n);migrated=ok&&!save_asset_exists(path);}
        if(ok){
            result=retro_unserialize(data,n)?1:-1;
            if(result==1&&migrated)core_note("state migration slot=%u result=%d\n",slot,save_state_write(path,data,n));
        }else core_note("state file missing, invalid or CRC mismatch slot=%u\n",slot);
    }else if(retro_serialize(data,n)){
        result=save_state_write(path,data,n)?1:0;
        if(!result)core_note("state write failed errno=%d path=%s\n",errno,path);
    }else core_note("state serialize failed\n");
    native_video_checkpoint();
    if(linear)linearFree(data);else free(data);
    core_note("state slot=%u load=%d result=%d allocator=%s\n",slot,load,result,linear?"linear":"heap");
    core_log_flush();
    return result;
}
static void message_wait(const char *s) {
    consoleInit(GFX_BOTTOM,NULL);consoleClear();printf("%s\n\nSTART: volver al selector.\n",s);
    gfxFlushBuffers();
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        gspWaitForVBlank();
    }
}
static void play(const Game *game) {
    char path[PATH_CAP],card[PATH_CAP],legacy[PATH_CAP],seed[PATH_CAP];
    const char *folder=game->old?OLD_ROOT "/games":GAMES;
    const char *card_folder=game->old?OLD_ROOT "/saves":SAVES;
    if(snprintf(path,sizeof path,"%s/%s",folder,game->name)>=(int)sizeof path ||
       snprintf(card,sizeof card,"%s/%s.srm",CURRENT_SAVES,game->name)>=(int)sizeof card ||
       snprintf(legacy,sizeof legacy,"%s/saves/%s.srm",LEGACY_PICA,game->name)>=(int)sizeof legacy ||
       snprintf(seed,sizeof seed,"%s/%s.srm",card_folder,game->name)>=(int)sizeof seed){
        message_wait("Ruta demasiado larga.");return;
    }
    menu_set_language(config.english);menu_draw_transition(false);flush_bottom();
    remove(ROOT "/bunuelo-prev.log");rename(ROOT "/bunuelo.log",ROOT "/bunuelo-prev.log");
    core_log=fopen(ROOT "/bunuelo.log","w");
    static char log_buffer[256*1024];
    static char file_buffer[4096];
    if(core_log)setvbuf(core_log,file_buffer,_IOFBF,sizeof file_buffer);
    system_dir=old_bios?OLD_ROOT "/bios":BIOS;save_dir=CURRENT_SAVES;
    bios_mode="auto";bios_boot_logo=false;
    drc_requested=false;gpu_thread_requested=false;
    // RE3 B: isolate the core clock; preserve FS0 and previous settings.
    bool re3=re3_compat_name(game->name);
    // Restore normal auto RTT; isolate orphan-seek recovery.
    pica_debug &= ~PICA_DEBUG_RTT_OLD;
    psx_clock=re3?"auto":"35";frame_skip=skip_requested!=0&&!re3;fast_effects=true;downscale_hires=false;
    memset(&psx3d_skip,0,sizeof psx3d_skip);
    core_note("BunueloPS " BUNUELO_VERSION " PICA\ncore=PSX3D 16778d97e2d56c500adf9f2e9838401ff5dffb3d\ngame=%s clock=%s frameskip=%u mode=%s CPU=auto GPU=PICA sync=1\n",path,psx_clock,frame_skip,skip_name());
    core_note("selector previous return_draw_ms=%llu\n",(unsigned long long)selector_return_ms);
    u64 launch_started=osGetTime();
    if(!native_video_start()){core_note("PICA init FAILED\n");message_wait("No se pudo iniciar PICA.");goto done;}
    core_note("transition PICA init_ms=%llu\n",(unsigned long long)(osGetTime()-launch_started));
    connect_core(video,poll,input);
    bunuelo_gte_emit_profile=dev_mode;
    retro_init();
    // Hold X while pressing A to isolate the GPU from JIT if necessary.
    int jit=(hidKeysHeld()&KEY_X)?-100:bunuelo_jit_prepare();
    drc_requested=jit==1;core_note("jit_preflight=%d CPU=%s\n",jit,drc_requested?"JIT":"INT");
    struct retro_game_info info={.path=path};
    core_note("retro_load_game begin\n");
    if(!retro_load_game(&info)){
        core_note("retro_load_game FAILED\n");retro_deinit();native_video_stop();message_wait("No se pudo cargar.");goto done;
    }
    core_note("transition load_game_ms=%llu\n",(unsigned long long)(osGetTime()-launch_started));
    if(bunuelo_native_re3_full_draw())re3=true;
    if(re3){frame_skip=0;
        core_note("RE3 compatibility: full draw FS0, auto RTT; orphan seek recovery (SLUS00923)\n");}
    bunuelo_gpu_read_trace_reset(dev_mode);
    core_note("developer_mode=%d (5s log checkpoints only in DEV)\n",dev_mode);
    uint32_t d[7];bunuelo_native_diag(d);
    core_note("loaded BIOS=%s CPU=%s PC=%08" PRIx32 "\n",d[4]?"HLE":"REAL",d[6]?"JIT":"INT",d[0]);
    retro_set_controller_port_device(0,RETRO_DEVICE_JOYPAD);
    bool card_safe=true,card_primary=false;
    if(save_asset_exists(card)){
        card_safe=load_card(card,&card_primary);
        if(!card_safe)core_note("memory_card active copy unreadable; preserving original, writes disabled\n");
    }else{
        bool inherited=load_card(legacy,NULL)||load_card(seed,NULL);
        if(inherited){card_primary=save_card(card);core_note("memory_card migration result=%d\n",card_primary);}
    }
    unsigned card_seen=bunuelo_card_write_count;
    CardPersist card_persisted={card_seen,card_primary};
    u64 card_changed_at=0,card_retry_at=0;
    struct retro_system_av_info av;retro_get_system_av_info(&av);
    bool audio_ok=audio_requested&&audio_start(av.timing.sample_rate,audio_mode);
    audio_sink=audio_ok?audio_push:NULL;
    audio_set_volume(config.volume,config.mute);
    unsigned slot=1,active_skip=re3?0:skip_requested;
    const unsigned half_entry_windows=bunuelo_native_ctr_auto_policy()?4:2;
    bool paused=false,exit_open=false,exit_was_paused=false;
    shoulder_swapped=config.shoulder;shoulder_block=true;input_block=true;
    page=UI_GAME;mapping=-1;int confirm=0;u64 confirm_until=0;
    char dev1[64]="DEV | waiting for measurements",dev2[64]="",dev3[64]="";
    u64 dev_status_until=osGetTime()+3000;
    const char *status=card_safe?"":tr("Tarjeta no válida","Invalid card");double shown_fps=0;
    menu_draw_game(&config,slot,paused,shoulder_swapped,confirm,status,shown_fps);
    if(dev_mode)menu_draw_dev_game(dev1,dev2,status&&*status&&osGetTime()<dev_status_until?status:NULL);
    flush_bottom();
    double fps=av.timing.fps;if(fps<10||fps>120)fps=60;
    u64 period=(u64)(SYSCLOCK_ARM11/fps+0.5),deadline=svcGetSystemTick();
    u64 begin=osGetTime(),last=begin,ui=begin;
    unsigned frames=0,images=0,lf=0,li=0,ui_images=0,ui_frames=0;
    u64 ui_run=0,ui_present=0,ui_audio=0;
    u64 run=0,present=0,audio=0,sleep=0,profile_run=0;
    unsigned profile_samples=0;
    reset_core_profile();
    core_note("AV fps=%.3f audio=%d mode=%s\n",fps,audio_ok,audio_names[audio_mode]);
    memset(&psx3d_skip,0,sizeof psx3d_skip);
    psx3d_skip.timing=1;
    // AUTO selects full, 3/4 or 1/2 at game flips, not host vblanks.
    // GPU overlap safety and RGB24 bypass still take precedence.
    psx3d_skip.enabled=frame_skip==1;
    psx3d_skip.numerator=1;
    psx3d_skip.denominator=active_skip==3?3:2;
    psx3d_skip.max_skips=active_skip==3?2:1;
    psx3d_skip.auto_mode=active_skip==2;
    psx3d_skip.auto_skip=0;
    core_note("PICA frameskip: %s, RGB24, interlaced/double-height, mode transitions and VRAM transfers protected\n",active_skip==2?"adaptive 100/75/50%":active_skip==3?"fixed FS2":frame_skip?"fixed FS1":"disabled");
    if(psx3d_skip.auto_mode)core_note("AUTO policy: 100/75/50%%; 2x24 overloaded vblanks 100->75; %ux24 75->50; >120%% immediate 50%%; recover 50->75 after 8x24 <90%%, 75->100 after 6x24 <85%%\n",half_entry_windows);
    pica_debug |= PICA_DEBUG_PHASE_TIMING;
    (void)pica_guard_ticks_take();
    core_note("PICA profiling: phases sampled 1/16; cmdlist/readback/guard exact; inclusive, not additive\n");
    core_note("Core profiling: every 7th emulated frame; sections inclusive, not additive; CD read is synchronous caller latency\n");
    core_note("GTE profiling: %s\n",dev_mode?"JIT COP2 handlers only; count on 1/7 frames, time roughly 1/32 ops; raw estimates include overhead":"disabled at JIT emission; no runtime guards");
    core_note("retro_run first BEGIN\n");
    core_log_defer(true);
    aptHookCookie game_hook;
    HomeContext home={card,card_safe,&card_persisted,false,dev_mode};
    home_interrupted=false;
    aptHook(&game_hook,game_apt_hook,&home);
    while(aptMainLoop()&&!core_shutdown){
        hidScanInput();keys=hidKeysHeld();u32 down=hidKeysDown();hidTouchRead(&touch);
        u64 action_now=osGetTime();bool repaint=false,was_paused=paused,reset_timing=false;
        if(home_interrupted){
            home_interrupted=false;
            native_video_resume();
            audio_sink=NULL;audio_stop();audio_ok=false;
            if(!paused&&!exit_open&&page==UI_GAME){
                audio_ok=audio_requested&&audio_start(av.timing.sample_rate,audio_mode);
                audio_sink=audio_ok?audio_push:NULL;
                audio_set_volume(config.volume,config.mute);
            }
            input_block=true;shoulder_block=true;confirm=0;repaint=true;down=0;
            reset_timing=true;
            (void)persist_card(card,card_safe,&card_persisted);
            core_note("APT HOME resumed: PICA state dirty, audio=%d, paused=%d\n",audio_ok,!(!paused&&!exit_open&&page==UI_GAME));
            if(frames>=180)core_log_capture_begin(log_buffer,sizeof log_buffer);
        }
        if(input_block&&!keys)input_block=false;
        if(shoulder_block&&!(keys&(KEY_L|KEY_R|KEY_TOUCH)))shoulder_block=false;
        if(confirm&&action_now>=confirm_until){confirm=0;repaint=true;}
        if(exit_open){
            bool tapped=(down&KEY_TOUCH)!=0;
            if((down&KEY_B)||(tapped&&menu_game_hit(touch.px,touch.py,GAME_CANCEL))){
                exit_open=false;paused=exit_was_paused;confirm=0;repaint=true;
                input_block=true;shoulder_block=true;
            }else if((down&KEY_A)||(tapped&&menu_game_hit(touch.px,touch.py,GAME_ACCEPT))){
                break;
            }
        }else if(page!=UI_GAME){
            if(settings_input(down,touch,true)){
                if(page==UI_GAME){paused=false;repaint=true;}
                else redraw_settings(true);
            }
        }else if(down&KEY_TOUCH){
            unsigned x=touch.px,y=touch.py;
            if(menu_game_hit(x,y,GAME_PREV)){slot=slot==1?3:slot-1;confirm=0;repaint=true;}
            else if(menu_game_hit(x,y,GAME_NEXT)){slot=slot==3?1:slot+1;confirm=0;repaint=true;}
            else if(menu_game_hit(x,y,GAME_SAVE)){
                audio_sink=NULL;audio_stop();
                (void)persist_card(card,card_safe,&card_persisted);
                int rc=state_io(card,legacy,slot,false);status=rc?tr("Guardado","Saved"):tr("Error al guardar","Save failed");dev_status_until=osGetTime()+3000;
                confirm=0;repaint=true;reset_timing=true;
                if(!paused){audio_ok=audio_start(av.timing.sample_rate,audio_mode);audio_sink=audio_ok?audio_push:NULL;audio_set_volume(config.volume,config.mute);}
            }else if(menu_game_hit(x,y,GAME_LOAD)){
                if(confirm==1){
                    audio_sink=NULL;audio_stop();
                    (void)persist_card(card,card_safe,&card_persisted);
                    int rc=state_io(card,legacy,slot,true);
                    if(rc==1)card_persisted.primary=false;
                    if(rc<0){card_safe=false;message_wait(tr("Estado rechazado. Volver al selector.","State rejected. Return to selector."));break;}
                    status=rc?tr("Cargado","Loaded"):tr("Sin estado válido","No valid state");dev_status_until=osGetTime()+3000;
                    confirm=0;reset_timing=true;
                    if(!paused){audio_ok=audio_start(av.timing.sample_rate,audio_mode);audio_sink=audio_ok?audio_push:NULL;audio_set_volume(config.volume,config.mute);}
                }else{confirm=1;confirm_until=action_now+3000;}
                repaint=true;
            }else if(menu_game_hit(x,y,GAME_PAUSE)){paused=!paused;confirm=0;repaint=true;}
            else if(menu_game_hit(x,y,GAME_SETTINGS)){paused=true;page=UI_SETTINGS;mapping=-1;confirm=0;redraw_settings(true);}
            else if(menu_game_hit(x,y,GAME_EXIT)){
                exit_was_paused=paused;exit_open=true;paused=true;
                confirm=0;repaint=true;
            }else if(menu_hit(x,y,146,133,28,40)){shoulder_swapped=!shoulder_swapped;shoulder_block=true;repaint=true;}
        }
        if(paused&&!was_paused){
            audio_sink=NULL;audio_stop();shown_fps=0;core_note("pause\n");
            // Opening a confirmation is not a confirmed close. Persist on
            // acceptance (or normal autosave/explicit pause) instead.
            if(!exit_open)(void)persist_card(card,card_safe,&card_persisted);
        }
        if(!paused&&was_paused){
            audio_ok=audio_start(av.timing.sample_rate,audio_mode);audio_sink=audio_ok?audio_push:NULL;
            audio_set_volume(config.volume,config.mute);input_block=true;reset_timing=true;core_note("resume\n");
        }
        if(repaint&&page==UI_GAME){
            if(exit_open)menu_draw_exit(&config);
            else {menu_draw_game(&config,slot,paused,shoulder_swapped,confirm,status,shown_fps);
                if(dev_mode)menu_draw_dev_game(paused?"DEV | PAUSED":dev1,dev2,status&&*status&&osGetTime()<dev_status_until?status:dev3);}
            flush_bottom();
        }
        if(paused||exit_open||page!=UI_GAME){gspWaitForVBlank();continue;}
        if(reset_timing){
            deadline=svcGetSystemTick();last=ui=osGetTime();lf=ui_frames=frames;li=ui_images=images;ui_run=ui_present=ui_audio=0;
            run=present=audio=sleep=profile_run=0;profile_samples=0;reset_core_profile();psx3d_skip.gpu_main_ticks=psx3d_skip.spu_main_ticks=0;
            psx3d_skip.auto_frames=psx3d_skip.auto_low_windows=psx3d_skip.auto_direction=0;psx3d_skip.auto_work=0;
            memset(psx3d_skip.phase_ticks,0,sizeof psx3d_skip.phase_ticks);(void)pica_guard_ticks_take();
            psx3d_skip.flips_drawn=psx3d_skip.flips_skipped=0;
            psx3d_skip.words_drawn=psx3d_skip.words_skipped=psx3d_skip.pictures=psx3d_skip.protected_count=psx3d_skip.auto_switches=0;
        }
        // An odd sampling period covers both even and odd vblanks.
        psx3d_prof_on=(frames%7u)==0;
        u64 t=svcGetSystemTick();retro_run();u64 t1=svcGetSystemTick();
        if(psx3d_prof_on){profile_run+=t1-t;profile_samples++;}
        psx3d_prof_on=0;
        if(native_video_present())images++;
        u64 t2=svcGetSystemTick();audio_pump();u64 t3=svcGetSystemTick();
        run+=t1-t;present+=t2-t1;audio+=t3-t2;frames++;
        if(dev_mode){ui_run+=t1-t;ui_present+=t2-t1;ui_audio+=t3-t2;}
        if(frames==1){core_note("retro_run first RETURN\n");core_log_flush();}
        if(frames==60||frames==180){core_note("checkpoint frames=%u\n",frames);core_log_flush();}
        if(frames==180){
            core_note("RAM log begins; no periodic SD writes during gameplay\n");
            core_log_capture_begin(log_buffer,sizeof log_buffer);
        }
        psx3d_skip_auto_observe_policy(&psx3d_skip,t3-t,period,half_entry_windows);
        deadline=frame_deadline(deadline,period,t3);
        if(t3<deadline){svcSleepThread((s64)((deadline-t3)*1000000000ULL/SYSCLOCK_ARM11));sleep+=svcGetSystemTick()-t3;}
        u64 now=osGetTime();
        unsigned written=bunuelo_card_write_count;
        if(written!=card_seen){card_seen=written;card_changed_at=now;}
        if(card_safe&&card_seen!=card_persisted.generation&&now-card_changed_at>=750&&now>=card_retry_at){
            u64 started=osGetTime();
            bool ok=persist_card(card,card_safe,&card_persisted);
            if(!ok)card_retry_at=now+3000;
            core_note("memory_card autosave sectors=%u result=%d elapsed_ms=%llu\n",written,ok,(unsigned long long)(osGetTime()-started));
            deadline=svcGetSystemTick(); // SD write is not sustained emulation load.
        }
        if(now-ui>=1000){
            shown_fps=menu_visual_fps(images,ui_images,now-ui);
            if(dev_mode){
                unsigned n=frames-ui_frames;
                double ms=n?1000.0/SYSCLOCK_ARM11/n:0;
                AudioStats as;audio_get_stats(&as);bunuelo_native_diag(d);
                unsigned draw=active_skip==2?psx3d_skip_auto_draw_pct(&psx3d_skip):active_skip==1?50:active_skip==3?33:100;
                snprintf(dev1,sizeof dev1,"DEV %s PICA  VID %.0f EMU %.0f  D%u%%",d[6]?"JIT":"INT",shown_fps,menu_visual_fps(frames,ui_frames,now-ui),draw);
                double core_ms=(frames-lf)?1000.0/SYSCLOCK_ARM11/(frames-lf):0;
                snprintf(dev2,sizeof dev2,"ms CORE %.1f GPU %.1f SPU %.1f",ui_run*ms,psx3d_skip.gpu_main_ticks*core_ms,psx3d_skip.spu_main_ticks*core_ms);
                snprintf(dev3,sizeof dev3,"OUT %.1f DSP %.1f %u%% cut %u%s",ui_present*ms,ui_audio*ms,as.ratio_pct,as.underruns,re3?" FS0":"");
                const char *detail=status&&*status&&now<dev_status_until?status:((now/3000)%2?dev3:NULL);
                menu_draw_dev_game(dev1,dev2,detail);flush_bottom();
            }else if(config.fps){menu_draw_fps(true,shown_fps);flush_bottom();}
            ui=now;ui_images=images;ui_frames=frames;ui_run=ui_present=ui_audio=0;
        }
        if(now-last>=5000){
            unsigned n=frames-lf;if(!n){last=now;continue;}double unit=1000.0/SYSCLOCK_ARM11/n,sec=(now-last)/1000.0;
            AudioStats as;audio_get_stats(&as);
            bunuelo_native_diag(d);
            core_note("ms=%llu frames=%u fps=%.2f video_fps=%.2f CPU=%s pc=%08" PRIx32 "\n",(unsigned long long)(now-begin),frames,n/sec,(images-li)/sec,d[6]?"JIT":"INT",d[0]);
            if(dev_mode){
                uint32_t hw[16];bunuelo_native_hw_diag(hw);
                core_note("hw_diag walk=%u istat=%08" PRIx32 " imask=%08" PRIx32 " dma2_madr=%08" PRIx32 " dma2_bcr=%08" PRIx32 " dma2_chcr=%08" PRIx32 " dicr=%08" PRIx32 " gpu_status_shadow=%08" PRIx32 " pending=%08" PRIx32 " gpu_idle_delta=%" PRId32 " sr=%08" PRIx32 " cause=%08" PRIx32 "\n",
                    hw[11],hw[0],hw[1],hw[2],hw[3],hw[4],hw[5],hw[6],hw[7],(int32_t)hw[8],hw[9],hw[10]);
                core_note("cpu_wait epc=%08" PRIx32 " ra=%08" PRIx32 " cdr_delta=%" PRId32 " cdread_delta=%" PRId32 "\n",hw[12],hw[13],(int32_t)hw[14],(int32_t)hw[15]);
                uint32_t gr[8],cd[9];bunuelo_gpu_read_trace_get(gr);bunuelo_cdr_diag(cd);
                core_note("vram_read starts=%u last_xy=%u,%u last_wh=%u,%u dma_reads=%u words_requested=%u words_consumed=%u remaining_rows=%u offset=%u\n",
                    gr[0],gr[1]&65535,gr[1]>>16,gr[2]&65535,gr[2]>>16,gr[3],gr[4],gr[5],gr[6],gr[7]);
                core_note("cdr_diag cmd=%03x irq=%02x mask=%02x stat=%02x reading=%u drive=%u irq1_pending=%u fifo=%u/%u\n",
                    cd[0],cd[1],cd[2],cd[3],cd[4],cd[5],cd[6],cd[7],cd[8]);
            }
            core_note("interval_ms execute_incl_movie=%.3f present=%.3f audio=%.3f sleep=%.3f gpu_cmd=%.3f spu_mix=%.3f\n",run*unit,present*unit,audio*unit,sleep*unit,psx3d_skip.gpu_main_ticks*unit,psx3d_skip.spu_main_ticks*unit);
            if(profile_samples){
                double pu=1000.0/SYSCLOCK_ARM11/profile_samples;
                double nu=n>profile_samples?1000.0/SYSCLOCK_ARM11/(n-profile_samples):0;
                // IRQ handlers and cache sync can be nested in other sections.
                core_note("core_profile_ms samples=%u execute=%.3f unsampled=%.3f jit_compile=%.3f jit_inval=%.3f jit_cache=%.3f irq=%.3f cd_read=%.3f irq_cd=%.3f irq_rcnt=%.3f irq_spu=%.3f compile_calls=%u inval_calls=%u cache_calls=%u cd_calls=%u\n",
                    profile_samples,profile_run*pu,(run-profile_run)*nu,
                    psx3d_prof_t[PROF_COMPILE]*pu,psx3d_prof_t[PROF_INVAL]*pu,bunuelo_cache_ticks*pu,
                    psx3d_prof_t[PROF_IRQ]*pu,bunuelo_cd_ticks*pu,
                    (psx3d_irq_t[1]+psx3d_irq_t[2]+psx3d_irq_t[9]+psx3d_irq_t[12])*pu,
                    psx3d_irq_t[11]*pu,(psx3d_irq_t[5]+psx3d_irq_t[6]+psx3d_irq_t[14])*pu,
                    psx3d_prof_c[PROF_COMPILE],psx3d_prof_c[PROF_INVAL],bunuelo_cache_calls,bunuelo_cd_calls);
                unsigned long long handlers=0;unsigned handler_calls=0;
                for(unsigned j=0;j<32;j++){handlers+=psx3d_irq_t[j];handler_calls+=psx3d_irq_c[j];}
                core_note("irq_profile handlers_ms=%.3f calls=%u handler_calls=%u rcnt_calls=%u\n",
                    handlers*pu,psx3d_prof_c[PROF_IRQ],handler_calls,psx3d_irq_c[11]);
                if(dev_mode){
                static const char *gn[BPS_GTE_GROUPS]={"rtps","rtpt","mvmva","nclip","light","other"};
                double gte_total=0;
                unsigned gte_calls=0,gte_samples=0;
                for(unsigned j=0;j<BPS_GTE_GROUPS;j++){
                    gte_total+=bunuelo_gte_est_ticks(&bunuelo_gte_prof,j)*pu;
                    gte_calls+=bunuelo_gte_prof.calls[j];
                    gte_samples+=bunuelo_gte_prof.samples[j];
                }
                core_note("gte_profile raw_est_ms=%.3f calls=%u samples=%u frames=%u (group calls/samples/raw_est_ms per frame)\n",
                    gte_total,gte_calls,gte_samples,profile_samples);
                for(unsigned j=0;j<BPS_GTE_GROUPS;j++)
                    core_note("gte_group %s calls=%u samples=%u raw_est_ms=%.3f\n",
                        gn[j],bunuelo_gte_prof.calls[j],bunuelo_gte_prof.samples[j],
                        bunuelo_gte_est_ticks(&bunuelo_gte_prof,j)*pu);
                }
            }
            unsigned cdcs[4];bunuelo_cd_cache_stats(cdcs);
            core_note("cd_cache_total hits=%u misses=%u bulk=%u io=%u\n",cdcs[0],cdcs[1],cdcs[2],cdcs[3]);
            core_note("spu_fast_stats unit_samples=%u nointerp_samples=%u phase_samples=%u\n",bunuelo_spu_unit_n,bunuelo_spu_nointerp_n,bunuelo_spu_phase_n);
            profile_run=0;profile_samples=0;reset_core_profile();
            core_note("pica_phase_ms cmdlist=%.3f prim=%.3f texture=%.3f decode=%.3f state=%.3f submit=%.3f readback=%.3f vertex=%.3f guard_wait=%.3f\n",
                psx3d_skip.phase_ticks[0]*unit,psx3d_skip.phase_ticks[1]*unit,
                psx3d_skip.phase_ticks[2]*unit,psx3d_skip.phase_ticks[3]*unit,
                psx3d_skip.phase_ticks[4]*unit,psx3d_skip.phase_ticks[5]*unit,
                psx3d_skip.phase_ticks[6]*unit,psx3d_skip.phase_ticks[7]*unit,
                pica_guard_ticks_take()*unit);
            memset(psx3d_skip.phase_ticks,0,sizeof psx3d_skip.phase_ticks);
            core_note("audio_stats received=%" PRIu64 " dropped=%" PRIu64 " underruns=%u buffered=%u rate=%u ratio=%u%% stretch_blocks=%u stretch_ms_per_block=%.3f\n",
                as.received,as.dropped,as.underruns,as.buffered,as.rate,as.ratio_pct,as.stretch_blocks,
                as.stretch_blocks?(double)as.stretch_ticks*1000.0/SYSCLOCK_ARM11/as.stretch_blocks:0.0);
            core_note("frameskip_stats drawn=%u selected_skip=%u words_drawn=%u words_skipped=%u pictures=%u protected=%u auto_level=%u target_draw_pct=%u switches=%u\n",
                psx3d_skip.flips_drawn,psx3d_skip.flips_skipped,psx3d_skip.words_drawn,psx3d_skip.words_skipped,psx3d_skip.pictures,psx3d_skip.protected_count,psx3d_skip.auto_mode?psx3d_skip.auto_skip:0,psx3d_skip.auto_mode?psx3d_skip_auto_draw_pct(&psx3d_skip):active_skip==3?33:active_skip==1?50:100,psx3d_skip.auto_switches);
            psx3d_skip.flips_drawn=psx3d_skip.flips_skipped=0;
            psx3d_skip.words_drawn=psx3d_skip.words_skipped=psx3d_skip.pictures=psx3d_skip.protected_count=psx3d_skip.auto_switches=0;
            native_video_report();
            psx3d_skip.gpu_main_ticks=psx3d_skip.spu_main_ticks=0;
            run=present=audio=sleep=0;lf=frames;li=images;last=now;
            if(dev_mode){
                // Preserve the last completed interval even if the next retro_run
                // hangs. Normal mode retains the existing RAM-only policy.
                core_log_capture_end();
                core_log_flush();
                if(frames>=180)core_log_capture_begin(log_buffer,sizeof log_buffer);
                deadline=svcGetSystemTick();last=osGetTime();
            }
        }
    }
    aptUnhook(&game_hook);
    audio_sink=NULL;
    bool cancelled=aptShouldClose() && (home_interrupted || !gspHasGpuRight());
    if(!cancelled&&gspHasGpuRight()&&!aptShouldClose()){menu_draw_transition(true);flush_bottom();}
    u64 close_started=osGetTime();
    core_log_defer(false);
    if(cancelled){
        /* APT cancelled the suspended title, not a normal game exit.
         * GPU rights / VBlank and DSP need not be available. No more
         * submission, plugin shutdown, VBlank waits or menu drawing here.
         * The main exit path MUST still call gfxExit to join the GSP
         * event thread before libctru releases its heap. */
        bool saved=home.saved;
        if(card_safe&&!saved)saved=persist_card(card,card_safe,&card_persisted);
        if(home_interrupted)native_video_cancel_suspended();
        core_note("APT HOME close: card=%d, no GPU drawing; returning to APT\n",saved);
        core_log_flush();
        if(core_log){fclose(core_log);core_log=NULL;}
        return;
    }
    audio_stop();
    bool saved=persist_card(card,card_safe,&card_persisted);
    core_note("transition close card_audio_ms=%llu\n",(unsigned long long)(osGetTime()-close_started));
    retro_unload_game();retro_deinit();native_video_stop();
    core_note("transition close total_ms=%llu\n",(unsigned long long)(osGetTime()-close_started));
    core_note("fin frames=%u guardado=%d\n",frames,saved);
    if(card_safe&&!saved&&!aptShouldClose())message_wait("No se pudo guardar tarjeta de memoria.");
done:
    bunuelo_jit_release();drc_requested=false;
    if(core_log){fclose(core_log);core_log=NULL;}
}
int main(void) {
    gfxInitDefault();
    gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM,GSP_RGB565_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM,false);
    gfxScreenSwapBuffers(GFX_TOP,false);
    gspWaitForVBlank();
    consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir(ROOT,0777);mkdir(GAMES,0777);mkdir(BIOS,0777);mkdir(SAVES,0777);mkdir(CURRENT_SAVES,0777);mkdir(ROOT "/covers",0777);
    config=ui_load(CONFIG);
    scan(GAMES,false);scan(OLD_ROOT "/games",true);
    qsort(games,game_count,sizeof games[0],cmp);
    bios_candidate=find_bios(BIOS);
    if(!bios_candidate&&find_bios(OLD_ROOT "/bios")){old_bios=true;bios_candidate=true;}
    aptHookCookie selector_hook;
    aptHook(&selector_hook,selector_apt_hook,NULL);
    unsigned selected=0;bool dev_latched=false;u32 return_blocked=0,repeat_key=0;u64 repeat_at=0;draw_menu(selected);
    while(aptMainLoop()){
        bool slider_changed=menu_update_stereo();
        if(slider_changed||selector_restore){selector_restore=false;draw_menu(selected);}
        hidScanInput();u32 down=hidKeysDown();
        touchPosition t;hidTouchRead(&t);
        const u32 chord=KEY_L|KEY_R|KEY_SELECT;
        u32 held=hidKeysHeld();
        // Only the keys held at return are suppressed, individually.
        // Newly pressed navigation/settings keys remain responsive.
        return_blocked &= held;
        down &= ~return_blocked;
        held &= ~return_blocked;
        if(menu_dev_chord(page==UI_HOME&&(held&chord)==chord,&dev_latched)){
            dev_mode=!dev_mode;repeat_key=0;draw_menu(selected);continue;
        }
        if(page==UI_HOME&&(held&(KEY_L|KEY_R))==(KEY_L|KEY_R)){
            repeat_key=0;gspWaitForVBlank();continue;
        }
        if(page==UI_HOME&&(down&KEY_START))break;
        if(settings_input(down,t,false)){
            draw_menu(selected);continue;
        }
        if(page!=UI_HOME){repeat_key=0;gspWaitForVBlank();continue;}
        if(game_count){
            u32 nav=held&(KEY_DLEFT|KEY_DUP|KEY_DRIGHT|KEY_DDOWN|KEY_L|KEY_R);
            u64 now=osGetTime();
            if(nav!=repeat_key){repeat_key=nav;repeat_at=now+300;}
            else if(nav&&now>=repeat_at){down|=nav;repeat_at=now+130;}
            int delta=0;
            if(down&(KEY_DLEFT|KEY_DUP))delta=-1;
            else if(down&(KEY_DRIGHT|KEY_DDOWN))delta=1;
            else if(down&KEY_L)delta=-5;
            else if(down&KEY_R)delta=5;
            if(delta){unsigned previous=selected;selected=menu_wrap(game_count,selected,delta);menu_animate(games,game_count,previous,selected,delta);}
            if(aptShouldClose())break;
            if(down&KEY_A){
                menu_prepare_game(game_count,selected);
                menu_disable_stereo();
                gfxScreenSwapBuffers(GFX_TOP,false);
                gspWaitForVBlank();
                consoleInit(GFX_BOTTOM,NULL);
                play(&games[selected]);
                if(aptShouldClose())break;
                if(!aptMainLoop())break;
                repeat_key=0;
                page=UI_HOME;u64 draw_started=osGetTime();draw_menu(selected);
                selector_return_ms=osGetTime()-draw_started;
                hidScanInput();return_blocked=hidKeysHeld(); // no blocking release loop
                continue;
            }
        }
        gspWaitForVBlank();
    }
    menu_release_covers();
    for(unsigned i=0;i<game_count;i++)free(games[i].name);
    aptUnhook(&selector_hook);
    /* 1.0 crash: skipping gfxExit leaves gspEventThreadMain alive while
     * __libctru_exit unmaps the application heap (including its stack).
     * libctru 2.7.0 gfxExit checks gspHasGpuRight before VBlank and always
     * calls gspExit, which signals and joins the event thread. Do not
     * wait for a GPU frame or run PICA shutdown on a cancelled title. */
    FILE *exit_log=fopen(ROOT "/home-exit.log","w");
    if(exit_log){fprintf(exit_log,"BunueloPS " BUNUELO_VERSION " closing: apt=%d gpu_right=%d\n",(int)aptShouldClose(),(int)gspHasGpuRight());fflush(exit_log);}
    gfxExit();
    if(exit_log){fputs("gfxExit returned; GSP cleanup complete\n",exit_log);fclose(exit_log);}
    return 0;
}
