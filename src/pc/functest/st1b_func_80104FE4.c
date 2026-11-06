/* DATA-OK: synthetic fixtures. 148 B asm: byte 0 |= 0x42 before
 * F9C4(rec,NULL); words 158/15C = 02000200/42100200; clear 78,AC,C,48,46,44;
 * AD=255; copy halfword 16 to the supplied subrecord, clear byte 9 and
 * increment byte 8. No conditional branches; subrecord guards checked. */
#include "ftcov1d_fixture.h"
void st1b__func_80104FE4(StgRec *, s32 *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0] |= 0x42;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158, 0x02000200); fc_w32(r+0x15c, 0x42100200);
    fc_w32(r+0x78, 0); r[0xac]=0; r[0xad]=255; r[0xc]=0;
    fc_w16(r+0x48,0); fc_w16(r+0x46,0); fc_w16(r+0x44,0);
    fc_w16(im+FC_SUB, fc_r16(r+0x16)); r[9]=0; r[8]++;
}
static void step(void) { st1b__func_80104FE4((StgRec *)(ps1ram+FC_REC), (s32 *)(ps1ram+FC_SUB)); }
void functest_st1b_func_80104FE4(void) { fc_run(model, step); }
