/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/plugins/gpu_pica/bunuelo_clut.h"
int main(void) {
    for (unsigned p=0;p<65536;p++) {
        assert(bunuelo_clut_opaque(p,false,false)==(p<32768));
        assert(!bunuelo_clut_opaque(p,true,false));
        assert(bunuelo_clut_opaque(p,true,true)==(p<32768));
    }
    for(unsigned d=0;d<4;d++)
      for(unsigned m=0;m<4;m++)
        for(unsigned k=0;k<2;k++)
          for(unsigned t=0;t<2;t++)
            assert(bunuelo_clut_can_opaque(k,d,m,t)==(k&&d<2&&m==0&&t));
    puts("CLUT: all 65536 palette-word patterns + reuse, direct colour and mask gates: PASS");
}
