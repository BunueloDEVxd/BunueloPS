/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Included in c2op_assemble. Verified against gteNCLIP_nf_armv6
 * in the linked ARM build; only the final BX LR is omitted. */
emit_readword_indexed(48,0,1);
emit_readword_indexed(52,0,2);
emit_readword_indexed(56,0,3);
output_w32(0xe70cf271u); /* smusdx ip,r1,r2 */
output_w32(0xe70cc372u); /* smlsdx ip,r2,r3,ip */
output_w32(0xe70cc173u); /* smlsdx ip,r3,r1,ip */
emit_writeword_indexed(12,96,0);
emit_movimm(0,1);
emit_writeword_indexed(1,252,0);
