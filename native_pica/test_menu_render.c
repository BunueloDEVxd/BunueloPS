#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "menu_ui.h"
#include "cover_pbp.h"
#include "re3_compat.h"
static uint16_t top[400*240+32],bottom[320*240+32],last[400*240];
static unsigned swaps;
static uint16_t right[400*240+32];
static float slider;
static bool stereo_enabled;
void gfxSet3D(bool enable){stereo_enabled=enable;}
float osGet3DSliderState(void){return slider;}
static bool close_animation;
bool aptMainLoop(void){return !close_animation;}
uint8_t *gfxGetFramebuffer(int screen,int side,void *w,void *h){
    (void)w;(void)h;return (uint8_t *)(screen==0?(side==3?right:top):bottom);
}
void gfxFlushBuffers(void){}
void gfxScreenSwapBuffers(int screen,bool stereo){assert(screen==0&&stereo==stereo_enabled);swaps++;}
void gspWaitForVBlank(void){}
uint16_t *cover_load_pbp(const char *path){(void)path;return NULL;}
uint16_t *cover_load_png(const char *path){(void)path;return NULL;}
uint16_t *cover_load_jpeg(const char *path){(void)path;return NULL;}
static void guards(void){
    for(unsigned i=0;i<32;i++){
        assert(top[400*240+i]==0xdead);assert(right[400*240+i]==0xdead);assert(bottom[320*240+i]==0xdead);
    }
}
int main(void){
    for(unsigned i=0;i<32;i++){right[400*240+i]=top[400*240+i]=bottom[320*240+i]=0xdead;}
    Game games[]={{"Test A.cue",0},{"Test B.cue",0},{"Test C.cue",0},{"Test D.cue",0},{"Test E.cue",0},{"Test F.cue",0}};
    menu_draw_bottom(false,"AUTO","VARIABLE",true);guards();
    assert(bottom[menu_fb_index(70,82)]!=0);
    assert(bottom[menu_fb_index(0,0)]==0);
    menu_draw_bottom(true,"AUTO","VARIABLE",true);guards();
    assert(bottom[menu_fb_index(100,0)]!=0);
    bool latch=false;
    assert(!menu_dev_chord(false,&latch));assert(menu_dev_chord(true,&latch));
    assert(!menu_dev_chord(true,&latch));assert(!menu_dev_chord(false,&latch));
    assert(menu_dev_chord(true,&latch));
    assert(re3_compat_name("Resident Evil 3 - Nemesis (USA).cue"));
    assert(re3_compat_name("BIOHAZARD 3.chd"));assert(re3_compat_name("RE3.cue"));
    assert(!re3_compat_name("Resident Evil 2.cue"));assert(!re3_compat_name("Dino Crisis.cue"));
    UiConfig cfg=ui_defaults();
    menu_draw_page(UI_HOME,&cfg,-1,false);
    uint16_t settings=bottom[menu_fb_index(70,82)];
    menu_draw_dev_selector(64,2,true);guards();
    assert(bottom[menu_fb_index(70,82)]==settings);
    menu_draw_game(&cfg,2,false,false,0,"",30);
    uint16_t before[320*240];memcpy(before,bottom,sizeof before);
    menu_draw_dev_game("DEV JIT PICA VID 30 EMU 60 D100%","ms CORE 10 VIDEO 2 AUDIO 1","Audio 100% buf 2048 cut 0");guards();
    for(unsigned x=0;x<320;x++)for(unsigned y=0;y<210;y++)assert(bottom[menu_fb_index(x,y)]==before[menu_fb_index(x,y)]);
    puts("DEV toggle, overlay bounds and RE3 name match PASS");
    for(unsigned lang=0;lang<2;lang++){
        cfg.english=lang;for(int page=UI_HOME;page<=UI_MAP;page++){menu_draw_page(page,&cfg,-1,false);guards();}
        for(int c=0;c<2;c++){
            menu_draw_game(&cfg,3,true,true,c,"OK",29.8);guards();
            for(unsigned j=0;j<GAME_BUTTON_COUNT;j++){
                UiRect b=menu_game_rect(j);
                assert(bottom[menu_fb_index(b.x,b.y)]!=0);
                assert(bottom[menu_fb_index(b.x+b.w-1,b.y+b.h-1)]!=0);
            }
            /* Gaps between the arrow buttons, selected slot, and state actions. */
            assert(bottom[menu_fb_index(47,20)]==0);
            assert(bottom[menu_fb_index(90,20)]==0);
            assert(bottom[menu_fb_index(134,20)]==0);
            assert(bottom[menu_fb_index(220,20)]==0);
        }
        menu_draw_exit(&cfg);guards();
        for(unsigned j=GAME_ACCEPT;j<=GAME_CANCEL;j++){
            UiRect b=menu_game_rect(j);assert(bottom[menu_fb_index(b.x,b.y)]!=0);
        }
        UiRect yes=menu_game_rect(GAME_ACCEPT),no=menu_game_rect(GAME_CANCEL);
        assert(bottom[menu_fb_index(yes.x,yes.y)]==bottom[menu_fb_index(no.x,no.y)]);
        assert(bottom[menu_fb_index(8,7)]==0); // game controls hidden
        menu_draw_game(&cfg,2,false,false,0,"",30);guards();
        menu_draw_fps(false,0);guards();
    }
    menu_set_language(false);
    for(unsigned n=2;n<=6;n++)for(unsigned a=0;a<n;a++)for(int delta=-1;delta<=1;delta+=2){
        unsigned b=menu_wrap(n,a,delta);
        menu_draw_top(games,n,a);unsigned prev=swaps;
        menu_animate(games,n,a,b,delta);guards();assert(swaps-prev==9);
        memcpy(last,top,sizeof last);
        menu_draw_top(games,n,b);guards();
        assert(!memcmp(last,top,sizeof last));
    }
    menu_release_covers();
    /* Distinct actual BIN art, using the same SD-relative lookup in host temp cwd. */
    assert(!mkdir("sdmc:",0700));assert(!mkdir("sdmc:/cover",0700));
    const char *paths[]={"sdmc:/cover/Test A.bin","sdmc:/cover/Test B.cue.bin","sdmc:/cover/Test C (USA).bin"};
    const uint16_t colors[]={0xf800,0x07e0,0x001f};
    for(unsigned i=0;i<3;i++){FILE *f=fopen(paths[i],"wb");assert(f);for(unsigned j=0;j<128*128;j++)assert(fwrite(&colors[i],2,1,f)==1);fclose(f);}
    for(unsigned i=0;i<3;i++){menu_draw_top(games,3,i);assert(top[menu_fb_index(200,100)]==colors[i]);guards();}
    slider=1;assert(menu_update_stereo());assert(menu_stereo_active());
    menu_draw_top(games,3,0);guards();
    assert(top[menu_fb_index(136+4,100)]!=colors[0]);
    assert(right[menu_fb_index(136+4,100)]==colors[0]);
    assert(top[menu_fb_index(136+120,100)]==colors[0]);
    assert(right[menu_fb_index(136+120,100)]!=colors[0]);
    menu_animate(games,3,0,1,1);memcpy(last,top,sizeof last);
    menu_draw_top(games,3,1);assert(!memcmp(last,top,sizeof last));guards();
    slider=0;assert(menu_update_stereo());assert(!menu_stereo_active());
    slider=1;assert(menu_update_stereo());menu_disable_stereo();assert(!menu_stereo_active());
    close_animation=true;unsigned before_close=swaps;
    menu_animate(games,3,0,1,1);assert(swaps==before_close);close_animation=false;
    puts("Stereo: eye separation, clipping, carousel, slider-off and APT cancellation PASS");
    assert(menu_cover_directory_scans()==6);
    menu_release_covers();for(unsigned i=0;i<3;i++)remove(paths[i]);
    Game many[64];char names[64][32],path[128];
    for(unsigned i=0;i<64;i++){
        snprintf(names[i],sizeof names[i],"Game %03u.cue",i);
        many[i]=(Game){names[i],0};
        snprintf(path,sizeof path,"sdmc:/cover/Game %03u.bin",i);
        FILE *f=fopen(path,"wb");assert(f);
        const uint16_t color=0x1000+i;
        for(unsigned j=0;j<128*128;j++)assert(fwrite(&color,2,1,f)==1);
        fclose(f);
    }
    for(unsigned i=0;i<64;i++){
        menu_draw_top(many,64,i);guards();
        assert(top[menu_fb_index(200,100)]==0x1000+i);
    }
    assert(menu_cover_directory_scans()==6);
    for(unsigned i=64;i>0;i--){
        menu_draw_top(many,64,i-1);guards();
        assert(top[menu_fb_index(200,100)]==0x1000+i-1);
    }
    assert(menu_cover_directory_scans()==6);
    // Returning to a recent cover should still use the decoded LRU image.
    remove("sdmc:/cover/Game 001.bin");
    menu_draw_top(many,64,1);assert(top[menu_fb_index(200,100)]==0x1001);
    // After game preparation the selected three nearby cached covers
    // and the index must survive, even if the image disappears from disk.
    unsigned scans=menu_cover_directory_scans();
    menu_prepare_game(64,1);
    menu_draw_top(many,64,1);assert(top[menu_fb_index(200,100)]==0x1001);
    assert(menu_cover_directory_scans()==scans);
    menu_draw_transition(false);guards();assert(bottom[menu_fb_index(35,85)]!=0);
    menu_draw_transition(true);guards();assert(bottom[menu_fb_index(35,85)]!=0);
    puts("Launch/return: retained visible covers, no repeated SD index scan, transition screen PASS");
    puts("64 games forward/back: 6 directory scans total, decoded LRU hit PASS");
    menu_release_covers();
    for(unsigned i=0;i<64;i++){snprintf(path,sizeof path,"sdmc:/cover/Game %03u.bin",i);remove(path);}
    rmdir("sdmc:/cover");rmdir("sdmc:");
    puts("Three separate covers from singular /cover, exact and normalized PASS");
    puts("RGB565: guard words intact, 9-step animations end at exact stationary image PASS");
}
