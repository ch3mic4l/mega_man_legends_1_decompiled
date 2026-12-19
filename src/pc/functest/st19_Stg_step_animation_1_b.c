/* DATA-OK: synthetic fixtures. st19 Stg_step_animation_1_b (84 B asm, MATCHING): lbu +0xA; when it is 0,
 * Actor_anim_select_yaw_pose(rec, 1, 0), then reload +0xA (after the call), add 1 and sb it back; then always
 * Actor_anim_tick_b(rec). Cases: the state byte 0 in every third case, else 1..255; the clip double
 * stores a new state byte (up to 0xFF, the u8 wrap), so the reload after the call is observed;
 * every call (order, arguments, record at the call) and every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st19__Stg_step_animation_1_b(StgRec *);
static void setup(void) { ps1ram[FC_REC + 0xA] = fc_case % 3 == 0 ? 0 : fc_case; }
static void callee_write(int kind) {
    if (kind == FTG_22A8) fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 7 + 0xFF);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if (r[0xa] == 0) {
        fc_event(FTG_22A8, FC_REC, 1, 0, 0);
        r[0xa] = (unsigned char)(r[0xa] + 1);
    }
    fc_event(FTG_2488, FC_REC, 0, 0, 0);
}
static void step(void) { st19__Stg_step_animation_1_b((StgRec *)(ps1ram + FC_REC)); }
void functest_st19_Stg_step_animation_1_b(void) {
    (void)fc_w32; /* the fixture's word writer: these stores are bytes */
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
