/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "video.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint16_t fb[SCREEN_W*SCREEN_H];
static unsigned seed=12345;
static unsigned rng(void){seed=seed*1664525u+1013904223u;return seed;}
int main(void){
    unsigned streak=0;
    assert(!presentation_skip(true,true,false,&streak));
    assert(!presentation_skip(true,false,true,&streak));
    assert(presentation_skip(true,true,true,&streak));
    assert(!presentation_skip(true,true,true,&streak));
    assert(presentation_skip(true,true,true,&streak));
    assert(!presentation_skip(false,true,true,&streak));
    assert(presentation_skip(true,true,true,&streak));
    assert(!presentation_skip(true,false,true,&streak));
    puts("Presentation policy: first image, geometry, maximum consecutive drops passed");
    unsigned n=0,expected_paired=0;
    uint32_t stats[2];blit_psx_stats_take(stats);
    for(unsigned f=0;f<3;f++){
        enum retro_pixel_format fmt=(enum retro_pixel_format)f;
        unsigned bpp=fmt==RETRO_PIXEL_FORMAT_XRGB8888?4:2;
        for(unsigned i=0;i<48;i++){
            unsigned w=i<8?(i<4?256:320):1+(rng()%641),h=i<8?240:1+(rng()%481);
            size_t pitch=w*bpp+(i<8?(i%4)*2:rng()%17);
            uint8_t *raw=malloc(pitch*h+1);assert(raw);
            uint8_t *src=raw+(i<8?0:i%2);
            for(size_t j=0;j<pitch*h;j++)src[j]=(uint8_t)(rng()>>24);
            memset(fb,0xff,sizeof(fb));assert(blit_psx(fb,src,w,h,pitch,fmt));
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            if(fmt==RETRO_PIXEL_FORMAT_RGB565&&h==240&&(w==256||w==320)&&
               !((uintptr_t)src&3)&&!(pitch&3)&&!((uintptr_t)fb&3))expected_paired++;
#endif
            for(unsigned x=0;x<400;x++)for(unsigned y=0;y<240;y++){
                uint16_t expected=0;
                if(x>=40&&x<360){
                    const uint8_t *p=src+(y*h/240)*pitch+((x-40)*w/320)*bpp;
                    if(fmt==RETRO_PIXEL_FORMAT_XRGB8888){
                        uint32_t c;memcpy(&c,p,4);
                        expected=((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&31);
                    }else{
                        uint16_t c;memcpy(&c,p,2);
                        expected=fmt==RETRO_PIXEL_FORMAT_RGB565?c:((c&0x7fe0)<<1)|((c&0x0200)>>4)|(c&31);
                    }
                }
                assert(fb[x*240+239-y]==expected);
            }
            if(fmt==RETRO_PIXEL_FORMAT_RGB565){
                memset(fb,0xff,sizeof(fb));
                assert(blit_psx_half(fb,src,w,h,pitch,fmt));
                for(unsigned x=0;x<400;x++)for(unsigned y=0;y<240;y++){
                    uint16_t expected=0;
                    if(x>=40&&x<360)
                        memcpy(&expected,src+((y/2)*h/120)*pitch+(((x-40)/2)*w/160)*2,2);
                    assert(fb[x*240+239-y]==expected);
                }
            }else assert(!blit_psx_half(fb,src,w,h,pitch,fmt));
            free(raw);n++;
        }
    }
    blit_psx_stats_take(stats);assert(stats[0]==expected_paired&&stats[1]==n-expected_paired);
    printf("Paired blit dispatch: %u, fallback: %u\n",stats[0],stats[1]);
    // Compare the retained borders against stateless output over alternating
    // double-buffer pages, input changes, invalid input and explicit reset.
    static uint16_t pages[3][SCREEN_W*SCREEN_H],reference[SCREEN_W*SCREEN_H];
    static uint16_t pixels[320*240];
    BlitPageCache cache={0};
    memset(pages,0xff,sizeof(pages));
    for(unsigned i=0;i<7;i++){
        unsigned page=i<4?i%2:i==4?2:i==5?0:1;
        for(unsigned j=0;j<320*240;j++)pixels[j]=(uint16_t)rng();
        bool full=false;
        unsigned w=i%2?256:320;
        assert(blit_psx(reference,pixels,w,240,640,RETRO_PIXEL_FORMAT_RGB565));
        assert(blit_psx_cached(&cache,pages[page],pixels,w,240,640,RETRO_PIXEL_FORMAT_RGB565,&full));
        assert(full==(i<2||i>=4));
        assert(!memcmp(reference,pages[page],sizeof(reference)));
    }
    bool full=false;
    assert(!blit_psx_cached(&cache,pages[0],NULL,320,240,640,RETRO_PIXEL_FORMAT_RGB565,&full)&&full);
    blit_page_reset(&cache);
    memset(pages[0],0xff,sizeof(pages[0]));
    assert(blit_psx_cached(&cache,pages[0],pixels,320,240,640,RETRO_PIXEL_FORMAT_RGB565,&full)&&full);
    assert(blit_psx(reference,pixels,320,240,640,RETRO_PIXEL_FORMAT_RGB565));
    assert(!memcmp(reference,pages[0],sizeof(reference)));
    puts("Retained borders: alternating pages, eviction, invalid input, lifecycle reset, exact pixels");
    printf("Pixel exact: %u cases, all formats and unaligned pitches; 48 reduced output cases\n",n);
    return 0;
}
