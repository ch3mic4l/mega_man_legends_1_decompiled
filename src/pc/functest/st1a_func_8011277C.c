/* DATA-OK: synthetic fixtures. */
/* 156 B asm: no conditional branch. Init index1 sees zero halfwords
 * and block byteB=1; only after it returns are rec bytes8..B reset. */
#include "ftcov1d2_fixture.h"
void st1a__func_8011277C(StgRec *, StgRec *, StgRec *);
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC, *b=im+FC_SUB;
    r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200);
    fc_w32(r+0x78,0); r[0xac]=1; r[0xad]=255;
    fc_w16(b+2,0); fc_w16(b,0); b[11]=1;
    fc_event(FTG_ST1A_130A8,FC_REC,FC_SUB,1,0);
    r[8]=1; r[9]=r[10]=r[11]=0;
}
static void step(void) { st1a__func_8011277C((StgRec *)(ps1ram+FC_REC),(StgRec *)(ps1ram+FC2_OWNER),(StgRec *)(ps1ram+FC_SUB)); }
void functest_st1a_func_8011277C(void) { run(model,step); }
