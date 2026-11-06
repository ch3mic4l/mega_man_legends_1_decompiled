/* DATA-OK: synthetic fixtures. 184 B asm, no conditional branches:
 * byte0|=2; byte2=word[131DDC+byte3*4] before F9C4(rec,NULL); byte2=30;
 * words158/15C=02000200/42100200,78=0; byteAC=half[131DF0+byte3*2],
 * AD=FF; sub halfword=0; bytes8..B=1,0,0,0. All five valid table indices,
 * large table values and index changes in F9C4 prove low-byte truncation
 * and the second index reload. Initial and changed indices remain in bounds. */
#include "ftcov1d_fixture.h"
void st1a__func_8010C3CC(StgRec *, s16 *);
static void setup(void) {
    unsigned j;
    ps1ram[FC_REC+3]=fc_case%5;
    for(j=0;j<5;j++) {
        fc_w32(ps1ram+0x131ddc+j*4,0x817fff00u+j*53u+fc_case);
        fc_w16(ps1ram+0x131df0+j*2,0x8000u+j*79u+fc_case);
    }
}
static void callee_write(int k) {
    if(k==FTG_F9C4) fc_ram[FC_REC+3]=(fc_ram[FC_REC+3]+1)%5;
}
static void model(unsigned char *im) {
    unsigned char *r=im+FC_REC;
    /* The asm's lw contributes only its low byte to sb. */
    r[0]|=2; r[2]=im[0x131ddc+r[3]*4];
    fc_event(FTG_F9C4,FC_REC,0,0,0); r[2]=0x30;
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); fc_w32(r+0x78,0);
    r[0xac]=fc_r16(im+0x131df0+r[3]*2); r[0xad]=0xff;
    fc_w16(im+FC_SUB,0); r[8]=1; r[9]=r[10]=r[11]=0;
}
static void step(void) { st1a__func_8010C3CC((StgRec *)(ps1ram+FC_REC),(s16 *)(ps1ram+FC_SUB)); }
void functest_st1a_func_8010C3CC(void) {
    fc_setup=setup; fc_callee_write=callee_write; fc_run(model,step);
    fc_setup=NULL; fc_callee_write=NULL;
}
