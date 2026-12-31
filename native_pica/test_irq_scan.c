#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/libpcsxcore/bunuelo_irq_scan.h"
#define MAX_DELTA 33868800
static uint32_t rng=0xf5e123ab;
static uint32_t rand32(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t ref_next(uint32_t c,uint32_t bits,const uint32_t *events)
{
    int32_t min=MAX_DELTA;
    for(unsigned i=0;bits;i++,bits>>=1){
        if(!(bits&1))continue;
        int32_t d=(int32_t)(events[i]-c);
        if(d>0&&d<min)min=d;
    }
    return c+(uint32_t)min;
}
static void check(uint32_t bits,uint32_t cycle,uint32_t *events)
{
    uint32_t b=bits;
    for(unsigned i=0;i<32;i++)if(bits&(1u<<i)){
        assert(b);assert(bunuelo_irq_pop(&b)==i);
    }
    assert(!b);
    assert(bunuelo_next_event(cycle,bits,events,MAX_DELTA)==ref_next(cycle,bits,events));
    assert(bunuelo_next_event_periodic(cycle,bits,events,MAX_DELTA,11,14)==ref_next(cycle,bits,events));
}
/* Simulate handlers modifying active bits and deadlines. The snapshot
 * must remain fixed; each due check reads the then-current deadline. */
struct dispatch_state { uint32_t bits, cycle, deadlines[32], actions[32], order[32]; unsigned count; };
static void dispatch(struct dispatch_state *s,unsigned i)
{
    if((int32_t)(s->cycle-s->deadlines[i])<0)return;
    s->bits &= ~(1u<<i);
    s->order[s->count++]=i;
    unsigned j=s->actions[i]&31u;
    s->bits ^= 1u<<j;
    s->deadlines[j] = s->cycle + ((s->actions[i]>>5)&63u)-31u;
}
static void check_dispatch(uint32_t bits)
{
    struct dispatch_state a={0},b;
    a.bits=bits;a.cycle=rand32();
    for(unsigned i=0;i<32;i++){a.deadlines[i]=a.cycle+(rand32()&63u)-31u;a.actions[i]=rand32();}
    b=a;
    for(unsigned i=0;i<32;i++)if(bits&(1u<<i))dispatch(&a,i);
    if(bunuelo_irq_periodic_only(bits,11,14)){
        if(bits&(1u<<11))dispatch(&b,11);
        if(bits&(1u<<14))dispatch(&b,14);
    }else while(bits)dispatch(&b,bunuelo_irq_pop(&bits));
    assert(a.bits==b.bits&&a.count==b.count);
    for(unsigned i=0;i<32;i++){assert(a.deadlines[i]==b.deadlines[i]);assert(a.order[i]==b.order[i]);}
}
int main(void)
{
    uint32_t e[32];
    for(unsigned mask=0;mask<32768;mask++){
        uint32_t cycle=rand32();
        for(unsigned i=0;i<32;i++)e[i]=cycle+(rand32()&0x3ffffff)-0x2000000;
        check(mask,cycle,e);
    }
    for(unsigned t=0;t<100000;t++){
        uint32_t c=rand32();
        for(unsigned i=0;i<32;i++)e[i]=rand32();
        check(rand32(),c,e);
    }
    for(unsigned i=0;i<32;i++)e[i]=0xfffffff0u+i;
    check(0xffffffffu,0xfffffff0u,e);check(0xffffffffu,0u,e);
    for(unsigned t=0;t<100000;t++){
        const uint32_t periodic=(1u<<11)|(1u<<14);
        check_dispatch((t&1)?rand32():(rand32()&periodic));
    }
    puts("IRQ periodic: 100000 mutable snapshot dispatch cases PASS");
    puts("IRQ scan: 32768 masks + 100000 randomized schedules, order and wrap PASS");
}
