/* DATA-OK: synthetic fixtures. 252 B asm: state8=0 initializes then
 * falls through to state1 calls (without redispatch); state1 calls 33A28,
 * copies halfword58 to scratch12C, then calls3346C. Other states do nothing.
 * Init clears54,64/66,44/46,48/4A,70,74; sign-extended pos halfwords
 * shifted16 go to fix/fix2; 22A8(rec,0,0) precedes byte8 increment.
 * State0/1/default are tested; 33A28 changes58 so the store must reload. */
#include "ftcov1d_fixture.h"
#include "objhdr.h"
void st1a__MainGate_step_object_kind_5a(ObjHdr *);
static void setup(void) { ps1ram[FC_REC+8]=fc_case%4; }
static void callee_write(int k) {
    if(k==FTG_33A28) fc_w16(fc_ram+FC_REC+0x58,0x8000u+fc_case*257u);
}
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC;
    unsigned v;
    switch(r[8]) {
    case 0:
        r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
        fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200);
        fc_w16(r+0x54,0); fc_w32(r+0x64,0); fc_w32(r+0x44,0); fc_w32(r+0x48,0);
        fc_w32(r+0x64,0); fc_w32(r+0x70,0); fc_w32(r+0x74,0);
        v=fc_r16(r+0x14)<<16; fc_w32(r+0x34,v); fc_w32(r+0x1c,v);
        v=fc_r16(r+0x16)<<16; fc_w32(r+0x38,v); fc_w32(r+0x20,v);
        v=fc_r16(r+0x18)<<16; fc_w32(r+0x3c,v); fc_w32(r+0x24,v);
        fc_event(FTG_22A8,FC_REC,0,0,0); r[8]++;
        /* fallthrough */
    case 1:
        fc_event(FTG_33A28,FC_REC,0,0,0);
        fc_w16(fc_scratch+0x12c,fc_r16(r+0x58));
        fc_event(FTG_346C,FC_REC,0,0,0);
    }
}
static void step(void) { st1a__MainGate_step_object_kind_5a((ObjHdr *)(ps1ram+FC_REC)); }
void functest_st1a_MainGate_step_object_kind_5a(void) {
    fc_setup=setup; fc_callee_write=callee_write; fc_run(model,step);
    fc_setup=NULL; fc_callee_write=NULL;
}
