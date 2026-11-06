/* DATA-OK: synthetic PS1 records. Asm 2B28..2D38: copy triples and AC,
 * seven-state switch, scene-byte gates, case 5 -> 6, then animation/pose.
 * Snapshots at each jal include the init stores before and after F9C4. */
#include "st17_ftcov1o.h"
#include "objhdr.h"
void st17__func_80102B28(ObjHdr *);
static void run(unsigned state,unsigned scene,int effects,unsigned angle) {
    o_begin(state,effects); o_sh(o_expected,0x58,angle);
    u8 saved_scene=ps1ram[0xC4C4F];
    ps1ram[0xC4C4F]=scene;
    o_start(); o_copy(); o_expected[0xAD]=o_expected[0xAC];
    switch(state) {
    case 0:
        o_expected[3]=1; o_expected[0]|=2;
        o_call(FTG_F9C4,o_ptr(o_rec()+3),0); o_scale(0x200);
        o_expected[0xAD]=255; o_expected[0xAC]=0;
        o_sh(o_expected,0x58,-319); o_expected[8]++; break;
    case 1: if(scene==1) o_expected[8]++; break;
    case 2: o_addh(0x58,63); if(scene==2) o_expected[8]++; break;
    case 3: o_sh(o_expected,0x58,500); if(scene==3) o_expected[8]++; break;
    case 4: o_addh(0x58,-171); if(scene==4) o_expected[8]++; break;
    case 5:
        o_expected[3]=0; o_call(FTG_F9C4,o_ptr(o_rec()+3),0); o_scale(0x200);
        o_expected[0xAC]=0; o_expected[0xAD]=255; o_expected[8]++;
        /* fallthrough */
    case 6: o_addh(0x58,-171); break;
    }
    if(o_expected[0xAC]!=o_expected[0xAD]) o_call(FTG_2304,o_expected[0xAC],0);
    else o_call(FTG_2538,0,0);
    o_call(O_POSE,0,0);
    st17__func_80102B28((ObjHdr *)o_rec()); o_finish();
    FT_CHECK(ps1ram[0xC4C4F]==scene); ps1ram[0xC4C4F]=saved_scene;
}
void functest_st17_func_80102B28(void) {
    for(unsigned s=0;s<9;s++) for(unsigned scene=0;scene<7;scene++) for(int e=0;e<2;e++) {
        run(s==8?255:s,scene==6?255:scene,e,0x7FFF);
        run(s==8?255:s,scene==6?255:scene,e,0x8000);
    }
}
