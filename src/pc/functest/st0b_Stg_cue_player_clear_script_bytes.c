/* DATA-OK: synthetic fixtures. st0b Stg_cue_player_clear_script_bytes (48 B, MATCHING; family 1177 with st0c Stg_cue_player_clear_script_bytes; its formlint
 * repair, m7-stgunblock3 r1). From the asm: lb +0x0D; when it is 0, sb 0x80 at +0x448, sb 0 at +0x168 and +0x169, and
 * +0x0D = lbu +0x0D + 1. No calls. Cases: +0x0D at 0, 1, 0x7F, 0x80 and 0xFF. */
#include "leaper09.h"
void st0b__Stg_cue_player_clear_script_bytes(StgRec *);
static void setup(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x0D, +0x168, +0x169, +0x448) */
    static const u8 step[] = {0, 1, 0x7F, 0x80, 0xFF};
    (void)ram;
    r[0x0D] = step[lp_case % 5];
    r[0x168] = (u8)(lp_case * 11 + 3);
    r[0x169] = (u8)(lp_case * 13 + 7);
    r[0x448] = (u8)(lp_case * 37 + 5);
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x0D, +0x168, +0x169, +0x448) */
    (void)ram;
    if (r[0x0D] != 0) return;
    r[0x448] = 0x80;
    r[0x168] = 0;
    r[0x169] = 0;
    r[0x0D] = (u8)(r[0x0D] + 1);
}
void functest_st0b_Stg_cue_player_clear_script_bytes(void) {
    (void)lp_w16; (void)lp_w32; (void)lp_r16; (void)lp_s16; (void)lp_r32;
    lp_run(20, setup, model, st0b__Stg_cue_player_clear_script_bytes);
}
