/* DATA-OK: synthetic fixtures. 140 B asm, no conditional branches:
 * byte 0|=2 before F9C4(rec,NULL); words158/15C=02000200/42100200;
 * 78=0,AC=1,AD=FF; sub halfwords=0,1; bytes8..B=1,0,0,0. */
#include "ftcov1d_fixture.h"
void st1a__func_8010C1C8(StgRec *, s16 *);
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC;
    r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200);
    fc_w32(r+0x78,0); r[0xac]=1; r[0xad]=0xff;
    fc_w16(im+FC_SUB,0); fc_w16(im+FC_SUB+2,1);
    r[8]=1; r[9]=r[10]=r[11]=0;
}
static void step(void) { st1a__func_8010C1C8((StgRec *)(ps1ram+FC_REC),(s16 *)(ps1ram+FC_SUB)); }
void functest_st1a_func_8010C1C8(void) { fc_run(model,step); }
