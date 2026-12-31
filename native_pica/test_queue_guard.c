/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/plugins/gpu_pica/bunuelo_queue_guard.h"
int main(void)
{
    assert(!bunuelo_queue_submit(7,1000,1000,0));
    assert(bunuelo_queue_submit(8,1000,1000,0));
    assert(!bunuelo_queue_pressure(1000,800,450));
    assert(bunuelo_queue_pressure(1000,800,451));
    assert(bunuelo_queue_pressure(1000,100,101));
    unsigned splits=0, peak=0, submits=0;
    for (unsigned i=0;i<10000;i++) {
        if(bunuelo_queue_submit(splits,1000,1000,0)){splits=0;submits++;}
        splits++;
        if(2*splits+4>peak)peak=2*splits+4;
    }
    assert(peak==20 && peak<32 && submits==1249);
    printf("PICA queue guard: 10000 splits, max simulated entries=%u, early submits=%u: PASS\n",peak,submits);
}
