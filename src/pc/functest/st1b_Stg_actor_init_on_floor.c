/* DATA-OK: synthetic fixtures. 168 B asm: clear 54/58, set 64=80,
 * OR byte 0 with 2 before F9C4(rec,NULL); set 158/15C=02000200/42100200,
 * clear 78 before height(rec); store its low halfword at 16 and <<16 at 20;
 * clear 6E/B0/B2, set 10=E7B4 before 22A8(rec,3,0); clear byte A.
 * No branches; signed and out-of-halfword height returns tested. */
#include "ftcov1d_fixture.h"
void st1b__Stg_actor_init_on_floor(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned h;
    fc_w16(r+0x54,0); fc_w16(r+0x58,0); fc_w16(r+0x64,0x80); r[0]|=2;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); fc_w32(r+0x78,0);
    h = fc_event(FTG_8E6C, FC_REC, 0, 0, 0);
    fc_w16(r+0x16,h); fc_w32(r+0x20,h<<16);
    fc_w16(r+0x6e,0); fc_w16(r+0xb0,0); fc_w16(r+0xb2,0); fc_w32(r+0x10,PS1_A(ps1ram+0x10e7b4));
    fc_event(FTG_22A8, FC_REC, 3, 0, 0); r[0xa]=0;
}
static void step(void) { st1b__Stg_actor_init_on_floor((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_Stg_actor_init_on_floor(void) { fc_run(model,step); }
