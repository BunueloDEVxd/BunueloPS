/* Host test: synthetic 2x1 PNG, not game content. */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <png.h>
#include "cover_pbp.h"
static void put32(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=x>>(8*i);}
int main(void){
    const uint8_t rgba[8]={255,0,0,255,0,255,0,255};
    png_image image;memset(&image,0,sizeof image);image.version=PNG_IMAGE_VERSION;
    image.width=2;image.height=1;image.format=PNG_FORMAT_RGBA;
    png_alloc_size_t bytes=0;assert(png_image_write_to_memory(&image,NULL,&bytes,0,rgba,0,NULL));
    uint8_t *png=malloc(bytes);assert(png);
    assert(png_image_write_to_memory(&image,png,&bytes,0,rgba,0,NULL));
    uint8_t hdr[40]={0,'P','B','P'};
    put32(hdr+8,40);put32(hdr+12,40);
    for(unsigned i=2;i<8;i++)put32(hdr+8+i*4,40+bytes);
    const char *path="/tmp/bunuelo-test-icon.pbp";
    FILE *f=fopen(path,"wb");assert(f);
    assert(fwrite(hdr,1,sizeof hdr,f)==sizeof hdr);assert(fwrite(png,1,bytes,f)==bytes);fclose(f);
    FILE *p=fopen("/tmp/bunuelo-test-icon.png","wb");assert(p);
    assert(fwrite(png,1,bytes,p)==bytes);fclose(p);free(png);
    uint16_t *decoded=cover_load_pbp(path);assert(decoded);
    assert(decoded[0]==0);assert(decoded[32*128]==0xf800);
    assert(decoded[95*128+127]==0x07e0);assert(decoded[96*128]==0);
    uint16_t *manual=cover_load_png("/tmp/bunuelo-test-icon.png");assert(manual);
    assert(!memcmp(manual,decoded,32768));free(manual);free(decoded);remove(path);
    remove("/tmp/bunuelo-test-icon.png");
    puts("PBP: actual synthetic PNG extracted, RGB565 colors and aspect ratio PASS");
}
