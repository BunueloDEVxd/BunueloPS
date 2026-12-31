/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
static uint16_t fb[SCREEN_W*SCREEN_H];
static uint16_t src[640*480];
static double seconds(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
int main(void){
 const unsigned widths[]={256,320,512};
 for(unsigned i=0;i<sizeof(src)/sizeof(*src);i++)src[i]=(uint16_t)(i*17u);
 for(unsigned n=0;n<3;n++){
    unsigned w=widths[n],h=240;const unsigned runs=2000;
    double t=seconds();
    for(unsigned i=0;i<runs;i++)assert(blit_psx(fb,src,w,h,w*2,RETRO_PIXEL_FORMAT_RGB565));
    double full=(seconds()-t)*1e6/runs;t=seconds();
    for(unsigned i=0;i<runs;i++)assert(blit_psx_half(fb,src,w,h,w*2,RETRO_PIXEL_FORMAT_RGB565));
    double half=(seconds()-t)*1e6/runs;
    printf("Host only %ux%u: full %.2f us half %.2f us ratio %.2fx\n",w,h,full,half,full/half);
 }
}
