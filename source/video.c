/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "video.h"
#include <string.h>

static uint32_t paired_blits,other_blits;
void blit_psx_stats_take(uint32_t out[2]){out[0]=paired_blits;out[1]=other_blits;paired_blits=other_blits=0;}

// Pixels are stored bottom-to-top on the 3DS top screen.
static inline uint32_t pair565(uint16_t top,uint16_t bottom){
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return ((uint32_t)top<<16)|bottom;
#else
    return ((uint32_t)bottom<<16)|top;
#endif
}
static inline void column8(uint16_t *out,uint16_t *dup,const uint8_t *r,size_t pitch){
    uint16_t a,b,c,d,e,f,g,h;
    memcpy(&a,__builtin_assume_aligned(r,2),2);
    memcpy(&b,__builtin_assume_aligned(r+pitch,2),2);
    memcpy(&c,__builtin_assume_aligned(r+2*pitch,2),2);
    memcpy(&d,__builtin_assume_aligned(r+3*pitch,2),2);
    memcpy(&e,__builtin_assume_aligned(r+4*pitch,2),2);
    memcpy(&f,__builtin_assume_aligned(r+5*pitch,2),2);
    memcpy(&g,__builtin_assume_aligned(r+6*pitch,2),2);
    memcpy(&h,__builtin_assume_aligned(r+7*pitch,2),2);
    const uint32_t packed[4]={pair565(g,h),pair565(e,f),pair565(c,d),pair565(a,b)};
    memcpy(__builtin_assume_aligned(out,4),packed,sizeof packed);
    if(dup)memcpy(__builtin_assume_aligned(dup,4),packed,sizeof packed);
}

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
// Read two adjacent source pixels per aligned 32-bit load, then transpose
// four rows into two columns of the rotated 3DS framebuffer. Keep the
// duplicate column for 256 -> 320 scaling exact, not interpolated.
static inline void columns2x4(uint16_t *out0,uint16_t *out1,uint16_t *dup,
                              const uint8_t *r,size_t pitch){
    uint32_t a,b,c,d;
    memcpy(&a,__builtin_assume_aligned(r,4),4);
    memcpy(&b,__builtin_assume_aligned(r+pitch,4),4);
    memcpy(&c,__builtin_assume_aligned(r+2*pitch,4),4);
    memcpy(&d,__builtin_assume_aligned(r+3*pitch,4),4);
    uint32_t even[2]={(c<<16)|(d&0xffffu),(a<<16)|(b&0xffffu)};
    uint32_t odd[2]={(c&0xffff0000u)|(d>>16),(a&0xffff0000u)|(b>>16)};
    memcpy(__builtin_assume_aligned(out0,4),even,8);
    memcpy(__builtin_assume_aligned(out1,4),odd,8);
    if(dup)memcpy(__builtin_assume_aligned(dup,4),even,8);
}
static inline void columns2x8(uint16_t *out0,uint16_t *out1,uint16_t *dup,
                              const uint8_t *r,size_t pitch){
    columns2x4(out0+4,out1+4,dup?dup+4:NULL,r,pitch);
    columns2x4(out0,out1,dup,r+4*pitch,pitch);
}
#endif

