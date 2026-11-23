/* DATA-OK: synthetic fixtures. 92 B asm: byte 0 |= 2 before F9C4(rec,NULL),
 * word 158 = 0x02000200, word 15C = 0x42100200, byte 8 increments.
 * No conditional branches; all byte inputs and wraparound exercised. */
#include "ftcov1d_fixture.h"
void st1b__Flutter_init_actor_model_a(StgRec *);
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0] |= 2;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    fc_w32(r+0x158, 0x02000200); fc_w32(r+0x15c, 0x42100200);
    r[8]++;
}
static void step(void) { st1b__Flutter_init_actor_model_a((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_Flutter_init_actor_model_a(void) { fc_run(model, step); }
