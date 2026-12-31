#include "frame_pacing.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint64_t p=1000;
    assert(frame_deadline(10000,p,10500)==11000);
    assert(frame_deadline(10000,p,12000)==11000);
    assert(frame_deadline(10000,p,15000)==11000);
    assert(frame_deadline(10000,p,15001)==15001);
    uint64_t d=10000;
    for(unsigned i=0;i<4;i++)d=frame_deadline(d,p,14000);
    assert(d==14000);
    assert(!frame_skip_pressure(false,0,0));
    assert(!frame_skip_pressure(true,0,0));
    assert(!frame_skip_pressure(false,1000,p));
    assert(!frame_skip_pressure(false,1100,p));
    assert(frame_skip_pressure(false,1101,p));
    assert(frame_skip_pressure(true,900,p));
    assert(!frame_skip_pressure(true,899,p));
    assert(!frame_skip_pressure(false,950,p));
    puts("Frame skip pressure: 110% engagement and 90% release passed");
    puts("Frame pacing: nominal pacing, four-frame debt, resynchronization passed");
}
