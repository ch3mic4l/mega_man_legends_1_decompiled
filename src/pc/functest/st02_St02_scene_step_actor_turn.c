/* DATA-OK: synthetic fixtures. st02 St02_scene_step_actor_turn (64 B asm, MATCHING; m7-stgapply65 r1): lbu +0xC, -1, sb +0xC;
 * when the stored byte is 0 (sll 24, bnez): lbu +0xA, +1, sb +0xA; then always lhu +0x56, +5, sh +0x56. No call.
 * Cases: the byte +0xC takes every value (fc_case), so 1 -> 0 (state++) and 0 -> 0xFF (no state++) are both hit;
 * the state byte +0xA at 0xFF wraps to 0; +0x56 takes fc_run's 256 halfwords (signed and unsigned halves);
 * every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st02__St02_scene_step_actor_turn(StgRec *);
static void setup(void) {
    ps1ram[FC_REC + 0xC] = fc_case;
    ps1ram[FC_REC + 0xA] = fc_case & 8 ? 0xFF : fc_case * 3;
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0xc] = (unsigned char)(r[0xc] - 1);
    if (r[0xc] == 0) r[0xa] = (unsigned char)(r[0xa] + 1);
    fc_w16(r + 0x56, fc_r16(r + 0x56) + 5u);
}
static void step(void) { st02__St02_scene_step_actor_turn((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_step_actor_turn(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes and a halfword only */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
