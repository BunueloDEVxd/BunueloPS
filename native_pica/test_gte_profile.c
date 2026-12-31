#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/libpcsxcore/bunuelo_gte_profile.h"
int main(void)
{
 assert(bunuelo_gte_group(0x4a000001)==BPS_GTE_RTPS);
 assert(bunuelo_gte_group(0x4a000030)==BPS_GTE_RTPT);
 assert(bunuelo_gte_group(0x12)==BPS_GTE_MVMVA);
 assert(bunuelo_gte_group(6)==BPS_GTE_NCLIP);
 assert(bunuelo_gte_group(0x3f)==BPS_GTE_LIGHT);
 assert(bunuelo_gte_group(0x2d)==BPS_GTE_OTHER);
 for(unsigned i=0;i<64;i++)assert(bunuelo_gte_group(i)<BPS_GTE_GROUPS);
 uint32_t state=0x713b5a9du;unsigned selected=0;
 for(unsigned i=0;i<1000000;i++)selected+=bunuelo_gte_sample(&state);
 assert(selected>30500&&selected<32000);
 BunueloGteProfile p={0};
 assert(bunuelo_gte_est_ticks(&p,0)==0);
 p.calls[0]=1000;p.samples[0]=25;p.ticks[0]=2500;
 assert(bunuelo_gte_est_ticks(&p,0)==100000);
 printf("GTE sampler: all opcodes, %u/1000000 sampled, estimate PASS\n",selected);
}
