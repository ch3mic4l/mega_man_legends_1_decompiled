/* DATA-OK: synthetic fixtures. 176 B asm: halfword 4E0=2, word 10=E8F0;
 * clear 54,58,44,48,6E,B0,B2,78,9, OR byte 0 with 2 and copy 56 to 4EA
 * before F9C4(rec,NULL). Set words 158/15C=02000200/42100200 before
 * 22A8(rec,0,0), then increment byte 8. No conditional branches. */
#include "ftcov1d_fixture.h"
void st1b__Flutter_init_talk_actor(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    fc_w16(r+0x4e0,2); fc_w32(r+0x10,PS1_A(ps1ram+0x10e8f0));
    fc_w16(r+0x54,0); fc_w16(r+0x58,0); fc_w16(r+0x44,0); fc_w16(r+0x48,0);
    fc_w16(r+0x6e,0); fc_w16(r+0xb0,0); fc_w16(r+0xb2,0); fc_w32(r+0x78,0);
    r[9]=0; r[0]|=2; fc_w16(r+0x4ea,fc_r16(r+0x56));
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200);
    fc_event(FTG_22A8, FC_REC, 0, 0, 0); r[8]++;
}
static void step(void) { st1b__Flutter_init_talk_actor((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_Flutter_init_talk_actor(void) { fc_run(model,step); }
