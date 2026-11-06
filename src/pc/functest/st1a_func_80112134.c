/* DATA-OK: synthetic fixtures. */
/* 120 B asm: no conditional branch. Byte8 is reloaded after F9C4 and
 * incremented with byte wrap; the final call sees the new words and state. */
#include "ftcov1d2_fixture.h"
void st1a__func_80112134(StgRec *, StgRec *);
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC, *b=im+FC_SUB;
    (void)b;
    r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200);
    fc_w32(r+0x78,0); r[8]++;
    fc_event(FTG_ST1A_124D0,FC_REC,FC2_OWNER,0,0);
}
static void step(void) { st1a__func_80112134((StgRec *)(ps1ram+FC_REC),(StgRec *)(ps1ram+FC2_OWNER)); }
void functest_st1a_func_80112134(void) { run(model,step); }
