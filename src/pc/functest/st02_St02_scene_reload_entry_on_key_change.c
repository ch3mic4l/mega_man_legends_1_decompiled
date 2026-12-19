/* DATA-OK: synthetic fixtures. st02 St02_scene_reload_entry_on_key_change (92 B asm, MATCHING; m7-stgapply71 r1): lb +0xC and lb +0xD; when they differ,
 * Table_lookup_entry_stage(rec, rec + 0xC) (a0 still the record) and Actor_anim_select_yaw_pose(rec, 0, 0); then lbu +0xC (after the calls) and sb +0xD.
 * Cases: the two key bytes equal, equal but for the sign bit, or apart; both callees write +0xC, so the reload after the calls shows.
 * Every RAM and scratch byte compared, and the calls (kind, arguments, record at each call, order). */
#include "ftcov1d_fixture.h"
void st02__St02_scene_reload_entry_on_key_change(StgRec *);
static void setup(void) {
    unsigned char *r = ps1ram + FC_REC;
    if ((fc_case & 3) == 1) r[0xD] = r[0xC];
    else if ((fc_case & 3) == 2) r[0xD] = (unsigned char)(r[0xC] ^ 0x80);
}
static void callee_write(int kind) {
    unsigned char *r = fc_ram + FC_REC;
    if (kind == FTG_F9C4) r[0xC] = (unsigned char)(fc_case * 5 + 3);
    else if (kind == FTG_22A8) r[0xC] = (unsigned char)(r[0xC] ^ 0x5A);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if ((signed char)r[0xC] != (signed char)r[0xD]) {
        fc_event(FTG_F9C4, FC_REC, FC_REC + 0xC, 0, 0);
        fc_event(FTG_22A8, FC_REC, 0, 0, 0);
    }
    r[0xD] = r[0xC];
}
static void step(void) { st02__St02_scene_reload_entry_on_key_change((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_reload_entry_on_key_change(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes only */
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
