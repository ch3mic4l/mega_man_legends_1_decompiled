/* DATA-OK: synthetic fixtures. st19 St19_scene_actor_clear_f0D_once_b (40 B asm, MATCHING): lbu +0xA; when it is
 * nonzero, return; else store 0 at +0xD, reload +0xA, add 1, store it back (sb). No calls.
 * Cases: the state byte 0 in every third case, else 1..255 (the branch on the whole byte);
 * every RAM and scratch byte compared (no store outside +0xA / +0xD). */
#include "ftcov1d_fixture.h"
void st19__St19_scene_actor_clear_f0D_once_b(StgRec *);
static void setup(void) { ps1ram[FC_REC + 0xA] = fc_case % 3 == 0 ? 0 : fc_case; }
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if (r[0xa] != 0) return;
    r[0xd] = 0;
    r[0xa] = (unsigned char)(r[0xa] + 1);
}
static void step(void) { st19__St19_scene_actor_clear_f0D_once_b((StgRec *)(ps1ram + FC_REC)); }
void functest_st19_St19_scene_actor_clear_f0D_once_b(void) {
    (void)fc_w32; /* the fixture's word writer: these stores are bytes */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
