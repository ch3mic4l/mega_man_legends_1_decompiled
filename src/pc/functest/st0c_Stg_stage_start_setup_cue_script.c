/* DATA-OK: synthetic record and player bytes only. m7-d16sweep5 r1: st0c Stg_stage_start_setup_cue_script, a scene set-up step.
 * ASM: Camera_init_scene_motion(0, 0, 0), Pool_apply_flags(0x56, 0x80); D_800BC7F0 = the address of St0c_stage_B_start_camera_commands when the stage
 * byte is STAGE_LAKE_JYUN, else of St0c_stage_start_camera_commands; the record's word +0xA4 = the address of St0c_stage_start_scene_cues; Scene_spawn_record on
 * each of the ten 0x14-byte entries from St0c_stage_start_spawn_records; then Player_work +8 = 3, +9 = 1 and the word +0xC = 0 (f0C..f0F:
 * the D16 site, now STG_SET_BYTE_QUAD). The callees go through the generic hook (FTG_E6C0, FTG_EE90, and FTG_EAE8 with
 * ft_st1a_wrap set): their order and arguments are checked, and the player must be untouched until the last call.
 * The record (+0..+0xFF), the whole Player_work image and D_800BC7F0 are compared with a model, for both stage
 * branches. Negative controls: a model that clears only f0C/f0D, and one that also clears +0x10, must each differ
 * from the C's player image. Saved and put back: the record window, Player_work, D_800BC7F0 and the stage byte. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "plwork.h"
#include "memmap.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "stage_id.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0c__Stg_stage_start_setup_cue_script(StgHdlRec *);
extern u32 D_800BC7F0[]; /* declared as an array like the other functests: [0] is the word */
extern u8 Game_stage[];
extern u8 St0c_stage_start_spawn_records[10 * 0x14];
extern u8 St0c_stage_start_camera_commands[];
extern u8 St0c_stage_B_start_camera_commands[];
extern u8 St0c_stage_start_scene_cues[];

#define SC_REC 0x140000u
#define SC_WIN 0x100u

static u8 sc_pl_before[sizeof(PL_WORK)];
static unsigned sc_calls;

static long long sc_hook(int kind, long long a, long long b, long long c) {
    unsigned n = sc_calls++;
    if (n == 0) {
        FT_CHECK(kind == FTG_E6C0 && a == 0 && b == 0 && c == 0);
    } else if (n == 1) {
        FT_CHECK(kind == FTG_EE90 && a == 0x56 && b == 0x80 && c == 0);
    } else if (n < 12) {
        FT_CHECK(kind == FTG_EAE8 && (u8 *)(intptr_t)a == St0c_stage_start_spawn_records + (n - 2) * 0x14 && b == 0 && c == 0);
    } else {
        FT_CHECK(0);
    }
    FT_CHECK(memcmp(Player_work, sc_pl_before, sizeof(PL_WORK)) == 0); /* the player is written after every call */
    return 0;
}

void functest_st0c_Stg_stage_start_setup_cue_script(void) {
    u8 saved[SC_WIN], savepl[sizeof(PL_WORK)], want[SC_WIN], plwant[sizeof(PL_WORK)], alt[sizeof(PL_WORK)];
    u32 save7F0 = D_800BC7F0[0], want7F0, tab;
    u8 savestage = Game_stage[0];
    FtGenHook *old = ft_gen_hook;
    int oldst1a = ft_st1a_wrap;
    unsigned seed, i, narrow = 0, spill = 0;

    memcpy(saved, ps1ram + SC_REC, SC_WIN); memcpy(savepl, Player_work, sizeof savepl);
    ft_gen_hook = sc_hook; ft_st1a_wrap = 1;
    for (seed = 0; seed < 64; seed++) {
        static const u8 stages[] = {STAGE_LAKE_JYUN, 0, STAGE_LAKE_JYUN + 1, 0xFF};
        for (i = 0; i < SC_WIN; i++) ps1ram[SC_REC + i] = (u8)(i * 37 + seed * 11 + 1);
        for (i = 0; i < sizeof(PL_WORK); i++) Player_work[i] = (u8)(i * 53 + seed * 7 + 3) | 1; /* PS1-layout: the whole player image, non-zero */
        Game_stage[0] = stages[seed % 4];
        D_800BC7F0[0] = 0xDEAD0000u + seed;
        memcpy(sc_pl_before, Player_work, sizeof sc_pl_before);
        memcpy(want, ps1ram + SC_REC, SC_WIN);
        tab = PS1_A(St0c_stage_start_scene_cues);
        memcpy(want + 0xA4, &tab, 4); /* PS1-layout: StgHdlRec fA4 */
        want7F0 = Game_stage[0] == STAGE_LAKE_JYUN ? PS1_A(St0c_stage_B_start_camera_commands) : PS1_A(St0c_stage_start_camera_commands);
        memcpy(plwant, Player_work, sizeof plwant);
        plwant[8] = 3; plwant[9] = 1; memset(plwant + 0xC, 0, 4); /* PS1-layout: kind, f09, f0C..f0F */
        sc_calls = 0;
        st0c__Stg_stage_start_setup_cue_script((StgHdlRec *)(ps1ram + SC_REC));
        FT_CHECK(sc_calls == 12);
        FT_CHECK(memcmp(ps1ram + SC_REC, want, SC_WIN) == 0);
        FT_CHECK(D_800BC7F0[0] == want7F0);
        for (i = 0; i < 0x20; i++) FT_CHECK(Player_work[i] == plwant[i]); /* PS1-layout: bytes +0..+0x1F one by one */
        FT_CHECK(memcmp(Player_work, plwant, sizeof plwant) == 0);
        memcpy(alt, plwant, sizeof alt); alt[0xE] = sc_pl_before[0xE]; alt[0xF] = sc_pl_before[0xF]; /* f0C/f0D only */
        FT_CHECK(memcmp(Player_work, alt, sizeof alt) != 0); narrow++;
        memcpy(alt, plwant, sizeof alt); alt[0x10] = 0; /* a spill past f0F */
        FT_CHECK(memcmp(Player_work, alt, sizeof alt) != 0); spill++;
    }
    FT_CHECK(narrow == 64 && spill == 64);
    FT_CHECK(PS1_A(St0c_stage_B_start_camera_commands) != PS1_A(St0c_stage_start_camera_commands)); /* the two stage branches are told apart */
    ft_gen_hook = old; ft_st1a_wrap = oldst1a;
    memcpy(ps1ram + SC_REC, saved, SC_WIN); memcpy(Player_work, savepl, sizeof savepl);
    D_800BC7F0[0] = save7F0; Game_stage[0] = savestage;
}
