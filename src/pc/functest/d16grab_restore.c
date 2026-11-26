/* DATA-OK: synthetic bytes only. m7-d16sweep4fix r1: the order test of the player-grab fixture (d16grab.h).
 * pc_functest runs every fixture in one process on the same ps1ram, so a fixture that leaves a player byte changed
 * feeds a wrong start state to the tests after it. This test seeds Player_work +0..+0x1F, f448 (+0x448) and the
 * fixture's record window with a known pattern, runs all 15 users of d16grab.h, and checks every one of those bytes
 * is put back. Negative control: a changed f448 (the byte the fixture left set before this round) is refused. */
#include "functest.h"
#include "runtime.h"
#include <string.h>

#define DR_PL 0xB51B0u   /* Player_work (docs/key-facts.md) */
#define DR_WIN 0x20u
#define DR_F448 0x448u   /* PL_WORK f448 (include/plwork.h) */
#define DR_REC 0x140000u /* d16grab.h's record */
#define DR_RECWIN 0x10u

static u8 dr_pl[DR_WIN], dr_rec[DR_RECWIN], dr_f448;

static int dr_same(void) {
    return memcmp(ps1ram + DR_PL, dr_pl, DR_WIN) == 0 && ps1ram[DR_PL + DR_F448] == dr_f448 &&
           memcmp(ps1ram + DR_REC, dr_rec, DR_RECWIN) == 0;
}

void functest_d16grab_restore(void) {
    static void (*const users[])(void) = {
        functest_st03_Stg_tile_script_event_run, functest_st03_Stg_walker_appear_at_player, functest_st04_St04_step_held_player_message_music,
        functest_st04_St04_step_held_player_messages_D2_D3, functest_st05_St05_step_scene_670, functest_st05_St05_step_player_request_45_then_free,
        functest_st0c_Stg_hold_marker_hold_player, functest_st10_Stg_hold_marker_hold_player, functest_st10_Stg_walker_appear_at_player,
        functest_st11_Stg_hold_marker_hold_player, functest_st12_Stg_walker_appear_at_player, functest_st13_Stg_tile_script_event_run,
        functest_st13_Stg_walker_appear_at_player, functest_st1b_Stg_tile_script_event_run, functest_st1b_Stg_walker_appear_at_player,
        functest_st05_St05_hold_player_when_free, functest_st08_Stg_walker_appear_at_player,
    };
    u8 savepl[DR_WIN], saverec[DR_RECWIN], savef448;
    unsigned i, k;

    memcpy(savepl, ps1ram + DR_PL, DR_WIN);
    memcpy(saverec, ps1ram + DR_REC, DR_RECWIN);
    savef448 = ps1ram[DR_PL + DR_F448];
    for (k = 0; k < sizeof(users) / sizeof(users[0]); k++) {
        for (i = 0; i < DR_WIN; i++) {
            ps1ram[DR_PL + i] = (u8)(i * 23 + k * 5 + 0x41);
        }
        for (i = 0; i < DR_RECWIN; i++) {
            ps1ram[DR_REC + i] = (u8)(i * 31 + k + 7);
        }
        ps1ram[DR_PL + DR_F448] = (u8)(0x5A + k); /* never 0x30, the value the grab stores */
        memcpy(dr_pl, ps1ram + DR_PL, DR_WIN);
        memcpy(dr_rec, ps1ram + DR_REC, DR_RECWIN);
        dr_f448 = ps1ram[DR_PL + DR_F448];
        if (k == 0) { /* negative control: a fixture that leaves f448 at 0x30 is refused */
            ps1ram[DR_PL + DR_F448] = 0x30;
            FT_CHECK(!dr_same());
            ps1ram[DR_PL + DR_F448] = dr_f448;
            FT_CHECK(dr_same());
        }
        users[k]();
        FT_CHECK(dr_same());
    }
    memcpy(ps1ram + DR_PL, savepl, DR_WIN);
    memcpy(ps1ram + DR_REC, saverec, DR_RECWIN);
    ps1ram[DR_PL + DR_F448] = savef448;
}
