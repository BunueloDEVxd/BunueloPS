#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct {unsigned id;} tcache;
#include "../third_party/psx3d_core/plugins/gpu_pica/bunuelo_texmemo.h"
static uint32_t rng=0x52d99a0;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(void)
{
 tcache t[2]={{1},{2}};
 BunueloTexMemo m[2]={{9,2,3,4,&t[0],0,31,0,31},{9,2,3,4,&t[1],32,63,0,31}};
 assert(bunuelo_memo_match(m,9,2,3,4,1,30,1,30));
 assert(!bunuelo_memo_match(m,9,2,3,4,40,60,1,30));
 assert(bunuelo_memo_match(m+1,9,2,3,4,40,60,1,30));
 assert(!bunuelo_memo_match(m+1,9,2,5,4,40,60,1,30));
 assert(!bunuelo_memo_match(m+1,9,2,3,5,40,60,1,30));
 assert(bunuelo_memo_victim(m,3,4,0)==0 && bunuelo_memo_victim(m,3,4,1)==1);
 m[0].generation=2; assert(bunuelo_memo_victim(m,3,4,1)==0);
 m[0].generation=3; m[1].epoch=2; assert(bunuelo_memo_victim(m,3,4,0)==1);
 for(unsigned i=0;i<100000;i++){
  uint32_t key=rnd()%8,win=rnd()%4,g=rnd()%4,e=rnd()%4;
  int u0=rnd()%256,u1=u0+rnd()%32,v0=rnd()%256,v1=v0+rnd()%32;
  for(unsigned j=0;j<2;j++){
   m[j]=(BunueloTexMemo){rnd()%8,rnd()%4,rnd()%4,rnd()%4,&t[j],rnd()%256,rnd()%256,rnd()%256,rnd()%256};
   if(i%2==0)m[j]=(BunueloTexMemo){key,win,g,e,&t[j],u0,u1,v0,v1};
   int ref=m[j].key==key&&m[j].win==win&&m[j].generation==g&&m[j].epoch==e&&u0>=m[j].u0&&u1<=m[j].u1&&v0>=m[j].v0&&v1<=m[j].v1;
   assert(bunuelo_memo_match(m+j,key,win,g,e,u0,u1,v0,v1)==ref);
  }
  unsigned w=bunuelo_memo_victim(m,g,e,i);
  if(!bunuelo_memo_live(m,g,e))assert(w==0);
  else if(!bunuelo_memo_live(m+1,g,e))assert(w==1);
  else assert(w==(i&1));
 }
 /* Canonical key must be equivalent to the renderer's slow path. */
 for(unsigned i=0;i<200000;i++){
  uint32_t p=rnd(), c=rnd(), w=rnd();
  unsigned depth=(p>>7)&3; if(depth==3)depth=2;
  uint32_t key=bunuelo_memo_key(p,c);
  assert((key&31)==(p&31));
  assert(((key>>7)&3)==depth);
  assert((key>>9)==(depth<2?(c&32767):0));
  assert(bunuelo_memo_window(w)==((w&1023)?(w&1048575):0));
  uint32_t other_p=(p&0x19f)|(rnd()&~0x19fu);
  uint32_t other_c=depth<2?c:(rnd());
  if(depth==2)other_p|=0x80;
  assert(bunuelo_memo_key(other_p,other_c)==key);
  assert(bunuelo_memo_set(bunuelo_memo_key(other_p,other_c))==bunuelo_memo_set(key));
  assert(bunuelo_memo_key(p^1,c)!=key);
  if(depth<2)assert(bunuelo_memo_key(p,c^1)!=key);
  assert(bunuelo_memo_window(w^0xfff00000u)==bunuelo_memo_window(w));
 }
 assert(bunuelo_memo_window(0xffc00)==0);
 puts("PICA canonical identity: 200000 randomized equivalence checks PASS");
 puts("PICA texture memo: 100000 randomized checks; region, key, generation, epoch, replacement PASS");
}
