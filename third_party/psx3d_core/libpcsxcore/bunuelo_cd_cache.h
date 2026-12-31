/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Synchronous raw-sector read-ahead. No emulated timing changes. */
#ifndef BUNUELO_CD_CACHE_H
#define BUNUELO_CD_CACHE_H
#include <stdint.h>
#include <string.h>
#define BCD_SECTOR 2352u
#define BCD_AHEAD 8u
typedef int (*bcd_read_fn)(void *file,uint64_t offset,void *dst,unsigned len);
typedef struct {
    void *file;
    uint64_t base,start,next;
    unsigned count,valid;
    unsigned char data[BCD_SECTOR*BCD_AHEAD];
} BcdSlot;
typedef struct {
    BcdSlot slots[2];
    unsigned victim,hit,miss,bulk,io;
} BcdCache;
static inline void bcd_reset(BcdCache *c) { memset(c,0,sizeof(*c)); }
static inline int bcd_read(BcdCache *c,bcd_read_fn read,void *file,uint64_t base,unsigned sector,void *dst)
{
    uint64_t offset=base+(uint64_t)sector*BCD_SECTOR;
    unsigned i;
    for(i=0;i<2;i++) {
        BcdSlot *s=&c->slots[i];
        if(s->valid && s->file==file && s->base==base) {
            if(offset>=s->start && (offset-s->start)/BCD_SECTOR<s->count) {
                memcpy(dst,s->data+(size_t)(offset-s->start),BCD_SECTOR);
                s->next=offset+BCD_SECTOR;c->hit++;c->victim=i^1u;
                return BCD_SECTOR;
            }
            break;
        }
    }
    if(i==2) {
        i=c->victim;
        c->slots[i].valid=0;
    }
    BcdSlot *s=&c->slots[i];
    unsigned sequential=s->valid && s->next==offset;
    c->victim=i^1u;c->miss++;
    s->valid=1;s->file=file;s->base=base;s->start=offset;s->count=0;
    s->next=offset+BCD_SECTOR;
    unsigned len=BCD_SECTOR*(sequential?BCD_AHEAD:1u);
    c->io++;
    if(sequential)c->bulk++;
    int got=read(file,offset,s->data,len);
    /* Incomplete first sector or I/O error: preserve direct-read semantics.
       A failed speculative read cannot cause a false failure of the demand read. */
    if(sequential && got<(int)BCD_SECTOR) {
        c->io++;
        got=read(file,offset,s->data,BCD_SECTOR);
    }
    if(got<=0){s->valid=0;return -1;}
    s->count=(unsigned)got/BCD_SECTOR;
    unsigned copy=got<(int)BCD_SECTOR?(unsigned)got:BCD_SECTOR;
    memcpy(dst,s->data,copy);
    return (int)copy;
}
#endif
