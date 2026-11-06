/* DATA-OK: synthetic fixtures. 252 B asm: state0 initializes then returns,
 * state1 optionally moves by signed halfword44, then dispatches on byteC:
 * zero ->2488(rec), nonzero ->22A8(rec,(signed byte)D,0), clearC.
 * Other states return. Both outcomes of each conditional, signed movement,
 * signed animation byte and C reloaded after the move call are covered. */
#include "ftcov1d_fixture.h"
#include "objhdr.h"
#define FC_MOVE 998
void st1a__func_8011F3E0(ObjHdr *);
static void setup(void) {
    ps1ram[FC_REC+8]=fc_case%4;
    fc_w16(ps1ram+FC_REC+0x44,(const unsigned[]){0,1,0x7fff,0x8000}[fc_case/4%4]);
    ps1ram[FC_REC+0xc]=fc_case&16 ? 0 : 0x80;
    ps1ram[FC_REC+0xd]=(const unsigned char[]){0,1,0x7f,0x80,0xff}[fc_case/4%5];
}
static void callee_write(int k) {
    if(k==FC_MOVE) fc_ram[FC_REC+0xc]^=0x80;
}
static void move(u8 *r,s32 a,s32 b,s32 c) { fc_event(FC_MOVE,fc_ptr((intptr_t)r),a,b,c); }
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC;
    int x;
    switch(r[8]) {
    case 0:
        r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
        fc_w32(r+0x44,0); fc_w32(r+0x48,0);
        fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); fc_w32(r+0x78,0);
        fc_event(FTG_22A8,FC_REC,0x14,0,0);
        r[0xc]=r[0xd]=r[0xe]=r[0xf]=0; r[8]++; return;
    case 1:
        x=(short)fc_r16(r+0x44);
        if(x) fc_event(FC_MOVE,FC_REC,x,0,0);
        if(r[0xc]==0) fc_event(FTG_2488,FC_REC,0,0,0);
        else { fc_event(FTG_22A8,FC_REC,(signed char)r[0xd],0,0); r[0xc]=0; }
    }
}
static void step(void) { st1a__func_8011F3E0((ObjHdr *)(ps1ram+FC_REC)); }
void functest_st1a_func_8011F3E0(void) {
    fc_setup=setup; fc_callee_write=callee_write; ft_hook_func_8002FEA4=move;
    fc_run(model,step);
    fc_setup=NULL; fc_callee_write=NULL; ft_hook_func_8002FEA4=NULL;
}
