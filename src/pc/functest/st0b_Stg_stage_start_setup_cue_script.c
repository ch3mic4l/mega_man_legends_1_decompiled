/* DATA-OK: synthetic records only. m7-d16sweep6 r1: st0b Stg_stage_start_setup_cue_script, a scene handler's set-up.
 * ASM: Camera_init_scene_motion(0, 0, 0); Pool_apply_flags(0x56, 0x80); D_800BC7F0[0] = &St0b_stage_start_lake_jyun_camera_commands when Game_stage[0] is 0xB (Lake
 * Jyun), else &St0b_stage_start_other_camera_commands; the handler's word +0xA4 = &St0b_stage_start_scene_cues; Scene_spawn_record on each of the ten 0x14-byte records
 * at St0b_stage_start_spawn_records, in order; then the player's +8 = 3, +9 = 1 and one zero word at +0xC (f0C..f0F: the D16 site,
 * STG_SET_BYTE_QUAD), the function's last store.
 * The test runs the callees through the generic hook (ft_st1a_wrap on, for Scene_spawn_record), checks their arguments and
 * order, the global and the handler's window, and the player's bytes +0..+0x1F one by one (the four fields start
 * non-zero). Negative controls: models that clear only f0C/f0D, or that clear +0x10 too, must each differ from the C's
 * image (each counted). Saved and put back: the handler window, the player window, D_800BC7F0[0] and Game_stage[0]. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0b__Stg_stage_start_setup_cue_script(StgHdlRec *);
extern u32 D_800BC7F0[];
extern u8 Game_stage[];
extern u8 St0b_stage_start_lake_jyun_camera_commands[];
extern u8 St0b_stage_start_other_camera_commands[];
extern u8 St0b_stage_start_scene_cues[];
extern u8 St0b_stage_start_spawn_records[];

#define H_REC 0x140000u
#define H_PL 0xB51B0u
#define H_WIN 0xA8u
#define H_PLWIN 0x20u

static int h_kind[16];
static long long h_arg[16][2];
static unsigned h_n;

static long long h_hook(int kind, long long a, long long b, long long c) {
    (void)c;
    if (h_n < 16) { h_kind[h_n] = kind; h_arg[h_n][0] = a; h_arg[h_n][1] = b; }
    h_n++;
    return 0;
}

void functest_st0b_Stg_stage_start_setup_cue_script(void) {
    u8 save_rec[H_WIN], save_pl[H_PLWIN], want_rec[H_WIN], want_pl[H_PLWIN], before_pl[H_PLWIN], alt[H_PLWIN];
    u32 save_g = D_800BC7F0[0];
    u8 save_stage = Game_stage[0];
    FtGenHook *old_gen = ft_gen_hook;
    int old_st1a = ft_st1a_wrap;
    unsigned seed, st, i, lo = 0, spill = 0;

    memcpy(save_rec, ps1ram + H_REC, H_WIN); memcpy(save_pl, ps1ram + H_PL, H_PLWIN);
    ft_gen_hook = h_hook; ft_st1a_wrap = 1;
    for (seed = 0; seed < 32; seed++)
    for (st = 0; st < 3; st++) {
        static const s8 stages[] = {0x0B, 0x0A, 0x0C};
        u32 table;
        for (i = 0; i < H_WIN; i++) ps1ram[H_REC + i] = (u8)(i * 37 + seed * 11 + 3);
        for (i = 0; i < H_PLWIN; i++) ps1ram[H_PL + i] = (u8)(i * 29 + seed * 13 + 1) | 0x20; /* never 0 */
        Game_stage[0] = (u8)stages[st];
        D_800BC7F0[0] = 0x2468ACE0u + seed;
        memcpy(want_rec, ps1ram + H_REC, H_WIN); memcpy(before_pl, ps1ram + H_PL, H_PLWIN);
        memcpy(want_pl, before_pl, H_PLWIN);
        table = PS1_A(St0b_stage_start_scene_cues);
        memcpy(want_rec + 0xA4, &table, 4);
        want_pl[8] = 3; want_pl[9] = 1;
        want_pl[0xC] = want_pl[0xD] = want_pl[0xE] = want_pl[0xF] = 0;
        h_n = 0;
        st0b__Stg_stage_start_setup_cue_script((StgHdlRec *)(ps1ram + H_REC));
        FT_CHECK(h_n == 12);
        FT_CHECK(h_kind[0] == FTG_E6C0 && h_arg[0][0] == 0 && h_arg[0][1] == 0);
        FT_CHECK(h_kind[1] == FTG_EE90 && h_arg[1][0] == 0x56 && h_arg[1][1] == 0x80);
        for (i = 0; i < 10; i++) {
            FT_CHECK(h_kind[2 + i] == FTG_EAE8 && (u8 *)(intptr_t)h_arg[2 + i][0] == St0b_stage_start_spawn_records + i * 0x14);
        }
        FT_CHECK(D_800BC7F0[0] == (stages[st] == 0x0B ? PS1_A(St0b_stage_start_lake_jyun_camera_commands) : PS1_A(St0b_stage_start_other_camera_commands)));
        FT_CHECK(memcmp(ps1ram + H_REC, want_rec, H_WIN) == 0);
        FT_CHECK(memcmp(ps1ram + H_PL, want_pl, H_PLWIN) == 0);
        /* negative controls */
        memcpy(alt, want_pl, H_PLWIN); alt[0xE] = before_pl[0xE]; alt[0xF] = before_pl[0xF]; /* f0C/f0D only */
        FT_CHECK(memcmp(ps1ram + H_PL, alt, H_PLWIN) != 0); lo++;
        memcpy(alt, want_pl, H_PLWIN); alt[0x10] = 0; /* a clear past f0F */
        FT_CHECK(memcmp(ps1ram + H_PL, alt, H_PLWIN) != 0); spill++;
    }
    FT_CHECK(lo > 0 && spill > 0);
    ft_gen_hook = old_gen; ft_st1a_wrap = old_st1a;
    memcpy(ps1ram + H_REC, save_rec, H_WIN); memcpy(ps1ram + H_PL, save_pl, H_PLWIN);
    D_800BC7F0[0] = save_g; Game_stage[0] = save_stage;
}
