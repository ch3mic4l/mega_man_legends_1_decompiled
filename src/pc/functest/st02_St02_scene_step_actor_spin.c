/* DATA-OK: synthetic fixtures. st02 St02_scene_step_actor_spin (92 B asm, MATCHING; m7-stgapply71 r1): lbu +0xC, -1, sb +0xC; when the low byte
 * of the result is 0 (sll 24): sb 0x2D at +0xC and lbu +0xA, +1, sb +0xA. Always: lw +0x48 += 0xFFE82223, lw +0x4C += 0x111111 (sw both).
 * Cases: the countdown at 1 (expires), at 0 (wraps to 0xFF) or elsewhere; the state at 0xFF on some cases (wraps); the two words at
 * values whose sums carry or wrap. No calls. Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st02__St02_scene_step_actor_spin(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static void setup(void) {
    static const unsigned words[] = {0, 0xFFFFFFFFu, 0x0017DDDDu, 1u << 31 /* the sign bit alone (a data value, not an address) */, 0x7FFFFFFFu, 0xFFEEEEEFu, 0x12345678u, 1};
    unsigned char *r = ps1ram + FC_REC;
    if ((fc_case & 3) == 1) r[0xC] = 1;
    else if ((fc_case & 3) == 2) r[0xC] = 0;
    if (fc_case & 4) r[0xA] = 0xFF;
    fc_w32(r + 0x48, words[(fc_case >> 3) & 7]);
    fc_w32(r + 0x4C, words[(fc_case >> 5) & 7]);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned char timer = (unsigned char)(r[0xC] - 1);
    r[0xC] = timer;
    if (timer == 0) {
        r[0xC] = 0x2D;
        r[0xA] = (unsigned char)(r[0xA] + 1);
    }
    fc_w32(r + 0x48, fc_r32(r + 0x48) + 0xFFE82223u);
    fc_w32(r + 0x4C, fc_r32(r + 0x4C) + 0x111111u);
}
static void step(void) { st02__St02_scene_step_actor_spin((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_step_actor_spin(void) {
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
