/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PICA_RECT_H
#define BUNUELO_PICA_RECT_H
#include <stdint.h>
#include <stdbool.h>
#define BUNUELO_PICA_SIDE 256
#define BUNUELO_PICA_MAX_RECTS 32
typedef struct { uint16_t x,y,w,h,color; } BunueloPicaRect;
typedef bool (*BunueloPicaRects)(uint16_t *vram,const BunueloPicaRect *rects,unsigned count);
static inline int bunuelo_sign11(int x) { return ((x+1024)&2047)-1024; }
// Same clipped coordinates and 15-bit color as gpuDrawT. The bounds are exclusive.
static inline bool bunuelo_rect_decode(uint32_t color,uint32_t xy,uint32_t wh,int ox,int oy,
    int xmin,int ymin,int xmax,int ymax,BunueloPicaRect *out){
    int x=bunuelo_sign11((int16_t)xy+ox),y=bunuelo_sign11((int16_t)(xy>>16)+oy);
    int x1=x+(int)(wh&1023),y1=y+(int)((wh>>16)&511);
    if(x<xmin)x=xmin;
    if(y<ymin)y=ymin;
    if(x1>xmax)x1=xmax;
    if(y1>ymax)y1=ymax;
    if(x<0||y<0||x1>1024||y1>512||x1<=x||y1<=y)return false;
    *out=(BunueloPicaRect){(uint16_t)x,(uint16_t)y,(uint16_t)(x1-x),(uint16_t)(y1-y),
        (uint16_t)(((color&0xf80000)>>9)|((color&0xf800)>>6)|((color&0xf8)>>3))};
    return true;
}
static inline bool bunuelo_rect_bounds(const BunueloPicaRect *r,unsigned n,unsigned *x,unsigned *y,unsigned *w,unsigned *h){
    if(!n||n>BUNUELO_PICA_MAX_RECTS)return false;
    unsigned x0=1024,y0=512,x1=0,y1=0;
    for(unsigned i=0;i<n;i++){
        unsigned right=r[i].x+r[i].w,bottom=r[i].y+r[i].h;
        if(!r[i].w||!r[i].h||right>1024||bottom>512||r[i].color>=0x8000)return false;
        if(r[i].x<x0)x0=r[i].x;
        if(r[i].y<y0)y0=r[i].y;
        if(right>x1)x1=right;
        if(bottom>y1)y1=bottom;
    }
    *x=x0;*y=y0;*w=x1-x0;*h=y1-y0;
    return *w<=BUNUELO_PICA_SIDE&&*h<=BUNUELO_PICA_SIDE;
}
#endif
