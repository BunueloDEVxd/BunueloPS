/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "standard_profile.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
const char *psx_clock="35", *bios_mode="HLE";
bool bios_boot_logo=true,legacy_gpu=true,gpu_skipline=true,fast_effects=false,fast_lighting=true,downscale_hires=true;
unsigned frame_skip=4;
int main(void){
    bunuelo_standard_profile_apply();
    assert(!strcmp(psx_clock,"35")&&!strcmp(bios_mode,"auto"));
    assert(!bios_boot_logo&&!legacy_gpu&&!gpu_skipline&&!fast_lighting&&!downscale_hires);
    assert(frame_skip==3&&fast_effects);
    puts("Experimental profile: explicit 35% clock, automatic skip, native video and fast SPU.");
}
