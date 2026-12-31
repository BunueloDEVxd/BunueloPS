#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jpeglib.h>
#include "cover_pbp.h"
int main(void){
    const char *path="/tmp/bunuelo-jpeg-test.jpg";
    struct jpeg_compress_struct c;struct jpeg_error_mgr e;
    c.err=jpeg_std_error(&e);jpeg_create_compress(&c);FILE *f=fopen(path,"wb");assert(f);
    jpeg_stdio_dest(&c,f);c.image_width=32;c.image_height=16;c.input_components=3;c.in_color_space=JCS_RGB;
    jpeg_set_defaults(&c);jpeg_set_quality(&c,95,TRUE);jpeg_start_compress(&c,TRUE);
    unsigned char rgb[96];for(int i=0;i<32;i++){rgb[i*3]=255;rgb[i*3+1]=0;rgb[i*3+2]=0;}
    while(c.next_scanline<c.image_height){JSAMPROW p=rgb;jpeg_write_scanlines(&c,&p,1);}
    jpeg_finish_compress(&c);jpeg_destroy_compress(&c);fclose(f);
    uint16_t *out=cover_load_jpeg(path);assert(out);assert(out[0]==0&&out[32*128]==0xf800&&out[96*128]==0);free(out);
    f=fopen(path,"wb");assert(f);fputs("broken JPEG",f);fclose(f);assert(!cover_load_jpeg(path));remove(path);
    puts("JPEG actual decode, aspect ratio, color, bad file PASS");
}
