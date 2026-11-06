/* DATA-OK: synthetic fixtures. 344 B asm: state0's signed timer decision
 * tree (A,1E,3C, unmatched below/between/above), state1's short-circuit
 * phase20/timer47 and phase21/timer1 tests, and default states. All 192
 * state/phase/timer combinations plus repeats with varied initial bytes.
 * The init call changes state/output bytes to expose post-call stores. */
#include "ftcov1d2_fixture.h"
void st1a__func_80112DF0(StgRec *,StgRec *,StgRec *);
static const int timers[]={-2147483647-1,-1,0,1,9,10,11,30,31,60,71,2147483647};
static void setup(void) {
    unsigned char *r=ps1ram+FC_REC,*o=ps1ram+FC2_OWNER;
    r[10]=(const unsigned char[]){0,1,2,255}[fc_case%4];
    o[9]=(const unsigned char[]){0x20,0x21,0,255}[(fc_case/4)%4];
    fc_w32(o+0x10,(unsigned)timers[(fc_case/16)%12]);
}
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC,*b=im+FC_SUB,*o=im+FC2_OWNER;
    int timer; memcpy(&timer,o+0x10,4);
    if(r[10]==0) {
        r[0xad]=255;
        /* Follow the asm's signed partitions rather than the C switch. */
        if(timer<31) {
            if(timer==10) fc_event(FTG_ST1A_130A8,FC_REC,FC_SUB,16,0);
            else if(timer==30) fc_event(FTG_ST1A_130A8,FC_REC,FC_SUB,2,0);
        } else if(timer==60) r[10]++;
    } else if(r[10]==1) {
        if(o[9]==0x20 && timer==71) b[11]=0;
        else if(o[9]==0x21 && timer==1) {
            fc_w32(r+0x15c,0x42100199); fc_w32(r+0x158,0x01990199);
            r[0xac]=6; r[0xad]=255; fc_w16(b+2,0);
            fc_event(FTG_ST1A_130A8,FC_REC,FC_SUB,5,0);
            r[9]=6; r[10]=0;
        }
    }
}
static void step(void) {
    st1a__func_80112DF0((StgRec *)(ps1ram+FC_REC),
        (StgRec *)(ps1ram+FC2_OWNER),(StgRec *)(ps1ram+FC_SUB));
}
void functest_st1a_func_80112DF0(void) { fc_setup=setup; run(model,step); }
