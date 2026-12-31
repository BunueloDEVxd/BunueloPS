/* Model the RTPT matrix register reuse across the three vertices.
 * This verifies signed products and 64-bit accumulators, not ARM execution. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t rng=0x13acbde7;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t pack(int16_t lo,int16_t hi){return (uint16_t)lo|((uint32_t)(uint16_t)hi<<16);}
static int32_t lo(uint32_t a){return (int16_t)a;}
static int32_t hi(uint32_t a){return (int16_t)(a>>16);}
static int64_t dual(uint32_t m,uint32_t v){return (int64_t)lo(m)*lo(v)+(int64_t)hi(m)*hi(v);}
static void check(const int16_t m[9],const int16_t v[3][3],const int32_t cv[3])
{
    uint32_t r9=pack(m[0],m[1]),r10=pack(m[2],m[3]),r11=pack(m[4],m[5]),r12=pack(m[6],m[7]);
    uint32_t r14=(r10>>16)|(r11<<16); /* retained across all vertices */
    for(unsigned k=0;k<3;k++){
        uint32_t r4=pack(v[k][0],v[k][1]),r5=(uint16_t)v[k][2];
        int64_t a[3]={(int64_t)cv[0]*4096+dual(r9,r4),
                      (int64_t)cv[1]*4096+dual(r14,r4),
                      (int64_t)cv[2]*4096+dual(r12,r4)};
        r4=(uint16_t)m[8]; /* XY consumed; r4 now holds R33 */
        a[0]+=(int64_t)lo(r10)*lo(r5);
        a[1]+=(int64_t)hi(r11)*lo(r5);
        a[2]+=(int64_t)lo(r4)*lo(r5);
        for(unsigned i=0;i<3;i++){
            int64_t ref=(int64_t)cv[i]*4096;
            for(unsigned j=0;j<3;j++)ref+=(int64_t)m[i*3+j]*v[k][j];
            if(ref!=a[i] || (uint32_t)((uint64_t)ref>>12)!=(uint32_t)((uint64_t)a[i]>>12)){
                fputs("RTPT register reuse mismatch\n",stderr);exit(1);
            }
        }
    }
}
int main(void)
{
    int16_t m[9],v[3][3];int32_t cv[3];
    for(unsigned t=0;t<200000;t++){
        for(unsigned i=0;i<9;i++)m[i]=(int16_t)next();
        for(unsigned i=0;i<3;i++){
            cv[i]=(int32_t)next();
            for(unsigned j=0;j<3;j++)v[i][j]=(int16_t)next();
        }
        if(t<512){
            for(unsigned i=0;i<9;i++)m[i]=(t&(1u<<i))?INT16_MIN:INT16_MAX;
            for(unsigned i=0;i<3;i++){
                cv[i]=(t&(1u<<i))?INT32_MIN:INT32_MAX;
                for(unsigned j=0;j<3;j++)v[i][j]=(t&(1u<<(i*3+j)))?INT16_MIN:INT16_MAX;
            }
        }
        check(m,v,cv);
    }
    puts("RTPT register reuse: 1800000 matrix row/vertex comparisons PASS");
}
