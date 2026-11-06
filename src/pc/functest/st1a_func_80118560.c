/* DATA-OK: synthetic fixtures. */
/* 216 B asm: f03 zero/nonzero after the second call selects colour,
 * fAC, block byte12 and byte8. All 256 incoming flags/states, both paths,
 * and callee changes to f03 and the output fields are observed. */
#include "ftcov1d2_fixture.h"
void st1a__func_80118560(StgRec *, void *, void *);
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC, *b=im+FC_SUB;
    r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x200);
    fc_w32(r+0x78,0); r[0xad]=255; fc_w16(b,0); fc_w16(b+2,0);
    fc_event(FTG_ST1A_190C4,FC_REC,FC_SUB,0,0);
    fc_event(FTG_ST1A_190EC,FC_REC,FC_SUB,0,0);
    fc_w16(r+0x15e,r[3]==0?0x421:0x4210);
    r[0xac]=r[3]==0?1:0; b[18]=r[3]==0?0:1; r[8]=r[3]==0?1:2;
    r[9]=r[10]=r[11]=0;
}
static void step(void) { st1a__func_80118560((StgRec *)(ps1ram+FC_REC),ps1ram+FC2_OWNER,ps1ram+FC_SUB); }
void functest_st1a_func_80118560(void) { run(model,step); }
