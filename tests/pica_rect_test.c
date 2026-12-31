#include <assert.h>
#include <stdio.h>
#include "../third_party/pcsx_rearmed/plugins/gpu_unai/bunuelo_pica_rect.h"
int main(void) {
    BunueloPicaRect r[2]; unsigned x,y,w,h;
    assert(bunuelo_rect_decode(0x600000ff,0x0000fffc,0x00200010,0,0,0,0,1024,512,r));
    assert(r[0].x==0&&r[0].w==12&&r[0].h==32&&r[0].color==31);
    assert(bunuelo_rect_decode(0x60ff0000,0x00100008,0x00300020,0,0,0,0,1024,512,r+1));
    assert(r[1].color==0x7c00);
    assert(bunuelo_rect_bounds(r,2,&x,&y,&w,&h)&&x==0&&y==0&&w==40&&h==64);
    assert(!bunuelo_rect_decode(0x6000ff00,0x00000000,0x00000010,0,0,0,0,1024,512,r));
    r[0]=(BunueloPicaRect){0,0,257,32,0}; assert(!bunuelo_rect_bounds(r,1,&x,&y,&w,&h));
    r[0]=(BunueloPicaRect){1000,0,32,32,0}; assert(!bunuelo_rect_bounds(r,1,&x,&y,&w,&h));
    puts("PICA rectangle clip, color, bounds: PASS");
}
