/* DATA-OK: synthetic fixtures. st02 St02_scene_advance_actor_state (20 B asm, MATCHING; m7-stgapply71 r1): lbu +0xA, +1, sb +0xA (in the jr delay slot).
 * Cases: the state byte at every value (0xFF wraps). No calls. Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st02__St02_scene_advance_actor_state(StgRec *);
static void setup(void) { ps1ram[FC_REC + 0xA] = (unsigned char)fc_case; }
static void model(unsigned char *im) { im[FC_REC + 0xA] = (unsigned char)(im[FC_REC + 0xA] + 1); }
static void step(void) { st02__St02_scene_advance_actor_state((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_advance_actor_state(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes only */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
