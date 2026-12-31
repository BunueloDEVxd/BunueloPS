#include <assert.h>
#include <stdio.h>
#include "adaptive_quality.h"
int main(void){
 AdaptiveQuality a={0};
 for(int i=0;i<150;i++)assert(adaptive_update(&a,85,100)==0);
 for(int i=0;i<15;i++)assert(adaptive_update(&a,150,100)==0);
 assert(adaptive_update(&a,150,100)==1);
 for(int i=0;i<45;i++)assert(adaptive_update(&a,150,100)==1);
 assert(adaptive_update(&a,150,100)==2);
 for(int i=0;i<300;i++)assert(adaptive_update(&a,90,100)==2);
 for(int i=0;i<74;i++)assert(adaptive_update(&a,65,100)==2);
 assert(adaptive_update(&a,65,100)==1);
 for(int i=0;i<134;i++)assert(adaptive_update(&a,65,100)==1);
 assert(adaptive_update(&a,65,100)==0);
 puts("adaptive quality: hysteresis, dwell, transitions OK");
}