static bool blit_psx_impl(uint16_t *dst,const void *src,unsigned w,unsigned h,size_t pitch,
              enum retro_pixel_format fmt,bool clear_borders) {
    unsigned bpp=fmt==RETRO_PIXEL_FORMAT_XRGB8888?4:2;
    if(!dst||!src||!w||!h||w>2048||h>2048||pitch<w*bpp||pitch>8192||
       (fmt!=RETRO_PIXEL_FORMAT_XRGB8888&&fmt!=RETRO_PIXEL_FORMAT_RGB565&&fmt!=RETRO_PIXEL_FORMAT_0RGB1555))return false;
    const unsigned dw=320,dh=240,ox=40;
    // Rotated framebuffer: contiguous black bars; image fills every other pixel.
    if(clear_borders){
        memset(dst,0,ox*SCREEN_H*sizeof(*dst));
        memset(dst+(ox+dw)*SCREEN_H,0,ox*SCREEN_H*sizeof(*dst));
    }
    // Common NTSC modes: exact vertical sampling and fixed horizontal
    // mapping. Four source columns -> five output columns at 256px.
    // The repeated column is copied once instead of re-reading eight pixels.
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if(fmt==RETRO_PIXEL_FORMAT_RGB565 && h==240 && (w==256||w==320) &&
       !((uintptr_t)src&3) && !(pitch&3) && !((uintptr_t)dst&3)){
        for(unsigned y=0;y<240;y+=8){
            const uint8_t *row=(const uint8_t*)src+y*pitch;
            uint16_t *out=dst+ox*SCREEN_H+SCREEN_H-y-8;
            if(w==256){
                for(unsigned x=0;x<256;x+=4,out+=5*SCREEN_H){
                    columns2x8(out,out+2*SCREEN_H,out+SCREEN_H,row+x*2,pitch);
                    columns2x8(out+3*SCREEN_H,out+4*SCREEN_H,NULL,row+x*2+4,pitch);
                }
            }else{
                for(unsigned x=0;x<320;x+=2,out+=2*SCREEN_H)
                    columns2x8(out,out+SCREEN_H,NULL,row+x*2,pitch);
            }
        }
        paired_blits++;
        return true;
    }
#endif
    other_blits++;
    if(fmt==RETRO_PIXEL_FORMAT_RGB565 && h==240 && (w==256||w==320) &&
       !((uintptr_t)src&1) && !(pitch&1) && !((uintptr_t)dst&3)){
        for(unsigned y=0;y<240;y+=8){
            const uint8_t *row=(const uint8_t*)src+y*pitch;
            uint16_t *out=dst+ox*SCREEN_H+SCREEN_H-y-8;
            if(w==256){
                for(unsigned x=0;x<256;x+=4,out+=5*SCREEN_H){
                    column8(out,out+SCREEN_H,row+x*2,pitch);
                    column8(out+2*SCREEN_H,NULL,row+(x+1)*2,pitch);
                    column8(out+3*SCREEN_H,NULL,row+(x+2)*2,pitch);
                    column8(out+4*SCREEN_H,NULL,row+(x+3)*2,pitch);
                }
            }else{
                for(unsigned x=0;x<320;x++,out+=SCREEN_H)
                    column8(out,NULL,row+x*2,pitch);
            }
        }
        return true;
    }
    // Emulation presents one framebuffer from a single thread. Reuse scaling
    // offsets until the source geometry/stride changes.
    static size_t rows[240],cols[320],last_pitch;
    static unsigned last_w,last_h,last_bpp;
    if(last_h!=h||last_pitch!=pitch){
        for(unsigned y=0;y<dh;y++)rows[y]=(size_t)(y*h/dh)*pitch;
        last_h=h;last_pitch=pitch;
    }
    if(last_w!=w||last_bpp!=bpp){
        for(unsigned x=0;x<dw;x++)cols[x]=(size_t)(x*w/dw)*bpp;
        last_w=w;last_bpp=bpp;
    }
    // ARM11 can write two vertically adjacent RGB565 pixels in one aligned
    // word. Keep four source rows hot and bypass the intermediate tile.
    // Byte-safe fallback below handles odd pitches and unaligned inputs.
    if(fmt==RETRO_PIXEL_FORMAT_RGB565 && !((uintptr_t)src&1) &&
       !(pitch&1) && !((uintptr_t)dst&3)){
        for(unsigned ty=0;ty<dh;ty+=8){
          for(unsigned tx=0;tx<dw;tx+=8){
           for(unsigned y=ty;y<ty+8;y+=4){
            const uint8_t *r0=(const uint8_t*)src+rows[y];
            const uint8_t *r1=(const uint8_t*)src+rows[y+1];
            const uint8_t *r2=(const uint8_t*)src+rows[y+2];
            const uint8_t *r3=(const uint8_t*)src+rows[y+3];
            uint16_t *out=dst+(ox+tx)*SCREEN_H+SCREEN_H-y-4;
            for(unsigned x=tx;x<tx+8;x++,out+=SCREEN_H){
                size_t off=cols[x];
                uint16_t a,b,c,d;
                memcpy(&a,__builtin_assume_aligned(r0+off,2),2);
                memcpy(&b,__builtin_assume_aligned(r1+off,2),2);
                memcpy(&c,__builtin_assume_aligned(r2+off,2),2);
                memcpy(&d,__builtin_assume_aligned(r3+off,2),2);
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
                uint32_t lo=((uint32_t)c<<16)|d,hi=((uint32_t)a<<16)|b;
#else
                uint32_t lo=((uint32_t)d<<16)|c,hi=((uint32_t)b<<16)|a;
#endif
                memcpy(__builtin_assume_aligned(out,4),&lo,4);
                memcpy(__builtin_assume_aligned(out+2,4),&hi,4);
            }
        }
          }
         }
        return true;
    }
    // Traverse small tiles to keep source and rotated destination cache lines hot.
    if(fmt==RETRO_PIXEL_FORMAT_RGB565){
        for(unsigned ty=0;ty<dh;ty+=8){
            for(unsigned tx=0;tx<dw;tx+=8){
                uint16_t tile[8][8];
                for(unsigned y=0;y<8;y++){
                    const uint8_t *row=(const uint8_t*)src+rows[ty+y];
                    for(unsigned x=0;x<8;x++)memcpy(&tile[y][x],row+cols[tx+x],2);
                }
                for(unsigned x=0;x<8;x++){
                    uint16_t *out=dst+(tx+x+ox)*SCREEN_H+SCREEN_H-1-ty;
                    for(unsigned y=0;y<8;y++)*out--=tile[y][x];
                }
            }
        }
        return true;
    }
    for(unsigned x=0;x<dw;x++){
        const uint8_t *base=(const uint8_t*)src+cols[x];
        uint16_t *out=dst+(x+ox)*SCREEN_H+SCREEN_H-1;
        if(fmt==RETRO_PIXEL_FORMAT_0RGB1555){
            for(unsigned y=0;y<dh;y++){uint16_t v;memcpy(&v,base+rows[y],2);
                *out--=(uint16_t)(((v&0x7fe0)<<1)|((v&0x0200)>>4)|(v&31));}
        }else{
            for(unsigned y=0;y<dh;y++){uint32_t c;memcpy(&c,base+rows[y],4);
                *out--=(uint16_t)(((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&31));}
        }
    }
    return true;
}

// Public, stateless copy retains the original contract for arbitrary buffers.
bool blit_psx(uint16_t *dst,const void *src,unsigned w,unsigned h,size_t pitch,
              enum retro_pixel_format fmt){
    return blit_psx_impl(dst,src,w,h,pitch,fmt,true);
}
void blit_page_reset(BlitPageCache *cache){if(cache)memset(cache,0,sizeof(*cache));}
// Only use this form when the caller owns the screen and invalidates on
// lifecycle/format changes. The active picture is still copied in full.
bool blit_psx_cached(BlitPageCache *cache,uint16_t *dst,const void *src,
                     unsigned w,unsigned h,size_t pitch,enum retro_pixel_format fmt,
                     bool *full_flush){
    bool known=cache&&dst&&(cache->pages[0]==dst||cache->pages[1]==dst);
    if(full_flush)*full_flush=true;
    if(!blit_psx_impl(dst,src,w,h,pitch,fmt,!known))return false;
    if(cache&&!known){cache->pages[cache->next]=dst;cache->next^=1u;}
    if(full_flush)*full_flush=!known;
    return true;
}

// Quarter the number of sampled source pixels. Four output pixels per
// sample, with the same rotated framebuffer and 4:3 view as full quality.
bool blit_psx_half(uint16_t *dst,const void *src,unsigned w,unsigned h,size_t pitch,
                   enum retro_pixel_format fmt){
    if(!dst||!src||!w||!h||w>2048||h>2048||pitch<w*2||pitch>8192||
       fmt!=RETRO_PIXEL_FORMAT_RGB565||((uintptr_t)dst&3))return false;
    static size_t rows[120],cols[160],last_pitch;
    static unsigned last_w,last_h;
    if(last_h!=h||last_pitch!=pitch){
        for(unsigned y=0;y<120;y++)rows[y]=(size_t)(y*h/120)*pitch;
        last_h=h;last_pitch=pitch;
    }
    if(last_w!=w){
        for(unsigned x=0;x<160;x++)cols[x]=(size_t)(x*w/160)*2;
        last_w=w;
    }
    memset(dst,0,40*SCREEN_H*sizeof(*dst));
    memset(dst+360*SCREEN_H,0,40*SCREEN_H*sizeof(*dst));
    for(unsigned y=0;y<120;y+=4){
        const uint8_t *r[4];
        for(unsigned j=0;j<4;j++)r[j]=(const uint8_t*)src+rows[y+j];
        uint16_t *out=dst+40*SCREEN_H+SCREEN_H-2*y-8;
        for(unsigned x=0;x<160;x++,out+=2*SCREEN_H){
            uint32_t packed[4];
            for(unsigned j=0;j<4;j++){
                uint16_t v;memcpy(&v,r[j]+cols[x],2);
                packed[3-j]=(uint32_t)v|((uint32_t)v<<16);
            }
            memcpy(__builtin_assume_aligned(out,4),packed,16);
            memcpy(__builtin_assume_aligned(out+SCREEN_H,4),packed,16);
        }
    }
    return true;
}
