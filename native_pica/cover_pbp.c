/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "cover_pbp.h"
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint16_t *decode_png(const uint8_t *packed,size_t length){
    uint8_t *rgba=NULL;uint16_t *out=NULL;
    png_image image;memset(&image,0,sizeof image);image.version=PNG_IMAGE_VERSION;
    if(length<8||png_sig_cmp(packed,0,8)||!png_image_begin_read_from_memory(&image,packed,length))goto done;
    if(!image.width||!image.height||image.width>1024||image.height>1024)goto done;
    image.format=PNG_FORMAT_RGBA;rgba=malloc(PNG_IMAGE_SIZE(image));
    if(!rgba||!png_image_finish_read(&image,NULL,rgba,0,NULL))goto done;
    out=calloc(128*128,sizeof *out);if(!out)goto done;
    unsigned w=128,hgt=128;
    if(image.width>image.height)hgt=128*image.height/image.width;
    else w=128*image.width/image.height;
    if(!w)w=1;
    if(!hgt)hgt=1;
    for(unsigned y=0;y<hgt;y++)for(unsigned x=0;x<w;x++){
        const uint8_t *p=rgba+4*((y*image.height/hgt)*image.width+x*image.width/w);
        unsigned a=p[3],r=p[0]*a/255,g=p[1]*a/255,b=p[2]*a/255;
        out[((128-hgt)/2+y)*128+(128-w)/2+x]=(r>>3)<<11|(g>>2)<<5|(b>>3);
    }
done:
    png_image_free(&image);free(rgba);return out;
}
uint16_t *cover_load_pbp(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    uint8_t h[40],*packed=NULL;uint16_t *out=NULL;
    uint32_t offset,length;
    if(fread(h,1,sizeof h,f)!=sizeof h||fseeko(f,0,SEEK_END))goto done;
    off_t size=ftello(f);
    if(size<0||!pbp_icon_span(h,(uint64_t)size,&offset,&length)||fseeko(f,offset,SEEK_SET))goto done;
    packed=malloc(length);if(!packed||fread(packed,1,length,f)!=length)goto done;
    out=decode_png(packed,length);
done:
    free(packed);fclose(f);return out;
}
uint16_t *cover_load_png(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    uint16_t *out=NULL;uint8_t *packed=NULL;
    if(fseeko(f,0,SEEK_END))goto done;
    off_t size=ftello(f);
    if(size<8||size>2*1024*1024||fseeko(f,0,SEEK_SET))goto done;
    packed=malloc((size_t)size);
    if(packed&&fread(packed,1,(size_t)size,f)==(size_t)size)out=decode_png(packed,(size_t)size);
done:
    free(packed);fclose(f);return out;
}

#include <setjmp.h>
#include <jpeglib.h>
typedef struct { struct jpeg_error_mgr base; jmp_buf jump; } CoverJpegError;
static void cover_jpeg_error(j_common_ptr c){longjmp(((CoverJpegError*)c->err)->jump,1);}
uint16_t *cover_load_jpeg(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)||ftell(f)>2*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    struct jpeg_decompress_struct *c=calloc(1,sizeof *c);if(!c){fclose(f);return NULL;}
    CoverJpegError err;volatile bool created=false;uint16_t *volatile pixels=NULL;uint8_t *volatile row=NULL;
    c->err=jpeg_std_error(&err.base);err.base.error_exit=cover_jpeg_error;
    if(setjmp(err.jump)){free((void*)pixels);pixels=NULL;goto end;}
    jpeg_create_decompress(c);created=true;jpeg_stdio_src(c,f);jpeg_read_header(c,TRUE);
    if(!c->image_width||!c->image_height||c->image_width>4096||c->image_height>4096)goto end;
    c->out_color_space=JCS_RGB;c->scale_num=1;c->scale_denom=1;
    while(c->scale_denom<8 && (c->image_width/c->scale_denom>512||c->image_height/c->scale_denom>512))c->scale_denom*=2;
    jpeg_start_decompress(c);
    unsigned w=c->output_width,h=c->output_height;
    if(!w||!h||w>4096||h>4096||c->output_components!=3)goto end;
    pixels=calloc(128*128,2);row=malloc(w*3);if(!pixels||!row){free((void*)pixels);pixels=NULL;goto end;}
    unsigned dw=w>=h?128:(w*128/h),dh=h>=w?128:(h*128/w);if(!dw)dw=1;if(!dh)dh=1;
    unsigned next=0;
    for(unsigned y=0;y<h;y++){
        JSAMPROW rp=(uint8_t*)row;jpeg_read_scanlines(c,&rp,1);
        while(next<dh&&next*h/dh==y){
            for(unsigned x=0;x<dw;x++){unsigned i=x*w/dw*3;pixels[((128-dh)/2+next)*128+(128-dw)/2+x]=(uint16_t)(((row[i]>>3)<<11)|((row[i+1]>>2)<<5)|(row[i+2]>>3));}next++;
        }
    }
    jpeg_finish_decompress(c);
end:
    free((void*)row);if(created)jpeg_destroy_decompress(c);free(c);fclose(f);return (uint16_t*)pixels;
}
