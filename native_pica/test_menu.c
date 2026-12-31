#include <assert.h>
#include <stdio.h>
#include "menu_ui.h"
int main(void){
    for(unsigned n=0;n<=256;n++){
        for(unsigned sel=0;sel<(n?n:1);sel++){
            int slots[5];menu_slots(n,sel,slots);
            assert(slots[0]==(n?(int)sel:-1));
            unsigned visible=0;
            for(unsigned i=0;i<5;i++)if(slots[i]>=0){
                assert(slots[i]<(int)n);visible++;
                for(unsigned j=0;j<i;j++)assert(slots[i]!=slots[j]);
            }
            assert(visible==(n<5?n:5));
            if(n){assert(menu_wrap(n,sel,1)==(sel+1)%n);assert(menu_wrap(n,sel,-1)==(sel+n-1)%n);}
        }
    }
    assert(menu_fb_index(0,0)==239);assert(menu_fb_index(399,239)==399*240);
    assert(menu_hit(70,82,70,82,180,60));assert(menu_hit(249,141,70,82,180,60));
    assert(!menu_hit(250,141,70,82,180,60));assert(!menu_hit(70,142,70,82,180,60));
    for(unsigned t=0;t<=256;t++){
        assert(menu_lerp(0,100,t)>=0 && menu_lerp(0,100,t)<=100);
        assert(menu_lerp(100,0,t)>=0 && menu_lerp(100,0,t)<=100);
        if(t)assert(menu_lerp(0,100,t)>=menu_lerp(0,100,t-1));
    }
    assert(menu_lerp(-40,136,0)==-40&&menu_lerp(-40,136,256)==136);
    for(unsigned i=0;i<GAME_RECT_COUNT;i++){
        UiRect a=menu_game_rect(i);
        assert(a.x>=2&&a.y>=2&&a.x+a.w+2<=320&&a.y+a.h+2<=240);
        assert(menu_game_hit(a.x,a.y,i));assert(menu_game_hit(a.x+a.w-1,a.y+a.h-1,i));
        assert(!menu_game_hit(a.x+a.w,a.y,i));
        if(i<GAME_BUTTON_COUNT)assert(a.y+a.h+2<89);
        for(unsigned j=i+1;j<GAME_RECT_COUNT;j++){
            UiRect b=menu_game_rect(j);
            assert(a.x+a.w+4<=b.x||b.x+b.w+4<=a.x||a.y+a.h+4<=b.y||b.y+b.h+4<=a.y);
        }
    }
    /* 60 emulated frames, only 30 submitted images: the HUD must read 30. */
    assert(menu_visual_fps(130,100,1000)==30);
    assert(menu_visual_fps(100,100,1000)==0);
    assert(menu_visual_fps(160,100,2000)==30);
    assert(menu_visual_fps(100,100,0)==0);
    puts("game: control and 2px glow separation, modal hitboxes, video FPS PASS");
    puts("menu: wrap, unique covers, rotated framebuffer and touch boundaries PASS");
}
