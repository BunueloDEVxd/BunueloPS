/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_STANDARD_PROFILE_H
#define BUNUELO_STANDARD_PROFILE_H
#include "core.h"
// Experimental velocity profile; v0.10.0 is the compatibility rollback.
static inline void bunuelo_standard_profile_apply(void) {
    psx_clock="35";
    bios_mode="auto";
    bios_boot_logo=false;
    frame_skip=3;
    legacy_gpu=false;
    gpu_skipline=false;
    fast_lighting=false;
    fast_effects=true;
    downscale_hires=false;
}
#endif
