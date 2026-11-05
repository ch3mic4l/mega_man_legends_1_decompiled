/* DATA-OK: synthetic fixtures. */
/* 184 B asm: no conditional branch. F9C4, two index-1 init calls, then
 * the byte resets. Snapshots catch early resets and reversed init calls. */
#include "ftcov1d2_fixture.h"
void st1a__func_801115A0(StgRec *, void *, void *);
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC, *b=im+FC_SUB;
    r[0]|=2; fc_event(FTG_F9C4,FC_REC,0,0,0);
    fc_w32(r+0x15c,0x42100200); fc_w32(r+0x158,0x02000200);
    fc_w32(r+0x78,0); r[0xac]=0; r[0xad]=255;
    fc_w16(b+2,0); fc_w16(b,0); b[18]=1;
    fc_event(FTG_ST1A_11BF0,FC_REC,FC_SUB,1,0);
    fc_event(FTG_ST1A_11C18,FC_REC,FC_SUB,1,0);
    r[12]=0; r[8]=1; r[9]=r[10]=r[11]=0;
}
static void step(void) { st1a__func_801115A0((StgRec *)(ps1ram+FC_REC),ps1ram+FC2_OWNER,ps1ram+FC_SUB); }
void functest_st1a_func_801115A0(void) { run(model,step); }
