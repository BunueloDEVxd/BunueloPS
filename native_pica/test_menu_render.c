#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "menu_ui.h"
#include "cover_pbp.h"
static uint16_t top[400*240+32],bottom[320*240+32],last[400*240];
static unsigned swaps;
uint8_t *gfxGetFramebuffer(int screen,int side,void *w,void *h){
    (void)side;(void)w;(void)h;return (uint8_t *)(screen==0?top:bottom);
}
void gfxFlushBuffers(void){}
void gfxScreenSwapBuffers(int screen,bool stereo){assert(screen==0&&!stereo);swaps++;}
void gspWaitForVBlank(void){}
uint16_t *cover_load_pbp(const char *path){(void)path;return NULL;}
uint16_t *cover_load_png(const char *path){(void)path;return NULL;}
uint16_t *cover_load_jpeg(const char *path){(void)path;return NULL;}
static void guards(void){
    for(unsigned i=0;i<32;i++){
        assert(top[400*240+i]==0xdead);assert(bottom[320*240+i]==0xdead);
    }
}
int main(void){
    for(unsigned i=0;i<32;i++){top[400*240+i]=bottom[320*240+i]=0xdead;}
    Game games[]={{"Test A.cue",0},{"Test B.cue",0},{"Test C.cue",0},{"Test D.cue",0},{"Test E.cue",0},{"Test F.cue",0}};
    menu_draw_bottom(false,"AUTO","VARIABLE",true);guards();
    assert(bottom[menu_fb_index(70,82)]!=0);
    assert(bottom[menu_fb_index(0,0)]==0);
    menu_draw_bottom(true,"AUTO","VARIABLE",true);guards();
    assert(bottom[menu_fb_index(100,0)]!=0);
    UiConfig cfg=ui_defaults();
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
    menu_release_covers();for(unsigned i=0;i<3;i++)remove(paths[i]);rmdir("sdmc:/cover");rmdir("sdmc:");
    puts("Three separate covers from singular /cover, exact and normalized PASS");
    puts("RGB565: guard words intact, 9-step animations end at exact stationary image PASS");
}
