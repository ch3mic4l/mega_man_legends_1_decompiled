/* DATA-OK: synthetic fixtures. st05 St05_step_actor_cue_scene_3_then_free (240 B asm, MATCHING; m7-stgapply65 r1): switch on lbu +9.
 * 0: Actor_anim_select_yaw_pose(rec, 0x2A, 7), then lbu +0xC (after the call), +1, sb +0xC; when that byte as signed is 3 the byte
 * D_800C4C4F = 3; then lb +0xC again: when it is 0xF, lbu +9, +1, sb +9. 1: Actor_anim_select_yaw_pose(rec, 0xE, 0), then lbu +9
 * (after the call), +1, sb +9. 2: lb +0xA7; when it is -1, Pool_defer_class20_free(rec); then always Actor_anim_tick_b(rec).
 * Any other value: nothing. Cases: +9 runs 0..3 and 0xFF; the callee writes +9 and +0xC (2, 0xE or other values, so
 * the 3 and 0xF tests and the reloads after the call show; +9 at 0xFF wraps); +0xA7 is -1 on half the cases;
 * every call (order, arguments, record at the call) and every RAM and scratch byte (D_800C4C4F included) compared. */
#include "ftcov1d_fixture.h"
#define FT_31824 4001
void st05__St05_step_actor_cue_scene_3_then_free(StgRec *);
static void setup(void) {
    static const unsigned char state[] = {0, 1, 2, 3, 0xFF};
    ps1ram[FC_REC + 9] = state[fc_case % 5];
    ps1ram[FC_REC + 0xA7] = fc_case & 8 ? 0xFF : fc_case;
    ps1ram[0xC4C4F] = (unsigned char)(fc_case ^ 0x5A);
}
static void callee_write(int kind) {
    static const unsigned char f0c[] = {2, 0xE, 0x7F, 0xFE};
    if (kind == FTG_22A8) {
        fc_ram[FC_REC + 0xC] = f0c[(fc_case >> 4) & 3];
        fc_ram[FC_REC + 9] = fc_case & 0x40 ? 0xFF : fc_ram[FC_REC + 9] ^ (fc_case & 0x80);
    }
}
static void hook_31824(u8 *rec) { fc_event(FT_31824, fc_ptr((intptr_t)rec), 0, 0, 0); }
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    switch (r[9]) {
    case 0:
        fc_event(FTG_22A8, FC_REC, 0x2A, 7, 0);
        r[0xc] = (unsigned char)(r[0xc] + 1);
        if ((signed char)r[0xc] == 3) im[0xC4C4F] = 3;
        if ((signed char)r[0xc] == 0xF) r[9] = (unsigned char)(r[9] + 1);
        break;
    case 1:
        fc_event(FTG_22A8, FC_REC, 0xE, 0, 0);
        r[9] = (unsigned char)(r[9] + 1);
        break;
    case 2:
        if ((signed char)r[0xa7] == -1) fc_event(FT_31824, FC_REC, 0, 0, 0);
        fc_event(FTG_2488, FC_REC, 0, 0, 0);
        break;
    }
}
static void step(void) {
    ft_hook_Pool_defer_class20_free = hook_31824;
    st05__St05_step_actor_cue_scene_3_then_free((StgRec *)(ps1ram + FC_REC));
    ft_hook_Pool_defer_class20_free = NULL;
}
void functest_st05_St05_step_actor_cue_scene_3_then_free(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes only */
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
