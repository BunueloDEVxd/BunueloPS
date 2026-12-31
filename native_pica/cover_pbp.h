/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
static inline uint32_t pbp_le32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
/* Validate all eight standard PBP section offsets before reading ICON0.
 * 1 MiB cap prevents untrusted pack files from exhausting menu memory. */
static inline bool pbp_icon_span(const uint8_t h[40],uint64_t file_size,uint32_t *start,uint32_t *length){
    if(h[0]!=0||h[1]!='P'||h[2]!='B'||h[3]!='P'||file_size<40)return false;
    uint32_t previous=40;
    for(unsigned i=0;i<8;i++){
        uint32_t off=pbp_le32(h+8+4*i);
        if(off<previous||off>file_size)return false;
        previous=off;
    }
    uint32_t first=pbp_le32(h+12),end=pbp_le32(h+16);
    if(end-first<8||end-first>1024*1024)return false;
    *start=first;*length=end-first;return true;
}
uint16_t *cover_load_pbp(const char *path);
uint16_t *cover_load_png(const char *path);
uint16_t *cover_load_jpeg(const char *path);
