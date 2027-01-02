/* Host test of the exact game-flip cadence used by BunueloPS FS1. */
#include <assert.h>
#include <stdio.h>
#include "../third_party/psx3d_core/plugins/gpulib/psx3d_frameskip.h"

int main(void)
{
    psx3d_skip_state s = {.enabled=1,.numerator=1,.denominator=2,.max_skips=1};
    unsigned drawn=0, skipped=0, prev=0;
    for (unsigned i=0; i<10000; i++) {
        unsigned skip=psx3d_skip_decide(&s);
        assert(skip==!(i&1));
        assert(!(prev && skip));
        skipped+=skip;
        drawn+=!skip;
        prev=skip;
    }
    assert(drawn==5000 && skipped==5000);
    /* A protected movie/long pause resets the same cadence fields. */
    s.phase=s.streak=0;
    assert(psx3d_skip_decide(&s)==1);
    assert(psx3d_skip_decide(&s)==0);
    /* Two protected flips after a mode transition, and all fields in
       interlaced/double-height, movie or disabled display mode. */
    psx3d_skip_transition(&s);
    for (unsigned i=0;i<2;i++) {
        assert(psx3d_skip_protected(&s,0));
        psx3d_skip_protected_flip(&s);
    }
    assert(!psx3d_skip_protected(&s,0));
    for (unsigned bit=19;bit<=23;bit++) {
        if (bit==20) continue;
        for(unsigned i=0;i<10;i++){
            assert(psx3d_skip_protected(&s,1u<<bit));
            psx3d_skip_protected_flip(&s);
        }
    }
    assert(!psx3d_skip_protected(&s,1u<<20));
    assert(psx3d_skip_decide(&s)==1);
    psx3d_skip_state a={.enabled=1,.auto_mode=1,.auto_skip=0,.numerator=1,.denominator=2,.max_skips=1};
    const unsigned period=16667;
    for(unsigned i=0;i<480;i++){psx3d_skip_auto_observe(&a,(i&1)?4000:28000,period);assert(!a.auto_skip);assert(!psx3d_skip_decide(&a));}
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe(&a,18000,period);
    assert(!a.auto_skip);
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe(&a,13000,period);
    for(unsigned i=0;i<48;i++)psx3d_skip_auto_observe(&a,18000,period);
    assert(a.auto_skip==1&&a.auto_switches==1);
    assert(psx3d_skip_auto_draw_pct(&a)==75);
    unsigned drops=0,last=0;
    for(unsigned i=0;i<400;i++){unsigned cur=psx3d_skip_decide(&a);assert(!(last&&cur));drops+=cur;last=cur;}
    assert(drops==100);
    /* Mixed directions cannot accidentally count as consecutive overload. */
    for(unsigned i=0;i<120;i++)psx3d_skip_auto_observe(&a,13000,period);
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe(&a,18000,period);
    assert(a.auto_skip==1);
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe(&a,18000,period);
    assert(a.auto_skip==2&&psx3d_skip_auto_draw_pct(&a)==50);
    drops=last=0;
    for(unsigned i=0;i<400;i++){unsigned cur=psx3d_skip_decide(&a);assert(!(last&&cur));drops+=cur;last=cur;}
    assert(drops==200);
    /* 15.7ms half cadence: no headroom for 3/4; stays protective. */
    for(unsigned i=0;i<480;i++){psx3d_skip_auto_observe(&a,15700,period);assert(a.auto_skip==2);}
    for(unsigned i=0;i<191;i++){psx3d_skip_auto_observe(&a,14600,period);assert(a.auto_skip==2);}
    psx3d_skip_auto_observe(&a,14600,period);
    assert(a.auto_skip==1);
    for(unsigned i=0;i<144;i++)psx3d_skip_auto_observe(&a,13400,period);
    assert(!a.auto_skip);
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe(&a,21000,period);
    assert(a.auto_skip==2);
    for(unsigned i=0;i<120;i++)psx3d_skip_auto_observe(&a,13000,period);
    psx3d_skip_auto_observe(&a,200000,period);
    for(unsigned i=0;i<120;i++)psx3d_skip_auto_observe(&a,13000,period);
    assert(a.auto_skip==2);
    for(unsigned i=0;i<72;i++)psx3d_skip_auto_observe(&a,13000,period);
    assert(a.auto_skip==1);
    /* CTR: tolerate 3 moderate overload windows at 75%, but not 4.
     * Full->75, emergency half rendering and manual mode are unchanged. */
    psx3d_skip_state ctr={.auto_mode=1,.enabled=1,.auto_skip=0};
    for(unsigned i=0;i<48;i++)psx3d_skip_auto_observe_policy(&ctr,18000,period,4);
    assert(ctr.auto_skip==1);
    for(unsigned i=0;i<95;i++){psx3d_skip_auto_observe_policy(&ctr,18000,period,4);assert(ctr.auto_skip==1);}
    psx3d_skip_auto_observe_policy(&ctr,18000,period,4);
    assert(ctr.auto_skip==2);
    ctr=(psx3d_skip_state){.auto_mode=1,.enabled=1,.auto_skip=1};
    for(unsigned i=0;i<24;i++)psx3d_skip_auto_observe_policy(&ctr,21000,period,4);
    assert(ctr.auto_skip==2);
    ctr=(psx3d_skip_state){.auto_mode=0,.enabled=1,.auto_skip=0};
    for(unsigned i=0;i<120;i++)psx3d_skip_auto_observe_policy(&ctr,21000,period,4);
    assert(ctr.auto_skip==0);
    puts("CTR 75% grace: sustained overload, emergency and manual isolation PASS");
    puts("AUTO: 100/75/50 cadence, heavy/light, overload, recovery, direction, loading reset PASS");
    printf("FS1 policy: %u drawn, %u skipped, max consecutive=1: PASS\n",drawn,skipped);
}
