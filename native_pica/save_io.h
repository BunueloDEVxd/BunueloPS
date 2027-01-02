/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <zlib.h>
#define SAVE_PATH_CAP 1100
/* No overwriting arbitrary data when a read fails. Read a complete file
 * before copying it into emulated memory. */
static inline bool save_exists(const char *path){
    struct stat st;return stat(path,&st)==0;
}
static inline bool save_read_exact(const char *path,void *data,size_t n){
    FILE *f=fopen(path,"rb");if(!f)return false;
    bool ok=fread(data,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);return ok;
}
static inline bool save_asset_exists(const char *path){
    char bak[SAVE_PATH_CAP];if(snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return true;
    return save_exists(path)||save_exists(bak);
}
/* Keep a previous version across failed replacements. Never truncate the
 * target before a fully written temporary file is closed. */
static inline bool save_write_atomic(const char *path,const void *hdr,size_t hn,const void *data,size_t n){
    char tmp[SAVE_PATH_CAP],bak[SAVE_PATH_CAP];
    if(snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp||snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return false;
    FILE *f=fopen(tmp,"wb");if(!f)return false;
    bool ok=(!hn||fwrite(hdr,1,hn,f)==hn)&&fwrite(data,1,n,f)==n;
    if(fflush(f))ok=false;
    if(fclose(f))ok=false;
    if(!ok){remove(tmp);return false;}
    bool had=save_exists(path);
    if(had){remove(bak);if(rename(path,bak)){remove(tmp);return false;}}
    if(rename(tmp,path)){if(had)rename(bak,path);remove(tmp);return false;}
    return true;
}
static inline bool save_state_path(char *out,size_t cap,const char *card,unsigned slot){
    if(slot<1||slot>3)return false;
    int n=snprintf(out,cap,"%s.slot%u.state",card,slot);
    return n>=0&&(size_t)n<cap;
}
static inline bool save_state_read(const char *path,void *data,size_t n){
    FILE *f=fopen(path,"rb");if(!f)return false;
    uint32_t h[4];bool ok=fread(h,sizeof h,1,f)==1&&h[0]==0x53504e42&&h[1]==1&&h[2]==n&&
        fread(data,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f)&&h[3]==crc32(0,data,n);
    fclose(f);return ok;
}
static inline bool save_state_write(const char *path,const void *data,size_t n){
    uint32_t h[4]={0x53504e42,1,(uint32_t)n,crc32(0,data,n)};
    return save_write_atomic(path,h,sizeof h,data,n);
}
static inline bool save_state_read_backup(const char *path,void *data,size_t n){
    char bak[SAVE_PATH_CAP];
    if(save_state_read(path,data,n))return true;
    return snprintf(bak,sizeof bak,"%s.bak",path)<(int)sizeof bak&&save_state_read(bak,data,n);
}

/* Lifecycle persistence: no re-writing a verified primary at pause/exit
 * when the core's card write generation has not changed. State load and
 * failed writes invalidate it. New or recovered cards must be written. */
typedef struct { unsigned generation; bool primary; } CardPersist;
static inline bool card_needs_write(const CardPersist *p,unsigned gen){
    return !p->primary||p->generation!=gen;
}
static inline void card_persist_result(CardPersist *p,unsigned gen,bool ok){
    p->primary=ok;if(ok)p->generation=gen;
}
