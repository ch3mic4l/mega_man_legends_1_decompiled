/* DATA-OK: synthetic fixtures. The 112 B asm (also func_8010603C) ORs
 * byte 0 with 2 before F9C4(rec,NULL), stores words 0x02000200 at 158 and
 * 0x42100200 at 15C before 22A8(rec,0,0), then increments byte 8 modulo 256.
 * No conditional branches. Both callees mutate byte 8 to check reload timing. */
#include "ftcov1d_fixture.h"
void st1b__func_80105108(StgRec *);
void st1b__func_8010603C(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0] |= 2;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158, 0x02000200); fc_w32(r+0x15c, 0x42100200);
    fc_event(FTG_22A8, FC_REC, 0, 0, 0);
    r[8]++;
}
static void first(void) { st1b__func_80105108((StgRec *)(ps1ram+FC_REC)); }
static void second(void) { st1b__func_8010603C((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_func_80105108(void) { fc_run(model, first); fc_run(model, second); }
