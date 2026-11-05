/* DATA-OK: synthetic fixtures. 212 B asm: before F9C4(rec,NULL), clear
 * halfwords 54/58, set 64=40, byte 0 |=2. Before height(rec), words 158/15C
 * =02000200/42100200, 78=address E710. Store height low halfword at 16 and
 * low halfword <<16 at 20. Remaining constant stores follow 80105478..54C4.
 * No branches; signed/truncated heights and untouched bytes checked. */
#include "ftcov1d_fixture.h"
void st1b__func_80105408(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned h;
    fc_w16(r+0x54,0); fc_w16(r+0x58,0); fc_w16(r+0x64,0x40); r[0]|=2;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); fc_w32(r+0x78,PS1_A(ps1ram+0x10e710));
    h = fc_event(FTG_8E6C, FC_REC, 0, 0, 0);
    fc_w16(r+0x16,h); fc_w32(r+0x20,h<<16);
    fc_w16(r+0x360,10); fc_w16(r+0x44,0x80); fc_w16(r+0x6e,0);
    fc_w16(r+0xb0,0); fc_w16(r+0xb2,0); fc_w32(r+0x10,0);
    fc_w16(r+0x362,0); fc_w16(r+0x364,0); r[0x74]=0;
    fc_w32(r+0x348,0); fc_w32(r+0x34c,0); fc_w16(r+0x46,0); fc_w16(r+0x48,0);
    fc_w32(r+0x350,0); fc_w32(r+0x354,0x80); r[9]=0; r[0xc]=0;
}
static void step(void) { st1b__func_80105408((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_func_80105408(void) { fc_run(model, step); }
