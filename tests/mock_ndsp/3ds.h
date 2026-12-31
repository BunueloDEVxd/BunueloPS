#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef int Result;
#define R_FAILED(r) ((r)<0)
enum { NDSP_WBUF_FREE,NDSP_WBUF_QUEUED,NDSP_WBUF_PLAYING,NDSP_WBUF_DONE };
enum { NDSP_OUTPUT_STEREO,NDSP_INTERP_LINEAR,NDSP_FORMAT_STEREO_PCM16 };
typedef struct { void *data_vaddr; unsigned status,nsamples,offset; bool looping; u16 sequence_id; } ndspWaveBuf;
u64 osGetTime(void);
Result ndspInit(void);
void ndspExit(void);
void *linearAlloc(size_t n);
void linearFree(void *p);
void ndspSetOutputMode(int mode);
void ndspChnReset(int ch);
void ndspChnSetInterp(int ch,int interp);
void ndspChnSetRate(int ch,float rate);
void ndspChnSetFormat(int ch,int format);
void ndspChnSetMix(int ch,float *mix);
u16 ndspChnGetWaveBufSeq(int ch);
u32 ndspChnGetSamplePos(int ch);
void ndspChnWaveBufAdd(int ch,ndspWaveBuf *buf);
void ndspChnWaveBufClear(int ch);
void DSP_FlushDataCache(void *p,size_t n);
