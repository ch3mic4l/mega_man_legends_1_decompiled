/* DATA-OK: synthetic PS1 records. Asm 50C8..5268: state-zero init,
 * signed C<5 and strict z>944*C+7680, negative velocity approaches zero,
 * halfword z addition/fixed-point sw, unsigned AC animation selection. */
#include "st17_ftcov1o.h"
#include "objhdr.h"
void st17__St17_step_actor_depth_braking(ObjHdr *);
static void run(unsigned state,int c,int z,int velocity,int effects) {
    o_begin(state,effects); o_expected[0xC]=c;
    o_sh(o_expected,0x18,z); o_sh(o_expected,0x48,velocity);
    o_start(); o_copy(); o_expected[0xAD]=o_expected[0xAC];
    if(state==0) {
        o_expected[0]|=0x42; o_call(FTG_F9C4,0,0); o_scale(0xC00);
        o_expected[0xAC]=0; o_expected[0xAD]=255;
        o_sh(o_expected,0x48,0); o_expected[9]=0; o_expected[8]++;
    }
    if(c<5) {
        if((s16)o_h(o_expected,0x18)>c*944+7680) o_sh(o_expected,0x48,-(5-c)*4);
        else if((s16)o_h(o_expected,0x48)<0) {
            o_addh(0x48,8);
            if((s16)o_h(o_expected,0x48)>0) o_sh(o_expected,0x48,0);
        }
    }
    o_addh(0x18,(s16)o_h(o_expected,0x48));
    o_sw(o_expected,0x24,o_h(o_expected,0x18)<<16);
    if(o_expected[0xAC]!=o_expected[0xAD]) o_call(FTG_22A8,o_expected[0xAC],0);
    else o_call(FTG_2488,0,0);
    st17__St17_step_actor_depth_braking((ObjHdr *)o_rec()); o_finish();
}
void functest_st17_St17_step_actor_depth_braking(void) {
    static const int counts[]={-128,-1,0,4,5,127};
    static const int velocities[]={-32768,-9,-8,-7,-1,0,1,32767};
    for(unsigned s=0;s<3;s++) for(unsigned c=0;c<6;c++) for(unsigned v=0;v<8;v++)
        for(int e=0;e<2;e++) {
            int threshold=counts[c]*944+7680;
            run(s==2?255:s,counts[c],-32768,velocities[v],e);
            run(s==2?255:s,counts[c],32767,velocities[v],e);
            if(threshold>-32768 && threshold<32767) for(int delta=-1;delta<=1;delta++)
                run(s==2?255:s,counts[c],threshold+delta,velocities[v],e);
        }
}
