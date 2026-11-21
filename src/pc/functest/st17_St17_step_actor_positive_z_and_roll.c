/* DATA-OK: synthetic records. Asm 1130..1308 and 130C..1478:
 * copy triples, state switches, signed thresholds, fallthrough and calls.
 * Both handlers share setup only; each expectation follows its own asm. */
#include "st17_ftcov1o.h"
#include "objhdr.h"
void st17__St17_step_actor_positive_z_and_roll(ObjHdr *);
void st17__St17_step_actor_negative_x(ObjHdr *);
static void first(unsigned state,int x,int y,int effects) {
    o_begin(state,effects); o_expected[0xC]=x; o_expected[0xD]=y;
    o_start(); o_copy(); o_expected[0xAD]=o_expected[0xAC];
    switch(state) {
    case 0:
        o_expected[0]|=2; o_call(FTG_F9EC,0,0); o_scale(0x200);
        o_sh(o_expected,0x44,0); o_sh(o_expected,0x48,0xC0);
        o_call(FTG_22A8,1,46); o_expected[8]++; break;
    case 2: o_motion_call(); o_call(FTG_2488,0,0); break;
    case 1: o_call(FTG_2488,0,0); break;
    case 3:
        if((s8)o_expected[0xC]<64) { o_addh(0x58,3); o_expected[0xC]++; }
        if((s8)o_expected[0xD]<60) { o_addh(0x44,-8); o_addh(0x48,16); o_expected[0xD]++; }
        o_motion_call();
        /* fallthrough */
    case 4: o_call(FTG_2538,0,0); o_call(O_POSE,0,0); break;
    }
    o_call(FTG_51B68,1,0xFFFFFFFFu);
    st17__St17_step_actor_positive_z_and_roll((ObjHdr *)o_rec()); o_finish();
}
static void second(unsigned state,int effects,unsigned x) {
    u8 saved_pointer[4];
    memcpy(saved_pointer,ps1ram+0xC4C74,4);
    o_begin(state,effects); o_sh(o_expected,0x14,x);
    o_sw(ps1ram,0xC4C74,PS1_KSEG0_BASE+0x1D2000);
    o_start(); o_copy();
    switch(state) {
    case 0:
        o_expected[0]|=2; o_call(FTG_F9EC,0,0); o_scale(0x200);
        o_sh(o_expected,0x44,0); o_sh(o_expected,0x46,0); o_sh(o_expected,0x48,0);
        o_expected[0xC]=o_expected[0xD]=0;
        o_call(FTG_22A8,0,0); o_expected[8]++; break;
    case 1:
        o_addh(0x14,-5);
        for(unsigned i=0;i<3;i++) o_sw(o_expected,0x1C+4*i,o_h(o_expected,0x14+2*i)<<16);
        o_emit(FTG_53158,o_ptr(ps1ram+0x1D2000),o_ptr(o_rec()),0);
        /* fallthrough */
    case 2: o_call(FTG_2488,0,0); break;
    }
    st17__St17_step_actor_negative_x((ObjHdr *)o_rec()); o_finish();
    memcpy(ps1ram+0xC4C74,saved_pointer,4);
}
void functest_st17_St17_step_actor_positive_z_and_roll(void) {
    static const int v[]={-128,-1,0,59,60,63,64,127};
    for(unsigned s=0;s<7;s++) for(unsigned x=0;x<8;x++) for(unsigned y=0;y<8;y++) for(int e=0;e<2;e++) first(s==6?255:s,v[x],v[y],e);
}
void functest_st17_St17_step_actor_negative_x(void) {
    for(unsigned s=0;s<5;s++) for(int e=0;e<2;e++) { second(s==4?255:s,e,0x8000); second(s==4?255:s,e,0x7FFF); }
}
