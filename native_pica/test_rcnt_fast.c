#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint16_t mode,target;uint32_t rate,irq,counterState,irqState,cycle,cycleStart;} Rcnt;
enum {RcCountToTarget=8,RcIrqOnTarget=16,RcIrqOnOverflow=32,RcIrqRegenerate=64,
 RcUnknown10=1024,RcCountEqTarget=2048,RcOverflow=4096,CountToOverflow=0,CountToTarget=1};
#include "../third_party/psx3d_core/libpcsxcore/bunuelo_rcnt_fast.h"
static uint32_t rng=0xe8271d0;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t old_next(const Rcnt *r,uint32_t now)
{
 uint32_t next=0x7fffffff;
 for(unsigned i=0;i<4;i++){
  int32_t delta=(int32_t)(r[i].cycle-(now-r[i].cycleStart));
  if(delta<0){next=0;break;}
  if(delta<(int32_t)next)next=delta;
 }
 return next;
}
/* Original reset logic, independent reference; I_STAT is modeled by OR. */
static void old_reset(Rcnt *r,uint32_t now,uint32_t *istat)
{
 uint32_t rcycles;
 r->mode|=RcUnknown10;
 if(r->counterState==CountToTarget){
  rcycles=now-r->cycleStart;
  if(r->mode&RcCountToTarget){
   rcycles-=r->target*r->rate;
   r->cycleStart=now-rcycles;
  }else{
   r->cycle=0x10000u*r->rate;
   r->counterState=CountToOverflow;
  }
  if(r->mode&RcIrqOnTarget){
   if((r->mode&RcIrqRegenerate)||!r->irqState){
    *istat|=r->irq;r->irqState=1;
   }
  }
  r->mode|=RcCountEqTarget;
  if(rcycles<0x10000u*r->rate)return;
 }
 if(r->counterState==CountToOverflow){
  rcycles=now-r->cycleStart;
  rcycles-=0x10000u*r->rate;
  r->cycleStart=now-rcycles;
  if(rcycles<r->target*r->rate){
   r->cycle=r->target*r->rate;r->counterState=CountToTarget;
  }
  if(r->mode&RcIrqOnOverflow){
   if((r->mode&RcIrqRegenerate)||!r->irqState){
    *istat|=r->irq;r->irqState=1;
   }
  }
  r->mode|=RcOverflow;
 }
}
static void run(Rcnt a,uint32_t now,uint32_t stat)
{
 Rcnt b=a; uint32_t t=stat;
 old_reset(&a,now,&stat);
 t|=bunuelo_rcnt_reset(&b,now);
 assert(t==stat && !memcmp(&a,&b,sizeof a));
}
int main(void)
{
 static const uint32_t rates[]={1,5,8,2146,2157,0xffffffffu,0,0x10000u};
 static const uint32_t offsets[]={0,1,65535,65536,65537,0x7fffffff,0x80000000u,0xffffffffu};
 for(unsigned trial=0;trial<300000;trial++){
  Rcnt r[4];uint32_t now=rnd();
  for(unsigned i=0;i<4;i++){
   Rcnt *a=r+i;
   a->mode=(uint16_t)rnd();a->target=(uint16_t)rnd();
   a->rate=trial%4?rates[rnd()%8]:rnd();
   a->irq=0x10u<<i;a->counterState=trial%7?rnd()%2:rnd()%4;
   a->irqState=rnd()%3;a->cycleStart=rnd();a->cycle=rnd();
   if(trial%2){
    a->cycle=a->counterState==CountToTarget?a->target*a->rate:0x10000u*a->rate;
    a->cycleStart=now-a->cycle-(trial%4==0?offsets[rnd()%8]:rnd()%1000);
   }
   run(*a,now,rnd());
  }
  assert(old_next(r,now)==bunuelo_rcnt_next(r,now));
 }
 /* Explicit signed boundary and ties, including cycle wrap. */
 for(unsigned j=0;j<8;j++){
  Rcnt r[4]={{0}}; uint32_t now=0xfffffff0u;
  for(unsigned i=0;i<4;i++){r[i].cycleStart=now;r[i].cycle=offsets[j];}
  assert(old_next(r,now)==bunuelo_rcnt_next(r,now));
 }
 puts("RCNT: 300000 schedules + 1200000 resets, full state/IRQ/wrap identical PASS");
}
