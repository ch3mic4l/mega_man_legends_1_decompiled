/* DATA-OK: synthetic records. Asm F10..112C: five states plus default,
 * signed counters, motion call, post-call AC/AD/state reloads and final draw. */
#include "st17_ftcov1o.h"
#include "objhdr.h"
void st17__St17_step_actor_positive_x_and_roll(ObjHdr *);
void functest_st17_St17_step_actor_positive_x_and_roll(void) {
    static const int counters[]={-128,-1,0,59,60,63,64,127};
    for(unsigned state=0;state<7;state++) for(unsigned x=0;x<8;x++) for(unsigned y=0;y<8;y++) for(int mode=0;mode<4;mode++)
        for(unsigned motion=0;motion<(state==4?4u:1u);motion++) {
        o_begin(state==6?255:state,mode&1);
        o_motion_tail=motion;
        o_expected[0xC]=counters[x]; o_expected[0xD]=counters[y];
        if(mode&2) o_expected[0xAD]=0x92;
        o_start(); o_copy();
        switch(o_expected[8]) {
        case 0:
            o_expected[0]|=2; o_call(FTG_F9EC,0,0); o_scale(0x200);
            o_sh(o_expected,0x44,-270); o_sh(o_expected,0x48,-270);
            o_expected[0xAC]=1; o_expected[0xC]=o_expected[0xD]=0;
            o_expected[0xAD]=255; o_expected[8]++; break;
        case 2: o_addh(0x14,12); o_sw(o_expected,0x1C,o_h(o_expected,0x14)<<16); break;
        case 4:
            if((s8)o_expected[0xC]<64) { o_addh(0x58,-3); o_expected[0xC]++; }
            if((s8)o_expected[0xD]<60) { o_addh(0x44,-9); o_addh(0x48,-9); o_expected[0xD]++; }
            o_motion_call(); break;
        }
        if(o_expected[0xAC]!=o_expected[0xAD]) { o_call(FTG_22A8,1,46); o_expected[0xAD]=o_expected[0xAC]; }
        else if(o_expected[8]==4) { o_call(FTG_2538,0,0); o_call(O_POSE,0,0); }
        else o_call(FTG_2488,0,0);
        o_call(FTG_51B68,1,0xFFFFFFFFu);
        st17__St17_step_actor_positive_x_and_roll((ObjHdr *)o_rec()); o_finish();
    }
}
