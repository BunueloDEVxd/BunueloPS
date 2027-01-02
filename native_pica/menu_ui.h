/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_MENU_UI_H
#define BUNUELO_MENU_UI_H
#include <stdbool.h>
#include <stdint.h>
#include "ui_config.h"
#define BUNUELO_VERSION "1.2"
typedef struct { char *name; bool old; } Game;
bool menu_update_stereo(void);
void menu_disable_stereo(void);
bool menu_stereo_active(void);
void menu_draw_top(const Game *games,unsigned count,unsigned selected);
void menu_animate(const Game *games,unsigned count,unsigned previous,unsigned selected,int direction);
void menu_draw_bottom(bool settings,const char *frameskip,const char *audio,bool bios);
void menu_release_covers(void);
void menu_prepare_game(unsigned count,unsigned selected);
void menu_draw_transition(bool closing);
unsigned menu_cover_directory_scans(void);
enum { UI_HOME, UI_SETTINGS, UI_AUDIO, UI_MAP, UI_GAME };
void menu_set_language(bool english);
void menu_draw_page(int page,const UiConfig *c,int mapping,bool in_game);
void menu_draw_game(const UiConfig *c,unsigned slot,bool paused,bool swapped,int confirm,const char *status,double fps);
void menu_draw_fps(bool visible,double fps);
void menu_draw_dev_selector(unsigned count,unsigned scans,bool stereo);
void menu_draw_dev_game(const char *line1,const char *line2,const char *line3);
static inline bool menu_dev_chord(bool all_held,bool *latched){
    bool toggle=all_held&&!*latched;
    *latched=all_held;
    return toggle;
}
void menu_draw_exit(const UiConfig *c);
typedef struct { unsigned x,y,w,h; } UiRect;
enum { GAME_PREV,GAME_SLOT,GAME_NEXT,GAME_SAVE,GAME_LOAD,GAME_PAUSE,GAME_SETTINGS,GAME_EXIT,
       GAME_BUTTON_COUNT, GAME_ACCEPT=GAME_BUTTON_COUNT,GAME_CANCEL,GAME_RECT_COUNT };
/* Shared geometry: touch hitboxes match the actual artwork. */
static inline UiRect menu_game_rect(unsigned id){
    static const UiRect boxes[GAME_RECT_COUNT]={
        {8,7,35,33},{51,7,35,33},{94,7,35,33},{140,7,76,33},{225,7,87,33},
        {8,48,121,33},{140,48,122,33},{276,48,36,33},
        {36,140,116,44},{168,140,116,44}
    };
    return boxes[id];
}
/* Host-testable selection and rotated framebuffer addressing. */
static inline unsigned menu_wrap(unsigned count,unsigned selected,int delta) {
    if(!count)return 0;
    int n=((int)selected+delta)%(int)count;
    return (unsigned)(n<0?n+(int)count:n);
}
static inline void menu_slots(unsigned count,unsigned selected,int out[5]) {
    /* Center, nearest left/right, then distant left/right. No duplicate art. */
    static const int delta[5]={0,-1,1,-2,2};
    for(unsigned i=0;i<5;i++){
        out[i]=-1;
        if(!count)continue;
        int candidate=menu_wrap(count,selected,delta[i]);
        bool seen=false;
        for(unsigned j=0;j<i;j++)if(out[j]==candidate)seen=true;
        if(!seen)out[i]=candidate;
    }
}
/* Smoothstep interpolation in fixed point (0..256). */
static inline int menu_lerp(int a,int b,unsigned t){
    if(t>=256)return b;
    unsigned e=(t*t*(768-2*t)+32768)>>16;
    return a+(b-a)*(int)e/256;
}
static inline unsigned menu_fb_index(unsigned x,unsigned y) {return x*240+239-y;}
static inline bool menu_hit(unsigned x,unsigned y,unsigned bx,unsigned by,unsigned w,unsigned h){
    return x>=bx&&y>=by&&x-bx<w&&y-by<h;
}
static inline bool menu_game_hit(unsigned x,unsigned y,unsigned id){
    UiRect r=menu_game_rect(id);
    return menu_hit(x,y,r.x,r.y,r.w,r.h);
}
static inline double menu_visual_fps(unsigned images,unsigned previous,uint64_t elapsed_ms){
    return elapsed_ms ? (images-previous)*1000.0/elapsed_ms : 0;
}
#endif
