/* Verify the emission sequence with the ARM emitter's encodings for the
 * fixed positive offsets and zero immediate used by this specialization.
 * The linked ARM helper can be checked with objdump against this sequence. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static uint32_t words[9];
static unsigned count;
static void output_w32(uint32_t word) { assert(count<9); words[count++]=word; }
static void emit_readword_indexed(int offset,int rs,int rt)
{ assert(offset>=0 && offset<4096); output_w32(0xe5900000u|((uint32_t)rt<<12)|((uint32_t)rs<<16)|(unsigned)offset); }
static void emit_writeword_indexed(int rt,int offset,int rs)
{ assert(offset>=0 && offset<4096); output_w32(0xe5800000u|((uint32_t)rt<<12)|((uint32_t)rs<<16)|(unsigned)offset); }
static void emit_movimm(unsigned imm,unsigned rt)
{ assert(imm==0); output_w32(0xe3a00000u|(rt<<12)); }
int main(void)
{
#include "../third_party/psx3d_core/libpcsxcore/new_dynarec/bunuelo_nclip_inline.h"
    const uint32_t expected[]={0xe5901030,0xe5902034,0xe5903038,0xe70cf271,
        0xe70cc372,0xe70cc173,0xe580c060,0xe3a01000,0xe58010fc};
    assert(count==sizeof expected/sizeof expected[0]);
    for(unsigned i=0;i<count;i++) { assert(words[i]==expected[i]); printf("%08x\n",words[i]); }
    puts("NCLIP inline emission model PASS");
    return 0;
}
